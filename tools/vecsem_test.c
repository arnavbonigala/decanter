#include "y0ctx.h"
#include "y0rt.h"
#include <stdio.h>
#include <stdlib.h>
static uint64_t s = 88172645463325252ull;
static uint64_t rnd(void) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return s; }
static const uint32_t sp32[] = { 0, 0x80000000u, 0x7f800000u, 0xff800000u, 0x7fc00000u, 0xffc00000u, 0x7f800001u, 0xff812345u, 0x7fbfffffu, 1, 0x807fffffu, 0x3f800000u, 0xbf800000u, 0x00800000u };
static const uint64_t sp64[] = { 0, 1ull << 63, 0x7ff0000000000000ull, 0xfff0000000000000ull, 0x7ff8000000000000ull, 0x7ff0000000000001ull, 0xfff4000000000000ull, 1, 0x3ff0000000000000ull };
static uint32_t r32(void) { return (rnd() & 3) ? sp32[rnd() % 14] : (uint32_t)rnd(); }
static uint64_t r64(void) { return (rnd() & 3) ? sp64[rnd() % 9] : rnd(); }
static uint64_t ri(void) {
    switch (rnd() & 7) {
    case 0: return 0;
    case 1: return ~0ull;
    case 2: return 0x8000800080008000ull;
    case 3: return 0x7f7f7f7f7f7f7f7full;
    case 4: return 0x80807f7f01ff0080ull;
    case 5: return 0x7fff8000ffff0001ull;
    default: return rnd();
    }
}
static const uint32_t spf[] = { 0x4f000000u, 0xcf000000u, 0x4effffffu, 0xcf000001u, 0x3f000000u, 0xbf000000u, 0x3fc00000u, 0xbfc00000u, 0x40200000u, 0x4b000000u, 0x4b800000u, 0x4f800000u, 0x5f000000u, 0xdf000000u, 0x80000001u, 0x3effffffu };
static uint32_t rf(void) {
    switch (rnd() & 3) {
    case 0: return r32();
    case 1: return spf[rnd() % 16];
    case 2: { float f = (float)((int)(rnd() % 4000) - 2000) / 2; uint32_t u; memcpy(&u, &f, 4); return u; }
    default: return ((uint32_t)rnd() & 0x80000000u) | ((120 + (uint32_t)(rnd() % 40)) << 23) | ((uint32_t)rnd() & 0x7fffff);
    }
}
static uint64_t rg(void) {
    switch (rnd() & 3) {
    case 0: return r64();
    case 1: return rnd();
    case 2: { double f = (double)((int)(rnd() % 4000) - 2000) / 4; uint64_t u; memcpy(&u, &f, 8); return u; }
    default: return (rnd() & 0x8000000000000000ull) | ((uint64_t)(880 + rnd() % 300) << 52) | (rnd() & 0xfffffffffffffull);
    }
}
static uint64_t rcnt(int w) {
    switch (rnd() % 8) {
    case 0: return 0;
    case 1: return w - 1;
    case 2: return w;
    case 3: return w + 1;
    case 4: return 255;
    case 5: return 1ull << (32 + rnd() % 30);
    default: return rnd() % (w + 6);
    }
}
static int32_t sat(int64_t v, int64_t lo, int64_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static void fail(const char *n, long *bad) { if ((*bad)++ < 20) printf("FAIL %s\n", n); }
int main(void) {
    long bad = 0;
    for (int it = 0; it < 2000000; it++) {
        y0_xmm a, b, v, w;
        for (int i = 0; i < 4; i++) { a.d[i] = r32(); b.d[i] = r32(); }
#define CK(vf, sf) v = vf(a, b); for (int i = 0; i < 4; i++) w.d[i] = sf(a.d[i], b.d[i]); if (memcmp(&v, &w, 16)) bad++;
        CK(y0_addps, y0_add32) CK(y0_subps, y0_sub32) CK(y0_mulps, y0_mul32) CK(y0_divps, y0_div32) CK(y0_minps, y0_min32) CK(y0_maxps, y0_max32)
        for (int p = 0; p < 8; p++) { v = y0_cmpps(a, b, p); for (int i = 0; i < 4; i++) w.d[i] = y0_fcmp32(a.d[i], b.d[i], p) ? 0xffffffffu : 0; if (memcmp(&v, &w, 16)) bad++; }
        v = y0_sqrtps(a); for (int i = 0; i < 4; i++) w.d[i] = y0_sqrt32(a.d[i]); if (memcmp(&v, &w, 16)) bad++;
        v = y0_rsqrtps(a); for (int i = 0; i < 4; i++) w.d[i] = y0_rsqrt32(a.d[i]); if (memcmp(&v, &w, 16)) bad++;
        v = y0_rcpps(a); for (int i = 0; i < 4; i++) w.d[i] = y0_rcp32(a.d[i]); if (memcmp(&v, &w, 16)) bad++;
        v = Y0_SHUF(a, b, 3, 1, 6, 4); if (v.d[0] != a.d[3] || v.d[1] != a.d[1] || v.d[2] != b.d[2] || v.d[3] != b.d[0]) bad++;
        for (int i = 0; i < 2; i++) { a.q[i] = r64(); b.q[i] = r64(); }
#define CK2(vf, sf) v = vf(a, b); for (int i = 0; i < 2; i++) w.q[i] = sf(a.q[i], b.q[i]); if (memcmp(&v, &w, 16)) bad++;
        CK2(y0_addpd, y0_add64) CK2(y0_subpd, y0_sub64) CK2(y0_mulpd, y0_mul64) CK2(y0_divpd, y0_div64) CK2(y0_minpd, y0_min64) CK2(y0_maxpd, y0_max64)
        for (int p = 0; p < 8; p++) { v = y0_cmppd(a, b, p); for (int i = 0; i < 2; i++) w.q[i] = y0_fcmp64(a.q[i], b.q[i], p) ? ~0ull : 0; if (memcmp(&v, &w, 16)) bad++; }
    }
    for (int it = 0; it < 2000000; it++) {
        y0_xmm a, b, v, w, m;
        a.q[0] = ri(); a.q[1] = ri(); b.q[0] = ri(); b.q[1] = ri(); m.q[0] = ri(); m.q[1] = ri();
#define EQ(name, vexpr, n, fld, rexpr) { v = vexpr; for (int i = 0; i < n; i++) w.fld[i] = (rexpr); if (memcmp(&v, &w, 16)) fail(name, &bad); }
        EQ("pand", y0_pand(a, b), 2, q, a.q[i] & b.q[i]) EQ("por", y0_por(a, b), 2, q, a.q[i] | b.q[i])
        EQ("pxor", y0_pxor(a, b), 2, q, a.q[i] ^ b.q[i]) EQ("pandn", y0_pandn(a, b), 2, q, ~a.q[i] & b.q[i])
        EQ("paddb", y0_paddb(a, b), 16, b, a.b[i] + b.b[i]) EQ("paddw", y0_paddw(a, b), 8, w, a.w[i] + b.w[i])
        EQ("paddd", y0_paddd(a, b), 4, d, a.d[i] + b.d[i]) EQ("paddq", y0_paddq(a, b), 2, q, a.q[i] + b.q[i])
        EQ("psubb", y0_psubb(a, b), 16, b, a.b[i] - b.b[i]) EQ("psubw", y0_psubw(a, b), 8, w, a.w[i] - b.w[i])
        EQ("psubd", y0_psubd(a, b), 4, d, a.d[i] - b.d[i]) EQ("psubq", y0_psubq(a, b), 2, q, a.q[i] - b.q[i])
        EQ("pcmpeqb", y0_pcmpeqb(a, b), 16, b, a.b[i] == b.b[i] ? 0xff : 0) EQ("pcmpeqw", y0_pcmpeqw(a, b), 8, w, a.w[i] == b.w[i] ? 0xffff : 0)
        EQ("pcmpeqd", y0_pcmpeqd(a, b), 4, d, a.d[i] == b.d[i] ? ~0u : 0) EQ("pcmpeqq", y0_pcmpeqq(a, b), 2, q, a.q[i] == b.q[i] ? ~0ull : 0)
        EQ("pcmpgtb", y0_pcmpgtb(a, b), 16, b, a.sb[i] > b.sb[i] ? 0xff : 0) EQ("pcmpgtw", y0_pcmpgtw(a, b), 8, w, a.sw[i] > b.sw[i] ? 0xffff : 0)
        EQ("pcmpgtd", y0_pcmpgtd(a, b), 4, d, a.sd[i] > b.sd[i] ? ~0u : 0) EQ("pcmpgtq", y0_pcmpgtq(a, b), 2, q, a.sq[i] > b.sq[i] ? ~0ull : 0)
        EQ("punpcklbw", y0_punpcklbw(a, b), 16, b, (i & 1 ? b.b : a.b)[i / 2]) EQ("punpckhbw", y0_punpckhbw(a, b), 16, b, (i & 1 ? b.b : a.b)[8 + i / 2])
        EQ("punpcklwd", y0_punpcklwd(a, b), 8, w, (i & 1 ? b.w : a.w)[i / 2]) EQ("punpckhwd", y0_punpckhwd(a, b), 8, w, (i & 1 ? b.w : a.w)[4 + i / 2])
        EQ("punpckldq", y0_punpckldq(a, b), 4, d, (i & 1 ? b.d : a.d)[i / 2]) EQ("punpckhdq", y0_punpckhdq(a, b), 4, d, (i & 1 ? b.d : a.d)[2 + i / 2])
        EQ("punpcklqdq", y0_punpcklqdq(a, b), 2, q, (i & 1 ? b.q : a.q)[0]) EQ("punpckhqdq", y0_punpckhqdq(a, b), 2, q, (i & 1 ? b.q : a.q)[1])
        EQ("paddsb", y0_paddsb(a, b), 16, sb, sat((int)a.sb[i] + b.sb[i], -128, 127)) EQ("paddsw", y0_paddsw(a, b), 8, sw, sat((int)a.sw[i] + b.sw[i], -32768, 32767))
        EQ("psubsb", y0_psubsb(a, b), 16, sb, sat((int)a.sb[i] - b.sb[i], -128, 127)) EQ("psubsw", y0_psubsw(a, b), 8, sw, sat((int)a.sw[i] - b.sw[i], -32768, 32767))
        EQ("paddusb", y0_paddusb(a, b), 16, b, sat((int)a.b[i] + b.b[i], 0, 255)) EQ("paddusw", y0_paddusw(a, b), 8, w, sat((int)a.w[i] + b.w[i], 0, 65535))
        EQ("psubusb", y0_psubusb(a, b), 16, b, sat((int)a.b[i] - b.b[i], 0, 255)) EQ("psubusw", y0_psubusw(a, b), 8, w, sat((int)a.w[i] - b.w[i], 0, 65535))
        EQ("pavgb", y0_pavgb(a, b), 16, b, ((unsigned)a.b[i] + b.b[i] + 1) >> 1) EQ("pavgw", y0_pavgw(a, b), 8, w, ((unsigned)a.w[i] + b.w[i] + 1) >> 1)
        EQ("pmullw", y0_pmullw(a, b), 8, w, (uint16_t)((int32_t)a.sw[i] * (int32_t)b.sw[i])) EQ("pmulld", y0_pmulld(a, b), 4, d, (uint32_t)((int64_t)a.sd[i] * b.sd[i]))
        EQ("pmulhw", y0_pmulhw(a, b), 8, w, (uint16_t)(((int32_t)a.sw[i] * (int32_t)b.sw[i]) >> 16)) EQ("pmulhuw", y0_pmulhuw(a, b), 8, w, (uint16_t)(((uint32_t)a.w[i] * b.w[i]) >> 16))
        EQ("pmuludq", y0_pmuludq(a, b), 2, q, (uint64_t)a.d[2 * i] * b.d[2 * i])
        EQ("pmaddwd", y0_pmaddwd(a, b), 4, d, (uint32_t)((int64_t)a.sw[2 * i] * b.sw[2 * i] + (int64_t)a.sw[2 * i + 1] * b.sw[2 * i + 1]))
        EQ("packsswb", y0_packsswb(a, b), 16, sb, sat((i < 8 ? a.sw : b.sw)[i & 7], -128, 127)) EQ("packuswb", y0_packuswb(a, b), 16, b, sat((i < 8 ? a.sw : b.sw)[i & 7], 0, 255))
        EQ("packssdw", y0_packssdw(a, b), 8, sw, sat((i < 4 ? a.sd : b.sd)[i & 3], -32768, 32767)) EQ("packusdw", y0_packusdw(a, b), 8, w, sat((i < 4 ? a.sd : b.sd)[i & 3], 0, 65535))
        EQ("pmovzxbw", y0_pmovzxbw(a), 8, w, a.b[i]) EQ("pmovsxbw", y0_pmovsxbw(a), 8, sw, a.sb[i])
        EQ("pmovzxbd", y0_pmovzxbd(a), 4, d, a.b[i]) EQ("pmovsxbd", y0_pmovsxbd(a), 4, sd, a.sb[i])
        EQ("pmovzxbq", y0_pmovzxbq(a), 2, q, a.b[i]) EQ("pmovsxbq", y0_pmovsxbq(a), 2, sq, a.sb[i])
        EQ("pmovzxwd", y0_pmovzxwd(a), 4, d, a.w[i]) EQ("pmovsxwd", y0_pmovsxwd(a), 4, sd, a.sw[i])
        EQ("pmovzxwq", y0_pmovzxwq(a), 2, q, a.w[i]) EQ("pmovsxwq", y0_pmovsxwq(a), 2, sq, a.sw[i])
        EQ("pmovzxdq", y0_pmovzxdq(a), 2, q, a.d[i]) EQ("pmovsxdq", y0_pmovsxdq(a), 2, sq, a.sd[i])
        EQ("blendvps", y0_blendvps(a, b, m), 4, d, (m.d[i] >> 31) ? b.d[i] : a.d[i]) EQ("blendvpd", y0_blendvpd(a, b, m), 2, q, (m.q[i] >> 63) ? b.q[i] : a.q[i])
        { uint32_t r = 0; for (int i = 0; i < 4; i++) r |= (a.d[i] >> 31) << i; if (y0_movmskps(a) != r) fail("movmskps", &bad); }
        { uint32_t r = 0; for (int i = 0; i < 16; i++) r |= (uint32_t)(a.b[i] >> 7) << i; if (y0_pmovmskb(a) != r) fail("pmovmskb", &bad); }
        { uint64_t n;
#define SHL(name, w_, fld, T) n = rcnt(w_); EQ(#name, y0_##name(a, n), 128 / w_, fld, n > w_ - 1 ? 0 : (T)(a.fld[i] << n))
#define SHR(name, w_, fld, T) n = rcnt(w_); EQ(#name, y0_##name(a, n), 128 / w_, fld, n > w_ - 1 ? 0 : (T)(a.fld[i] >> n))
#define SHA(name, w_, fld, T) n = rcnt(w_); EQ(#name, y0_##name(a, n), 128 / w_, fld, (T)(a.fld[i] >> (n > w_ - 1 ? w_ - 1 : n)))
        SHL(psllw, 16, w, uint16_t) SHL(pslld, 32, d, uint32_t) SHL(psllq, 64, q, uint64_t)
        SHR(psrlw, 16, w, uint16_t) SHR(psrld, 32, d, uint32_t) SHR(psrlq, 64, q, uint64_t)
        SHA(psraw, 16, sw, int16_t) SHA(psrad, 32, sd, int32_t) }
#define PALW(k) for (int i = 0; i < 16; i++) w.b[i] = i + k < 32 ? t_[i + k] : 0; if (memcmp(&v, &w, 16)) fail("palignr", &bad);
#define PALLO(k) { uint8_t t_[32]; memcpy(t_, &b, 16); memcpy(t_ + 16, &a, 16); v = y0_x8(vextq_u8(y0_v8(b), y0_v8(a), k)); PALW(k) }
#define PALHI(k) { uint8_t t_[32]; memcpy(t_, &b, 16); memcpy(t_ + 16, &a, 16); v = y0_x8(vextq_u8(y0_v8(a), vdupq_n_u8(0), (k) - 16)); PALW(k) }
        PALLO(0) PALLO(3) PALLO(15) PALHI(16) PALHI(21) PALHI(31)
        for (int i = 0; i < 4; i++) a.d[i] = rf();
        EQ("cvtdq2ps", y0_cvtdq2ps(b), 4, d, y0_u32((float)b.sd[i]))
        EQ("cvttps2dq", y0_cvttps2dq(a), 4, sd, y0_cvtt32_f32(a.d[i])) EQ("cvtps2dq", y0_cvtps2dq(a), 4, sd, y0_cvt32_f32(a.d[i]))
        for (int md = 0; md < 12; md++) EQ("roundps", y0_roundps(a, md), 4, d, y0_round32(a.d[i], md))
        EQ("cvtps2pd", y0_cvtps2pd(a), 2, q, y0_f32to64(a.d[i]))
        EQ("cvtdq2pd", y0_cvtdq2pd(b), 2, q, y0_u64((double)b.sd[i]))
        a.q[0] = rg(); a.q[1] = rg();
        for (int md = 0; md < 12; md++) EQ("roundpd", y0_roundpd(a, md), 2, q, y0_round64(a.q[i], md))
        v = y0_cvtpd2ps(a); w.q[1] = 0; for (int i = 0; i < 2; i++) w.d[i] = y0_f64to32(a.q[i]); if (memcmp(&v, &w, 16)) fail("cvtpd2ps", &bad);
    }
    printf("mismatches %ld\n", bad);
    return bad != 0;
}
