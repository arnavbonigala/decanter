#include "host.h"
#include <string.h>
#include <sys/mman.h>
#include <signal.h>
#include <execinfo.h>
#include <unistd.h>

extern const y0_export y0_k32_exports[];
extern const size_t y0_k32_nexports;
extern const y0_export y0_misc_exports[];
extern const size_t y0_misc_nexports;
extern const y0_export y0_user32_exports[];
extern const size_t y0_user32_nexports;
extern const y0_export y0_d3d_exports[];
extern const y0_export y0_unwind_exports[];
extern const size_t y0_unwind_nexports;
extern const size_t y0_d3d_nexports;
void y0_k32_init(const char* root, const char* exe_win_path);

typedef struct { uint32_t rva; void (*fn)(y0_ctx*); } y0_func;
extern const y0_func y0_funcs[];
extern const size_t y0_nfuncs;

const y0_export* y0_exports(size_t* n) {
    static y0_export* all;
    static size_t count;
    if (!all) {
        const y0_export* parts[] = { y0_k32_exports, y0_misc_exports, y0_user32_exports, y0_d3d_exports, y0_unwind_exports };
        size_t sizes[] = { y0_k32_nexports, y0_misc_nexports, y0_user32_nexports, y0_d3d_nexports, y0_unwind_nexports };
        for (int i = 0; i < 5; i++) count += sizes[i];
        all = malloc(count * sizeof *all);
        size_t o = 0;
        for (int i = 0; i < 5; i++) { memcpy(all + o, parts[i], sizes[i] * sizeof *all); o += sizes[i]; }
    }
    *n = count;
    return all;
}

static void (*find_func(uint64_t va))(y0_ctx*) {
    if (!y0_nfuncs || va < y0_main.image_base) return NULL;
    uint32_t rva = (uint32_t)(va - y0_main.image_base);
    size_t lo = 0, hi = y0_nfuncs;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (y0_funcs[mid].rva < rva) lo = mid + 1; else hi = mid;
    }
    return lo < y0_nfuncs && y0_funcs[lo].rva == rva ? y0_funcs[lo].fn : NULL;
}

#ifndef Y0_HAVE_DISPATCH
void y0_dispatch(y0_ctx* c, uint64_t va) {
    if (y0_is_thunk(va)) { y0_call_thunk(c, va); return; }
    void (*f)(y0_ctx*) = find_func(va);
    if (!f && va >= y0_main.image_base && va < y0_main.image_base + y0_main.size) {
        _Noreturn void y0_resume_at(y0_ctx* c, uint64_t target);
        y0_resume_at(c, va);
    }
    if (!f) y0_fatal("dispatch to unknown target 0x%llx (rva 0x%llx)", (unsigned long long)va,
                     (unsigned long long)(va - y0_main.image_base));
    f(c);
}
#endif

static void crash(int sig, siginfo_t* si, void* uc) {
    char buf[160];
    int n = snprintf(buf, sizeof buf, "\n[y0 crash] signal %d at address %p; guest call stack (f_<rva> = game function):\n", sig, si->si_addr);
    write(2, buf, (size_t)n);
    void* frames[64];
    int k = backtrace(frames, 64);
    backtrace_symbols_fd(frames, k, 2);
    _exit(128 + sig);
}

void y0_backtrace(void) {
    void* frames[64];
    int k = backtrace(frames, 64);
    backtrace_symbols_fd(frames, k, 2);
}

int main(int argc, char** argv) {
    struct sigaction sa = { 0 };
    sa.sa_sigaction = crash;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    static uint8_t altstack[1 << 16];
    stack_t ss = { .ss_sp = altstack, .ss_size = sizeof altstack };
    sigaltstack(&ss, NULL);
    int sigs[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP };
    for (int i = 0; i < 6; i++) sigaction(sigs[i], &sa, NULL);
    const char* root = argc > 1 ? argv[1] : getenv("Y0_GAME_DIR");
    if (!root) { fprintf(stderr, "usage: %s <game dir>\n", argv[0]); return 2; }
    char exe[1024];
    snprintf(exe, sizeof exe, "%s/Yakuza0.exe", root);
    y0_k32_init(root, "C:\\Yakuza0\\Yakuza0.exe");
    int missing = y0_load_image(exe, &y0_main);
    if (missing < 0) { fprintf(stderr, "failed to load %s (%d)\n", exe, missing); return 1; }
    int impl, total = y0_thunk_count(&impl);
    fprintf(stderr, "y0host: image at 0x%llx, imports %d/%d implemented, %zu recompiled functions linked\n",
            (unsigned long long)y0_main.image_base, impl, total, y0_nfuncs);
    if (getenv("Y0_LIST_MISSING")) y0_thunk_dump_missing(stderr);

    size_t ssz = 16 << 20;
    uint8_t* stack = mmap(NULL, ssz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    y0_ctx* c = calloc(1, sizeof *c);
    c->mxcsr = 0x1f80;
    c->gs_base = y0_new_teb((uint64_t)stack + ssz, (uint64_t)stack);
    y0_thread_tls_init(c->gs_base);
    c->rsp = ((uint64_t)stack + ssz - 256) & ~0xfull;
    c->rsp -= 8;
    *(uint64_t*)c->rsp = 0;

    if (getenv("Y0_SELFTEST")) {
        int y0_selftest(y0_ctx*);
        int y0_selftest_draw(y0_ctx*, const char*);
        int y0_selftest_unwind(void);
        if (!strcmp(getenv("Y0_SELFTEST"), "unwind")) return y0_selftest_unwind();
        int y0_selftest_unwind_misses(void);
        if (!strcmp(getenv("Y0_SELFTEST"), "unwind-misses")) return y0_selftest_unwind_misses();
        if (getenv("Y0_SHADER_DIR")) return y0_selftest_draw(c, getenv("Y0_SHADER_DIR"));
        return y0_selftest(c);
    }
    if (!y0_nfuncs) { fprintf(stderr, "y0host: no recompiled code linked; loader self-check only\n"); return 0; }
    if (y0_main.tls_callbacks)
        for (uint64_t* cb = (uint64_t*)y0_main.tls_callbacks; *cb; cb++) {
            y0_ctx t = *c;
            t.rcx = y0_main.image_base;
            t.rdx = 1;
            t.r8 = 0;
            t.rsp -= 0x40;
            y0_dispatch(&t, *cb);
        }
    y0_dispatch(c, y0_main.image_base + y0_main.entry_rva);
    fprintf(stderr, "y0host: entry returned rax=0x%llx\n", (unsigned long long)c->rax);
    return (int)c->rax;
}
