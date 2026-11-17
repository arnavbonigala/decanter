#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <bcrypt.h>
#include <objbase.h>
#include <oleauto.h>
#include <shlobj.h>
#include <shlwapi.h>

#ifdef __MINGW32__
void* memset(void* d, int v, size_t n) { volatile unsigned char* p = d; while (n--) *p++ = (unsigned char)v; return d; }
void* memcpy(void* d, const void* s, size_t n) { volatile unsigned char* p = d; const unsigned char* q = s; while (n--) *p++ = *q++; return d; }
int memcmp(const void* a, const void* b, size_t n) { const unsigned char *p = a, *q = b; for (; n--; p++, q++) if (*p != *q) return *p - *q; return 0; }
size_t strlen(const char* s) { size_t n = 0; while (s[n]) n++; return n; }
void __main(void) {}
int main(void);
void mainCRTStartup(void) { ExitProcess((UINT)main()); }
#endif

static HANDLE lg;
static void L(const char* fmt, ...) {
    char b[1100];
    va_list ap;
    va_start(ap, fmt);
    int n = wvsprintfA(b, fmt, ap);
    va_end(ap);
    if (n < 0) n = 0;
    b[n++] = '\n';
    DWORD w;
    WriteFile(lg, b, (DWORD)n, &w, NULL);
}
static void hex(char* o, const BYTE* b, int n) {
    static const char d[] = "0123456789abcdef";
    for (int i = 0; i < n; i++) { o[2 * i] = d[b[i] >> 4]; o[2 * i + 1] = d[b[i] & 15]; }
    o[2 * n] = 0;
}
static int ends_with(const WCHAR* s, const WCHAR* suf) {
    int a = lstrlenW(s), b = lstrlenW(suf);
    return a >= b && !lstrcmpiW(s + a - b, suf);
}

static void test_winsock(void) {
    WSADATA wd;
    L("startup %d version %x", WSAStartup(MAKEWORD(2, 2), &wd), wd.wVersion);
    SOCKET ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    L("socket ok %d", ls != INVALID_SOCKET);
    struct sockaddr_in a = { 0 };
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    L("bind %d", bind(ls, (struct sockaddr*)&a, sizeof a));
    int al = sizeof a;
    L("getsockname %d port nonzero %d len %d", getsockname(ls, (struct sockaddr*)&a, &al), a.sin_port != 0, al);
    L("listen %d", listen(ls, 4));
    SOCKET cs = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    L("connect %d", connect(cs, (struct sockaddr*)&a, sizeof a));
    struct sockaddr_in pa;
    int pl = sizeof pa;
    SOCKET as = accept(ls, (struct sockaddr*)&pa, &pl);
    L("accept ok %d peer loopback %d", as != INVALID_SOCKET, pa.sin_addr.s_addr == htonl(INADDR_LOOPBACK));
    L("send %d", send(cs, "hello", 5, 0));
    char buf[64];
    int n = recv(as, buf, sizeof buf, 0);
    buf[n > 0 ? n : 0] = 0;
    L("recv %d '%s'", n, buf);
    u_long nb = 1;
    L("nonblocking %d", ioctlsocket(as, FIONBIO, &nb));
    L("recv empty %d err %d", recv(as, buf, sizeof buf, 0), WSAGetLastError());
    send(cs, "xy", 2, 0);
    fd_set rf;
    FD_ZERO(&rf);
    FD_SET(as, &rf);
    struct timeval tv = { 2, 0 };
    L("select %d isset %d", select(0, &rf, NULL, NULL, &tv), FD_ISSET(as, &rf) != 0);
    u_long avail = 0;
    L("fionread %d avail %lu", ioctlsocket(as, FIONREAD, &avail), avail);
    n = recv(as, buf, sizeof buf, 0);
    L("recv after select %d", n);
    int one = 1, got = 0, gl = sizeof got;
    L("nodelay set %d", setsockopt(cs, IPPROTO_TCP, TCP_NODELAY, (char*)&one, sizeof one));
    L("nodelay get %d val %d", getsockopt(cs, IPPROTO_TCP, TCP_NODELAY, (char*)&got, &gl), got != 0);
    gl = sizeof got;
    L("sotype %d %d", getsockopt(cs, SOL_SOCKET, SO_TYPE, (char*)&got, &gl), got);
    L("shutdown %d", shutdown(cs, SD_SEND));
    nb = 0;
    ioctlsocket(as, FIONBIO, &nb);
    L("recv eof %d", recv(as, buf, sizeof buf, 0));
    WSAPOLLFD pf = { as, POLLRDNORM, 0 };
    L("poll %d", WSAPoll(&pf, 1, 100));
    L("close %d %d %d", closesocket(cs), closesocket(as), closesocket(ls));
    L("close again %d err %d", closesocket(ls), WSAGetLastError());
    SOCKET r = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    L("connect refused %d err %d", connect(r, (struct sockaddr*)&a, sizeof a), WSAGetLastError());
    closesocket(r);
    SOCKET u1 = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP), u2 = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    struct sockaddr_in ua = { 0 };
    ua.sin_family = AF_INET;
    ua.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    bind(u1, (struct sockaddr*)&ua, sizeof ua);
    int ul = sizeof ua;
    getsockname(u1, (struct sockaddr*)&ua, &ul);
    L("sendto %d", sendto(u2, "dgram", 5, 0, (struct sockaddr*)&ua, sizeof ua));
    struct sockaddr_in from;
    int fl = sizeof from;
    n = recvfrom(u1, buf, sizeof buf, 0, (struct sockaddr*)&from, &fl);
    buf[n > 0 ? n : 0] = 0;
    L("recvfrom %d '%s' from loopback %d", n, buf, from.sin_addr.s_addr == htonl(INADDR_LOOPBACK));
    closesocket(u1);
    closesocket(u2);
    struct addrinfo hints = { 0 }, *res = NULL;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    int g = getaddrinfo("localhost", "80", &hints, &res);
    L("getaddrinfo %d loopback %d port %d", g, res && ((struct sockaddr_in*)res->ai_addr)->sin_addr.s_addr == htonl(INADDR_LOOPBACK), res ? ntohs(((struct sockaddr_in*)res->ai_addr)->sin_port) : -1);
    if (res) freeaddrinfo(res);
    hints.ai_flags = AI_NUMERICHOST;
    res = NULL;
    g = getaddrinfo("10.1.2.3", NULL, &hints, &res);
    L("getaddrinfo numeric %d %lx", g, res ? (unsigned long)ntohl(((struct sockaddr_in*)res->ai_addr)->sin_addr.s_addr) : 0);
    if (res) freeaddrinfo(res);
    res = NULL;
    L("getaddrinfo bad %d", getaddrinfo("no.such.host.invalid", NULL, &hints, &res));
    IN_ADDR ia;
    L("pton %d %lx", inet_pton(AF_INET, "192.168.1.20", &ia), (unsigned long)ntohl(ia.s_addr));
    char s[64];
    L("ntop '%s'", inet_ntop(AF_INET, &ia, s, sizeof s));
    L("inet_addr %lx", (unsigned long)ntohl(inet_addr("1.2.3.4")));
    IN6_ADDR i6;
    L("pton6 %d", inet_pton(AF_INET6, "::1", &i6));
    L("ntop6 '%s'", inet_ntop(AF_INET6, &i6, s, sizeof s));
    char hn[256];
    L("gethostname %d nonempty %d", gethostname(hn, sizeof hn), hn[0] != 0);
    L("byte order %x %x", htons(0x1234), (unsigned)htonl(0x11223344));
    L("cleanup %d", WSACleanup());
}

static void test_bcrypt(void) {
    BYTE r[32] = { 0 };
    L("genrandom %lx", (unsigned long)BCryptGenRandom(NULL, r, 32, BCRYPT_USE_SYSTEM_PREFERRED_RNG));
    BCRYPT_ALG_HANDLE alg;
    L("open sha256 %lx", (unsigned long)BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, 0));
    DWORD ol = 0, hl = 0, cb;
    L("object length %lx ok %d", (unsigned long)BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&ol, 4, &cb, 0), ol > 0);
    L("hash length %lx %lu", (unsigned long)BCryptGetProperty(alg, BCRYPT_HASH_LENGTH, (PUCHAR)&hl, 4, &cb, 0), hl);
    BCRYPT_HASH_HANDLE h;
    static BYTE obj[1024];
    BYTE d[64];
    char hx[129];
    L("create hash %lx", (unsigned long)BCryptCreateHash(alg, &h, obj, ol, NULL, 0, 0));
    BCryptHashData(h, (PUCHAR)"ab", 2, 0);
    BCryptHashData(h, (PUCHAR)"c", 1, 0);
    L("finish %lx", (unsigned long)BCryptFinishHash(h, d, hl, 0));
    hex(hx, d, (int)hl);
    L("sha256 %s", hx);
    BCryptDestroyHash(h);
    BCryptCloseAlgorithmProvider(alg, 0);
    L("open hmac %lx", (unsigned long)BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, BCRYPT_ALG_HANDLE_HMAC_FLAG));
    L("create hmac %lx", (unsigned long)BCryptCreateHash(alg, &h, NULL, 0, (PUCHAR)"key", 3, 0));
    BCryptHashData(h, (PUCHAR)"The quick brown fox jumps over the lazy dog", 43, 0);
    BCryptFinishHash(h, d, 32, 0);
    hex(hx, d, 32);
    L("hmac %s", hx);
    BCryptDestroyHash(h);
    BCryptCloseAlgorithmProvider(alg, 0);
    L("open sha1 %lx", (unsigned long)BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA1_ALGORITHM, NULL, 0));
    BCryptHash(alg, NULL, 0, (PUCHAR)"abc", 3, d, 20);
    hex(hx, d, 20);
    L("sha1 oneshot %s", hx);
    BCryptCloseAlgorithmProvider(alg, 0);
    L("open md5 %lx", (unsigned long)BCryptOpenAlgorithmProvider(&alg, BCRYPT_MD5_ALGORITHM, NULL, 0));
    BCryptHash(alg, NULL, 0, (PUCHAR)"abc", 3, d, 16);
    hex(hx, d, 16);
    L("md5 oneshot %s", hx);
    BCryptCloseAlgorithmProvider(alg, 0);
    L("open aes %lx", (unsigned long)BCryptOpenAlgorithmProvider(&alg, BCRYPT_AES_ALGORITHM, NULL, 0));
    L("set ecb %lx", (unsigned long)BCryptSetProperty(alg, BCRYPT_CHAINING_MODE, (PUCHAR)BCRYPT_CHAIN_MODE_ECB, sizeof BCRYPT_CHAIN_MODE_ECB, 0));
    BYTE key[16], pt[16], ct[32];
    for (int i = 0; i < 16; i++) { key[i] = (BYTE)i; pt[i] = (BYTE)(i * 0x11); }
    BCRYPT_KEY_HANDLE k;
    L("gen key %lx", (unsigned long)BCryptGenerateSymmetricKey(alg, &k, NULL, 0, key, 16, 0));
    ULONG outl = 0;
    L("encrypt %lx len %lu", (unsigned long)BCryptEncrypt(k, pt, 16, NULL, NULL, 0, ct, 16, &outl, 0), outl);
    hex(hx, ct, 16);
    L("aes ecb %s", hx);
    BYTE back[16];
    L("decrypt %lx match %d", (unsigned long)BCryptDecrypt(k, ct, 16, NULL, NULL, 0, back, 16, &outl, 0), !memcmp(back, pt, 16));
    BCryptDestroyKey(k);
    BCryptSetProperty(alg, BCRYPT_CHAINING_MODE, (PUCHAR)BCRYPT_CHAIN_MODE_CBC, sizeof BCRYPT_CHAIN_MODE_CBC, 0);
    BCryptGenerateSymmetricKey(alg, &k, NULL, 0, key, 16, 0);
    BYTE iv[16] = { 0 };
    L("cbc pad size %lx len %lu", (unsigned long)BCryptEncrypt(k, pt, 10, NULL, iv, 16, NULL, 0, &outl, BCRYPT_BLOCK_PADDING), outl);
    L("cbc pad %lx len %lu", (unsigned long)BCryptEncrypt(k, pt, 10, NULL, iv, 16, ct, 32, &outl, BCRYPT_BLOCK_PADDING), outl);
    hex(hx, ct, 16);
    L("aes cbc %s", hx);
    BYTE iv2[16] = { 0 };
    L("cbc unpad %lx len %lu", (unsigned long)BCryptDecrypt(k, ct, 16, NULL, iv2, 16, back, 16, &outl, BCRYPT_BLOCK_PADDING), outl);
    BCryptDestroyKey(k);
    BCryptCloseAlgorithmProvider(alg, 0);
    L("open bogus %lx", (unsigned long)BCryptOpenAlgorithmProvider(&alg, L"NOPE", NULL, 0));
}

static void test_com(void) {
    L("coinit %lx", (unsigned long)CoInitializeEx(NULL, COINIT_MULTITHREADED));
    L("coinit again %lx", (unsigned long)CoInitializeEx(NULL, COINIT_MULTITHREADED));
    L("coinit other model %lx", (unsigned long)CoInitializeEx(NULL, COINIT_APARTMENTTHREADED));
    GUID g1, g2;
    CoCreateGuid(&g1);
    CoCreateGuid(&g2);
    L("guids differ %d v4 %d", memcmp(&g1, &g2, sizeof g1) != 0, (g1.Data3 >> 12) == 4);
    static const GUID k = { 0x12345678, 0x9abc, 0xdef0, { 0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef } };
    WCHAR gs[64];
    int n = StringFromGUID2(&k, gs, 64);
    char ga[64];
    WideCharToMultiByte(CP_ACP, 0, gs, -1, ga, 64, NULL, NULL);
    L("guid string %d %s", n, ga);
    L("guid string small %d", StringFromGUID2(&k, gs, 10));
    GUID p;
    L("clsid from string %lx equal %d", (unsigned long)CLSIDFromString(L"{12345678-9ABC-DEF0-0123-456789ABCDEF}", &p), !memcmp(&p, &k, sizeof k));
    L("clsid bad %lx", (unsigned long)CLSIDFromString(L"{zz}", &p));
    L("iid from string %lx", (unsigned long)IIDFromString(L"{12345678-9abc-def0-0123-456789abcdef}", &p));
    void* m = CoTaskMemAlloc(100);
    L("taskmem %d", m != NULL);
    m = CoTaskMemRealloc(m, 200);
    L("taskmem realloc %d", m != NULL);
    CoTaskMemFree(m);
    BSTR b = SysAllocString(L"hello");
    L("bstr len %u bytes %u prefix %lu", SysStringLen(b), SysStringByteLen(b), ((DWORD*)b)[-1]);
    BSTR b2 = SysAllocStringLen(L"abcdef", 3);
    L("bstr len2 %u last %d", SysStringLen(b2), b2[3]);
    L("realloc %d len %u", SysReAllocString(&b2, L"longer string"), SysStringLen(b2));
    SysFreeString(b);
    SysFreeString(b2);
    L("null bstr len %u", SysStringLen(NULL));
    VARIANT v;
    VariantInit(&v);
    L("variant init vt %d", v.vt);
    v.vt = VT_BSTR;
    v.bstrVal = SysAllocString(L"x");
    L("variant clear %lx vt %d", (unsigned long)VariantClear(&v), v.vt);
    static const GUID nope = { 0xdeadbeef, 1, 2, { 3, 4, 5, 6, 7, 8, 9, 10 } };
    void* obj = (void*)1;
    L("create unknown %lx null %d", (unsigned long)CoCreateInstance(&nope, NULL, CLSCTX_ALL, &IID_IUnknown, &obj), obj == NULL);
    CoUninitialize();
    CoUninitialize();
}

static void test_shell(void) {
    WCHAR path[MAX_PATH];
    L("appdata %lx roaming %d", (unsigned long)SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, path), ends_with(path, L"\\AppData\\Roaming"));
    L("localappdata %lx local %d", (unsigned long)SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, 0, path), ends_with(path, L"\\AppData\\Local"));
    L("documents %lx docs %d", (unsigned long)SHGetFolderPathW(NULL, CSIDL_PERSONAL, NULL, 0, path), ends_with(path, L"\\Documents"));
    PWSTR kp = NULL;
    L("known local %lx local %d", (unsigned long)SHGetKnownFolderPath(&FOLDERID_LocalAppData, 0, NULL, &kp), kp && ends_with(kp, L"\\AppData\\Local"));
    CoTaskMemFree(kp);
    kp = NULL;
    L("known saved games %lx ok %d", (unsigned long)SHGetKnownFolderPath(&FOLDERID_SavedGames, 0, NULL, &kp), kp && ends_with(kp, L"\\Saved Games"));
    CoTaskMemFree(kp);
    char pa[MAX_PATH];
    L("folder path A %d", SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_APPDATA, NULL, 0, pa)));
    GetTempPathW(MAX_PATH, path);
    lstrcatW(path, L"y0shell\\a\\b");
    L("create dir ex %d", SHCreateDirectoryExW(NULL, path, NULL));
    L("create dir ex again %d", SHCreateDirectoryExW(NULL, path, NULL));
    L("path exists %d", PathFileExistsW(path));
    L("is directory %d", PathIsDirectoryW(path) != 0);
    RemoveDirectoryW(path);
    PathRemoveFileSpecW(path);
    RemoveDirectoryW(path);
    PathRemoveFileSpecW(path);
    RemoveDirectoryW(path);
    WCHAR comb[MAX_PATH];
    PathCombineW(comb, L"C:\\games\\x", L"..\\save.dat");
    WideCharToMultiByte(CP_ACP, 0, comb, -1, pa, MAX_PATH, NULL, NULL);
    L("combine '%s'", pa);
    WideCharToMultiByte(CP_ACP, 0, PathFindFileNameW(L"C:\\a\\b\\file.txt"), -1, pa, MAX_PATH, NULL, NULL);
    L("filename '%s'", pa);
    WideCharToMultiByte(CP_ACP, 0, PathFindExtensionW(L"C:\\a\\b\\file.tar.gz"), -1, pa, MAX_PATH, NULL, NULL);
    L("extension '%s'", pa);
    lstrcpyW(comb, L"C:\\a\\b\\file.txt");
    PathRemoveFileSpecW(comb);
    WideCharToMultiByte(CP_ACP, 0, comb, -1, pa, MAX_PATH, NULL, NULL);
    L("remove filespec '%s'", pa);
    lstrcpyW(comb, L"C:\\a\\b");
    PathAppendW(comb, L"c.txt");
    WideCharToMultiByte(CP_ACP, 0, comb, -1, pa, MAX_PATH, NULL, NULL);
    L("append '%s'", pa);
    L("is relative %d %d", PathIsRelativeW(L"a\\b"), PathIsRelativeW(L"C:\\a"));
    lstrcpyW(comb, L"C:\\a\\b.txt");
    PathRenameExtensionW(comb, L".bak");
    WideCharToMultiByte(CP_ACP, 0, comb, -1, pa, MAX_PATH, NULL, NULL);
    L("rename ext '%s'", pa);
    L("strcmpi %d", StrCmpIW(L"Hello", L"hELLO"));
}

int main(void) {
    lg = CreateFileA("n32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    L("== winsock");
    test_winsock();
    L("== bcrypt");
    test_bcrypt();
    L("== com");
    test_com();
    L("== shell");
    test_shell();
    L("== done");
    CloseHandle(lg);
    return 0;
}
