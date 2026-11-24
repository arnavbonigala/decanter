#include "host.h"
#include "k32.h"
#define COMMON_DIGEST_FOR_OPENSSL
#include <CommonCrypto/CommonDigest.h>
#include <Security/Security.h>
#include <ctype.h>
#include <pthread.h>
#include <string.h>
#include <time.h>

#define E_NOT_FOUND 0x80092004u
#define E_EXISTS 0x80092005u
#define E_BADTAG 0x8009310bu
#define E_INVALIDARG 0x80070057u
#define ERROR_MORE_DATA 234

typedef struct { const uint8_t* p; size_t n; } der;
typedef struct store_t store_t;
typedef struct {
    uint32_t enc, pad0;
    uint8_t* pb;
    uint32_t cb, pad1;
    uint8_t* info;
    store_t* store;
    int refs;
    SecCertificateRef sec;
    uint8_t* arena;
    size_t used, cap;
    der issuer, subject, exts;
    uint8_t* pb0;
    uint32_t cb0;
} cctx;
struct store_t {
    uint32_t magic;
    int refs;
    pthread_mutex_t lk;
    cctx** v;
    int n, cap;
    int persistent;
};
#define STORE_MAGIC 0x53543332u
static pthread_mutex_t glk = PTHREAD_MUTEX_INITIALIZER;

static int rd(der* d, uint8_t* tag, der* val, der* whole) {
    if (d->n < 2) return 0;
    const uint8_t* s = d->p;
    size_t i = 1, len = s[i++];
    if (len & 0x80) {
        size_t k = len & 0x7f;
        if (!k || k > 4 || i + k > d->n) return 0;
        len = 0;
        while (k--) len = (len << 8) | s[i++];
    }
    if (i + len > d->n) return 0;
    if (tag) *tag = s[0];
    if (val) { val->p = s + i; val->n = len; }
    if (whole) { whole->p = s; whole->n = i + len; }
    d->p += i + len;
    d->n -= i + len;
    return 1;
}

static void* ar(cctx* c, size_t n) {
    n = (n + 7) & ~7ul;
    if (c->used + n > c->cap) {
        size_t cap = c->cap * 2 + n + 4096;
        uint8_t* a = calloc(1, cap);
        c->arena = a;
        c->used = 0;
        c->cap = cap;
    }
    void* r = c->arena + c->used;
    c->used += n;
    return r;
}

static char* oid_str(cctx* c, der v) {
    char b[256];
    int k = 0;
    uint64_t acc = 0;
    for (size_t i = 0; i < v.n && k < 230; i++) {
        acc = (acc << 7) | (v.p[i] & 0x7f);
        if (v.p[i] & 0x80) continue;
        if (!k) k += snprintf(b, sizeof b, "%llu.%llu", (unsigned long long)(acc < 80 ? acc / 40 : 2), (unsigned long long)(acc < 80 ? acc % 40 : acc - 80));
        else k += snprintf(b + k, sizeof b - k, ".%llu", (unsigned long long)acc);
        acc = 0;
    }
    b[k] = 0;
    char* s = ar(c, (size_t)k + 1);
    memcpy(s, b, (size_t)k + 1);
    return s;
}

static uint8_t* dup_bytes(cctx* c, der v) {
    uint8_t* p = ar(c, v.n ? v.n : 1);
    memcpy(p, v.p, v.n);
    return p;
}

static uint64_t der_time(der v, uint8_t tag) {
    char s[32] = { 0 };
    if (v.n >= sizeof s) return 0;
    memcpy(s, v.p, v.n);
    struct tm t = { 0 };
    const char* q = s;
    if (tag == 0x17) {
        int yy = (q[0] - '0') * 10 + (q[1] - '0');
        t.tm_year = (yy < 50 ? 2000 + yy : 1900 + yy) - 1900;
        q += 2;
    } else {
        t.tm_year = atoi((char[]){ q[0], q[1], q[2], q[3], 0 }) - 1900;
        q += 4;
    }
    int f[5] = { 0 };
    for (int i = 0; i < 5 && q[0] >= '0' && q[0] <= '9'; i++, q += 2) f[i] = (q[0] - '0') * 10 + (q[1] - '0');
    t.tm_mon = f[0] - 1;
    t.tm_mday = f[1];
    t.tm_hour = f[2];
    t.tm_min = f[3];
    t.tm_sec = f[4];
    return ((uint64_t)timegm(&t) + 11644473600ull) * 10000000ull;
}

static void put_alg(cctx* c, uint8_t* at, der seq) {
    der in = seq, oid, rest;
    uint8_t tag;
    if (!rd(&in, &tag, &oid, NULL)) return;
    *(char**)at = oid_str(c, oid);
    if (in.n && rd(&in, NULL, NULL, &rest)) {
        *(uint32_t*)(at + 8) = (uint32_t)rest.n;
        *(uint8_t**)(at + 16) = dup_bytes(c, rest);
    }
}

static int parse_cert(cctx* c) {
    der all = { c->pb, c->cb }, cert, tbs;
    uint8_t tag;
    if (!rd(&all, &tag, &cert, NULL) || tag != 0x30) return 0;
    if (!rd(&cert, &tag, &tbs, NULL) || tag != 0x30) return 0;
    uint8_t* ci = ar(c, 208);
    c->info = ci;
    der v, w;
    if (tbs.n && tbs.p[0] == 0xa0) {
        rd(&tbs, NULL, &v, NULL);
        der iv = v, num;
        if (rd(&iv, NULL, &num, NULL) && num.n) *(uint32_t*)ci = num.p[num.n - 1];
    }
    if (!rd(&tbs, &tag, &v, NULL) || tag != 0x02) return 0;
    uint8_t* sn = ar(c, v.n ? v.n : 1);
    for (size_t i = 0; i < v.n; i++) sn[i] = v.p[v.n - 1 - i];
    *(uint32_t*)(ci + 8) = (uint32_t)v.n;
    *(uint8_t**)(ci + 16) = sn;
    if (!rd(&tbs, &tag, &v, NULL) || tag != 0x30) return 0;
    put_alg(c, ci + 24, v);
    if (!rd(&tbs, &tag, NULL, &w) || tag != 0x30) return 0;
    c->issuer = w;
    *(uint32_t*)(ci + 48) = (uint32_t)w.n;
    *(uint8_t**)(ci + 56) = dup_bytes(c, w);
    if (!rd(&tbs, &tag, &v, NULL) || tag != 0x30) return 0;
    der tv = v, t1, t2;
    uint8_t g1, g2;
    if (rd(&tv, &g1, &t1, NULL) && rd(&tv, &g2, &t2, NULL)) {
        *(uint64_t*)(ci + 64) = der_time(t1, g1);
        *(uint64_t*)(ci + 72) = der_time(t2, g2);
    }
    if (!rd(&tbs, &tag, NULL, &w) || tag != 0x30) return 0;
    c->subject = w;
    *(uint32_t*)(ci + 80) = (uint32_t)w.n;
    *(uint8_t**)(ci + 88) = dup_bytes(c, w);
    if (!rd(&tbs, &tag, &v, NULL) || tag != 0x30) return 0;
    der sp = v, alg, bits;
    if (rd(&sp, &tag, &alg, NULL)) put_alg(c, ci + 96, alg);
    if (rd(&sp, &tag, &bits, NULL) && tag == 0x03 && bits.n) {
        *(uint32_t*)(ci + 120) = (uint32_t)bits.n - 1;
        *(uint8_t**)(ci + 128) = dup_bytes(c, (der){ bits.p + 1, bits.n - 1 });
        *(uint32_t*)(ci + 136) = bits.p[0];
    }
    while (tbs.n && rd(&tbs, &tag, &v, NULL)) {
        int off = tag == 0x81 ? 144 : tag == 0x82 ? 168 : 0;
        if (off && v.n) {
            *(uint32_t*)(ci + off) = (uint32_t)v.n - 1;
            *(uint8_t**)(ci + off + 8) = dup_bytes(c, (der){ v.p + 1, v.n - 1 });
            *(uint32_t*)(ci + off + 16) = v.p[0];
        }
        if (tag != 0xa3) continue;
        der seq;
        der ev = v;
        if (!rd(&ev, &tag, &seq, NULL)) continue;
        c->exts = seq;
        int n = 0;
        der cnt = seq;
        while (cnt.n && rd(&cnt, NULL, NULL, NULL)) n++;
        uint8_t* rg = ar(c, 32 * (size_t)(n ? n : 1));
        int k = 0;
        while (seq.n && k < n) {
            der e, oid, val;
            if (!rd(&seq, NULL, &e, NULL)) break;
            if (!rd(&e, NULL, &oid, NULL)) break;
            uint8_t* x = rg + 32 * k++;
            *(char**)x = oid_str(c, oid);
            if (e.n && e.p[0] == 0x01) { der b; rd(&e, NULL, &b, NULL); *(uint32_t*)(x + 8) = b.n && b.p[0]; }
            if (rd(&e, &tag, &val, NULL)) { *(uint32_t*)(x + 16) = (uint32_t)val.n; *(uint8_t**)(x + 24) = dup_bytes(c, val); }
        }
        *(uint32_t*)(ci + 192) = (uint32_t)k;
        *(uint8_t**)(ci + 200) = rg;
    }
    return 1;
}

static cctx* ctx_new(const uint8_t* pb, uint32_t cb) {
    if (!pb || !cb) return NULL;
    cctx* c = calloc(1, sizeof *c);
    c->enc = 0x10001;
    c->pb = malloc(cb);
    memcpy(c->pb, pb, cb);
    c->cb = cb;
    c->pb0 = c->pb;
    c->cb0 = cb;
    c->refs = 1;
    if (!parse_cert(c)) { free(c->pb); free(c); return NULL; }
    CFDataRef d = CFDataCreate(NULL, pb, cb);
    c->sec = SecCertificateCreateWithData(NULL, d);
    CFRelease(d);
    return c;
}
static cctx* ctx_ref(cctx* c) { if (c) __atomic_add_fetch(&c->refs, 1, __ATOMIC_SEQ_CST); return c; }
static void ctx_unref(cctx* c) {
    if (!c || __atomic_sub_fetch(&c->refs, 1, __ATOMIC_SEQ_CST) > 0) return;
    if (c->sec) CFRelease(c->sec);
    free(c->pb0);
    free(c);
}

static store_t* store_new(void) {
    store_t* s = calloc(1, sizeof *s);
    s->magic = STORE_MAGIC;
    s->refs = 1;
    pthread_mutex_init(&s->lk, NULL);
    return s;
}
static store_t* as_store(uint64_t h) { store_t* s = (store_t*)h; return s && s->magic == STORE_MAGIC ? s : NULL; }
static int same(cctx* a, cctx* b) { return a->cb0 == b->cb0 && !memcmp(a->pb0, b->pb0, a->cb0); }
static void store_add(store_t* s, cctx* c) {
    pthread_mutex_lock(&s->lk);
    if (s->n == s->cap) { s->cap = s->cap * 2 + 16; s->v = realloc(s->v, sizeof *s->v * (size_t)s->cap); }
    s->v[s->n++] = ctx_ref(c);
    if (!c->store) c->store = s;
    pthread_mutex_unlock(&s->lk);
}
static void add_pkcs7(store_t* s, const uint8_t* p, size_t n) {
    der d = { p, n }, ci, sd, x;
    uint8_t tag;
    if (!rd(&d, &tag, &ci, NULL) || tag != 0x30) return;
    if (!rd(&ci, NULL, NULL, NULL)) return;
    if (!rd(&ci, &tag, &x, NULL) || tag != 0xa0) return;
    if (!rd(&x, &tag, &sd, NULL) || tag != 0x30) return;
    while (sd.n && rd(&sd, &tag, &x, NULL)) {
        if (tag != 0xa0) continue;
        while (x.n) {
            der whole;
            if (!rd(&x, NULL, NULL, &whole)) break;
            cctx* c = ctx_new(whole.p, (uint32_t)whole.n);
            if (c) { store_add(s, c); ctx_unref(c); }
        }
    }
}

static store_t* roots;
static store_t* system_store(const char* name) {
    if (strcasecmp(name, "ROOT") && strcasecmp(name, "AuthRoot")) {
        store_t* s = store_new();
        return s;
    }
    pthread_mutex_lock(&glk);
    if (!roots) {
        roots = store_new();
        roots->persistent = 1;
        CFArrayRef a = NULL;
        if (SecTrustCopyAnchorCertificates(&a) == errSecSuccess && a) {
            for (CFIndex i = 0; i < CFArrayGetCount(a); i++) {
                CFDataRef d = SecCertificateCopyData((SecCertificateRef)CFArrayGetValueAtIndex(a, i));
                cctx* c = ctx_new(CFDataGetBytePtr(d), (uint32_t)CFDataGetLength(d));
                if (c) { store_add(roots, c); ctx_unref(c); }
                CFRelease(d);
            }
            CFRelease(a);
        }
    }
    roots->refs++;
    pthread_mutex_unlock(&glk);
    return roots;
}

static void h_CertOpenStore(y0_ctx* c) {
    uint64_t prov = c->rcx;
    uint32_t flags = (uint32_t)c->r9;
    uint64_t para = ARG(c, 4);
    char pn[64] = "";
    if (prov >> 16) snprintf(pn, sizeof pn, "%s", (const char*)prov);
    if (prov == 9 || prov == 10 || prov == 12 || prov == 13 || prov == 14 || !strcasecmp(pn, "System") || !strcasecmp(pn, "SystemRegistry") || !strcasecmp(pn, "Physical")) {
        char name[256] = "";
        if (para) {
            if (prov == 9 || prov == 12) snprintf(name, sizeof name, "%s", (const char*)para);
            else k32_w2u((const uint16_t*)para, name, sizeof name);
        }
        char* sl = strchr(name, '\\');
        if (sl) *sl = 0;
        RET(c, system_store(name));
        return;
    }
    store_t* s = store_new();
    if (prov == 5 || !strcasecmp(pn, "PKCS7")) {
        if (para) add_pkcs7(s, *(uint8_t**)(para + 8), *(uint32_t*)para);
    } else if (prov == 7 || prov == 8 || !strcasecmp(pn, "File")) {
        char path[1024] = "";
        if (para) {
            if (prov == 7) snprintf(path, sizeof path, "%s", (const char*)para);
            else k32_w2u((const uint16_t*)para, path, sizeof path);
        }
        char hp[1024];
        FILE* f = k32_to_host(path, hp) ? fopen(hp, "rb") : NULL;
        if (!f) { if (!(flags & 0x4000)) { free(s); SETERR(2); RET(c, 0); return; } }
        else {
            fseek(f, 0, SEEK_END);
            long n = ftell(f);
            fseek(f, 0, SEEK_SET);
            uint8_t* b = malloc((size_t)n + 1);
            n = (long)fread(b, 1, (size_t)n, f);
            fclose(f);
            cctx* x = ctx_new(b, (uint32_t)n);
            if (x) { store_add(s, x); ctx_unref(x); }
            else add_pkcs7(s, b, (size_t)n);
            free(b);
        }
    }
    RET(c, s);
}
static void h_CertOpenSystemStoreW(y0_ctx* c) {
    char name[256] = "";
    if (c->rdx) k32_w2u((const uint16_t*)c->rdx, name, sizeof name);
    RET(c, system_store(name));
}
static void h_CertOpenSystemStoreA(y0_ctx* c) { RET(c, system_store(c->rdx ? (const char*)c->rdx : "")); }
static void store_close(store_t* s) {
    pthread_mutex_lock(&glk);
    int last = --s->refs <= 0 && !s->persistent;
    pthread_mutex_unlock(&glk);
    if (last) {
        for (int i = 0; i < s->n; i++) ctx_unref(s->v[i]);
        free(s->v);
        s->magic = 0;
        free(s);
    }
}
static void h_CertCloseStore(y0_ctx* c) {
    store_t* s = as_store(c->rcx);
    if (s) store_close(s);
    RET(c, 1);
}
uint64_t y0_cert_chain_new(CFArrayRef certs) {
    store_t* s = store_new();
    cctx* leaf = NULL;
    for (CFIndex i = 0; i < CFArrayGetCount(certs); i++) {
        CFDataRef d = SecCertificateCopyData((SecCertificateRef)CFArrayGetValueAtIndex(certs, i));
        cctx* x = ctx_new(CFDataGetBytePtr(d), (uint32_t)CFDataGetLength(d));
        CFRelease(d);
        if (!x) continue;
        x->enc = 1;
        store_add(s, x);
        if (!leaf) leaf = x;
        else ctx_unref(x);
    }
    if (!leaf) store_close(s);
    return (uint64_t)leaf;
}
uint64_t y0_cert_dup(uint64_t cert) { return (uint64_t)ctx_ref((cctx*)cert); }
void y0_cert_chain_free(uint64_t cert) {
    cctx* x = (cctx*)cert;
    if (!x) return;
    store_t* s = x->store;
    ctx_unref(x);
    store_close(s);
}
static void h_CertDuplicateStore(y0_ctx* c) {
    store_t* s = as_store(c->rcx);
    if (s) { pthread_mutex_lock(&glk); s->refs++; pthread_mutex_unlock(&glk); }
    RET(c, c->rcx);
}
static void h_CertAddStoreToCollection(y0_ctx* c) {
    store_t *dst = as_store(c->rcx), *src = as_store(c->rdx);
    if (dst && src) for (int i = 0; i < src->n; i++) store_add(dst, src->v[i]);
    RET(c, dst != NULL);
}

static void add_ctx(y0_ctx* c, store_t* s, cctx* x, uint32_t disp, uint64_t out) {
    if (s) {
        pthread_mutex_lock(&s->lk);
        int found = -1;
        for (int i = 0; i < s->n && found < 0; i++) if (same(s->v[i], x)) found = i;
        pthread_mutex_unlock(&s->lk);
        if (found >= 0 && disp == 1) { ctx_unref(x); SETERR(E_EXISTS); RET(c, 0); return; }
        if (found >= 0 && disp != 4) {
            cctx* e = s->v[found];
            if (disp == 3 || disp == 5) memcpy(e->pb0, x->pb0, x->cb0);
            ctx_unref(x);
            x = ctx_ref(e);
        } else store_add(s, x);
    }
    if (out) *(uint64_t*)out = (uint64_t)x;
    else ctx_unref(x);
    RET(c, 1);
}
static void h_CertAddEncodedCertificateToStore(y0_ctx* c) {
    cctx* x = ctx_new((const uint8_t*)c->r8, (uint32_t)c->r9);
    if (!x) { SETERR(E_BADTAG); RET(c, 0); return; }
    add_ctx(c, as_store(c->rcx), x, (uint32_t)ARG(c, 4), ARG(c, 5));
}
static void h_CertAddCertificateContextToStore(y0_ctx* c) {
    cctx* src = (cctx*)c->rdx;
    cctx* x = src ? ctx_new(src->pb0, src->cb0) : NULL;
    if (!x) { SETERR(E_INVALIDARG); RET(c, 0); return; }
    add_ctx(c, as_store(c->rcx), x, (uint32_t)c->r8, c->r9);
}
static void h_CertCreateCertificateContext(y0_ctx* c) {
    cctx* x = ctx_new((const uint8_t*)c->rdx, (uint32_t)c->r8);
    if (!x) SETERR(E_BADTAG);
    RET(c, x);
}
static void h_CertDuplicateCertificateContext(y0_ctx* c) { RET(c, ctx_ref((cctx*)c->rcx)); }
static void h_CertFreeCertificateContext(y0_ctx* c) { ctx_unref((cctx*)c->rcx); RET(c, 1); }

static cctx* next_in(store_t* s, cctx* prev, int (*match)(cctx*, void*), void* arg) {
    if (!s) return NULL;
    pthread_mutex_lock(&s->lk);
    int i = 0;
    if (prev) { while (i < s->n && s->v[i] != prev) i++; i++; }
    cctx* r = NULL;
    for (; i < s->n && !r; i++) if (!match || match(s->v[i], arg)) r = ctx_ref(s->v[i]);
    pthread_mutex_unlock(&s->lk);
    if (prev) ctx_unref(prev);
    return r;
}
static void h_CertEnumCertificatesInStore(y0_ctx* c) {
    cctx* r = next_in(as_store(c->rcx), (cctx*)c->rdx, NULL, NULL);
    if (r) r->pb = r->pb0, r->cb = r->cb0;
    if (!r) SETERR(E_NOT_FOUND);
    RET(c, r);
}

static void name_text(der name, int only_oid_cn, char* out, size_t cap) {
    size_t k = 0;
    out[0] = 0;
    der n = name, body, rdn;
    uint8_t tag;
    if (!rd(&n, &tag, &body, NULL)) return;
    while (body.n && rd(&body, &tag, &rdn, NULL)) {
        der atv;
        while (rdn.n && rd(&rdn, &tag, &atv, NULL)) {
            der oid, val;
            uint8_t vt;
            if (!rd(&atv, NULL, &oid, NULL) || !rd(&atv, &vt, &val, NULL)) continue;
            int cn = oid.n == 3 && oid.p[0] == 0x55 && oid.p[1] == 4 && oid.p[2] == 3;
            if (only_oid_cn && !cn) continue;
            if (k && k + 2 < cap) { out[k++] = ','; out[k++] = ' '; }
            if (vt == 0x1e) for (size_t i = 0; i + 1 < val.n && k + 1 < cap; i += 2) out[k++] = val.p[i] ? '?' : (char)val.p[i + 1];
            else for (size_t i = 0; i < val.n && k + 1 < cap; i++) out[k++] = (char)val.p[i];
        }
    }
    out[k] = 0;
}
static int attr_value(der name, const char* want_oid, char* out, size_t cap) {
    der n = name, body, rdn;
    uint8_t tag;
    out[0] = 0;
    if (!rd(&n, &tag, &body, NULL)) return 0;
    cctx tmp = { 0 };
    while (body.n && rd(&body, &tag, &rdn, NULL)) {
        der atv;
        while (rdn.n && rd(&rdn, &tag, &atv, NULL)) {
            der oid, val;
            if (!rd(&atv, NULL, &oid, NULL) || !rd(&atv, NULL, &val, NULL)) continue;
            char* s = oid_str(&tmp, oid);
            if (!strcmp(s, want_oid)) {
                size_t m = val.n < cap - 1 ? val.n : cap - 1;
                memcpy(out, val.p, m);
                out[m] = 0;
                free(tmp.arena);
                return 1;
            }
        }
    }
    free(tmp.arena);
    return 0;
}
static int ci_contains(const char* h, const char* n) {
    size_t ln = strlen(n);
    for (; *h; h++) if (!strncasecmp(h, n, ln)) return 1;
    return !ln;
}

typedef struct { uint32_t type; uint64_t para; } findq;
static int match_find(cctx* x, void* a) {
    findq* q = a;
    uint8_t h[32];
    char txt[1024], want[512];
    switch (q->type) {
    case 0: return 1;
    case 0x10000: case 0x40000: {
        uint32_t cb = *(uint32_t*)q->para;
        const uint8_t* pb = *(uint8_t**)(q->para + 8);
        if (q->type == 0x10000) { CC_SHA1(x->pb0, x->cb0, h); return cb == 20 && !memcmp(h, pb, 20); }
        CC_MD5(x->pb0, x->cb0, h);
        return cb == 16 && !memcmp(h, pb, 16);
    }
    case 0x20007: case 0x20004: {
        der nm = q->type == 0x20007 ? x->subject : x->issuer;
        uint32_t cb = *(uint32_t*)q->para;
        return cb == nm.n && !memcmp(*(uint8_t**)(q->para + 8), nm.p, cb);
    }
    case 0x70007: case 0x70004: case 0x80007: case 0x80004:
        if (q->type >> 16 == 7) snprintf(want, sizeof want, "%s", (const char*)q->para);
        else k32_w2u((const uint16_t*)q->para, want, sizeof want);
        name_text((q->type & 0xffff) == 7 ? x->subject : x->issuer, 0, txt, sizeof txt);
        return ci_contains(txt, want);
    case 0xd0000: return same(x, (cctx*)q->para);
    case 0xc0000: { cctx* s = (cctx*)q->para; return s->issuer.n == x->subject.n && !memcmp(s->issuer.p, x->subject.p, x->subject.n); }
    case 0xb0000: {
        const uint8_t* ci = (const uint8_t*)q->para;
        uint32_t icb = *(uint32_t*)(ci + 48), scb = *(uint32_t*)(ci + 8);
        return icb == x->issuer.n && !memcmp(*(uint8_t**)(ci + 56), x->issuer.p, icb) && scb == *(uint32_t*)(x->info + 8) && !memcmp(*(uint8_t**)(ci + 16), *(uint8_t**)(x->info + 16), scb);
    }
    }
    return 0;
}
static void h_CertFindCertificateInStore(y0_ctx* c) {
    findq q = { (uint32_t)c->r9, ARG(c, 4) };
    cctx* r = next_in(as_store(c->rcx), (cctx*)ARG(c, 5), match_find, &q);
    if (!r) SETERR(E_NOT_FOUND);
    RET(c, r);
}

static const uint8_t* find_ext(cctx* x, const char* oid, uint32_t* cb);
static int dns_names(cctx* x, int all, char* out, size_t cap) {
    uint32_t cb;
    const uint8_t* e = find_ext(x, "2.5.29.17", &cb);
    der d = { e, cb }, seq, v, w;
    uint8_t t;
    size_t o = 0;
    if (!e || !rd(&d, &t, &seq, &w) || t != 0x30) return -1;
    int found = 0;
    while (rd(&seq, &t, &v, &w)) {
        if (t != 0x82 || o + v.n + 2 > cap) continue;
        memcpy(out + o, v.p, v.n);
        o += v.n;
        out[o++] = 0;
        found = 1;
        if (!all) break;
    }
    if (!found) return -1;
    return (int)o - 1;
}
static int name_string(cctx* x, uint32_t type, uint32_t flags, uint64_t para, char* out, size_t cap) {
    der nm = flags & 1 ? x->issuer : x->subject;
    out[0] = 0;
    switch (type) {
    case 3: if (para) attr_value(nm, (const char*)para, out, cap); break;
    case 1: attr_value(nm, "1.2.840.113549.1.9.1", out, cap); break;
    case 2: name_text(nm, 0, out, cap); break;
    case 4: case 5:
        if (!attr_value(nm, "2.5.4.3", out, cap) && !attr_value(nm, "2.5.4.11", out, cap) && !attr_value(nm, "2.5.4.10", out, cap))
            attr_value(nm, "1.2.840.113549.1.9.1", out, cap);
        break;
    case 6: { int n = flags & 1 ? -1 : dns_names(x, flags & 2, out, cap); if (n >= 0) return n; attr_value(nm, "2.5.4.3", out, cap); break; }
    case 8: attr_value(nm, "2.5.4.3", out, cap); break;
    }
    return (int)strlen(out);
}
static size_t name_total(uint32_t type, uint32_t flags, int n) { return (size_t)n + 1 + (type == 6 && (flags & 2) && n > 0); }
static void h_CertGetNameStringW(y0_ctx* c) {
    cctx* x = (cctx*)c->rcx;
    char s[4096];
    uint32_t type = (uint32_t)c->rdx, flags = (uint32_t)c->r8;
    int n = x ? name_string(x, type, flags, c->r9, s, sizeof s - 2) : 0;
    s[n] = s[n + 1] = 0;
    size_t total = name_total(type, flags, n);
    uint16_t w[4096];
    size_t k = 0;
    for (size_t i = 0; i < total; ) {
        size_t seg = strlen(s + i);
        k += k32_u2w(s + i, w + k, 4096 - k);
        w[k++] = 0;
        i += seg + 1;
        if (!seg) break;
    }
    if (total > (size_t)n + 1) w[k - 1] = 0;
    uint16_t* out = (uint16_t*)ARG(c, 4);
    uint32_t cch = (uint32_t)ARG(c, 5);
    if (!out || !cch) { RET(c, k); return; }
    size_t m = k < cch ? k : cch;
    memcpy(out, w, m * 2);
    out[m - 1] = 0;
    RET(c, m);
}
static void h_CertGetNameStringA(y0_ctx* c) {
    cctx* x = (cctx*)c->rcx;
    char s[4096];
    uint32_t type = (uint32_t)c->rdx, flags = (uint32_t)c->r8;
    int n = x ? name_string(x, type, flags, c->r9, s, sizeof s - 2) : 0;
    s[n] = s[n + 1] = 0;
    size_t total = name_total(type, flags, n);
    char* out = (char*)ARG(c, 4);
    uint32_t cch = (uint32_t)ARG(c, 5);
    if (!out || !cch) { RET(c, total); return; }
    size_t m = total < cch ? total : cch;
    memcpy(out, s, m);
    out[m - 1] = 0;
    RET(c, m);
}

static int give(y0_ctx* c, uint64_t pv, uint64_t pcb, const void* data, uint32_t n) {
    if (!pcb) { SETERR(E_INVALIDARG); return 0; }
    uint32_t have = *(uint32_t*)pcb;
    *(uint32_t*)pcb = n;
    if (!pv) return 1;
    if (have < n) { SETERR(ERROR_MORE_DATA); return 0; }
    memcpy((void*)pv, data, n);
    (void)c;
    return 1;
}
static const uint8_t* find_ext(cctx* x, const char* oid, uint32_t* cb) {
    uint32_t n = *(uint32_t*)(x->info + 192);
    uint8_t* rg = *(uint8_t**)(x->info + 200);
    for (uint32_t i = 0; i < n; i++)
        if (!strcmp(*(char**)(rg + 32 * i), oid)) { *cb = *(uint32_t*)(rg + 32 * i + 16); return *(uint8_t**)(rg + 32 * i + 24); }
    return NULL;
}
static void h_CertGetCertificateContextProperty(y0_ctx* c) {
    cctx* x = (cctx*)c->rcx;
    uint32_t id = (uint32_t)c->rdx;
    uint8_t h[32];
    if (!x) { SETERR(E_INVALIDARG); RET(c, 0); return; }
    if (id == 3) { CC_SHA1(x->pb0, x->cb0, h); RET(c, give(c, c->r8, c->r9, h, 20)); return; }
    if (id == 4) { CC_MD5(x->pb0, x->cb0, h); RET(c, give(c, c->r8, c->r9, h, 16)); return; }
    if (id == 107) { CC_SHA256(x->pb0, x->cb0, h); RET(c, give(c, c->r8, c->r9, h, 32)); return; }
    if (id == 20) {
        uint32_t cb;
        const uint8_t* e = find_ext(x, "2.5.29.14", &cb);
        if (e) {
            der d = { e, cb }, v;
            if (rd(&d, NULL, &v, NULL)) { RET(c, give(c, c->r8, c->r9, v.p, (uint32_t)v.n)); return; }
        }
        CC_SHA1(*(uint8_t**)(x->info + 128), *(uint32_t*)(x->info + 120), h);
        RET(c, give(c, c->r8, c->r9, h, 20));
        return;
    }
    SETERR(E_NOT_FOUND);
    RET(c, 0);
}
static void h_CertGetIntendedKeyUsage(y0_ctx* c) {
    const uint8_t* ci = (const uint8_t*)c->rdx;
    uint8_t* out = (uint8_t*)c->r8;
    uint32_t cap = (uint32_t)c->r9;
    if (out) memset(out, 0, cap);
    uint32_t n = ci ? *(uint32_t*)(ci + 192) : 0;
    uint8_t* rg = ci ? *(uint8_t**)(ci + 200) : NULL;
    for (uint32_t i = 0; i < n; i++) {
        if (strcmp(*(char**)(rg + 32 * i), "2.5.29.15")) continue;
        der d = { *(uint8_t**)(rg + 32 * i + 24), *(uint32_t*)(rg + 32 * i + 16) }, v;
        uint8_t tag;
        if (rd(&d, &tag, &v, NULL) && tag == 0x03 && v.n > 1 && out)
            for (uint32_t k = 0; k + 1 < v.n && k < cap; k++) out[k] = v.p[k + 1];
        SETERR(0);
        RET(c, 1);
        return;
    }
    SETERR(0);
    RET(c, 0);
}
static void h_CertGetEnhancedKeyUsage(y0_ctx* c) {
    cctx* x = (cctx*)c->rcx;
    uint64_t pv = c->r8, pcb = c->r9;
    if (!x || !pcb) { SETERR(E_INVALIDARG); RET(c, 0); return; }
    uint32_t cb;
    const uint8_t* e = find_ext(x, "2.5.29.37", &cb);
    char* oids[64];
    int n = 0;
    cctx tmp = { 0 };
    if (e) {
        der d = { e, cb }, seq, oid;
        uint8_t tag;
        if (rd(&d, &tag, &seq, NULL))
            while (seq.n && n < 64 && rd(&seq, &tag, &oid, NULL)) if (tag == 0x06) oids[n++] = oid_str(&tmp, oid);
    }
    uint32_t need = 16 + 8 * (uint32_t)n;
    for (int i = 0; i < n; i++) need += (uint32_t)strlen(oids[i]) + 1;
    uint32_t have = *(uint32_t*)pcb;
    *(uint32_t*)pcb = need;
    if (pv && have < need) { free(tmp.arena); SETERR(ERROR_MORE_DATA); RET(c, 0); return; }
    if (pv) {
        uint8_t* b = (uint8_t*)pv;
        *(uint32_t*)b = (uint32_t)n;
        char** arr = (char**)(b + 16);
        *(char***)(b + 8) = arr;
        char* s = (char*)(arr + n);
        for (int i = 0; i < n; i++) { size_t l = strlen(oids[i]) + 1; memcpy(s, oids[i], l); arr[i] = s; s += l; }
    }
    free(tmp.arena);
    SETERR(e ? 0 : E_NOT_FOUND);
    RET(c, 1);
}

typedef struct {
    uint8_t ctx[72];
    uint8_t simple[40];
    uint64_t rg_simple[1];
    CFMutableArrayRef certs;
    uint64_t when;
    int has_when;
    int n;
    uint8_t* elems;
    uint64_t* rg_elems;
    cctx** ectx;
} chain_t;

static uint32_t trust_bits(CFErrorRef err) {
    if (!err) return 0;
    CFIndex code = CFErrorGetCode(err);
    if (code == errSecCertificateExpired || code == errSecCertificateNotValidYet) return 0x1;
    if (code == errSecCertificateRevoked) return 0x4;
    if (code == errSecInvalidSignature) return 0x8;
    if (code == errSecHostNameMismatch) return 0x20000000u;
    return 0x20;
}
static SecTrustRef make_trust(chain_t* ch, SecPolicyRef pol, CFErrorRef* err, int* ok) {
    SecTrustRef t = NULL;
    if (SecTrustCreateWithCertificates(ch->certs, pol, &t) != errSecSuccess) { *ok = 0; return NULL; }
    if (ch->has_when) {
        CFDateRef d = CFDateCreate(NULL, (double)ch->when / 1e7 - 11644473600.0 - kCFAbsoluteTimeIntervalSince1970);
        SecTrustSetVerifyDate(t, d);
        CFRelease(d);
    }
    *ok = SecTrustEvaluateWithError(t, err);
    return t;
}
static void h_CertGetCertificateChain(y0_ctx* c) {
    cctx* leaf = (cctx*)c->rdx;
    uint64_t out = ARG(c, 7);
    if (!leaf || !leaf->sec || !out) { SETERR(E_INVALIDARG); RET(c, 0); return; }
    chain_t* ch = calloc(1, sizeof *ch);
    ch->certs = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    CFArrayAppendValue(ch->certs, leaf->sec);
    store_t* extra[2] = { as_store(c->r9), leaf->store };
    for (int k = 0; k < 2; k++) {
        store_t* s = extra[k];
        if (!s || (k && s == extra[0])) continue;
        pthread_mutex_lock(&s->lk);
        for (int i = 0; i < s->n; i++) if (s->v[i] != leaf && s->v[i]->sec) CFArrayAppendValue(ch->certs, s->v[i]->sec);
        pthread_mutex_unlock(&s->lk);
    }
    if (c->r8) { ch->when = *(uint64_t*)c->r8; ch->has_when = 1; }
    SecPolicyRef pol = SecPolicyCreateBasicX509();
    CFErrorRef err = NULL;
    int ok;
    SecTrustRef t = make_trust(ch, pol, &err, &ok);
    CFRelease(pol);
    uint32_t bits = ok ? 0 : trust_bits(err) & ~0x20000000u;
    if (err) CFRelease(err);
    CFArrayRef chain = t ? SecTrustCopyCertificateChain(t) : NULL;
    int n = chain ? (int)CFArrayGetCount(chain) : 1;
    ch->n = n;
    ch->elems = calloc((size_t)n, 56);
    ch->rg_elems = calloc((size_t)n, 8);
    ch->ectx = calloc((size_t)n, sizeof *ch->ectx);
    for (int i = 0; i < n; i++) {
        cctx* e;
        if (chain) {
            CFDataRef d = SecCertificateCopyData((SecCertificateRef)CFArrayGetValueAtIndex(chain, i));
            e = i == 0 ? ctx_ref(leaf) : ctx_new(CFDataGetBytePtr(d), (uint32_t)CFDataGetLength(d));
            CFRelease(d);
        } else e = ctx_ref(leaf);
        ch->ectx[i] = e;
        uint8_t* el = ch->elems + 56 * i;
        *(uint32_t*)el = 56;
        *(uint64_t*)(el + 8) = (uint64_t)e;
        uint32_t info = 0;
        if (e && e->issuer.n == e->subject.n && !memcmp(e->issuer.p, e->subject.p, e->subject.n)) info |= 0x8;
        if (i + 1 < n) info |= 0x1;
        *(uint32_t*)(el + 16) = i == n - 1 ? bits : bits & 0x1;
        *(uint32_t*)(el + 20) = info;
        ch->rg_elems[i] = (uint64_t)el;
    }
    if (chain) CFRelease(chain);
    if (t) CFRelease(t);
    cctx* top = ch->ectx[n - 1];
    if (bits && top && !(top->issuer.n == top->subject.n && !memcmp(top->issuer.p, top->subject.p, top->subject.n))) bits |= 0x10000;
    *(uint32_t*)ch->simple = 40;
    *(uint32_t*)(ch->simple + 4) = bits;
    *(uint32_t*)(ch->simple + 12) = (uint32_t)n;
    *(uint64_t*)(ch->simple + 16) = (uint64_t)ch->rg_elems;
    ch->rg_simple[0] = (uint64_t)ch->simple;
    *(uint32_t*)ch->ctx = 72;
    *(uint32_t*)(ch->ctx + 4) = bits;
    *(uint32_t*)(ch->ctx + 12) = 1;
    *(uint64_t*)(ch->ctx + 16) = (uint64_t)ch->rg_simple;
    *(uint64_t*)out = (uint64_t)ch;
    RET(c, 1);
}
static void h_CertFreeCertificateChain(y0_ctx* c) {
    chain_t* ch = (chain_t*)c->rcx;
    if (!ch) return;
    for (int i = 0; i < ch->n; i++) ctx_unref(ch->ectx[i]);
    CFRelease(ch->certs);
    free(ch->ectx);
    free(ch->elems);
    free(ch->rg_elems);
    free(ch);
}
static void h_CertVerifyCertificateChainPolicy(y0_ctx* c) {
    uint64_t policy = c->rcx;
    chain_t* ch = (chain_t*)c->rdx;
    const uint8_t* para = (const uint8_t*)c->r8;
    uint8_t* st = (uint8_t*)c->r9;
    if (!ch || !st) { SETERR(E_INVALIDARG); RET(c, 0); return; }
    uint32_t pflags = para ? *(uint32_t*)(para + 4) : 0, checks = 0;
    char host[256] = "";
    int server = 1;
    SecPolicyRef pol;
    if (policy == 4) {
        const uint8_t* ex = para ? *(const uint8_t**)(para + 8) : NULL;
        if (ex) {
            server = *(uint32_t*)(ex + 4) != 1;
            checks = *(uint32_t*)(ex + 8);
            if (*(uint64_t*)(ex + 16)) k32_w2u(*(const uint16_t**)(ex + 16), host, sizeof host);
        }
        CFStringRef h = host[0] && !(checks & 0x1000) ? CFStringCreateWithCString(NULL, host, kCFStringEncodingUTF8) : NULL;
        pol = SecPolicyCreateSSL(server, h);
        if (h) CFRelease(h);
    } else pol = SecPolicyCreateBasicX509();
    CFErrorRef err = NULL;
    int ok;
    SecTrustRef t = make_trust(ch, pol, &err, &ok);
    CFRelease(pol);
    uint32_t bits = ok ? 0 : trust_bits(err);
    if (err) CFRelease(err);
    if (t) CFRelease(t);
    if ((pflags & 0x7) || (checks & 0x2000)) bits &= ~0x1u;
    if ((pflags & 0x10) || (checks & 0x100)) bits &= ~0x20u;
    if (checks & 0x1000) bits &= ~0x20000000u;
    uint32_t e = 0;
    if (bits & 0x8) e = 0x80096004u;
    else if (bits & 0x4) e = 0x80092010u;
    else if (bits & 0x20) e = 0x800B0109u;
    else if (bits & 0x1) e = 0x800B0101u;
    else if (bits & 0x20000000u) e = 0x800B010Fu;
    *(uint32_t*)(st + 4) = e;
    *(int32_t*)(st + 8) = e ? 0 : -1;
    *(int32_t*)(st + 12) = e ? 0 : -1;
    RET(c, 1);
}

#define X(n) { "crypt32", #n, h_##n },
const y0_export y0_crypt32_exports[] = {
    X(CertOpenStore) X(CertOpenSystemStoreW) X(CertOpenSystemStoreA) X(CertCloseStore) X(CertDuplicateStore) X(CertAddStoreToCollection)
    X(CertAddEncodedCertificateToStore) X(CertAddCertificateContextToStore) X(CertCreateCertificateContext)
    X(CertDuplicateCertificateContext) X(CertFreeCertificateContext) X(CertEnumCertificatesInStore) X(CertFindCertificateInStore)
    X(CertGetNameStringW) X(CertGetNameStringA) X(CertGetCertificateContextProperty) X(CertGetIntendedKeyUsage) X(CertGetEnhancedKeyUsage)
    X(CertGetCertificateChain) X(CertFreeCertificateChain) X(CertVerifyCertificateChainPolicy)
};
const size_t y0_crypt32_nexports = sizeof y0_crypt32_exports / sizeof *y0_crypt32_exports;
