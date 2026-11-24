#include <unistd.h>
#include <dirent.h>
#include "k32.h"
#include <string.h>
#include <strings.h>

typedef struct { const char* name; uint64_t base, preferred; uint32_t size; } y0_module_desc;
__attribute__((weak)) const y0_module_desc y0_modules[1];
__attribute__((weak)) const size_t y0_nmodules = 0;
int y0_map_image(const char* path, y0_image* img, uint64_t base);
int y0_resolve_image(y0_image* img);
void y0_tls_add_image(y0_image* img);

typedef struct { y0_image img; char name[64]; int mapped, resolved, needed, loaded, refs, pinned, no_thread, ndeps; int* deps; } mod_t;
#define MAXMODS 1024
static mod_t mods[MAXMODS];
static int nmods;
static int order[MAXMODS], norder;
static pthread_mutex_t mlk;
static mod_t* resolving;

static void stem(const char* in, char* out, size_t cap) {
    const char* b = in;
    for (const char* p = in; *p; p++) if (*p == '\\' || *p == '/') b = p + 1;
    size_t i = 0;
    for (; b[i] && i < cap - 1; i++) out[i] = (char)(b[i] >= 'A' && b[i] <= 'Z' ? b[i] + 32 : b[i]);
    out[i] = 0;
    char* dot = strrchr(out, '.');
    if (dot && !strcmp(dot, ".dll")) *dot = 0;
}
static mod_t* by_name(const char* name) {
    if (!name) return NULL;
    char a[128], b[128];
    stem(name, a, sizeof a);
    for (int i = 0; i < nmods; i++) {
        stem(mods[i].name, b, sizeof b);
        if (!strcmp(a, b)) return &mods[i];
    }
    return NULL;
}
static mod_t* by_base(uint64_t base) {
    for (int i = 0; i < nmods; i++) if (mods[i].mapped && mods[i].img.image_base == base) return &mods[i];
    return NULL;
}

static int find_file(const char* dir, const char* name, char* out, size_t cap, int depth) {
    snprintf(out, cap, "%s/%s", dir, name);
    if (access(out, R_OK) == 0) return 1;
    DIR* d = opendir(dir);
    if (!d) return 0;
    struct dirent* e;
    int found = 0;
    while (!found && (e = readdir(d))) {
        if (e->d_name[0] == '.' || (e->d_type == DT_DIR && (!strcasecmp(e->d_name, "arm64") || !strcasecmp(e->d_name, "x86") || !strcasecmp(e->d_name, "arm")))) continue;
        snprintf(out, cap, "%s/%s", dir, e->d_name);
        if (e->d_type == DT_REG && !strcasecmp(e->d_name, name)) found = 1;
        else if (e->d_type == DT_DIR && depth > 0) {
            char sub[1100];
            snprintf(sub, sizeof sub, "%s", out);
            found = find_file(sub, name, out, cap, depth - 1);
        }
    }
    closedir(d);
    return found;
}

void y0_modules_init(const char* dir) {
    pthread_mutexattr_t a;
    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&mlk, &a);
    char own[1024] = "";
    uint32_t ol = sizeof own;
    extern int _NSGetExecutablePath(char*, uint32_t*);
    if (!_NSGetExecutablePath(own, &ol)) { char* sl = strrchr(own, '/'); if (sl) strcpy(sl, "/dlls"); else own[0] = 0; } else own[0] = 0;
    for (size_t i = 0; i < y0_nmodules && nmods < MAXMODS; i++) {
        mod_t* m = &mods[nmods];
        snprintf(m->name, sizeof m->name, "%s", y0_modules[i].name);
        char path[1100];
        if (!(own[0] && (snprintf(path, sizeof path, "%s/%s", own, m->name), access(path, R_OK) == 0)) && !find_file(dir, m->name, path, sizeof path, 8)) snprintf(path, sizeof path, "%s/%s", dir, m->name);
        int r = y0_map_image(path, &m->img, y0_modules[i].base);
        if (r < 0) { fprintf(stderr, "[y0 modules] could not map %s (%d)\n", path, r); continue; }
        m->mapped = 1;
        y0_tls_add_image(&m->img);
        nmods++;
    }
}

static uint64_t find_export(mod_t* m, const char* name, uint32_t ord, int depth);
static void resolve(mod_t* m) {
    if (m->resolved) return;
    m->resolved = 1;
    mod_t* prev = resolving;
    resolving = m;
    y0_resolve_image(&m->img);
    resolving = prev;
    order[norder++] = (int)(m - mods);
}
uint64_t y0_module_import(const char* dll, const char* name, uint32_t ord) {
    mod_t* m = by_name(dll);
    if (!m || !m->mapped) return 0;
    pthread_mutex_lock(&mlk);
    m->needed = 1;
    mod_t* r = resolving;
    if (r && r != m) {
        int idx = (int)(m - mods), have = 0;
        for (int i = 0; i < r->ndeps; i++) if (r->deps[i] == idx) have = 1;
        if (!have) { r->deps = realloc(r->deps, sizeof(int) * (r->ndeps + 1)); r->deps[r->ndeps++] = idx; }
    }
    resolve(m);
    uint64_t va = find_export(m, name, ord, 0);
    pthread_mutex_unlock(&mlk);
    return va;
}

static uint64_t find_export2(mod_t* m, const char* name, uint32_t ord, int depth);
static uint64_t eos_cb, eos_set_cb, eos_set_lvl;
static void eos_log(y0_ctx* c) {
    uint64_t* m = (uint64_t*)c->rcx;
    { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); fprintf(stderr, "[eos %d %ld.%03ld] %s: %s\n", *(int32_t*)(m + 2), ts.tv_sec % 1000, ts.tv_nsec / 1000000, (char*)m[0], (char*)m[1]); }
    if (eos_cb) { uint64_t a[1] = { c->rcx }; y0_guest_call(c, eos_cb, 1, a); }
}
static void eos_hook_set_cb(y0_ctx* c) {
    eos_cb = c->rcx;
    uint64_t a[1] = { y0_thunk_new("eosdbg", "log", eos_log) };
    uint64_t r = y0_guest_call(c, eos_set_cb, 1, a);
    uint64_t l[2] = { 0x7fffffff, 600 };
    y0_guest_call(c, eos_set_lvl, 2, l);
    RET(c, r);
}
static void eos_hook_set_lvl(y0_ctx* c) { uint64_t l[2] = { 0x7fffffff, 600 }; RET(c, y0_guest_call(c, eos_set_lvl, 2, l)); }
static uint64_t find_export(mod_t* m, const char* name, uint32_t ord, int depth) {
    uint64_t r = find_export2(m, name, ord, depth);
    if (r && name && getenv("Y0_EOSLOG")) {
        if (!strcmp(name, "EOS_Logging_SetCallback")) { eos_set_cb = r; eos_set_lvl = find_export2(m, "EOS_Logging_SetLogLevel", 0, 0); return y0_thunk_new("eosdbg", name, eos_hook_set_cb); }
        if (!strcmp(name, "EOS_Logging_SetLogLevel")) { eos_set_lvl = r; return y0_thunk_new("eosdbg", name, eos_hook_set_lvl); }
    }
    return r;
}
static uint64_t find_export2(mod_t* m, const char* name, uint32_t ord, int depth) {
    const uint8_t* b = m->img.base;
    uint32_t pe = *(const uint32_t*)(b + 0x3c);
    uint32_t rva = *(const uint32_t*)(b + pe + 24 + 112), size = *(const uint32_t*)(b + pe + 24 + 116);
    if (!rva) return 0;
    const uint8_t* d = b + rva;
    uint32_t obase = *(const uint32_t*)(d + 16), nfuncs = *(const uint32_t*)(d + 20), nnames = *(const uint32_t*)(d + 24);
    const uint32_t* funcs = (const uint32_t*)(b + *(const uint32_t*)(d + 28));
    const uint32_t* names = (const uint32_t*)(b + *(const uint32_t*)(d + 32));
    const uint16_t* ords = (const uint16_t*)(b + *(const uint32_t*)(d + 36));
    uint32_t idx = 0xffffffffu;
    if (name) {
        for (uint32_t i = 0; i < nnames; i++) if (!strcmp((const char*)(b + names[i]), name)) { idx = ords[i]; break; }
    } else if (ord >= obase && ord - obase < nfuncs) idx = ord - obase;
    if (idx >= nfuncs || !funcs[idx]) return 0;
    uint32_t f = funcs[idx];
    if (f < rva || f >= rva + size) return (uint64_t)b + f;
    if (depth > 4) return 0;
    char fwd[256];
    snprintf(fwd, sizeof fwd, "%s", (const char*)(b + f));
    char* dot = strrchr(fwd, '.');
    if (!dot) return 0;
    *dot = 0;
    const char* fn = dot + 1;
    mod_t* t = by_name(fwd);
    if (t && t->mapped) {
        if (fn[0] == '#') return find_export(t, NULL, (uint32_t)atoi(fn + 1), depth + 1);
        return find_export(t, fn, 0, depth + 1);
    }
    return y0_thunk_for(fwd, fn);
}

static void run_tls(y0_ctx* c, const y0_image* img, uint32_t reason, uint64_t reserved) {
    if (!img->tls_callbacks || !c) return;
    for (uint64_t* cb = (uint64_t*)img->tls_callbacks; *cb; cb++) {
        uint64_t a[3] = { img->image_base, reason, reserved };
        y0_guest_call(c, *cb, 3, a);
    }
}
static int call_entry(y0_ctx* c, mod_t* m, uint32_t reason, uint64_t reserved) {
    if (!c) return 1;
    if (reason == 1 || reason == 2) run_tls(c, &m->img, reason, reserved);
    int ok = 1;
    if (m->img.entry_rva && !((reason == 2 || reason == 3) && m->no_thread)) {
        uint64_t a[3] = { m->img.image_base, reason, reserved };
        ok = (uint32_t)y0_guest_call(c, m->img.image_base + m->img.entry_rva, 3, a) != 0;
    }
    if (reason == 0 || reason == 3) run_tls(c, &m->img, reason, reserved);
    return ok;
}
static void release(y0_ctx* c, mod_t* m);
static int attach_one(y0_ctx* c, mod_t* m, uint64_t reserved) {
    if (m->loaded) return 1;
    m->loaded = 1;
    m->needed = 1;
    m->refs = 0;
    m->pinned = reserved != 0;
    for (int i = 0; i < m->ndeps; i++) {
        mod_t* d = &mods[m->deps[i]];
        if (!attach_one(c, d, reserved)) { m->loaded = 0; return 0; }
        d->refs++;
    }
    if (!call_entry(c, m, 1, reserved)) {
        fprintf(stderr, "[y0] DllMain(%s, DLL_PROCESS_ATTACH) returned FALSE\n", m->name);
        if (reserved) y0_fatal("DLL initialization failed for %s (STATUS_DLL_INIT_FAILED)", m->name);
        call_entry(c, m, 0, 0);
        m->loaded = 0;
        m->needed = 0;
        for (int i = 0; i < m->ndeps; i++) { mod_t* d = &mods[m->deps[i]]; if (--d->refs <= 0) release(c, d); }
        return 0;
    }
    return 1;
}
static void release(y0_ctx* c, mod_t* m) {
    if (!m->loaded || m->pinned || m->refs > 0) return;
    call_entry(c, m, 0, 0);
    m->loaded = 0;
    m->needed = 0;
    m->refs = 0;
    for (int i = 0; i < m->ndeps; i++) { mod_t* d = &mods[m->deps[i]]; if (d->loaded && --d->refs <= 0) release(c, d); }
}
static int attach_pending(y0_ctx* c, uint64_t reserved) {
    int ok = 1;
    for (int i = 0; i < norder; i++) {
        mod_t* m = &mods[order[i]];
        if (m->needed && !m->loaded && !attach_one(c, m, reserved)) ok = 0;
    }
    return ok;
}
void y0_modules_attach(y0_ctx* c) {
    pthread_mutex_lock(&mlk);
    attach_pending(c, 1);
    pthread_mutex_unlock(&mlk);
    run_tls(c, &y0_main, 1, 1);
}
void y0_module_addref(uint64_t base, int pin) {
    mod_t* m = by_base(base);
    if (!m) return;
    pthread_mutex_lock(&mlk);
    if (m->loaded) { m->refs++; if (pin) m->pinned = 1; }
    pthread_mutex_unlock(&mlk);
}
int y0_module_disable_thread_calls(uint64_t base) {
    mod_t* m = by_base(base);
    if (!m || !m->loaded) return 0;
    m->no_thread = 1;
    return 1;
}
uint64_t y0_module_load(const char* name) {
    mod_t* m = by_name(name);
    if (!m || !m->mapped) return 0;
    pthread_mutex_lock(&mlk);
    if (m->loaded) { m->refs++; pthread_mutex_unlock(&mlk); return m->img.image_base; }
    m->needed = 1;
    resolve(m);
    attach_pending(y0_tls_ctx, 0);
    int ok = attach_one(y0_tls_ctx, m, 0);
    if (ok) m->refs++;
    pthread_mutex_unlock(&mlk);
    return ok ? m->img.image_base : 0;
}
int y0_module_free(uint64_t base) {
    mod_t* m = by_base(base);
    if (!m) return -1;
    pthread_mutex_lock(&mlk);
    if (!m->loaded) { pthread_mutex_unlock(&mlk); return 0; }
    if (!m->pinned && --m->refs <= 0) release(y0_tls_ctx, m);
    pthread_mutex_unlock(&mlk);
    return 1;
}
int y0_module_mapped(const char* name) { mod_t* m = by_name(name); return m && m->mapped; }
uint64_t y0_module_handle(const char* name) {
    mod_t* m = by_name(name);
    return m && m->loaded ? m->img.image_base : 0;
}
const char* y0_module_name(uint64_t base) {
    mod_t* m = by_base(base);
    return m && m->loaded ? m->name : NULL;
}
uint64_t y0_module_proc(uint64_t base, const char* name, uint32_t ord) {
    mod_t* m = by_base(base);
    if (!m) return 0;
    return find_export(m, name, ord, 0);
}
int y0_is_module(uint64_t base) { mod_t* m = by_base(base); return m && m->loaded; }
int y0_module_list(uint64_t* out, int cap) {
    int n = 0;
    pthread_mutex_lock(&mlk);
    for (int i = 0; i < norder; i++)
        if (mods[order[i]].loaded) { if (n < cap) out[n] = mods[order[i]].img.image_base; n++; }
    pthread_mutex_unlock(&mlk);
    return n;
}
const y0_image* y0_image_for(uint64_t pc) {
    if (pc >= y0_main.image_base && pc < y0_main.image_base + y0_main.size) return &y0_main;
    for (int i = 0; i < nmods; i++)
        if (mods[i].mapped && pc >= mods[i].img.image_base && pc < mods[i].img.image_base + mods[i].img.size) return &mods[i].img;
    return NULL;
}
uint64_t y0_module_of(uint64_t addr) {
    const y0_image* im = y0_image_for(addr);
    if (!im) return 0;
    if (im != &y0_main && !y0_is_module(im->image_base)) return 0;
    return im->image_base;
}

void y0_dll_thread_notify(int reason) {
    y0_ctx* c = y0_tls_ctx;
    if (!c) return;
    if (!nmods) { run_tls(c, &y0_main, (uint32_t)reason, 0); return; }
    pthread_mutex_lock(&mlk);
    for (int i = 0; i < norder; i++) {
        mod_t* m = &mods[order[i]];
        if (m->loaded) call_entry(c, m, (uint32_t)reason, 0);
    }
    pthread_mutex_unlock(&mlk);
    run_tls(c, &y0_main, (uint32_t)reason, 0);
}
void y0_dll_process_detach(void) {
    y0_ctx* c = y0_tls_ctx;
    if (!c) return;
    run_tls(c, &y0_main, 0, 1);
    if (!nmods) return;
    pthread_mutex_lock(&mlk);
    for (int i = norder - 1; i >= 0; i--) {
        mod_t* m = &mods[order[i]];
        if (m->loaded) { m->loaded = 0; call_entry(c, m, 0, 1); }
    }
    pthread_mutex_unlock(&mlk);
}
