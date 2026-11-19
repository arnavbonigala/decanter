#define SECURITY_WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <wincrypt.h>
#include <security.h>
#define SCHANNEL_USE_BLACKLISTS
#include <subauth.h>
#include <schannel.h>
#include <stdarg.h>
#include <string.h>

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

static PSecurityFunctionTableW F;
static const DWORD REQ = ISC_REQ_SEQUENCE_DETECT | ISC_REQ_REPLAY_DETECT | ISC_REQ_CONFIDENTIALITY | ISC_REQ_ALLOCATE_MEMORY | ISC_REQ_STREAM;

typedef struct {
    SOCKET s;
    CredHandle* cred;
    const WCHAR* target;
    CtxtHandle ctx;
    DWORD attrs;
    char buf[65536];
    int n;
} conn;

static SOCKET dial(const char* host) {
    struct addrinfo h, *ai = NULL;
    memset(&h, 0, sizeof h);
    h.ai_family = AF_INET;
    h.ai_socktype = SOCK_STREAM;
    for (int i = 0; i < 5 && getaddrinfo(host, "443", &h, &ai); i++) Sleep(500);
    if (!ai) return INVALID_SOCKET;
    SOCKET s = socket(ai->ai_family, SOCK_STREAM, IPPROTO_TCP);
    if (connect(s, ai->ai_addr, (int)ai->ai_addrlen)) { closesocket(s); s = INVALID_SOCKET; }
    freeaddrinfo(ai);
    return s;
}
static void sendall(SOCKET s, const void* p, int n) {
    const char* b = p;
    while (n > 0) { int r = send(s, b, n, 0); if (r <= 0) return; b += r; n -= r; }
}
static int fill(conn* c) {
    int k = recv(c->s, c->buf + c->n, (int)sizeof c->buf - c->n, 0);
    if (k > 0) c->n += k;
    return k;
}
static void keep_extra(conn* c, SecBuffer* b) {
    if (b->BufferType == SECBUFFER_EXTRA && b->cbBuffer) {
        memmove(c->buf, c->buf + c->n - b->cbBuffer, b->cbBuffer);
        c->n = (int)b->cbBuffer;
    } else c->n = 0;
}

static SECURITY_STATUS step(conn* c, SecBuffer* missing) {
    SecBuffer ib[2] = { { (ULONG)c->n, SECBUFFER_TOKEN, c->buf }, { 0, SECBUFFER_EMPTY, NULL } };
    SecBuffer ob[2] = { { 0, SECBUFFER_TOKEN, NULL }, { 0, SECBUFFER_ALERT, NULL } };
    SecBufferDesc id = { SECBUFFER_VERSION, 2, ib }, od = { SECBUFFER_VERSION, 2, ob };
    TimeStamp ts;
    SECURITY_STATUS r = F->InitializeSecurityContextW(c->cred, &c->ctx, (SEC_WCHAR*)c->target, REQ, 0, 0, &id, 0, NULL, &od, &c->attrs, &ts);
    if (missing) *missing = ib[1];
    for (int i = 0; i < 2; i++)
        if (ob[i].pvBuffer) {
            if (ob[i].cbBuffer && (i == 0 || r < 0)) sendall(c->s, ob[i].pvBuffer, (int)ob[i].cbBuffer);
            F->FreeContextBuffer(ob[i].pvBuffer);
        }
    if (r != SEC_E_INCOMPLETE_MESSAGE) keep_extra(c, &ib[1]);
    return r;
}
static SECURITY_STATUS drive(conn* c, int need) {
    for (;;) {
        if (need && fill(c) <= 0) return -1;
        SECURITY_STATUS r = step(c, NULL);
        if (r == SEC_E_INCOMPLETE_MESSAGE) { need = 1; continue; }
        if (r != SEC_I_CONTINUE_NEEDED) return r;
        need = c->n == 0;
    }
}

static SECURITY_STATUS handshake(conn* c, const char* host, const WCHAR* target, CredHandle* cred, const char* alpn, int verbose) {
    c->s = dial(host);
    c->cred = cred;
    c->target = target;
    c->n = 0;
    if (c->s == INVALID_SOCKET) { L("dial %s failed", host); return -1; }
    unsigned char ap[64];
    SecBuffer ab = { 0, SECBUFFER_APPLICATION_PROTOCOLS, ap };
    SecBufferDesc ad = { SECBUFFER_VERSION, 1, &ab };
    if (alpn) {
        int l = lstrlenA(alpn);
        *(unsigned long*)ap = (unsigned long)(6 + 1 + l);
        *(int*)(ap + 4) = SecApplicationProtocolNegotiationExt_ALPN;
        *(unsigned short*)(ap + 8) = (unsigned short)(1 + l);
        ap[10] = (unsigned char)l;
        memcpy(ap + 11, alpn, (size_t)l);
        ab.cbBuffer = 11 + l;
    }
    SecBuffer ob = { 0, SECBUFFER_EMPTY, NULL };
    SecBufferDesc od = { SECBUFFER_VERSION, 1, &ob };
    TimeStamp ts;
    SECURITY_STATUS r = F->InitializeSecurityContextW(cred, NULL, (SEC_WCHAR*)target, REQ, 0, 0, alpn ? &ad : NULL, 0, &c->ctx, &od, &c->attrs, &ts);
    if (verbose) L("isc first 0x%08lx token %d type %lu", r, ob.cbBuffer > 0 && ob.pvBuffer, ob.BufferType);
    if (ob.pvBuffer) { sendall(c->s, ob.pvBuffer, (int)ob.cbBuffer); F->FreeContextBuffer(ob.pvBuffer); }
    if (r != SEC_I_CONTINUE_NEEDED) return r;
    if (fill(c) <= 0) { L("no server reply"); return -1; }
    if (verbose) {
        int keep = c->n;
        c->n = 3;
        SecBuffer m;
        SECURITY_STATUS p = step(c, &m);
        c->n = keep;
        L("isc partial 0x%08lx missing type %lu", p, m.BufferType);
    }
    r = drive(c, 0);
    if (verbose) L("isc final 0x%08lx attrs 0x%lx", r, c->attrs);
    return r;
}

static PSecurityFunctionTableA FA;
static SECURITY_STATUS handshake_a(conn* c, const char* host, CredHandle* cred) {
    static char tok[32768];
    const DWORD req = (REQ & ~ISC_REQ_ALLOCATE_MEMORY) | ISC_REQ_USE_SUPPLIED_CREDS;
    c->s = dial(host);
    c->n = 0;
    if (c->s == INVALID_SOCKET) { L("dial %s failed", host); return -1; }
    SECURITY_STATUS r = SEC_I_CONTINUE_NEEDED;
    int first = 1, need = 0;
    while (r == SEC_I_CONTINUE_NEEDED || r == SEC_E_INCOMPLETE_MESSAGE) {
        if (need && fill(c) <= 0) return -1;
        SecBuffer ib[2] = { { (ULONG)c->n, SECBUFFER_TOKEN, c->buf }, { 0, SECBUFFER_EMPTY, NULL } };
        SecBuffer ob = { sizeof tok, SECBUFFER_TOKEN, tok };
        SecBufferDesc id = { SECBUFFER_VERSION, 2, ib }, od = { SECBUFFER_VERSION, 1, &ob };
        TimeStamp ts;
        r = FA->InitializeSecurityContextA(cred, first ? NULL : &c->ctx, (SEC_CHAR*)host, req, 0, 0, first ? NULL : &id, 0, &c->ctx, &od, &c->attrs, &ts);
        if (first) L("isc a first 0x%08lx token %d same buffer %d attrs 0x%lx", r, ob.cbBuffer > 0 && ob.cbBuffer < sizeof tok, ob.pvBuffer == tok, c->attrs);
        if (r == SEC_E_OK || r == SEC_I_CONTINUE_NEEDED) sendall(c->s, tok, (int)ob.cbBuffer);
        if (r == SEC_E_INCOMPLETE_MESSAGE) { need = 1; continue; }
        if (!first) keep_extra(c, &ib[1]);
        first = 0;
        need = c->n == 0;
    }
    L("isc a final 0x%08lx attrs 0x%lx", r, c->attrs);
    return r;
}

static SECURITY_STATUS seal(conn* c, const char* msg, int verbose) {
    SecPkgContext_StreamSizes sz;
    F->QueryContextAttributesW(&c->ctx, SECPKG_ATTR_STREAM_SIZES, &sz);
    static char out[20000];
    int len = lstrlenA(msg);
    memcpy(out + sz.cbHeader, msg, (size_t)len);
    SecBuffer b[4] = { { sz.cbHeader, SECBUFFER_STREAM_HEADER, out }, { (ULONG)len, SECBUFFER_DATA, out + sz.cbHeader }, { sz.cbTrailer, SECBUFFER_STREAM_TRAILER, out + sz.cbHeader + len }, { 0, SECBUFFER_EMPTY, NULL } };
    SecBufferDesc d = { SECBUFFER_VERSION, 4, b };
    SECURITY_STATUS r = F->EncryptMessage(&c->ctx, 0, &d, 0);
    if (verbose) L("encrypt 0x%08lx header %lu data %lu trailer %lu", r, b[0].cbBuffer, b[1].cbBuffer, b[2].cbBuffer);
    if (r == SEC_E_OK) sendall(c->s, out, (int)(b[0].cbBuffer + b[1].cbBuffer + b[2].cbBuffer));
    return r;
}

static int unseal(conn* c, char* out, int cap, int stop_at_headers, int verbose, int* expired) {
    int got = 0, need = c->n == 0, partial = verbose;
    *expired = 0;
    for (;;) {
        if (need) { if (fill(c) <= 0) break; need = 0; }
        if (partial && c->n >= 3) {
            SecBuffer b[4] = { { 3, SECBUFFER_DATA, c->buf }, { 0, SECBUFFER_EMPTY, NULL }, { 0, SECBUFFER_EMPTY, NULL }, { 0, SECBUFFER_EMPTY, NULL } };
            SecBufferDesc d = { SECBUFFER_VERSION, 4, b };
            SECURITY_STATUS p = F->DecryptMessage(&c->ctx, &d, 0, NULL);
            L("decrypt partial 0x%08lx type %lu", p, b[1].BufferType);
            partial = 0;
        }
        SecBuffer b[4] = { { (ULONG)c->n, SECBUFFER_DATA, c->buf }, { 0, SECBUFFER_EMPTY, NULL }, { 0, SECBUFFER_EMPTY, NULL }, { 0, SECBUFFER_EMPTY, NULL } };
        SecBufferDesc d = { SECBUFFER_VERSION, 4, b };
        SECURITY_STATUS r = F->DecryptMessage(&c->ctx, &d, 0, NULL);
        if (r == SEC_E_INCOMPLETE_MESSAGE) { need = 1; continue; }
        if (r == SEC_I_CONTEXT_EXPIRED) { *expired = 1; break; }
        if (r != SEC_E_OK && r != SEC_I_RENEGOTIATE) { L("decrypt 0x%08lx", r); break; }
        if (verbose && r == SEC_E_OK) {
            L("decrypt layout %lu %lu %lu %lu", b[0].BufferType, b[1].BufferType, b[2].BufferType, b[3].BufferType);
            L("decrypt in place %d", b[1].pvBuffer == c->buf + b[0].cbBuffer);
            verbose = 0;
        }
        SecBuffer* extra = NULL;
        for (int i = 0; i < 4; i++) {
            if (b[i].BufferType == SECBUFFER_DATA && r == SEC_E_OK) {
                int k = (int)b[i].cbBuffer < cap - 1 - got ? (int)b[i].cbBuffer : cap - 1 - got;
                memcpy(out + got, b[i].pvBuffer, (size_t)k);
                got += k;
            }
            if (b[i].BufferType == SECBUFFER_EXTRA) extra = &b[i];
        }
        if (extra) keep_extra(c, extra);
        else c->n = 0;
        if (r == SEC_I_RENEGOTIATE && drive(c, c->n == 0) != SEC_E_OK) { L("renegotiate failed"); break; }
        need = c->n == 0;
        out[got] = 0;
        if (stop_at_headers && strstr(out, "\r\n\r\n")) break;
    }
    out[got] = 0;
    return got;
}

static void status_line(const char* tag, const char* resp) {
    char line[128];
    int i = 0;
    while (resp[i] && resp[i] != '\r' && i < 127) { line[i] = resp[i]; i++; }
    line[i] = 0;
    L("%s status '%s'", tag, line);
}

static void shutdown_conn(conn* c, int verbose) {
    DWORD type = SCHANNEL_SHUTDOWN;
    SecBuffer b = { sizeof type, SECBUFFER_TOKEN, &type };
    SecBufferDesc d = { SECBUFFER_VERSION, 1, &b };
    SECURITY_STATUS r = F->ApplyControlToken(&c->ctx, &d);
    SecBuffer ob = { 0, SECBUFFER_TOKEN, NULL };
    SecBufferDesc od = { SECBUFFER_VERSION, 1, &ob };
    TimeStamp ts;
    SECURITY_STATUS r2 = F->InitializeSecurityContextW(c->cred, &c->ctx, NULL, REQ, 0, 0, NULL, 0, &c->ctx, &od, &c->attrs, &ts);
    if (verbose) L("shutdown apply 0x%08lx isc 0x%08lx token %d", r, r2, ob.cbBuffer > 0 && ob.pvBuffer);
    if (ob.pvBuffer) { sendall(c->s, ob.pvBuffer, (int)ob.cbBuffer); F->FreeContextBuffer(ob.pvBuffer); }
}

static SECURITY_STATUS acquire(const WCHAR* pkg, ULONG use, void* auth, CredHandle* h) {
    TimeStamp ts;
    return F->AcquireCredentialsHandleW(NULL, (SEC_WCHAR*)pkg, use, NULL, auth, NULL, NULL, h, &ts);
}
static void schannel_cred(SCHANNEL_CRED* sc, DWORD flags) {
    memset(sc, 0, sizeof *sc);
    sc->dwVersion = SCHANNEL_CRED_VERSION;
    sc->dwFlags = flags;
}

static void verify_case(const char* host, DWORD flags) {
    SCHANNEL_CRED sc;
    schannel_cred(&sc, flags);
    CredHandle cred;
    SECURITY_STATUS r = acquire(UNISP_NAME_W, SECPKG_CRED_OUTBOUND, &sc, &cred);
    static conn c;
    WCHAR wh[128];
    MultiByteToWideChar(CP_UTF8, 0, host, -1, wh, 128);
    SECURITY_STATUS h = handshake(&c, host, wh, &cred, NULL, 0);
    L("verify %s flags 0x%lx acquire 0x%08lx handshake 0x%08lx", host, flags, r, h);
    F->DeleteSecurityContext(&c.ctx);
    closesocket(c.s);
    F->FreeCredentialsHandle(&cred);
}

int main(void) {
    lg = CreateFileA("l32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    WSADATA wd;
    WSAStartup(MAKEWORD(2, 2), &wd);
    char a[256];

    L("== packages");
    F = InitSecurityInterfaceW();
    L("table %d version %lu", F != NULL, F->dwVersion);
    FA = InitSecurityInterfaceA();
    L("table a %d same isc %d", FA != NULL, (void*)FA->InitializeSecurityContextA != (void*)F->InitializeSecurityContextW);
    PSecPkgInfoW pi = NULL;
    SECURITY_STATUS r = F->QuerySecurityPackageInfoW((SEC_WCHAR*)UNISP_NAME_W, &pi);
    L("query unisp 0x%08lx", r);
    if (r == SEC_E_OK) {
        L("caps 0x%lx version %u rpcid %u maxtoken %lu", pi->fCapabilities, pi->wVersion, pi->wRPCID, pi->cbMaxToken);
        WideCharToMultiByte(CP_UTF8, 0, pi->Name, -1, a, sizeof a, NULL, NULL);
        L("name '%s'", a);
        WideCharToMultiByte(CP_UTF8, 0, pi->Comment, -1, a, sizeof a, NULL, NULL);
        L("comment '%s'", a);
        L("free 0x%08lx", F->FreeContextBuffer(pi));
    }
    PSecPkgInfoA pa = NULL;
    r = FA->QuerySecurityPackageInfoA((SEC_CHAR*)"schannel", &pa);
    L("query schannel a 0x%08lx", r);
    if (r == SEC_E_OK) { L("name a '%s' comment '%s' maxtoken %lu", pa->Name, pa->Comment, pa->cbMaxToken); FA->FreeContextBuffer(pa); }
    pi = (PSecPkgInfoW)1;
    L("query bogus 0x%08lx out %d", F->QuerySecurityPackageInfoW((SEC_WCHAR*)L"Bogus", &pi), pi == NULL);
    ULONG np = 0;
    r = F->EnumerateSecurityPackagesW(&np, &pi);
    int unisp = 0, sch = 0;
    for (ULONG i = 0; r == SEC_E_OK && i < np; i++) {
        if (!lstrcmpW(pi[i].Name, UNISP_NAME_W)) unisp = 1;
        if (!lstrcmpW(pi[i].Name, L"Schannel")) sch = 1;
    }
    L("enumerate 0x%08lx unisp %d schannel %d", r, unisp, sch);
    if (r == SEC_E_OK) F->FreeContextBuffer(pi);

    L("== credentials");
    CredHandle cred;
    SCHANNEL_CRED sc;
    schannel_cred(&sc, 0);
    sc.dwVersion = 99;
    L("bad version 0x%08lx", acquire(UNISP_NAME_W, SECPKG_CRED_OUTBOUND, &sc, &cred));
    L("bogus package 0x%08lx", acquire(L"Bogus", SECPKG_CRED_OUTBOUND, NULL, &cred));
    schannel_cred(&sc, SCH_CRED_NO_DEFAULT_CREDS);
    r = acquire(L"Schannel", SECPKG_CRED_OUTBOUND, &sc, &cred);
    L("schannel name 0x%08lx", r);
    L("free 0x%08lx again 0x%08lx", F->FreeCredentialsHandle(&cred), F->FreeCredentialsHandle(&cred));
    r = acquire(UNISP_NAME_W, SECPKG_CRED_OUTBOUND, NULL, &cred);
    L("null auth 0x%08lx", r);
    F->FreeCredentialsHandle(&cred);
    CtxtHandle bad = { 0x1234, 0x5678 };
    SecPkgContext_StreamSizes ss;
    L("query bad context 0x%08lx", F->QueryContextAttributesW(&bad, SECPKG_ATTR_STREAM_SIZES, &ss));
    L("delete bad context 0x%08lx", F->DeleteSecurityContext(&bad));

    L("== tls default");
    schannel_cred(&sc, SCH_CRED_NO_DEFAULT_CREDS | SCH_CRED_IGNORE_NO_REVOCATION_CHECK);
    r = acquire(UNISP_NAME_W, SECPKG_CRED_OUTBOUND, &sc, &cred);
    L("acquire 0x%08lx", r);
    static conn c;
    static char resp[200000];
    int expired;
    r = handshake(&c, "example.com", L"example.com", &cred, NULL, 0);
    L("handshake 0x%08lx", r);
    if (r == SEC_E_OK) {
        L("send 0x%08lx", seal(&c, "GET / HTTP/1.1\r\nHost: example.com\r\nConnection: close\r\n\r\n", 0));
        int n = unseal(&c, resp, sizeof resp, 0, 0, &expired);
        status_line("get", resp);
        L("body %d expired %d", strstr(resp, "</html>") != NULL && n > 100, expired);
    }
    L("delete 0x%08lx", F->DeleteSecurityContext(&c.ctx));
    closesocket(c.s);
    F->FreeCredentialsHandle(&cred);

    L("== tls 1.2 manual");
    SCH_CREDENTIALS scc;
    TLS_PARAMETERS tp;
    memset(&scc, 0, sizeof scc);
    memset(&tp, 0, sizeof tp);
    scc.dwVersion = SCH_CREDENTIALS_VERSION;
    scc.dwFlags = SCH_CRED_MANUAL_CRED_VALIDATION | SCH_CRED_NO_DEFAULT_CREDS;
    tp.grbitDisabledProtocols = SP_PROT_TLS1_3_CLIENT;
    scc.cTlsParameters = 1;
    scc.pTlsParameters = &tp;
    r = acquire(UNISP_NAME_W, SECPKG_CRED_OUTBOUND, &scc, &cred);
    L("acquire 0x%08lx", r);
    r = handshake(&c, "example.com", L"example.com", &cred, "http/1.1", 1);
    if (r == SEC_E_OK) {
        SecPkgContext_ConnectionInfo ci;
        r = F->QueryContextAttributesW(&c.ctx, SECPKG_ATTR_CONNECTION_INFO, &ci);
        L("connection info 0x%08lx protocol 0x%lx cipher 0x%x %lu hash 0x%x %lu exch 0x%x", r, ci.dwProtocol, ci.aiCipher, ci.dwCipherStrength, ci.aiHash, ci.dwHashStrength, ci.aiExch);
        r = F->QueryContextAttributesW(&c.ctx, SECPKG_ATTR_STREAM_SIZES, &ss);
        L("stream sizes 0x%08lx header %lu trailer %lu max %lu buffers %lu block %lu", r, ss.cbHeader, ss.cbTrailer, ss.cbMaximumMessage, ss.cBuffers, ss.cbBlockSize);
        SecPkgContext_ApplicationProtocol alp;
        memset(&alp, 0, sizeof alp);
        r = F->QueryContextAttributesW(&c.ctx, SECPKG_ATTR_APPLICATION_PROTOCOL, &alp);
        char id[256];
        memcpy(id, alp.ProtocolId, alp.ProtocolIdSize);
        id[alp.ProtocolIdSize] = 0;
        L("alpn 0x%08lx status %d ext %d id '%s'", r, alp.ProtoNegoStatus, alp.ProtoNegoExt, id);
        PCCERT_CONTEXT cert = NULL;
        r = F->QueryContextAttributesW(&c.ctx, SECPKG_ATTR_REMOTE_CERT_CONTEXT, &cert);
        L("remote cert 0x%08lx", r);
        if (cert) {
            CertGetNameStringA(cert, CERT_NAME_DNS_TYPE, 0, NULL, a, sizeof a);
            int chain = 0;
            PCCERT_CONTEXT it = NULL;
            while ((it = CertEnumCertificatesInStore(cert->hCertStore, it))) chain++;
            L("cert encoding %lu bytes %d dns '%s' store has chain %d", cert->dwCertEncodingType, cert->cbCertEncoded > 300, a, chain >= 2);
            CertFreeCertificateContext(cert);
        }
        L("query unknown attr 0x%08lx", F->QueryContextAttributesW(&c.ctx, 0x7777, &ss));
        seal(&c, "HEAD / HTTP/1.1\r\nHost: example.com\r\n\r\n", 1);
        unseal(&c, resp, sizeof resp, 1, 1, &expired);
        status_line("head", resp);
        shutdown_conn(&c, 1);
        unseal(&c, resp, sizeof resp, 0, 0, &expired);
        L("delete 0x%08lx", F->DeleteSecurityContext(&c.ctx));
        L("encrypt after delete 0x%08lx", seal(&c, "x", 0));
    }
    closesocket(c.s);
    F->FreeCredentialsHandle(&cred);

    L("== tls ansi caller buffers");
    schannel_cred(&sc, SCH_CRED_NO_DEFAULT_CREDS);
    sc.grbitEnabledProtocols = SP_PROT_TLS1_2_CLIENT;
    TimeStamp ts;
    r = FA->AcquireCredentialsHandleA(NULL, (SEC_CHAR*)UNISP_NAME_A, SECPKG_CRED_OUTBOUND, NULL, &sc, NULL, NULL, &cred, &ts);
    L("acquire a 0x%08lx", r);
    if (handshake_a(&c, "example.com", &cred) == SEC_E_OK) {
        r = FA->QueryContextAttributesA(&c.ctx, SECPKG_ATTR_STREAM_SIZES, &ss);
        L("stream sizes a 0x%08lx header %lu trailer %lu", r, ss.cbHeader, ss.cbTrailer);
        seal(&c, "HEAD / HTTP/1.1\r\nHost: example.com\r\n\r\n", 0);
        unseal(&c, resp, sizeof resp, 1, 0, &expired);
        status_line("head a", resp);
    }
    L("delete 0x%08lx", F->DeleteSecurityContext(&c.ctx));
    closesocket(c.s);
    F->FreeCredentialsHandle(&cred);

    L("== verification");
    verify_case("expired.badssl.com", SCH_CRED_NO_DEFAULT_CREDS);
    verify_case("expired.badssl.com", SCH_CRED_NO_DEFAULT_CREDS | SCH_CRED_MANUAL_CRED_VALIDATION);
    verify_case("self-signed.badssl.com", SCH_CRED_NO_DEFAULT_CREDS);
    verify_case("wrong.host.badssl.com", SCH_CRED_NO_DEFAULT_CREDS);
    verify_case("wrong.host.badssl.com", SCH_CRED_NO_DEFAULT_CREDS | SCH_CRED_NO_SERVERNAME_CHECK);
    verify_case("untrusted-root.badssl.com", SCH_CRED_NO_DEFAULT_CREDS);
    L("== done");
    CloseHandle(lg);
    return 0;
}
