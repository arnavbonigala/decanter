#include <math.h>
#include <string.h>
#include "y0rt.h"

void y0_set_mxcsr(y0_ctx* c);

static void d2f80(double d, uint8_t* o) {
    uint64_t u; memcpy(&u, &d, 8);
    uint16_t sg = (uint16_t)(u >> 63) << 15, e = (u >> 52) & 0x7ff; uint64_t m = u & 0xfffffffffffffull, mant; uint16_t ex;
    if (e == 0 && m == 0) { mant = 0; ex = 0; }
    else if (e == 0x7ff) { mant = 0x8000000000000000ull | (m << 11); ex = 0x7fff; }
    else if (e == 0) { int sh = __builtin_clzll(m) - 11; mant = (m << (11 + sh)); ex = (uint16_t)(1 - 1023 + 16383 - sh); }
    else { mant = 0x8000000000000000ull | (m << 11); ex = (uint16_t)(e - 1023 + 16383); }
    memcpy(o, &mant, 8); uint16_t se = sg | ex; memcpy(o + 8, &se, 2);
}

static double f802d(const uint8_t* p) {
    uint64_t mant; uint16_t se; memcpy(&mant, p, 8); memcpy(&se, p + 8, 2);
    int ex = se & 0x7fff; double sg = (se & 0x8000) ? -1.0 : 1.0;
    if (ex == 0x7fff) { if (mant << 1) return __builtin_nan(""); return sg * __builtin_inf(); }
    if (!mant) return sg * 0.0;
    return sg * ldexp((double)mant, ex - 16383 - 63);
}

void y0_xsave(y0_ctx* c, uint64_t va, int kind, uint64_t rfbm) {
    uint8_t* p = (uint8_t*)va;
    if (kind & 8) {
        if (kind & 1) {
            uint16_t cw, sw; memcpy(&cw, p, 2); memcpy(&sw, p + 4, 2);
            Y0_FCW_(c) = cw ^ 0x27f; Y0_FTOP(c) = (sw >> 11) & 7; *(uint16_t*)(c->x87 + 68) = sw & ~0x3800;
            return;
        }
        uint32_t cw = Y0_FCW(c) | 0xffff0000u, sw = ((*(uint16_t*)(c->x87 + 68) & ~0x3800u) | ((Y0_FTOP(c) & 7u) << 11)) | 0xffff0000u, tw = 0xffffffffu;
        uint32_t fds = 0xffff0000u;
        memcpy(p, &cw, 4); memcpy(p + 4, &sw, 4); memcpy(p + 8, &tw, 4); memset(p + 12, 0, 12); memcpy(p + 24, &fds, 4);
        Y0_FCW_(c) = (uint16_t)((Y0_FCW(c) | 0x3f) ^ 0x27f);
        return;
    }
    int restore = kind & 1, ext = kind & 2, compact = kind & 4;
    uint64_t want = ext ? rfbm & 7 : 3;
    if (!restore) {
        if (want & 1) {
            uint16_t cw = Y0_FCW(c), sw = (uint16_t)((*(uint16_t*)(c->x87 + 68) & ~0x3800) | ((Y0_FTOP(c) & 7) << 11));
            memcpy(p, &cw, 2); memcpy(p + 2, &sw, 2); p[4] = 0; p[5] = 0; memset(p + 6, 0, 18);
            for (int i = 0; i < 8; i++) { memset(p + 32 + 16 * i, 0, 16); d2f80(*y0_st(c, i), p + 32 + 16 * i); }
        }
        if (!ext || (want & 6)) { uint32_t mm = 0xffff; memcpy(p + 24, &c->mxcsr, 4); memcpy(p + 28, &mm, 4); }
        if (want & 2) memcpy(p + 160, c->xmm, 256);
        if (!ext) return;
        if (want & 4) memcpy(p + 576, c->ymmh, 256);
        uint64_t bv; memcpy(&bv, p + 512, 8);
        bv = (bv & ~want) | want;
        memcpy(p + 512, &bv, 8);
        if (compact) { uint64_t cb = 0x8000000000000000ull | (rfbm & 7); memcpy(p + 520, &cb, 8); }
        return;
    }
    uint64_t bv = 7;
    if (ext) memcpy(&bv, p + 512, 8);
    if (want & 1) {
        if (bv & 1) {
            uint16_t sw; memcpy(&sw, p + 2, 2);
            uint16_t cw; memcpy(&cw, p, 2); Y0_FCW_(c) = cw ^ 0x27f; Y0_FTOP(c) = (sw >> 11) & 7; *(uint16_t*)(c->x87 + 68) = sw & ~0x3800;
            for (int i = 0; i < 8; i++) *y0_st(c, i) = f802d(p + 32 + 16 * i);
        } else { memset(c->x87, 0, 72); Y0_FCW_(c) = 0x37f ^ 0x27f; }
    }
    if (want & 2) { if (bv & 2) memcpy(c->xmm, p + 160, 256); else memset(c->xmm, 0, 256); }
    if (!ext || (want & 6)) { memcpy(&c->mxcsr, p + 24, 4); y0_set_mxcsr(c); }
    if (want & 4) { if (bv & 4) memcpy(c->ymmh, p + 576, 256); else memset(c->ymmh, 0, 256); }
}
