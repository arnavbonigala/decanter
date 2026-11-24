#include "host.h"
#include <string.h>
#include <pthread.h>

#define CTX_RAX 0x78
#define CTX_RSP 0x98
#define CTX_RIP 0xf8
#define CTX_XMM0 0x1a0
#define CTX_MXCSR 0x34
#define CTX_EFLAGS 0x44
#define CTX_FLAGS 0x30

static uint64_t* reg(uint8_t* ctx, int r) { return (uint64_t*)(ctx + CTX_RAX + 8 * r); }

typedef struct { const uint32_t* tab; uint32_t n; uint64_t base; } dyn_tab;
static dyn_tab* dyn;
static int ndyn, capdyn;
static pthread_rwlock_t dyn_lk = PTHREAD_RWLOCK_INITIALIZER;
static const uint32_t* dyn_lookup(uint64_t pc, uint64_t* base) {
    const uint32_t* r = NULL;
    pthread_rwlock_rdlock(&dyn_lk);
    for (int i = 0; i < ndyn && !r; i++) {
        if (pc < dyn[i].base) continue;
        uint64_t rva = pc - dyn[i].base;
        for (uint32_t k = 0; k < dyn[i].n; k++) {
            const uint32_t* e = dyn[i].tab + 3 * k;
            if (rva >= e[0] && rva < e[1]) { r = e; if (base) *base = dyn[i].base; break; }
        }
    }
    pthread_rwlock_unlock(&dyn_lk);
    return r;
}
static const uint32_t* static_lookup(uint64_t pc);
uint64_t y0_image_base_of(uint64_t pc) {
    const y0_image* im = y0_image_for(pc);
    uint64_t b = 0;
    if (im && static_lookup(pc)) return im->image_base;
    if (dyn_lookup(pc, &b)) return b;
    return im ? im->image_base : 0;
}
const uint32_t* y0_lookup_function(uint64_t pc) {
    const uint32_t* e = static_lookup(pc);
    return e ? e : dyn_lookup(pc, NULL);
}
static void h_RtlAddFunctionTable(y0_ctx* c) {
    if (!c->rcx || !(uint32_t)c->rdx) { RET(c, 0); return; }
    pthread_rwlock_wrlock(&dyn_lk);
    if (ndyn == capdyn) {
        capdyn = capdyn ? capdyn * 2 : 256;
        dyn = realloc(dyn, (size_t)capdyn * sizeof *dyn);
        if (!dyn) y0_fatal("RtlAddFunctionTable: out of memory");
    }
    dyn[ndyn++] = (dyn_tab){ (const uint32_t*)c->rcx, (uint32_t)c->rdx, c->r8 };
    pthread_rwlock_unlock(&dyn_lk);
    RET(c, 1);
}
static void h_RtlDeleteFunctionTable(y0_ctx* c) {
    int found = 0;
    pthread_rwlock_wrlock(&dyn_lk);
    for (int i = 0; i < ndyn; i++)
        if (dyn[i].tab == (const uint32_t*)c->rcx) { dyn[i] = dyn[--ndyn]; found = 1; break; }
    pthread_rwlock_unlock(&dyn_lk);
    RET(c, found);
}
static void h_RtlInstallFunctionTableCallback(y0_ctx* c) {
    y0_fatal("RtlInstallFunctionTableCallback(base %llx, length %llx): callback-based dynamic function tables are not implemented", (unsigned long long)c->rdx, (unsigned long long)c->r8);
}
static const uint32_t* static_lookup(uint64_t pc) {
    const y0_image* im = y0_image_for(pc);
    if (!im || !im->pdata_size) return NULL;
    uint32_t rva = (uint32_t)(pc - im->image_base);
    const uint32_t* rf = (const uint32_t*)(im->base + im->pdata_rva);
    size_t lo = 0, hi = im->pdata_size / 12;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        const uint32_t* e = rf + 3 * mid;
        if (rva < e[0]) hi = mid;
        else if (rva >= e[1]) lo = mid + 1;
        else return e;
    }
    return NULL;
}

static void h_RtlLookupFunctionEntry(y0_ctx* c) {
    if (c->rdx) *(uint64_t*)c->rdx = y0_image_base_of(c->rcx);
    RET(c, y0_lookup_function(c->rcx));
}

static void h_RtlPcToFileHeader(y0_ctx* c) {
    uint64_t pc = c->rcx;
    uint64_t base = y0_image_base_of(pc);
    *(uint64_t*)c->rdx = base;
    RET(c, base);
}

void y0_capture_context(y0_ctx* c, uint8_t* ctx) {
    memset(ctx, 0, 0x4d0);
    *(uint32_t*)(ctx + CTX_FLAGS) = 0x10001f;
    *(uint32_t*)(ctx + CTX_MXCSR) = c->mxcsr;
    *(uint32_t*)(ctx + 0x100 + 24) = c->mxcsr;
    uint64_t r[16] = { c->rax, c->rcx, c->rdx, c->rbx, c->rsp + 8, c->rbp, c->rsi, c->rdi, c->r8, c->r9, c->r10, c->r11, c->r12, c->r13, c->r14, c->r15 };
    memcpy(ctx + CTX_RAX, r, sizeof r);
    *(uint64_t*)(ctx + CTX_RIP) = *(uint64_t*)c->rsp;
    for (int i = 0; i < 16; i++) memcpy(ctx + CTX_XMM0 + 16 * i, &c->xmm[i], 16);
}

static void h_RtlCaptureContext(y0_ctx* c) { y0_capture_context(c, (uint8_t*)c->rcx); }

static int in_epilog(uint64_t pc) {
    const uint8_t* p = (const uint8_t*)pc;
    for (int guard = 0; guard < 32; guard++) {
        if (p[0] == 0xc3) return 1;
        if (p[0] == 0xc2) return 1;
        if (p[0] == 0x48 && p[1] == 0x83 && p[2] == 0xc4) { p += 4; continue; }
        if (p[0] == 0x48 && p[1] == 0x81 && p[2] == 0xc4) { p += 7; continue; }
        if (p[0] == 0x48 && p[1] == 0x8d && (p[2] & 0x38) == 0x20) { p += (p[2] >> 6) == 1 ? 4 : 7; continue; }
        if (p[0] >= 0x58 && p[0] <= 0x5f) { p += 1; continue; }
        if (p[0] == 0x41 && p[1] >= 0x58 && p[1] <= 0x5f) { p += 2; continue; }
        if (p[0] == 0xe9 && guard > 0) return 1;
        return 0;
    }
    return 0;
}

static void emulate_epilog(uint8_t* ctx, uint64_t pc) {
    const uint8_t* p = (const uint8_t*)pc;
    uint64_t* rsp = reg(ctx, 4);
    for (;;) {
        if (p[0] == 0x48 && p[1] == 0x83 && p[2] == 0xc4) { *rsp += (int8_t)p[3]; p += 4; continue; }
        if (p[0] == 0x48 && p[1] == 0x81 && p[2] == 0xc4) { *rsp += *(int32_t*)(p + 3); p += 7; continue; }
        if (p[0] == 0x48 && p[1] == 0x8d && (p[2] & 0x38) == 0x20) {
            int base = p[2] & 7, mod = p[2] >> 6;
            int64_t disp = mod == 1 ? (int8_t)p[3] : *(int32_t*)(p + 3);
            *rsp = *reg(ctx, base) + disp;
            p += mod == 1 ? 4 : 7;
            continue;
        }
        if (p[0] >= 0x58 && p[0] <= 0x5f) { *reg(ctx, p[0] - 0x58) = *(uint64_t*)*rsp; *rsp += 8; p += 1; continue; }
        if (p[0] == 0x41 && p[1] >= 0x58 && p[1] <= 0x5f) { *reg(ctx, 8 + p[1] - 0x58) = *(uint64_t*)*rsp; *rsp += 8; p += 2; continue; }
        break;
    }
    *(uint64_t*)(ctx + CTX_RIP) = *(uint64_t*)*rsp;
    *rsp += 8;
}

uint64_t y0_virtual_unwind(int type, uint64_t base, uint64_t pc, const uint32_t* fe, uint8_t* ctx, uint64_t* handler_data, uint64_t* frame) {
    *frame = *reg(ctx, 4);
    if (!fe) {
        uint64_t* rsp = reg(ctx, 4);
        *(uint64_t*)(ctx + CTX_RIP) = *(uint64_t*)*rsp;
        *rsp += 8;
        return 0;
    }
    uint64_t func_start = base + fe[0];
    const uint8_t* ui = (const uint8_t*)(base + fe[2]);
    uint32_t pc_off = (uint32_t)(pc - func_start);
    int top = 1;
    uint64_t handler = 0;
    if (in_epilog(pc)) {
        uint8_t fr = ui[3] & 15;
        if (fr) *frame = *reg(ctx, fr) - 16 * (ui[3] >> 4);
        emulate_epilog(ctx, pc);
        return 0;
    }
    for (;;) {
        uint8_t flags = ui[0] >> 3, prolog = ui[1], count = ui[2], fr = ui[3] & 15, froff = ui[3] >> 4;
        const uint16_t* codes = (const uint16_t*)(ui + 4);
        if (fr) {
            if (!top || pc_off >= prolog) *frame = *reg(ctx, fr) - 16ull * froff;
            else {
                int fp_set = 0;
                for (int i = 0; i < count; i++) {
                    uint8_t off = codes[i] & 0xff, op = (codes[i] >> 8) & 15;
                    if (op == 3 && off <= pc_off) fp_set = 1;
                }
                if (fp_set) *frame = *reg(ctx, fr) - 16ull * froff;
            }
        }
        for (int i = 0; i < count;) {
            uint8_t off = codes[i] & 0xff, op = (codes[i] >> 8) & 15, info = codes[i] >> 12;
            int slots = op == 1 ? (info ? 3 : 2) : op == 4 ? 2 : op == 5 ? 3 : op == 8 ? 2 : op == 9 ? 3 : 1;
            int apply = !top || pc_off >= prolog || off <= pc_off;
            uint64_t* rsp = reg(ctx, 4);
            if (apply) {
                switch (op) {
                case 0: *reg(ctx, info) = *(uint64_t*)*rsp; *rsp += 8; break;
                case 1: *rsp += info ? *(uint32_t*)&codes[i + 1] : 8u * codes[i + 1]; break;
                case 2: *rsp += 8u * info + 8; break;
                case 3: *rsp = *reg(ctx, fr) - 16ull * froff; break;
                case 4: *reg(ctx, info) = *(uint64_t*)(*frame + 8ull * codes[i + 1]); break;
                case 5: *reg(ctx, info) = *(uint64_t*)(*frame + *(uint32_t*)&codes[i + 1]); break;
                case 8: memcpy(ctx + CTX_XMM0 + 16 * info, (void*)(*frame + 16ull * codes[i + 1]), 16); break;
                case 9: memcpy(ctx + CTX_XMM0 + 16 * info, (void*)(*frame + *(uint32_t*)&codes[i + 1]), 16); break;
                case 10: {
                    uint64_t sp = *rsp + (info ? 8 : 0);
                    *(uint64_t*)(ctx + CTX_RIP) = *(uint64_t*)sp;
                    *rsp = *(uint64_t*)(sp + 24);
                    return 0;
                }
                default: y0_fatal("unknown unwind op %d", op);
                }
            }
            i += slots;
        }
        const uint8_t* tail = ui + 4 + 2 * ((count + 1) & ~1);
        if (flags & 4) {
            const uint32_t* chained = (const uint32_t*)tail;
            ui = (const uint8_t*)(base + chained[2]);
            top = 0;
            continue;
        }
        if (top && (flags & type & 3)) {
            handler = base + *(const uint32_t*)tail;
            if (handler_data) *handler_data = (uint64_t)(tail + 4);
        }
        break;
    }
    uint64_t* rsp = reg(ctx, 4);
    *(uint64_t*)(ctx + CTX_RIP) = *(uint64_t*)*rsp;
    *rsp += 8;
    return handler;
}

static void h_RtlVirtualUnwind(y0_ctx* c) {
    uint64_t r = y0_virtual_unwind((int)(uint32_t)c->rcx, c->rdx, c->r8, (const uint32_t*)c->r9, (uint8_t*)ARG(c, 4),
                                   (uint64_t*)ARG(c, 5), (uint64_t*)ARG(c, 6));
    RET(c, r);
}

static void h_RtlCaptureStackBackTrace(y0_ctx* c) {
    uint32_t skip = (uint32_t)c->rcx, n = (uint32_t)c->rdx, got = 0, hash = 0;
    uint64_t* out = (uint64_t*)c->r8;
    uint8_t ctx[0x4d0];
    y0_capture_context(c, ctx);
    for (int d = 0; d < 256 && got < n; d++) {
        uint64_t pc = *(uint64_t*)(ctx + CTX_RIP);
        if (!y0_image_base_of(pc)) break;
        if (skip) skip--;
        else { out[got++] = pc; hash += (uint32_t)pc; }
        uint64_t hd = 0, fr = 0;
        y0_virtual_unwind(0, y0_image_base_of(pc), pc, y0_lookup_function(pc), ctx, &hd, &fr);
    }
    if (c->r9) *(uint32_t*)c->r9 = hash;
    RET(c, got);
}

void y0_unwind_ex(y0_ctx* c);
static void h_RtlUnwindEx(y0_ctx* c) { y0_unwind_ex(c); }

const y0_export y0_unwind_exports[] = {
    { "kernel32", "RtlLookupFunctionEntry", h_RtlLookupFunctionEntry },
    { "kernel32", "RtlAddFunctionTable", h_RtlAddFunctionTable }, { "kernel32", "RtlDeleteFunctionTable", h_RtlDeleteFunctionTable },
    { "kernel32", "RtlInstallFunctionTableCallback", h_RtlInstallFunctionTableCallback },
    { "kernel32", "RtlPcToFileHeader", h_RtlPcToFileHeader },
    { "kernel32", "RtlCaptureContext", h_RtlCaptureContext },
    { "kernel32", "RtlVirtualUnwind", h_RtlVirtualUnwind },
    { "kernel32", "RtlUnwindEx", h_RtlUnwindEx },
    { "kernel32", "RtlUnwind", h_RtlUnwindEx },
    { "kernel32", "RtlCaptureStackBackTrace", h_RtlCaptureStackBackTrace },
};
const size_t y0_unwind_nexports = sizeof y0_unwind_exports / sizeof y0_unwind_exports[0];
