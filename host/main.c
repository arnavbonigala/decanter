#include <pthread.h>
#include <stdatomic.h>
#include "host.h"
#include <string.h>
#include <sys/mman.h>
#include <signal.h>
#include <sys/ucontext.h>
#include <dlfcn.h>
#include <execinfo.h>
#include <unistd.h>

extern const y0_export y0_k32_exports[];
extern const size_t y0_k32_nexports;
extern const y0_export y0_k32obj_exports[];
extern const size_t y0_k32obj_nexports;
extern const y0_export y0_k32mem_exports[];
extern const size_t y0_k32mem_nexports;
extern const y0_export y0_k32file_exports[];
extern const size_t y0_k32file_nexports;
extern const y0_export y0_k32nls_exports[];
extern const size_t y0_k32nls_nexports;
extern const y0_export y0_k32time_exports[];
extern const size_t y0_k32time_nexports;
extern const y0_export y0_advapi_exports[];
extern const size_t y0_advapi_nexports;
extern const y0_export y0_ws2_exports[];
extern const size_t y0_ws2_nexports;
extern const y0_export y0_bcrypt_exports[];
extern const size_t y0_bcrypt_nexports;
extern const y0_export y0_ole_exports[];
extern const size_t y0_ole_nexports;
extern const y0_export y0_winmm_exports[];
extern const y0_export y0_hid_exports[];
extern const y0_export y0_gdi_exports[];
extern const y0_export y0_mono_exports[];
extern const y0_export y0_winextra_exports[];
extern const y0_export y0_crypt32_exports[];
extern const y0_export y0_schannel_exports[];
extern const size_t y0_schannel_nexports;
extern const size_t y0_crypt32_nexports;
extern const size_t y0_winextra_nexports;
extern const size_t y0_mono_nexports;
extern const size_t y0_gdi_nexports;
extern const y0_export y0_winhttp_exports[];
extern const size_t y0_winhttp_nexports;
extern const size_t y0_hid_nexports;
extern const size_t y0_winmm_nexports;
extern const y0_export y0_xinput_exports[];
extern const size_t y0_xinput_nexports;
extern const y0_export y0_xaudio_exports[];
extern const size_t y0_xaudio_nexports;
extern const y0_export y0_crt_exports[];
extern const size_t y0_crt_nexports;
extern const y0_export y0_misc_exports[];
extern const size_t y0_misc_nexports;
extern const y0_export y0_user32_exports[];
extern const size_t y0_user32_nexports;
extern const y0_export y0_d3d_exports[];
extern const y0_export y0_d3dcompiler_exports[];
extern const size_t y0_d3dcompiler_nexports;
extern const y0_export y0_d3dreflect_exports[];
extern const size_t y0_d3dreflect_nexports;
extern const size_t y0_d3d_nexports;
extern const y0_export y0_d3d12_exports[];
extern const size_t y0_d3d12_nexports;
extern const y0_export y0_unwind_exports[];
extern const size_t y0_unwind_nexports;
extern const y0_export y0_vk_exports[];
extern const size_t y0_vk_nexports;
extern const y0_export y0_wgl_exports[];
extern const size_t y0_wgl_nexports;
extern const y0_export y0_gl_exports[];
extern const size_t y0_gl_nexports;
void y0_k32_init(const char* root, const char* exe_win_path);

typedef struct { uint32_t rva; void (*fn)(y0_ctx*); } y0_func;
extern const y0_func y0_funcs[];
extern const size_t y0_nfuncs;

const y0_export* y0_exports(size_t* n) {
    static y0_export* all;
    static size_t count;
    if (!all) {
        const y0_export* parts[] = { y0_k32_exports, y0_k32obj_exports, y0_k32mem_exports, y0_k32file_exports, y0_k32nls_exports, y0_k32time_exports, y0_advapi_exports, y0_ws2_exports, y0_bcrypt_exports, y0_ole_exports, y0_winmm_exports, y0_hid_exports, y0_gdi_exports, y0_winhttp_exports, y0_xinput_exports, y0_xaudio_exports, y0_crt_exports, y0_misc_exports, y0_user32_exports, y0_d3d_exports, y0_d3dcompiler_exports, y0_d3dreflect_exports, y0_d3d12_exports, y0_unwind_exports, y0_mono_exports, y0_winextra_exports, y0_crypt32_exports, y0_schannel_exports, y0_vk_exports, y0_wgl_exports, y0_gl_exports };
        size_t sizes[] = { y0_k32_nexports, y0_k32obj_nexports, y0_k32mem_nexports, y0_k32file_nexports, y0_k32nls_nexports, y0_k32time_nexports, y0_advapi_nexports, y0_ws2_nexports, y0_bcrypt_nexports, y0_ole_nexports, y0_winmm_nexports, y0_hid_nexports, y0_gdi_nexports, y0_winhttp_nexports, y0_xinput_nexports, y0_xaudio_nexports, y0_crt_nexports, y0_misc_nexports, y0_user32_nexports, y0_d3d_nexports, y0_d3dcompiler_nexports, y0_d3dreflect_nexports, y0_d3d12_nexports, y0_unwind_nexports, y0_mono_nexports, y0_winextra_nexports, y0_crypt32_nexports, y0_schannel_nexports, y0_vk_nexports, y0_wgl_nexports, y0_gl_nexports };
        for (size_t i = 0; i < sizeof sizes / sizeof *sizes; i++) count += sizes[i];
        all = malloc(count * sizeof *all);
        size_t o = 0;
        for (size_t i = 0; i < sizeof sizes / sizeof *sizes; i++) { memcpy(all + o, parts[i], sizes[i] * sizeof *all); o += sizes[i]; }
    }
    *n = count;
    return all;
}

static uint32_t* page_idx;
static uint32_t npages;
static void build_page_idx(void) {
    uint32_t last = y0_nfuncs ? y0_funcs[y0_nfuncs - 1].rva : 0;
    npages = (last >> 12) + 2;
    page_idx = malloc(sizeof *page_idx * (npages + 1));
    size_t k = 0;
    for (uint32_t p = 0; p <= npages; p++) {
        while (k < y0_nfuncs && y0_funcs[k].rva < (p << 12)) k++;
        page_idx[p] = (uint32_t)k;
    }
}
static const y0_func* find_entry(uint64_t va) {
    if (!y0_nfuncs || va < y0_main.image_base) return NULL;
    static pthread_once_t once = PTHREAD_ONCE_INIT;
    pthread_once(&once, build_page_idx);
    uint64_t r64 = va - y0_main.image_base;
    if (r64 >> 32) return NULL;
    uint32_t rva = (uint32_t)r64, p = rva >> 12;
    if (p >= npages) return NULL;
    for (uint32_t k = page_idx[p], e = page_idx[p + 1]; k < e; k++)
        if (y0_funcs[k].rva == rva) return &y0_funcs[k];
    return NULL;
}
typedef struct { uint64_t va; void (*fn)(y0_ctx*); void (*hfn)(y0_ctx*); } ic_ent;
y0_hostfn y0_thunk_fn(uint64_t va);
void y0_dispatch_ic(y0_ctx* c, uint64_t va, const void** slot) {
    static ic_ent* _Atomic tab[1 << 16];
    static pthread_mutex_t lk = PTHREAD_MUTEX_INITIALIZER;
    uint32_t h = (uint32_t)((va * 0x9E3779B97F4A7C15ull) >> 48);
    ic_ent* e = NULL;
    for (uint32_t j = h, n = 0; n < (1u << 16); j = (j + 1) & 0xffff, n++) {
        ic_ent* t = atomic_load_explicit(&tab[j], memory_order_acquire);
        if (!t) {
            const y0_func* f = find_entry(va);
            y0_hostfn tf = f ? NULL : y0_thunk_fn(va);
            if (!f && !tf) break;
            pthread_mutex_lock(&lk);
            for (;; j = (j + 1) & 0xffff) {
                ic_ent* u = atomic_load_explicit(&tab[j], memory_order_relaxed);
                if (u && u->va == va) { e = u; break; }
                if (!u) { e = malloc(sizeof *e); *e = (ic_ent){ va, f ? f->fn : NULL, tf }; atomic_store_explicit(&tab[j], e, memory_order_release); break; }
            }
            pthread_mutex_unlock(&lk);
            break;
        }
        if (t->va == va) { e = t; break; }
    }
    if (e) {
        __atomic_store_n(slot, (const void*)e, __ATOMIC_RELEASE);
        if (e->fn) e->fn(c); else { e->hfn(c); c->rsp += 8; }
        return;
    }
    y0_dispatch(c, va);
}
static void (*find_func(uint64_t va))(y0_ctx*) {
    if (!y0_nfuncs || va < y0_main.image_base) return NULL;
    static pthread_once_t once = PTHREAD_ONCE_INIT;
    pthread_once(&once, build_page_idx);
    uint64_t r64 = va - y0_main.image_base;
    if (r64 >> 32) return NULL;
    uint32_t rva = (uint32_t)r64, p = rva >> 12;
    if (p >= npages) return NULL;
    for (uint32_t k = page_idx[p], e = page_idx[p + 1]; k < e; k++)
        if (y0_funcs[k].rva == rva) return y0_funcs[k].fn;
    return NULL;
}

#ifndef Y0_HAVE_DISPATCH
#include <dlfcn.h>
static void y0_describe_object(uint64_t o) {
    if (o < 0x10000 || (o & 7)) return;
    uint64_t* vt = *(uint64_t**)o;
    if ((uint64_t)vt < 0x10000 || ((uint64_t)vt & 7)) return;
    Dl_info di;
    const char* n = dladdr(vt, &di) && di.dli_sname ? di.dli_sname : "?";
    const char* m = dladdr((void*)vt[0], &di) && di.dli_sname ? di.dli_sname : "?";
    fprintf(stderr, "[y0] object vtable %p (%s) slot0 %s", (void*)vt, n, m);
    const char** cls = ((const char***)o)[1];
    if (dladdr(cls, &di) && di.dli_sname) fprintf(stderr, " com %s iface %s", cls[0], cls[1]);
    for (int i = 0; i < 40; i++) fprintf(stderr, " %llx", (unsigned long long)vt[i]);
    fprintf(stderr, "\n");
}
void y0_dispatch(y0_ctx* c, uint64_t va) {
    if (y0_is_thunk(va)) { y0_call_thunk(c, va); return; }
    void (*f)(y0_ctx*) = find_func(va);
    if (!f && y0_image_for(va) && *(const uint16_t*)va == 0x25ff) {
        uint64_t slot = va + 6 + (int64_t)*(const int32_t*)(va + 2);
        y0_dispatch(c, *(const uint64_t*)slot);
        return;
    }
    if (!f && y0_image_for(va) && *(const uint8_t*)va == 0xE9) { y0_dispatch(c, va + 5 + (int64_t)*(const int32_t*)(va + 1)); return; }
    if (!f && y0_image_for(va)) {
        _Noreturn void y0_resume_at(y0_ctx* c, uint64_t target);
        y0_resume_at(c, va);
    }
    if (!f) { int y0_mono_native_target(y0_ctx* c, uint64_t va); if (y0_mono_native_target(c, va)) return; }
    if (!f) { void y0_backtrace(void); y0_backtrace(); fprintf(stderr, "[y0] guest ret 0x%llx rcx 0x%llx rdx 0x%llx\n", (unsigned long long)*(uint64_t*)c->rsp, (unsigned long long)c->rcx, (unsigned long long)c->rdx); y0_describe_object(c->rcx); }
    if (!f) y0_fatal("dispatch to unknown target 0x%llx (rva 0x%llx)", (unsigned long long)va,
                     (unsigned long long)(va - y0_main.image_base));
    f(c);
}
#endif

__thread y0_ctx* y0_tls_ctx;
int y0_eh_active(y0_ctx* c);
void y0_raise_av(y0_ctx* c);
static __thread uint64_t av_info[4];
uint64_t* y0_av_info(void) { return av_info; }
static void crash(int sig, siginfo_t* si, void* uc) {
    ucontext_t* uu = uc;
    if ((sig == SIGSEGV || sig == SIGBUS) && y0_tls_ctx && y0_eh_active(y0_tls_ctx)) {
        av_info[0] = (uu->uc_mcontext->__es.__esr >> 6) & 1;
        av_info[1] = (uint64_t)si->si_addr;
        av_info[2] = uu->uc_mcontext->__ss.__pc;
        av_info[3] = uu->uc_mcontext->__ss.__lr;
        static int trace = -1;
        if (trace < 0) trace = getenv("Y0_AV_TRACE") != NULL;
        if (trace) {
            char b[96];
            int k = snprintf(b, sizeof b, "[y0 av] %s of %p\n", av_info[0] ? "write" : "read", si->si_addr);
            write(2, b, (size_t)k);
            void* fr[24];
            backtrace_symbols_fd(fr, backtrace(fr, 24), 2);
        }
        uu->uc_mcontext->__ss.__sp = (uu->uc_mcontext->__ss.__sp - 256) & ~15ull;
        uu->uc_mcontext->__ss.__x[0] = (uint64_t)y0_tls_ctx;
        uu->uc_mcontext->__ss.__lr = 0;
        uu->uc_mcontext->__ss.__pc = (uint64_t)y0_raise_av;
        return;
    }
    static pthread_mutex_t once = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&once);
    char buf[600];
    if (y0_tls_ctx) {
        y0_ctx* g = y0_tls_ctx;
        int k = snprintf(buf, sizeof buf, "[y0 crash] thread %p guest regs:", (void*)pthread_self());
        write(2, buf, (size_t)k);
        k = snprintf(buf, sizeof buf, " rax=%llx rcx=%llx rdx=%llx rbx=%llx rsp=%llx rbp=%llx rsi=%llx rdi=%llx r8=%llx r9=%llx r10=%llx r11=%llx r12=%llx r13=%llx r14=%llx r15=%llx\n", (unsigned long long)g->rax, (unsigned long long)g->rcx, (unsigned long long)g->rdx, (unsigned long long)g->rbx, (unsigned long long)g->rsp, (unsigned long long)g->rbp, (unsigned long long)g->rsi, (unsigned long long)g->rdi, (unsigned long long)g->r8, (unsigned long long)g->r9, (unsigned long long)g->r10, (unsigned long long)g->r11, (unsigned long long)g->r12, (unsigned long long)g->r13, (unsigned long long)g->r14, (unsigned long long)g->r15);
        write(2, buf, (size_t)k);
    }
    ucontext_t* u = uc;
    uint64_t pc = u->uc_mcontext->__ss.__pc, lr = u->uc_mcontext->__ss.__lr;
    Dl_info di1 = { 0 }, di2 = { 0 };
    dladdr((void*)pc, &di1);
    dladdr((void*)lr, &di2);
    int n = snprintf(buf, sizeof buf, "\n[y0 crash] signal %d at address %p\n[y0 crash] faulting pc %s+%llu, lr %s+%llu\n[y0 crash] atos -o out/build/y0game 0x%llx 0x%llx\n[y0 crash] call stack (f_<rva> = game function):\n", sig, si->si_addr,
                     di1.dli_sname ? di1.dli_sname : "?", (unsigned long long)(pc - (uint64_t)di1.dli_saddr),
                     di2.dli_sname ? di2.dli_sname : "?", (unsigned long long)(lr - (uint64_t)di2.dli_saddr),
                     (unsigned long long)(pc - (uint64_t)di1.dli_fbase + 0x100000000ull), (unsigned long long)(lr - (uint64_t)di2.dli_fbase + 0x100000000ull));
    write(2, buf, (size_t)n);
    void* frames[64];
    int k = backtrace(frames, 64);
    backtrace_symbols_fd(frames, k, 2);
    if (getenv("Y0_CRASH_PAUSE")) { char m[64]; int l = snprintf(m, sizeof m, "[y0 crash] paused, pid %d\n", getpid()); write(2, m, (size_t)l); for (;;) pause(); }
    _exit(128 + sig);
}

void y0_backtrace(void) {
    void* frames[64];
    int k = backtrace(frames, 64);
    backtrace_symbols_fd(frames, k, 2);
}

void y0_discord_start(void);
int main(int argc, char** argv) {
    struct sigaction sa = { 0 };
    sa.sa_sigaction = crash;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    static uint8_t altstack[1 << 16];
    stack_t ss = { .ss_sp = altstack, .ss_size = sizeof altstack };
    sigaltstack(&ss, NULL);
    int sigs[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP };
    for (int i = 0; i < 6; i++) sigaction(sigs[i], &sa, NULL);
    if (getenv("Y0_LIST_EXPORTS")) {
        size_t n;
        const y0_export* ex = y0_exports(&n);
        for (size_t i = 0; i < n; i++) printf("%s!%s\n", ex[i].dll, ex[i].name);
        return 0;
    }
    const char* root = argc > 1 ? argv[1] : getenv("Y0_GAME_DIR");
    if (!root) { fprintf(stderr, "usage: %s <game dir>\n", argv[0]); return 2; }
    y0_discord_start();
    const char* exe_name = getenv("Y0_EXE_NAME") ? getenv("Y0_EXE_NAME") : "Yakuza0.exe";
    const char* exe_leaf = strrchr(exe_name, '/') ? strrchr(exe_name, '/') + 1 : exe_name;
    snprintf(y0_game_name, sizeof y0_game_name, "%.*s", (int)(strcspn(exe_leaf, ".")), exe_leaf);
    char exe[1024], winexe[512];
    snprintf(exe, sizeof exe, "%s/%s", root, exe_name);
    snprintf(winexe, sizeof winexe, "C:\\%s\\%s", y0_game_name, exe_name);
    for (char* q = winexe; *q; q++) if (*q == '/') *q = '\\';
    y0_k32_init(root, winexe);
    void y0_modules_init(const char* dir);
    y0_modules_init(root);
    int missing = y0_load_image(exe, &y0_main);
    if (missing < 0) { fprintf(stderr, "failed to load %s (%d)\n", exe, missing); return 1; }
    int impl, total = y0_thunk_count(&impl);
    fprintf(stderr, "y0host: image at 0x%llx, imports %d/%d implemented, %zu recompiled functions linked\n",
            (unsigned long long)y0_main.image_base, impl, total, y0_nfuncs);
    if (getenv("Y0_LIST_MISSING")) y0_thunk_dump_missing(stderr);

    size_t ssz = 16 << 20;
    uint8_t* stack = mmap(NULL, ssz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    y0_ctx* c = calloc(1, sizeof *c);
    y0_tls_ctx = c;
    c->mxcsr = 0x1f80;
    c->gs_base = y0_new_teb((uint64_t)stack + ssz, (uint64_t)stack);
    y0_gc_stack(c, stack, ssz);
    y0_thread_tls_init(c->gs_base);
    c->rsp = ((uint64_t)stack + ssz - 256) & ~0xfull;
    c->rsp -= 8;
    *(uint64_t*)c->rsp = 0;

    if (getenv("Y0_SELFTEST")) {
        int y0_selftest(y0_ctx*);
        int y0_selftest_draw(y0_ctx*, const char*);
        int y0_selftest_unwind(void);
        if (!strcmp(getenv("Y0_SELFTEST"), "unwind")) return y0_selftest_unwind();
        if (!strcmp(getenv("Y0_SELFTEST"), "hid")) { int y0_selftest_hid(void); return y0_selftest_hid(); }
        int y0_selftest_unwind_misses(void);
        if (!strcmp(getenv("Y0_SELFTEST"), "unwind-misses")) return y0_selftest_unwind_misses();
        if (getenv("Y0_SHADER_DIR")) return y0_selftest_draw(c, getenv("Y0_SHADER_DIR"));
        return y0_selftest(c);
    }
    if (!y0_nfuncs) { fprintf(stderr, "y0host: no recompiled code linked; loader self-check only\n"); return 0; }
    void y0_modules_attach(y0_ctx* c);
    y0_modules_attach(c);
    y0_dispatch(c, y0_main.image_base + y0_main.entry_rva);
    fprintf(stderr, "y0host: entry returned rax=0x%llx\n", (unsigned long long)c->rax);
    return (int)c->rax;
}
