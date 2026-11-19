#ifndef Y0RT_H
#define Y0RT_H

#include "y0ctx.h"
#include <math.h>
#include <fenv.h>

#define Y0I static inline __attribute__((always_inline))

#ifdef Y0_TSO
#define Y0_ALD_(I, a_, v_) do { I x_ = __atomic_load_n((I *)(a_), __ATOMIC_ACQUIRE); memcpy(&(v_), &x_, sizeof(v_) < sizeof x_ ? sizeof(v_) : sizeof x_); } while (0)
#define Y0_AST_(I, a_, v_) do { I x_ = 0; memcpy(&x_, &(v_), sizeof(v_) < sizeof x_ ? sizeof(v_) : sizeof x_); __atomic_store_n((I *)(a_), x_, __ATOMIC_RELEASE); } while (0)
#define Y0_LD(T, a) ({ T v_; uint64_t a_ = (a); \
    if (sizeof(T) <= 8 && (a_ & (sizeof(T) - 1)) == 0) { \
        if (sizeof(T) == 1) Y0_ALD_(uint8_t, a_, v_); else if (sizeof(T) == 2) Y0_ALD_(uint16_t, a_, v_); \
        else if (sizeof(T) == 4) Y0_ALD_(uint32_t, a_, v_); else Y0_ALD_(uint64_t, a_, v_); \
    } else if (sizeof(T) == 16 && !(a_ & 15)) { uint64_t h_[2]; h_[0] = __atomic_load_n((uint64_t *)a_, __ATOMIC_ACQUIRE); \
        h_[1] = __atomic_load_n((uint64_t *)(a_ + 8), __ATOMIC_ACQUIRE); memcpy(&v_, h_, 16); \
    } else { memcpy(&v_, (void *)a_, sizeof(T)); __atomic_thread_fence(__ATOMIC_ACQUIRE); } v_; })
#define Y0_ST(T, a, v) do { T v_ = (v); uint64_t a_ = (a); \
    if (sizeof(T) <= 8 && (a_ & (sizeof(T) - 1)) == 0) { \
        if (sizeof(T) == 1) Y0_AST_(uint8_t, a_, v_); else if (sizeof(T) == 2) Y0_AST_(uint16_t, a_, v_); \
        else if (sizeof(T) == 4) Y0_AST_(uint32_t, a_, v_); else Y0_AST_(uint64_t, a_, v_); \
    } else if (sizeof(T) == 16 && !(a_ & 15)) { uint64_t h_[2]; memcpy(h_, &v_, 16); \
        __atomic_store_n((uint64_t *)a_, h_[0], __ATOMIC_RELEASE); __atomic_store_n((uint64_t *)(a_ + 8), h_[1], __ATOMIC_RELEASE); \
    } else { __atomic_thread_fence(__ATOMIC_RELEASE); memcpy((void *)a_, &v_, sizeof(T)); } } while (0)
#else
#define Y0_LD(T, a) ({ T v_; memcpy(&v_, (void *)(uint64_t)(a), sizeof(T)); v_; })
#define Y0_ST(T, a, v) do { T v_ = (v); memcpy((void *)(uint64_t)(a), &v_, sizeof(T)); } while (0)
#endif

#define Y0_LDP(T, a) ({ T v_; memcpy(&v_, (void *)(uint64_t)(a), sizeof(T)); v_; })
#define Y0_STP(T, a, v) do { T v_ = (v); memcpy((void *)(uint64_t)(a), &v_, sizeof(T)); } while (0)

typedef struct { uint64_t va; void (*fn)(y0_ctx *); void (*hfn)(y0_ctx *); } y0_ic_ent;
void y0_dispatch_ic(y0_ctx *c, uint64_t va, const y0_ic_ent **slot);
#define Y0_DISPATCH(c, tgt_) do { static const y0_ic_ent *_ic; uint64_t _iva = (tgt_); \
    const y0_ic_ent *_ie = __atomic_load_n(&_ic, __ATOMIC_ACQUIRE); \
    if (_ie && _ie->va == _iva) { if (_ie->fn) _ie->fn(c); else { _ie->hfn(c); (c)->rsp += 8; } } \
    else y0_dispatch_ic((c), _iva, &_ic); } while (0)

#define LD8(a) Y0_LD(uint8_t, a)
#define LD16(a) Y0_LD(uint16_t, a)
#define LD32(a) Y0_LD(uint32_t, a)
#define LD64(a) Y0_LD(uint64_t, a)
#define LD128(a) Y0_LD(y0_xmm, a)
#define ST8(a, v) Y0_ST(uint8_t, a, v)
#define ST16(a, v) Y0_ST(uint16_t, a, v)
#define ST32(a, v) Y0_ST(uint32_t, a, v)
#define ST64(a, v) Y0_ST(uint64_t, a, v)
#define ST128(a, v) Y0_ST(y0_xmm, a, v)

#ifdef Y0_NO_RETCHECK
#define Y0_RETCHECK(c, slot, ra) ((void)0)
#else
#define Y0_RETCHECK(c, slot, ra) do { if (__builtin_expect(Y0_LD(uint64_t, (slot)) != (ra), 0)) y0_trap((c), (ra), "return address modified by callee"); } while (0)
#endif

Y0I uint8_t y0_pf(uint64_t r) { return !__builtin_parity((unsigned)(r & 0xff)); }

Y0I float y0_f32(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }
Y0I uint32_t y0_u32(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
Y0I double y0_f64(uint64_t u) { double f; memcpy(&f, &u, 8); return f; }
Y0I uint64_t y0_u64(double f) { uint64_t u; memcpy(&u, &f, 8); return u; }

Y0I int y0_isnan32(uint32_t a) { return (a & 0x7fffffffu) > 0x7f800000u; }
Y0I int y0_isnan64(uint64_t a) { return (a & 0x7fffffffffffffffull) > 0x7ff0000000000000ull; }

Y0I int y0_snan32(uint32_t a) { return y0_isnan32(a) && !(a & 0x00400000u); }
Y0I int y0_snan64(uint64_t a) { return y0_isnan64(a) && !(a & 0x0008000000000000ull); }

Y0I uint32_t y0_nan2_32(uint32_t a, uint32_t b) {
    if (y0_snan32(a)) return a | 0x00400000u;
    if (y0_snan32(b)) return b | 0x00400000u;
    if (y0_isnan32(a)) return a;
    if (y0_isnan32(b)) return b;
    return 0xffc00000u;
}
Y0I uint64_t y0_nan2_64(uint64_t a, uint64_t b) {
    if (y0_snan64(a)) return a | 0x0008000000000000ull;
    if (y0_snan64(b)) return b | 0x0008000000000000ull;
    if (y0_isnan64(a)) return a;
    if (y0_isnan64(b)) return b;
    return 0xfff8000000000000ull;
}

#define Y0_FOP32(name, expr) \
    Y0I uint32_t name(uint32_t ua, uint32_t ub) { float a = y0_f32(ua), b = y0_f32(ub); float r = (expr); uint32_t ur = y0_u32(r); if (__builtin_expect(y0_isnan32(ur), 0)) ur = y0_nan2_32(ua, ub); return ur; }
#define Y0_FOP64(name, expr) \
    Y0I uint64_t name(uint64_t ua, uint64_t ub) { double a = y0_f64(ua), b = y0_f64(ub); double r = (expr); uint64_t ur = y0_u64(r); if (__builtin_expect(y0_isnan64(ur), 0)) ur = y0_nan2_64(ua, ub); return ur; }

Y0_FOP32(y0_add32, a + b)
Y0_FOP32(y0_sub32, a - b)
Y0_FOP32(y0_mul32, a * b)
Y0_FOP32(y0_div32, a / b)
Y0_FOP64(y0_add64, a + b)
Y0_FOP64(y0_sub64, a - b)
Y0_FOP64(y0_mul64, a * b)
Y0_FOP64(y0_div64, a / b)

Y0I uint32_t y0_sqrt32(uint32_t ua) { uint32_t r = y0_u32(__builtin_sqrtf(y0_f32(ua))); if (y0_isnan32(r)) r = y0_nan2_32(ua, 0); return r; }
Y0I uint64_t y0_sqrt64(uint64_t ua) { uint64_t r = y0_u64(__builtin_sqrt(y0_f64(ua))); if (y0_isnan64(r)) r = y0_nan2_64(ua, 0); return r; }
Y0I uint32_t y0_rsqrt32(uint32_t ua) { return y0_div32(0x3f800000u, y0_sqrt32(ua)); }
Y0I uint32_t y0_rcp32(uint32_t ua) { return y0_div32(0x3f800000u, ua); }

Y0I uint32_t y0_min32(uint32_t a, uint32_t b) { return y0_f32(a) < y0_f32(b) ? a : b; }
Y0I uint32_t y0_max32(uint32_t a, uint32_t b) { return y0_f32(a) > y0_f32(b) ? a : b; }
Y0I uint64_t y0_min64(uint64_t a, uint64_t b) { return y0_f64(a) < y0_f64(b) ? a : b; }
Y0I uint64_t y0_max64(uint64_t a, uint64_t b) { return y0_f64(a) > y0_f64(b) ? a : b; }

Y0I int32_t y0_cvtt32_f32(uint32_t u) { float f = y0_f32(u); if (!(f >= -2147483648.0f && f < 2147483648.0f)) return (int32_t)0x80000000u; return (int32_t)f; }
Y0I int64_t y0_cvtt64_f32(uint32_t u) { float f = y0_f32(u); if (!(f >= -9223372036854775808.0f && f < 9223372036854775808.0f)) return (int64_t)0x8000000000000000ull; return (int64_t)f; }
Y0I int32_t y0_cvtt32_f64(uint64_t u) { double f = y0_f64(u); if (!(f > -2147483649.0 && f < 2147483648.0)) return (int32_t)0x80000000u; return (int32_t)f; }
Y0I int64_t y0_cvtt64_f64(uint64_t u) { double f = y0_f64(u); if (!(f >= -9223372036854775808.0 && f < 9223372036854775808.0)) return (int64_t)0x8000000000000000ull; return (int64_t)f; }
Y0I int32_t y0_cvt32_f32(uint32_t u) { return y0_cvtt32_f32(y0_u32(__builtin_rintf(y0_f32(u)))); }
Y0I int64_t y0_cvt64_f32(uint32_t u) { return y0_cvtt64_f32(y0_u32(__builtin_rintf(y0_f32(u)))); }
Y0I int32_t y0_cvt32_f64(uint64_t u) { return y0_cvtt32_f64(y0_u64(__builtin_rint(y0_f64(u)))); }
Y0I int64_t y0_cvt64_f64(uint64_t u) { return y0_cvtt64_f64(y0_u64(__builtin_rint(y0_f64(u)))); }
Y0I uint64_t y0_f32to64(uint32_t u) { if (y0_isnan32(u)) return ((uint64_t)(u >> 31) << 63) | 0x7ff8000000000000ull | ((uint64_t)(u & 0x3fffff) << 29); return y0_u64((double)y0_f32(u)); }
Y0I uint32_t y0_f64to32(uint64_t u) { if (y0_isnan64(u)) return ((uint32_t)(u >> 63) << 31) | 0x7fc00000u | (uint32_t)((u >> 29) & 0x3fffff); return y0_u32((float)y0_f64(u)); }

Y0I uint32_t y0_round32(uint32_t u, int mode) {
    float f = y0_f32(u), r;
    if (y0_isnan32(u)) return u | 0x00400000u;
    if (mode & 4) r = __builtin_rintf(f);
    else switch (mode & 3) { case 0: r = __builtin_roundevenf(f); break; case 1: r = __builtin_floorf(f); break; case 2: r = __builtin_ceilf(f); break; default: r = __builtin_truncf(f); break; }
    return y0_u32(r);
}

Y0I uint64_t y0_round64(uint64_t u, int mode) {
    double f = y0_f64(u), r;
    if (y0_isnan64(u)) return u | 0x0008000000000000ull;
    if (mode & 4) r = __builtin_rint(f);
    else switch (mode & 3) { case 0: r = __builtin_roundeven(f); break; case 1: r = __builtin_floor(f); break; case 2: r = __builtin_ceil(f); break; default: r = __builtin_trunc(f); break; }
    return y0_u64(r);
}

Y0I int y0_fcmp32(uint32_t ua, uint32_t ub, int pred) {
    float a = y0_f32(ua), b = y0_f32(ub);
    int un = y0_isnan32(ua) || y0_isnan32(ub);
    switch (pred & 15) {
    case 0: return !un && a == b;
    case 1: return !un && a < b;
    case 2: return !un && a <= b;
    case 3: return un;
    case 4: return un || a != b;
    case 5: return un || !(a < b);
    case 6: return un || !(a <= b);
    case 7: return !un;
    case 8: return un || a == b;
    case 9: return un || !(a >= b);
    case 10: return un || !(a > b);
    case 11: return 0;
    case 12: return !un && a != b;
    case 13: return !un && a >= b;
    case 14: return !un && a > b;
    default: return 1;
    }
}
Y0I int y0_fcmp64(uint64_t ua, uint64_t ub, int pred) {
    double a = y0_f64(ua), b = y0_f64(ub);
    int un = y0_isnan64(ua) || y0_isnan64(ub);
    switch (pred & 15) {
    case 0: return !un && a == b;
    case 1: return !un && a < b;
    case 2: return !un && a <= b;
    case 3: return un;
    case 4: return un || a != b;
    case 5: return un || !(a < b);
    case 6: return un || !(a <= b);
    case 7: return !un;
    case 8: return un || a == b;
    case 9: return un || !(a >= b);
    case 10: return un || !(a > b);
    case 11: return 0;
    case 12: return !un && a != b;
    case 13: return !un && a >= b;
    case 14: return !un && a > b;
    default: return 1;
    }
}

#include <arm_neon.h>
Y0I float32x4_t y0_vf(y0_xmm x) { float32x4_t v; memcpy(&v, &x, 16); return v; }
Y0I float64x2_t y0_vg(y0_xmm x) { float64x2_t v; memcpy(&v, &x, 16); return v; }
Y0I uint32x4_t y0_vd(y0_xmm x) { uint32x4_t v; memcpy(&v, &x, 16); return v; }
Y0I uint64x2_t y0_vq(y0_xmm x) { uint64x2_t v; memcpy(&v, &x, 16); return v; }
Y0I y0_xmm y0_xd(uint32x4_t v) { y0_xmm x; memcpy(&x, &v, 16); return x; }
Y0I y0_xmm y0_xq(uint64x2_t v) { y0_xmm x; memcpy(&x, &v, 16); return x; }
#define Y0_VOPPS(name, vop, sfn) \
    static __attribute__((noinline, cold)) y0_xmm name##_slow(y0_xmm d, y0_xmm b) { y0_xmm x; for (int i = 0; i < 4; i++) x.d[i] = sfn(d.d[i], b.d[i]); return x; } \
    Y0I y0_xmm name(y0_xmm d, y0_xmm b) { \
        float32x4_t r = vop(y0_vf(d), y0_vf(b)); \
        if (__builtin_expect(vminvq_u32(vceqq_f32(r, r)) == 0, 0)) return name##_slow(d, b); \
        return y0_xd(vreinterpretq_u32_f32(r)); }
#define Y0_VOPPD(name, vop, sfn) \
    static __attribute__((noinline, cold)) y0_xmm name##_slow(y0_xmm d, y0_xmm b) { y0_xmm x; for (int i = 0; i < 2; i++) x.q[i] = sfn(d.q[i], b.q[i]); return x; } \
    Y0I y0_xmm name(y0_xmm d, y0_xmm b) { \
        float64x2_t r = vop(y0_vg(d), y0_vg(b)); \
        uint64x2_t ok = vceqq_f64(r, r); \
        if (__builtin_expect((vgetq_lane_u64(ok, 0) & vgetq_lane_u64(ok, 1)) == 0, 0)) return name##_slow(d, b); \
        return y0_xq(vreinterpretq_u64_f64(r)); }
Y0_VOPPS(y0_addps, vaddq_f32, y0_add32)
Y0_VOPPS(y0_subps, vsubq_f32, y0_sub32)
Y0_VOPPS(y0_mulps, vmulq_f32, y0_mul32)
Y0_VOPPS(y0_divps, vdivq_f32, y0_div32)
Y0_VOPPD(y0_addpd, vaddq_f64, y0_add64)
Y0_VOPPD(y0_subpd, vsubq_f64, y0_sub64)
Y0_VOPPD(y0_mulpd, vmulq_f64, y0_mul64)
Y0_VOPPD(y0_divpd, vdivq_f64, y0_div64)
#define Y0_SHUF(a, b, i0, i1, i2, i3) y0_xd(__builtin_shufflevector(y0_vd(a), y0_vd(b), i0, i1, i2, i3))
static __attribute__((noinline, cold)) y0_xmm y0_sqrtps_slow(y0_xmm b) { y0_xmm x; for (int i = 0; i < 4; i++) x.d[i] = y0_sqrt32(b.d[i]); return x; }
Y0I y0_xmm y0_sqrtps(y0_xmm b) {
    float32x4_t r = vsqrtq_f32(y0_vf(b));
    if (__builtin_expect(vminvq_u32(vceqq_f32(r, r)) == 0, 0)) return y0_sqrtps_slow(b);
    return y0_xd(vreinterpretq_u32_f32(r));
}
static __attribute__((noinline, cold)) y0_xmm y0_rsqrtps_slow(y0_xmm b) { y0_xmm x; for (int i = 0; i < 4; i++) x.d[i] = y0_rsqrt32(b.d[i]); return x; }
Y0I y0_xmm y0_rsqrtps(y0_xmm b) {
    float32x4_t s = vsqrtq_f32(y0_vf(b)), r = vdivq_f32(vdupq_n_f32(1.0f), s);
    if (__builtin_expect(vminvq_u32(vandq_u32(vceqq_f32(r, r), vceqq_f32(s, s))) == 0, 0)) return y0_rsqrtps_slow(b);
    return y0_xd(vreinterpretq_u32_f32(r));
}
static __attribute__((noinline, cold)) y0_xmm y0_rcpps_slow(y0_xmm b) { y0_xmm x; for (int i = 0; i < 4; i++) x.d[i] = y0_rcp32(b.d[i]); return x; }
Y0I y0_xmm y0_rcpps(y0_xmm b) {
    float32x4_t r = vdivq_f32(vdupq_n_f32(1.0f), y0_vf(b));
    if (__builtin_expect(vminvq_u32(vceqq_f32(r, r)) == 0, 0)) return y0_rcpps_slow(b);
    return y0_xd(vreinterpretq_u32_f32(r));
}
Y0I y0_xmm y0_minps(y0_xmm a, y0_xmm b) { return y0_xd(vbslq_u32(vcltq_f32(y0_vf(a), y0_vf(b)), y0_vd(a), y0_vd(b))); }
Y0I y0_xmm y0_maxps(y0_xmm a, y0_xmm b) { return y0_xd(vbslq_u32(vcgtq_f32(y0_vf(a), y0_vf(b)), y0_vd(a), y0_vd(b))); }
Y0I y0_xmm y0_minpd(y0_xmm a, y0_xmm b) { return y0_xq(vbslq_u64(vcltq_f64(y0_vg(a), y0_vg(b)), y0_vq(a), y0_vq(b))); }
Y0I y0_xmm y0_maxpd(y0_xmm a, y0_xmm b) { return y0_xq(vbslq_u64(vcgtq_f64(y0_vg(a), y0_vg(b)), y0_vq(a), y0_vq(b))); }
Y0I y0_xmm y0_cmpps(y0_xmm x, y0_xmm y, int pred) {
    float32x4_t a = y0_vf(x), b = y0_vf(y);
    uint32x4_t ord = vandq_u32(vceqq_f32(a, a), vceqq_f32(b, b)), r;
    switch (pred & 7) {
    case 0: r = vceqq_f32(a, b); break;
    case 1: r = vcltq_f32(a, b); break;
    case 2: r = vcleq_f32(a, b); break;
    case 3: r = vmvnq_u32(ord); break;
    case 4: r = vmvnq_u32(vceqq_f32(a, b)); break;
    case 5: r = vmvnq_u32(vcltq_f32(a, b)); break;
    case 6: r = vmvnq_u32(vcleq_f32(a, b)); break;
    default: r = ord; break;
    }
    return y0_xd(r);
}
Y0I y0_xmm y0_cmppd(y0_xmm x, y0_xmm y, int pred) {
    float64x2_t a = y0_vg(x), b = y0_vg(y);
    uint64x2_t ord = vandq_u64(vceqq_f64(a, a), vceqq_f64(b, b)), r;
    switch (pred & 7) {
    case 0: r = vceqq_f64(a, b); break;
    case 1: r = vcltq_f64(a, b); break;
    case 2: r = vcleq_f64(a, b); break;
    case 3: r = veorq_u64(ord, vdupq_n_u64(~0ull)); break;
    case 4: r = veorq_u64(vceqq_f64(a, b), vdupq_n_u64(~0ull)); break;
    case 5: r = veorq_u64(vcltq_f64(a, b), vdupq_n_u64(~0ull)); break;
    case 6: r = veorq_u64(vcleq_f64(a, b), vdupq_n_u64(~0ull)); break;
    default: r = ord; break;
    }
    return y0_xq(r);
}

Y0I uint8x16_t y0_v8(y0_xmm x) { uint8x16_t v; memcpy(&v, &x, 16); return v; }
Y0I uint16x8_t y0_v16(y0_xmm x) { uint16x8_t v; memcpy(&v, &x, 16); return v; }
Y0I y0_xmm y0_x8(uint8x16_t v) { y0_xmm x; memcpy(&x, &v, 16); return x; }
Y0I y0_xmm y0_x16(uint16x8_t v) { y0_xmm x; memcpy(&x, &v, 16); return x; }
#define Y0_SHUFQ(a, b, i0, i1) y0_xq(__builtin_shufflevector(y0_vq(a), y0_vq(b), i0, i1))
#define Y0_SHUFW(b, i0, i1, i2, i3, i4, i5, i6, i7) y0_x16(__builtin_shufflevector(y0_v16(b), y0_v16(b), i0, i1, i2, i3, i4, i5, i6, i7))

Y0I y0_xmm y0_pand(y0_xmm a, y0_xmm b) { return y0_xd(vandq_u32(y0_vd(a), y0_vd(b))); }
Y0I y0_xmm y0_por(y0_xmm a, y0_xmm b) { return y0_xd(vorrq_u32(y0_vd(a), y0_vd(b))); }
Y0I y0_xmm y0_pxor(y0_xmm a, y0_xmm b) { return y0_xd(veorq_u32(y0_vd(a), y0_vd(b))); }
Y0I y0_xmm y0_pandn(y0_xmm a, y0_xmm b) { return y0_xd(vbicq_u32(y0_vd(b), y0_vd(a))); }

#define Y0_B2(name, L, S, op) Y0I y0_xmm name(y0_xmm a, y0_xmm b) { return S(op(L(a), L(b))); }
Y0_B2(y0_paddb, y0_v8, y0_x8, vaddq_u8)
Y0_B2(y0_paddw, y0_v16, y0_x16, vaddq_u16)
Y0_B2(y0_paddd, y0_vd, y0_xd, vaddq_u32)
Y0_B2(y0_paddq, y0_vq, y0_xq, vaddq_u64)
Y0_B2(y0_psubb, y0_v8, y0_x8, vsubq_u8)
Y0_B2(y0_psubw, y0_v16, y0_x16, vsubq_u16)
Y0_B2(y0_psubd, y0_vd, y0_xd, vsubq_u32)
Y0_B2(y0_psubq, y0_vq, y0_xq, vsubq_u64)
Y0_B2(y0_pcmpeqb, y0_v8, y0_x8, vceqq_u8)
Y0_B2(y0_pcmpeqw, y0_v16, y0_x16, vceqq_u16)
Y0_B2(y0_pcmpeqd, y0_vd, y0_xd, vceqq_u32)
Y0_B2(y0_pcmpeqq, y0_vq, y0_xq, vceqq_u64)
Y0_B2(y0_punpcklbw, y0_v8, y0_x8, vzip1q_u8)
Y0_B2(y0_punpckhbw, y0_v8, y0_x8, vzip2q_u8)
Y0_B2(y0_punpcklwd, y0_v16, y0_x16, vzip1q_u16)
Y0_B2(y0_punpckhwd, y0_v16, y0_x16, vzip2q_u16)
Y0_B2(y0_punpckldq, y0_vd, y0_xd, vzip1q_u32)
Y0_B2(y0_punpckhdq, y0_vd, y0_xd, vzip2q_u32)
Y0_B2(y0_punpcklqdq, y0_vq, y0_xq, vzip1q_u64)
Y0_B2(y0_punpckhqdq, y0_vq, y0_xq, vzip2q_u64)
Y0_B2(y0_paddusb, y0_v8, y0_x8, vqaddq_u8)
Y0_B2(y0_paddusw, y0_v16, y0_x16, vqaddq_u16)
Y0_B2(y0_psubusb, y0_v8, y0_x8, vqsubq_u8)
Y0_B2(y0_psubusw, y0_v16, y0_x16, vqsubq_u16)
Y0_B2(y0_pavgb, y0_v8, y0_x8, vrhaddq_u8)
Y0_B2(y0_pavgw, y0_v16, y0_x16, vrhaddq_u16)
Y0_B2(y0_pmullw, y0_v16, y0_x16, vmulq_u16)
Y0_B2(y0_pmulld, y0_vd, y0_xd, vmulq_u32)
#define Y0_B2S(name, L, S, op, RS, RU) Y0I y0_xmm name(y0_xmm a, y0_xmm b) { return S(RU(op(RS(L(a)), RS(L(b))))); }
Y0_B2S(y0_pcmpgtb, y0_v8, y0_x8, vcgtq_s8, vreinterpretq_s8_u8, )
Y0_B2S(y0_pcmpgtw, y0_v16, y0_x16, vcgtq_s16, vreinterpretq_s16_u16, )
Y0_B2S(y0_pcmpgtd, y0_vd, y0_xd, vcgtq_s32, vreinterpretq_s32_u32, )
Y0_B2S(y0_pcmpgtq, y0_vq, y0_xq, vcgtq_s64, vreinterpretq_s64_u64, )
Y0_B2S(y0_paddsb, y0_v8, y0_x8, vqaddq_s8, vreinterpretq_s8_u8, vreinterpretq_u8_s8)
Y0_B2S(y0_paddsw, y0_v16, y0_x16, vqaddq_s16, vreinterpretq_s16_u16, vreinterpretq_u16_s16)
Y0_B2S(y0_psubsb, y0_v8, y0_x8, vqsubq_s8, vreinterpretq_s8_u8, vreinterpretq_u8_s8)
Y0_B2S(y0_psubsw, y0_v16, y0_x16, vqsubq_s16, vreinterpretq_s16_u16, vreinterpretq_u16_s16)
Y0I y0_xmm y0_pmulhw(y0_xmm a, y0_xmm b) {
    int16x8_t x = vreinterpretq_s16_u16(y0_v16(a)), y = vreinterpretq_s16_u16(y0_v16(b));
    int32x4_t lo = vmull_s16(vget_low_s16(x), vget_low_s16(y)), hi = vmull_high_s16(x, y);
    return y0_x16(vreinterpretq_u16_s16(vuzp2q_s16(vreinterpretq_s16_s32(lo), vreinterpretq_s16_s32(hi))));
}
Y0I y0_xmm y0_pmulhuw(y0_xmm a, y0_xmm b) {
    uint16x8_t x = y0_v16(a), y = y0_v16(b);
    uint32x4_t lo = vmull_u16(vget_low_u16(x), vget_low_u16(y)), hi = vmull_high_u16(x, y);
    return y0_x16(vuzp2q_u16(vreinterpretq_u16_u32(lo), vreinterpretq_u16_u32(hi)));
}
Y0I y0_xmm y0_pmuludq(y0_xmm a, y0_xmm b) { return y0_xq(vmull_u32(vmovn_u64(y0_vq(a)), vmovn_u64(y0_vq(b)))); }
Y0I y0_xmm y0_pmaddwd(y0_xmm a, y0_xmm b) {
    int16x8_t x = vreinterpretq_s16_u16(y0_v16(a)), y = vreinterpretq_s16_u16(y0_v16(b));
    int32x4_t lo = vmull_s16(vget_low_s16(x), vget_low_s16(y)), hi = vmull_high_s16(x, y);
    return y0_xd(vreinterpretq_u32_s32(vpaddq_s32(lo, hi)));
}
_Noreturn void y0_fastfail(y0_ctx *c, uint64_t va);
void y0_xsave(y0_ctx *c, uint64_t va, int kind, uint64_t rfbm);
#define Y0_FTOP(c) (*(uint32_t *)((c)->x87 + 64))
Y0I double *y0_st(y0_ctx *c, int i) { return &((double *)c->x87)[(Y0_FTOP(c) + (uint32_t)i) & 7]; }
Y0I void y0_fpush(y0_ctx *c, double v) { Y0_FTOP(c) = (Y0_FTOP(c) - 1) & 7; *y0_st(c, 0) = v; }
Y0I void y0_fpop(y0_ctx *c) { Y0_FTOP(c) = (Y0_FTOP(c) + 1) & 7; }
Y0I double y0_ld80(const void *p) {
    uint64_t m; uint16_t se;
    memcpy(&m, p, 8); memcpy(&se, (const uint8_t *)p + 8, 2);
    int e = se & 0x7fff;
    double v;
    if (e == 0x7fff) v = (m << 1) ? __builtin_nan("") : __builtin_inf();
    else if (!m) v = 0.0;
    else v = __builtin_ldexp((double)m, e - 16383 - 63);
    return (se & 0x8000) ? -v : v;
}
Y0I void y0_st80(void *p, double v) {
    uint64_t m = 0; uint16_t se = __builtin_signbit(v) ? 0x8000 : 0;
    if (__builtin_isnan(v)) { m = 0xc000000000000000ull; se |= 0x7fff; }
    else if (__builtin_isinf(v)) { m = 0x8000000000000000ull; se |= 0x7fff; }
    else if (v != 0) {
        int e; double f = __builtin_frexp(__builtin_fabs(v), &e);
        m = (uint64_t)__builtin_ldexp(f, 64);
        se |= (uint16_t)(e - 1 + 16383);
    }
    memcpy(p, &m, 8); memcpy((uint8_t *)p + 8, &se, 2);
}
#define Y0_FCW_(c) (*(uint16_t *)((c)->x87 + 72))
#define Y0_FCW(c) ((uint16_t)(Y0_FCW_(c) ^ 0x27f))
Y0I double y0_frnd(double v, int rc) { return rc == 0 ? __builtin_roundeven(v) : rc == 1 ? __builtin_floor(v) : rc == 2 ? __builtin_ceil(v) : __builtin_trunc(v); }
Y0I int64_t y0_f2i(double v, int bits, int mode) {
    double r = y0_frnd(v, mode == 1 ? 3 : mode >= 4 ? mode - 4 : 0);
    double lim = __builtin_ldexp(1.0, bits - 1);
    if (!(r >= -lim && r < lim)) return bits == 64 ? INT64_MIN : bits == 32 ? INT32_MIN : INT16_MIN;
    return (int64_t)r;
}
Y0I y0_xmm y0_psadbw(y0_xmm a, y0_xmm b) { return y0_xq(vpaddlq_u32(vpaddlq_u16(vpaddlq_u8(vabdq_u8(y0_v8(a), y0_v8(b)))))); }
Y0I y0_xmm y0_packsswb(y0_xmm a, y0_xmm b) { return y0_x8(vreinterpretq_u8_s8(vcombine_s8(vqmovn_s16(vreinterpretq_s16_u16(y0_v16(a))), vqmovn_s16(vreinterpretq_s16_u16(y0_v16(b)))))); }
Y0I y0_xmm y0_packuswb(y0_xmm a, y0_xmm b) { return y0_x8(vcombine_u8(vqmovun_s16(vreinterpretq_s16_u16(y0_v16(a))), vqmovun_s16(vreinterpretq_s16_u16(y0_v16(b))))); }
Y0I y0_xmm y0_packssdw(y0_xmm a, y0_xmm b) { return y0_x16(vreinterpretq_u16_s16(vcombine_s16(vqmovn_s32(vreinterpretq_s32_u32(y0_vd(a))), vqmovn_s32(vreinterpretq_s32_u32(y0_vd(b)))))); }
Y0I y0_xmm y0_packusdw(y0_xmm a, y0_xmm b) { return y0_x16(vcombine_u16(vqmovun_s32(vreinterpretq_s32_u32(y0_vd(a))), vqmovun_s32(vreinterpretq_s32_u32(y0_vd(b))))); }

#define Y0_PSL(name, L, S, vsh, dup, w) Y0I y0_xmm name(y0_xmm a, uint64_t n) { if (n > w - 1) return (y0_xmm){0}; return S(vsh(L(a), dup((int)n))); }
#define Y0_PSR(name, L, S, vsh, dup, w) Y0I y0_xmm name(y0_xmm a, uint64_t n) { if (n > w - 1) return (y0_xmm){0}; return S(vsh(L(a), dup(-(int)n))); }
#define Y0_PSA(name, L, S, vsh, dup, w, RS, RU) Y0I y0_xmm name(y0_xmm a, uint64_t n) { if (n > w - 1) n = w - 1; return S(RU(vsh(RS(L(a)), dup(-(int)n)))); }
Y0_PSL(y0_psllw, y0_v16, y0_x16, vshlq_u16, vdupq_n_s16, 16)
Y0_PSL(y0_pslld, y0_vd, y0_xd, vshlq_u32, vdupq_n_s32, 32)
Y0_PSL(y0_psllq, y0_vq, y0_xq, vshlq_u64, vdupq_n_s64, 64)
Y0_PSR(y0_psrlw, y0_v16, y0_x16, vshlq_u16, vdupq_n_s16, 16)
Y0_PSR(y0_psrld, y0_vd, y0_xd, vshlq_u32, vdupq_n_s32, 32)
Y0_PSR(y0_psrlq, y0_vq, y0_xq, vshlq_u64, vdupq_n_s64, 64)
Y0_PSA(y0_psraw, y0_v16, y0_x16, vshlq_s16, vdupq_n_s16, 16, vreinterpretq_s16_u16, vreinterpretq_u16_s16)
Y0_PSA(y0_psrad, y0_vd, y0_xd, vshlq_s32, vdupq_n_s32, 32, vreinterpretq_s32_u32, vreinterpretq_u32_s32)

Y0I y0_xmm y0_blendvps(y0_xmm a, y0_xmm b, y0_xmm m) {
    uint32x4_t k = vreinterpretq_u32_s32(vshrq_n_s32(vreinterpretq_s32_u32(y0_vd(m)), 31));
    return y0_xd(vbslq_u32(k, y0_vd(b), y0_vd(a)));
}
Y0I y0_xmm y0_blendvpd(y0_xmm a, y0_xmm b, y0_xmm m) {
    uint64x2_t k = vreinterpretq_u64_s64(vshrq_n_s64(vreinterpretq_s64_u64(y0_vq(m)), 63));
    return y0_xq(vbslq_u64(k, y0_vq(b), y0_vq(a)));
}
Y0I uint32_t y0_movmskps(y0_xmm x) {
    const int32_t sh[4] = { 0, 1, 2, 3 };
    return vaddvq_u32(vshlq_u32(vshrq_n_u32(y0_vd(x), 31), vld1q_s32(sh)));
}
Y0I uint32_t y0_pmovmskb(y0_xmm x) {
    const int8_t sh[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3, 4, 5, 6, 7 };
    uint8x16_t t = vshlq_u8(vshrq_n_u8(y0_v8(x), 7), vld1q_s8(sh));
    return (uint32_t)vaddv_u8(vget_low_u8(t)) | ((uint32_t)vaddv_u8(vget_high_u8(t)) << 8);
}

Y0I y0_xmm y0_cvtdq2ps(y0_xmm x) { return y0_xd(vreinterpretq_u32_f32(vcvtq_f32_s32(vreinterpretq_s32_u32(y0_vd(x))))); }
Y0I y0_xmm y0_cvtf2i(float32x4_t f) {
    uint32x4_t ok = vandq_u32(vcgeq_f32(f, vdupq_n_f32(-2147483648.0f)), vcltq_f32(f, vdupq_n_f32(2147483648.0f)));
    return y0_xd(vbslq_u32(ok, vreinterpretq_u32_s32(vcvtq_s32_f32(f)), vdupq_n_u32(0x80000000u)));
}
Y0I y0_xmm y0_cvttps2dq(y0_xmm x) { return y0_cvtf2i(y0_vf(x)); }
Y0I y0_xmm y0_cvtps2dq(y0_xmm x) { return y0_cvtf2i(vrndiq_f32(y0_vf(x))); }
Y0I y0_xmm y0_roundps(y0_xmm x, int mode) {
    float32x4_t f = y0_vf(x), r;
    if (mode & 4) r = vrndiq_f32(f);
    else switch (mode & 3) { case 0: r = vrndnq_f32(f); break; case 1: r = vrndmq_f32(f); break; case 2: r = vrndpq_f32(f); break; default: r = vrndq_f32(f); break; }
    return y0_xd(vbslq_u32(vceqq_f32(f, f), vreinterpretq_u32_f32(r), vorrq_u32(y0_vd(x), vdupq_n_u32(0x00400000u))));
}
Y0I y0_xmm y0_roundpd(y0_xmm x, int mode) {
    float64x2_t f = y0_vg(x), r;
    if (mode & 4) r = vrndiq_f64(f);
    else switch (mode & 3) { case 0: r = vrndnq_f64(f); break; case 1: r = vrndmq_f64(f); break; case 2: r = vrndpq_f64(f); break; default: r = vrndq_f64(f); break; }
    return y0_xq(vbslq_u64(vceqq_f64(f, f), vreinterpretq_u64_f64(r), vorrq_u64(y0_vq(x), vdupq_n_u64(0x0008000000000000ull))));
}
Y0I y0_xmm y0_cvtps2pd(y0_xmm x) { return y0_xq(vreinterpretq_u64_f64(vcvt_f64_f32(vget_low_f32(y0_vf(x))))); }
Y0I y0_xmm y0_cvtpd2ps(y0_xmm x) { return y0_xd(vreinterpretq_u32_f32(vcombine_f32(vcvt_f32_f64(y0_vg(x)), vdup_n_f32(0)))); }
Y0I y0_xmm y0_cvtdq2pd(y0_xmm x) { return y0_xq(vreinterpretq_u64_f64(vcvtq_f64_s64(vmovl_s32(vget_low_s32(vreinterpretq_s32_u32(y0_vd(x))))))); }

typedef int8_t y0_i8x16 __attribute__((ext_vector_type(16)));
typedef uint8_t y0_u8x16 __attribute__((ext_vector_type(16)));
typedef int16_t y0_i16x8 __attribute__((ext_vector_type(8)));
typedef uint16_t y0_u16x8 __attribute__((ext_vector_type(8)));
typedef int32_t y0_i32x4 __attribute__((ext_vector_type(4)));
typedef uint32_t y0_u32x4 __attribute__((ext_vector_type(4)));
typedef int64_t y0_i64x2 __attribute__((ext_vector_type(2)));
typedef uint64_t y0_u64x2 __attribute__((ext_vector_type(2)));
#define Y0_PMOV(name, ST, DT, ...) Y0I y0_xmm name(y0_xmm b) { ST s; memcpy(&s, &b, 16); DT d = __builtin_convertvector(__builtin_shufflevector(s, s, __VA_ARGS__), DT); y0_xmm x; memcpy(&x, &d, 16); return x; }
Y0_PMOV(y0_pmovzxbw, y0_u8x16, y0_u16x8, 0, 1, 2, 3, 4, 5, 6, 7)
Y0_PMOV(y0_pmovsxbw, y0_i8x16, y0_i16x8, 0, 1, 2, 3, 4, 5, 6, 7)
Y0_PMOV(y0_pmovzxbd, y0_u8x16, y0_u32x4, 0, 1, 2, 3)
Y0_PMOV(y0_pmovsxbd, y0_i8x16, y0_i32x4, 0, 1, 2, 3)
Y0_PMOV(y0_pmovzxbq, y0_u8x16, y0_u64x2, 0, 1)
Y0_PMOV(y0_pmovsxbq, y0_i8x16, y0_i64x2, 0, 1)
Y0_PMOV(y0_pmovzxwd, y0_u16x8, y0_u32x4, 0, 1, 2, 3)
Y0_PMOV(y0_pmovsxwd, y0_i16x8, y0_i32x4, 0, 1, 2, 3)
Y0_PMOV(y0_pmovzxwq, y0_u16x8, y0_u64x2, 0, 1)
Y0_PMOV(y0_pmovsxwq, y0_i16x8, y0_i64x2, 0, 1)
Y0_PMOV(y0_pmovzxdq, y0_u32x4, y0_u64x2, 0, 1)
Y0_PMOV(y0_pmovsxdq, y0_i32x4, y0_i64x2, 0, 1)

Y0I int16x8_t y0_s16(y0_xmm x) { return vreinterpretq_s16_u16(y0_v16(x)); }
Y0I y0_xmm y0_xs16(int16x8_t v) { return y0_x16(vreinterpretq_u16_s16(v)); }
Y0I y0_xmm y0_pmaddubsw(y0_xmm a, y0_xmm b) {
    uint8x16_t x = y0_v8(a);
    int8x16_t y = vreinterpretq_s8_u8(y0_v8(b));
    int16x8_t lo = vmulq_s16(vreinterpretq_s16_u16(vmovl_u8(vget_low_u8(x))), vmovl_s8(vget_low_s8(y)));
    int16x8_t hi = vmulq_s16(vreinterpretq_s16_u16(vmovl_high_u8(x)), vmovl_high_s8(y));
    return y0_xs16(vqaddq_s16(vuzp1q_s16(lo, hi), vuzp2q_s16(lo, hi)));
}
Y0I y0_xmm y0_pmulhrsw(y0_xmm a, y0_xmm b) {
    int16x8_t x = y0_s16(a), y = y0_s16(b);
    int32x4_t r = vdupq_n_s32(0x4000);
    int32x4_t lo = vaddq_s32(vmull_s16(vget_low_s16(x), vget_low_s16(y)), r), hi = vaddq_s32(vmull_high_s16(x, y), r);
    return y0_xs16(vcombine_s16(vshrn_n_s32(lo, 15), vshrn_n_s32(hi, 15)));
}
#define Y0_PSIGN(name, L, S, T, RS, RU, neg, ltz, eqz, bsl, bic) Y0I y0_xmm name(y0_xmm a, y0_xmm b) { \
    T x = RS(L(a)), y = RS(L(b)); return S(bic(RU(bsl(ltz(y), neg(x), x)), eqz(y))); }
Y0_PSIGN(y0_psignb, y0_v8, y0_x8, int8x16_t, vreinterpretq_s8_u8, vreinterpretq_u8_s8, vnegq_s8, vcltzq_s8, vceqzq_s8, vbslq_s8, vbicq_u8)
Y0_PSIGN(y0_psignw, y0_v16, y0_x16, int16x8_t, vreinterpretq_s16_u16, vreinterpretq_u16_s16, vnegq_s16, vcltzq_s16, vceqzq_s16, vbslq_s16, vbicq_u16)
Y0_PSIGN(y0_psignd, y0_vd, y0_xd, int32x4_t, vreinterpretq_s32_u32, vreinterpretq_u32_s32, vnegq_s32, vcltzq_s32, vceqzq_s32, vbslq_s32, vbicq_u32)
Y0I y0_xmm y0_phaddw(y0_xmm a, y0_xmm b) { return y0_x16(vpaddq_u16(y0_v16(a), y0_v16(b))); }
Y0I y0_xmm y0_phaddd(y0_xmm a, y0_xmm b) { return y0_xd(vpaddq_u32(y0_vd(a), y0_vd(b))); }
Y0I y0_xmm y0_phsubw(y0_xmm a, y0_xmm b) { return y0_x16(vsubq_u16(vuzp1q_u16(y0_v16(a), y0_v16(b)), vuzp2q_u16(y0_v16(a), y0_v16(b)))); }
Y0I y0_xmm y0_phsubd(y0_xmm a, y0_xmm b) { return y0_xd(vsubq_u32(vuzp1q_u32(y0_vd(a), y0_vd(b)), vuzp2q_u32(y0_vd(a), y0_vd(b)))); }
Y0I y0_xmm y0_phaddsw(y0_xmm a, y0_xmm b) { int16x8_t x = y0_s16(a), y = y0_s16(b); return y0_xs16(vqaddq_s16(vuzp1q_s16(x, y), vuzp2q_s16(x, y))); }
Y0I y0_xmm y0_phsubsw(y0_xmm a, y0_xmm b) { int16x8_t x = y0_s16(a), y = y0_s16(b); return y0_xs16(vqsubq_s16(vuzp1q_s16(x, y), vuzp2q_s16(x, y))); }

static __attribute__((noinline, cold)) y0_xmm y0_sqrtpd_slow(y0_xmm b) { y0_xmm x; for (int i = 0; i < 2; i++) x.q[i] = y0_sqrt64(b.q[i]); return x; }
Y0I y0_xmm y0_sqrtpd(y0_xmm b) {
    float64x2_t r = vsqrtq_f64(y0_vg(b));
    uint64x2_t ok = vceqq_f64(r, r);
    if (__builtin_expect((vgetq_lane_u64(ok, 0) & vgetq_lane_u64(ok, 1)) == 0, 0)) return y0_sqrtpd_slow(b);
    return y0_xq(vreinterpretq_u64_f64(r));
}
Y0I uint32_t y0_movmskpd(y0_xmm x) { return (uint32_t)(x.q[0] >> 63) | (uint32_t)(x.q[1] >> 63) << 1; }
Y0I y0_xmm y0_haddps(y0_xmm a, y0_xmm b) { return y0_addps(y0_xd(vuzp1q_u32(y0_vd(a), y0_vd(b))), y0_xd(vuzp2q_u32(y0_vd(a), y0_vd(b)))); }
Y0I y0_xmm y0_hsubps(y0_xmm a, y0_xmm b) { return y0_subps(y0_xd(vuzp1q_u32(y0_vd(a), y0_vd(b))), y0_xd(vuzp2q_u32(y0_vd(a), y0_vd(b)))); }
Y0I y0_xmm y0_haddpd(y0_xmm a, y0_xmm b) { return y0_addpd(Y0_SHUFQ(a, b, 0, 2), Y0_SHUFQ(a, b, 1, 3)); }
Y0I y0_xmm y0_hsubpd(y0_xmm a, y0_xmm b) { return y0_subpd(Y0_SHUFQ(a, b, 0, 2), Y0_SHUFQ(a, b, 1, 3)); }
Y0I y0_xmm y0_addsubps(y0_xmm a, y0_xmm b) { y0_xmm s = y0_subps(a, b), d = y0_addps(a, b); return Y0_SHUF(s, d, 0, 5, 2, 7); }
Y0I y0_xmm y0_addsubpd(y0_xmm a, y0_xmm b) { y0_xmm s = y0_subpd(a, b), d = y0_addpd(a, b); return Y0_SHUFQ(s, d, 0, 3); }

Y0I y0_xmm y0_mpsadbw(y0_xmm a, y0_xmm b, int imm) {
    int o1 = (imm >> 2 & 1) * 4, o2 = (imm & 3) * 4;
    y0_xmm r;
    for (int i = 0; i < 8; i++) {
        int t = 0;
        for (int j = 0; j < 4; j++) t += __builtin_abs((int)a.b[o1 + i + j] - (int)b.b[o2 + j]);
        r.w[i] = (uint16_t)t;
    }
    return r;
}
Y0I y0_xmm y0_pmuldq(y0_xmm a, y0_xmm b) { return y0_xq(vreinterpretq_u64_s64(vmull_s32(vmovn_s64(vreinterpretq_s64_u64(y0_vq(a))), vmovn_s64(vreinterpretq_s64_u64(y0_vq(b)))))); }
Y0I y0_xmm y0_pblendvb(y0_xmm a, y0_xmm b, y0_xmm m) { return y0_x8(vbslq_u8(vcltzq_s8(vreinterpretq_s8_u8(y0_v8(m))), y0_v8(b), y0_v8(a))); }

Y0I y0_xmm y0_aesenc(y0_xmm a, y0_xmm k) { return y0_x8(veorq_u8(vaesmcq_u8(vaeseq_u8(y0_v8(a), vdupq_n_u8(0))), y0_v8(k))); }
Y0I y0_xmm y0_aesenclast(y0_xmm a, y0_xmm k) { return y0_x8(veorq_u8(vaeseq_u8(y0_v8(a), vdupq_n_u8(0)), y0_v8(k))); }
Y0I y0_xmm y0_aesdec(y0_xmm a, y0_xmm k) { return y0_x8(veorq_u8(vaesimcq_u8(vaesdq_u8(y0_v8(a), vdupq_n_u8(0))), y0_v8(k))); }
Y0I y0_xmm y0_aesdeclast(y0_xmm a, y0_xmm k) { return y0_x8(veorq_u8(vaesdq_u8(y0_v8(a), vdupq_n_u8(0)), y0_v8(k))); }
Y0I y0_xmm y0_aesimc(y0_xmm a) { return y0_x8(vaesimcq_u8(y0_v8(a))); }
Y0I y0_xmm y0_aeskeygenassist(y0_xmm a, uint32_t rcon) {
    static const uint8_t inv[16] = { 0, 13, 10, 7, 4, 1, 14, 11, 8, 5, 2, 15, 12, 9, 6, 3 };
    y0_xmm z = y0_x8(vqtbl1q_u8(vaeseq_u8(y0_v8(a), vdupq_n_u8(0)), vld1q_u8(inv))), r;
    r.d[0] = z.d[1]; r.d[1] = ((z.d[1] >> 8) | (z.d[1] << 24)) ^ rcon;
    r.d[2] = z.d[3]; r.d[3] = ((z.d[3] >> 8) | (z.d[3] << 24)) ^ rcon;
    return r;
}
Y0I y0_xmm y0_pclmulqdq(y0_xmm a, y0_xmm b, int imm) {
    poly128_t p = vmull_p64((poly64_t)a.q[imm & 1], (poly64_t)b.q[(imm >> 4) & 1]);
    y0_xmm r; memcpy(&r, &p, 16); return r;
}

Y0I int y0_pstr_len(y0_xmm v, int n, int wide) {
    for (int i = 0; i < n; i++) if (wide ? !v.w[i] : !v.b[i]) return i;
    return n;
}
Y0I int y0_pstr_el(y0_xmm v, int i, int fmt) {
    switch (fmt) { case 0: return v.b[i]; case 1: return v.w[i]; case 2: return v.sb[i]; default: return v.sw[i]; }
}
Y0I void y0_pcmpstr(y0_ctx *c, y0_xmm a, y0_xmm b, int imm, int expl, int w64, int mask) {
    int fmt = imm & 3, wide = fmt & 1, n = wide ? 8 : 16, agg = (imm >> 2) & 3, pol = (imm >> 4) & 3;
    int la, lb;
    if (expl) {
        int64_t ra = w64 ? (int64_t)c->rax : (int64_t)(int32_t)c->rax, rd = w64 ? (int64_t)c->rdx : (int64_t)(int32_t)c->rdx;
        if (ra < 0) ra = -ra;
        if (rd < 0) rd = -rd;
        la = ra > n || ra < 0 ? n : (int)ra;
        lb = rd > n || rd < 0 ? n : (int)rd;
    } else {
        la = y0_pstr_len(a, n, wide);
        lb = y0_pstr_len(b, n, wide);
    }
    uint32_t r1 = 0;
    for (int j = 0; j < n; j++) {
        int bit = 0;
        if (agg == 0) {
            for (int i = 0; i < n && !bit; i++) bit = i < la && j < lb && y0_pstr_el(a, i, fmt) == y0_pstr_el(b, j, fmt);
        } else if (agg == 1) {
            for (int i = 0; i + 1 < n && !bit; i += 2) {
                int v = y0_pstr_el(b, j, fmt);
                int ge = i < la && j < lb && v >= y0_pstr_el(a, i, fmt);
                int le = i + 1 < la && j < lb && v <= y0_pstr_el(a, i + 1, fmt);
                bit = ge && le;
            }
        } else if (agg == 2) {
            bit = (j >= la && j >= lb) ? 1 : (j < la && j < lb) ? y0_pstr_el(a, j, fmt) == y0_pstr_el(b, j, fmt) : 0;
        } else {
            bit = 1;
            for (int i = 0; i < n - j && bit; i++) {
                int k = j + i;
                int av = i < la, bv = k < lb;
                bit = !av ? 1 : !bv ? 0 : y0_pstr_el(a, i, fmt) == y0_pstr_el(b, k, fmt);
            }
        }
        r1 |= (uint32_t)bit << j;
    }
    uint32_t all = (1u << n) - 1, r2 = r1;
    if (pol == 1) r2 = ~r1 & all;
    else if (pol == 3) r2 = (r1 ^ ((1u << lb) - 1)) & all;
    c->rflags &= ~(uint64_t)(Y0_CF | Y0_ZF | Y0_SF | Y0_OF | Y0_AF | Y0_PF);
    c->fundef = 0;
    if (r2) c->rflags |= Y0_CF;
    if (lb < n) c->rflags |= Y0_ZF;
    if (la < n) c->rflags |= Y0_SF;
    if (r2 & 1) c->rflags |= Y0_OF;
    if (!mask) {
        c->rcx = !r2 ? (uint64_t)n : (imm & 0x40) ? (uint64_t)(31 - __builtin_clz(r2)) : (uint64_t)__builtin_ctz(r2);
        return;
    }
    y0_xmm m = { 0 };
    if (imm & 0x40) {
        for (int j = 0; j < n; j++) if ((r2 >> j) & 1) { if (wide) m.w[j] = 0xffff; else m.b[j] = 0xff; }
    } else m.d[0] = r2;
    c->xmm[0] = m;
}
Y0I uint16_t y0_f2h(float f, int rm) {
    int o = fegetround();
    fesetround(rm == 0 ? FE_TONEAREST : rm == 1 ? FE_DOWNWARD : rm == 2 ? FE_UPWARD : FE_TOWARDZERO);
    volatile float vf = f;
    __fp16 h = (__fp16)vf;
    fesetround(o);
    uint16_t r;
    memcpy(&r, &h, 2);
    return r;
}
Y0I uint32_t y0_fma32(uint32_t x, uint32_t y, uint32_t z, int nm, int na, uint32_t n1, uint32_t n2, uint32_t n3) {
    float fx = y0_f32(x), fz = y0_f32(z);
    uint32_t r = y0_u32(__builtin_fmaf(nm ? -fx : fx, y0_f32(y), na ? -fz : fz));
    if (__builtin_expect(y0_isnan32(r), 0)) {
        if (y0_isnan32(n1)) return n1 | 0x00400000u;
        if (y0_isnan32(n2)) return n2 | 0x00400000u;
        if (y0_isnan32(n3)) return n3 | 0x00400000u;
        return 0xffc00000u;
    }
    return r;
}
Y0I uint64_t y0_fma64(uint64_t x, uint64_t y, uint64_t z, int nm, int na, uint64_t n1, uint64_t n2, uint64_t n3) {
    double fx = y0_f64(x), fz = y0_f64(z);
    uint64_t r = y0_u64(__builtin_fma(nm ? -fx : fx, y0_f64(y), na ? -fz : fz));
    if (__builtin_expect(y0_isnan64(r), 0)) {
        if (y0_isnan64(n1)) return n1 | 0x0008000000000000ull;
        if (y0_isnan64(n2)) return n2 | 0x0008000000000000ull;
        if (y0_isnan64(n3)) return n3 | 0x0008000000000000ull;
        return 0xfff8000000000000ull;
    }
    return r;
}

#endif
