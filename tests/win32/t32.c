#include <winsock2.h>
#include <windows.h>
#include <winhttp.h>
#include <stdarg.h>

#ifdef __MINGW32__
void* memset(void* d, int v, size_t n) { volatile unsigned char* p = d; while (n--) *p++ = (unsigned char)v; return d; }
void* memcpy(void* d, const void* s, size_t n) { volatile unsigned char* p = d; const unsigned char* q = s; while (n--) *p++ = *q++; return d; }
void __main(void) {}
int main(void);
void mainCRTStartup(void) { ExitProcess((UINT)main()); }
#endif

static HANDLE lg;
static void L(const char* fmt, ...) {
    char b[1024];
    va_list ap;
    va_start(ap, fmt);
    int n = wvsprintfA(b, fmt, ap);
    va_end(ap);
    b[n++] = '\n';
    DWORD w;
    WriteFile(lg, b, (DWORD)n, &w, NULL);
}
static DWORD E(void) { return GetLastError(); }

static SOCKET ls;
static int port;
static int starts(const char* s, const char* p) { while (*p) if (*s++ != *p++) return 0; return 1; }
static const char* find(const char* s, int n, const char* p) {
    int m = lstrlenA(p);
    for (int i = 0; i + m <= n; i++) {
        int k = 0;
        while (k < m && (s[i + k] | 0x20) == (p[k] | 0x20)) k++;
        if (k == m) return s + i;
    }
    return NULL;
}
static void sendall(SOCKET s, const char* b, int n) { while (n > 0) { int r = send(s, b, n, 0); if (r <= 0) return; b += r; n -= r; } }
static void sends(SOCKET s, const char* b) { sendall(s, b, lstrlenA(b)); }
static char big[100000];
static DWORD WINAPI serve(void* arg) {
    for (;;) {
        SOCKET s = accept(ls, NULL, NULL);
        if (s == INVALID_SOCKET) return 0;
        for (;;) {
            static char req[65536];
            int n = 0, hdr = -1;
            while (n < (int)sizeof req - 1) {
                int r = recv(s, req + n, (int)sizeof req - 1 - n, 0);
                if (r <= 0) break;
                n += r;
                const char* e = find(req, n, "\r\n\r\n");
                if (e) { hdr = (int)(e - req) + 4; break; }
            }
            if (hdr < 0) break;
            int clen = 0;
            const char* cl = find(req, hdr, "\r\ncontent-length:");
            if (cl) { cl += 17; while (*cl == ' ') cl++; while (*cl >= '0' && *cl <= '9') clen = clen * 10 + (*cl++ - '0'); }
            while (n < hdr + clen) { int r = recv(s, req + n, hdr + clen - n, 0); if (r <= 0) break; n += r; }
            req[n] = 0;
            char* path = req;
            while (*path && *path != ' ') path++;
            path++;
            char out[2048];
            if (starts(path, "/hello ")) sends(s, "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nX-Server: t32\r\nContent-Length: 11\r\n\r\nhello world");
            else if (starts(path, "/missing ")) sends(s, "HTTP/1.1 404 Not Found\r\nContent-Length: 4\r\n\r\nnope");
            else if (starts(path, "/redirect ")) sends(s, "HTTP/1.1 302 Found\r\nLocation: /hello\r\nContent-Length: 0\r\n\r\n");
            else if (starts(path, "/chunked ")) sends(s, "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nfirst\r\n7\r\n-second\r\n6\r\n-third\r\n0\r\n\r\n");
            else if (starts(path, "/big ")) {
                wsprintfA(out, "HTTP/1.1 200 OK\r\nContent-Length: %d\r\n\r\n", (int)sizeof big);
                sends(s, out);
                sendall(s, big, sizeof big);
            } else if (starts(path, "/slow ")) {
                Sleep(1500);
                sends(s, "HTTP/1.1 200 OK\r\nContent-Length: 4\r\n\r\nslow");
            } else if (starts(path, "/echo ")) {
                char method[16];
                int i = 0;
                while (req[i] != ' ' && i < 15) { method[i] = req[i]; i++; }
                method[i] = 0;
                const char* x = find(req, hdr, "\r\nx-test:");
                char xv[64] = "-";
                if (x) { x += 9; while (*x == ' ') x++; int k = 0; while (x[k] != '\r' && k < 63) { xv[k] = x[k]; k++; } xv[k] = 0; }
                const char* ua = find(req, hdr, "\r\nuser-agent:");
                char uv[64] = "-";
                if (ua) { ua += 13; while (*ua == ' ') ua++; int k = 0; while (ua[k] != '\r' && k < 63) { uv[k] = ua[k]; k++; } uv[k] = 0; }
                char body[256];
                int bl = clen < 200 ? clen : 200;
                memcpy(body, req + hdr, (size_t)bl);
                body[bl] = 0;
                char resp[512];
                int rl = wsprintfA(resp, "%s ua=%s x=%s len=%d body=%s", method, uv, xv, clen, body);
                wsprintfA(out, "HTTP/1.1 200 OK\r\nContent-Length: %d\r\n\r\n", rl);
                sends(s, out);
                sendall(s, resp, rl);
            } else sends(s, "HTTP/1.1 500 Internal Server Error\r\nContent-Length: 0\r\n\r\n");
        }
        closesocket(s);
    }
}

static HINTERNET ses, con;
static DWORD status_of(HINTERNET r) {
    DWORD st = 0, sz = sizeof st;
    WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &st, &sz, WINHTTP_NO_HEADER_INDEX);
    return st;
}
static int read_all(HINTERNET r, char* out, int cap) {
    int n = 0;
    DWORD avail = 0;
    while (WinHttpQueryDataAvailable(r, &avail) && avail) {
        DWORD got = 0;
        if (n + (int)avail > cap - 1) avail = (DWORD)(cap - 1 - n);
        if (!avail || !WinHttpReadData(r, out + n, avail, &got) || !got) break;
        n += (int)got;
    }
    out[n] = 0;
    return n;
}
static HINTERNET get(const WCHAR* verb, const WCHAR* path, int disable_redirects) {
    HINTERNET r = WinHttpOpenRequest(con, verb, path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0);
    if (disable_redirects) {
        DWORD v = WINHTTP_DISABLE_REDIRECTS;
        WinHttpSetOption(r, WINHTTP_OPTION_DISABLE_FEATURE, &v, sizeof v);
    }
    return r;
}

static volatile LONG seq_n;
static char seq[512];
static HANDLE async_done;
static char async_buf[64];
static void CALLBACK cb(HINTERNET h, DWORD_PTR ctx, DWORD code, void* info, DWORD len) {
    const char* name = NULL;
    switch (code) {
    case WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE: name = "sent"; WinHttpReceiveResponse(h, NULL); break;
    case WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE: name = "headers"; WinHttpQueryDataAvailable(h, NULL); break;
    case WINHTTP_CALLBACK_STATUS_DATA_AVAILABLE: {
        DWORD n = *(DWORD*)info;
        name = n ? "data" : "eof";
        if (n) WinHttpReadData(h, async_buf, n < 63 ? n : 63, NULL);
        else SetEvent(async_done);
        break;
    }
    case WINHTTP_CALLBACK_STATUS_READ_COMPLETE: name = "read"; async_buf[len] = 0; WinHttpQueryDataAvailable(h, NULL); break;
    case WINHTTP_CALLBACK_STATUS_REQUEST_ERROR: name = "error"; SetEvent(async_done); break;
    }
    if (!name || ctx != 77) return;
    int i = 0;
    while (seq[i]) i++;
    if (i) seq[i++] = ' ';
    while (*name && i < 500) seq[i++] = *name++;
    seq[i] = 0;
}

static volatile LONG spin_count, spin_stop;
static DWORD WINAPI spin_thread(void* p) {
    (void)p;
    while (!spin_stop) InterlockedIncrement(&spin_count);
    return 7;
}
static void test_suspend(void) {
    HANDLE t = CreateThread(NULL, 0, spin_thread, NULL, 0, NULL);
    while (spin_count < 1000) Sleep(1);
    DWORD s0 = SuspendThread(t);
    DWORD s1 = SuspendThread(t);
    LONG a = spin_count;
    Sleep(60);
    LONG b = spin_count;
    CONTEXT ctx;
    memset(&ctx, 0, sizeof ctx);
    ctx.ContextFlags = CONTEXT_INTEGER | CONTEXT_CONTROL;
    BOOL g = GetThreadContext(t, &ctx);
    MEMORY_BASIC_INFORMATION mi;
    int onstack = g && VirtualQuery((void*)ctx.Rsp, &mi, sizeof mi) && mi.State == MEM_COMMIT;
    L("suspend %lu %lu frozen %d ctx %d rsp committed %d", s0, s1, a == b, g != 0, onstack);
    DWORD r0 = ResumeThread(t);
    DWORD r1 = ResumeThread(t);
    LONG c0 = spin_count;
    Sleep(60);
    L("resume %lu %lu runs %d", r0, r1, spin_count != c0);
    spin_stop = 1;
    WaitForSingleObject(t, 5000);
    DWORD code = 0;
    GetExitCodeThread(t, &code);
    L("suspend thread exit %lu", code);
    CloseHandle(t);
}
int main(void) {
    lg = CreateFileA("t32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    for (int i = 0; i < (int)sizeof big; i++) big[i] = (char)('a' + i % 26);
    WSADATA wd;
    WSAStartup(MAKEWORD(2, 2), &wd);
    ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in sa;
    memset(&sa, 0, sizeof sa);
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    bind(ls, (struct sockaddr*)&sa, sizeof sa);
    listen(ls, 16);
    int sl = sizeof sa;
    getsockname(ls, (struct sockaddr*)&sa, &sl);
    port = ntohs(sa.sin_port);
    CreateThread(NULL, 0, serve, NULL, 0, NULL);

    L("== urls");
    URL_COMPONENTS uc;
    memset(&uc, 0, sizeof uc);
    uc.dwStructSize = sizeof uc;
    uc.dwSchemeLength = uc.dwHostNameLength = uc.dwUrlPathLength = uc.dwExtraInfoLength = uc.dwUserNameLength = uc.dwPasswordLength = (DWORD)-1;
    const WCHAR* url = L"https://user:pw@example.com:8443/a/b.txt?q=1#frag";
    L("crack %d", WinHttpCrackUrl(url, 0, 0, &uc));
    L("scheme %d port %d host len %lu path len %lu extra len %lu user len %lu", uc.nScheme, uc.nPort, uc.dwHostNameLength, uc.dwUrlPathLength, uc.dwExtraInfoLength, uc.dwUserNameLength);
    L("host at %d path at %d", (int)(uc.lpszHostName - url), (int)(uc.lpszUrlPath - url));
    memset(&uc, 0, sizeof uc);
    uc.dwStructSize = sizeof uc;
    uc.dwHostNameLength = uc.dwUrlPathLength = (DWORD)-1;
    L("crack http default port %d", WinHttpCrackUrl(L"http://example.org/x", 0, 0, &uc) ? uc.nPort : -1);
    L("crack bad %d err %lu", WinHttpCrackUrl(L"not a url", 0, 0, &uc), E());
    WCHAR made[256];
    DWORD ml = 256;
    memset(&uc, 0, sizeof uc);
    uc.dwStructSize = sizeof uc;
    uc.nScheme = INTERNET_SCHEME_HTTP;
    uc.lpszHostName = (WCHAR*)L"host";
    uc.nPort = 81;
    uc.lpszUrlPath = (WCHAR*)L"/p";
    L("create url %d len %lu", WinHttpCreateUrl(&uc, 0, made, &ml), ml);
    char ma[256];
    WideCharToMultiByte(CP_UTF8, 0, made, -1, ma, sizeof ma, NULL, NULL);
    L("created %s", ma);

    L("== session");
    ses = WinHttpOpen(L"t32-agent/1.0", WINHTTP_ACCESS_TYPE_NO_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    L("open %d", ses != NULL);
    con = WinHttpConnect(ses, L"127.0.0.1", (INTERNET_PORT)port, 0);
    L("connect handle %d", con != NULL);
    L("connect on bad handle %d err %lu", WinHttpConnect((HINTERNET)(ULONG_PTR)0x1234, L"x", 80, 0) != NULL, E());

    L("== get");
    HINTERNET r = get(L"GET", L"/hello", 0);
    L("send %d", WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0));
    L("receive %d", WinHttpReceiveResponse(r, NULL));
    L("status %lu", status_of(r));
    WCHAR hv[256];
    DWORD hl = sizeof hv;
    L("content type %d", WinHttpQueryHeaders(r, WINHTTP_QUERY_CONTENT_TYPE, WINHTTP_HEADER_NAME_BY_INDEX, hv, &hl, WINHTTP_NO_HEADER_INDEX));
    WideCharToMultiByte(CP_UTF8, 0, hv, -1, ma, sizeof ma, NULL, NULL);
    L("content type value %s bytes %lu", ma, hl);
    DWORD clen = 0, cls = sizeof clen;
    L("content length %d %lu", WinHttpQueryHeaders(r, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &clen, &cls, WINHTTP_NO_HEADER_INDEX), clen);
    hl = sizeof hv;
    L("custom header %d", WinHttpQueryHeaders(r, WINHTTP_QUERY_CUSTOM, L"X-Server", hv, &hl, WINHTTP_NO_HEADER_INDEX));
    WideCharToMultiByte(CP_UTF8, 0, hv, -1, ma, sizeof ma, NULL, NULL);
    L("custom value %s", ma);
    hl = sizeof hv;
    L("missing header %d err %lu", WinHttpQueryHeaders(r, WINHTTP_QUERY_CUSTOM, L"X-Absent", hv, &hl, WINHTTP_NO_HEADER_INDEX), E());
    hl = 2;
    L("small header buffer %d err %lu need %lu", WinHttpQueryHeaders(r, WINHTTP_QUERY_CONTENT_TYPE, WINHTTP_HEADER_NAME_BY_INDEX, hv, &hl, WINHTTP_NO_HEADER_INDEX), E(), hl);
    static WCHAR raw[4096];
    DWORD rl = sizeof raw;
    WinHttpQueryHeaders(r, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX, raw, &rl, WINHTTP_NO_HEADER_INDEX);
    L("raw starts with status line %d", raw[0] == 'H' && raw[5] == '1' && raw[9] == '2' && raw[10] == '0' && raw[11] == '0');
    hl = sizeof hv;
    WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_TEXT, WINHTTP_HEADER_NAME_BY_INDEX, hv, &hl, WINHTTP_NO_HEADER_INDEX);
    WideCharToMultiByte(CP_UTF8, 0, hv, -1, ma, sizeof ma, NULL, NULL);
    L("status text %s", ma);
    char body[256];
    L("body '%s'", (read_all(r, body, sizeof body), body));
    DWORD avail = 99;
    L("after end available %d %lu", WinHttpQueryDataAvailable(r, &avail), avail);
    L("close request %d", WinHttpCloseHandle(r));
    L("close twice %d err %lu", WinHttpCloseHandle(r), E());

    L("== redirects");
    r = get(L"GET", L"/redirect", 0);
    WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    WinHttpReceiveResponse(r, NULL);
    L("followed status %lu body '%s'", status_of(r), (read_all(r, body, sizeof body), body));
    WinHttpCloseHandle(r);
    r = get(L"GET", L"/redirect", 1);
    WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    WinHttpReceiveResponse(r, NULL);
    hl = sizeof hv;
    WinHttpQueryHeaders(r, WINHTTP_QUERY_LOCATION, WINHTTP_HEADER_NAME_BY_INDEX, hv, &hl, WINHTTP_NO_HEADER_INDEX);
    WideCharToMultiByte(CP_UTF8, 0, hv, -1, ma, sizeof ma, NULL, NULL);
    L("not followed status %lu location %s", status_of(r), ma);
    WinHttpCloseHandle(r);
    r = get(L"GET", L"/missing", 0);
    WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    WinHttpReceiveResponse(r, NULL);
    L("404 status %lu body '%s'", status_of(r), (read_all(r, body, sizeof body), body));
    WinHttpCloseHandle(r);

    L("== post");
    r = get(L"POST", L"/echo", 0);
    L("add header %d", WinHttpAddRequestHeaders(r, L"X-Test: value-1", (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD));
    char post[] = "payload=42";
    L("send post %d", WinHttpSendRequest(r, L"Content-Type: application/x-www-form-urlencoded\r\n", (DWORD)-1, post, 10, 10, 0));
    WinHttpReceiveResponse(r, NULL);
    L("echo '%s'", (read_all(r, body, sizeof body), body));
    WinHttpCloseHandle(r);
    r = get(L"PUT", L"/echo", 0);
    WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 6, 0);
    DWORD wrote = 0;
    L("write data %d %lu", WinHttpWriteData(r, "abc", 3, &wrote), wrote);
    WinHttpWriteData(r, "def", 3, &wrote);
    WinHttpReceiveResponse(r, NULL);
    L("streamed '%s'", (read_all(r, body, sizeof body), body));
    WinHttpCloseHandle(r);

    L("== bodies");
    r = get(L"GET", L"/chunked", 0);
    WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    WinHttpReceiveResponse(r, NULL);
    L("chunked '%s'", (read_all(r, body, sizeof body), body));
    WinHttpCloseHandle(r);
    r = get(L"GET", L"/big", 0);
    WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    WinHttpReceiveResponse(r, NULL);
    static char bigin[120000];
    int bn = read_all(r, bigin, sizeof bigin);
    int same = bn == (int)sizeof big;
    for (int i = 0; same && i < bn; i++) same = bigin[i] == big[i];
    L("big %d intact %d", bn, same);
    WinHttpCloseHandle(r);

    L("== timeouts and errors");
    r = get(L"GET", L"/slow", 0);
    L("set timeouts %d", WinHttpSetTimeouts(r, 1000, 1000, 1000, 300));
    WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    L("slow receive %d err %lu", WinHttpReceiveResponse(r, NULL), E());
    WinHttpCloseHandle(r);
    DWORD to = 0, tol = sizeof to;
    L("query timeout %d %lu", WinHttpQueryOption(ses, WINHTTP_OPTION_RECEIVE_TIMEOUT, &to, &tol), to);
    SOCKET dead = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in da = sa;
    da.sin_port = 0;
    bind(dead, (struct sockaddr*)&da, sizeof da);
    int dl = sizeof da;
    getsockname(dead, (struct sockaddr*)&da, &dl);
    closesocket(dead);
    HINTERNET dc = WinHttpConnect(ses, L"127.0.0.1", ntohs(da.sin_port), 0);
    r = WinHttpOpenRequest(dc, L"GET", L"/", NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0);
    L("refused %d err %lu", WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0), E());
    WinHttpCloseHandle(r);
    WinHttpCloseHandle(dc);
    r = get(L"GET", L"/hello", 0);
    L("receive before send %d err %lu", WinHttpReceiveResponse(r, NULL), E());
    L("read before send %d err %lu", WinHttpQueryDataAvailable(r, &avail), E());
    WinHttpCloseHandle(r);

    L("== async");
    HINTERNET as = WinHttpOpen(L"t32-async", WINHTTP_ACCESS_TYPE_NO_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, WINHTTP_FLAG_ASYNC);
    L("set callback %d", WinHttpSetStatusCallback(as, cb, WINHTTP_CALLBACK_FLAG_ALL_COMPLETIONS, 0) != WINHTTP_INVALID_STATUS_CALLBACK);
    HINTERNET ac = WinHttpConnect(as, L"127.0.0.1", (INTERNET_PORT)port, 0);
    async_done = CreateEventA(NULL, TRUE, FALSE, NULL);
    r = WinHttpOpenRequest(ac, L"GET", L"/hello", NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0);
    L("async send %d", WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 77));
    L("async finished %d", WaitForSingleObject(async_done, 5000) == WAIT_OBJECT_0);
    L("sequence %s", seq);
    L("async body '%s'", async_buf);
    WinHttpCloseHandle(r);
    WinHttpCloseHandle(ac);
    WinHttpCloseHandle(as);
    WinHttpCloseHandle(con);
    WinHttpCloseHandle(ses);
    closesocket(ls);
    L("== suspend");
    test_suspend();
    L("== done");
    CloseHandle(lg);
    return 0;
}
