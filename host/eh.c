#include "host.h"
#include <dlfcn.h>
#include "y0eh.h"
#include <string.h>

#define CTX_RAX 0x78
#define CTX_RSP 0x98
#define CTX_RIP 0xf8
#define CTX_XMM0 0x1a0
#define CTX_MXCSR 0x34
#define CTX_SIZE 0x4d0

const uint32_t* y0_lookup_function(uint64_t pc);
uint64_t y0_virtual_unwind(int type, uint64_t base, uint64_t pc, const uint32_t* fe, uint8_t* ctx, uint64_t* hd, uint64_t* frame);
void y0_capture_context(y0_ctx* c, uint8_t* ctx);

static __thread y0_eh_frame* eh_top;

void y0_eh_enter(y0_eh_frame* f, y0_ctx* c, uint32_t start_rva, uint32_t end_rva) {
    f->c = c;
    f->start = y0_main.image_base + start_rva;
    f->end = y0_main.image_base + end_rva;
    f->entry_rsp = c->rsp;
    f->resume = 0;
    f->prev = eh_top;
    eh_top = f;
}

void y0_eh_leave(y0_eh_frame* f) {
    y0_eh_frame* t = eh_top;
    while (t && t != f) t = t->prev;
    eh_top = t ? f->prev : eh_top;
}

static void apply_context(y0_ctx* c, const uint8_t* ctx) {
    const uint64_t* r = (const uint64_t*)(ctx + CTX_RAX);
    c->rax = r[0]; c->rcx = r[1]; c->rdx = r[2]; c->rbx = r[3]; c->rsp = r[4]; c->rbp = r[5]; c->rsi = r[6]; c->rdi = r[7];
    c->r8 = r[8]; c->r9 = r[9]; c->r10 = r[10]; c->r11 = r[11]; c->r12 = r[12]; c->r13 = r[13]; c->r14 = r[14]; c->r15 = r[15];
    for (int i = 0; i < 16; i++) memcpy(&c->xmm[i], ctx + CTX_XMM0 + 16 * i, 16);
    c->mxcsr = *(const uint32_t*)(ctx + CTX_MXCSR);
}

void y0_cont_push(uint8_t* ctx);
void y0_cont_pop(void);
_Noreturn void y0_resume_at(y0_ctx* c, uint64_t target) {
    for (y0_eh_frame* f = eh_top; f; f = f->prev) {
        if (target < f->start || target >= f->end) continue;
        if (c->rsp > f->entry_rsp) continue;
        if (f->c != c) *f->c = *c;
        eh_top = f;
        f->resume = target;
        y0_tls_ctx = f->c;
        _longjmp(f->jb, 1);
    }
    void y0_backtrace(void);
    y0_backtrace();
    y0_fatal("non-local jump to 0x%llx (rva 0x%llx) with no live recompiled frame able to resume there",
             (unsigned long long)target, (unsigned long long)(target - y0_main.image_base));
}

typedef struct {
    uint64_t control_pc, image_base, function_entry, establisher_frame, target_ip, context_record, language_handler, handler_data,
        history_table;
    uint32_t scope_index, fill0;
} dispatcher_context;

static uint64_t call_handler(y0_ctx* c, uint64_t handler, uint8_t* rec, uint64_t frame, uint8_t* ctx, dispatcher_context* dc) {
    uint64_t a[4] = { (uint64_t)rec, frame, (uint64_t)ctx, (uint64_t)dc };
    return (uint32_t)y0_guest_call(c, handler, 4, a);
}

static __thread uint8_t* disp_ctx[16];
static __thread int ndisp;

static void raise_dispatch(y0_ctx* c, uint8_t* rec, uint8_t* start_ctx) {
    if (ndisp < 16) disp_ctx[ndisp] = start_ctx;
    ndisp++;
    void raise_dispatch_inner(y0_ctx* c, uint8_t* rec, uint8_t* start_ctx);
    raise_dispatch_inner(c, rec, start_ctx);
    ndisp--;
}

void raise_dispatch_inner(y0_ctx* c, uint8_t* rec, uint8_t* start_ctx) {
    uint8_t* ctx = calloc(1, CTX_SIZE);
    uint8_t* prev = calloc(1, CTX_SIZE);
    memcpy(ctx, start_ctx, CTX_SIZE);
    int y0_veh_dispatch(y0_ctx* c, uint8_t* rec, uint8_t* ctx);
    if (y0_veh_dispatch(c, rec, ctx)) { free(ctx); free(prev); return; }
    int cont = ndisp - 2;
    for (int depth = 0; depth < 4096; depth++) {
        uint64_t pc = *(uint64_t*)(ctx + CTX_RIP);
        if (!pc && cont >= 0 && cont < 16) { memcpy(ctx, disp_ctx[cont--], CTX_SIZE); continue; }
        if (!pc) break;
        const uint32_t* fe = y0_lookup_function(pc);
        memcpy(prev, ctx, CTX_SIZE);
        uint64_t hd = 0, frame = 0;
        uint64_t handler = y0_virtual_unwind(1, y0_image_base_of(pc), pc, fe, ctx, &hd, &frame);
        if (!handler) continue;
        dispatcher_context dc = { pc, y0_image_base_of(pc), (uint64_t)fe, frame, 0, (uint64_t)prev, handler, hd, 0, 0, 0 };
        static int tr = -1;
        if (tr < 0) tr = getenv("Y0_EH_TRACE") != NULL;
        if (tr) fprintf(stderr, "[y0 eh] code %08x pc %llx handler %llx frame %llx ctx.rsp %llx teb.stack %llx-%llx\n", *(uint32_t*)rec,
                        (unsigned long long)pc, (unsigned long long)handler, (unsigned long long)frame, (unsigned long long)*(uint64_t*)(prev + CTX_RSP),
                        (unsigned long long)*(uint64_t*)(c->gs_base + 16), (unsigned long long)*(uint64_t*)(c->gs_base + 8));
        uint64_t r = call_handler(c, handler, rec, frame, prev, &dc);
        if (r == 0) { free(ctx); free(prev); return; }
        if (r != 1) y0_fatal("exception handler returned disposition %llu (nested exceptions not supported)", (unsigned long long)r);
    }
    if (*(uint32_t*)rec == 0xC0000005u) {
        uint64_t* y0_av_info(void);
        uint64_t* ai = y0_av_info();
        Dl_info d1 = { 0 }, d2 = { 0 };
        dladdr((void*)ai[2], &d1);
        dladdr((void*)ai[3], &d2);
        fprintf(stderr, "[y0 av] host fault pc %s+%llu, lr %s+%llu\n", d1.dli_sname ? d1.dli_sname : "?", (unsigned long long)(ai[2] - (uint64_t)d1.dli_saddr),
                d2.dli_sname ? d2.dli_sname : "?", (unsigned long long)(ai[3] - (uint64_t)d2.dli_saddr));
    }
    y0_fatal("unhandled guest exception code %08x at %llx (params %llx %llx)", *(uint32_t*)rec, (unsigned long long)*(uint64_t*)(rec + 16),
             (unsigned long long)*(uint64_t*)(rec + 32), (unsigned long long)*(uint64_t*)(rec + 40));
}

void y0_raise_exception(y0_ctx* c) {
    uint8_t* rec = calloc(1, 152);
    uint32_t code = (uint32_t)c->rcx, flags = (uint32_t)c->rdx & 1;
    uint32_t n = (uint32_t)c->r8;
    if (n > 15) n = 15;
    memcpy(rec, &code, 4);
    memcpy(rec + 4, &flags, 4);
    uint64_t addr = *(uint64_t*)c->rsp;
    memcpy(rec + 16, &addr, 8);
    memcpy(rec + 24, &n, 4);
    if (c->r9 && n) memcpy(rec + 32, (void*)c->r9, 8 * n);
    uint8_t* ctx = calloc(1, CTX_SIZE);
    y0_capture_context(c, ctx);
    raise_dispatch(c, rec, ctx);
    free(ctx);
}

int y0_eh_active(y0_ctx* c) { return eh_top && eh_top->c == c; }

static void raise_params(y0_ctx* c, uint32_t code, uint64_t addr, int from_thunk, uint32_t n, const uint64_t* p) {
    uint8_t* rec = calloc(1, 152);
    memcpy(rec, &code, 4);
    memcpy(rec + 16, &addr, 8);
    memcpy(rec + 24, &n, 4);
    if (n) memcpy(rec + 32, p, 8 * n);
    uint8_t* ctx = calloc(1, CTX_SIZE);
    y0_capture_context(c, ctx);
    if (!from_thunk) {
        *(uint64_t*)(ctx + CTX_RIP) = addr;
        *(uint64_t*)(ctx + CTX_RAX + 8 * 4) = c->rsp;
    }
    raise_dispatch(c, rec, ctx);
    free(ctx);
}

void y0_raise_at(y0_ctx* c, uint32_t code, uint64_t addr, int from_thunk) { raise_params(c, code, addr, from_thunk, 0, NULL); }

uint64_t* y0_av_info(void);
_Noreturn void y0_raise_av(y0_ctx* c) {
    uint64_t p[2] = { y0_av_info()[0], y0_av_info()[1] };
    raise_params(c, 0xC0000005u, c->rip, 0, 2, p);
    y0_fatal("access violation at %llx (address %llx) resumed without a handler", (unsigned long long)c->rip, (unsigned long long)p[1]);
}

void y0_unwind_ex(y0_ctx* c) {
    uint64_t target_frame = c->rcx, target_ip = c->rdx, retval = c->r9;
    uint8_t* rec = (uint8_t*)c->r8;
    uint8_t* orig = (uint8_t*)ARG(c, 4);
    uint8_t local_rec[152];
    if (!rec) { memset(local_rec, 0, sizeof local_rec); *(uint32_t*)local_rec = 0xc0000027; rec = local_rec; }
    uint8_t* ctx = calloc(1, CTX_SIZE);
    uint8_t* prev = calloc(1, CTX_SIZE);
    y0_capture_context(c, ctx);
    for (int depth = 0; depth < 4096; depth++) {
        uint64_t pc = *(uint64_t*)(ctx + CTX_RIP);
        if (!pc && ndisp > 0 && ndisp <= 16) {
            memcpy(ctx, disp_ctx[--ndisp], CTX_SIZE);
            continue;
        }
        const uint32_t* fe = y0_lookup_function(pc);
        memcpy(prev, ctx, CTX_SIZE);
        uint64_t hd = 0, frame = 0;
        uint64_t handler = y0_virtual_unwind(2, y0_image_base_of(pc), pc, fe, ctx, &hd, &frame);
        int at_target = frame == target_frame;
        if (handler) {
            *(uint32_t*)(rec + 4) |= 2 | (at_target ? 0x20 : 0);
            dispatcher_context dc = { pc, y0_image_base_of(pc), (uint64_t)fe, frame, target_ip, (uint64_t)prev, handler, hd, 0, 0, 0 };
            if (ndisp < 16) disp_ctx[ndisp] = prev;
            ndisp++;
            call_handler(c, handler, rec, frame, prev, &dc);
            ndisp--;
            *(uint32_t*)(rec + 4) &= ~0x20u;
        }
        if (at_target) {
            memcpy(ctx, prev, CTX_SIZE);
            break;
        }
        if (frame > target_frame && target_frame) y0_fatal("RtlUnwindEx passed target frame %llx", (unsigned long long)target_frame);
    }
    (void)orig;
    *(uint64_t*)(ctx + CTX_RAX) = retval;
    *(uint64_t*)(ctx + CTX_RIP) = target_ip;
    uint64_t low_sp = c->rsp;
    apply_context(c, ctx);
    free(prev);
    ndisp = 0;
    if (*(uint32_t*)rec == 0x80000029u && *(uint32_t*)(rec + 24) >= 1) {
        uint64_t cb = *(uint64_t*)(rec + 32), a[1] = { (uint64_t)rec };
        c->rsp = (low_sp - 0x100) & ~15ull;
        y0_cont_push(ctx);
        target_ip = y0_guest_call(c, cb, 1, a);
        y0_cont_pop();
        apply_context(c, ctx);
        ndisp = 0;
    }
    free(ctx);
    y0_resume_at(c, target_ip);
}

int y0_eh_depth(void) { return ndisp; }
void y0_cont_push(uint8_t* ctx) { if (ndisp < 16) disp_ctx[ndisp] = ctx; ndisp++; }
void y0_cont_pop(void) { if (ndisp > 0) ndisp--; }
int y0_unwind_frames(y0_ctx* c, uint8_t* rec, uint64_t skip_from, uint64_t target, uint8_t* out) {
    if (ndisp < 1 || ndisp > 16) return 0;
    uint8_t* ctx = calloc(1, CTX_SIZE);
    uint8_t* prev = calloc(1, CTX_SIZE);
    memcpy(ctx, disp_ctx[ndisp - 1], CTX_SIZE);
    int cont = ndisp - 2, skipping = 0, ok = 0;
    uint32_t saved = *(uint32_t*)(rec + 4);
    for (int depth = 0; depth < 4096; depth++) {
        uint64_t pc = *(uint64_t*)(ctx + CTX_RIP);
        if (!pc && cont >= 0) { memcpy(ctx, disp_ctx[cont--], CTX_SIZE); continue; }
        if (!pc) break;
        const uint32_t* fe = y0_lookup_function(pc);
        memcpy(prev, ctx, CTX_SIZE);
        uint64_t hd = 0, frame = 0;
        uint64_t handler = y0_virtual_unwind(2, y0_image_base_of(pc), pc, fe, ctx, &hd, &frame);
        if (frame == target) { memcpy(out, prev, CTX_SIZE); ok = 1; break; }
        if (frame == skip_from) skipping = 1;
        if (handler && !skipping) {
            *(uint32_t*)(rec + 4) = saved | 2;
            dispatcher_context dc = { pc, y0_image_base_of(pc), (uint64_t)fe, frame, 0, (uint64_t)prev, handler, hd, 0, 0, 0 };
            y0_cont_push(prev);
            call_handler(c, handler, rec, frame, prev, &dc);
            y0_cont_pop();
        }
    }
    *(uint32_t*)(rec + 4) = saved;
    free(ctx);
    free(prev);
    return ok;
}
_Noreturn void y0_resume_ctx(y0_ctx* c, const uint8_t* ctx, uint64_t ip, int depth) {
    apply_context(c, ctx);
    ndisp = depth < 0 ? 0 : depth;
    y0_resume_at(c, ip);
}
