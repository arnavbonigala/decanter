#include "k32.h"
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#include <CommonCrypto/CommonCryptor.h>
#include <CommonCrypto/CommonDigest.h>
#include <CommonCrypto/CommonHMAC.h>
#include <CommonCrypto/CommonKeyDerivation.h>
#include <string.h>

enum { ST_OK = 0, ST_INVALID_HANDLE = 0xC0000008, ST_INVALID_PARAMETER = 0xC000000D, ST_BUFFER_TOO_SMALL = 0xC0000023,
       ST_NOT_FOUND = 0xC0000225, ST_INVALID_BUFFER_SIZE = 0xC0000206, ST_NOT_SUPPORTED = 0xC00000BB, ST_DATA_ERROR = 0xC000003E };
enum { A_MD5 = 1, A_SHA1, A_SHA256, A_SHA384, A_SHA512, A_AES, A_RNG };
enum { M_CBC, M_ECB, M_CFB, M_GCM, M_CCM };

#define ALG_MAGIC 0x41474c59u
#define HASH_MAGIC 0x48534859u
#define KEY_MAGIC 0x4b455959u

typedef struct { uint32_t magic, kind, hmac, mode; } calg;
typedef struct {
    uint32_t magic;
    calg* alg;
    int hmac;
    union { CC_MD5_CTX md5; CC_SHA1_CTX s1; CC_SHA256_CTX s256; CC_SHA512_CTX s512; CCHmacContext h; } u;
} chash;
typedef struct { uint32_t magic, mode, len; uint8_t key[32]; } ckey;

static const struct { const char* name; uint32_t kind; } algs[] = {
    { "MD5", A_MD5 }, { "SHA1", A_SHA1 }, { "SHA256", A_SHA256 }, { "SHA384", A_SHA384 }, { "SHA512", A_SHA512 }, { "AES", A_AES }, { "RNG", A_RNG } };

static int wieq(const uint16_t* w, const char* a) {
    for (; *a; w++, a++) {
        uint16_t x = *w;
        if (x >= 'a' && x <= 'z') x -= 32;
        char y = *a;
        if (y >= 'a' && y <= 'z') y -= 32;
        if (x != (uint8_t)y) return 0;
    }
    return *w == 0;
}
static uint32_t dlen(uint32_t k) { return k == A_MD5 ? 16 : k == A_SHA1 ? 20 : k == A_SHA256 ? 32 : k == A_SHA384 ? 48 : k == A_SHA512 ? 64 : 0; }
static uint32_t blen(uint32_t k) { return k == A_SHA384 || k == A_SHA512 ? 128 : k == A_AES ? 16 : 64; }
static CCHmacAlgorithm hmac_alg(uint32_t k) {
    return k == A_MD5 ? kCCHmacAlgMD5 : k == A_SHA1 ? kCCHmacAlgSHA1 : k == A_SHA256 ? kCCHmacAlgSHA256 : k == A_SHA384 ? kCCHmacAlgSHA384 : kCCHmacAlgSHA512;
}
static const char* k32_w2u_tmp(const uint16_t* w) {
    static __thread char b[128];
    int i = 0;
    for (; w[i] && i < 127; i++) b[i] = w[i] < 128 ? (char)w[i] : '?';
    b[i] = 0;
    return b;
}
static calg* get_alg(uint64_t h) { calg* a = (calg*)h; return a && a->magic == ALG_MAGIC ? a : NULL; }
static chash* get_hash(uint64_t h) { chash* x = (chash*)h; return x && x->magic == HASH_MAGIC ? x : NULL; }
static ckey* get_key(uint64_t h) { ckey* k = (ckey*)h; return k && k->magic == KEY_MAGIC ? k : NULL; }

static void h_BCryptOpenAlgorithmProvider(y0_ctx* c) {
    const uint16_t* id = (const uint16_t*)c->rdx;
    uint32_t flags = (uint32_t)c->r9;
    if (!c->rcx || !id) { RET(c, ST_INVALID_PARAMETER); return; }
    for (size_t i = 0; i < sizeof algs / sizeof *algs; i++) {
        if (!wieq(id, algs[i].name)) continue;
        if ((flags & 8) && !dlen(algs[i].kind)) { RET(c, ST_NOT_FOUND); return; }
        calg* a = calloc(1, sizeof *a);
        a->magic = ALG_MAGIC;
        a->kind = algs[i].kind;
        a->hmac = (flags & 8) != 0;
        a->mode = M_CBC;
        *(uint64_t*)c->rcx = (uint64_t)a;
        RET(c, ST_OK);
        return;
    }
    fprintf(stderr, "[y0 bcrypt] algorithm %s is not implemented\n", k32_w2u_tmp(id));
    RET(c, ST_NOT_FOUND);
}
static void h_BCryptCloseAlgorithmProvider(y0_ctx* c) {
    calg* a = get_alg(c->rcx);
    if (!a) { RET(c, ST_INVALID_HANDLE); return; }
    a->magic = 0;
    free(a);
    RET(c, ST_OK);
}
static void h_BCryptGenRandom(y0_ctx* c) {
    uint32_t flags = (uint32_t)c->r9;
    if (!(flags & 2) && !get_alg(c->rcx)) { RET(c, ST_INVALID_HANDLE); return; }
    if (!c->rdx && (uint32_t)c->r8) { RET(c, ST_INVALID_PARAMETER); return; }
    if ((uint32_t)c->r8) arc4random_buf((void*)c->rdx, (uint32_t)c->r8);
    RET(c, ST_OK);
}

static const char* const chain_names[] = { "ChainingModeCBC", "ChainingModeECB", "ChainingModeCFB", "ChainingModeGCM", "ChainingModeCCM" };
static uint32_t put_prop(const void* v, uint32_t n, uint8_t* out, uint32_t cap, uint32_t* res) {
    if (res) *res = n;
    if (!out) return ST_OK;
    if (cap < n) return ST_BUFFER_TOO_SMALL;
    memcpy(out, v, n);
    return ST_OK;
}
static void h_BCryptGetProperty(y0_ctx* c) {
    const uint16_t* p = (const uint16_t*)c->rdx;
    uint8_t* out = (uint8_t*)c->r8;
    uint32_t cap = (uint32_t)c->r9, *res = (uint32_t*)ARG(c, 4);
    uint32_t kind, mode;
    calg* a = get_alg(c->rcx);
    chash* hh = get_hash(c->rcx);
    ckey* k = get_key(c->rcx);
    if (a) { kind = a->kind; mode = a->mode; }
    else if (hh) { kind = hh->alg->kind; mode = 0; }
    else if (k) { kind = A_AES; mode = k->mode; }
    else { RET(c, ST_INVALID_HANDLE); return; }
    uint32_t v;
    if (wieq(p, "ObjectLength")) { v = kind == A_AES ? 0x28e : 0x14e; RET(c, put_prop(&v, 4, out, cap, res)); return; }
    if (wieq(p, "HashDigestLength")) { if (!dlen(kind)) { RET(c, ST_NOT_SUPPORTED); return; } v = dlen(kind); RET(c, put_prop(&v, 4, out, cap, res)); return; }
    if (wieq(p, "BlockLength")) { if (kind == A_RNG) { RET(c, ST_NOT_SUPPORTED); return; } v = blen(kind); RET(c, put_prop(&v, 4, out, cap, res)); return; }
    if (wieq(p, "KeyLength") && k) { v = k->len * 8; RET(c, put_prop(&v, 4, out, cap, res)); return; }
    if (wieq(p, "KeyObjectLength") && kind == A_AES) { v = 0x28e; RET(c, put_prop(&v, 4, out, cap, res)); return; }
    if (wieq(p, "ChainingMode") && kind == A_AES) {
        uint16_t w[32];
        const char* s = chain_names[mode];
        size_t n = strlen(s);
        for (size_t i = 0; i <= n; i++) w[i] = (uint8_t)s[i];
        RET(c, put_prop(w, (uint32_t)(n + 1) * 2, out, cap, res));
        return;
    }
    if (wieq(p, "AlgorithmName")) {
        uint16_t w[16];
        const char* s = algs[kind - 1].name;
        size_t n = strlen(s);
        for (size_t i = 0; i <= n; i++) w[i] = (uint8_t)s[i];
        RET(c, put_prop(w, (uint32_t)(n + 1) * 2, out, cap, res));
        return;
    }
    if (wieq(p, "AuthTagLength") && kind == A_AES) {
        if (mode != M_GCM && mode != M_CCM) { RET(c, ST_NOT_SUPPORTED); return; }
        uint32_t t[3] = { mode == M_GCM ? 12u : 4u, 16, mode == M_GCM ? 1u : 2u };
        RET(c, put_prop(t, 12, out, cap, res));
        return;
    }
    if (wieq(p, "KeyLengths") && kind == A_AES) { uint32_t kl[3] = { 128, 256, 64 }; RET(c, put_prop(kl, 12, out, cap, res)); return; }
    RET(c, ST_NOT_SUPPORTED);
}
static void h_BCryptSetProperty(y0_ctx* c) {
    const uint16_t* p = (const uint16_t*)c->rdx;
    const uint16_t* v = (const uint16_t*)c->r8;
    calg* a = get_alg(c->rcx);
    ckey* k = get_key(c->rcx);
    if (!a && !k) { RET(c, ST_INVALID_HANDLE); return; }
    if (!wieq(p, "ChainingMode") || (a && a->kind != A_AES)) { RET(c, ST_NOT_SUPPORTED); return; }
    for (uint32_t i = 0; i < 5; i++)
        if (v && wieq(v, chain_names[i])) { if (a) a->mode = i; else k->mode = i; RET(c, ST_OK); return; }
    RET(c, ST_NOT_SUPPORTED);
}

static void hash_init(chash* h, const uint8_t* secret, uint32_t sl) {
    uint32_t k = h->alg->kind;
    if (h->hmac) { CCHmacInit(&h->u.h, hmac_alg(k), secret, sl); return; }
    if (k == A_MD5) CC_MD5_Init(&h->u.md5);
    else if (k == A_SHA1) CC_SHA1_Init(&h->u.s1);
    else if (k == A_SHA256) CC_SHA256_Init(&h->u.s256);
    else if (k == A_SHA384) CC_SHA384_Init(&h->u.s512);
    else CC_SHA512_Init(&h->u.s512);
}
static void hash_update(chash* h, const void* d, uint32_t n) {
    uint32_t k = h->alg->kind;
    if (h->hmac) { CCHmacUpdate(&h->u.h, d, n); return; }
    if (k == A_MD5) CC_MD5_Update(&h->u.md5, d, n);
    else if (k == A_SHA1) CC_SHA1_Update(&h->u.s1, d, n);
    else if (k == A_SHA256) CC_SHA256_Update(&h->u.s256, d, n);
    else if (k == A_SHA384) CC_SHA384_Update(&h->u.s512, d, n);
    else CC_SHA512_Update(&h->u.s512, d, n);
}
static void hash_final(chash* h, uint8_t* out) {
    uint32_t k = h->alg->kind;
    if (h->hmac) { CCHmacFinal(&h->u.h, out); return; }
    if (k == A_MD5) CC_MD5_Final(out, &h->u.md5);
    else if (k == A_SHA1) CC_SHA1_Final(out, &h->u.s1);
    else if (k == A_SHA256) CC_SHA256_Final(out, &h->u.s256);
    else if (k == A_SHA384) CC_SHA384_Final(out, &h->u.s512);
    else CC_SHA512_Final(out, &h->u.s512);
}
static void h_BCryptCreateHash(y0_ctx* c) {
    calg* a = get_alg(c->rcx);
    if (!a || !dlen(a->kind)) { RET(c, ST_INVALID_HANDLE); return; }
    if (!c->rdx) { RET(c, ST_INVALID_PARAMETER); return; }
    const uint8_t* secret = (const uint8_t*)ARG(c, 4);
    uint32_t sl = (uint32_t)ARG(c, 5);
    if (!a->hmac && secret && sl) { RET(c, ST_INVALID_PARAMETER); return; }
    chash* h = calloc(1, sizeof *h);
    h->magic = HASH_MAGIC;
    h->alg = a;
    h->hmac = a->hmac;
    hash_init(h, secret, sl);
    *(uint64_t*)c->rdx = (uint64_t)h;
    RET(c, ST_OK);
}
static void h_BCryptHashData(y0_ctx* c) {
    chash* h = get_hash(c->rcx);
    if (!h) { RET(c, ST_INVALID_HANDLE); return; }
    if (!c->rdx && (uint32_t)c->r8) { RET(c, ST_INVALID_PARAMETER); return; }
    hash_update(h, (const void*)c->rdx, (uint32_t)c->r8);
    RET(c, ST_OK);
}
static void h_BCryptFinishHash(y0_ctx* c) {
    chash* h = get_hash(c->rcx);
    if (!h) { RET(c, ST_INVALID_HANDLE); return; }
    if ((uint32_t)c->r8 != dlen(h->alg->kind) || !c->rdx) { RET(c, ST_INVALID_PARAMETER); return; }
    hash_final(h, (uint8_t*)c->rdx);
    RET(c, ST_OK);
}
static void h_BCryptDuplicateHash(y0_ctx* c) {
    chash* h = get_hash(c->rcx);
    if (!h || !c->rdx) { RET(c, ST_INVALID_HANDLE); return; }
    chash* d = malloc(sizeof *d);
    *d = *h;
    *(uint64_t*)c->rdx = (uint64_t)d;
    RET(c, ST_OK);
}
static void h_BCryptDestroyHash(y0_ctx* c) {
    chash* h = get_hash(c->rcx);
    if (!h) { RET(c, ST_INVALID_HANDLE); return; }
    h->magic = 0;
    free(h);
    RET(c, ST_OK);
}
static void h_BCryptHash(y0_ctx* c) {
    calg* a = get_alg(c->rcx);
    if (!a || !dlen(a->kind)) { RET(c, ST_INVALID_HANDLE); return; }
    if ((uint32_t)ARG(c, 6) != dlen(a->kind)) { RET(c, ST_INVALID_PARAMETER); return; }
    chash h = { HASH_MAGIC, a, a->hmac };
    hash_init(&h, (const uint8_t*)c->rdx, (uint32_t)c->r8);
    hash_update(&h, (const void*)c->r9, (uint32_t)ARG(c, 4));
    hash_final(&h, (uint8_t*)ARG(c, 5));
    RET(c, ST_OK);
}

static void h_BCryptGenerateSymmetricKey(y0_ctx* c) {
    calg* a = get_alg(c->rcx);
    if (!a || a->kind != A_AES) { RET(c, ST_INVALID_HANDLE); return; }
    uint32_t n = (uint32_t)ARG(c, 5);
    if (!c->rdx || (n != 16 && n != 24 && n != 32)) { RET(c, ST_INVALID_PARAMETER); return; }
    ckey* k = calloc(1, sizeof *k);
    k->magic = KEY_MAGIC;
    k->mode = a->mode;
    k->len = n;
    memcpy(k->key, (const void*)ARG(c, 4), n);
    *(uint64_t*)c->rdx = (uint64_t)k;
    RET(c, ST_OK);
}
static void h_BCryptDestroyKey(y0_ctx* c) {
    ckey* k = get_key(c->rcx);
    if (!k) { RET(c, ST_INVALID_HANDLE); return; }
    k->magic = 0;
    free(k);
    RET(c, ST_OK);
}
static void aes_block(ckey* k, const uint8_t* in, uint8_t* out);
static void crypt(y0_ctx* c, int enc) {
    ckey* k = get_key(c->rcx);
    if (!k) { RET(c, ST_INVALID_HANDLE); return; }
    const uint8_t* in = (const uint8_t*)c->rdx;
    uint32_t inl = (uint32_t)c->r8;
    uint8_t* iv = (uint8_t*)ARG(c, 4);
    uint32_t ivl = (uint32_t)ARG(c, 5);
    uint8_t* out = (uint8_t*)ARG(c, 6);
    uint32_t cap = (uint32_t)ARG(c, 7), *res = (uint32_t*)ARG(c, 8), flags = (uint32_t)ARG(c, 9);
    int pad = (flags & 1) != 0;
    if (k->mode != M_ECB && iv && ivl != 16) { RET(c, ST_INVALID_PARAMETER); return; }
    if (k->mode == M_CFB) {
        if (iv && ivl != 16) { RET(c, ST_INVALID_PARAMETER); return; }
        if (res) *res = inl;
        if (!out) { RET(c, ST_OK); return; }
        if (cap < inl) { RET(c, ST_BUFFER_TOO_SMALL); return; }
        uint8_t zero[16] = { 0 }, reg[16], ks[16];
        memcpy(reg, iv ? iv : zero, 16);
        for (uint32_t i = 0; i < inl; i++) {
            aes_block(k, reg, ks);
            uint8_t o = in[i] ^ ks[0];
            memmove(reg, reg + 1, 15);
            reg[15] = enc ? o : in[i];
            out[i] = o;
        }
        if (iv) memcpy(iv, reg, 16);
        RET(c, ST_OK);
        return;
    }
    if (k->mode == M_CCM) { fprintf(stderr, "[y0 bcrypt] AES-CCM is not implemented\n"); RET(c, ST_NOT_SUPPORTED); return; }
    uint32_t need;
    if (enc) need = pad ? (inl / 16 + 1) * 16 : inl;
    else need = inl;
    if (!pad && inl % 16) { RET(c, ST_INVALID_BUFFER_SIZE); return; }
    if (!enc && inl % 16) { RET(c, ST_INVALID_BUFFER_SIZE); return; }
    if (!out) { if (res) *res = need; RET(c, ST_OK); return; }
    if (cap < (enc ? need : (pad ? (inl ? inl - 16 : 0) : inl))) { if (res) *res = need; RET(c, ST_BUFFER_TOO_SMALL); return; }
    uint8_t* tmp = malloc(need + 16);
    uint32_t n = inl;
    memcpy(tmp, in, inl);
    if (enc && pad) { uint8_t p = (uint8_t)(need - inl); memset(tmp + inl, p, p); n = need; }
    uint8_t zero[16] = { 0 };
    const uint8_t* use_iv = iv ? iv : zero;
    size_t moved = 0;
    CCCryptorStatus st = CCCrypt(enc ? kCCEncrypt : kCCDecrypt, kCCAlgorithmAES, k->mode == M_ECB ? kCCOptionECBMode : 0, k->key, k->len,
                                 k->mode == M_ECB ? NULL : use_iv, tmp, n, tmp, n + 16, &moved);
    if (st != kCCSuccess) { free(tmp); RET(c, ST_INVALID_PARAMETER); return; }
    if (k->mode == M_CBC && iv && n >= 16) memcpy(iv, enc ? tmp + n - 16 : in + inl - 16, 16);
    uint32_t outn = (uint32_t)moved;
    if (!enc && pad) {
        uint8_t p = outn ? tmp[outn - 1] : 0;
        if (!p || p > 16 || p > outn) { free(tmp); RET(c, ST_DATA_ERROR); return; }
        for (uint32_t i = 0; i < p; i++) if (tmp[outn - 1 - i] != p) { free(tmp); RET(c, ST_DATA_ERROR); return; }
        outn -= p;
    }
    if (cap < outn) { free(tmp); if (res) *res = outn; RET(c, ST_BUFFER_TOO_SMALL); return; }
    memcpy(out, tmp, outn);
    free(tmp);
    if (res) *res = outn;
    RET(c, ST_OK);
}
static void gf_mul(uint8_t* x, const uint8_t* y) {
    uint8_t z[16] = { 0 }, v[16];
    memcpy(v, y, 16);
    for (int i = 0; i < 128; i++) {
        if (x[i / 8] & (0x80 >> (i % 8))) for (int k = 0; k < 16; k++) z[k] ^= v[k];
        int lsb = v[15] & 1;
        for (int k = 15; k > 0; k--) v[k] = (uint8_t)(v[k] >> 1 | v[k - 1] << 7);
        v[0] >>= 1;
        if (lsb) v[0] ^= 0xe1;
    }
    memcpy(x, z, 16);
}
static void ghash(uint8_t* acc, const uint8_t* h, const uint8_t* d, uint64_t n) {
    for (uint64_t i = 0; i < n; i += 16) {
        uint64_t m = n - i < 16 ? n - i : 16;
        for (uint64_t k = 0; k < m; k++) acc[k] ^= d[i + k];
        gf_mul(acc, h);
    }
}
static void aes_block(ckey* k, const uint8_t* in, uint8_t* out) {
    size_t mv = 0;
    CCCrypt(kCCEncrypt, kCCAlgorithmAES, kCCOptionECBMode, k->key, k->len, NULL, in, 16, out, 16, &mv);
}
static void ctr_xor(ckey* k, uint8_t* ctr, const uint8_t* in, uint8_t* out, uint64_t n) {
    uint8_t ks[16];
    for (uint64_t i = 0; i < n; i += 16) {
        for (int b = 15; b >= 12; b--) if (++ctr[b]) break;
        aes_block(k, ctr, ks);
        uint64_t m = n - i < 16 ? n - i : 16;
        for (uint64_t j = 0; j < m; j++) out[i + j] = in[i + j] ^ ks[j];
    }
}
static void gcm(y0_ctx* c, ckey* k, int enc) {
    const uint8_t* in = (const uint8_t*)c->rdx;
    uint32_t inl = (uint32_t)c->r8;
    const uint8_t* ai = (const uint8_t*)c->r9;
    uint8_t* out = (uint8_t*)ARG(c, 6);
    uint32_t cap = (uint32_t)ARG(c, 7), *res = (uint32_t*)ARG(c, 8), flags = (uint32_t)ARG(c, 9);
    if (!ai || *(const uint32_t*)ai != 88 || *(const uint32_t*)(ai + 4) != 1) { RET(c, ST_INVALID_PARAMETER); return; }
    if (flags & 1) { RET(c, ST_INVALID_PARAMETER); return; }
    const uint8_t* nonce = *(const uint8_t* const*)(ai + 8);
    uint32_t nn = *(const uint32_t*)(ai + 16);
    const uint8_t* aad = *(const uint8_t* const*)(ai + 24);
    uint32_t an = *(const uint32_t*)(ai + 32);
    uint8_t* tag = *(uint8_t* const*)(ai + 40);
    uint32_t tn = *(const uint32_t*)(ai + 48);
    uint32_t af = *(const uint32_t*)(ai + 80);
    if (af) {
        fprintf(stderr, "[y0 bcrypt] AES-GCM chained calls (dwFlags %x) are not implemented; only one-shot BCryptEncrypt/BCryptDecrypt\n", af);
        RET(c, ST_NOT_SUPPORTED);
        return;
    }
    if (!nonce || nn != 12 || !tag || tn < 12 || tn > 16) { RET(c, ST_INVALID_PARAMETER); return; }
    if (res) *res = inl;
    if (!out) { RET(c, ST_OK); return; }
    if (cap < inl) { RET(c, ST_BUFFER_TOO_SMALL); return; }
    uint8_t h[16] = { 0 }, zero[16] = { 0 }, j0[16], acc[16] = { 0 }, lens[16], s[16];
    aes_block(k, zero, h);
    memcpy(j0, nonce, 12);
    j0[12] = j0[13] = j0[14] = 0;
    j0[15] = 1;
    uint8_t* tmp = malloc(inl ? inl : 1);
    uint8_t ctr[16];
    memcpy(ctr, j0, 16);
    if (enc) ctr_xor(k, ctr, in, tmp, inl);
    ghash(acc, h, aad, aad ? an : 0);
    ghash(acc, h, enc ? tmp : in, inl);
    uint64_t abits = (uint64_t)an * 8, cbits = (uint64_t)inl * 8;
    for (int i = 0; i < 8; i++) { lens[i] = (uint8_t)(abits >> (56 - 8 * i)); lens[8 + i] = (uint8_t)(cbits >> (56 - 8 * i)); }
    ghash(acc, h, lens, 16);
    aes_block(k, j0, s);
    for (int i = 0; i < 16; i++) acc[i] ^= s[i];
    if (enc) {
        memcpy(tag, acc, tn);
        memcpy(out, tmp, inl);
    } else {
        int bad = 0;
        for (uint32_t i = 0; i < tn; i++) bad |= acc[i] ^ tag[i];
        if (bad) { free(tmp); RET(c, 0xC000A002u); return; }
        ctr_xor(k, ctr, in, out, inl);
    }
    free(tmp);
    RET(c, ST_OK);
}
static void h_BCryptEncrypt(y0_ctx* c) { ckey* k = get_key(c->rcx); if (k && k->mode == M_GCM) { gcm(c, k, 1); return; } crypt(c, 1); }
static void h_BCryptDecrypt(y0_ctx* c) { ckey* k = get_key(c->rcx); if (k && k->mode == M_GCM) { gcm(c, k, 0); return; } crypt(c, 0); }
static void h_BCryptDeriveKeyPBKDF2(y0_ctx* c) {
    calg* a = get_alg(c->rcx);
    if (!a || !a->hmac) { RET(c, ST_INVALID_HANDLE); return; }
    CCPseudoRandomAlgorithm prf = a->kind == A_SHA1 ? kCCPRFHmacAlgSHA1 : a->kind == A_SHA256 ? kCCPRFHmacAlgSHA256 : a->kind == A_SHA384 ? kCCPRFHmacAlgSHA384 : kCCPRFHmacAlgSHA512;
    if (a->kind == A_MD5) { RET(c, ST_NOT_SUPPORTED); return; }
    uint64_t iters = ARG(c, 5);
    int r = CCKeyDerivationPBKDF(kCCPBKDF2, (const char*)c->rdx, (size_t)(uint32_t)c->r8, (const uint8_t*)c->r9, (size_t)(uint32_t)ARG(c, 4), prf,
                                 (unsigned)iters, (uint8_t*)ARG(c, 6), (size_t)(uint32_t)ARG(c, 7));
    RET(c, r ? ST_INVALID_PARAMETER : ST_OK);
}

#define B(n) { "bcrypt", #n, h_##n },
const y0_export y0_bcrypt_exports[] = {
    B(BCryptOpenAlgorithmProvider) B(BCryptCloseAlgorithmProvider) B(BCryptGenRandom) B(BCryptGetProperty) B(BCryptSetProperty)
    B(BCryptCreateHash) B(BCryptHashData) B(BCryptFinishHash) B(BCryptDuplicateHash) B(BCryptDestroyHash) B(BCryptHash)
    B(BCryptGenerateSymmetricKey) B(BCryptDestroyKey) B(BCryptEncrypt) B(BCryptDecrypt) B(BCryptDeriveKeyPBKDF2)
};
const size_t y0_bcrypt_nexports = sizeof y0_bcrypt_exports / sizeof y0_bcrypt_exports[0];
