#include "host.h"
#include <mach/mach_time.h>

void y0_trap(y0_ctx* c, uint64_t va, const char* why) {
    y0_fatal("trap at 0x%llx (rva 0x%llx): %s", (unsigned long long)va, (unsigned long long)(va - y0_main.image_base), why);
}

void y0_cpuid(y0_ctx* c) {
    uint32_t leaf = (uint32_t)c->rax, sub = (uint32_t)c->rcx, a = 0, b = 0, cc = 0, d = 0;
    switch (leaf) {
    case 0: a = 0xd; b = 0x756e6547; d = 0x49656e69; cc = 0x6c65746e; break;
    case 1: a = 0x000306c3; b = 0x00100800; cc = 0x00000001u | 1u << 9 | 1u << 19 | 1u << 20 | 1u << 23 | 1u << 13; d = 0x178bfbff; break;
    case 7: break;
    case 0x80000000: a = 0x80000004; break;
    case 0x80000001: cc = 1; d = 1u << 29 | 1u << 20 | 1u << 11; break;
    default: break;
    }
    (void)sub;
    c->rax = a; c->rbx = b; c->rcx = cc; c->rdx = d;
}

uint64_t y0_rdtsc(y0_ctx* c) {
    static mach_timebase_info_data_t tb;
    if (!tb.denom) mach_timebase_info(&tb);
    return mach_absolute_time() * tb.numer / tb.denom * 3;
}
