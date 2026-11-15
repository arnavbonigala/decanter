#ifndef Y0RT_H
#define Y0RT_H

#include "y0ctx.h"
#include <math.h>

#define Y0I static inline __attribute__((always_inline))

#ifdef Y0_TSO
#define Y0_ALD_(I, a_, v_) do { I x_ = __atomic_load_n((I *)(a_), __ATOMIC_ACQUIRE); memcpy(&(v_), &x_, sizeof(v_) < sizeof x_ ? sizeof(v_) : sizeof x_); } while (0)
#define Y0_AST_(I, a_, v_) do { I x_ = 0; memcpy(&x_, &(v_), sizeof(v_) < sizeof x_ ? sizeof(v_) : sizeof x_); __atomic_store_n((I *)(a_), x_, __ATOMIC_RELEASE); } while (0)
#define Y0_LD(T, a) ({ T v_; uint64_t a_ = (a); \
    if (sizeof(T) <= 8 && (a_ & (sizeof(T) - 1)) == 0) { \
        if (sizeof(T) == 1) Y0_ALD_(uint8_t, a_, v_); else if (sizeof(T) == 2) Y0_ALD_(uint16_t, a_, v_); \
        else if (sizeof(T) == 4) Y0_ALD_(uint32_t, a_, v_); else Y0_ALD_(uint64_t, a_, v_); \
    } else { __atomic_thread_fence(__ATOMIC_ACQUIRE); memcpy(&v_, (void *)a_, sizeof(T)); } v_; })
#define Y0_ST(T, a, v) do { T v_ = (v); uint64_t a_ = (a); \
    if (sizeof(T) <= 8 && (a_ & (sizeof(T) - 1)) == 0) { \
        if (sizeof(T) == 1) Y0_AST_(uint8_t, a_, v_); else if (sizeof(T) == 2) Y0_AST_(uint16_t, a_, v_); \
        else if (sizeof(T) == 4) Y0_AST_(uint32_t, a_, v_); else Y0_AST_(uint64_t, a_, v_); \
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
    switch (pred & 7) {
    case 0: return !un && a == b;
    case 1: return !un && a < b;
    case 2: return !un && a <= b;
    case 3: return un;
    case 4: return un || a != b;
    case 5: return un || !(a < b);
    case 6: return un || !(a <= b);
    default: return !un;
    }
}
Y0I int y0_fcmp64(uint64_t ua, uint64_t ub, int pred) {
    double a = y0_f64(ua), b = y0_f64(ub);
    int un = y0_isnan64(ua) || y0_isnan64(ub);
    switch (pred & 7) {
    case 0: return !un && a == b;
    case 1: return !un && a < b;
    case 2: return !un && a <= b;
    case 3: return un;
    case 4: return un || a != b;
    case 5: return un || !(a < b);
    case 6: return un || !(a <= b);
    default: return !un;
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

#endif
