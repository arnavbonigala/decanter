#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#include "host.h"
#include "k32.h"
#include <Security/SecureTransport.h>
#include <Security/Security.h>
#include <string.h>
#include <strings.h>

uint64_t y0_cert_chain_new(CFArrayRef certs);
uint64_t y0_cert_dup(uint64_t cert);
void y0_cert_chain_free(uint64_t cert);
uint64_t y0_thunk_for(const char* dll, const char* name);

#define SEC_E_OK 0u
#define SEC_I_CONTINUE_NEEDED 0x00090312u
#define SEC_I_CONTEXT_EXPIRED 0x00090317u
#define SEC_I_INCOMPLETE_CREDENTIALS 0x00090320u
#define SEC_I_RENEGOTIATE 0x00090321u
#define SEC_E_INSUFFICIENT_MEMORY 0x80090300u
#define SEC_E_INVALID_HANDLE 0x80090301u
#define SEC_E_UNSUPPORTED_FUNCTION 0x80090302u
#define SEC_E_INTERNAL_ERROR 0x80090304u
#define SEC_E_SECPKG_NOT_FOUND 0x80090305u
#define SEC_E_INVALID_TOKEN 0x80090308u
#define SEC_E_UNKNOWN_CREDENTIALS 0x8009030du
#define SEC_E_NO_CREDENTIALS 0x8009030eu
#define SEC_E_CONTEXT_EXPIRED 0x80090317u
#define SEC_E_INCOMPLETE_MESSAGE 0x80090318u
#define SEC_E_BUFFER_TOO_SMALL 0x80090321u
#define SEC_E_WRONG_PRINCIPAL 0x80090322u
#define SEC_E_UNTRUSTED_ROOT 0x80090325u
#define SEC_E_ILLEGAL_MESSAGE 0x80090326u
#define SEC_E_CERT_EXPIRED 0x80090328u
#define SEC_E_DECRYPT_FAILURE 0x80090330u
#define SEC_E_ALGORITHM_MISMATCH 0x80090331u
#define SEC_E_INVALID_PARAMETER 0x8009035du
#define CRYPT_E_REVOKED 0x80092010u
#define CRYPT_E_NO_REVOCATION_CHECK 0x80092012u
#define CRYPT_E_REVOCATION_OFFLINE 0x80092013u

#define SB_EMPTY 0
#define SB_DATA 1
#define SB_TOKEN 2
#define SB_MISSING 4
#define SB_EXTRA 5
#define SB_TRAILER 6
#define SB_HEADER 7
#define SB_ALERT 17
#define SB_ALPN 18

#define SCH_CRED_NO_SERVERNAME_CHECK 0x4
#define SCH_CRED_MANUAL_CRED_VALIDATION 0x8
#define SCH_CRED_NO_DEFAULT_CREDS 0x10
#define SCH_CRED_REVOCATION_CHECKS 0x700
#define SCH_CRED_IGNORE_NO_REVOCATION_CHECK 0x800
#define SCH_CRED_IGNORE_REVOCATION_OFFLINE 0x1000
#define SCH_CRED_REVOCATION_CHECK_CACHE_ONLY 0x4000
#define ISC_REQ_ALLOCATE_MEMORY 0x100
#define ISC_REQ_USE_SUPPLIED_CREDS 0x80
#define ISC_REQ_MANUAL_CRED_VALIDATION 0x80000
#define ISC_RET_MASK 0x9c19cu

#define CRED_MAGIC 0x43484353u
#define CTX_MAGIC 0x58544353u

typedef struct { uint32_t cb, type; uint8_t* pv; } secbuf;
typedef struct { uint32_t ver, n; secbuf* b; } secdesc;

static const char* const pkg_names[2] = { "Microsoft Unified Security Protocol Provider", "Schannel" };
static const char pkg_comment[] = "Schannel Security Package";

static void sspi_missing(const char* fn, uint64_t name, int wide) {
    char n[128] = "";
    if (name) for (int i = 0; i < 127; i++) { uint32_t ch = wide ? ((uint16_t*)name)[i] : ((uint8_t*)name)[i]; if (!ch) break; n[i] = ch < 128 ? (char)ch : '?'; }
    fprintf(stderr, "[y0] SSPI %s(%s): security package not available (only Schannel is implemented)\n", fn, n);
}
static void sspi_unimpl(const char* fn, const char* what) { fprintf(stderr, "[y0] Schannel %s: %s not implemented\n", fn, what); }
static int pkg_index(uint64_t name, int wide) {
    if (!name) return -1;
    char n[128];
    if (wide) k32_w2u((const uint16_t*)name, n, sizeof n);
    else snprintf(n, sizeof n, "%s", (const char*)name);
    for (int i = 0; i < 2; i++) if (!strcasecmp(n, pkg_names[i])) return i;
    return -1;
}
static uint8_t* pkg_info(int first, int count, int wide) {
    size_t sz = 32 * (size_t)count;
    for (int i = first; i < first + count; i++) sz += (strlen(pkg_names[i]) + sizeof pkg_comment + 2) * (wide ? 2 : 1);
    uint8_t* p = calloc(1, sz);
    uint8_t* s = p + 32 * count;
    for (int i = 0; i < count; i++) {
        uint8_t* e = p + 32 * i;
        *(uint32_t*)e = 0x4107b3;
        *(uint16_t*)(e + 4) = 1;
        *(uint16_t*)(e + 6) = 14;
        *(uint32_t*)(e + 8) = 24576;
        const char* str[2] = { pkg_names[first + i], pkg_comment };
        for (int k = 0; k < 2; k++) {
            *(uint8_t**)(e + 16 + 8 * k) = s;
            if (wide) { k32_u2w(str[k], (uint16_t*)s, strlen(str[k]) + 1); s += 2 * (strlen(str[k]) + 1); }
            else { strcpy((char*)s, str[k]); s += strlen(str[k]) + 1; }
        }
    }
    return p;
}
static void query_pkg(y0_ctx* c, int wide) {
    uint64_t* out = (uint64_t*)c->rdx;
    int i = pkg_index(c->rcx, wide);
    if (!out) { RET(c, SEC_E_INVALID_PARAMETER); return; }
    if (i < 0) { sspi_missing(wide ? "QuerySecurityPackageInfoW" : "QuerySecurityPackageInfoA", c->rcx, wide); RET(c, SEC_E_SECPKG_NOT_FOUND); return; }
    *out = (uint64_t)pkg_info(i, 1, wide);
    RET(c, SEC_E_OK);
}
static void h_QuerySecurityPackageInfoW(y0_ctx* c) { query_pkg(c, 1); }
static void h_QuerySecurityPackageInfoA(y0_ctx* c) { query_pkg(c, 0); }
static void enum_pkgs(y0_ctx* c, int wide) {
    if (!c->rcx || !c->rdx) { RET(c, SEC_E_INVALID_PARAMETER); return; }
    *(uint32_t*)c->rcx = 2;
    *(uint64_t*)c->rdx = (uint64_t)pkg_info(0, 2, wide);
    RET(c, SEC_E_OK);
}
static void h_EnumerateSecurityPackagesW(y0_ctx* c) { enum_pkgs(c, 1); }
static void h_EnumerateSecurityPackagesA(y0_ctx* c) { enum_pkgs(c, 0); }
static void h_FreeContextBuffer(y0_ctx* c) { free((void*)c->rcx); RET(c, SEC_E_OK); }

typedef struct {
    uint32_t magic, flags;
    SSLProtocol pmin, pmax;
    uint16_t min_bits, max_bits;
} cred_t;

static cred_t* cred_of(uint64_t h) {
    uint64_t* p = (uint64_t*)h;
    if (!p || !p[0] || p[1] != CRED_MAGIC) return NULL;
    cred_t* r = (cred_t*)p[0];
    return r->magic == CRED_MAGIC ? r : NULL;
}

static int protocols(uint32_t enabled, SSLProtocol* lo, SSLProtocol* hi) {
    static const struct { uint32_t bit; SSLProtocol p; } map[] = { { 0x80, kTLSProtocol1 }, { 0x200, kTLSProtocol11 }, { 0x800, kTLSProtocol12 } };
    int any = 0;
    for (int i = 0; i < 3; i++)
        if (enabled & (map[i].bit | map[i].bit >> 1)) { if (!any) *lo = map[i].p; *hi = map[i].p; any = 1; }
    return any;
}

static void acquire(y0_ctx* c, int wide) {
    uint32_t use = (uint32_t)c->r8;
    const uint8_t* auth = (const uint8_t*)ARG(c, 4);
    uint64_t* out = (uint64_t*)ARG(c, 7);
    uint64_t* expiry = (uint64_t*)ARG(c, 8);
    const char* fn = wide ? "AcquireCredentialsHandleW" : "AcquireCredentialsHandleA";
    if (pkg_index(c->rdx, wide) < 0) { sspi_missing(fn, c->rdx, wide); RET(c, SEC_E_SECPKG_NOT_FOUND); return; }
    if (!out) { RET(c, SEC_E_INVALID_PARAMETER); return; }
    if (!(use & 2)) { sspi_unimpl(fn, "server (inbound) credentials"); RET(c, SEC_E_NO_CREDENTIALS); return; }
    uint32_t flags = 0, enabled = 0, disabled = 0, ncreds = 0, minb = 0, maxb = 0;
    if (auth) {
        uint32_t ver = *(const uint32_t*)auth;
        if (ver == 4) {
            ncreds = *(const uint32_t*)(auth + 4);
            if (*(const uint32_t*)(auth + 40)) { sspi_unimpl(fn, "SCHANNEL_CRED palgSupportedAlgs"); RET(c, SEC_E_UNSUPPORTED_FUNCTION); return; }
            enabled = *(const uint32_t*)(auth + 56);
            minb = *(const uint32_t*)(auth + 60);
            maxb = *(const uint32_t*)(auth + 64);
            flags = *(const uint32_t*)(auth + 72);
        } else if (ver == 5) {
            ncreds = *(const uint32_t*)(auth + 8);
            flags = *(const uint32_t*)(auth + 52);
            uint32_t np = *(const uint32_t*)(auth + 56);
            const uint8_t* tp = *(const uint8_t* const*)(auth + 64);
            for (uint32_t i = 0; i < np && tp; i++, tp += 40) {
                if (*(const uint32_t*)tp) { sspi_unimpl(fn, "TLS_PARAMETERS scoped to ALPN ids"); RET(c, SEC_E_UNSUPPORTED_FUNCTION); return; }
                if (*(const uint32_t*)(tp + 20)) { sspi_unimpl(fn, "TLS_PARAMETERS pDisabledCrypto"); RET(c, SEC_E_UNSUPPORTED_FUNCTION); return; }
                disabled |= *(const uint32_t*)(tp + 16);
            }
        } else { RET(c, SEC_E_UNKNOWN_CREDENTIALS); return; }
    }
    if (ncreds) { sspi_unimpl(fn, "client certificates"); RET(c, SEC_E_NO_CREDENTIALS); return; }
    if (!enabled) enabled = 0x800 | 0x2000;
    enabled &= ~disabled;
    SSLProtocol lo, hi;
    if (!protocols(enabled, &lo, &hi)) { sspi_unimpl(fn, "TLS 1.3 without TLS 1.2 (SecureTransport tops out at TLS 1.2)"); RET(c, SEC_E_ALGORITHM_MISMATCH); return; }
    cred_t* cr = calloc(1, sizeof *cr);
    cr->magic = CRED_MAGIC;
    cr->flags = flags;
    cr->pmin = lo;
    cr->pmax = hi;
    cr->min_bits = (uint16_t)minb;
    cr->max_bits = (uint16_t)maxb;
    out[0] = (uint64_t)cr;
    out[1] = CRED_MAGIC;
    if (expiry) *expiry = 0x7fffffffffffffffull;
    RET(c, SEC_E_OK);
}
static void h_AcquireCredentialsHandleW(y0_ctx* c) { acquire(c, 1); }
static void h_AcquireCredentialsHandleA(y0_ctx* c) { acquire(c, 0); }
static void h_FreeCredentialsHandle(y0_ctx* c) {
    cred_t* cr = cred_of(c->rcx);
    if (!cr) { RET(c, SEC_E_INVALID_HANDLE); return; }
    cr->magic = 0;
    RET(c, SEC_E_OK);
}

typedef struct { uint16_t id; uint8_t cbc, hash, ecdhe; uint16_t bits; } suite_t;
static const suite_t suites[] = {
    { 0xc02c, 0, 3, 1, 256 }, { 0xc02b, 0, 2, 1, 128 }, { 0xc030, 0, 3, 1, 256 }, { 0xc02f, 0, 2, 1, 128 },
    { 0xc024, 1, 3, 1, 256 }, { 0xc023, 1, 2, 1, 128 }, { 0xc028, 1, 3, 1, 256 }, { 0xc027, 1, 2, 1, 128 },
    { 0xc00a, 1, 1, 1, 256 }, { 0xc009, 1, 1, 1, 128 }, { 0xc014, 1, 1, 1, 256 }, { 0xc013, 1, 1, 1, 128 },
    { 0x009d, 0, 3, 0, 256 }, { 0x009c, 0, 2, 0, 128 }, { 0x003d, 1, 2, 0, 256 }, { 0x003c, 1, 2, 0, 128 },
    { 0x0035, 1, 1, 0, 256 }, { 0x002f, 1, 1, 0, 128 },
};
static const suite_t* suite_of(uint16_t id) {
    for (size_t i = 0; i < sizeof suites / sizeof *suites; i++) if (suites[i].id == id) return &suites[i];
    return NULL;
}

typedef struct {
    uint32_t magic, cflags, req;
    int state, skip;
    SSLContextRef ssl;
    const uint8_t* in;
    size_t in_n, in_pos;
    uint8_t* out;
    size_t out_n, out_cap;
    char host[256];
    uint64_t cert;
    SecTrustRef trust;
    uint8_t* hs;
    size_t hs_n;
    int ccs;
    uint16_t curve;
    uint32_t key_bits;
    const suite_t* suite;
    SSLProtocol proto;
    uint32_t hdr, trl;
    int alpn_offered;
} sctx;

static sctx* ctx_of(uint64_t h) {
    uint64_t* p = (uint64_t*)h;
    if (!p || !p[0] || p[1] != CTX_MAGIC) return NULL;
    sctx* x = (sctx*)p[0];
    return x->magic == CTX_MAGIC ? x : NULL;
}

static OSStatus io_read(SSLConnectionRef ref, void* data, size_t* len) {
    sctx* x = (sctx*)ref;
    size_t want = *len, k = x->in_n - x->in_pos;
    if (k > want) k = want;
    memcpy(data, x->in + x->in_pos, k);
    x->in_pos += k;
    *len = k;
    return k < want ? errSSLWouldBlock : noErr;
}
static OSStatus io_write(SSLConnectionRef ref, const void* data, size_t* len) {
    sctx* x = (sctx*)ref;
    if (x->out_n + *len > x->out_cap) { x->out_cap = (x->out_n + *len) * 2 + 4096; x->out = realloc(x->out, x->out_cap); }
    memcpy(x->out + x->out_n, data, *len);
    x->out_n += *len;
    return noErr;
}

static secbuf* find_buf(secdesc* d, uint32_t type) {
    for (uint32_t i = 0; d && i < d->n; i++) if ((d->b[i].type & 0x0fffffff) == type) return &d->b[i];
    return NULL;
}

static uint32_t records(const uint8_t* p, size_t n, size_t* done, size_t* missing, int one) {
    size_t off = 0;
    while (n - off >= 5) {
        if (p[off] < 20 || p[off] > 23 || p[off + 1] != 3) return SEC_E_INVALID_TOKEN;
        size_t l = 5 + ((size_t)p[off + 3] << 8 | p[off + 4]);
        if (l > 5 + 16384 + 2048) return SEC_E_ILLEGAL_MESSAGE;
        if (n - off < l) break;
        off += l;
        if (one) break;
    }
    *done = off;
    if (off) return SEC_E_OK;
    *missing = n < 5 ? 5 - n : 5 + ((size_t)p[3] << 8 | p[4]) - n;
    return SEC_E_INCOMPLETE_MESSAGE;
}

static void sniff(sctx* x, const uint8_t* p, size_t n) {
    for (size_t off = 0; off + 5 <= n && !x->ccs;) {
        size_t l = (size_t)p[off + 3] << 8 | p[off + 4];
        if (p[off] == 20) x->ccs = 1;
        else if (p[off] == 22) {
            x->hs = realloc(x->hs, x->hs_n + l);
            memcpy(x->hs + x->hs_n, p + off + 5, l);
            x->hs_n += l;
        }
        off += 5 + l;
    }
    for (size_t o = 0; o + 4 <= x->hs_n;) {
        size_t l = (size_t)x->hs[o + 1] << 16 | (size_t)x->hs[o + 2] << 8 | x->hs[o + 3];
        if (o + 4 + l > x->hs_n) break;
        if (x->hs[o] == 12 && l >= 3 && x->hs[o + 4] == 3) x->curve = (uint16_t)(x->hs[o + 5] << 8 | x->hs[o + 6]);
        o += 4 + l;
    }
}

static uint32_t map_err(const char* fn, OSStatus s) {
    uint32_t r;
    switch (s) {
    case errSSLClosedGraceful: case errSSLClosedAbort: case errSSLClosedNoNotify: r = SEC_E_CONTEXT_EXPIRED; break;
    case errSSLNegotiation: case errSSLPeerHandshakeFail: case errSSLPeerProtocolVersion: case errSSLPeerInsufficientSecurity: case errSSLBadCipherSuite: r = SEC_E_ALGORITHM_MISMATCH; break;
    case errSSLDecryptionFail: case errSSLBadRecordMac: case errSSLPeerBadRecordMac: case errSSLPeerDecryptionFail: r = SEC_E_DECRYPT_FAILURE; break;
    case errSSLInternal: case errSSLCrypto: case errSSLBadConfiguration: r = SEC_E_INTERNAL_ERROR; break;
    default: r = SEC_E_ILLEGAL_MESSAGE; break;
    }
    fprintf(stderr, "[y0] Schannel %s: SecureTransport error %d -> 0x%08x\n", fn, (int)s, r);
    return r;
}

static uint32_t trust_error(CFErrorRef e, uint32_t cflags) {
    CFIndex code = e ? CFErrorGetCode(e) : 0;
    if (code == errSecCertificateExpired || code == errSecCertificateNotValidYet) return SEC_E_CERT_EXPIRED;
    if (code == errSecHostNameMismatch) return SEC_E_WRONG_PRINCIPAL;
    if (code == errSecCertificateRevoked) return CRYPT_E_REVOKED;
    if (code == errSecIncompleteCertRevocationCheck || code == errSecOCSPNotTrustedToAnchor)
        return cflags & SCH_CRED_IGNORE_NO_REVOCATION_CHECK ? CRYPT_E_REVOCATION_OFFLINE : CRYPT_E_NO_REVOCATION_CHECK;
    return SEC_E_UNTRUSTED_ROOT;
}

static uint32_t server_auth(sctx* x) {
    if (x->trust) CFRelease(x->trust);
    x->trust = NULL;
    if (SSLCopyPeerTrust(x->ssl, &x->trust) != noErr || !x->trust) return SEC_E_INTERNAL_ERROR;
    CFIndex n = SecTrustGetCertificateCount(x->trust);
    CFMutableArrayRef certs = CFArrayCreateMutable(NULL, n, &kCFTypeArrayCallBacks);
    for (CFIndex i = 0; i < n; i++) CFArrayAppendValue(certs, SecTrustGetCertificateAtIndex(x->trust, i));
    if (x->cert) y0_cert_chain_free(x->cert);
    x->cert = y0_cert_chain_new(certs);
    CFRelease(certs);
    SecKeyRef key = SecTrustCopyKey(x->trust);
    if (key) {
        CFDictionaryRef a = SecKeyCopyAttributes(key);
        CFNumberRef bits = a ? CFDictionaryGetValue(a, kSecAttrKeySizeInBits) : NULL;
        if (bits) CFNumberGetValue(bits, kCFNumberSInt32Type, &x->key_bits);
        if (a) CFRelease(a);
        CFRelease(key);
    }
    if ((x->cflags & SCH_CRED_MANUAL_CRED_VALIDATION) || (x->req & ISC_REQ_MANUAL_CRED_VALIDATION)) return SEC_E_OK;
    CFStringRef host = x->host[0] && !(x->cflags & SCH_CRED_NO_SERVERNAME_CHECK) ? CFStringCreateWithCString(NULL, x->host, kCFStringEncodingUTF8) : NULL;
    SecPolicyRef ssl = SecPolicyCreateSSL(true, host);
    if (host) CFRelease(host);
    SecTrustSetPolicies(x->trust, ssl);
    CFErrorRef e = NULL;
    uint32_t r = SecTrustEvaluateWithError(x->trust, &e) ? SEC_E_OK : trust_error(e, x->cflags);
    if (!r && (x->cflags & SCH_CRED_REVOCATION_CHECKS)) {
        static int told;
        if (!told++) fprintf(stderr, "[y0] Schannel: revocation checks use OCSP and the system revocation cache; CRL distribution points are not fetched\n");
        SecPolicyRef rev = SecPolicyCreateRevocation(kSecRevocationUseAnyAvailableMethod | (x->cflags & SCH_CRED_REVOCATION_CHECK_CACHE_ONLY ? kSecRevocationNetworkAccessDisabled : 0));
        const void* both[2] = { ssl, rev };
        CFArrayRef pols = CFArrayCreate(NULL, both, 2, &kCFTypeArrayCallBacks);
        SecTrustSetPolicies(x->trust, pols);
        CFRelease(pols);
        CFRelease(rev);
        r = SecTrustEvaluateWithError(x->trust, &e) ? SEC_E_OK : trust_error(e, x->cflags);
    }
    CFRelease(ssl);
    if (e) CFRelease(e);
    return r;
}

static void finish_handshake(sctx* x) {
    SSLCipherSuite cs = 0;
    SSLGetNegotiatedCipher(x->ssl, &cs);
    SSLGetNegotiatedProtocolVersion(x->ssl, &x->proto);
    x->suite = suite_of((uint16_t)cs);
    static const uint32_t mac[4] = { 0, 20, 32, 48 };
    if (!x->suite || !x->suite->cbc) { x->hdr = 13; x->trl = 16; }
    else { x->hdr = x->proto >= kTLSProtocol11 ? 21 : 5; x->trl = mac[x->suite->hash] + 16; }
    free(x->hs);
    x->hs = NULL;
    x->hs_n = 0;
    x->state = 1;
}

static uint32_t give(secdesc* d, uint32_t type, sctx* x, int alloc) {
    secbuf* b = find_buf(d, type);
    if (!b && alloc && x->out_n && (b = find_buf(d, SB_EMPTY))) b->type = type;
    if (!b) return x->out_n ? SEC_E_INVALID_TOKEN : SEC_E_OK;
    if (alloc) {
        b->pv = x->out_n ? malloc(x->out_n) : NULL;
        if (x->out_n) memcpy(b->pv, x->out, x->out_n);
    } else {
        if (b->cb < x->out_n) return SEC_E_INSUFFICIENT_MEMORY;
        if (x->out_n) memcpy(b->pv, x->out, x->out_n);
    }
    b->cb = (uint32_t)x->out_n;
    return SEC_E_OK;
}

static uint32_t handshake(sctx* x) {
    for (;;) {
        OSStatus s = SSLHandshake(x->ssl);
        if (s == errSSLServerAuthCompleted) { uint32_t e = server_auth(x); if (e) return e; continue; }
        if (s == errSSLClientCertRequested) {
            if ((x->cflags & SCH_CRED_NO_DEFAULT_CREDS) && !(x->req & ISC_REQ_USE_SUPPLIED_CREDS)) return SEC_I_INCOMPLETE_CREDENTIALS;
            continue;
        }
        if (s == errSSLWouldBlock) return SEC_I_CONTINUE_NEEDED;
        if (s == noErr) { finish_handshake(x); return SEC_E_OK; }
        return map_err("InitializeSecurityContext", s);
    }
}

static uint32_t renegotiate(sctx* x) {
    uint8_t tmp[18432];
    for (;;) {
        size_t got = 0;
        OSStatus s = SSLRead(x->ssl, tmp, sizeof tmp, &got);
        if (got) { fprintf(stderr, "[y0] Schannel InitializeSecurityContext: application data during renegotiation is not implemented\n"); return SEC_E_INTERNAL_ERROR; }
        if (s == errSSLWouldBlock) break;
        if (s != noErr) return map_err("InitializeSecurityContext", s);
    }
    SSLSessionState st = kSSLConnected;
    SSLGetSessionState(x->ssl, &st);
    return st == kSSLHandshake ? SEC_I_CONTINUE_NEEDED : SEC_E_OK;
}

static sctx* ctx_new(cred_t* cr, uint64_t target, int wide, uint32_t req, secdesc* in) {
    sctx* x = calloc(1, sizeof *x);
    x->magic = CTX_MAGIC;
    x->cflags = cr->flags;
    x->req = req;
    if (target) {
        if (wide) k32_w2u((const uint16_t*)target, x->host, sizeof x->host);
        else snprintf(x->host, sizeof x->host, "%s", (const char*)target);
    }
    x->ssl = SSLCreateContext(NULL, kSSLClientSide, kSSLStreamType);
    SSLSetIOFuncs(x->ssl, io_read, io_write);
    SSLSetConnection(x->ssl, x);
    SSLSetProtocolVersionMin(x->ssl, cr->pmin);
    SSLSetProtocolVersionMax(x->ssl, cr->pmax);
    SSLSetSessionOption(x->ssl, kSSLSessionOptionBreakOnServerAuth, true);
    SSLSetSessionOption(x->ssl, kSSLSessionOptionBreakOnCertRequested, true);
    SSLSetSessionOption(x->ssl, kSSLSessionOptionSendOneByteRecord, false);
    SSLSetSessionOption(x->ssl, kSSLSessionOptionAllowRenegotiation, true);
    if (x->host[0]) SSLSetPeerDomainName(x->ssl, x->host, strlen(x->host));
    size_t n = 0;
    SSLGetNumberSupportedCiphers(x->ssl, &n);
    SSLCipherSuite* all = calloc(n ? n : 1, sizeof *all);
    SSLGetSupportedCiphers(x->ssl, all, &n);
    size_t k = 0;
    for (size_t i = 0; i < n; i++) {
        const suite_t* s = suite_of((uint16_t)all[i]);
        if (s && (!cr->min_bits || s->bits >= cr->min_bits) && (!cr->max_bits || s->bits <= cr->max_bits)) all[k++] = all[i];
    }
    SSLSetEnabledCiphers(x->ssl, all, k);
    free(all);
    secbuf* ap = find_buf(in, SB_ALPN);
    if (ap && ap->pv && ap->cb >= 4) {
        CFMutableArrayRef protos = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
        const uint8_t* p = ap->pv;
        size_t total = 4 + *(const uint32_t*)p, off = 4;
        if (total > ap->cb) total = ap->cb;
        while (off + 6 <= total) {
            uint32_t ext = *(const uint32_t*)(p + off);
            size_t ln = *(const uint16_t*)(p + off + 4), q = off + 6;
            if (q + ln > total) break;
            while (ext == 2 && q < off + 6 + ln) {
                size_t pl = p[q++];
                if (q + pl > off + 6 + ln) break;
                CFStringRef s = CFStringCreateWithBytes(NULL, p + q, (CFIndex)pl, kCFStringEncodingASCII, false);
                if (s) { CFArrayAppendValue(protos, s); CFRelease(s); }
                q += pl;
            }
            off += 6 + ln;
        }
        if (CFArrayGetCount(protos)) { SSLSetALPNProtocols(x->ssl, protos); x->alpn_offered = 1; }
        CFRelease(protos);
    }
    return x;
}

static void isc(y0_ctx* c, int wide) {
    uint32_t req = (uint32_t)c->r9;
    secdesc* in = (secdesc*)ARG(c, 6);
    uint64_t* nh = (uint64_t*)ARG(c, 8);
    secdesc* out = (secdesc*)ARG(c, 9);
    uint32_t* attrs = (uint32_t*)ARG(c, 10);
    uint64_t* expiry = (uint64_t*)ARG(c, 11);
    int alloc = (req & ISC_REQ_ALLOCATE_MEMORY) != 0;
    sctx* x;
    uint32_t r;
    for (uint32_t i = 0; out && i < out->n; i++) if (alloc && ((out->b[i].type & 0x0fffffff) == SB_TOKEN || (out->b[i].type & 0x0fffffff) == SB_ALERT)) { out->b[i].pv = NULL; out->b[i].cb = 0; }
    if (!c->rdx) {
        cred_t* cr = cred_of(c->rcx);
        if (!cr) { RET(c, SEC_E_INVALID_HANDLE); return; }
        if (!nh) { RET(c, SEC_E_INVALID_PARAMETER); return; }
        x = ctx_new(cr, c->r8, wide, req, in);
        nh[0] = (uint64_t)x;
        nh[1] = CTX_MAGIC;
        x->out_n = 0;
        x->in = NULL;
        x->in_n = x->in_pos = 0;
        r = handshake(x);
    } else {
        x = ctx_of(c->rdx);
        if (!x) { RET(c, SEC_E_INVALID_HANDLE); return; }
        if (nh) { nh[0] = (uint64_t)x; nh[1] = CTX_MAGIC; }
        x->req = req;
        x->out_n = 0;
        if (x->state == 2) {
            SSLClose(x->ssl);
            x->state = 3;
            r = give(out, SB_TOKEN, x, alloc);
            if (attrs) *attrs = req & ISC_RET_MASK;
            RET(c, r);
            return;
        }
        if (x->state == 3) { RET(c, SEC_E_CONTEXT_EXPIRED); return; }
        secbuf* tok = find_buf(in, SB_TOKEN);
        if (!tok || (!tok->pv && tok->cb)) { RET(c, SEC_E_INVALID_TOKEN); return; }
        const uint8_t* p = tok->pv;
        size_t n = tok->cb, skip = (size_t)x->skip < n ? (size_t)x->skip : n, done = 0, missing = 0;
        x->skip = 0;
        r = n - skip ? records(p + skip, n - skip, &done, &missing, 0) : SEC_E_OK;
        if (r == SEC_E_INCOMPLETE_MESSAGE) {
            x->skip = (int)skip;
            secbuf* e = in->n > 1 && (in->b[1].type & 0x0fffffff) == SB_EMPTY ? &in->b[1] : NULL;
            if (e) { e->type = SB_MISSING; e->cb = (uint32_t)missing; }
            RET(c, r);
            return;
        }
        if (r) { RET(c, r); return; }
        if (x->state == 0) sniff(x, p + skip, done);
        x->in = p + skip;
        x->in_n = done;
        x->in_pos = 0;
        r = x->state == 0 ? handshake(x) : renegotiate(x);
        size_t used = skip + x->in_pos;
        x->in = NULL;
        if (r == SEC_I_INCOMPLETE_CREDENTIALS) x->skip = (int)used;
        else if (used < n && (r == SEC_E_OK || r == SEC_I_CONTINUE_NEEDED)) {
            secbuf* e = in->n > 1 ? &in->b[1] : NULL;
            if (e && (e->type & 0x0fffffff) == SB_EMPTY) { e->type = SB_EXTRA; e->cb = (uint32_t)(n - used); }
        }
    }
    if (r & 0x80000000u) {
        if (x->out_n) give(out, SB_ALERT, x, alloc);
    } else {
        uint32_t g = give(out, SB_TOKEN, x, alloc);
        if (g) r = g;
    }
    if (attrs) *attrs = req & ISC_RET_MASK;
    if (r == SEC_E_OK && expiry && x->cert) *expiry = *(uint64_t*)(*(uint8_t**)(x->cert + 24) + 72);
    RET(c, r);
}
static void h_InitializeSecurityContextW(y0_ctx* c) { isc(c, 1); }
static void h_InitializeSecurityContextA(y0_ctx* c) { isc(c, 0); }

static void h_DeleteSecurityContext(y0_ctx* c) {
    sctx* x = ctx_of(c->rcx);
    if (!x) { RET(c, SEC_E_INVALID_HANDLE); return; }
    x->magic = 0;
    CFRelease(x->ssl);
    if (x->trust) CFRelease(x->trust);
    y0_cert_chain_free(x->cert);
    free(x->out);
    free(x->hs);
    RET(c, SEC_E_OK);
}

static void h_ApplyControlToken(y0_ctx* c) {
    sctx* x = ctx_of(c->rcx);
    if (!x) { RET(c, SEC_E_INVALID_HANDLE); return; }
    secbuf* b = find_buf((secdesc*)c->rdx, SB_TOKEN);
    if (!b || !b->pv || b->cb < 4) { RET(c, SEC_E_INVALID_TOKEN); return; }
    uint32_t type = *(uint32_t*)b->pv;
    if (type != 1) {
        fprintf(stderr, "[y0] Schannel ApplyControlToken: control token type %u not implemented (only SCHANNEL_SHUTDOWN)\n", type);
        RET(c, SEC_E_UNSUPPORTED_FUNCTION);
        return;
    }
    if (x->state < 3) x->state = 2;
    RET(c, SEC_E_OK);
}

static void h_EncryptMessage(y0_ctx* c) {
    sctx* x = ctx_of(c->rcx);
    if (!x) { RET(c, SEC_E_INVALID_HANDLE); return; }
    if (x->state != 1) { RET(c, SEC_E_CONTEXT_EXPIRED); return; }
    secdesc* d = (secdesc*)c->r8;
    secbuf *h = find_buf(d, SB_HEADER), *b = find_buf(d, SB_DATA), *t = find_buf(d, SB_TRAILER);
    if (!h || !b || !t || (!b->pv && b->cb)) { RET(c, SEC_E_INVALID_TOKEN); return; }
    if (h->cb < x->hdr || t->cb < x->trl || b->cb > 16384) { RET(c, SEC_E_BUFFER_TOO_SMALL); return; }
    x->out_n = 0;
    size_t w = 0;
    OSStatus s = b->cb ? SSLWrite(x->ssl, b->pv, b->cb, &w) : noErr;
    if (s != noErr) { RET(c, map_err("EncryptMessage", s)); return; }
    if (w != b->cb || (b->cb && (x->out_n < x->hdr + b->cb || x->out_n - x->hdr - b->cb > t->cb))) {
        fprintf(stderr, "[y0] Schannel EncryptMessage: unexpected record layout (%zu bytes for %u)\n", x->out_n, b->cb);
        RET(c, SEC_E_INTERNAL_ERROR);
        return;
    }
    if (!b->cb) { h->cb = 0; t->cb = 0; RET(c, SEC_E_OK); return; }
    memcpy(h->pv, x->out, x->hdr);
    memcpy(b->pv, x->out + x->hdr, b->cb);
    memcpy(t->pv, x->out + x->hdr + b->cb, x->out_n - x->hdr - b->cb);
    h->cb = x->hdr;
    t->cb = (uint32_t)(x->out_n - x->hdr - b->cb);
    RET(c, SEC_E_OK);
}

static void h_DecryptMessage(y0_ctx* c) {
    sctx* x = ctx_of(c->rcx);
    if (!x) { RET(c, SEC_E_INVALID_HANDLE); return; }
    secdesc* d = (secdesc*)c->rdx;
    if (c->r9) *(uint32_t*)c->r9 = 0;
    secbuf* db = find_buf(d, SB_DATA);
    if (!db || !db->pv || d->n < 4) { RET(c, SEC_E_INVALID_TOKEN); return; }
    if (x->state == 0) { RET(c, SEC_E_INVALID_HANDLE); return; }
    uint8_t* p = db->pv;
    size_t n = db->cb, done = 0, missing = 0;
    uint32_t r = records(p, n, &done, &missing, 1);
    if (r == SEC_E_INCOMPLETE_MESSAGE) {
        secbuf* e = find_buf(d, SB_EMPTY);
        if (e) { e->type = SB_MISSING; e->cb = (uint32_t)missing; }
        RET(c, r);
        return;
    }
    if (r) { RET(c, r); return; }
    secbuf* b = d->b;
    size_t plain = 0;
    if (x->state == 3) r = SEC_I_CONTEXT_EXPIRED;
    else if (p[0] == 22) { r = SEC_I_RENEGOTIATE; done = 0; }
    else {
        x->in = p;
        x->in_n = done;
        x->in_pos = 0;
        x->out_n = 0;
        uint8_t tmp[18432];
        OSStatus s = SSLRead(x->ssl, tmp, sizeof tmp, &plain);
        x->in = NULL;
        if (plain > done - x->hdr) plain = 0, s = errSSLInternal;
        if (plain) memmove(p + x->hdr, tmp, plain);
        if (s == errSSLClosedGraceful) { r = SEC_I_CONTEXT_EXPIRED; x->state = 3; }
        else if (s != noErr && s != errSSLWouldBlock) { RET(c, map_err("DecryptMessage", s)); return; }
    }
    uint32_t hl = plain ? x->hdr : 0;
    b[0] = (secbuf){ hl, SB_HEADER, p };
    b[1] = (secbuf){ (uint32_t)plain, SB_DATA, plain ? p + hl : NULL };
    b[2] = (secbuf){ (uint32_t)(done - hl - plain), SB_TRAILER, p + hl + plain };
    b[3] = done < n ? (secbuf){ (uint32_t)(n - done), SB_EXTRA, p + done } : (secbuf){ 0, SB_EMPTY, NULL };
    if (!plain) b[0].cb = (uint32_t)done, b[2].cb = 0;
    RET(c, r);
}

static void put_u32s(uint8_t* o, const uint32_t* v, int n) { memcpy(o, v, 4 * (size_t)n); }
static void qca(y0_ctx* c, int wide) {
    sctx* x = ctx_of(c->rcx);
    uint32_t attr = (uint32_t)c->rdx;
    uint8_t* o = (uint8_t*)c->r8;
    if (!x) { RET(c, SEC_E_INVALID_HANDLE); return; }
    if (!o) { RET(c, SEC_E_INVALID_PARAMETER); return; }
    if (attr == 0x53) {
        if (!x->cert) { *(uint64_t*)o = 0; RET(c, SEC_E_INVALID_HANDLE); return; }
        *(uint64_t*)o = y0_cert_dup(x->cert);
        RET(c, SEC_E_OK);
        return;
    }
    if (x->state == 0 && (attr == 4 || attr == 0x5a || attr == 35)) { RET(c, SEC_E_INVALID_HANDLE); return; }
    if (attr == 4) {
        uint32_t v[5] = { x->hdr, x->trl, 16384, 4, 16 };
        put_u32s(o, v, 5);
        RET(c, SEC_E_OK);
        return;
    }
    if (attr == 0x5a) {
        static const uint32_t hash_alg[4] = { 0, 0x8004, 0x800c, 0x800d }, hash_bits[4] = { 0, 160, 256, 384 };
        uint32_t proto = x->proto == kTLSProtocol12 ? 0x800 : x->proto == kTLSProtocol11 ? 0x200 : x->proto == kTLSProtocol1 ? 0x80 : 0;
        const suite_t* s = x->suite;
        uint32_t curve = x->curve == 23 ? 256 : x->curve == 24 ? 384 : x->curve == 25 ? 521 : x->curve == 29 ? 255 : x->curve == 30 ? 448 : 0;
        uint32_t v[7] = { proto, s ? (s->bits == 256 ? 0x6610 : 0x660e) : 0, s ? s->bits : 0, s ? hash_alg[s->hash] : 0, s && s->cbc ? hash_bits[s->hash] : 0,
                          s ? (s->ecdhe ? 0xae06 : 0xa400) : 0, s ? (s->ecdhe ? curve : x->key_bits) : 0 };
        put_u32s(o, v, 7);
        RET(c, SEC_E_OK);
        return;
    }
    if (attr == 35) {
        memset(o, 0, 264);
        CFArrayRef a = NULL;
        if (x->alpn_offered && SSLCopyALPNProtocols(x->ssl, &a) == noErr && a && CFArrayGetCount(a)) {
            char id[256] = "";
            CFStringGetCString(CFArrayGetValueAtIndex(a, 0), id, sizeof id, kCFStringEncodingASCII);
            *(uint32_t*)o = 1;
            *(uint32_t*)(o + 4) = 2;
            o[8] = (uint8_t)strlen(id);
            memcpy(o + 9, id, o[8]);
        }
        if (a) CFRelease(a);
        RET(c, SEC_E_OK);
        return;
    }
    fprintf(stderr, "[y0] Schannel QueryContextAttributes%c: attribute 0x%x not implemented\n", wide ? 'W' : 'A', attr);
    RET(c, SEC_E_UNSUPPORTED_FUNCTION);
}
static void h_QueryContextAttributesW(y0_ctx* c) { qca(c, 1); }
static void h_QueryContextAttributesA(y0_ctx* c) { qca(c, 0); }

#define SSPI_UNIMPL(n) static void h_##n(y0_ctx* c) { sspi_unimpl(#n, "this entry point"); RET(c, SEC_E_UNSUPPORTED_FUNCTION); }
SSPI_UNIMPL(QueryCredentialsAttributesW) SSPI_UNIMPL(QueryCredentialsAttributesA) SSPI_UNIMPL(AcceptSecurityContext) SSPI_UNIMPL(CompleteAuthToken)
SSPI_UNIMPL(ImpersonateSecurityContext) SSPI_UNIMPL(RevertSecurityContext) SSPI_UNIMPL(MakeSignature) SSPI_UNIMPL(VerifySignature)
SSPI_UNIMPL(ExportSecurityContext) SSPI_UNIMPL(ImportSecurityContextW) SSPI_UNIMPL(ImportSecurityContextA) SSPI_UNIMPL(QuerySecurityContextToken)
SSPI_UNIMPL(AddCredentialsW) SSPI_UNIMPL(AddCredentialsA)

static uint64_t sspi_table(int wide) {
    static uint64_t tab[2][28];
    uint64_t* t = tab[wide];
    if (t[0]) return (uint64_t)t;
    static const char* nw[26] = { "EnumerateSecurityPackagesW", "QueryCredentialsAttributesW", "AcquireCredentialsHandleW", "FreeCredentialsHandle", 0,
        "InitializeSecurityContextW", "AcceptSecurityContext", "CompleteAuthToken", "DeleteSecurityContext", "ApplyControlToken", "QueryContextAttributesW",
        "ImpersonateSecurityContext", "RevertSecurityContext", "MakeSignature", "VerifySignature", "FreeContextBuffer", "QuerySecurityPackageInfoW", 0, 0,
        "ExportSecurityContext", "ImportSecurityContextW", "AddCredentialsW", 0, "QuerySecurityContextToken", "EncryptMessage", "DecryptMessage" };
    for (int i = 0; i < 26; i++) {
        if (!nw[i]) continue;
        char nm[64];
        snprintf(nm, sizeof nm, "%s", nw[i]);
        size_t l = strlen(nm);
        if (!wide && nm[l - 1] == 'W') nm[l - 1] = 'A';
        t[1 + i] = y0_thunk_for("secur32", nm);
    }
    t[0] = 1;
    return (uint64_t)t;
}
static void h_InitSecurityInterfaceW(y0_ctx* c) { RET(c, sspi_table(1)); }
static void h_InitSecurityInterfaceA(y0_ctx* c) { RET(c, sspi_table(0)); }

#define X(n) { "secur32", #n, h_##n }, { "sspicli", #n, h_##n },
const y0_export y0_schannel_exports[] = {
    X(InitSecurityInterfaceW) X(InitSecurityInterfaceA) X(EnumerateSecurityPackagesW) X(EnumerateSecurityPackagesA) X(QuerySecurityPackageInfoW)
    X(QuerySecurityPackageInfoA) X(AcquireCredentialsHandleW) X(AcquireCredentialsHandleA) X(FreeContextBuffer) X(FreeCredentialsHandle)
    X(QueryCredentialsAttributesW) X(QueryCredentialsAttributesA) X(InitializeSecurityContextW) X(InitializeSecurityContextA) X(AcceptSecurityContext)
    X(CompleteAuthToken) X(DeleteSecurityContext) X(ApplyControlToken) X(QueryContextAttributesW) X(QueryContextAttributesA) X(ImpersonateSecurityContext)
    X(RevertSecurityContext) X(MakeSignature) X(VerifySignature) X(ExportSecurityContext) X(ImportSecurityContextW) X(ImportSecurityContextA)
    X(QuerySecurityContextToken) X(EncryptMessage) X(DecryptMessage) X(AddCredentialsW) X(AddCredentialsA)
};
const size_t y0_schannel_nexports = sizeof y0_schannel_exports / sizeof *y0_schannel_exports;
