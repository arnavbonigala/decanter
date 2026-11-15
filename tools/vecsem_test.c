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
    printf("mismatches %ld\n", bad);
    return bad != 0;
}
