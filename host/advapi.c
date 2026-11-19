#include "k32.h"
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#include <CommonCrypto/CommonDigest.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <unistd.h>

void k32_expand_env(const char* in, char* out, size_t cap);
int k32_getenv(const char* name, char* out, size_t cap);

enum { REG_NONE, REG_SZ, REG_EXPAND_SZ, REG_BINARY, REG_DWORD, REG_DWORD_BE, REG_LINK, REG_MULTI_SZ, REG_QWORD = 11 };

typedef struct rval { uint16_t* name; uint32_t type, size; uint8_t* data; } rval;
typedef struct rkey {
    uint16_t* name;
    struct rkey* parent;
    struct rkey** sub;
    int nsub, capsub;
    rval* vals;
    int nval, capval;
    int dead;
    uint64_t mtime;
} rkey;

static pthread_mutex_t rm = PTHREAD_MUTEX_INITIALIZER;
static rkey* roots[7];
static rkey* hkeys[4096];
#define HK_BASE 0x7e000000ull

static uint16_t up(uint16_t c) {
    if (c >= 'a' && c <= 'z') return c - 32;
    if (c >= 0xe0 && c <= 0xfe && c != 0xf7) return c - 32;
    return c;
}
static int wicmp(const uint16_t* a, const uint16_t* b) {
    for (;; a++, b++) {
        uint16_t x = up(*a), y = up(*b);
        if (x != y || !x) return (int)x - (int)y;
    }
}
static int wicmpn(const uint16_t* a, const uint16_t* b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        uint16_t x = up(a[i]), y = up(b[i]);
        if (x != y) return (int)x - (int)y;
        if (!x) return 0;
    }
    return b[n] ? -1 : 0;
}
static uint16_t* wdupn(const uint16_t* s, size_t n) {
    uint16_t* d = malloc((n + 1) * 2);
    memcpy(d, s, n * 2);
    d[n] = 0;
    return d;
}
static uint16_t* wdup(const uint16_t* s) { return wdupn(s, k32_wlen(s)); }

static rkey* key_new(rkey* parent, const uint16_t* name, size_t n) {
    rkey* k = calloc(1, sizeof *k);
    k->name = wdupn(name, n);
    k->parent = parent;
    k->mtime = k32_filetime_now();
    if (parent) {
        if (parent->nsub == parent->capsub) {
            parent->capsub = parent->capsub ? parent->capsub * 2 : 4;
            parent->sub = realloc(parent->sub, (size_t)parent->capsub * sizeof *parent->sub);
        }
        int i = parent->nsub;
        while (i > 0 && wicmp(parent->sub[i - 1]->name, k->name) > 0) { parent->sub[i] = parent->sub[i - 1]; i--; }
        parent->sub[i] = k;
        parent->nsub++;
    }
    return k;
}
static rkey* child(rkey* k, const uint16_t* name, size_t n) {
    for (int i = 0; i < k->nsub; i++) if (!wicmpn(name, k->sub[i]->name, n)) return k->sub[i];
    return NULL;
}
static rval* val_find(rkey* k, const uint16_t* name) {
    static const uint16_t empty[1] = { 0 };
    if (!name) name = empty;
    for (int i = 0; i < k->nval; i++) if (!wicmp(k->vals[i].name, name)) return &k->vals[i];
    return NULL;
}
static void key_free(rkey* k) {
    for (int i = 0; i < k->nsub; i++) key_free(k->sub[i]);
    for (int i = 0; i < k->nval; i++) { free(k->vals[i].name); free(k->vals[i].data); }
    free(k->sub);
    free(k->vals);
    free(k->name);
    k->dead = 1;
    k->sub = NULL;
    k->vals = NULL;
    k->name = NULL;
    k->nsub = k->nval = 0;
}
static void key_unlink(rkey* k) {
    rkey* p = k->parent;
    for (int i = 0; p && i < p->nsub; i++)
        if (p->sub[i] == k) { memmove(p->sub + i, p->sub + i + 1, (size_t)(p->nsub - i - 1) * sizeof *p->sub); p->nsub--; break; }
    k->parent = NULL;
}
static void key_kill(rkey* k) {
    for (int i = 0; i < k->nsub; i++) key_kill(k->sub[i]);
    k->dead = 1;
}

static void hexw(FILE* f, const uint8_t* p, size_t n) { for (size_t i = 0; i < n; i++) fprintf(f, "%02x", p[i]); }
static void save_key(FILE* f, rkey* k, int depth) {
    fprintf(f, "K %d ", depth);
    hexw(f, (const uint8_t*)k->name, k32_wlen(k->name) * 2);
    fputc('\n', f);
    for (int i = 0; i < k->nval; i++) {
        fprintf(f, "V %u ", k->vals[i].type);
        hexw(f, (const uint8_t*)k->vals[i].name, k32_wlen(k->vals[i].name) * 2);
        fputs(" :", f);
        hexw(f, k->vals[i].data, k->vals[i].size);
        fputc('\n', f);
    }
    for (int i = 0; i < k->nsub; i++) save_key(f, k->sub[i], depth + 1);
}
static char reg_path[1100];
static void reg_save(void) {
    if (!reg_path[0]) return;
    char tmp[1200];
    snprintf(tmp, sizeof tmp, "%s.tmp", reg_path);
    FILE* f = fopen(tmp, "w");
    if (!f) return;
    for (int i = 1; i < 6; i++) if (i != 4) { fprintf(f, "R %d\n", i); save_key(f, roots[i], 0); }
    fclose(f);
    rename(tmp, reg_path);
}
static size_t unhex(const char* s, uint8_t* out, size_t cap) {
    size_t n = 0;
    while (n < cap && isxdigit((unsigned char)s[0]) && isxdigit((unsigned char)s[1])) {
        unsigned v;
        sscanf(s, "%2x", &v);
        out[n++] = (uint8_t)v;
        s += 2;
    }
    return n;
}
static void set_val(rkey* k, const uint16_t* name, uint32_t type, const void* data, uint32_t size);
static void reg_load(void) {
    FILE* f = fopen(reg_path, "r");
    if (!f) return;
    char* line = NULL;
    size_t cap = 0;
    rkey* stack[256] = { 0 };
    rkey* cur = NULL;
    size_t bcap = 1 << 20;
    uint8_t* buf = malloc(bcap);
    ssize_t len;
    while ((len = getline(&line, &cap, f)) > 0) {
        if ((size_t)len / 2 + 2 > bcap) { bcap = (size_t)len; buf = realloc(buf, bcap); }
        if (line[0] == 'R') {
            int r = atoi(line + 2);
            cur = r >= 1 && r <= 5 && r != 4 ? roots[r] : NULL;
            stack[0] = cur;
            continue;
        }
        if (!stack[0]) continue;
        if (line[0] == 'K') {
            int depth = atoi(line + 2);
            const char* h = strchr(line + 2, ' ');
            if (!h || depth < 0 || depth > 254) { cur = NULL; continue; }
            if (depth == 0) { cur = stack[0]; continue; }
            if (!stack[depth - 1]) { cur = NULL; continue; }
            size_t n = unhex(h + 1, buf, bcap) / 2;
            rkey* k = child(stack[depth - 1], (uint16_t*)buf, n);
            cur = stack[depth] = k ? k : key_new(stack[depth - 1], (uint16_t*)buf, n);
            stack[depth + 1] = NULL;
        } else if (line[0] == 'V' && cur) {
            uint32_t type = (uint32_t)strtoul(line + 2, NULL, 10);
            const char* h = strchr(line + 2, ' ');
            const char* d = h ? strstr(h, " :") : NULL;
            if (!d) continue;
            size_t n = unhex(h + 1, buf, bcap) / 2;
            uint16_t* name = wdupn((uint16_t*)buf, n);
            size_t dn = unhex(d + 2, buf, bcap);
            set_val(cur, name, type, buf, (uint32_t)dn);
            free(name);
        }
    }
    free(buf);
    free(line);
    fclose(f);
}

static void set_val(rkey* k, const uint16_t* name, uint32_t type, const void* data, uint32_t size) {
    static const uint16_t empty[1] = { 0 };
    rval* v = val_find(k, name ? name : empty);
    if (!v) {
        if (k->nval == k->capval) { k->capval = k->capval ? k->capval * 2 : 4; k->vals = realloc(k->vals, (size_t)k->capval * sizeof *k->vals); }
        v = &k->vals[k->nval++];
        v->name = wdup(name ? name : empty);
        v->data = NULL;
    }
    free(v->data);
    v->type = type;
    v->size = size;
    v->data = malloc(size ? size : 1);
    if (size) memcpy(v->data, data, size);
    k->mtime = k32_filetime_now();
}
static void set_sz(rkey* k, const char* name, uint32_t type, const char* s) {
    uint16_t n[256], w[1024];
    k32_u2w(name, n, 256);
    size_t l = k32_u2w(s, w, 1024);
    set_val(k, n, type, w, (uint32_t)(l + 1) * 2);
}
static void set_dw(rkey* k, const char* name, uint32_t v) { uint16_t n[256]; k32_u2w(name, n, 256); set_val(k, n, REG_DWORD, &v, 4); }
static rkey* mkpath(rkey* k, const char* path) {
    uint16_t w[512];
    size_t n = k32_u2w(path, w, 512);
    size_t s = 0;
    for (size_t i = 0; i <= n; i++) {
        if (i == n || w[i] == '\\') {
            if (i > s) { rkey* c = child(k, w + s, i - s); k = c ? c : key_new(k, w + s, i - s); }
            s = i + 1;
        }
    }
    return k;
}

static void reg_init(void) {
    static int done;
    if (done) return;
    done = 1;
    static const uint16_t nm[1] = { 0 };
    for (int i = 1; i < 6; i++) roots[i] = key_new(NULL, nm, 0);
    roots[0] = mkpath(roots[2], "SOFTWARE\\Classes");
    roots[4] = roots[3];
    rkey* users_def = mkpath(roots[3], ".DEFAULT");
    (void)users_def;
    rkey* cv = mkpath(roots[2], "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion");
    set_sz(cv, "ProductName", REG_SZ, "Windows 10 Pro");
    set_sz(cv, "EditionID", REG_SZ, "Professional");
    set_sz(cv, "InstallationType", REG_SZ, "Client");
    set_sz(cv, "CurrentVersion", REG_SZ, "6.3");
    set_sz(cv, "CurrentBuild", REG_SZ, "19045");
    set_sz(cv, "CurrentBuildNumber", REG_SZ, "19045");
    set_sz(cv, "DisplayVersion", REG_SZ, "22H2");
    set_sz(cv, "ReleaseId", REG_SZ, "2009");
    set_sz(cv, "SystemRoot", REG_SZ, "C:\\Windows");
    set_sz(cv, "RegisteredOwner", REG_SZ, "Player");
    set_dw(cv, "CurrentMajorVersionNumber", 10);
    set_dw(cv, "CurrentMinorVersionNumber", 0);
    set_dw(cv, "UBR", 3803);
    rkey* wcv = mkpath(roots[2], "SOFTWARE\\Microsoft\\Windows\\CurrentVersion");
    set_sz(wcv, "ProgramFilesDir", REG_SZ, "C:\\Program Files");
    set_sz(wcv, "ProgramFilesDir (x86)", REG_SZ, "C:\\Program Files (x86)");
    set_sz(wcv, "CommonFilesDir", REG_SZ, "C:\\Program Files\\Common Files");
    set_sz(wcv, "ProgramW6432Dir", REG_SZ, "C:\\Program Files");
    rkey* cpu = mkpath(roots[2], "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0");
    char brand[128] = "Apple Silicon";
    size_t bl = sizeof brand;
    sysctlbyname("machdep.cpu.brand_string", brand, &bl, NULL, 0);
    set_sz(cpu, "ProcessorNameString", REG_SZ, brand);
    set_sz(cpu, "VendorIdentifier", REG_SZ, "GenuineIntel");
    set_sz(cpu, "Identifier", REG_SZ, "Intel64 Family 6 Model 60 Stepping 3");
    set_dw(cpu, "~MHz", 3200);
    mkpath(roots[1], "Software\\Microsoft\\Windows\\CurrentVersion");
    rkey* desk = mkpath(roots[1], "Control Panel\\Desktop");
    set_sz(desk, "WheelScrollLines", REG_SZ, "3");
    mkpath(roots[1], "Environment");
    mkpath(roots[1], "Software\\Classes");
    const char* ur = k32_user_root();
    if (ur && *ur) {
        snprintf(reg_path, sizeof reg_path, "%s/registry.txt", ur);
        reg_load();
    }
    rkey* cr = mkpath(roots[2], "SOFTWARE\\Microsoft\\Cryptography");
    if (!val_find(cr, (const uint16_t[]){ 'M', 'a', 'c', 'h', 'i', 'n', 'e', 'G', 'u', 'i', 'd', 0 })) {
        uint8_t g[16];
        arc4random_buf(g, 16);
        char s[40];
        snprintf(s, sizeof s, "%02x%02x%02x%02x-%02x%02x-4%x%02x-%x%x%02x-%02x%02x%02x%02x%02x%02x", g[0], g[1], g[2], g[3], g[4], g[5], g[6] & 15, g[7],
                 8 | (g[8] & 3), g[8] >> 4, g[9], g[10], g[11], g[12], g[13], g[14], g[15]);
        set_sz(cr, "MachineGuid", REG_SZ, s);
        reg_save();
    }
}

static rkey* hk_get(uint64_t h) {
    uint32_t lo = (uint32_t)h, hi = (uint32_t)(h >> 32);
    if (lo >= 0x80000000u && lo <= 0x80000005u && (hi == 0 || hi == 0xffffffffu)) { reg_init(); return roots[lo - 0x80000000u]; }
    if (h >= HK_BASE && h < HK_BASE + 4096) return hkeys[h - HK_BASE];
    return NULL;
}
static uint64_t hk_new(rkey* k) {
    for (int i = 1; i < 4096; i++) if (!hkeys[i]) { hkeys[i] = k; return HK_BASE + (uint64_t)i; }
    return 0;
}
static int is_str(uint32_t t) { return t == REG_SZ || t == REG_EXPAND_SZ || t == REG_MULTI_SZ; }

static long walk(rkey* k, const uint16_t* path, int create, rkey** out, int* created) {
    if (created) *created = 0;
    if (!k) return 6;
    if (k->dead) return 1018;
    if (!path) { *out = k; return 0; }
    size_t n = k32_wlen(path), s = 0;
    while (s < n && path[s] == '\\') s++;
    for (size_t i = s; i <= n; i++) {
        if (i == n || path[i] == '\\') {
            if (i > s) {
                rkey* c = child(k, path + s, i - s);
                if (!c) {
                    if (!create) return 2;
                    c = key_new(k, path + s, i - s);
                    if (created) *created = 1;
                }
                k = c;
            }
            s = i + 1;
        }
    }
    *out = k;
    return 0;
}

static long reg_open(uint64_t h, const uint16_t* sub, uint64_t* out, int create, uint32_t* disp) {
    if (!out) return 87;
    pthread_mutex_lock(&rm);
    rkey* k = NULL;
    int created = 0;
    long e = walk(hk_get(h), sub, create, &k, &created);
    if (!e) { *out = hk_new(k); if (!*out) e = 1450; }
    if (!e && created) reg_save();
    pthread_mutex_unlock(&rm);
    if (disp && !e) *disp = created ? 1 : 2;
    return e;
}

static uint16_t* aw(const char* s, uint16_t* buf, int cap) {
    if (!s) return NULL;
    int n = k32_a2w(s, -1, buf, cap);
    if (n <= 0) buf[0] = 0;
    return buf;
}

static void h_RegOpenKeyExW(y0_ctx* c) { RET(c, reg_open(c->rcx, (const uint16_t*)c->rdx, (uint64_t*)ARG(c, 4), 0, NULL)); }
static void h_RegOpenKeyExA(y0_ctx* c) { uint16_t w[512]; RET(c, reg_open(c->rcx, aw((const char*)c->rdx, w, 512), (uint64_t*)ARG(c, 4), 0, NULL)); }
static void h_RegOpenKeyW(y0_ctx* c) { RET(c, reg_open(c->rcx, (const uint16_t*)c->rdx, (uint64_t*)c->r8, 0, NULL)); }
static void h_RegOpenKeyA(y0_ctx* c) { uint16_t w[512]; RET(c, reg_open(c->rcx, aw((const char*)c->rdx, w, 512), (uint64_t*)c->r8, 0, NULL)); }
static void h_RegCreateKeyExW(y0_ctx* c) { RET(c, reg_open(c->rcx, (const uint16_t*)c->rdx, (uint64_t*)ARG(c, 7), 1, (uint32_t*)ARG(c, 8))); }
static void h_RegCreateKeyExA(y0_ctx* c) { uint16_t w[512]; RET(c, reg_open(c->rcx, aw((const char*)c->rdx, w, 512), (uint64_t*)ARG(c, 7), 1, (uint32_t*)ARG(c, 8))); }
static void h_RegCreateKeyW(y0_ctx* c) { RET(c, reg_open(c->rcx, (const uint16_t*)c->rdx, (uint64_t*)c->r8, 1, NULL)); }
static void h_RegCreateKeyA(y0_ctx* c) { uint16_t w[512]; RET(c, reg_open(c->rcx, aw((const char*)c->rdx, w, 512), (uint64_t*)c->r8, 1, NULL)); }
static void h_RegOpenCurrentUser(y0_ctx* c) { *(uint64_t*)c->rdx = 0xffffffff80000001ull; RET(c, 0); }
static void h_RegCloseKey(y0_ctx* c) {
    uint64_t h = c->rcx;
    uint32_t lo = (uint32_t)h;
    if (lo >= 0x80000000u && lo <= 0x80000006u) { RET(c, 0); return; }
    pthread_mutex_lock(&rm);
    long e = h >= HK_BASE && h < HK_BASE + 4096 && hkeys[h - HK_BASE] ? 0 : 6;
    if (!e) hkeys[h - HK_BASE] = NULL;
    pthread_mutex_unlock(&rm);
    RET(c, e);
}
static void h_RegFlushKey(y0_ctx* c) { RET(c, 0); }
static void h_RegNotifyChangeKeyValue(y0_ctx* c) { RET(c, 0); }
static void h_RegDisablePredefinedCache(y0_ctx* c) { RET(c, 0); }

static long get_key(uint64_t h, rkey** k) {
    *k = hk_get(h);
    if (!*k) return 6;
    if ((*k)->dead) return 1018;
    return 0;
}

static long set_value(uint64_t h, const uint16_t* sub, const uint16_t* name, uint32_t type, const uint8_t* data, uint32_t size, int ansi) {
    pthread_mutex_lock(&rm);
    rkey* k;
    long e = get_key(h, &k);
    if (!e && sub && *sub) e = walk(k, sub, 1, &k, NULL);
    if (e) { pthread_mutex_unlock(&rm); return e; }
    if (!data && size) { pthread_mutex_unlock(&rm); return 998; }
    if (ansi && is_str(type) && size) {
        uint16_t* w = malloc((size_t)size * 2 + 2);
        int n = k32_a2w((const char*)data, (int)size, w, (int)size + 1);
        set_val(k, name, type, w, (uint32_t)n * 2);
        free(w);
    } else set_val(k, name, type, data, size);
    reg_save();
    pthread_mutex_unlock(&rm);
    return 0;
}
static void h_RegSetValueExW(y0_ctx* c) { RET(c, set_value(c->rcx, NULL, (const uint16_t*)c->rdx, (uint32_t)c->r9, (const uint8_t*)ARG(c, 4), (uint32_t)ARG(c, 5), 0)); }
static void h_RegSetValueExA(y0_ctx* c) { uint16_t w[512]; RET(c, set_value(c->rcx, NULL, aw((const char*)c->rdx, w, 512), (uint32_t)c->r9, (const uint8_t*)ARG(c, 4), (uint32_t)ARG(c, 5), 1)); }
static void h_RegSetKeyValueW(y0_ctx* c) { RET(c, set_value(c->rcx, (const uint16_t*)c->rdx, (const uint16_t*)c->r8, (uint32_t)c->r9, (const uint8_t*)ARG(c, 4), (uint32_t)ARG(c, 5), 0)); }
static void h_RegSetKeyValueA(y0_ctx* c) {
    uint16_t a[512], b[512];
    RET(c, set_value(c->rcx, aw((const char*)c->rdx, a, 512), aw((const char*)c->r8, b, 512), (uint32_t)c->r9, (const uint8_t*)ARG(c, 4), (uint32_t)ARG(c, 5), 1));
}
static void h_RegSetValueW(y0_ctx* c) {
    if ((uint32_t)c->r8 != REG_SZ || !c->r9) { RET(c, 87); return; }
    RET(c, set_value(c->rcx, (const uint16_t*)c->rdx, NULL, REG_SZ, (const uint8_t*)c->r9, (uint32_t)(k32_wlen((const uint16_t*)c->r9) + 1) * 2, 0));
}
static void h_RegSetValueA(y0_ctx* c) {
    if ((uint32_t)c->r8 != REG_SZ || !c->r9) { RET(c, 87); return; }
    uint16_t a[512];
    RET(c, set_value(c->rcx, aw((const char*)c->rdx, a, 512), NULL, REG_SZ, (const uint8_t*)c->r9, (uint32_t)strlen((const char*)c->r9) + 1, 1));
}

static uint8_t* ansi_data(const rval* v, uint32_t* n) {
    uint8_t* out = malloc((size_t)v->size * 2 + 2);
    int k = v->size >= 2 ? k32_w2a((const uint16_t*)v->data, (int)(v->size / 2), (char*)out, (int)v->size * 2 + 2) : 0;
    *n = (uint32_t)(k > 0 ? k : 0);
    return out;
}
static long copy_out(const uint8_t* src, uint32_t n, uint8_t* data, uint32_t* size) {
    if (data && !size) return 998;
    if (!size) return 0;
    if (data && *size < n) { *size = n; return 234; }
    if (data) memcpy(data, src, n);
    *size = n;
    return 0;
}
static long query_value(uint64_t h, const uint16_t* name, uint32_t* type, uint8_t* data, uint32_t* size, int ansi) {
    pthread_mutex_lock(&rm);
    rkey* k;
    long e = get_key(h, &k);
    rval* v = e ? NULL : val_find(k, name);
    if (!e && !v) e = 2;
    if (e) { pthread_mutex_unlock(&rm); return e; }
    if (type) *type = v->type;
    if (ansi && is_str(v->type)) {
        uint32_t n;
        uint8_t* a = ansi_data(v, &n);
        e = copy_out(a, n, data, size);
        free(a);
    } else e = copy_out(v->data, v->size, data, size);
    pthread_mutex_unlock(&rm);
    return e;
}
static void h_RegQueryValueExW(y0_ctx* c) { RET(c, query_value(c->rcx, (const uint16_t*)c->rdx, (uint32_t*)c->r9, (uint8_t*)ARG(c, 4), (uint32_t*)ARG(c, 5), 0)); }
static void h_RegQueryValueExA(y0_ctx* c) { uint16_t w[512]; RET(c, query_value(c->rcx, aw((const char*)c->rdx, w, 512), (uint32_t*)c->r9, (uint8_t*)ARG(c, 4), (uint32_t*)ARG(c, 5), 1)); }

static long query_default(uint64_t h, const uint16_t* sub, uint8_t* data, uint32_t* size, int ansi) {
    uint64_t k = h;
    if (sub && *sub) { long e = reg_open(h, sub, &k, 0, NULL); if (e) return e; }
    uint32_t type;
    long e = query_value(k, NULL, &type, data, size, ansi);
    if (e == 2) {
        static const uint8_t z[2] = { 0, 0 };
        e = copy_out(z, ansi ? 1 : 2, data, size);
    }
    if (k != h) { pthread_mutex_lock(&rm); hkeys[k - HK_BASE] = NULL; pthread_mutex_unlock(&rm); }
    return e;
}
static void h_RegQueryValueW(y0_ctx* c) { RET(c, query_default(c->rcx, (const uint16_t*)c->rdx, (uint8_t*)c->r8, (uint32_t*)c->r9, 0)); }
static void h_RegQueryValueA(y0_ctx* c) { uint16_t w[512]; RET(c, query_default(c->rcx, aw((const char*)c->rdx, w, 512), (uint8_t*)c->r8, (uint32_t*)c->r9, 1)); }

static long get_value(uint64_t h, const uint16_t* sub, const uint16_t* name, uint32_t flags, uint32_t* ptype, uint8_t* data, uint32_t* size, int ansi) {
    if ((flags & 0xffff) == 0 || ((flags & 4) && !(flags & 0x10000000) && (flags & 0xffff) != 0xffff)) return 87;
    if (data && !size) return 87;
    pthread_mutex_lock(&rm);
    rkey* k;
    long e = get_key(h, &k);
    if (!e && sub && *sub) e = walk(k, sub, 0, &k, NULL);
    rval* v = e ? NULL : val_find(k, name);
    if (!e && !v) e = 2;
    if (e) { pthread_mutex_unlock(&rm); if (data && size && (flags & 0x20000000)) memset(data, 0, *size); return e; }
    uint32_t type = v->type, n = v->size;
    uint8_t* buf = malloc((size_t)n + 4);
    memcpy(buf, v->data, n);
    pthread_mutex_unlock(&rm);
    if (type == REG_EXPAND_SZ && !(flags & 0x10000000)) {
        char u[8192], x[8192];
        uint16_t* t = calloc(n / 2 + 1, 2);
        memcpy(t, buf, n & ~1u);
        k32_w2u(t, u, sizeof u);
        free(t);
        k32_expand_env(u, x, sizeof x);
        free(buf);
        buf = malloc(16384 * 2 + 4);
        n = (uint32_t)(k32_u2w(x, (uint16_t*)buf, 16384) + 1) * 2;
        type = REG_SZ;
    }
    static const uint32_t bit[12] = { 1, 2, 4, 8, 0x10, 0, 0, 0x20, 0, 0, 0, 0x40 };
    uint32_t want = type < 12 ? bit[type] : 0;
    int ok = (flags & 0xffff) == 0xffff || (want && (flags & want));
    if (ok && type == REG_BINARY && (flags & 0xffff) == 0x18 && n != 4) ok = 0;
    if (ok && type == REG_BINARY && (flags & 0xffff) == 0x48 && n != 8) ok = 0;
    if (!ok) { free(buf); if (data && size && (flags & 0x20000000)) memset(data, 0, *size); return 1630; }
    if (is_str(type)) {
        n &= ~1u;
        if (n < 2 || ((uint16_t*)buf)[n / 2 - 1]) { ((uint16_t*)buf)[n / 2] = 0; n += 2; }
        if (type == REG_MULTI_SZ && (n < 4 || ((uint16_t*)buf)[n / 2 - 2])) { ((uint16_t*)buf)[n / 2] = 0; n += 2; }
    }
    if (ptype) *ptype = type;
    if (ansi && is_str(type)) {
        rval tv = { NULL, type, n, buf };
        uint32_t an;
        uint8_t* a = ansi_data(&tv, &an);
        free(buf);
        buf = a;
        n = an;
    }
    e = copy_out(buf, n, data, size);
    if (e && data && (flags & 0x20000000)) memset(data, 0, *size < n ? *size : n);
    free(buf);
    return e;
}
static void h_RegGetValueW(y0_ctx* c) {
    RET(c, get_value(c->rcx, (const uint16_t*)c->rdx, (const uint16_t*)c->r8, (uint32_t)c->r9, (uint32_t*)ARG(c, 4), (uint8_t*)ARG(c, 5), (uint32_t*)ARG(c, 6), 0));
}
static void h_RegGetValueA(y0_ctx* c) {
    uint16_t a[512], b[512];
    RET(c, get_value(c->rcx, aw((const char*)c->rdx, a, 512), aw((const char*)c->r8, b, 512), (uint32_t)c->r9, (uint32_t*)ARG(c, 4), (uint8_t*)ARG(c, 5), (uint32_t*)ARG(c, 6), 1));
}

static long delete_value(uint64_t h, const uint16_t* sub, const uint16_t* name) {
    pthread_mutex_lock(&rm);
    rkey* k;
    long e = get_key(h, &k);
    if (!e && sub && *sub) e = walk(k, sub, 0, &k, NULL);
    rval* v = e ? NULL : val_find(k, name);
    if (!e && !v) e = 2;
    if (!e) {
        free(v->name);
        free(v->data);
        int i = (int)(v - k->vals);
        memmove(k->vals + i, k->vals + i + 1, (size_t)(k->nval - i - 1) * sizeof *k->vals);
        k->nval--;
        reg_save();
    }
    pthread_mutex_unlock(&rm);
    return e;
}
static void h_RegDeleteValueW(y0_ctx* c) { RET(c, delete_value(c->rcx, NULL, (const uint16_t*)c->rdx)); }
static void h_RegDeleteValueA(y0_ctx* c) { uint16_t w[512]; RET(c, delete_value(c->rcx, NULL, aw((const char*)c->rdx, w, 512))); }
static void h_RegDeleteKeyValueW(y0_ctx* c) { RET(c, delete_value(c->rcx, (const uint16_t*)c->rdx, (const uint16_t*)c->r8)); }
static void h_RegDeleteKeyValueA(y0_ctx* c) { uint16_t a[512], b[512]; RET(c, delete_value(c->rcx, aw((const char*)c->rdx, a, 512), aw((const char*)c->r8, b, 512))); }

static int is_root(rkey* k) { for (int i = 0; i < 6; i++) if (roots[i] == k) return 1; return 0; }
static void drop(rkey* k) {
    key_unlink(k);
    key_kill(k);
    key_free(k);
}
static long delete_key(uint64_t h, const uint16_t* sub) {
    if (!sub) return 87;
    pthread_mutex_lock(&rm);
    rkey* k;
    long e = get_key(h, &k);
    if (!e) e = walk(k, sub, 0, &k, NULL);
    if (!e && (k->nsub || is_root(k))) e = 5;
    if (!e) { drop(k); reg_save(); }
    pthread_mutex_unlock(&rm);
    return e;
}
static void h_RegDeleteKeyW(y0_ctx* c) { RET(c, delete_key(c->rcx, (const uint16_t*)c->rdx)); }
static void h_RegDeleteKeyA(y0_ctx* c) { uint16_t w[512]; RET(c, delete_key(c->rcx, aw((const char*)c->rdx, w, 512))); }
static void h_RegDeleteKeyExW(y0_ctx* c) { RET(c, delete_key(c->rcx, (const uint16_t*)c->rdx)); }
static void h_RegDeleteKeyExA(y0_ctx* c) { uint16_t w[512]; RET(c, delete_key(c->rcx, aw((const char*)c->rdx, w, 512))); }
static long delete_tree(uint64_t h, const uint16_t* sub) {
    pthread_mutex_lock(&rm);
    rkey* k;
    long e = get_key(h, &k);
    if (!e && sub && *sub) e = walk(k, sub, 0, &k, NULL);
    if (!e) {
        if (sub && *sub && !is_root(k)) drop(k);
        else {
            while (k->nsub) drop(k->sub[0]);
            for (int i = 0; i < k->nval; i++) { free(k->vals[i].name); free(k->vals[i].data); }
            k->nval = 0;
        }
        reg_save();
    }
    pthread_mutex_unlock(&rm);
    return e;
}
static void h_RegDeleteTreeW(y0_ctx* c) { RET(c, delete_tree(c->rcx, (const uint16_t*)c->rdx)); }
static void h_RegDeleteTreeA(y0_ctx* c) { uint16_t w[512]; RET(c, delete_tree(c->rcx, aw((const char*)c->rdx, w, 512))); }

static long put_name(const uint16_t* name, void* out, uint32_t* cch, int ansi, int count_null) {
    if (!out || !cch) return 87;
    if (ansi) {
        char tmp[1024];
        int n = k32_w2a(name, (int)k32_wlen(name) + 1, tmp, sizeof tmp);
        if (n <= 0) { tmp[0] = 0; n = 1; }
        if ((uint32_t)n > *cch) { if (count_null) *cch = (uint32_t)n; return 234; }
        memcpy(out, tmp, (size_t)n);
        *cch = (uint32_t)n - 1;
    } else {
        uint32_t n = (uint32_t)k32_wlen(name) + 1;
        if (n > *cch) { if (count_null) *cch = n; return 234; }
        memcpy(out, name, n * 2);
        *cch = n - 1;
    }
    return 0;
}
static long enum_key(uint64_t h, uint32_t i, void* name, uint32_t* cch, uint64_t* ft, int ansi) {
    pthread_mutex_lock(&rm);
    rkey* k;
    long e = get_key(h, &k);
    if (!e && i >= (uint32_t)k->nsub) e = 259;
    if (!e) {
        e = put_name(k->sub[i]->name, name, cch, ansi, 0);
        if (!e && ft) *ft = k->sub[i]->mtime;
    }
    pthread_mutex_unlock(&rm);
    return e;
}
static void h_RegEnumKeyExW(y0_ctx* c) { RET(c, enum_key(c->rcx, (uint32_t)c->rdx, (void*)c->r8, (uint32_t*)c->r9, (uint64_t*)ARG(c, 7), 0)); }
static void h_RegEnumKeyExA(y0_ctx* c) { RET(c, enum_key(c->rcx, (uint32_t)c->rdx, (void*)c->r8, (uint32_t*)c->r9, (uint64_t*)ARG(c, 7), 1)); }
static void h_RegEnumKeyW(y0_ctx* c) { uint32_t n = (uint32_t)c->r9; RET(c, enum_key(c->rcx, (uint32_t)c->rdx, (void*)c->r8, &n, NULL, 0)); }
static void h_RegEnumKeyA(y0_ctx* c) { uint32_t n = (uint32_t)c->r9; RET(c, enum_key(c->rcx, (uint32_t)c->rdx, (void*)c->r8, &n, NULL, 1)); }

static long enum_value(uint64_t h, uint32_t i, void* name, uint32_t* cch, uint32_t* type, uint8_t* data, uint32_t* size, int ansi) {
    pthread_mutex_lock(&rm);
    rkey* k;
    long e = get_key(h, &k);
    if (!e && i >= (uint32_t)k->nval) e = 259;
    if (e) { pthread_mutex_unlock(&rm); return e; }
    rval* v = &k->vals[i];
    e = put_name(v->name, name, cch, ansi, 0);
    if (!e) {
        if (type) *type = v->type;
        if (ansi && is_str(v->type)) {
            uint32_t n;
            uint8_t* a = ansi_data(v, &n);
            e = copy_out(a, n, data, size);
            free(a);
        } else e = copy_out(v->data, v->size, data, size);
    }
    pthread_mutex_unlock(&rm);
    return e;
}
static void h_RegEnumValueW(y0_ctx* c) { RET(c, enum_value(c->rcx, (uint32_t)c->rdx, (void*)c->r8, (uint32_t*)c->r9, (uint32_t*)ARG(c, 5), (uint8_t*)ARG(c, 6), (uint32_t*)ARG(c, 7), 0)); }
static void h_RegEnumValueA(y0_ctx* c) { RET(c, enum_value(c->rcx, (uint32_t)c->rdx, (void*)c->r8, (uint32_t*)c->r9, (uint32_t*)ARG(c, 5), (uint8_t*)ARG(c, 6), (uint32_t*)ARG(c, 7), 1)); }

static void query_info(y0_ctx* c, int ansi) {
    pthread_mutex_lock(&rm);
    rkey* k;
    long e = get_key(c->rcx, &k);
    if (e) { pthread_mutex_unlock(&rm); RET(c, e); return; }
    if (c->rdx && c->r8) { if (ansi) *(char*)c->rdx = 0; else *(uint16_t*)c->rdx = 0; *(uint32_t*)c->r8 = 0; }
    uint32_t maxsub = 0, maxval = 0, maxdata = 0;
    for (int i = 0; i < k->nsub; i++) { uint32_t l = (uint32_t)k32_wlen(k->sub[i]->name); if (l > maxsub) maxsub = l; }
    for (int i = 0; i < k->nval; i++) {
        uint32_t l = (uint32_t)k32_wlen(k->vals[i].name);
        if (l > maxval) maxval = l;
        if (k->vals[i].size > maxdata) maxdata = k->vals[i].size;
    }
    uint32_t* p;
    if ((p = (uint32_t*)ARG(c, 4))) *p = (uint32_t)k->nsub;
    if ((p = (uint32_t*)ARG(c, 5))) *p = maxsub;
    if ((p = (uint32_t*)ARG(c, 6))) *p = 0;
    if ((p = (uint32_t*)ARG(c, 7))) *p = (uint32_t)k->nval;
    if ((p = (uint32_t*)ARG(c, 8))) *p = maxval;
    if ((p = (uint32_t*)ARG(c, 9))) *p = maxdata;
    if ((p = (uint32_t*)ARG(c, 10))) *p = 0x14;
    uint64_t* ft = (uint64_t*)ARG(c, 11);
    if (ft) *ft = k->mtime;
    pthread_mutex_unlock(&rm);
    RET(c, 0);
}
static void h_RegQueryInfoKeyW(y0_ctx* c) { query_info(c, 0); }
static void h_RegQueryInfoKeyA(y0_ctx* c) { query_info(c, 1); }

enum { CALG_MD5 = 0x8003, CALG_SHA1 = 0x8004, CALG_SHA_256 = 0x800c, CALG_SHA_384 = 0x800d, CALG_SHA_512 = 0x800e };
typedef struct {
    uint32_t alg, len;
    int done;
    union { CC_MD5_CTX md5; CC_SHA1_CTX sha1; CC_SHA256_CTX s256; CC_SHA512_CTX s512; } u;
    uint8_t out[64];
} chash;
static uint32_t hash_len(uint32_t a) {
    return a == CALG_MD5 ? 16 : a == CALG_SHA1 ? 20 : a == CALG_SHA_256 ? 32 : a == CALG_SHA_384 ? 48 : a == CALG_SHA_512 ? 64 : 0;
}
static void h_CryptAcquireContextW(y0_ctx* c) { static uint64_t next = 0x7f100000; if (!c->rcx) { SETERR(87); RET(c, 0); return; } *(uint64_t*)c->rcx = ++next; RET(c, 1); }
static void h_CryptAcquireContextA(y0_ctx* c) { h_CryptAcquireContextW(c); }
static void h_CryptReleaseContext(y0_ctx* c) { RET(c, c->rcx != 0); }
static void h_CryptContextAddRef(y0_ctx* c) { RET(c, 1); }
static void h_CryptGenRandom(y0_ctx* c) { if ((uint32_t)c->rdx) arc4random_buf((void*)c->r8, (uint32_t)c->rdx); RET(c, 1); }
static void h_SystemFunction036(y0_ctx* c) { if ((uint32_t)c->rdx) arc4random_buf((void*)c->rcx, (uint32_t)c->rdx); RET(c, 1); }
static void h_CryptCreateHash(y0_ctx* c) {
    uint32_t a = (uint32_t)c->rdx;
    if (!hash_len(a)) { SETERR(0x80090008u); RET(c, 0); return; }
    chash* h = calloc(1, sizeof *h);
    h->alg = a;
    h->len = hash_len(a);
    if (a == CALG_MD5) CC_MD5_Init(&h->u.md5);
    else if (a == CALG_SHA1) CC_SHA1_Init(&h->u.sha1);
    else if (a == CALG_SHA_256) CC_SHA256_Init(&h->u.s256);
    else if (a == CALG_SHA_384) CC_SHA384_Init(&h->u.s512);
    else CC_SHA512_Init(&h->u.s512);
    *(uint64_t*)ARG(c, 4) = (uint64_t)h;
    RET(c, 1);
}
static void h_CryptHashData(y0_ctx* c) {
    chash* h = (chash*)c->rcx;
    if (!h) { SETERR(87); RET(c, 0); return; }
    if (h->done) { SETERR(0x8009000bu); RET(c, 0); return; }
    const void* d = (const void*)c->rdx;
    uint32_t n = (uint32_t)c->r8;
    if (h->alg == CALG_MD5) CC_MD5_Update(&h->u.md5, d, n);
    else if (h->alg == CALG_SHA1) CC_SHA1_Update(&h->u.sha1, d, n);
    else if (h->alg == CALG_SHA_256) CC_SHA256_Update(&h->u.s256, d, n);
    else if (h->alg == CALG_SHA_384) CC_SHA384_Update(&h->u.s512, d, n);
    else CC_SHA512_Update(&h->u.s512, d, n);
    RET(c, 1);
}
static void h_CryptGetHashParam(y0_ctx* c) {
    chash* h = (chash*)c->rcx;
    uint32_t param = (uint32_t)c->rdx, *len = (uint32_t*)c->r9;
    uint8_t* out = (uint8_t*)c->r8;
    if (!h || !len) { SETERR(87); RET(c, 0); return; }
    uint32_t v4;
    const void* src;
    uint32_t n;
    if (param == 1) { v4 = h->alg; src = &v4; n = 4; }
    else if (param == 4) { v4 = h->len; src = &v4; n = 4; }
    else if (param == 2) {
        if (!h->done) {
            if (h->alg == CALG_MD5) CC_MD5_Final(h->out, &h->u.md5);
            else if (h->alg == CALG_SHA1) CC_SHA1_Final(h->out, &h->u.sha1);
            else if (h->alg == CALG_SHA_256) CC_SHA256_Final(h->out, &h->u.s256);
            else if (h->alg == CALG_SHA_384) CC_SHA384_Final(h->out, &h->u.s512);
            else CC_SHA512_Final(h->out, &h->u.s512);
            h->done = 1;
        }
        src = h->out;
        n = h->len;
    } else { SETERR(0x80090009u); RET(c, 0); return; }
    if (!out) { *len = n; RET(c, 1); return; }
    if (*len < n) { *len = n; SETERR(234); RET(c, 0); return; }
    memcpy(out, src, n);
    *len = n;
    RET(c, 1);
}
static void h_CryptDuplicateHash(y0_ctx* c) {
    chash* h = (chash*)c->rcx;
    if (!h) { SETERR(87); RET(c, 0); return; }
    chash* d = malloc(sizeof *d);
    *d = *h;
    *(uint64_t*)c->r9 = (uint64_t)d;
    RET(c, 1);
}
static void h_CryptDestroyHash(y0_ctx* c) { free((void*)c->rcx); RET(c, c->rcx != 0); }

static const uint8_t user_sid[28] = { 1, 5, 0, 0, 0, 0, 0, 5, 21, 0, 0, 0, 0x2a, 0x1d, 0x8f, 0x5e, 0x63, 0x30, 0x47, 0x12, 0x9b, 0x0c, 0xbb, 0x6d, 0xe9, 3, 0, 0 };
static const uint8_t medium_sid[12] = { 1, 1, 0, 0, 0, 0, 0, 16, 0, 0x20, 0, 0 };
static void h_OpenProcessToken(y0_ctx* c) {
    if (!c->r8) { SETERR(998); RET(c, 0); return; }
    *(uint64_t*)c->r8 = k32_handle_new(H_TOKEN);
    RET(c, 1);
}
static void h_GetTokenInformation(y0_ctx* c) {
    hobj* o = k32_hget_type(c->rcx, H_TOKEN);
    uint32_t cls = (uint32_t)c->rdx, cap = (uint32_t)c->r9;
    uint8_t* out = (uint8_t*)c->r8;
    uint32_t* ret = (uint32_t*)ARG(c, 4);
    if (!o) { SETERR(6); RET(c, 0); return; }
    uint8_t buf[64] = { 0 };
    uint32_t n;
    if (cls == 1 || cls == 25) {
        const uint8_t* sid = cls == 1 ? user_sid : medium_sid;
        uint32_t sl = cls == 1 ? sizeof user_sid : sizeof medium_sid;
        n = 16 + sl;
        if (cap >= n && out) {
            uint64_t p = (uint64_t)(out + 16);
            memcpy(out, &p, 8);
            uint32_t attr = cls == 25 ? 0x60 : 0;
            memcpy(out + 8, &attr, 4);
            memset(out + 12, 0, 4);
            memcpy(out + 16, sid, sl);
        }
    } else if (cls == 8 || (cls == 9 && o->flags)) {
        uint32_t v = cls == 8 ? (o->flags ? 2 : 1) : o->flags - 1;
        n = 4;
        if (cap >= n && out) memcpy(out, &v, 4);
    } else if (cls == 20 || cls == 18) {
        uint32_t v = cls == 20 ? 0 : 1;
        memcpy(buf, &v, 4);
        n = 4;
        if (cap >= n && out) memcpy(out, buf, 4);
    } else { SETERR(87); RET(c, 0); return; }
    if (ret) *ret = n;
    if (cap < n || !out) { SETERR(122); RET(c, 0); return; }
    RET(c, 1);
}

static void user_name(char* out, size_t cap) { if (k32_getenv("USERNAME", out, cap) < 0 || !*out) snprintf(out, cap, "Player"); }
static void h_GetUserNameA(y0_ctx* c) {
    char u[256];
    user_name(u, sizeof u);
    uint16_t w[256];
    k32_u2w(u, w, 256);
    char a[512];
    int n = k32_w2a(w, (int)k32_wlen(w) + 1, a, sizeof a);
    uint32_t* cap = (uint32_t*)c->rdx;
    if (!cap) { SETERR(998); RET(c, 0); return; }
    if ((uint32_t)n > *cap || !c->rcx) { *cap = (uint32_t)n; SETERR(122); RET(c, 0); return; }
    memcpy((void*)c->rcx, a, (size_t)n);
    *cap = (uint32_t)n;
    RET(c, 1);
}
static void h_GetUserNameW(y0_ctx* c) {
    char u[256];
    user_name(u, sizeof u);
    uint16_t w[256];
    uint32_t n = (uint32_t)k32_u2w(u, w, 256) + 1;
    uint32_t* cap = (uint32_t*)c->rdx;
    if (!cap) { SETERR(998); RET(c, 0); return; }
    if (n > *cap || !c->rcx) { *cap = n; SETERR(122); RET(c, 0); return; }
    memcpy((void*)c->rcx, w, n * 2);
    *cap = n;
    RET(c, 1);
}

static uint32_t sid_len(const uint8_t* s) { return 8 + 4u * s[1]; }
static void h_AllocateAndInitializeSid(y0_ctx* c) {
    const uint8_t* auth = (const uint8_t*)c->rcx;
    uint8_t n = (uint8_t)c->rdx;
    if (n > 8) { SETERR(87); RET(c, 0); return; }
    uint8_t* s = calloc(1, 8 + 4u * n);
    s[0] = 1;
    s[1] = n;
    memcpy(s + 2, auth, 6);
    for (int i = 0; i < n; i++) { uint32_t v = (uint32_t)ARG(c, 2 + i); memcpy(s + 8 + 4 * i, &v, 4); }
    *(uint64_t*)ARG(c, 10) = (uint64_t)s;
    RET(c, 1);
}
static void h_FreeSid(y0_ctx* c) { free((void*)c->rcx); RET(c, 0); }
static void h_IsValidSid(y0_ctx* c) { const uint8_t* s = (const uint8_t*)c->rcx; RET(c, s && s[0] == 1 && s[1] <= 15); }
static void h_GetLengthSid(y0_ctx* c) { RET(c, sid_len((const uint8_t*)c->rcx)); }
static void h_EqualSid(y0_ctx* c) {
    const uint8_t *a = (const uint8_t*)c->rcx, *b = (const uint8_t*)c->rdx;
    RET(c, sid_len(a) == sid_len(b) && !memcmp(a, b, sid_len(a)));
}
static void h_CopySid(y0_ctx* c) {
    const uint8_t* s = (const uint8_t*)c->r8;
    uint32_t n = sid_len(s);
    if ((uint32_t)c->rcx < n) { SETERR(122); RET(c, 0); return; }
    memcpy((void*)c->rdx, s, n);
    RET(c, 1);
}
static void h_GetSidSubAuthorityCount(y0_ctx* c) { RET(c, c->rcx + 1); }
static void h_GetSidSubAuthority(y0_ctx* c) { RET(c, c->rcx + 8 + 4 * (uint32_t)c->rdx); }
static void h_GetSidIdentifierAuthority(y0_ctx* c) { RET(c, c->rcx + 2); }
static void h_CheckTokenMembership(y0_ctx* c) {
    const uint8_t* s = (const uint8_t*)c->rdx;
    int member = s && sid_len(s) == sizeof user_sid && !memcmp(s, user_sid, sizeof user_sid);
    uint32_t users[2] = { 32, 545 };
    if (s && s[1] == 2 && s[7] == 5 && !memcmp(s + 8, users, 8)) member = 1;
    *(uint32_t*)c->r8 = (uint32_t)member;
    RET(c, 1);
}
static void sid_string(const uint8_t* s, char* out, size_t cap) {
    uint64_t auth = 0;
    for (int i = 0; i < 6; i++) auth = auth << 8 | s[2 + i];
    int o = snprintf(out, cap, "S-%u-%llu", s[0], (unsigned long long)auth);
    for (int i = 0; i < s[1]; i++) { uint32_t v; memcpy(&v, s + 8 + 4 * i, 4); o += snprintf(out + o, cap - (size_t)o, "-%u", v); }
}
static void h_ConvertSidToStringSidW(y0_ctx* c) {
    char s[256];
    sid_string((const uint8_t*)c->rcx, s, sizeof s);
    size_t n = strlen(s) + 1;
    uint16_t* w = k32_alloc(0, n * 2, 0);
    k32_u2w(s, w, n);
    *(uint64_t*)c->rdx = (uint64_t)w;
    RET(c, 1);
}
static void h_ConvertSidToStringSidA(y0_ctx* c) {
    char s[256];
    sid_string((const uint8_t*)c->rcx, s, sizeof s);
    size_t n = strlen(s) + 1;
    char* a = k32_alloc(0, n, 0);
    memcpy(a, s, n);
    *(uint64_t*)c->rdx = (uint64_t)a;
    RET(c, 1);
}
static void h_LookupPrivilegeValueW(y0_ctx* c) { uint32_t l[2] = { 20, 0 }; memcpy((void*)c->r8, l, 8); RET(c, 1); }
static void h_LookupPrivilegeValueA(y0_ctx* c) { h_LookupPrivilegeValueW(c); }
static void h_AdjustTokenPrivileges(y0_ctx* c) { SETERR(0); RET(c, 1); }
static __thread uint32_t imp_level;
static void h_OpenThreadToken(y0_ctx* c) {
    if (!imp_level) { SETERR(1008); RET(c, 0); return; }
    uint64_t h = k32_handle_new(H_TOKEN);
    k32_hget_type(h, H_TOKEN)->flags = imp_level;
    *(uint64_t*)c->r9 = h;
    RET(c, 1);
}
static void h_DuplicateToken(y0_ctx* c) {
    if (!k32_hget_type(c->rcx, H_TOKEN)) { SETERR(6); RET(c, 0); return; }
    uint64_t h = k32_handle_new(H_TOKEN);
    k32_hget_type(h, H_TOKEN)->flags = (uint32_t)c->rdx + 1;
    *(uint64_t*)c->r8 = h;
    RET(c, 1);
}
static void h_ImpersonateLoggedOnUser(y0_ctx* c) {
    hobj* o = k32_hget_type(c->rcx, H_TOKEN);
    if (!o) { SETERR(6); RET(c, 0); return; }
    imp_level = o->flags ? o->flags : 3;
    RET(c, 1);
}
static void h_RevertToSelf(y0_ctx* c) { imp_level = 0; RET(c, 1); }
static void h_MapGenericMask(y0_ctx* c) {
    uint32_t* m = (uint32_t*)c->rcx;
    const uint32_t* g = (const uint32_t*)c->rdx;
    for (int i = 0; i < 4; i++) if (*m & (0x80000000u >> i)) *m |= g[i];
    *m &= 0x0fffffffu;
    RET(c, 0);
}

typedef struct { uint8_t rev, sbz1; uint16_t size, count, sbz2; } acl_t;
static uint8_t* ace_at(acl_t* a, uint32_t i) {
    uint8_t* p = (uint8_t*)(a + 1);
    while (i--) p += *(uint16_t*)(p + 2);
    return p;
}
static uint32_t acl_used(acl_t* a) { return (uint32_t)(ace_at(a, a->count) - (uint8_t*)a); }
static void h_InitializeAcl(y0_ctx* c) {
    acl_t* a = (acl_t*)c->rcx;
    if ((uint32_t)c->rdx < sizeof *a) { SETERR(122); RET(c, 0); return; }
    memset(a, 0, sizeof *a);
    a->rev = (uint8_t)c->r8;
    a->size = (uint16_t)c->rdx;
    RET(c, 1);
}
static void h_IsValidAcl(y0_ctx* c) { acl_t* a = (acl_t*)c->rcx; RET(c, a && a->rev >= 2 && a->rev <= 4 && a->size >= 8); }
static int acl_insert(acl_t* a, uint32_t at, const uint8_t* list, uint32_t len) {
    uint32_t used = acl_used(a), n = 0;
    if (used + len > a->size) { SETERR(1344); return 0; }
    for (uint32_t o = 0; o < len; o += *(uint16_t*)(list + o + 2)) n++;
    if (at > a->count) at = a->count;
    uint8_t* p = ace_at(a, at);
    memmove(p + len, p, (size_t)((uint8_t*)a + used - p));
    memcpy(p, list, len);
    a->count += (uint16_t)n;
    return 1;
}
static int add_ace(acl_t* a, uint8_t type, uint8_t flags, uint32_t mask, const uint8_t* sid) {
    uint8_t e[80];
    uint16_t n = (uint16_t)(8 + sid_len(sid));
    e[0] = type;
    e[1] = flags;
    memcpy(e + 2, &n, 2);
    memcpy(e + 4, &mask, 4);
    memcpy(e + 8, sid, sid_len(sid));
    return acl_insert(a, 0xffffffffu, e, n);
}
static void h_AddAccessAllowedAce(y0_ctx* c) { RET(c, add_ace((acl_t*)c->rcx, 0, 0, (uint32_t)c->r8, (const uint8_t*)c->r9)); }
static void h_AddAccessDeniedAce(y0_ctx* c) { RET(c, add_ace((acl_t*)c->rcx, 1, 0, (uint32_t)c->r8, (const uint8_t*)c->r9)); }
static void h_AddAccessAllowedAceEx(y0_ctx* c) { RET(c, add_ace((acl_t*)c->rcx, 0, (uint8_t)c->r8, (uint32_t)c->r9, (const uint8_t*)ARG(c, 4))); }
static void h_AddAccessDeniedAceEx(y0_ctx* c) { RET(c, add_ace((acl_t*)c->rcx, 1, (uint8_t)c->r8, (uint32_t)c->r9, (const uint8_t*)ARG(c, 4))); }
static void h_AddAce(y0_ctx* c) { RET(c, acl_insert((acl_t*)c->rcx, (uint32_t)c->r8, (const uint8_t*)c->r9, (uint32_t)ARG(c, 4))); }
static void h_GetAce(y0_ctx* c) {
    acl_t* a = (acl_t*)c->rcx;
    if ((uint32_t)c->rdx >= a->count) { SETERR(87); RET(c, 0); return; }
    *(uint64_t*)c->r8 = (uint64_t)ace_at(a, (uint32_t)c->rdx);
    RET(c, 1);
}
static void h_DeleteAce(y0_ctx* c) {
    acl_t* a = (acl_t*)c->rcx;
    uint32_t i = (uint32_t)c->rdx;
    if (i >= a->count) { SETERR(87); RET(c, 0); return; }
    uint8_t* p = ace_at(a, i);
    uint16_t n = *(uint16_t*)(p + 2);
    memmove(p, p + n, (size_t)((uint8_t*)a + acl_used(a) - p - n));
    a->count--;
    RET(c, 1);
}
static void h_GetAclInformation(y0_ctx* c) {
    acl_t* a = (acl_t*)c->rcx;
    uint32_t* o = (uint32_t*)c->rdx;
    if (c->r9 == 1 && (uint32_t)c->r8 >= 4) o[0] = a->rev;
    else if (c->r9 == 2 && (uint32_t)c->r8 >= 12) { o[0] = a->count; o[1] = acl_used(a); o[2] = a->size - o[1]; }
    else { SETERR(87); RET(c, 0); return; }
    RET(c, 1);
}

static uint8_t* sd_get(uint8_t* sd, int i) {
    if (*(uint16_t*)(sd + 2) & 0x8000) { uint32_t off; memcpy(&off, sd + 4 + 4 * i, 4); return off ? sd + off : NULL; }
    return *(uint8_t**)(sd + 8 + 8 * i);
}
static void h_InitializeSecurityDescriptor(y0_ctx* c) { memset((void*)c->rcx, 0, 40); *(uint8_t*)c->rcx = (uint8_t)c->rdx; RET(c, 1); }
static void sd_set(y0_ctx* c, int i, uint16_t bit, uint16_t defbit, int present, uint64_t v, int def) {
    uint8_t* sd = (uint8_t*)c->rcx;
    uint16_t* ctl = (uint16_t*)(sd + 2);
    *ctl &= (uint16_t)~(bit | defbit);
    if (present) *ctl |= bit;
    if (def) *ctl |= defbit;
    *(uint64_t*)(sd + 8 + 8 * i) = present ? v : 0;
    RET(c, 1);
}
static void h_SetSecurityDescriptorDacl(y0_ctx* c) { sd_set(c, 3, 4, 8, c->rdx != 0, c->r8, c->rdx && c->r9); }
static void h_SetSecurityDescriptorSacl(y0_ctx* c) { sd_set(c, 2, 0x10, 0x20, c->rdx != 0, c->r8, c->rdx && c->r9); }
static void h_SetSecurityDescriptorOwner(y0_ctx* c) { sd_set(c, 0, 0, 1, 1, c->rdx, c->r8 != 0); }
static void h_SetSecurityDescriptorGroup(y0_ctx* c) { sd_set(c, 1, 0, 2, 1, c->rdx, c->r8 != 0); }
static void get_acl_part(y0_ctx* c, int i, uint16_t bit, uint16_t defbit) {
    uint8_t* sd = (uint8_t*)c->rcx;
    uint16_t ctl = *(uint16_t*)(sd + 2);
    *(uint32_t*)c->rdx = (ctl & bit) != 0;
    if (ctl & bit) { *(uint64_t*)c->r8 = (uint64_t)sd_get(sd, i); *(uint32_t*)c->r9 = (ctl & defbit) != 0; }
    RET(c, 1);
}
static void h_GetSecurityDescriptorDacl(y0_ctx* c) { get_acl_part(c, 3, 4, 8); }
static void h_GetSecurityDescriptorSacl(y0_ctx* c) { get_acl_part(c, 2, 0x10, 0x20); }
static void get_sid_part(y0_ctx* c, int i, uint16_t defbit) {
    uint8_t* sd = (uint8_t*)c->rcx;
    *(uint64_t*)c->rdx = (uint64_t)sd_get(sd, i);
    *(uint32_t*)c->r8 = (*(uint16_t*)(sd + 2) & defbit) != 0;
    RET(c, 1);
}
static void h_GetSecurityDescriptorOwner(y0_ctx* c) { get_sid_part(c, 0, 1); }
static void h_GetSecurityDescriptorGroup(y0_ctx* c) { get_sid_part(c, 1, 2); }
static void h_IsValidSecurityDescriptor(y0_ctx* c) { RET(c, c->rcx && *(uint8_t*)c->rcx == 1); }
static void h_GetSecurityDescriptorLength(y0_ctx* c) {
    uint8_t* sd = (uint8_t*)c->rcx;
    uint32_t n = (*(uint16_t*)(sd + 2) & 0x8000) ? 20 : 40;
    for (int i = 0; i < 4; i++) {
        uint8_t* p = sd_get(sd, i);
        if (p) n += i < 2 ? sid_len(p) : ((acl_t*)p)->size;
    }
    RET(c, n);
}
static void h_GetSecurityDescriptorControl(y0_ctx* c) {
    *(uint16_t*)c->rdx = *(uint16_t*)(c->rcx + 2);
    *(uint32_t*)c->r8 = *(uint8_t*)c->rcx;
    RET(c, 1);
}

static void h_BuildTrusteeWithSidW(y0_ctx* c) {
    uint8_t* t = (uint8_t*)c->rcx;
    memset(t, 0, 32);
    *(uint64_t*)(t + 24) = c->rdx;
    RET(c, 0);
}
static const uint8_t everyone_sid[12] = { 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0 };
static int sid_eq(const uint8_t* a, const uint8_t* b) { return a[1] == b[1] && !memcmp(a, b, sid_len(a)); }
static void h_SetEntriesInAclW(y0_ctx* c) {
    uint32_t n = (uint32_t)c->rcx;
    uint8_t* ea = (uint8_t*)c->rdx;
    acl_t* old = (acl_t*)c->r8;
    if (!n && !old) { *(uint64_t*)c->r9 = 0; RET(c, 0); return; }
    for (uint32_t i = 0; i < n; i++) if (*(uint32_t*)(ea + 48 * i + 28) != 0) { RET(c, 1332); return; }
    uint32_t cap = (old ? old->size : 8) + 80 * n;
    acl_t* a = k32_alloc(0x100000ull, cap, 1);
    a->rev = 2;
    a->size = (uint16_t)cap;
    for (uint32_t i = 0; i < n; i++) {
        uint8_t* e = ea + 48 * i;
        if (*(uint32_t*)(e + 4) == 3) add_ace(a, 1, (uint8_t)*(uint32_t*)(e + 8), *(uint32_t*)e, *(uint8_t**)(e + 40));
    }
    for (uint32_t k = 0; old && k < old->count; k++) {
        uint8_t* p = ace_at(old, k);
        int drop = 0;
        for (uint32_t i = 0; i < n && !drop; i++) {
            uint8_t* e = ea + 48 * i;
            uint32_t mode = *(uint32_t*)(e + 4);
            drop = p[0] == 0 && (mode == 2 || mode == 4) && sid_eq(p + 8, *(uint8_t**)(e + 40));
        }
        if (!drop) acl_insert(a, 0xffffffffu, p, *(uint16_t*)(p + 2));
    }
    for (uint32_t i = 0; i < n; i++) {
        uint8_t* e = ea + 48 * i;
        uint32_t mode = *(uint32_t*)(e + 4), fl = *(uint32_t*)(e + 8);
        if (mode != 1 && mode != 2) continue;
        const uint8_t* sid = *(uint8_t**)(e + 40);
        int merged = 0;
        for (uint32_t k = 0; mode == 1 && k < a->count && !merged; k++) {
            uint8_t* p = ace_at(a, k);
            if (p[0] == 0 && p[1] == (uint8_t)fl && sid_eq(p + 8, sid)) { *(uint32_t*)(p + 4) |= *(uint32_t*)e; merged = 1; }
        }
        if (!merged) add_ace(a, 0, (uint8_t)fl, *(uint32_t*)e, sid);
    }
    a->size = (uint16_t)(old ? old->size + (int)acl_used(a) - (int)acl_used(old) : acl_used(a));
    *(uint64_t*)c->r9 = (uint64_t)a;
    RET(c, 0);
}
static void h_GetEffectiveRightsFromAclW(y0_ctx* c) {
    acl_t* a = (acl_t*)c->rcx;
    const uint8_t* sid = *(uint8_t**)(c->rdx + 24);
    uint32_t allow = 0, deny = 0;
    for (uint32_t k = 0; a && k < a->count; k++) {
        uint8_t* p = ace_at(a, k);
        if (p[1] & 8 || !(sid_eq(p + 8, sid) || sid_eq(p + 8, everyone_sid))) continue;
        uint32_t m = *(uint32_t*)(p + 4) & 0x0fffffffu;
        if (p[0] == 1) deny |= m & ~allow;
        else if (p[0] == 0) allow |= m & ~deny;
    }
    *(uint32_t*)c->r8 = allow;
    RET(c, 0);
}

static void h_LookupAccountSidW(y0_ctx* c) {
    static const struct { const char* sid; const char* name; const char* dom; uint32_t use; } known[] = {
        { "\1\1\0\0\0\0\0\1\0\0\0\0", "Everyone", "", 5 },
        { "\1\2\0\0\0\0\0\5\40\0\0\0\41\2\0\0", "Users", "BUILTIN", 4 },
        { "\1\2\0\0\0\0\0\5\40\0\0\0\40\2\0\0", "Administrators", "BUILTIN", 4 },
        { "\1\1\0\0\0\0\0\5\22\0\0\0", "SYSTEM", "NT AUTHORITY", 5 },
        { "\1\1\0\0\0\0\0\5\13\0\0\0", "Authenticated Users", "NT AUTHORITY", 5 },
    };
    const uint8_t* sid = (const uint8_t*)c->rdx;
    char name[256], dom[256];
    uint32_t use = 0;
    for (size_t i = 0; i < sizeof known / sizeof known[0] && !use; i++)
        if (sid_eq((const uint8_t*)known[i].sid, sid)) { snprintf(name, sizeof name, "%s", known[i].name); snprintf(dom, sizeof dom, "%s", known[i].dom); use = known[i].use; }
    if (!use && sid_eq(user_sid, sid)) {
        user_name(name, sizeof name);
        if (k32_getenv("COMPUTERNAME", dom, sizeof dom) < 0 || !*dom) snprintf(dom, sizeof dom, "PC");
        use = 1;
    }
    if (!use) { SETERR(1332); RET(c, 0); return; }
    uint16_t wn[256], wd[256];
    uint32_t nn = (uint32_t)k32_u2w(name, wn, 256), dn = (uint32_t)k32_u2w(dom, wd, 256);
    uint32_t *cn = (uint32_t*)c->r9, *cd = (uint32_t*)ARG(c, 5);
    if (*cn <= nn || *cd <= dn) { *cn = nn + 1; *cd = dn + 1; SETERR(122); RET(c, 0); return; }
    memcpy((void*)c->r8, wn, (nn + 1) * 2);
    memcpy((void*)ARG(c, 4), wd, (dn + 1) * 2);
    *cn = nn;
    *cd = dn;
    *(uint32_t*)ARG(c, 6) = use;
    RET(c, 1);
}

static int named_exists(uint64_t wname) {
    W2U(wname, u);
    char host[1024];
    struct stat st;
    return k32_to_host(u, host) >= 0 && stat(host, &st) == 0;
}
static void h_GetNamedSecurityInfoW(y0_ctx* c) {
    if (!named_exists(c->rcx)) { RET(c, 2); return; }
    uint32_t info = (uint32_t)c->r8, ul = sizeof user_sid;
    uint32_t total = 20 + 2 * ul + 8 + 8 + ul;
    uint8_t* sd = k32_alloc(0x100000ull, total, 1);
    sd[0] = 1;
    uint16_t ctl = 0x8004;
    memcpy(sd + 2, &ctl, 2);
    uint32_t off = 20;
    memcpy(sd + 4, &off, 4);
    memcpy(sd + off, user_sid, ul);
    off += ul;
    memcpy(sd + 8, &off, 4);
    memcpy(sd + off, user_sid, ul);
    off += ul;
    memcpy(sd + 16, &off, 4);
    acl_t* a = (acl_t*)(sd + off);
    a->rev = 2;
    a->size = (uint16_t)(8 + 8 + ul);
    add_ace(a, 0, 0, 0x1f01ff, user_sid);
    if (c->r9) *(uint64_t*)c->r9 = (info & 1) ? (uint64_t)sd_get(sd, 0) : 0;
    if (ARG(c, 4)) *(uint64_t*)ARG(c, 4) = (info & 2) ? (uint64_t)sd_get(sd, 1) : 0;
    if (ARG(c, 5)) *(uint64_t*)ARG(c, 5) = (info & 4) ? (uint64_t)a : 0;
    if (ARG(c, 6)) *(uint64_t*)ARG(c, 6) = 0;
    if (ARG(c, 7)) *(uint64_t*)ARG(c, 7) = (uint64_t)sd;
    else k32_free(sd);
    RET(c, 0);
}
static void h_SetNamedSecurityInfoW(y0_ctx* c) { RET(c, named_exists(c->rcx) ? 0 : 2); }
static void h_RegisterEventSourceW(y0_ctx* c) { RET(c, 0x7f200001); }
static void h_RegisterEventSourceA(y0_ctx* c) { RET(c, 0x7f200001); }
static void h_DeregisterEventSource(y0_ctx* c) { RET(c, 1); }
static void h_ReportEventW(y0_ctx* c) { RET(c, 1); }
static void h_ReportEventA(y0_ctx* c) { RET(c, 1); }
static void h_EventRegister(y0_ctx* c) { if (ARG(c, 3)) *(uint64_t*)ARG(c, 3) = 0x7f300001; RET(c, 0); }
static void h_EventUnregister(y0_ctx* c) { RET(c, 0); }
static void h_EventSetInformation(y0_ctx* c) { RET(c, 0); }
static void h_EventWrite(y0_ctx* c) { RET(c, 0); }
static void h_EventWriteTransfer(y0_ctx* c) { RET(c, 0); }
static void h_EventWriteString(y0_ctx* c) { RET(c, 0); }
static void h_EventEnabled(y0_ctx* c) { RET(c, 0); }
static void h_EventProviderEnabled(y0_ctx* c) { RET(c, 0); }
static void h_OpenSCManagerW(y0_ctx* c) { SETERR(5); RET(c, 0); }
static void h_OpenSCManagerA(y0_ctx* c) { SETERR(5); RET(c, 0); }
static void h_CredReadW(y0_ctx* c) { SETERR(1168); RET(c, 0); }
static void h_CredFree(y0_ctx* c) { }

y0_hostfn y0_host_impl(const char* dll, const char* name);
static void h_ConvertStringSecurityDescriptorToSecurityDescriptorW(y0_ctx* c) {
    if (!c->r8) { RET(c, 0); return; }
    y0_ctx t = *c;
    t.rcx = 0x40;
    t.rdx = 20;
    y0_host_impl("kernel32", "LocalAlloc")(&t);
    uint8_t* sd = (uint8_t*)t.rax;
    if (!sd) { RET(c, 0); return; }
    sd[0] = 1;
    *(uint16_t*)(sd + 2) = 0x8000;
    *(uint64_t*)c->r8 = (uint64_t)sd;
    if (c->r9) *(uint32_t*)c->r9 = 20;
    RET(c, 1);
}
static void h_BuildExplicitAccessWithNameW(y0_ctx* c) {
    uint8_t* e = (uint8_t*)c->rcx;
    if (!e) return;
    memset(e, 0, 48);
    *(uint32_t*)e = (uint32_t)c->r8;
    *(uint32_t*)(e + 4) = (uint32_t)c->r9;
    *(uint32_t*)(e + 8) = (uint32_t)ARG(c, 4);
    *(uint32_t*)(e + 28) = 1;
    *(uint64_t*)(e + 40) = c->rdx;
}
static void h_BuildExplicitAccessWithNameA(y0_ctx* c) { h_BuildExplicitAccessWithNameW(c); }
static void h_BuildSecurityDescriptorW(y0_ctx* c) {
    uint64_t* out = (uint64_t*)ARG(c, 8);
    uint32_t* sz = (uint32_t*)ARG(c, 7);
    if (!out) { RET(c, 87); return; }
    y0_ctx t = *c;
    t.rcx = 0x40;
    t.rdx = 20;
    y0_host_impl("kernel32", "LocalAlloc")(&t);
    uint8_t* sd = (uint8_t*)t.rax;
    if (!sd) { RET(c, 8); return; }
    sd[0] = 1;
    *(uint16_t*)(sd + 2) = 0x8000;
    *out = (uint64_t)sd;
    if (sz) *sz = 20;
    RET(c, 0);
}
static void h_BuildSecurityDescriptorA(y0_ctx* c) { h_BuildSecurityDescriptorW(c); }
static void h_ConvertStringSecurityDescriptorToSecurityDescriptorA(y0_ctx* c) { h_ConvertStringSecurityDescriptorToSecurityDescriptorW(c); }
#define X(n) { "advapi32", #n, h_##n },
const y0_export y0_advapi_exports[] = {
    X(ConvertStringSecurityDescriptorToSecurityDescriptorW) X(ConvertStringSecurityDescriptorToSecurityDescriptorA)
    X(BuildExplicitAccessWithNameW) X(BuildExplicitAccessWithNameA) X(BuildSecurityDescriptorW) X(BuildSecurityDescriptorA)
    X(RegOpenKeyExW) X(RegOpenKeyExA) X(RegOpenKeyW) X(RegOpenKeyA) X(RegCreateKeyExW) X(RegCreateKeyExA) X(RegCreateKeyW) X(RegCreateKeyA)
    X(RegOpenCurrentUser) X(RegCloseKey) X(RegFlushKey) X(RegNotifyChangeKeyValue) X(RegDisablePredefinedCache) X(RegSetValueExW)
    X(RegSetValueExA) X(RegSetKeyValueW) X(RegSetKeyValueA) X(RegSetValueW) X(RegSetValueA) X(RegQueryValueExW) X(RegQueryValueExA)
    X(RegQueryValueW) X(RegQueryValueA) X(RegGetValueW) X(RegGetValueA) X(RegDeleteValueW) X(RegDeleteValueA) X(RegDeleteKeyValueW)
    X(RegDeleteKeyValueA) X(RegDeleteKeyW) X(RegDeleteKeyA) X(RegDeleteKeyExW) X(RegDeleteKeyExA) X(RegDeleteTreeW) X(RegDeleteTreeA)
    X(RegEnumKeyExW) X(RegEnumKeyExA) X(RegEnumKeyW) X(RegEnumKeyA) X(RegEnumValueW) X(RegEnumValueA) X(RegQueryInfoKeyW)
    X(RegQueryInfoKeyA) X(CryptAcquireContextW) X(CryptAcquireContextA) X(CryptReleaseContext) X(CryptContextAddRef) X(CryptGenRandom)
    X(SystemFunction036) X(CryptCreateHash) X(CryptHashData) X(CryptGetHashParam) X(CryptDuplicateHash) X(CryptDestroyHash)
    X(OpenProcessToken) X(OpenThreadToken) X(GetTokenInformation) X(GetUserNameA) X(GetUserNameW) X(AllocateAndInitializeSid)
    X(FreeSid) X(IsValidSid) X(GetLengthSid) X(EqualSid) X(CopySid) X(GetSidSubAuthorityCount) X(GetSidSubAuthority)
    X(GetSidIdentifierAuthority) X(CheckTokenMembership) X(ConvertSidToStringSidW) X(ConvertSidToStringSidA) X(LookupPrivilegeValueW)
    X(LookupPrivilegeValueA) X(AdjustTokenPrivileges) X(InitializeSecurityDescriptor) X(SetSecurityDescriptorDacl) X(InitializeAcl)
    X(DuplicateToken) X(ImpersonateLoggedOnUser) X(RevertToSelf) X(MapGenericMask) X(IsValidAcl) X(AddAccessAllowedAce)
    X(AddAccessDeniedAce) X(AddAccessAllowedAceEx) X(AddAccessDeniedAceEx) X(AddAce) X(GetAce) X(DeleteAce) X(GetAclInformation)
    X(SetSecurityDescriptorSacl) X(SetSecurityDescriptorOwner) X(SetSecurityDescriptorGroup) X(GetSecurityDescriptorDacl)
    X(GetSecurityDescriptorSacl) X(GetSecurityDescriptorOwner) X(GetSecurityDescriptorGroup) X(IsValidSecurityDescriptor)
    X(GetSecurityDescriptorLength) X(GetSecurityDescriptorControl) X(BuildTrusteeWithSidW) X(SetEntriesInAclW)
    X(GetEffectiveRightsFromAclW) X(LookupAccountSidW) X(GetNamedSecurityInfoW) X(SetNamedSecurityInfoW)
    X(RegisterEventSourceW) X(RegisterEventSourceA) X(DeregisterEventSource) X(ReportEventW) X(ReportEventA) X(EventRegister)
    X(EventUnregister) X(EventSetInformation) X(EventWrite) X(EventWriteTransfer) X(EventWriteString) X(EventEnabled)
    X(EventProviderEnabled) X(OpenSCManagerW) X(OpenSCManagerA) X(CredReadW) X(CredFree)
};
const size_t y0_advapi_nexports = sizeof y0_advapi_exports / sizeof y0_advapi_exports[0];
