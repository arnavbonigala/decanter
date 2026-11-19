#include "host.h"
#include <mach/mach_time.h>

void y0_backtrace(void);
void y0_trap(y0_ctx* c, uint64_t va, const char* why) {
    fprintf(stderr, "[y0 trap] guest call stack:\n");
    y0_backtrace();
    y0_fatal("trap at 0x%llx (rva 0x%llx): %s", (unsigned long long)va, (unsigned long long)(va - y0_main.image_base), why);
}

int y0_eh_active(y0_ctx* c);
void y0_raise_at(y0_ctx* c, uint32_t code, uint64_t addr, int from_thunk);
void y0_fault(y0_ctx* c, uint64_t va, uint32_t code) {
    if (y0_eh_active(c)) y0_raise_at(c, code, va, 0);
    y0_trap(c, va, code == 0xC0000094u ? "#DE divide by zero" : code == 0xC0000095u ? "#DE overflow" : code == 0x80000003u ? "int3" : "exception continued");
}

_Noreturn void y0_fastfail(y0_ctx* c, uint64_t va) {
    y0_fatal("__fastfail(%llu) at %llx: the program terminated itself (STATUS_STACK_BUFFER_OVERRUN)", (unsigned long long)(uint32_t)c->rcx, (unsigned long long)va);
}

void y0_cpuid(y0_ctx* c) {
    uint32_t leaf = (uint32_t)c->rax, sub = (uint32_t)c->rcx, a = 0, b = 0, cc = 0, d = 0;
    switch (leaf) {
    case 0: a = 0xd; b = 0x756e6547; d = 0x49656e69; cc = 0x6c65746e; break;
    case 1: a = 0x000306c3; b = 0x00100800; cc = 0x00000001u | 1u << 9 | 1u << 19 | 1u << 23 | 1u << 13; d = 0x178bfbff; break;
    case 7: break;
    case 0x80000000: a = 0x80000004; break;
    case 0x80000001: cc = 1; d = 1u << 29 | 1u << 20 | 1u << 11; break;
    default: break;
    }
    (void)sub;
    c->rax = a; c->rbx = b; c->rcx = cc; c->rdx = d;
}

uint64_t y0_guest_call(y0_ctx* c, uint64_t va, int n, const uint64_t* args) {
    y0_ctx s = *c;
    uint64_t sp = (c->rsp - 0x80) & ~0xfull;
    int stack_args = n > 4 ? n - 4 : 0;
    sp -= (uint64_t)(0x20 + 8 * stack_args + 15) & ~0xfull;
    for (int i = 4; i < n; i++) *(uint64_t*)(sp + 0x20 + 8 * (i - 4)) = args[i];
    sp -= 8;
    *(uint64_t*)sp = 0;
    s.rsp = sp;
    if (n > 0) s.rcx = args[0];
    if (n > 1) s.rdx = args[1];
    if (n > 2) s.r8 = args[2];
    if (n > 3) s.r9 = args[3];
    y0_ctx* prev = y0_tls_ctx;
    if (prev == c) y0_tls_ctx = &s;
    y0_dispatch(&s, va);
    if (prev == c) y0_tls_ctx = prev;
    return s.rax;
}

uint64_t y0_rdtsc(y0_ctx* c) {
    static mach_timebase_info_data_t tb;
    if (!tb.denom) mach_timebase_info(&tb);
    return mach_absolute_time() * tb.numer / tb.denom * 3;
}

void y0_set_mxcsr(y0_ctx* c) {
    uint64_t fpcr;
    __asm__ volatile("mrs %0, fpcr" : "=r"(fpcr));
    static const uint64_t rmode[4] = { 0, 2, 1, 3 };
    fpcr &= ~((3ull << 22) | (1ull << 24));
    fpcr |= rmode[(c->mxcsr >> 13) & 3] << 22;
    if (c->mxcsr & 0x8040) fpcr |= 1ull << 24;
    __asm__ volatile("msr fpcr, %0" : : "r"(fpcr));
}
