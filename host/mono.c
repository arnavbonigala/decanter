#include "mono_bridge.h"
#include <dlfcn.h>
#include <pthread.h>
#include <stdlib.h>
#include <strings.h>
#include <sys/mman.h>
#include <unistd.h>

extern const char* const y0_mono_names[];
extern const size_t y0_mono_nexports;
y0_ctx* y0_adopt_thread(void);

static pthread_once_t once = PTHREAD_ONCE_INIT;
static int mtrace = -1;
#define MT(...) do { if (mtrace < 0) mtrace = getenv("Y0_MONO_TRACE") != NULL; if (mtrace) fprintf(stderr, "[mono] " __VA_ARGS__); } while (0)
static void* lib;

void y0_mono_hook_fs(const char* leaf);
const char* y0_mono_dir;

static void load(void) {
    y0_mono_dir = getenv("Y0_MONO_DIR");
    if (!y0_mono_dir) { y0_fatal("mono: set Y0_MONO_DIR to the native Mono runtime folder"); }
    static const char* const libs[] = { "libmonobdwgc-2.0.dylib", "libmono-native.dylib", "libMonoPosixHelper.dylib" };
    for (int i = 0; i < 3; i++) {
        char path[1024];
        snprintf(path, sizeof path, "%s/%s", y0_mono_dir, libs[i]);
        void* h = dlopen(path, RTLD_NOW | RTLD_GLOBAL);
        if (!h) { if (!i) y0_fatal("mono: %s", dlerror()); y0_log("mono: %s", dlerror()); continue; }
        if (!i) lib = h;
        y0_mono_hook_fs(libs[i]);
    }
    size_t miss = 0;
    for (size_t i = 0; i < y0_mono_nexports; i++) if (!(y0_mono_ptr[i] = dlsym(lib, y0_mono_names[i]))) miss++;
    void (*dllmap)(void*, const char*, const char*, const char*, const char*) = dlsym(lib, "mono_dllmap_insert");
    char path[1024];
    snprintf(path, sizeof path, "%s/libmono-native.dylib", y0_mono_dir);
    dllmap(NULL, "libmono-native", NULL, path, NULL);
    dllmap(NULL, "System.Native", NULL, path, NULL);
    snprintf(path, sizeof path, "%s/libMonoPosixHelper.dylib", y0_mono_dir);
    dllmap(NULL, "MonoPosixHelper", NULL, path, NULL);
    void install_gc_roots(void);
    install_gc_roots();
    void install_host_fallback(void);
    install_host_fallback();
    if (!getenv("SteamAppId")) {
        char wp[1024], hp[1024], id[32] = "";
        snprintf(wp, sizeof wp, "C:\\%s\\steam_appid.txt", y0_game_name);
        int k32_to_host(const char* in, char* hp);
        FILE* f = k32_to_host(wp, hp) ? fopen(hp, "r") : NULL;
        if (f) {
            if (fscanf(f, "%31s", id) == 1) { setenv("SteamAppId", id, 1); setenv("SteamGameId", id, 1); }
            fclose(f);
        }
    }
    y0_log("mono: native runtime from %s, %zu/%zu functions", y0_mono_dir, y0_mono_nexports - miss, y0_mono_nexports);
}

y0_ctx* y0_mono_enter(y0_ctx* c) {
    pthread_once(&once, load);
    y0_ctx* p = y0_tls_ctx;
    y0_tls_ctx = c;
    return p;
}

float y0_mono_arg_f(y0_ctx* c, int i) { uint64_t v = ARG(c, i); float f; memcpy(&f, &v, 4); return f; }
double y0_mono_arg_d(y0_ctx* c, int i) { uint64_t v = ARG(c, i); double d; memcpy(&d, &v, 8); return d; }

#define NCB 1024
typedef struct { uint64_t fn; char sig[16]; } cb_slot;
static cb_slot cbs[NCB];
static int ncb;
static pthread_mutex_t cbm = PTHREAD_MUTEX_INITIALIZER;

static uint64_t dispatch(int i, const uint64_t* a) {
    y0_ctx* c = y0_adopt_thread();
    int n = (int)strlen(cbs[i].sig) - 1;
    return y0_guest_call(c, cbs[i].fn, n > 8 ? 8 : n, a);
}
#define S(i, v) static uint64_t s##i(uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e, uint64_t f, uint64_t g, uint64_t h) { uint64_t r[8] = { a, b, c, d, e, f, g, h }; return dispatch(v, r); }
#define S4(i, v) S(i##0, 4 * (v)) S(i##1, 4 * (v) + 1) S(i##2, 4 * (v) + 2) S(i##3, 4 * (v) + 3)
#define S16(i, v) S4(i##0, 4 * (v)) S4(i##1, 4 * (v) + 1) S4(i##2, 4 * (v) + 2) S4(i##3, 4 * (v) + 3)
#define S64(i, v) S16(i##0, 4 * (v)) S16(i##1, 4 * (v) + 1) S16(i##2, 4 * (v) + 2) S16(i##3, 4 * (v) + 3)
#define S256(i, v) S64(i##0, 4 * (v)) S64(i##1, 4 * (v) + 1) S64(i##2, 4 * (v) + 2) S64(i##3, 4 * (v) + 3)
S256(0, 0) S256(1, 1) S256(2, 2) S256(3, 3)
#define R(i) (void*)s##i,
#define R4(i) R(i##0) R(i##1) R(i##2) R(i##3)
#define R16(i) R4(i##0) R4(i##1) R4(i##2) R4(i##3)
#define R64(i) R16(i##0) R16(i##1) R16(i##2) R16(i##3)
#define R256(i) R64(i##0) R64(i##1) R64(i##2) R64(i##3)
static void* const stubs[NCB] = { R256(0) R256(1) R256(2) R256(3) };

uint64_t y0_mono_callback(uint64_t fn, const char* sig) {
    if (!fn) return 0;
    pthread_mutex_lock(&cbm);
    int i = 0;
    while (i < ncb && !(cbs[i].fn == fn && !strcmp(cbs[i].sig, sig))) i++;
    if (i == ncb) {
        if (ncb == NCB) { pthread_mutex_unlock(&cbm); y0_fatal("mono: callback table full"); }
        cbs[i].fn = fn;
        snprintf(cbs[i].sig, sizeof cbs[i].sig, "%s", sig);
        ncb++;
    }
    pthread_mutex_unlock(&cbm);
    return (uint64_t)stubs[i];
}

#define MF(ret, name, ...) static ret (*name)(__VA_ARGS__)
MF(void*, p_class_get_methods, void*, void**);
MF(uint32_t, p_method_get_flags, void*, uint32_t*);
MF(const char*, p_method_get_name, void*);
MF(void*, p_method_get_class, void*);
MF(const char*, p_class_get_name, void*);
MF(const char*, p_class_get_namespace, void*);
MF(void*, p_class_get_nesting_type, void*);
MF(void*, p_method_signature, void*);
MF(void*, p_signature_get_params, void*, void**);
MF(void*, p_signature_get_return_type, void*);
MF(int, p_signature_is_instance, void*);
MF(char*, p_signature_get_desc, void*, int);
MF(int, p_type_get_type, void*);
MF(int, p_type_is_byref, void*);
MF(void*, p_class_from_mono_type, void*);
MF(int, p_class_is_enum, void*);
MF(int, p_class_is_valuetype, void*);
MF(void*, p_class_enum_basetype, void*);
MF(int32_t, p_class_value_size, void*, uint32_t*);
MF(void*, p_class_get_fields, void*, void**);
MF(uint32_t, p_field_get_flags, void*);
MF(void*, p_field_get_type, void*);
MF(void, p_assembly_foreach, void (*)(void*, void*), void*);
MF(void*, p_assembly_get_image, void*);
MF(int, p_image_get_table_rows, void*, int);
MF(void*, p_class_get, void*, uint32_t);
MF(void, p_add_internal_call, const char*, const void*);
MF(void*, p_image_get_table_info, void*, int);
MF(int, p_table_info_get_rows, void*);
MF(void, p_metadata_decode_row, void*, int, uint32_t*, int);
MF(const char*, p_metadata_string_heap, void*, uint32_t);
MF(void*, p_get_method, void*, uint32_t, void*);
MF(void*, p_dl_fallback_register, void*, void*, void*, void*);
MF(int, p_class_init, void*);

static void bind(void) {
    if (p_add_internal_call) return;
#define B(p, n) *(void**)&p = dlsym(lib, n)
    B(p_class_get_methods, "mono_class_get_methods"); B(p_method_get_flags, "mono_method_get_flags"); B(p_method_get_name, "mono_method_get_name");
    B(p_method_get_class, "mono_method_get_class"); B(p_class_get_name, "mono_class_get_name"); B(p_class_get_namespace, "mono_class_get_namespace");
    B(p_class_get_nesting_type, "mono_class_get_nesting_type"); B(p_method_signature, "mono_method_signature"); B(p_signature_get_params, "mono_signature_get_params");
    B(p_signature_get_return_type, "mono_signature_get_return_type"); B(p_signature_is_instance, "mono_signature_is_instance"); B(p_signature_get_desc, "mono_signature_get_desc");
    B(p_type_get_type, "mono_type_get_type"); B(p_type_is_byref, "mono_type_is_byref"); B(p_class_from_mono_type, "mono_class_from_mono_type");
    B(p_class_is_enum, "mono_class_is_enum"); B(p_class_is_valuetype, "mono_class_is_valuetype"); B(p_class_enum_basetype, "mono_class_enum_basetype");
    B(p_class_value_size, "mono_class_value_size"); B(p_class_get_fields, "mono_class_get_fields"); B(p_field_get_flags, "mono_field_get_flags");
    B(p_field_get_type, "mono_field_get_type"); B(p_assembly_foreach, "mono_assembly_foreach"); B(p_assembly_get_image, "mono_assembly_get_image");
    B(p_image_get_table_rows, "mono_image_get_table_rows"); B(p_class_get, "mono_class_get"); B(p_add_internal_call, "mono_add_internal_call");
    B(p_image_get_table_info, "mono_image_get_table_info"); B(p_table_info_get_rows, "mono_table_info_get_rows"); B(p_metadata_decode_row, "mono_metadata_decode_row");
    B(p_metadata_string_heap, "mono_metadata_string_heap"); B(p_get_method, "mono_get_method");
    B(p_dl_fallback_register, "mono_dl_fallback_register"); B(p_class_init, "mono_class_init");
#undef B
}

enum { K_VOID, K_INT, K_F32, K_F64, K_STRUCT };
typedef struct { uint8_t kind, sign, hfa, hfa64; uint16_t size; } targ;
typedef struct { uint64_t fn; char* name; char* dll; int state, nargs; targ ret, a[24]; } icall_t;
#define NIC 32768
static icall_t ics[NIC];
static int nic;
static pthread_mutex_t icm = PTHREAD_MUTEX_INITIALIZER;
extern char y0_icall_stubs[];

static int hfa_scan(void* k, int* kind, int* n) {
    void* it = NULL;
    void* f;
    while ((f = p_class_get_fields(k, &it))) {
        if (p_field_get_flags(f) & 0x10) continue;
        void* t = p_field_get_type(f);
        int ty = p_type_get_type(t);
        if (ty == 0xc || ty == 0xd) {
            int kk = ty == 0xd;
            if (*kind >= 0 && *kind != kk) return 0;
            *kind = kk;
            if (++*n > 4) return 0;
        } else if ((ty == 0x11 || ty == 0x15) && !p_type_is_byref(t)) {
            void* fk = p_class_from_mono_type(t);
            if (!fk) return 0;
            p_class_init(fk);
            if (p_class_is_enum(fk) || !hfa_scan(fk, kind, n)) return 0;
        } else return 0;
    }
    return 1;
}

static targ classify(void* t, int pinv) {
    targ r = { K_INT, 0, 0, 0, 8 };
    if (!t || p_type_is_byref(t)) return r;
    switch (p_type_get_type(t)) {
    case 0x01: r.kind = K_VOID; r.size = 0; return r;
    case 0x02: r.size = pinv ? 4 : 1; r.sign = pinv; return r;
    case 0x05: r.size = 1; return r;
    case 0x04: r.size = 1; r.sign = 1; return r;
    case 0x03: case 0x07: r.size = 2; return r;
    case 0x06: r.size = 2; r.sign = 1; return r;
    case 0x08: r.size = 4; r.sign = 1; return r;
    case 0x09: r.size = 4; return r;
    case 0x0c: r.kind = K_F32; r.size = 4; return r;
    case 0x0d: r.kind = K_F64; r.size = 8; return r;
    case 0x11: case 0x15: {
        void* k = p_class_from_mono_type(t);
        if (!k || !p_class_is_valuetype(k)) return r;
        p_class_init(k);
        if (p_class_is_enum(k)) return classify(p_class_enum_basetype(k), pinv);
        uint32_t al;
        r.kind = K_STRUCT;
        r.size = (uint16_t)p_class_value_size(k, &al);
        int kind = -1, n = 0;
        if (hfa_scan(k, &kind, &n) && n > 0 && r.size == n * (kind ? 8 : 4)) { r.hfa = (uint8_t)n; r.hfa64 = (uint8_t)kind; }
        return r;
    }
    default: return r;
    }
}

static char* class_key(void* k) {
    void* o = p_class_get_nesting_type(k);
    char* s;
    if (o) {
        char* p = class_key(o);
        asprintf(&s, "%s/%s", p, p_class_get_name(k));
        free(p);
    } else {
        const char* ns = p_class_get_namespace(k);
        if (ns && *ns) asprintf(&s, "%s.%s", ns, p_class_get_name(k));
        else s = strdup(p_class_get_name(k));
    }
    return s;
}

typedef struct { icall_t* want; void* found; int hits; } search_t;
static void scan_asm(void* as, void* ud) {
    search_t* st = ud;
    void* img = p_assembly_get_image(as);
    int rows = p_image_get_table_rows(img, 2);
    const char* want = st->want->name;
    const char* sep = strstr(want, "::");
    if (!sep) return;
    size_t cl = (size_t)(sep - want);
    const char* paren = strchr(sep, '(');
    size_t ml = paren ? (size_t)(paren - sep - 2) : strlen(sep + 2);
    const char* dot = memchr(want, '.', cl) ? want : NULL;
    (void)dot;
    for (int i = 1; i <= rows; i++) {
        void* k = p_class_get(img, 0x02000000u | (uint32_t)i);
        if (!k) continue;
        const char* cn = p_class_get_name(k);
        size_t cnl = strlen(cn);
        if (cnl > cl || memcmp(want + cl - cnl, cn, cnl)) continue;
        char* key = class_key(k);
        int same = strlen(key) == cl && !memcmp(key, want, cl);
        free(key);
        if (!same) continue;
        void* it = NULL;
        void* m;
        while ((m = p_class_get_methods(k, &it))) {
            uint32_t ifl = 0;
            p_method_get_flags(m, &ifl);
            if (!(ifl & 0x1000)) continue;
            const char* mn = p_method_get_name(m);
            if (strlen(mn) != ml || memcmp(mn, sep + 2, ml)) continue;
            if (paren) {
                char* d = p_signature_get_desc(p_method_signature(m), 0);
                size_t dl = strlen(d);
                int eq = strlen(paren) == dl + 2 && !memcmp(paren + 1, d, dl);
                free(d);
                if (!eq) continue;
            }
            if (!st->found) st->found = m;
            st->hits++;
        }
    }
}

static void dll_stem(const char* in, char* out, size_t cap) {
    const char* b = in;
    for (const char* p = in; *p; p++) if (*p == '/' || *p == '\\') b = p + 1;
    if (!strncmp(b, "lib", 3) && strchr(b, '.') && (strstr(b, ".dylib") || strstr(b, ".so") || strstr(b, ".bundle"))) b += 3;
    snprintf(out, cap, "%s", b);
    static const char* const ext[] = { ".dll", ".dylib", ".so", ".bundle" };
    for (int changed = 1; changed;) {
        changed = 0;
        size_t l = strlen(out);
        for (int i = 0; i < 4; i++) {
            size_t e = strlen(ext[i]);
            if (l > e && !strcasecmp(out + l - e, ext[i])) { out[l - e] = 0; changed = 1; break; }
        }
    }
}
static int same_dll(const char* a, const char* b) {
    char x[256], y[256];
    dll_stem(a, x, sizeof x);
    dll_stem(b, y, sizeof y);
    return !strcasecmp(x, y);
}
static void scan_pinvoke(void* as, void* ud) {
    search_t* st = ud;
    void* img = p_assembly_get_image(as);
    void* im = p_image_get_table_info(img, 0x1c);
    void* mr = p_image_get_table_info(img, 0x1a);
    int n = im ? p_table_info_get_rows(im) : 0;
    for (int i = 0; i < n; i++) {
        uint32_t row[4], mrow[1];
        p_metadata_decode_row(im, i, row, 4);
        if (!(row[1] & 1) || strcmp(p_metadata_string_heap(img, row[2]), st->want->name)) continue;
        if (!row[3]) continue;
        p_metadata_decode_row(mr, (int)row[3] - 1, mrow, 1);
        if (!same_dll(p_metadata_string_heap(img, mrow[0]), st->want->dll)) continue;
        void* m = p_get_method(img, 0x06000000u | (row[1] >> 1), NULL);
        if (!m) continue;
        if (!st->found) st->found = m;
        st->hits++;
    }
}

static int resolve(icall_t* ic) {
    MT("resolve %s%s%s\n", ic->dll ? ic->dll : "", ic->dll ? "!" : "", ic->name);
    search_t st = { ic, NULL, 0 };
    p_assembly_foreach(ic->dll ? scan_pinvoke : scan_asm, &st);
    int pinv = ic->dll != NULL;
    if (!st.found) { y0_log("icall: no managed method for %s", ic->name); return 0; }
    if (st.hits > 1) y0_log("icall: %s matches %d overloads, using the first", ic->name, st.hits);
    void* sig = p_method_signature(st.found);
    int n = 0;
    if (p_signature_is_instance(sig)) ic->a[n++] = (targ){ K_INT, 0, 0, 0, 8 };
    void* it = NULL;
    void* t;
    while ((t = p_signature_get_params(sig, &it))) { if (n == 24) { y0_log("icall: %s has too many args", ic->name); return 0; } ic->a[n++] = classify(t, pinv); }
    ic->nargs = n;
    ic->ret = classify(p_signature_get_return_type(sig), pinv);
    return 1;
}

void m_mono_add_internal_call(y0_ctx* c) {
    pthread_once(&once, load);
    bind();
    pthread_mutex_lock(&icm);
    if (nic == NIC) { pthread_mutex_unlock(&icm); y0_fatal("icall: table full"); }
    int i = nic++;
    ics[i].fn = c->rdx;
    ics[i].name = strdup((const char*)c->rcx);
    pthread_mutex_unlock(&icm);
    p_add_internal_call(ics[i].name, y0_icall_stubs + 8 * i);
}

static void* new_stub(uint64_t fn, const char* name, const char* dll) {
    pthread_mutex_lock(&icm);
    for (int k = 0; k < nic; k++)
        if (ics[k].fn == fn && ics[k].dll && dll && !strcmp(ics[k].name, name) && same_dll(ics[k].dll, dll)) { pthread_mutex_unlock(&icm); return y0_icall_stubs + 8 * k; }
    if (nic == NIC) { pthread_mutex_unlock(&icm); y0_fatal("icall: table full"); }
    int i = nic++;
    ics[i].fn = fn;
    ics[i].name = strdup(name);
    ics[i].dll = dll ? strdup(dll) : NULL;
    pthread_mutex_unlock(&icm);
    return y0_icall_stubs + 8 * i;
}

static uint64_t host_call(const char* dll, const char* name, uint64_t a0, uint64_t a1) {
    size_t n;
    const y0_export* ex = y0_exports(&n);
    for (size_t i = 0; i < n; i++)
        if (!strcasecmp(ex[i].dll, dll) && !strcmp(ex[i].name, name)) {
            y0_ctx s = *y0_adopt_thread();
            s.rcx = a0;
            s.rdx = a1;
            ex[i].fn(&s);
            return s.rax;
        }
    return 0;
}

typedef struct { uint64_t load, sym, close, ud; } dlfb;
typedef struct { void* h; char* name; } dlh;
static dlh dlhs[1024];
static int ndlh;
static void* fb_load(const char* name, int flags, char** err, void* ud) {
    dlfb* f = ud;
    void* h = NULL;
    if (f->load) {
        uint64_t a[4] = { (uint64_t)name, (uint64_t)(uint32_t)flags, (uint64_t)err, f->ud };
        h = (void*)y0_guest_call(y0_adopt_thread(), f->load, 4, a);
    }
    if (!h) h = (void*)host_call("kernel32", "LoadLibraryA", (uint64_t)name, 0);
    MT("load %s -> %p\n", name, h);
    if (!h) return NULL;
    pthread_mutex_lock(&icm);
    int k = 0;
    while (k < ndlh && !(dlhs[k].h == h && !strcmp(dlhs[k].name, name))) k++;
    if (k == ndlh) {
        if (ndlh == 1024) { pthread_mutex_unlock(&icm); y0_fatal("mono: too many native libraries"); }
        dlhs[k].h = h;
        dlhs[k].name = strdup(name);
        ndlh++;
    }
    pthread_mutex_unlock(&icm);
    return &dlhs[k];
}
static void* fb_sym(void* hd, const char* name, char** err, void* ud) {
    dlfb* f = ud;
    dlh* d = hd;
    uint64_t a[4] = { (uint64_t)d->h, (uint64_t)name, (uint64_t)err, f->ud };
    uint64_t va = f->sym ? y0_guest_call(y0_adopt_thread(), f->sym, 4, a) : 0;
    if (!va) va = host_call("kernel32", "GetProcAddress", (uint64_t)d->h, (uint64_t)name);
    MT("sym %s!%s -> %llx\n", d->name, name, (unsigned long long)va);
    return va ? new_stub(va, name, d->name) : NULL;
}
static void* fb_close(void* hd, void* ud) {
    dlfb* f = ud;
    dlh* d = hd;
    if (f->close) { uint64_t a[2] = { (uint64_t)d->h, f->ud }; y0_guest_call(y0_adopt_thread(), f->close, 2, a); }
    return NULL;
}
void install_host_fallback(void) {
    static dlfb host;
    void* (*reg)(void*, void*, void*, void*) = dlsym(lib, "mono_dl_fallback_register");
    if (reg) reg((void*)fb_load, (void*)fb_sym, (void*)fb_close, &host);
}

void m_mono_dl_fallback_register(y0_ctx* c) {
    pthread_once(&once, load);
    bind();
    dlfb* f = calloc(1, sizeof *f);
    f->load = c->rcx; f->sym = c->rdx; f->close = c->r8; f->ud = c->r9;
    RET(c, (uint64_t)p_dl_fallback_register((void*)fb_load, (void*)fb_sym, (void*)fb_close, f));
}

typedef struct { uint64_t x[8], d[8], x8; } icregs;
void y0_dispatch(y0_ctx* c, uint64_t va);

static uint64_t sext(uint64_t v, const targ* t) {
    switch (t->size) {
    case 1: return t->sign ? (uint64_t)(int64_t)(int8_t)v : (uint8_t)v;
    case 2: return t->sign ? (uint64_t)(int64_t)(int16_t)v : (uint16_t)v;
    case 4: return t->sign ? (uint64_t)(int64_t)(int32_t)v : (uint32_t)v;
    default: return v;
    }
}

static uint64_t stk_take(const uint8_t* stk, size_t* nsaa, unsigned size) {
    unsigned n = size == 1 || size == 2 || size == 4 ? size : 8;
    *nsaa = (*nsaa + n - 1) & ~(size_t)(n - 1);
    uint64_t v = 0;
    memcpy(&v, stk + *nsaa, n);
    *nsaa += n;
    return v;
}
void y0_icall_dispatch(icregs* r, int slot, uint8_t* stk) {
    icall_t* ic = &ics[slot];
    if (ic->state <= 0) {
        pthread_mutex_lock(&icm);
        if (ic->state <= 0) ic->state = resolve(ic) ? 1 : -1;
        pthread_mutex_unlock(&icm);
        if (ic->state < 0) { y0_fatal("icall: cannot call %s", ic->name); }
    }
    y0_ctx* c = y0_adopt_thread();
    y0_ctx s = *c;
    uint64_t w[32];
    int nw = 0, ngrn = 0, nsrn = 0, nxm = 0;
    size_t nsaa = 0;
    _Alignas(16) uint8_t retbuf[256], bufs[24][64];
    int hidden = ic->ret.kind == K_STRUCT && !(ic->ret.size == 1 || ic->ret.size == 2 || ic->ret.size == 4 || ic->ret.size == 8);
    if (hidden) w[nw++] = (uint64_t)retbuf;
    for (int i = 0; i < ic->nargs; i++) {
        const targ* a = &ic->a[i];
        uint64_t v = 0;
        if (a->kind == K_INT) {
            if (ngrn < 8) v = r->x[ngrn++];
            else v = stk_take(stk, &nsaa, a->size);
            w[nw++] = sext(v, a);
        } else if (a->kind == K_F32 || a->kind == K_F64) {
            if (nsrn < 8) v = r->d[nsrn++];
            else v = stk_take(stk, &nsaa, a->kind == K_F32 ? 4 : 8);
            if (a->kind == K_F32) v &= 0xffffffffu;
            if (nw < 4) { memset(&s.xmm[nw], 0, 16); memcpy(&s.xmm[nw], &v, 8); }
            w[nw++] = v;
        } else {
            uint8_t* src = bufs[i];
            if (a->hfa) {
                int es = a->hfa64 ? 8 : 4;
                if (nsrn + a->hfa <= 8) { for (int k = 0; k < a->hfa; k++) memcpy(src + k * es, &r->d[nsrn + k], (size_t)es); nsrn += a->hfa; }
                else { nsrn = 8; nsaa = (nsaa + 7) & ~(size_t)7; memcpy(src, stk + nsaa, a->size); nsaa += (a->size + 7) & ~7u; }
            } else if (a->size <= 16) {
                int k = (a->size + 7) / 8;
                if (ngrn + k <= 8) { memcpy(src, &r->x[ngrn], a->size); ngrn += k; }
                else { ngrn = 8; nsaa = (nsaa + 7) & ~(size_t)7; memcpy(src, stk + nsaa, a->size); nsaa += (size_t)k * 8; }
            } else {
                uint64_t p;
                if (ngrn < 8) p = r->x[ngrn++];
                else p = stk_take(stk, &nsaa, 8);
                src = (uint8_t*)p;
            }
            if (a->size == 1 || a->size == 2 || a->size == 4 || a->size == 8) { memcpy(&v, src, a->size); w[nw++] = v; }
            else {
                if (src == bufs[i] && a->size > 64) { y0_fatal("icall: %s struct arg too big", ic->name); }
                w[nw++] = (uint64_t)src;
            }
        }
    }
    (void)nxm;
    uint64_t sp = (c->rsp - 0x80) & ~0xfull;
    int stack_args = nw > 4 ? nw - 4 : 0;
    sp -= (uint64_t)(0x20 + 8 * stack_args + 15) & ~0xfull;
    for (int i = 4; i < nw; i++) *(uint64_t*)(sp + 0x20 + 8 * (i - 4)) = w[i];
    sp -= 8;
    *(uint64_t*)sp = 0;
    s.rsp = sp;
    if (nw > 0) s.rcx = w[0];
    if (nw > 1) s.rdx = w[1];
    if (nw > 2) s.r8 = w[2];
    if (nw > 3) s.r9 = w[3];
    y0_tls_ctx = &s;
    y0_dispatch(&s, ic->fn);
    y0_tls_ctx = c;
    const targ* rt = &ic->ret;
    if (rt->kind == K_INT) r->x[0] = sext(s.rax, rt);
    else if (rt->kind == K_F32) { uint32_t b; memcpy(&b, &s.xmm[0], 4); r->d[0] = b; }
    else if (rt->kind == K_F64) memcpy(&r->d[0], &s.xmm[0], 8);
    else if (rt->kind == K_STRUCT) {
        uint8_t* src = hidden ? retbuf : (uint8_t*)&s.rax;
        if (rt->hfa) { int es = rt->hfa64 ? 8 : 4; for (int k = 0; k < rt->hfa; k++) { r->d[k] = 0; memcpy(&r->d[k], src + k * es, (size_t)es); } }
        else if (rt->size <= 16) { r->x[0] = r->x[1] = 0; memcpy(r->x, src, rt->size); }
        else memcpy((void*)r->x8, src, rt->size);
    }
}

void m_mono_set_assemblies_path_null_separated(y0_ctx* c) {
    pthread_once(&once, load);
    const char* in = (const char*)c->rcx;
    size_t n = 0;
    while (in[n]) n += strlen(in + n) + 1;
    char bcl[1024];
    int bl = snprintf(bcl, sizeof bcl, "%s/lib/mono/unityjit-macos", y0_mono_dir) + 1;
    char* out = malloc((size_t)bl + n + 1);
    memcpy(out, bcl, (size_t)bl);
    memcpy(out + bl, in, n + 1);
    void (*f)(const char*) = dlsym(lib, "mono_set_assemblies_path_null_separated");
    f(out);
}

typedef struct { y0_ctx* c; uint8_t* lo; size_t size; } gstack;
static gstack gstacks[4096];
static int ngstacks;
static pthread_mutex_t gsm = PTHREAD_MUTEX_INITIALIZER;
void y0_gc_stack(y0_ctx* c, void* lo, size_t size) {
    pthread_mutex_lock(&gsm);
    if (ngstacks < 4096) gstacks[ngstacks++] = (gstack){ c, lo, size };
    pthread_mutex_unlock(&gsm);
}

static void (*prev_push)(void);
static void (*gc_push_all_stack)(void*, void*);
static void (*gc_push_all)(void*, void*);
static void push_guest_roots(void) {
    if (prev_push) prev_push();
    size_t pg = (size_t)getpagesize();
    for (int i = 0; i < ngstacks; i++) {
        gstack* g = &gstacks[i];
        size_t np = g->size / pg;
        char vec[4096];
        size_t lo = np;
        for (size_t at = 0; at < np && lo == np; at += sizeof vec) {
            size_t n = np - at < sizeof vec ? np - at : sizeof vec;
            if (mincore(g->lo + at * pg, n * pg, vec)) { lo = 0; break; }
            for (size_t k = 0; k < n; k++) if (vec[k] & 1) { lo = at + k; break; }
        }
        if (lo < np) gc_push_all_stack(g->lo + lo * pg, g->lo + g->size);
        gc_push_all(g->c, (uint8_t*)g->c + sizeof *g->c);
    }
}
void install_gc_roots(void) {
    void* (*get)(void) = dlsym(lib, "GC_get_push_other_roots");
    void (*set)(void (*)(void)) = dlsym(lib, "GC_set_push_other_roots");
    *(void**)&gc_push_all_stack = dlsym(lib, "GC_push_all_stack");
    *(void**)&gc_push_all = dlsym(lib, "GC_push_all");
    if (!get || !set || !gc_push_all_stack || !gc_push_all) { y0_log("mono: no GC root hooks, guest stacks unscanned"); return; }
    prev_push = (void (*)(void))get();
    set(push_guest_roots);
}

void m_mono_gc_set_heap_validate_frequency(y0_ctx* c) { (void)c; }
void m_mono_gc_set_heap_verifier_callback(y0_ctx* c) { (void)c; }
void m_mono_unity_lock_dynamic_function_access_tables64(y0_ctx* c) { (void)c; }
void m_mono_unity_unlock_dynamic_function_access_tables64(y0_ctx* c) { (void)c; }

void y0_native_call(icregs* r, void* fn, const uint8_t* stk, size_t n);
MF(void*, p_jit_info_table_find, void*, void*);
MF(void*, p_jit_info_get_method, void*);
MF(void*, p_get_root_domain, void);

typedef struct { uint64_t va; int nargs; targ ret, a[24]; } ntarget;
static ntarget nts[4096];
static int nnts;
static pthread_mutex_t ntm = PTHREAD_MUTEX_INITIALIZER;

static ntarget* native_sig(uint64_t va) {
    pthread_mutex_lock(&ntm);
    for (int i = 0; i < nnts; i++) if (nts[i].va == va) { pthread_mutex_unlock(&ntm); return &nts[i]; }
    pthread_mutex_unlock(&ntm);
    if (!p_jit_info_table_find) {
        *(void**)&p_jit_info_table_find = dlsym(lib, "mono_jit_info_table_find");
        *(void**)&p_jit_info_get_method = dlsym(lib, "mono_jit_info_get_method");
        *(void**)&p_get_root_domain = dlsym(lib, "mono_get_root_domain");
    }
    void* ji = p_jit_info_table_find(p_get_root_domain(), (void*)va);
    void* m = ji ? p_jit_info_get_method(ji) : NULL;
    if (!m) return NULL;
    ntarget t = { va, 0, { 0 }, { { 0 } } };
    void* sig = p_method_signature(m);
    void* it = NULL;
    void* ty;
    if (p_signature_is_instance(sig)) t.a[t.nargs++] = (targ){ K_INT, 0, 0, 0, 8 };
    while ((ty = p_signature_get_params(sig, &it))) { if (t.nargs == 24) return NULL; t.a[t.nargs++] = classify(ty, 1); }
    t.ret = classify(p_signature_get_return_type(sig), 1);
    pthread_mutex_lock(&ntm);
    ntarget* r = NULL;
    if (nnts < 4096) { nts[nnts] = t; r = &nts[nnts++]; }
    pthread_mutex_unlock(&ntm);
    return r;
}

static void put_stack(uint8_t* stk, size_t* off, const void* v, size_t size, size_t align) {
    *off = (*off + align - 1) & ~(align - 1);
    memcpy(stk + *off, v, size);
    *off += size;
}

int y0_mono_native_target(y0_ctx* c, uint64_t va) {
    if (!lib) return 0;
    bind();
    ntarget* t = native_sig(va);
    if (!t) return 0;
    icregs r;
    memset(&r, 0, sizeof r);
    _Alignas(16) uint8_t stk[512], ret[256], tmp[24][64];
    size_t so = 0;
    int ngrn = 0, nsrn = 0;
    int hidden = t->ret.kind == K_STRUCT && !(t->ret.size == 1 || t->ret.size == 2 || t->ret.size == 4 || t->ret.size == 8);
    int slot = hidden ? 1 : 0;
#define SLOT(i) ((i) == 0 ? c->rcx : (i) == 1 ? c->rdx : (i) == 2 ? c->r8 : (i) == 3 ? c->r9 : *(uint64_t*)(c->rsp + 8 + 8 * (uint64_t)(i)))
    for (int i = 0; i < t->nargs; i++, slot++) {
        const targ* a = &t->a[i];
        uint64_t v = SLOT(slot);
        if (a->kind == K_INT) {
            if (ngrn < 8) r.x[ngrn++] = sext(v, a);
            else put_stack(stk, &so, &v, a->size, a->size);
        } else if (a->kind == K_F32 || a->kind == K_F64) {
            if (slot < 4) memcpy(&v, &c->xmm[slot], 8);
            if (a->kind == K_F32) v &= 0xffffffffu;
            if (nsrn < 8) r.d[nsrn++] = v;
            else put_stack(stk, &so, &v, a->size, a->size);
        } else {
            const uint8_t* src = (a->size == 1 || a->size == 2 || a->size == 4 || a->size == 8) ? (const uint8_t*)&v : (const uint8_t*)v;
            if (a->hfa) {
                int es = a->hfa64 ? 8 : 4;
                if (nsrn + a->hfa <= 8) { for (int k = 0; k < a->hfa; k++) { r.d[nsrn + k] = 0; memcpy(&r.d[nsrn + k], src + k * es, (size_t)es); } nsrn += a->hfa; }
                else { nsrn = 8; put_stack(stk, &so, src, a->size, (size_t)es); }
            } else if (a->size <= 16) {
                int k = (a->size + 7) / 8;
                if (ngrn + k <= 8) { memcpy(&r.x[ngrn], src, a->size); ngrn += k; }
                else { ngrn = 8; put_stack(stk, &so, src, a->size, 8); }
            } else {
                if (a->size > 64) y0_fatal("native call: struct arg of %u bytes", a->size);
                memcpy(tmp[i], src, a->size);
                uint64_t p = (uint64_t)tmp[i];
                if (ngrn < 8) r.x[ngrn++] = p;
                else put_stack(stk, &so, &p, 8, 8);
            }
        }
        if (so > sizeof stk - 64) y0_fatal("native call: too many stack args");
    }
#undef SLOT
    const targ* rt = &t->ret;
    if (rt->kind == K_STRUCT && !rt->hfa && rt->size > 16) r.x8 = (uint64_t)ret;
    y0_native_call(&r, (void*)va, stk, so);
    if (rt->kind == K_INT) c->rax = sext(r.x[0], rt);
    else if (rt->kind == K_F32 || rt->kind == K_F64) { memset(&c->xmm[0], 0, 16); memcpy(&c->xmm[0], &r.d[0], rt->kind == K_F32 ? 4 : 8); }
    else if (rt->kind == K_STRUCT) {
        if (rt->hfa) { int es = rt->hfa64 ? 8 : 4; for (int k = 0; k < rt->hfa; k++) memcpy(ret + k * es, &r.d[k], (size_t)es); }
        else if (rt->size <= 16) memcpy(ret, r.x, rt->size);
        if (hidden) { memcpy((void*)c->rcx, ret, rt->size); c->rax = c->rcx; }
        else { c->rax = 0; memcpy(&c->rax, ret, rt->size); }
    }
    c->rsp += 8;
    return 1;
}
