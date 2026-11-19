#ifndef Y0CTX_H
#define Y0CTX_H

#include <stdint.h>
#include <string.h>

typedef union y0_xmm {
    uint8_t b[16];
    uint16_t w[4 * 2];
    uint32_t d[4];
    uint64_t q[2];
    int8_t sb[16];
    int16_t sw[8];
    int32_t sd[4];
    int64_t sq[2];
    float f[4];
    double g[2];
} y0_xmm;

enum {
    Y0_CF = 1 << 0,
    Y0_PF = 1 << 2,
    Y0_AF = 1 << 4,
    Y0_ZF = 1 << 6,
    Y0_SF = 1 << 7,
    Y0_DF = 1 << 10,
    Y0_OF = 1 << 11,
};

typedef struct y0_ctx {
    uint64_t rax, rcx, rdx, rbx, rsp, rbp, rsi, rdi;
    uint64_t r8, r9, r10, r11, r12, r13, r14, r15;
    uint64_t rip;
    uint64_t rflags;
    uint32_t fundef;
    uint32_t mxcsr;
    uint64_t gs_base;
    uint64_t fs_base;
    y0_xmm xmm[16];
    uint8_t x87[512];
    void *host;
    uint64_t mm[8];
    y0_xmm ymmh[16];
} y0_ctx;

void y0_dispatch(y0_ctx *c, uint64_t target_va);
void y0_trap(y0_ctx *c, uint64_t va, const char *why);
void y0_fault(y0_ctx *c, uint64_t va, uint32_t code);
void y0_cpuid(y0_ctx *c);
uint64_t y0_rdtsc(y0_ctx *c);
void y0_set_mxcsr(y0_ctx *c);

#endif
