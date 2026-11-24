#include "k32.h"
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <float.h>
#include <limits.h>
#include <stdarg.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <wctype.h>
#include <malloc/malloc.h>

int k32_getenv(const char* name, char* out, size_t cap);
void y0_dll_process_detach(void);
void y0_unwind_ex(y0_ctx* c);
_Noreturn void y0_resume_at(y0_ctx* c, uint64_t target);

typedef uint16_t wch;
#define RETD(c, v) do { (c)->xmm[0].g[0] = (double)(v); } while (0)
#define RETF(c, v) do { (c)->xmm[0].f[0] = (float)(v); } while (0)
#define XD(c, i) ((c)->xmm[i].g[0])
#define XF(c, i) ((c)->xmm[i].f[0])

static __thread int t_errno, t_doserrno;
static int win_errno(int e) {
    switch (e) {
    case EAGAIN: return 11;
    case EDEADLK: return 36;
    case ENAMETOOLONG: return 38;
    case ENOLCK: return 39;
    case ENOSYS: return 40;
    case ENOTEMPTY: return 41;
    case EILSEQ: return 42;
    default: return e <= 34 ? e : 5;
    }
}
static void seterr(int host) { t_errno = win_errno(host); }
static void h__errno(y0_ctx* c) { RET(c, &t_errno); }
static void h___doserrno(y0_ctx* c) { RET(c, &t_doserrno); }
static void h__get_errno(y0_ctx* c) { if (c->rcx) *(int*)c->rcx = t_errno; RET(c, 0); }
static void h__set_errno(y0_ctx* c) { t_errno = (int)c->rcx; RET(c, 0); }
static const char* const errstr[] = { "No error", "Operation not permitted", "No such file or directory", "No such process",
    "Interrupted function call", "Input/output error", "No such device or address", "Arg list too long", "Exec format error",
    "Bad file descriptor", "No child processes", "Resource temporarily unavailable", "Not enough space", "Permission denied",
    "Bad address", "Unknown error", "Resource device", "File exists", "Improper link", "No such device", "Not a directory",
    "Is a directory", "Invalid argument", "Too many open files in system", "Too many open files",
    "Inappropriate I/O control operation", "Unknown error", "File too large", "No space left on device", "Invalid seek",
    "Read-only file system", "Too many links", "Broken pipe", "Domain error", "Result too large", "Unknown error",
    "Resource deadlock avoided", "Unknown error", "Filename too long", "No locks available", "Function not implemented",
    "Directory not empty", "Illegal byte sequence" };
static const char* err_text(int e) { return e >= 0 && e < (int)(sizeof errstr / sizeof *errstr) ? errstr[e] : "Unknown error"; }
static void h_strerror(y0_ctx* c) { RET(c, err_text((int)c->rcx)); }
static void h_strerror_s(y0_ctx* c) {
    if (!c->rcx || !c->rdx) { RET(c, 22); return; }
    snprintf((char*)c->rcx, (size_t)c->rdx, "%s", err_text((int)c->r8));
    RET(c, 0);
}
static void h__wcserror(y0_ctx* c) {
    static __thread wch w[64];
    k32_a2w(err_text((int)c->rcx), -1, w, 64);
    RET(c, w);
}

static int argc_v;
static char** argv_v;
static wch** wargv_v;
static char* acmdln;
static wch* wcmdln;
static void build_argv(void) {
    if (argv_v) return;
    const char* s = k32_cmdline();
    acmdln = strdup(s);
    int n = (int)strlen(s) + 1;
    wcmdln = calloc((size_t)n, 2);
    k32_a2w(s, -1, wcmdln, n);
    argv_v = calloc((size_t)n + 1, sizeof *argv_v);
    char* buf = malloc((size_t)n + 1);
    char* o = buf;
    const char* p = s;
    for (;;) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        argv_v[argc_v++] = o;
        int q = 0;
        if (argc_v == 1) {
            if (*p == '"') { p++; while (*p && *p != '"') *o++ = *p++; if (*p) p++; }
            else while (*p && *p != ' ' && *p != '\t') *o++ = *p++;
            *o++ = 0;
            continue;
        }
        while (*p && (q || (*p != ' ' && *p != '\t'))) {
            int bs = 0;
            while (*p == '\\') { bs++; p++; }
            if (*p == '"') {
                for (int i = 0; i < bs / 2; i++) *o++ = '\\';
                if (bs & 1) *o++ = *p++;
                else if (q && p[1] == '"') { *o++ = '"'; p += 2; }
                else { q = !q; p++; }
            } else for (int i = 0; i < bs; i++) *o++ = '\\';
            if (*p && *p != '"' && (q || (*p != ' ' && *p != '\t'))) *o++ = *p++;
        }
        *o++ = 0;
    }
    wargv_v = calloc((size_t)argc_v + 1, sizeof *wargv_v);
    for (int i = 0; i < argc_v; i++) {
        int l = (int)strlen(argv_v[i]) + 1;
        wargv_v[i] = calloc((size_t)l, 2);
        k32_a2w(argv_v[i], -1, wargv_v[i], l);
    }
}
static char** environ_v;
static wch** wenviron_v;
static pthread_mutex_t envlk = PTHREAD_MUTEX_INITIALIZER;
static void build_env(void) {
    if (environ_v) return;
    char* b = k32_env_strings();
    int n = 0;
    for (char* p = b; *p; p += strlen(p) + 1) n++;
    environ_v = calloc((size_t)n + 1, sizeof *environ_v);
    wenviron_v = calloc((size_t)n + 1, sizeof *wenviron_v);
    int i = 0;
    for (char* p = b; *p; p += strlen(p) + 1, i++) {
        environ_v[i] = strdup(p);
        int l = (int)strlen(p) + 1;
        wenviron_v[i] = calloc((size_t)l, 2);
        k32_a2w(p, -1, wenviron_v[i], l);
    }
    free(b);
}
static int env_find(const char* name, size_t l) {
    for (int i = 0; environ_v[i]; i++) if (!strncasecmp(environ_v[i], name, l) && environ_v[i][l] == '=') return i;
    return -1;
}
static const char* env_get(const char* name) {
    pthread_mutex_lock(&envlk);
    build_env();
    int i = env_find(name, strlen(name));
    const char* r = i >= 0 ? strchr(environ_v[i], '=') + 1 : NULL;
    pthread_mutex_unlock(&envlk);
    return r;
}
static int env_put(const char* s) {
    const char* eq = strchr(s, '=');
    if (!eq || eq == s) return -1;
    pthread_mutex_lock(&envlk);
    build_env();
    size_t l = (size_t)(eq - s);
    int i = env_find(s, l), n = 0;
    while (environ_v[n]) n++;
    char name[512];
    snprintf(name, sizeof name, "%.*s", (int)l, s);
    if (!eq[1]) {
        if (i >= 0) { environ_v[i] = environ_v[n - 1]; wenviron_v[i] = wenviron_v[n - 1]; environ_v[n - 1] = NULL; wenviron_v[n - 1] = NULL; }
        k32_setenv(name, NULL);
    } else {
        char* d = strdup(s);
        int wl = (int)strlen(d) + 1;
        wch* w = calloc((size_t)wl, 2);
        k32_a2w(d, -1, w, wl);
        if (i >= 0) { environ_v[i] = d; wenviron_v[i] = w; }
        else {
            environ_v = realloc(environ_v, sizeof *environ_v * (size_t)(n + 2));
            wenviron_v = realloc(wenviron_v, sizeof *wenviron_v * (size_t)(n + 2));
            environ_v[n] = d; wenviron_v[n] = w; environ_v[n + 1] = NULL; wenviron_v[n + 1] = NULL;
        }
        k32_setenv(name, eq + 1);
    }
    pthread_mutex_unlock(&envlk);
    return 0;
}

static void w2n(const wch* w, char* out, int cap) { if (!w) { out[0] = 0; return; } int r = k32_w2a(w, -1, out, cap); if (r <= 0) out[cap - 1] = 0; }
static void h___p___argc(y0_ctx* c) { build_argv(); RET(c, &argc_v); }
static void h___p___argv(y0_ctx* c) { build_argv(); RET(c, &argv_v); }
static void h___p___wargv(y0_ctx* c) { build_argv(); RET(c, &wargv_v); }
static void h___p__acmdln(y0_ctx* c) { build_argv(); RET(c, &acmdln); }
static void h___p__wcmdln(y0_ctx* c) { build_argv(); RET(c, &wcmdln); }
static void h___p__environ(y0_ctx* c) { pthread_mutex_lock(&envlk); build_env(); pthread_mutex_unlock(&envlk); RET(c, &environ_v); }
static void h___p__wenviron(y0_ctx* c) { pthread_mutex_lock(&envlk); build_env(); pthread_mutex_unlock(&envlk); RET(c, &wenviron_v); }
static void h__configure_narrow_argv(y0_ctx* c) { build_argv(); RET(c, 0); }
static void h__configure_wide_argv(y0_ctx* c) { build_argv(); RET(c, 0); }
static void h__initialize_narrow_environment(y0_ctx* c) { pthread_mutex_lock(&envlk); build_env(); pthread_mutex_unlock(&envlk); RET(c, 0); }
static void h__initialize_wide_environment(y0_ctx* c) { h__initialize_narrow_environment(c); }
static void h__get_initial_narrow_environment(y0_ctx* c) { pthread_mutex_lock(&envlk); build_env(); pthread_mutex_unlock(&envlk); RET(c, environ_v); }
static void h__get_initial_wide_environment(y0_ctx* c) { pthread_mutex_lock(&envlk); build_env(); pthread_mutex_unlock(&envlk); RET(c, wenviron_v); }
static const char* skip_prog(const char* s) {
    int q = 0;
    while (*s && (q || (*s != ' ' && *s != '\t'))) { if (*s == '"') q = !q; s++; }
    while (*s == ' ' || *s == '\t') s++;
    return s;
}
static void h__get_narrow_winmain_command_line(y0_ctx* c) { build_argv(); RET(c, skip_prog(acmdln)); }
static void h__get_wide_winmain_command_line(y0_ctx* c) {
    build_argv();
    const char* a = skip_prog(acmdln);
    RET(c, wcmdln + (a - acmdln));
}
static char pgm[1024];
static void h___p__pgmptr(y0_ctx* c) { build_argv(); snprintf(pgm, sizeof pgm, "%s", argc_v ? argv_v[0] : ""); static char* p = pgm; RET(c, &p); }

static void h_getenv(y0_ctx* c) { RET(c, c->rcx ? env_get((const char*)c->rcx) : NULL); }
static void h__wgetenv(y0_ctx* c) {
    char n[512];
    w2n((const wch*)c->rcx, n, sizeof n);
    pthread_mutex_lock(&envlk);
    build_env();
    int i = env_find(n, strlen(n));
    wch* r = NULL;
    if (i >= 0) { r = wenviron_v[i]; while (*r && *r != '=') r++; if (*r) r++; }
    pthread_mutex_unlock(&envlk);
    RET(c, r);
}
static void h_getenv_s(y0_ctx* c) {
    size_t* len = (size_t*)c->rcx;
    char* buf = (char*)c->rdx;
    size_t cap = (size_t)c->r8;
    const char* v = env_get((const char*)c->r9);
    if (!len) { RET(c, 22); return; }
    if (!v) { *len = 0; if (buf && cap) buf[0] = 0; RET(c, 0); return; }
    size_t n = strlen(v) + 1;
    *len = n;
    if (!buf || cap < n) { if (buf && cap) buf[0] = 0; RET(c, buf ? 34 : 0); return; }
    memcpy(buf, v, n);
    RET(c, 0);
}
static void h__dupenv_s(y0_ctx* c) {
    char** out = (char**)c->rcx;
    size_t* len = (size_t*)c->rdx;
    if (!out) { RET(c, 22); return; }
    const char* v = env_get((const char*)c->r8);
    *out = v ? strdup(v) : NULL;
    if (len) *len = v ? strlen(v) + 1 : 0;
    RET(c, 0);
}
static void h__putenv(y0_ctx* c) { int r = env_put((const char*)c->rcx); if (r) t_errno = 22; RET(c, (uint32_t)r); }
static void h__wputenv(y0_ctx* c) { char b[4096]; w2n((const wch*)c->rcx, b, sizeof b); int r = env_put(b); RET(c, (uint32_t)r); }
static void h__putenv_s(y0_ctx* c) {
    char b[4096];
    snprintf(b, sizeof b, "%s=%s", (const char*)c->rcx, (const char*)c->rdx);
    RET(c, env_put(b) ? 22 : 0);
}

typedef struct { uint64_t* first; uint64_t* last; uint64_t* end; } onexit_table;
static onexit_table exe_table;
static pthread_mutex_t exitlk = PTHREAD_MUTEX_INITIALIZER;
static int table_add(onexit_table* t, uint64_t fn) {
    pthread_mutex_lock(&exitlk);
    if (t->last == t->end) {
        size_t n = (size_t)(t->last - t->first), cap = n ? n * 2 : 32;
        uint64_t* p = realloc(t->first, cap * 8);
        t->first = p; t->last = p + n; t->end = p + cap;
    }
    *t->last++ = fn;
    pthread_mutex_unlock(&exitlk);
    return 0;
}
static void table_run(y0_ctx* c, onexit_table* t) {
    for (;;) {
        pthread_mutex_lock(&exitlk);
        if (!t->first || t->last == t->first) { pthread_mutex_unlock(&exitlk); break; }
        uint64_t fn = *--t->last;
        pthread_mutex_unlock(&exitlk);
        if (fn) y0_guest_call(c, fn, 0, NULL);
    }
}
static void h__initialize_onexit_table(y0_ctx* c) { onexit_table* t = (onexit_table*)c->rcx; if (t) memset(t, 0, sizeof *t); RET(c, 0); }
static void h__register_onexit_function(y0_ctx* c) { onexit_table* t = (onexit_table*)c->rcx; RET(c, t ? table_add(t, c->rdx) : -1); }
static void h__execute_onexit_table(y0_ctx* c) { onexit_table* t = (onexit_table*)c->rcx; if (t) table_run(c, t); RET(c, 0); }
static void h__crt_atexit(y0_ctx* c) { RET(c, table_add(&exe_table, c->rcx)); }
static void h_atexit(y0_ctx* c) { RET(c, table_add(&exe_table, c->rcx)); }
static void h__onexit(y0_ctx* c) { table_add(&exe_table, c->rcx); RET(c, c->rcx); }
static onexit_table quick_table;
static void h__crt_at_quick_exit(y0_ctx* c) { RET(c, table_add(&quick_table, c->rcx)); }
static void h_at_quick_exit(y0_ctx* c) { RET(c, table_add(&quick_table, c->rcx)); }
static void flush_all(void);
static _Noreturn void finish(int code) { flush_all(); y0_dll_process_detach(); fflush(NULL); _exit(code); }
static void h_exit(y0_ctx* c) { int code = (int)c->rcx; table_run(c, &exe_table); finish(code); }
static void h__exit(y0_ctx* c) { finish((int)c->rcx); }
static void h__Exit(y0_ctx* c) { finish((int)c->rcx); }
static void h_quick_exit(y0_ctx* c) { int code = (int)c->rcx; table_run(c, &quick_table); finish(code); }
static void h__cexit(y0_ctx* c) { table_run(c, &exe_table); flush_all(); }
static void h__c_exit(y0_ctx* c) { flush_all(); }
static uint64_t sig_handlers[23];
static void h_abort(y0_ctx* c) {
    uint64_t h = sig_handlers[22];
    if (h > 1) { sig_handlers[22] = 0; uint64_t a[1] = { 22 }; y0_guest_call(c, h, 1, a); }
    fprintf(stderr, "abort() has been called\n");
    finish(3);
}
static void h_terminate(y0_ctx* c) { h_abort(c); }
static void h__invalid_parameter_noinfo(y0_ctx* c) { t_errno = 22; }
static void h__invalid_parameter_noinfo_noreturn(y0_ctx* c) { fprintf(stderr, "invalid parameter passed to a C runtime function\n"); finish(0xC0000417); }
static void h__initterm(y0_ctx* c) {
    for (uint64_t* p = (uint64_t*)c->rcx; p < (uint64_t*)c->rdx; p++) if (*p) y0_guest_call(c, *p, 0, NULL);
}
static void h__initterm_e(y0_ctx* c) {
    for (uint64_t* p = (uint64_t*)c->rcx; p < (uint64_t*)c->rdx; p++)
        if (*p) { uint32_t r = (uint32_t)y0_guest_call(c, *p, 0, NULL); if (r) { RET(c, r); return; } }
    RET(c, 0);
}
static uint64_t inv_handler, purecall_handler, new_handler;
static int new_mode, fmode_v, commode_v, app_type;
static void h__set_app_type(y0_ctx* c) { app_type = (int)c->rcx; }
static void h___setusermatherr(y0_ctx* c) { }
static void h__set_new_mode(y0_ctx* c) { int o = new_mode; new_mode = (int)c->rcx; RET(c, o); }
static void h__query_new_mode(y0_ctx* c) { RET(c, new_mode); }
static void h__set_new_handler(y0_ctx* c) { uint64_t o = new_handler; new_handler = c->rcx; RET(c, o); }
static void h__query_new_handler(y0_ctx* c) { RET(c, new_handler); }
static void h__callnewh(y0_ctx* c) { RET(c, new_handler ? (uint32_t)y0_guest_call(c, new_handler, 1, (uint64_t[]){ c->rcx }) : 0); }
static int tl_mode = 2;
static void h__configthreadlocale(y0_ctx* c) { int o = tl_mode; int v = (int)c->rcx; if (v == 1 || v == 2) tl_mode = v; RET(c, o); }
static void h__set_invalid_parameter_handler(y0_ctx* c) { uint64_t o = inv_handler; inv_handler = c->rcx; RET(c, o); }
static void h__get_invalid_parameter_handler(y0_ctx* c) { RET(c, inv_handler); }
static void h__set_thread_local_invalid_parameter_handler(y0_ctx* c) { h__set_invalid_parameter_handler(c); }
static void h__set_purecall_handler(y0_ctx* c) { uint64_t o = purecall_handler; purecall_handler = c->rcx; RET(c, o); }
static void h__purecall(y0_ctx* c) { fprintf(stderr, "pure virtual function call\n"); finish(3); }
static void h___p__fmode(y0_ctx* c) { RET(c, &fmode_v); }
static void h___p__commode(y0_ctx* c) { RET(c, &commode_v); }
static void h__set_fmode(y0_ctx* c) { fmode_v = (int)c->rcx; RET(c, 0); }
static void h__get_fmode(y0_ctx* c) { if (c->rcx) *(int*)c->rcx = fmode_v; RET(c, 0); }
static void h__seh_filter_exe(y0_ctx* c) { RET(c, 0); }
static void h__seh_filter_dll(y0_ctx* c) { RET(c, 0); }
static void h__register_thread_local_exe_atexit_callback(y0_ctx* c) { }
static void h__set_abort_behavior(y0_ctx* c) { RET(c, 1); }
static pthread_mutex_t sig_m = PTHREAD_MUTEX_INITIALIZER;
static int sig_index(int s) { return s == 2 || s == 4 || s == 8 || s == 11 || s == 15 || s == 21 || s == 22 ? s : s == 6 ? 22 : -1; }
static void h_signal(y0_ctx* c) {
    int s = sig_index((int)c->rcx);
    uint64_t h = c->rdx;
    if (s < 0 || h == 2 || h == 3 || h == 4) { t_errno = 22; RET(c, (uint64_t)-1); return; }
    pthread_mutex_lock(&sig_m);
    uint64_t old = sig_handlers[s];
    sig_handlers[s] = h;
    pthread_mutex_unlock(&sig_m);
    RET(c, old);
}
static void h_raise(y0_ctx* c) {
    int s = sig_index((int)c->rcx);
    if (s < 0) { t_errno = 22; RET(c, (uint32_t)-1); return; }
    pthread_mutex_lock(&sig_m);
    uint64_t h = sig_handlers[s];
    if (h > 1) sig_handlers[s] = 0;
    pthread_mutex_unlock(&sig_m);
    if (h == 1) { RET(c, 0); return; }
    if (h == 0) {
        if (s == 22) fprintf(stderr, "abort() has been called\n");
        finish(3);
    }
    uint64_t a[2] = { (uint64_t)(uint32_t)c->rcx, 0x8c };
    y0_guest_call(c, h, s == 8 ? 2 : 1, a);
    RET(c, 0);
}
void y0_set_mxcsr(y0_ctx* c);
static uint32_t cw_from_mxcsr(uint32_t m) {
    uint32_t cw = 0;
    if (m & 0x80) cw |= 0x10;
    if (m & 0x100) cw |= 0x80000;
    if (m & 0x200) cw |= 0x8;
    if (m & 0x400) cw |= 0x4;
    if (m & 0x800) cw |= 0x2;
    if (m & 0x1000) cw |= 0x1;
    cw |= ((m >> 13) & 3) == 1 ? 0x100 : ((m >> 13) & 3) == 2 ? 0x200 : ((m >> 13) & 3) == 3 ? 0x300 : 0;
    int ftz = (m & 0x8000) != 0, daz = (m & 0x40) != 0;
    cw |= ftz && daz ? 0x01000000 : daz ? 0x02000000 : ftz ? 0x03000000 : 0;
    return cw;
}
static uint32_t mxcsr_from_cw(uint32_t m, uint32_t cw, uint32_t mask) {
    if (mask & 0x8001f) {
        static const uint32_t em[6][2] = { { 0x10, 0x80 }, { 0x80000, 0x100 }, { 0x8, 0x200 }, { 0x4, 0x400 }, { 0x2, 0x800 }, { 0x1, 0x1000 } };
        for (int i = 0; i < 6; i++) if (mask & em[i][0]) m = (cw & em[i][0]) ? m | em[i][1] : m & ~em[i][1];
    }
    if (mask & 0x300) {
        uint32_t rc = cw & 0x300;
        m = (m & ~0x6000u) | (rc == 0x100 ? 0x2000u : rc == 0x200 ? 0x4000u : rc == 0x300 ? 0x6000u : 0);
    }
    if (mask & 0x03000000) {
        uint32_t dn = cw & 0x03000000;
        m &= ~0x8040u;
        m |= dn == 0x01000000 ? 0x8040u : dn == 0x02000000 ? 0x40u : dn == 0x03000000 ? 0x8000u : 0;
    }
    return m;
}
static void fp_apply(y0_ctx* c, uint32_t m) {
    if ((m & 0x1f80) != 0x1f80) {
        static int warned;
        if (!warned++) fprintf(stderr, "[y0 crt] floating point exception traps were unmasked; Apple silicon cannot trap FP exceptions, so they are recorded but never raised\n");
    }
    c->mxcsr = m;
    y0_set_mxcsr(c);
    uint16_t* fcw = (uint16_t*)(c->x87 + 72);
    *fcw = (uint16_t)((((*fcw ^ 0x27f) & ~0xc00) | (((m >> 13) & 3) << 10)) ^ 0x27f);
    if (y0_tls_ctx && y0_tls_ctx != c) { y0_tls_ctx->mxcsr = m; *(uint16_t*)(y0_tls_ctx->x87 + 72) = *fcw; }
}
static uint32_t fp_control(y0_ctx* c, uint32_t cw, uint32_t mask) {
    mask &= 0x8001f | 0x300 | 0x03000000;
    if (mask) fp_apply(c, mxcsr_from_cw(c->mxcsr, cw, mask));
    return cw_from_mxcsr(c->mxcsr);
}
static void h__controlfp(y0_ctx* c) { RET(c, fp_control(c, (uint32_t)c->rcx, (uint32_t)c->rdx)); }
static void h__control87(y0_ctx* c) { RET(c, fp_control(c, (uint32_t)c->rcx, (uint32_t)c->rdx)); }
static void h__controlfp_s(y0_ctx* c) {
    uint32_t mask = (uint32_t)c->r8;
    if (mask & ~(0x8001fu | 0x300 | 0x03000000 | 0x40000 | 0x30000)) {
        if (c->rcx) *(uint32_t*)c->rcx = cw_from_mxcsr(c->mxcsr);
        t_errno = 22;
        RET(c, 22);
        return;
    }
    uint32_t v = fp_control(c, (uint32_t)c->rdx, mask);
    if (c->rcx) *(uint32_t*)c->rcx = v;
    RET(c, 0);
}
static uint32_t fp_status(void) {
    uint64_t fpsr;
    __asm__ volatile("mrs %0, fpsr" : "=r"(fpsr));
    uint32_t s = 0;
    if (fpsr & 1) s |= 0x10;
    if (fpsr & 2) s |= 0x8;
    if (fpsr & 4) s |= 0x4;
    if (fpsr & 8) s |= 0x2;
    if (fpsr & 16) s |= 0x1;
    if (fpsr & 128) s |= 0x80000;
    return s;
}
static void fp_clear(uint32_t which) {
    uint64_t fpsr;
    __asm__ volatile("mrs %0, fpsr" : "=r"(fpsr));
    if (which & 0x10) fpsr &= ~1ull;
    if (which & 0x8) fpsr &= ~2ull;
    if (which & 0x4) fpsr &= ~4ull;
    if (which & 0x2) fpsr &= ~8ull;
    if (which & 0x1) fpsr &= ~16ull;
    if (which & 0x80000) fpsr &= ~128ull;
    __asm__ volatile("msr fpsr, %0" : : "r"(fpsr));
}
static void h__clearfp(y0_ctx* c) { uint32_t s = fp_status(); fp_clear(0x8001f); RET(c, s); }
static void h__statusfp(y0_ctx* c) { RET(c, fp_status()); }
static void h__fpreset(y0_ctx* c) { fp_clear(0x8001f); fp_apply(c, 0x1f80); }
static void h__crt_debugger_hook(y0_ctx* c) { }
static void h___acrt_initialize(y0_ctx* c) { RET(c, 1); }
static void h___fpe_flt_rounds(y0_ctx* c) { RET(c, 1); }
static void h__resetstkoflw(y0_ctx* c) { RET(c, 1); }
static void h__getpid(y0_ctx* c) { RET(c, getpid()); }

#include <malloc/malloc.h>
malloc_zone_t* y0_guest_zone(void);
static void h_malloc(y0_ctx* c) { void* p = malloc_zone_malloc(y0_guest_zone(), c->rcx ? c->rcx : 1); if (!p) t_errno = 12; RET(c, p); }
static void h_calloc(y0_ctx* c) { void* p = malloc_zone_calloc(y0_guest_zone(), c->rcx ? c->rcx : 1, c->rdx ? c->rdx : 1); if (!p) t_errno = 12; RET(c, p); }
static void h_realloc(y0_ctx* c) {
    if (c->rcx && !c->rdx) { free((void*)c->rcx); RET(c, 0); return; }
    RET(c, c->rcx ? realloc((void*)c->rcx, c->rdx) : malloc_zone_malloc(y0_guest_zone(), c->rdx ? c->rdx : 1));
}
static void h__recalloc(y0_ctx* c) {
    size_t n = c->rdx * c->r8, old = c->rcx ? malloc_size((void*)c->rcx) : 0;
    uint8_t* p = realloc((void*)c->rcx, n ? n : 1);
    if (p && n > old) memset(p + old, 0, n - old);
    RET(c, p);
}
static void h_free(y0_ctx* c) { free((void*)c->rcx); }
static void h__msize(y0_ctx* c) { RET(c, c->rcx ? malloc_size((void*)c->rcx) : (size_t)-1); }
static void h__expand(y0_ctx* c) { RET(c, c->rcx && malloc_size((void*)c->rcx) >= c->rdx ? c->rcx : 0); }
static void h__aligned_malloc(y0_ctx* c) {
    void* p = NULL;
    size_t a = c->rdx < 16 ? 16 : c->rdx;
    if (a & (a - 1)) { t_errno = 22; RET(c, 0); return; }
    if (posix_memalign(&p, a, c->rcx ? c->rcx : 1)) p = NULL;
    RET(c, p);
}
static void h__aligned_free(y0_ctx* c) { free((void*)c->rcx); }
static void h__aligned_realloc(y0_ctx* c) {
    void* o = (void*)c->rcx;
    size_t n = c->rdx, a = c->r8 < 16 ? 16 : c->r8;
    if (!n) { free(o); RET(c, 0); return; }
    void* p = NULL;
    if (posix_memalign(&p, a, n)) { RET(c, 0); return; }
    if (o) { size_t m = malloc_size(o); memcpy(p, o, m < n ? m : n); free(o); }
    RET(c, p);
}
static void h__aligned_msize(y0_ctx* c) { RET(c, malloc_size((void*)c->rcx)); }
static void h__aligned_offset_malloc(y0_ctx* c) { h__aligned_malloc(c); }
static void h__heapchk(y0_ctx* c) { RET(c, (uint32_t)-2); }
static void h__get_heap_handle(y0_ctx* c) { RET(c, 0x7f0000); }

typedef struct cfile { FILE* f; int text, std, eof, err, ungot; uint8_t pad[20]; } cfile;
_Static_assert(sizeof(cfile) == 48, "msvcrt FILE stride");
static cfile stdf[3];
static pthread_once_t std_once = PTHREAD_ONCE_INIT;
static cfile* open_files[512];
static pthread_mutex_t filelk = PTHREAD_MUTEX_INITIALIZER;
static void std_init(void) {
    stdf[0] = (cfile){ stdin, 0, 1, 0, 0, -1, { 0 } };
    stdf[1] = (cfile){ stdout, 0, 1, 0, 0, -1, { 0 } };
    stdf[2] = (cfile){ stderr, 0, 1, 0, 0, -1, { 0 } };
}
static cfile* CF(uint64_t p) { pthread_once(&std_once, std_init); return (cfile*)p; }
static void h__get_stream_buffer_pointers(y0_ctx* c) {
    cfile* f = (cfile*)c->rcx;
    if (!f) { RET(c, 22); return; }
    if (c->rdx) *(uint64_t*)c->rdx = (uint64_t)&f->pad[0];
    if (c->r8) *(uint64_t*)c->r8 = (uint64_t)&f->pad[8];
    if (c->r9) *(uint64_t*)c->r9 = (uint64_t)&f->pad[16];
    RET(c, 0);
}
static void h___acrt_iob_func(y0_ctx* c) { pthread_once(&std_once, std_init); RET(c, (uint32_t)c->rcx < 3 ? &stdf[c->rcx] : NULL); }
static void h___iob_func(y0_ctx* c) { pthread_once(&std_once, std_init); RET(c, stdf); }
static void track(cfile* f, int add) {
    pthread_mutex_lock(&filelk);
    for (int i = 0; i < 512; i++) {
        if (add && !open_files[i]) { open_files[i] = f; break; }
        if (!add && open_files[i] == f) { open_files[i] = NULL; break; }
    }
    pthread_mutex_unlock(&filelk);
}
static void flush_all(void) {
    pthread_mutex_lock(&filelk);
    for (int i = 0; i < 512; i++) if (open_files[i]) fflush(open_files[i]->f);
    pthread_mutex_unlock(&filelk);
    fflush(stdout);
    fflush(stderr);
}
y0_hostfn y0_host_impl(const char* dll, const char* name);
static cfile* cf_new(FILE* f) {
    cfile* cf = calloc(1, sizeof *cf + 64);
    cf->f = f;
    cf->ungot = -1;
    y0_ctx t = { 0 };
    if (y0_tls_ctx) t = *y0_tls_ctx;
    t.rcx = (uint64_t)(cf + 1);
    y0_host_impl("kernel32", "InitializeCriticalSection")(&t);
    track(cf, 1);
    return cf;
}
static cfile* cf_open(const char* path, const char* mode) {
    char hp[1024], m[8];
    int mi = 0, text = !(fmode_v & 0x8000), plus = 0, x = 0;
    char kind = 0;
    for (const char* p = mode; *p && *p != ','; p++) {
        if (*p == 'r' || *p == 'w' || *p == 'a') { if (kind) { t_errno = 22; return NULL; } kind = *p; }
        else if (*p == '+') plus = 1;
        else if (*p == 'b') text = 0;
        else if (*p == 't') text = 1;
        else if (*p == 'x') x = 1;
    }
    if (!kind || !path || !*path) { t_errno = 22; return NULL; }
    m[mi++] = kind;
    if (plus) m[mi++] = '+';
    if (x && kind == 'w') m[mi++] = 'x';
    m[mi] = 0;
    if (!k32_to_host(path, hp)) { t_errno = 2; return NULL; }
    struct stat st;
    if (!stat(hp, &st) && S_ISDIR(st.st_mode)) { t_errno = 13; return NULL; }
    FILE* f = fopen(hp, m);
    if (!f) { seterr(errno); return NULL; }
    cfile* cf = cf_new(f);
    cf->text = text;
    return cf;
}
static void h_fopen(y0_ctx* c) { RET(c, cf_open((const char*)c->rcx, (const char*)c->rdx)); }
static void h_fopen_s(y0_ctx* c) {
    if (!c->rcx) { RET(c, 22); return; }
    cfile* f = cf_open((const char*)c->rdx, (const char*)c->r8);
    *(uint64_t*)c->rcx = (uint64_t)f;
    RET(c, f ? 0 : t_errno);
}
static void h__fsopen(y0_ctx* c) { RET(c, cf_open((const char*)c->rcx, (const char*)c->rdx)); }
static void wide_open(y0_ctx* c, int s) {
    char p[1024], m[32];
    w2n((const wch*)(s ? c->rdx : c->rcx), p, sizeof p);
    w2n((const wch*)(s ? c->r8 : c->rdx), m, sizeof m);
    cfile* f = cf_open(p, m);
    if (s) { if (c->rcx) *(uint64_t*)c->rcx = (uint64_t)f; RET(c, f ? 0 : t_errno); }
    else RET(c, f);
}
static void h__wfopen(y0_ctx* c) { wide_open(c, 0); }
static void h__wfopen_s(y0_ctx* c) { wide_open(c, 1); }
static void h__wfsopen(y0_ctx* c) { wide_open(c, 0); }
static void h_freopen(y0_ctx* c) {
    cfile* f = CF(c->r8);
    cfile* n = cf_open((const char*)c->rcx, (const char*)c->rdx);
    if (!n) { RET(c, 0); return; }
    if (!f->std) { fclose(f->f); track(f, 0); }
    f->f = n->f; f->text = n->text; f->eof = 0; f->ungot = -1;
    track(n, 0);
    free(n);
    if (!f->std) track(f, 1);
    RET(c, f);
}
static int cf_close(cfile* f) {
    if (!f) return -1;
    int r = fclose(f->f);
    if (f->std) { f->f = NULL; return r ? -1 : 0; }
    track(f, 0);
    free(f);
    return r ? -1 : 0;
}
static void h_fclose(y0_ctx* c) { RET(c, (uint32_t)cf_close(CF(c->rcx))); }
static void h__fcloseall(y0_ctx* c) {
    int n = 0;
    for (int i = 0; i < 512; i++) { cfile* f = open_files[i]; if (f && !f->std) { cf_close(f); n++; } }
    RET(c, n);
}
static int cf_getc(cfile* f) {
    if (f->ungot >= 0) { int u = f->ungot; f->ungot = -1; return u; }
    if (f->eof) return EOF;
    int ch = getc(f->f);
    if (ch == EOF) { if (ferror(f->f)) f->err = 1; else f->eof = 1; return EOF; }
    if (f->text) {
        if (ch == 0x1a) { f->eof = 1; ungetc(ch, f->f); return EOF; }
        if (ch == '\r') {
            int d = getc(f->f);
            if (d == '\n') return '\n';
            if (d != EOF) ungetc(d, f->f);
        }
    }
    return ch;
}
static int cf_putc(cfile* f, int ch) {
    if (f->text && ch == '\n' && putc('\r', f->f) == EOF) { f->err = 1; return EOF; }
    if (putc(ch, f->f) == EOF) { f->err = 1; return EOF; }
    return ch & 0xff;
}
static size_t cf_write(cfile* f, const uint8_t* p, size_t n) {
    if (!f->text) { size_t w = fwrite(p, 1, n, f->f); if (w < n) f->err = 1; return w; }
    for (size_t i = 0; i < n; i++) if (cf_putc(f, p[i]) == EOF) return i;
    return n;
}
static void h_fgetc(y0_ctx* c) { RET(c, (uint32_t)cf_getc(CF(c->rcx))); }
static void h_getchar(y0_ctx* c) { pthread_once(&std_once, std_init); RET(c, (uint32_t)cf_getc(&stdf[0])); }
static void h_fputc(y0_ctx* c) { RET(c, (uint32_t)cf_putc(CF(c->rdx), (int)(c->rcx & 0xff))); }
static void h_putchar(y0_ctx* c) { pthread_once(&std_once, std_init); RET(c, (uint32_t)cf_putc(&stdf[1], (int)(c->rcx & 0xff))); }
static void h_fputs(y0_ctx* c) {
    const char* s = (const char*)c->rcx;
    size_t n = strlen(s);
    RET(c, cf_write(CF(c->rdx), (const uint8_t*)s, n) == n ? 0 : (uint32_t)EOF);
}
static void h_puts(y0_ctx* c) {
    pthread_once(&std_once, std_init);
    const char* s = (const char*)c->rcx;
    size_t n = strlen(s);
    int ok = cf_write(&stdf[1], (const uint8_t*)s, n) == n && cf_putc(&stdf[1], '\n') != EOF;
    RET(c, ok ? 0 : (uint32_t)EOF);
}
static void h_fgets(y0_ctx* c) {
    char* b = (char*)c->rcx;
    int n = (int)c->rdx;
    cfile* f = CF(c->r8);
    if (!b || n <= 0) { RET(c, 0); return; }
    int i = 0;
    while (i < n - 1) {
        int ch = cf_getc(f);
        if (ch == EOF) break;
        b[i++] = (char)ch;
        if (ch == '\n') break;
    }
    if (!i) { RET(c, 0); return; }
    b[i] = 0;
    RET(c, b);
}
static void h_fread(y0_ctx* c) {
    uint8_t* b = (uint8_t*)c->rcx;
    size_t sz = c->rdx, n = c->r8, total = sz * n, got = 0;
    cfile* f = CF(c->r9);
    if (!sz || !n) { RET(c, 0); return; }
    if (f->ungot >= 0 && total) { b[got++] = (uint8_t)f->ungot; f->ungot = -1; }
    if (!f->text) {
        if (!f->eof) got += fread(b + got, 1, total - got, f->f);
        if (got < total) { if (ferror(f->f)) f->err = 1; else f->eof = 1; }
    } else
        while (got < total) { int ch = cf_getc(f); if (ch == EOF) break; b[got++] = (uint8_t)ch; }
    RET(c, got / sz);
}
static void h_fwrite(y0_ctx* c) {
    size_t sz = c->rdx, n = c->r8;
    if (!sz || !n) { RET(c, 0); return; }
    RET(c, cf_write(CF(c->r9), (const uint8_t*)c->rcx, sz * n) / sz);
}
static void h_ungetc(y0_ctx* c) {
    cfile* f = CF(c->rdx);
    int ch = (int)c->rcx;
    if (ch == EOF || f->ungot >= 0) { RET(c, (uint32_t)EOF); return; }
    f->ungot = ch & 0xff;
    f->eof = 0;
    RET(c, (uint32_t)(ch & 0xff));
}
static int cf_seek(cfile* f, int64_t off, int whence) {
    if (f->ungot >= 0 && whence == SEEK_CUR) off--;
    f->ungot = -1;
    if (fseeko(f->f, off, whence)) { seterr(errno); return -1; }
    f->eof = 0;
    return 0;
}
static int64_t cf_tell(cfile* f) {
    int64_t p = ftello(f->f);
    if (p < 0) { seterr(errno); return -1; }
    return f->ungot >= 0 && p > 0 ? p - 1 : p;
}
static void h_fseek(y0_ctx* c) { RET(c, (uint32_t)cf_seek(CF(c->rcx), (int32_t)c->rdx, (int)c->r8)); }
static void h__fseeki64(y0_ctx* c) { RET(c, (uint32_t)cf_seek(CF(c->rcx), (int64_t)c->rdx, (int)c->r8)); }
static void h_ftell(y0_ctx* c) { int64_t p = cf_tell(CF(c->rcx)); RET(c, (uint32_t)(int32_t)(p > INT32_MAX ? -1 : p)); }
static void h__ftelli64(y0_ctx* c) { RET(c, cf_tell(CF(c->rcx))); }
static void h_rewind(y0_ctx* c) { cfile* f = CF(c->rcx); cf_seek(f, 0, SEEK_SET); f->err = 0; clearerr(f->f); }
static void h_fgetpos(y0_ctx* c) { int64_t p = cf_tell(CF(c->rcx)); if (p < 0) { RET(c, -1); return; } *(int64_t*)c->rdx = p; RET(c, 0); }
static void h_fsetpos(y0_ctx* c) { RET(c, (uint32_t)cf_seek(CF(c->rcx), *(int64_t*)c->rdx, SEEK_SET)); }
static void h_feof(y0_ctx* c) { cfile* f = CF(c->rcx); RET(c, f->eof ? 16 : 0); }
static void h_ferror(y0_ctx* c) { cfile* f = CF(c->rcx); RET(c, f->err || ferror(f->f) ? 32 : 0); }
static void h_clearerr(y0_ctx* c) { cfile* f = CF(c->rcx); f->eof = f->err = 0; clearerr(f->f); }
static void h_clearerr_s(y0_ctx* c) { h_clearerr(c); RET(c, 0); }
static void h_fflush(y0_ctx* c) {
    if (!c->rcx) { flush_all(); RET(c, 0); return; }
    RET(c, fflush(CF(c->rcx)->f) ? (uint32_t)EOF : 0);
}
static void h__fileno(y0_ctx* c) { RET(c, (uint32_t)fileno(CF(c->rcx)->f)); }
static void h_setvbuf(y0_ctx* c) {
    int mode = (int)c->r8, m = mode == 4 ? _IONBF : mode == 0x40 ? _IOLBF : _IOFBF;
    if (mode != 0 && mode != 4 && mode != 0x40) { t_errno = 22; RET(c, -1); return; }
    RET(c, setvbuf(CF(c->rcx)->f, (char*)c->rdx, m, (size_t)c->r9) ? -1 : 0);
}
static void h_setbuf(y0_ctx* c) { setvbuf(CF(c->rcx)->f, (char*)c->rdx, c->rdx ? _IOFBF : _IONBF, BUFSIZ); }
static void h__lock_file(y0_ctx* c) { flockfile(CF(c->rcx)->f); }
static void h__unlock_file(y0_ctx* c) { funlockfile(CF(c->rcx)->f); }
static void h_tmpfile(y0_ctx* c) {
    FILE* f = tmpfile();
    RET(c, f ? cf_new(f) : NULL);
}
static void h__setmode(y0_ctx* c) { RET(c, 0x4000); }
static void h__isatty(y0_ctx* c) { RET(c, isatty((int)c->rcx) ? 64 : 0); }

typedef struct {
    int wide;
    uint8_t* nb;
    wch* wb;
    size_t cap, len;
    cfile* f;
} sink;
static void put_unit(sink* s, uint32_t u) {
    if (s->f) {
        if (s->wide && u >= 0x80) {
            wch w[2] = { (wch)u, 0 };
            char b[8];
            int n = k32_w2a(w, 1, b, sizeof b);
            for (int i = 0; i < n; i++) cf_putc(s->f, (uint8_t)b[i]);
        } else cf_putc(s->f, (int)u);
    } else if (s->len < s->cap) {
        if (s->wide) s->wb[s->len] = (wch)u;
        else s->nb[s->len] = (uint8_t)u;
    }
    s->len++;
}
static void put_rep(sink* s, uint32_t u, int n) { while (n-- > 0) put_unit(s, u); }
static void put_narrow(sink* s, const char* p, size_t n) {
    if (!s->wide) { for (size_t i = 0; i < n; i++) put_unit(s, (uint8_t)p[i]); return; }
    for (size_t i = 0; i < n;) {
        uint8_t ch = (uint8_t)p[i];
        if (ch < 0x80) { put_unit(s, ch); i++; continue; }
        wch w[2];
        int r = k32_a2w(p + i, 1, w, 2);
        put_unit(s, r > 0 ? w[0] : '?');
        i++;
    }
}
static size_t units_of_narrow(const char* p, size_t n, int wide) { (void)wide; return n; }
static void put_wide(sink* s, const wch* p, size_t n) {
    if (s->wide || s->f) { for (size_t i = 0; i < n; i++) put_unit(s, p[i]); return; }
    for (size_t i = 0; i < n; i++) {
        if (p[i] < 0x80) { put_unit(s, p[i]); continue; }
        char b[8];
        int r = k32_w2a(p + i, 1, b, sizeof b);
        for (int k = 0; k < r; k++) put_unit(s, (uint8_t)b[k]);
    }
}
static size_t wlen(const wch* w) { size_t n = 0; while (w[n]) n++; return n; }
static size_t wnlen(const wch* w, size_t m) { size_t n = 0; while (n < m && w[n]) n++; return n; }

typedef struct { const uint8_t* p; int wide; } fmtsrc;
static uint32_t fat(fmtsrc* f, size_t i) { return f->wide ? ((const wch*)f->p)[i] : f->p[i]; }

static char crt_dec;
static void fmt_float(char* out, size_t cap, char conv, int flags_minus, int plus, int space, int alt, int zero, int width, int prec, double v, int three) {
    if (isnan(v) || isinf(v)) {
        uint64_t bits;
        memcpy(&bits, &v, 8);
        const char* body;
        int neg = signbit(v) != 0;
        if (isinf(v)) body = "inf";
        else if (neg && (bits & 0xfffffffffffffull) == 0x8000000000000ull) { body = "nan(ind)"; }
        else if (!(bits & 0x8000000000000ull)) body = "nan(snan)";
        else body = "nan";
        char t[32];
        snprintf(t, sizeof t, "%s%s", neg ? "-" : plus ? "+" : space ? " " : "", body);
        if (conv >= 'A' && conv <= 'Z') for (char* q = t; *q; q++) *q = (char)toupper(*q);
        snprintf(out, cap, flags_minus ? "%-*s" : "%*s", width, t);
        return;
    }
    char spec[32];
    int k = 0;
    spec[k++] = '%';
    if (flags_minus) spec[k++] = '-';
    if (plus) spec[k++] = '+';
    if (space) spec[k++] = ' ';
    if (alt) spec[k++] = '#';
    if (zero) spec[k++] = '0';
    spec[k++] = '*';
    spec[k++] = '.';
    spec[k++] = '*';
    spec[k++] = conv;
    spec[k] = 0;
    if (prec < 0) prec = (conv == 'a' || conv == 'A') ? 13 : 6;
    snprintf(out, cap, spec, width, prec, v);
    if (crt_dec != '.') { char* d = strchr(out, '.'); if (d) *d = crt_dec; }
    if (three && (conv == 'e' || conv == 'E' || conv == 'g' || conv == 'G')) {
        char* e = strpbrk(out, "eE");
        if (e && (e[1] == '+' || e[1] == '-') && isdigit((uint8_t)e[2]) && isdigit((uint8_t)e[3]) && !isdigit((uint8_t)e[4])) {
            memmove(e + 3, e + 2, strlen(e + 2) + 1);
            e[2] = '0';
            size_t l = strlen(out);
            if (width > 0 && (int)l > width) {
                char* sp = out;
                if (*sp == ' ') memmove(out, out + 1, l);
                else if (zero && !flags_minus) {
                    char* d = out;
                    while (*d && !isdigit((uint8_t)*d)) d++;
                    if (*d == '0' && isdigit((uint8_t)d[1])) memmove(d, d + 1, strlen(d));
                }
            }
        }
    }
}

static int64_t vformat(sink* s, uint64_t opts, fmtsrc* f, uint64_t* ap) {
    int wide = f->wide;
    uint64_t* base = ap;
    for (size_t i = 0;;) {
        uint32_t ch = fat(f, i);
        if (!ch) break;
        if (ch != '%') { put_unit(s, ch); i++; continue; }
        i++;
        {
            size_t j = i;
            unsigned pos = 0;
            while (fat(f, j) >= '0' && fat(f, j) <= '9') pos = pos * 10 + (fat(f, j++) - '0');
            if (pos && fat(f, j) == '$') { ap = base + pos - 1; i = j + 1; }
        }
        int minus = 0, plus = 0, space = 0, alt = 0, zero = 0, width = 0, prec = -1;
        for (;; i++) {
            uint32_t q = fat(f, i);
            if (q == '-') minus = 1;
            else if (q == '+') plus = 1;
            else if (q == ' ') space = 1;
            else if (q == '#') alt = 1;
            else if (q == '0') zero = 1;
            else break;
        }
        if (fat(f, i) == '*') { width = (int)(int32_t)*ap++; if (width < 0) { minus = 1; width = -width; } i++; }
        else while (fat(f, i) >= '0' && fat(f, i) <= '9') width = width * 10 + (int)(fat(f, i++) - '0');
        if (fat(f, i) == '.') {
            i++;
            prec = 0;
            if (fat(f, i) == '*') { prec = (int)(int32_t)*ap++; i++; if (prec < 0) prec = -1; }
            else while (fat(f, i) >= '0' && fat(f, i) <= '9') prec = prec * 10 + (int)(fat(f, i++) - '0');
        }
        int size = 0, wchar_arg = -1;
        for (;;) {
            uint32_t q = fat(f, i);
            if (q == 'h') { i++; if (fat(f, i) == 'h') { i++; size = 1; } else { size = 2; wchar_arg = 0; } }
            else if (q == 'l') { i++; if (fat(f, i) == 'l') { i++; size = 8; } else { size = 4; wchar_arg = 1; } }
            else if (q == 'w') { i++; wchar_arg = 1; }
            else if (q == 'L') { i++; size = 8; }
            else if (q == 'I') {
                if (fat(f, i + 1) == '6' && fat(f, i + 2) == '4') { i += 3; size = 8; }
                else if (fat(f, i + 1) == '3' && fat(f, i + 2) == '2') { i += 3; size = 4; }
                else { i++; size = 8; }
            } else if (q == 'z' || q == 't' || q == 'j') { i++; size = 8; }
            else if (q == 'T') { i++; wchar_arg = wide; }
            else break;
        }
        uint32_t conv = fat(f, i);
        if (!conv) break;
        i++;
        char num[512];
        const char* body = NULL;
        size_t blen = 0;
        int is_num = 0;
        char prefix[4] = "";
        switch (conv) {
        case '%': put_unit(s, '%'); continue;
        case 'c': case 'C': {
            int w = conv == 'C' ? !wide : (wchar_arg >= 0 ? wchar_arg : wide);
            uint64_t v = *ap++;
            if (!minus) put_rep(s, ' ', width - 1);
            if (w) { wch u = (wch)v; put_wide(s, &u, 1); }
            else { char b = (char)v; put_narrow(s, &b, 1); }
            if (minus) put_rep(s, ' ', width - 1);
            continue;
        }
        case 's': case 'S': case 'Z': {
            int w;
            if (conv == 'S') w = wchar_arg >= 0 ? wchar_arg : !wide;
            else w = wchar_arg >= 0 ? wchar_arg : (wide && (opts & 4));
            if (conv == 's' && wide && wchar_arg < 0 && !(opts & 4)) w = 0;
            uint64_t v = *ap++;
            if (conv == 'Z') { if (v) { uint16_t len = *(uint16_t*)v; uint64_t buf = *(uint64_t*)(v + 8); size_t n = w ? len / 2 : len;
                    if (prec >= 0 && (size_t)prec < n) n = (size_t)prec;
                    if (!minus) put_rep(s, ' ', width - (int)n);
                    if (w) put_wide(s, (const wch*)buf, n); else put_narrow(s, (const char*)buf, n);
                    if (minus) put_rep(s, ' ', width - (int)n); }
                continue; }
            if (w) {
                static const wch nullw[] = { '(', 'n', 'u', 'l', 'l', ')', 0 };
                const wch* p = v ? (const wch*)v : nullw;
                size_t n = prec >= 0 ? wnlen(p, (size_t)prec) : wlen(p);
                if (!minus) put_rep(s, ' ', width - (int)n);
                put_wide(s, p, n);
                if (minus) put_rep(s, ' ', width - (int)n);
            } else {
                const char* p = v ? (const char*)v : "(null)";
                size_t n = prec >= 0 ? strnlen(p, (size_t)prec) : strlen(p);
                int units = (int)units_of_narrow(p, n, s->wide);
                if (!minus) put_rep(s, ' ', width - units);
                put_narrow(s, p, n);
                if (minus) put_rep(s, ' ', width - units);
            }
            continue;
        }
        case 'n': ap++; continue;
        case 'p': {
            uint64_t v = *ap++;
            snprintf(num, sizeof num, "%016llX", (unsigned long long)v);
            body = num;
            blen = strlen(num);
            zero = 0;
            break;
        }
        case 'd': case 'i': case 'u': case 'o': case 'x': case 'X': case 'b': {
            uint64_t raw = *ap++;
            int sgn = conv == 'd' || conv == 'i';
            uint64_t mag;
            int neg = 0;
            if (sgn) {
                int64_t v = size == 8 ? (int64_t)raw : size == 2 ? (int16_t)raw : size == 1 ? (int8_t)raw : (int32_t)raw;
                neg = v < 0;
                mag = neg ? 0 - (uint64_t)v : (uint64_t)v;
            } else mag = size == 8 ? raw : size == 2 ? (uint16_t)raw : size == 1 ? (uint8_t)raw : (uint32_t)raw;
            int base = conv == 'o' ? 8 : (conv == 'x' || conv == 'X') ? 16 : 10;
            const char* dig = conv == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
            char t[80];
            int n = 0;
            while (mag) { t[n++] = dig[mag % (uint64_t)base]; mag /= (uint64_t)base; }
            if (prec < 0 && !n) t[n++] = '0';
            while (n < prec) t[n++] = '0';
            if (alt && base == 8 && (n == 0 || t[n - 1] != '0')) t[n++] = '0';
            for (int k = 0; k < n; k++) num[k] = t[n - 1 - k];
            num[n] = 0;
            body = num;
            blen = (size_t)n;
            if (neg) strcpy(prefix, "-");
            else if (sgn && plus) strcpy(prefix, "+");
            else if (sgn && space) strcpy(prefix, " ");
            if (alt && base == 16 && raw && blen && strcmp(num, "0")) strcpy(prefix, conv == 'X' ? "0X" : "0x");
            if (prec >= 0) zero = 0;
            is_num = 1;
            break;
        }
        case 'e': case 'E': case 'f': case 'F': case 'g': case 'G': case 'a': case 'A': {
            uint64_t raw = *ap++;
            double v;
            memcpy(&v, &raw, 8);
            fmt_float(num, sizeof num, (char)conv, minus, plus, space, alt, zero, width, prec, v, (opts & 16) != 0);
            put_narrow(s, num, strlen(num));
            continue;
        }
        default:
            put_unit(s, '%');
            put_unit(s, conv);
            continue;
        }
        int pl = (int)strlen(prefix), pad = width - pl - (int)blen;
        if (!minus && !(zero && is_num)) put_rep(s, ' ', pad);
        put_narrow(s, prefix, (size_t)pl);
        if (!minus && zero && is_num) put_rep(s, '0', pad);
        put_narrow(s, body, blen);
        if (minus) put_rep(s, ' ', pad);
    }
    return (int64_t)s->len;
}

static int64_t sprintf_common(uint64_t opts, void* buf, size_t count, const void* fmt, uint64_t* ap, int wide) {
    sink s = { wide, buf, buf, buf ? count : 0, 0, NULL };
    fmtsrc f = { fmt, wide };
    int64_t n = vformat(&s, opts, &f, ap);
    if (!buf) return n;
    if (opts & 2) {
        if (count) { size_t at = (size_t)n < count ? (size_t)n : count - 1; if (wide) ((wch*)buf)[at] = 0; else ((char*)buf)[at] = 0; }
        return n;
    }
    if ((size_t)n < count) { if (wide) ((wch*)buf)[n] = 0; else ((char*)buf)[n] = 0; return n; }
    if ((size_t)n == count && (opts & 1)) return n;
    if (!(opts & 1) && count) { if (wide) ((wch*)buf)[count - 1] = 0; else ((char*)buf)[count - 1] = 0; }
    return -1;
}
static void h___stdio_common_vsprintf(y0_ctx* c) { RET(c, (uint32_t)(int32_t)sprintf_common(c->rcx, (void*)c->rdx, (size_t)c->r8, (const void*)c->r9, (uint64_t*)ARG(c, 5), 0)); }
static void h___stdio_common_vsprintf_p(y0_ctx* c) { RET(c, (uint32_t)(int32_t)sprintf_common(c->rcx, (void*)c->rdx, (size_t)c->r8, (const void*)c->r9, (uint64_t*)ARG(c, 5), 0)); }
static void h___stdio_common_vswprintf_p(y0_ctx* c) { RET(c, (uint32_t)(int32_t)sprintf_common(c->rcx, (void*)c->rdx, (size_t)c->r8, (const void*)c->r9, (uint64_t*)ARG(c, 5), 1)); }
static void h___stdio_common_vswprintf(y0_ctx* c) { RET(c, (uint32_t)(int32_t)sprintf_common(c->rcx, (void*)c->rdx, (size_t)c->r8, (const void*)c->r9, (uint64_t*)ARG(c, 5), 1)); }
static void sprintf_s_common(y0_ctx* c, int wide) {
    void* buf = (void*)c->rdx;
    size_t count = (size_t)c->r8;
    if (!buf || !count || !c->r9) { t_errno = 22; RET(c, -1); return; }
    int64_t need = sprintf_common(c->rcx | 2, NULL, 0, (const void*)c->r9, (uint64_t*)ARG(c, 5), wide);
    if ((size_t)need >= count) { if (wide) *(wch*)buf = 0; else *(char*)buf = 0; t_errno = 34; RET(c, -1); return; }
    RET(c, (uint32_t)(int32_t)sprintf_common(c->rcx | 2, buf, count, (const void*)c->r9, (uint64_t*)ARG(c, 5), wide));
}
static void h___stdio_common_vsprintf_s(y0_ctx* c) { sprintf_s_common(c, 0); }
static void h___stdio_common_vswprintf_s(y0_ctx* c) { sprintf_s_common(c, 1); }
static void snprintf_s_common(y0_ctx* c, int wide) {
    void* buf = (void*)c->rdx;
    size_t count = (size_t)c->r8, maxc = (size_t)c->r9;
    const void* fmt = (const void*)ARG(c, 4);
    uint64_t* ap = (uint64_t*)ARG(c, 6);
    if (!buf || !count || !fmt) { t_errno = 22; RET(c, -1); return; }
    int64_t need = sprintf_common(c->rcx | 2, NULL, 0, fmt, ap, wide);
    size_t lim = maxc == (size_t)-1 ? count - 1 : (maxc < count - 1 ? maxc : count - 1);
    if ((size_t)need > lim && maxc != (size_t)-1 && maxc >= count) { if (wide) *(wch*)buf = 0; else *(char*)buf = 0; t_errno = 34; RET(c, -1); return; }
    sprintf_common(c->rcx | 2, buf, lim + 1, fmt, ap, wide);
    RET(c, (size_t)need > lim ? (uint32_t)-1 : (uint32_t)need);
}
static void h___stdio_common_vsnprintf_s(y0_ctx* c) { snprintf_s_common(c, 0); }
static void h___stdio_common_vsnwprintf_s(y0_ctx* c) { snprintf_s_common(c, 1); }
static void fprintf_common(y0_ctx* c, int wide, int ap_idx) {
    cfile* f = CF(c->rdx);
    sink s = { wide, NULL, NULL, 0, 0, f };
    fmtsrc fs = { (const uint8_t*)c->r8, wide };
    RET(c, (uint32_t)(int32_t)vformat(&s, c->rcx, &fs, (uint64_t*)ARG(c, ap_idx)));
}
static void h___stdio_common_vfprintf(y0_ctx* c) { fprintf_common(c, 0, 4); }
static uint64_t* home_args(y0_ctx* c, int fixed) {
    uint64_t* h = (uint64_t*)(c->rsp + 8);
    h[0] = c->rcx; h[1] = c->rdx; h[2] = c->r8; h[3] = c->r9;
    return h + fixed;
}
#define MSVCRT_OPTS 0x1d
static int64_t legacy_file(y0_ctx* c, cfile* f, const void* fmt, uint64_t* ap, int wide) {
    sink s = { wide, NULL, NULL, 0, 0, f };
    fmtsrc fs = { fmt, wide };
    return vformat(&s, MSVCRT_OPTS, &fs, ap);
}
static void h_fprintf(y0_ctx* c) { uint64_t* ap = home_args(c, 2); RET(c, (uint32_t)(int32_t)legacy_file(c, CF(c->rcx), (const void*)c->rdx, ap, 0)); }
static void h_fwprintf(y0_ctx* c) { uint64_t* ap = home_args(c, 2); RET(c, (uint32_t)(int32_t)legacy_file(c, CF(c->rcx), (const void*)c->rdx, ap, 1)); }
static void h_printf(y0_ctx* c) { uint64_t* ap = home_args(c, 1); pthread_once(&std_once, std_init); RET(c, (uint32_t)(int32_t)legacy_file(c, &stdf[1], (const void*)c->rcx, ap, 0)); }
static void h_wprintf(y0_ctx* c) { uint64_t* ap = home_args(c, 1); pthread_once(&std_once, std_init); RET(c, (uint32_t)(int32_t)legacy_file(c, &stdf[1], (const void*)c->rcx, ap, 1)); }
static void h_vfprintf(y0_ctx* c) { RET(c, (uint32_t)(int32_t)legacy_file(c, CF(c->rcx), (const void*)c->rdx, (uint64_t*)c->r8, 0)); }
static void h_vfwprintf(y0_ctx* c) { RET(c, (uint32_t)(int32_t)legacy_file(c, CF(c->rcx), (const void*)c->rdx, (uint64_t*)c->r8, 1)); }
static void h_vprintf(y0_ctx* c) { pthread_once(&std_once, std_init); RET(c, (uint32_t)(int32_t)legacy_file(c, &stdf[1], (const void*)c->rcx, (uint64_t*)c->rdx, 0)); }
static void h_sprintf(y0_ctx* c) { uint64_t* ap = home_args(c, 2); RET(c, (uint32_t)(int32_t)sprintf_common(MSVCRT_OPTS, (void*)c->rcx, SIZE_MAX / 4, (const void*)c->rdx, ap, 0)); }
static void h_swprintf(y0_ctx* c) { uint64_t* ap = home_args(c, 2); RET(c, (uint32_t)(int32_t)sprintf_common(MSVCRT_OPTS, (void*)c->rcx, SIZE_MAX / 8, (const void*)c->rdx, ap, 1)); }
static void h__snprintf(y0_ctx* c) { uint64_t* ap = home_args(c, 3); RET(c, (uint32_t)(int32_t)sprintf_common(MSVCRT_OPTS, (void*)c->rcx, (size_t)c->rdx, (const void*)c->r8, ap, 0)); }
static void h__snwprintf(y0_ctx* c) { uint64_t* ap = home_args(c, 3); RET(c, (uint32_t)(int32_t)sprintf_common(MSVCRT_OPTS, (void*)c->rcx, (size_t)c->rdx, (const void*)c->r8, ap, 1)); }
static void h_vsprintf(y0_ctx* c) { RET(c, (uint32_t)(int32_t)sprintf_common(MSVCRT_OPTS, (void*)c->rcx, SIZE_MAX / 4, (const void*)c->rdx, (uint64_t*)c->r8, 0)); }
static void h__vsnprintf(y0_ctx* c) { RET(c, (uint32_t)(int32_t)sprintf_common(MSVCRT_OPTS, (void*)c->rcx, (size_t)c->rdx, (const void*)c->r8, (uint64_t*)c->r9, 0)); }
static void h__vsnwprintf(y0_ctx* c) { RET(c, (uint32_t)(int32_t)sprintf_common(MSVCRT_OPTS, (void*)c->rcx, (size_t)c->rdx, (const void*)c->r8, (uint64_t*)c->r9, 1)); }
static void h__vscprintf(y0_ctx* c) { RET(c, (uint32_t)(int32_t)sprintf_common(MSVCRT_OPTS, NULL, 0, (const void*)c->rcx, (uint64_t*)c->rdx, 0)); }
static void h__scprintf(y0_ctx* c) { uint64_t* ap = home_args(c, 1); RET(c, (uint32_t)(int32_t)sprintf_common(MSVCRT_OPTS, NULL, 0, (const void*)c->rcx, ap, 0)); }
static void h___stdio_common_vfwprintf(y0_ctx* c) { fprintf_common(c, 1, 4); }
static void h___stdio_common_vfprintf_s(y0_ctx* c) { fprintf_common(c, 0, 4); }
static void h___stdio_common_vfwprintf_s(y0_ctx* c) { fprintf_common(c, 1, 4); }
static void h___stdio_common_vfprintf_p(y0_ctx* c) { fprintf_common(c, 0, 4); }
static void h__set_printf_count_output(y0_ctx* c) { RET(c, 0); }
static void h__get_printf_count_output(y0_ctx* c) { RET(c, 0); }

typedef struct { const uint8_t* p; int wide; size_t pos, lim; cfile* f; int pend; } scansrc;
static int sget(scansrc* s) {
    if (s->pos >= s->lim) { s->pos++; return EOF; }
    int ch;
    if (s->f) {
        if (s->pend != EOF - 1) { ch = s->pend; s->pend = EOF - 1; }
        else ch = cf_getc(s->f);
        if (ch == EOF) { s->pos++; return EOF; }
    } else {
        ch = s->wide ? ((const wch*)s->p)[s->pos] : s->p[s->pos];
        if (!ch) { s->pos++; return EOF; }
    }
    s->pos++;
    return ch;
}
static void sunget(scansrc* s, int ch) {
    s->pos--;
    if (ch == EOF) return;
    if (s->f) s->pend = ch;
}
static int is_ws(int ch) { return ch == ' ' || (ch >= 9 && ch <= 13); }
static int dig_val(int ch) {
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'z') return ch - 'a' + 10;
    if (ch >= 'A' && ch <= 'Z') return ch - 'A' + 10;
    return 99;
}
static int64_t vscan(scansrc* src, uint64_t opts, fmtsrc* f, uint64_t* ap) {
    int assigned = 0, any = 0;
    int secure = (opts & 1) != 0;
    for (size_t i = 0;;) {
        uint32_t fc = fat(f, i);
        if (!fc) break;
        if (is_ws((int)fc)) {
            while (is_ws((int)fat(f, i))) i++;
            int ch;
            while ((ch = sget(src)) != EOF && is_ws(ch)) {}
            sunget(src, ch);
            continue;
        }
        if (fc != '%' || fat(f, i + 1) == '%') {
            if (fc == '%') { i++; int ch; while ((ch = sget(src)) != EOF && is_ws(ch)) {} if (ch != '%') { sunget(src, ch); goto done; } i++; continue; }
            int ch = sget(src);
            if (ch != (int)fc) { sunget(src, ch); if (ch == EOF && !any) return EOF; goto done; }
            i++;
            continue;
        }
        i++;
        int skip = 0, width = 0, size = 4, wchar_arg = -1;
        if (fat(f, i) == '*') { skip = 1; i++; }
        while (fat(f, i) >= '0' && fat(f, i) <= '9') width = width * 10 + (int)(fat(f, i++) - '0');
        for (;;) {
            uint32_t q = fat(f, i);
            if (q == 'h') { i++; if (fat(f, i) == 'h') { i++; size = 1; } else { size = 2; wchar_arg = 0; } }
            else if (q == 'l') { i++; if (fat(f, i) == 'l') { i++; size = 8; } else { size = 5; wchar_arg = 1; } }
            else if (q == 'L' || q == 'j' || q == 'z' || q == 't') { i++; size = 8; }
            else if (q == 'w') { i++; wchar_arg = 1; }
            else if (q == 'I') {
                if (fat(f, i + 1) == '6' && fat(f, i + 2) == '4') { i += 3; size = 8; }
                else if (fat(f, i + 1) == '3' && fat(f, i + 2) == '2') { i += 3; size = 4; }
                else { i++; size = 8; }
            } else break;
        }
        uint32_t conv = fat(f, i++);
        if (!conv) break;
        if (conv != 'c' && conv != '[' && conv != 'n' && conv != 'C') {
            int ch;
            while ((ch = sget(src)) != EOF && is_ws(ch)) {}
            if (ch == EOF) { if (!any) return EOF; goto done; }
            sunget(src, ch);
        }
        if (!width) width = (conv == 'c' || conv == 'C') ? 1 : INT_MAX;
        switch (conv) {
        case 'n':
            if (!skip) { uint64_t d = *ap++; int64_t v = (int64_t)src->pos; if (size == 8) *(int64_t*)d = v; else if (size == 2) *(int16_t*)d = (int16_t)v; else if (size == 1) *(int8_t*)d = (int8_t)v; else *(int32_t*)d = (int32_t)v; }
            continue;
        case 'd': case 'i': case 'u': case 'o': case 'x': case 'X': case 'p': {
            int base = conv == 'o' ? 8 : (conv == 'x' || conv == 'X' || conv == 'p') ? 16 : conv == 'i' ? 0 : 10;
            if (conv == 'p') size = 8;
            int neg = 0, n = 0, ch = sget(src);
            if ((ch == '-' || ch == '+') && n < width) { neg = ch == '-'; n++; ch = sget(src); }
            uint64_t v = 0;
            int digits = 0;
            if ((base == 0 || base == 16) && ch == '0' && n < width) {
                n++;
                digits = 1;
                ch = sget(src);
                if ((ch == 'x' || ch == 'X') && n < width) { base = 16; n++; ch = sget(src); digits = 0; }
                else if (base == 0) base = 8;
            }
            if (!base) base = 10;
            while (ch != EOF && n < width && dig_val(ch) < base) { v = v * (uint64_t)base + (uint64_t)dig_val(ch); digits++; n++; ch = sget(src); }
            sunget(src, ch);
            if (!digits) goto done;
            any = 1;
            if (neg) v = 0 - v;
            if (!skip) {
                uint64_t d = *ap++;
                if (size == 8) *(uint64_t*)d = v;
                else if (size == 2) *(uint16_t*)d = (uint16_t)v;
                else if (size == 1) *(uint8_t*)d = (uint8_t)v;
                else *(uint32_t*)d = (uint32_t)v;
                assigned++;
            }
            continue;
        }
        case 'e': case 'E': case 'f': case 'F': case 'g': case 'G': case 'a': case 'A': {
            char b[512];
            int n = 0, ch = sget(src);
            while (ch != EOF && n < width && n < 510) {
                int ok = isdigit(ch) || ch == '.' || ((ch == '-' || ch == '+') && (n == 0 || b[n - 1] == 'e' || b[n - 1] == 'E' || b[n - 1] == 'p' || b[n - 1] == 'P'))
                         || strchr("eExXpPabcdefABCDEFinftyINFTYNnAa", ch);
                if (!ok) break;
                b[n++] = (char)ch;
                ch = sget(src);
            }
            b[n] = 0;
            char* end;
            double v = strtod(b, &end);
            int used = (int)(end - b);
            sunget(src, ch);
            for (int k = n - 1; k >= used; k--) { if (src->f) { src->pos--; if (k == n - 1) {} } else src->pos--; }
            if (src->f && used < n) src->pend = EOF - 1;
            if (!used) goto done;
            any = 1;
            if (!skip) {
                uint64_t d = *ap++;
                if (size == 5 || size == 8) *(double*)d = v; else *(float*)d = (float)v;
                assigned++;
            }
            continue;
        }
        case 's': case 'S': case 'c': case 'C': case '[': {
            int w = (conv == 'S' || conv == 'C') ? !f->wide : (wchar_arg >= 0 ? wchar_arg : f->wide);
            uint8_t set[256] = { 0 };
            int inv = 0;
            if (conv == '[') {
                if (fat(f, i) == '^') { inv = 1; i++; }
                if (fat(f, i) == ']') { set[']'] = 1; i++; }
                while (fat(f, i) && fat(f, i) != ']') {
                    uint32_t a = fat(f, i);
                    if (fat(f, i + 1) == '-' && fat(f, i + 2) && fat(f, i + 2) != ']') {
                        uint32_t b2 = fat(f, i + 2);
                        for (uint32_t k = a; k <= b2 && k < 256; k++) set[k] = 1;
                        i += 3;
                    } else { if (a < 256) set[a] = 1; i++; }
                }
                if (fat(f, i) == ']') i++;
            }
            uint64_t d = skip ? 0 : *ap++;
            uint32_t cap = UINT32_MAX;
            if (!skip && secure) cap = (uint32_t)*ap++;
            int n = 0, ch;
            uint32_t o = 0;
            while (n < width && (ch = sget(src)) != EOF) {
                int stop = conv == 's' || conv == 'S' ? is_ws(ch) : conv == '[' ? (ch < 256 ? (set[ch] == inv) : !inv) : 0;
                if (stop) { sunget(src, ch); break; }
                n++;
                if (d) {
                    if (o + 1 > cap) { if (w) *(wch*)d = 0; else *(char*)d = 0; goto done; }
                    if (w) ((wch*)d)[o++] = (wch)ch; else ((char*)d)[o++] = (char)ch;
                }
            }
            if (!n) { if (!any && sget(src) == EOF) return EOF; goto done; }
            if (n < width && (conv == 'c' || conv == 'C')) goto done;
            any = 1;
            if (d && conv != 'c' && conv != 'C') {
                if (o + 1 > cap) { if (w) *(wch*)d = 0; else *(char*)d = 0; goto done; }
                if (w) ((wch*)d)[o] = 0; else ((char*)d)[o] = 0;
            }
            if (d) assigned++;
            continue;
        }
        default: goto done;
        }
    }
done:
    return assigned;
}
static void h___stdio_common_vsscanf(y0_ctx* c) {
    scansrc s = { (const uint8_t*)c->rdx, 0, 0, (size_t)c->r8, NULL, EOF - 1 };
    fmtsrc f = { (const uint8_t*)c->r9, 0 };
    if (!c->rdx || !c->r9) { t_errno = 22; RET(c, (uint32_t)EOF); return; }
    RET(c, (uint32_t)(int32_t)vscan(&s, c->rcx, &f, (uint64_t*)ARG(c, 5)));
}
static void h___stdio_common_vswscanf(y0_ctx* c) {
    scansrc s = { (const uint8_t*)c->rdx, 1, 0, (size_t)c->r8, NULL, EOF - 1 };
    fmtsrc f = { (const uint8_t*)c->r9, 1 };
    if (!c->rdx || !c->r9) { t_errno = 22; RET(c, (uint32_t)EOF); return; }
    RET(c, (uint32_t)(int32_t)vscan(&s, c->rcx, &f, (uint64_t*)ARG(c, 5)));
}
static void fscan_common(y0_ctx* c, int wide) {
    cfile* cf = CF(c->rdx);
    scansrc s = { NULL, 0, 0, SIZE_MAX, cf, EOF - 1 };
    fmtsrc f = { (const uint8_t*)c->r8, wide };
    int64_t r = vscan(&s, c->rcx, &f, (uint64_t*)ARG(c, 4));
    if (s.pend != EOF - 1) { cf->ungot = s.pend; cf->eof = 0; }
    RET(c, (uint32_t)(int32_t)r);
}
static void h___stdio_common_vfscanf(y0_ctx* c) { fscan_common(c, 0); }
static void h___stdio_common_vfwscanf(y0_ctx* c) { fscan_common(c, 1); }
static int64_t legacy_sscanf(const void* buf, const void* fmt, uint64_t* ap, int wide) {
    scansrc sc = { buf, wide, 0, SIZE_MAX, NULL, EOF - 1 };
    fmtsrc f = { fmt, wide };
    return vscan(&sc, 0, &f, ap);
}
static void h_sscanf(y0_ctx* c) { uint64_t* ap = home_args(c, 2); RET(c, (uint32_t)(int32_t)legacy_sscanf((const void*)c->rcx, (const void*)c->rdx, ap, 0)); }
static void h_swscanf(y0_ctx* c) { uint64_t* ap = home_args(c, 2); RET(c, (uint32_t)(int32_t)legacy_sscanf((const void*)c->rcx, (const void*)c->rdx, ap, 1)); }
static void h_fscanf(y0_ctx* c) {
    uint64_t* ap = home_args(c, 2);
    cfile* cf = CF(c->rcx);
    scansrc sc = { NULL, 0, 0, SIZE_MAX, cf, EOF - 1 };
    fmtsrc f = { (const void*)c->rdx, 0 };
    int64_t r = vscan(&sc, 0, &f, ap);
    if (sc.pend != EOF - 1) { cf->ungot = sc.pend; cf->eof = 0; }
    RET(c, (uint32_t)(int32_t)r);
}

static void h_fputwc(y0_ctx* c) {
    sink s = { 1, NULL, NULL, 0, 0, CF(c->rdx) };
    put_unit(&s, (wch)c->rcx);
    RET(c, (uint16_t)c->rcx);
}
static void h_putwchar(y0_ctx* c) { pthread_once(&std_once, std_init); sink s = { 1, NULL, NULL, 0, 0, &stdf[1] }; put_unit(&s, (wch)c->rcx); RET(c, (uint16_t)c->rcx); }
static void h_fputws(y0_ctx* c) {
    sink s = { 1, NULL, NULL, 0, 0, CF(c->rdx) };
    const wch* w = (const wch*)c->rcx;
    put_wide(&s, w, wlen(w));
    RET(c, 0);
}
static void h__putws(y0_ctx* c) { pthread_once(&std_once, std_init); sink s = { 1, NULL, NULL, 0, 0, &stdf[1] }; const wch* w = (const wch*)c->rcx; put_wide(&s, w, wlen(w)); put_unit(&s, '\n'); RET(c, 0); }
static int cf_getwc(cfile* f) {
    int ch = cf_getc(f);
    if (ch == EOF) return 0xffff;
    if (ch < 0x80) return ch;
    char b[1] = { (char)ch };
    wch w = '?';
    k32_a2w(b, 1, &w, 1);
    return w;
}
static void h_fgetwc(y0_ctx* c) { RET(c, (uint32_t)cf_getwc(CF(c->rcx))); }
static void h_getwchar(y0_ctx* c) { pthread_once(&std_once, std_init); RET(c, (uint32_t)cf_getwc(&stdf[0])); }
static void h_ungetwc(y0_ctx* c) { c->rdx = c->rdx; uint64_t ch = c->rcx; c->rcx = ch == 0xffff ? (uint64_t)EOF : (ch & 0xff); h_ungetc(c); RET(c, ch); }
static void h_fgetws(y0_ctx* c) {
    wch* b = (wch*)c->rcx;
    int n = (int)c->rdx, i = 0;
    cfile* f = CF(c->r8);
    if (!b || n <= 0) { RET(c, 0); return; }
    while (i < n - 1) { int ch = cf_getwc(f); if (ch == 0xffff) break; b[i++] = (wch)ch; if (ch == '\n') break; }
    if (!i) { RET(c, 0); return; }
    b[i] = 0;
    RET(c, b);
}
static void h_perror(y0_ctx* c) {
    const char* s = (const char*)c->rcx;
    if (s && *s) fprintf(stderr, "%s: %s\n", s, err_text(t_errno));
    else fprintf(stderr, "%s\n", err_text(t_errno));
}

#define S1(n, T) static void h_##n(y0_ctx* c) { RET(c, n((T)c->rcx)); }
#define S2(n, A, B) static void h_##n(y0_ctx* c) { RET(c, n((A)c->rcx, (B)c->rdx)); }
#define S3(n, A, B, C) static void h_##n(y0_ctx* c) { RET(c, n((A)c->rcx, (B)c->rdx, (C)c->r8)); }
typedef const char* cs;
typedef char* ms;
S3(memcpy, void*, const void*, size_t) S3(memmove, void*, const void*, size_t) S3(memchr, const void*, int, size_t)
S1(strlen, cs) S2(strnlen, cs, size_t) S2(strcpy, ms, cs) S3(strncpy, ms, cs, size_t) S2(strcat, ms, cs) S3(strncat, ms, cs, size_t)
S2(strchr, cs, int) S2(strrchr, cs, int) S2(strstr, cs, cs) S2(strspn, cs, cs) S2(strcspn, cs, cs) S2(strpbrk, cs, cs)
static void h_memset(y0_ctx* c) { RET(c, memset((void*)c->rcx, (int)c->rdx, (size_t)c->r8)); }
static void h_memcmp(y0_ctx* c) { RET(c, (uint32_t)memcmp((const void*)c->rcx, (const void*)c->rdx, (size_t)c->r8)); }
static void h_strcmp(y0_ctx* c) { RET(c, (uint32_t)strcmp((cs)c->rcx, (cs)c->rdx)); }
static void h_strncmp(y0_ctx* c) { RET(c, (uint32_t)strncmp((cs)c->rcx, (cs)c->rdx, (size_t)c->r8)); }
static void h_strcoll(y0_ctx* c) { h_strcmp(c); }
static void h__stricoll(y0_ctx* c) { RET(c, (uint32_t)strcasecmp((cs)c->rcx, (cs)c->rdx)); }
static void h_strxfrm(y0_ctx* c) { size_t n = strlen((cs)c->rdx); if (c->rcx && n < c->r8) memcpy((void*)c->rcx, (cs)c->rdx, n + 1); RET(c, n); }
static void h__stricmp(y0_ctx* c) { RET(c, (uint32_t)strcasecmp((cs)c->rcx, (cs)c->rdx)); }
static void h__strnicmp(y0_ctx* c) { RET(c, (uint32_t)strncasecmp((cs)c->rcx, (cs)c->rdx, (size_t)c->r8)); }
static void h__strdup(y0_ctx* c) { RET(c, c->rcx ? strdup((cs)c->rcx) : NULL); }
static void h__strlwr(y0_ctx* c) { for (char* p = (char*)c->rcx; p && *p; p++) *p = (char)tolower((uint8_t)*p); RET(c, c->rcx); }
static void h__strupr(y0_ctx* c) { for (char* p = (char*)c->rcx; p && *p; p++) *p = (char)toupper((uint8_t)*p); RET(c, c->rcx); }
static void h__strlwr_s(y0_ctx* c) { h__strlwr(c); RET(c, 0); }
static void h__strupr_s(y0_ctx* c) { h__strupr(c); RET(c, 0); }
static void h__strrev(y0_ctx* c) { char* s = (char*)c->rcx; size_t n = strlen(s); for (size_t i = 0; i < n / 2; i++) { char t = s[i]; s[i] = s[n - 1 - i]; s[n - 1 - i] = t; } RET(c, s); }
static void h__strset(y0_ctx* c) { for (char* p = (char*)c->rcx; *p; p++) *p = (char)c->rdx; RET(c, c->rcx); }
static void h__strnset(y0_ctx* c) { char* p = (char*)c->rcx; for (size_t i = 0; i < c->r8 && p[i]; i++) p[i] = (char)c->rdx; RET(c, c->rcx); }
static __thread char* tok_save;
static void h_strtok(y0_ctx* c) { RET(c, strtok_r((char*)c->rcx, (cs)c->rdx, &tok_save)); }
static void h_strtok_s(y0_ctx* c) { RET(c, strtok_r((char*)c->rcx, (cs)c->rdx, (char**)c->r8)); }
static int copy_s(char* d, size_t dsz, const char* s, size_t n) {
    if (!d || !dsz) return 22;
    if (!s) { d[0] = 0; return 22; }
    size_t l = strnlen(s, n);
    if (l >= dsz) { d[0] = 0; return 34; }
    memcpy(d, s, l);
    d[l] = 0;
    return 0;
}
static void h_strcpy_s(y0_ctx* c) { RET(c, copy_s((char*)c->rcx, (size_t)c->rdx, (cs)c->r8, SIZE_MAX)); }
static void h_strncpy_s(y0_ctx* c) {
    char* d = (char*)c->rcx;
    size_t dsz = (size_t)c->rdx, n = (size_t)c->r9;
    const char* s = (cs)c->r8;
    if (n == (size_t)-1 && d && dsz && s) { size_t l = strnlen(s, dsz - 1); memcpy(d, s, l); d[l] = 0; RET(c, strlen(s) >= dsz ? 80 : 0); return; }
    if (!n && d && dsz) { d[0] = 0; RET(c, 0); return; }
    RET(c, copy_s(d, dsz, s, n));
}
static void h_strcat_s(y0_ctx* c) {
    char* d = (char*)c->rcx;
    size_t dsz = (size_t)c->rdx;
    if (!d || !dsz) { RET(c, 22); return; }
    size_t l = strnlen(d, dsz);
    if (l == dsz) { d[0] = 0; RET(c, 22); return; }
    RET(c, copy_s(d + l, dsz - l, (cs)c->r8, SIZE_MAX) == 34 ? (d[0] = 0, 34) : 0);
}
static void h_strncat_s(y0_ctx* c) {
    char* d = (char*)c->rcx;
    size_t dsz = (size_t)c->rdx, n = (size_t)c->r9;
    if (!d || !dsz) { RET(c, 22); return; }
    size_t l = strnlen(d, dsz);
    if (l == dsz) { d[0] = 0; RET(c, 22); return; }
    const char* s = (cs)c->r8;
    size_t sl = strnlen(s, n);
    if (n == (size_t)-1 && l + sl >= dsz) { sl = dsz - l - 1; memcpy(d + l, s, sl); d[l + sl] = 0; RET(c, 80); return; }
    if (l + sl >= dsz) { d[0] = 0; RET(c, 34); return; }
    memcpy(d + l, s, sl);
    d[l + sl] = 0;
    RET(c, 0);
}
static void h_memcpy_s(y0_ctx* c) {
    if (!c->r9) { RET(c, 0); return; }
    if (!c->rcx) { RET(c, 22); return; }
    if (!c->r8 || c->rdx < c->r9) { memset((void*)c->rcx, 0, (size_t)c->rdx); RET(c, c->r8 ? 34 : 22); return; }
    memcpy((void*)c->rcx, (const void*)c->r8, (size_t)c->r9);
    RET(c, 0);
}
static void h_memmove_s(y0_ctx* c) {
    if (!c->r9) { RET(c, 0); return; }
    if (!c->rcx || !c->r8) { RET(c, 22); return; }
    if (c->rdx < c->r9) { RET(c, 34); return; }
    memmove((void*)c->rcx, (const void*)c->r8, (size_t)c->r9);
    RET(c, 0);
}

static uint16_t ctab[257];
static uint16_t* ct(void) {
    if (!ctab[1 + 'A']) {
        for (int ch = 0; ch < 128; ch++) {
            uint16_t v = 0;
            if (isupper(ch)) v |= 1 | 0x100;
            if (islower(ch)) v |= 2 | 0x100;
            if (isdigit(ch)) v |= 4;
            if (isspace(ch)) v |= 8;
            if (ispunct(ch)) v |= 0x10;
            if (iscntrl(ch)) v |= 0x20;
            if (ch == ' ' || ch == '\t') v |= 0x40;
            if (isxdigit(ch)) v |= 0x80;
            ctab[1 + ch] = v;
        }
    }
    return ctab + 1;
}
static uint16_t ctype_of(int ch) { return ch >= -1 && ch < 256 ? ct()[ch] : 0; }
static void h___pctype_func(y0_ctx* c) { RET(c, ct()); }
static void h___pwctype_func(y0_ctx* c) { RET(c, ct()); }
static void h__isctype(y0_ctx* c) { RET(c, ctype_of((int)c->rcx) & (uint16_t)c->rdx); }
static void h__isctype_l(y0_ctx* c) { h__isctype(c); }
static uint32_t crt_cp;
static uint32_t crt_collate_cp(void);
static int mb_cur_max(void) { return crt_cp == 65001 ? 4 : crt_cp == 932 || crt_cp == 936 || crt_cp == 949 || crt_cp == 950 ? 2 : 1; }
static void h___ctype_get_mb_cur_max(y0_ctx* c) { RET(c, mb_cur_max()); }
static void h____mb_cur_max_func(y0_ctx* c) { RET(c, mb_cur_max()); }
static void h____lc_codepage_func(y0_ctx* c) { RET(c, crt_cp); }
static void h____lc_collate_cp_func(y0_ctx* c) { RET(c, crt_collate_cp()); }
#define CT(n, m) static void h_##n(y0_ctx* c) { RET(c, ctype_of((int)c->rcx) & (m)); }
CT(isalpha, 0x103) CT(isupper, 1) CT(islower, 2) CT(isdigit, 4) CT(isxdigit, 0x80) CT(isspace, 8) CT(ispunct, 0x10)
CT(isalnum, 0x107) CT(isprint, 0x157) CT(isgraph, 0x117) CT(iscntrl, 0x20) CT(isblank, 0x40)
static void h_toupper(y0_ctx* c) { int ch = (int)c->rcx; RET(c, (uint32_t)(ch >= 'a' && ch <= 'z' ? ch - 32 : ch)); }
static void h_tolower(y0_ctx* c) { int ch = (int)c->rcx; RET(c, (uint32_t)(ch >= 'A' && ch <= 'Z' ? ch + 32 : ch)); }
static void h__toupper(y0_ctx* c) { RET(c, (uint32_t)((int)c->rcx - 32)); }
static void h__tolower(y0_ctx* c) { RET(c, (uint32_t)((int)c->rcx + 32)); }
static void h___isascii(y0_ctx* c) { RET(c, (uint32_t)c->rcx < 0x80); }
static void h___toascii(y0_ctx* c) { RET(c, c->rcx & 0x7f); }
#define WCT(n, f) static void h_##n(y0_ctx* c) { RET(c, (uint32_t)(f((wint_t)(uint16_t)c->rcx) != 0)); }
WCT(iswalpha, iswalpha) WCT(iswupper, iswupper) WCT(iswlower, iswlower) WCT(iswdigit, iswdigit) WCT(iswxdigit, iswxdigit)
WCT(iswspace, iswspace) WCT(iswpunct, iswpunct) WCT(iswalnum, iswalnum) WCT(iswprint, iswprint) WCT(iswgraph, iswgraph)
WCT(iswcntrl, iswcntrl) WCT(iswblank, iswblank)
static void h_iswctype(y0_ctx* c) { int ch = (uint16_t)c->rcx; RET(c, ch < 256 ? ctype_of(ch) & (uint16_t)c->rdx : 0); }
static uint16_t wup(uint16_t ch) { return (uint16_t)towupper(ch); }
static uint16_t wlo(uint16_t ch) { return (uint16_t)towlower(ch); }
static void h_towupper(y0_ctx* c) { RET(c, wup((uint16_t)c->rcx)); }
static void h_towlower(y0_ctx* c) { RET(c, wlo((uint16_t)c->rcx)); }

static void h_wcslen(y0_ctx* c) { RET(c, wlen((const wch*)c->rcx)); }
static void h_wcsnlen(y0_ctx* c) { RET(c, wnlen((const wch*)c->rcx, (size_t)c->rdx)); }
static void h_wcscpy(y0_ctx* c) { wch* d = (wch*)c->rcx; const wch* s = (const wch*)c->rdx; size_t i = 0; while ((d[i] = s[i])) i++; RET(c, d); }
static void h_wcsncpy(y0_ctx* c) { wch* d = (wch*)c->rcx; const wch* s = (const wch*)c->rdx; size_t n = (size_t)c->r8, i = 0; for (; i < n && s[i]; i++) d[i] = s[i]; for (; i < n; i++) d[i] = 0; RET(c, d); }
static void h_wcscat(y0_ctx* c) { wch* d = (wch*)c->rcx; wch* e = d + wlen(d); const wch* s = (const wch*)c->rdx; while ((*e++ = *s++)) {} RET(c, d); }
static void h_wcsncat(y0_ctx* c) { wch* d = (wch*)c->rcx; wch* e = d + wlen(d); const wch* s = (const wch*)c->rdx; size_t n = (size_t)c->r8; while (n-- && *s) *e++ = *s++; *e = 0; RET(c, d); }
static int wcmp(const wch* a, const wch* b, size_t n, int ci) {
    for (size_t i = 0; i < n; i++) {
        uint16_t x = a[i], y = b[i];
        if (ci) { x = wlo(x); y = wlo(y); }
        if (x != y) return x < y ? -1 : 1;
        if (!x) return 0;
    }
    return 0;
}
static void h_wcscmp(y0_ctx* c) { RET(c, (uint32_t)wcmp((const wch*)c->rcx, (const wch*)c->rdx, SIZE_MAX, 0)); }
static void h_wcsncmp(y0_ctx* c) { RET(c, (uint32_t)wcmp((const wch*)c->rcx, (const wch*)c->rdx, (size_t)c->r8, 0)); }
static void h__wcsicmp(y0_ctx* c) { RET(c, (uint32_t)wcmp((const wch*)c->rcx, (const wch*)c->rdx, SIZE_MAX, 1)); }
static void h__wcsnicmp(y0_ctx* c) { RET(c, (uint32_t)wcmp((const wch*)c->rcx, (const wch*)c->rdx, (size_t)c->r8, 1)); }
static void h_wcscoll(y0_ctx* c) { h_wcscmp(c); }
static void h__wcsicoll(y0_ctx* c) { h__wcsicmp(c); }
static void h_wcschr(y0_ctx* c) { const wch* s = (const wch*)c->rcx; wch ch = (wch)c->rdx; for (;; s++) { if (*s == ch) { RET(c, s); return; } if (!*s) break; } RET(c, 0); }
static void h_wcsrchr(y0_ctx* c) { const wch* s = (const wch*)c->rcx; const wch* r = NULL; wch ch = (wch)c->rdx; for (;; s++) { if (*s == ch) r = s; if (!*s) break; } RET(c, r); }
static void h_wcsstr(y0_ctx* c) {
    const wch* h = (const wch*)c->rcx;
    const wch* n = (const wch*)c->rdx;
    size_t nl = wlen(n);
    if (!nl) { RET(c, h); return; }
    for (; *h; h++) if (!wcmp(h, n, nl, 0) || (wnlen(h, nl) == nl && !memcmp(h, n, nl * 2))) { RET(c, h); return; }
    RET(c, 0);
}
static int win(const wch* set, wch ch) { for (; *set; set++) if (*set == ch) return 1; return 0; }
static void h_wcsspn(y0_ctx* c) { const wch* s = (const wch*)c->rcx; size_t i = 0; while (s[i] && win((const wch*)c->rdx, s[i])) i++; RET(c, i); }
static void h_wcscspn(y0_ctx* c) { const wch* s = (const wch*)c->rcx; size_t i = 0; while (s[i] && !win((const wch*)c->rdx, s[i])) i++; RET(c, i); }
static void h_wcspbrk(y0_ctx* c) { const wch* s = (const wch*)c->rcx; for (; *s; s++) if (win((const wch*)c->rdx, *s)) { RET(c, s); return; } RET(c, 0); }
static wch* wtok(wch* s, const wch* d, wch** save) {
    if (!s) s = *save;
    if (!s) return NULL;
    while (*s && win(d, *s)) s++;
    if (!*s) { *save = NULL; return NULL; }
    wch* t = s;
    while (*s && !win(d, *s)) s++;
    if (*s) { *s = 0; *save = s + 1; } else *save = NULL;
    return t;
}
static __thread wch* wtok_save;
static void h_wcstok(y0_ctx* c) { RET(c, wtok((wch*)c->rcx, (const wch*)c->rdx, c->r8 ? (wch**)c->r8 : &wtok_save)); }
static void h_wcstok_s(y0_ctx* c) { RET(c, wtok((wch*)c->rcx, (const wch*)c->rdx, (wch**)c->r8)); }
static void h__wcsdup(y0_ctx* c) { const wch* s = (const wch*)c->rcx; if (!s) { RET(c, 0); return; } size_t n = (wlen(s) + 1) * 2; wch* d = malloc(n); memcpy(d, s, n); RET(c, d); }
static void h__wcslwr(y0_ctx* c) { for (wch* p = (wch*)c->rcx; p && *p; p++) *p = wlo(*p); RET(c, c->rcx); }
static void h__wcsupr(y0_ctx* c) { for (wch* p = (wch*)c->rcx; p && *p; p++) *p = wup(*p); RET(c, c->rcx); }
static void h__wcslwr_s(y0_ctx* c) { h__wcslwr(c); RET(c, 0); }
static void h__wcsupr_s(y0_ctx* c) { h__wcsupr(c); RET(c, 0); }
static int wcopy_s(wch* d, size_t dsz, const wch* s, size_t n) {
    if (!d || !dsz) return 22;
    if (!s) { d[0] = 0; return 22; }
    size_t l = wnlen(s, n);
    if (l >= dsz) { d[0] = 0; return 34; }
    memcpy(d, s, l * 2);
    d[l] = 0;
    return 0;
}
static void h_wcscpy_s(y0_ctx* c) { RET(c, wcopy_s((wch*)c->rcx, (size_t)c->rdx, (const wch*)c->r8, SIZE_MAX)); }
static void h_wcsncpy_s(y0_ctx* c) {
    wch* d = (wch*)c->rcx;
    size_t dsz = (size_t)c->rdx, n = (size_t)c->r9;
    const wch* s = (const wch*)c->r8;
    if (n == (size_t)-1 && d && dsz && s) { size_t l = wnlen(s, dsz - 1); memcpy(d, s, l * 2); d[l] = 0; RET(c, wlen(s) >= dsz ? 80 : 0); return; }
    if (!n && d && dsz) { d[0] = 0; RET(c, 0); return; }
    RET(c, wcopy_s(d, dsz, s, n));
}
static void h_wcscat_s(y0_ctx* c) {
    wch* d = (wch*)c->rcx;
    size_t dsz = (size_t)c->rdx;
    if (!d || !dsz) { RET(c, 22); return; }
    size_t l = wnlen(d, dsz);
    if (l == dsz) { d[0] = 0; RET(c, 22); return; }
    int r = wcopy_s(d + l, dsz - l, (const wch*)c->r8, SIZE_MAX);
    if (r) d[0] = 0;
    RET(c, r);
}
static void h_wcsncat_s(y0_ctx* c) {
    wch* d = (wch*)c->rcx;
    size_t dsz = (size_t)c->rdx, n = (size_t)c->r9;
    if (!d || !dsz) { RET(c, 22); return; }
    size_t l = wnlen(d, dsz);
    if (l == dsz) { d[0] = 0; RET(c, 22); return; }
    const wch* s = (const wch*)c->r8;
    size_t sl = wnlen(s, n);
    if (n == (size_t)-1 && l + sl >= dsz) { sl = dsz - l - 1; memcpy(d + l, s, sl * 2); d[l + sl] = 0; RET(c, 80); return; }
    if (l + sl >= dsz) { d[0] = 0; RET(c, 34); return; }
    memcpy(d + l, s, sl * 2);
    d[l + sl] = 0;
    RET(c, 0);
}
static void h_wmemcpy(y0_ctx* c) { RET(c, memcpy((void*)c->rcx, (const void*)c->rdx, (size_t)c->r8 * 2)); }
static void h_wmemmove(y0_ctx* c) { RET(c, memmove((void*)c->rcx, (const void*)c->rdx, (size_t)c->r8 * 2)); }
static void h_wmemset(y0_ctx* c) { wch* d = (wch*)c->rcx; for (size_t i = 0; i < c->r8; i++) d[i] = (wch)c->rdx; RET(c, d); }
static void h_wmemcmp(y0_ctx* c) { const wch* a = (const wch*)c->rcx; const wch* b = (const wch*)c->rdx; for (size_t i = 0; i < c->r8; i++) if (a[i] != b[i]) { RET(c, a[i] < b[i] ? (uint32_t)-1 : 1); return; } RET(c, 0); }
static void h_wmemchr(y0_ctx* c) { const wch* a = (const wch*)c->rcx; for (size_t i = 0; i < c->r8; i++) if (a[i] == (wch)c->rdx) { RET(c, a + i); return; } RET(c, 0); }
static size_t w2tmp(const wch* w, char* out, size_t cap) {
    size_t i = 0;
    for (; w[i] && i < cap - 1; i++) out[i] = w[i] < 0x80 ? (char)w[i] : '\x7f';
    out[i] = 0;
    return i;
}

static int64_t parse_int(const char* s, char** end, int base, int bits, int sgn) {
    const char* p = s;
    while (isspace((uint8_t)*p)) p++;
    int neg = 0;
    if (*p == '+' || *p == '-') neg = *p++ == '-';
    errno = 0;
    char* e;
    uint64_t m = strtoull(p, &e, base);
    if (e == p) { if (end) *end = (char*)s; return 0; }
    if (end) *end = e;
    int range = errno == ERANGE;
    uint64_t lim = sgn ? (bits == 64 ? (uint64_t)INT64_MAX : (uint64_t)INT32_MAX) + (neg ? 1 : 0) : (bits == 64 ? UINT64_MAX : UINT32_MAX);
    if (range || m > lim) {
        t_errno = 34;
        if (sgn) return neg ? (bits == 64 ? INT64_MIN : INT32_MIN) : (bits == 64 ? INT64_MAX : INT32_MAX);
        return bits == 64 ? (int64_t)UINT64_MAX : (int64_t)UINT32_MAX;
    }
    uint64_t v = neg ? 0 - m : m;
    if (!sgn && bits == 32) v &= 0xffffffffu;
    return (int64_t)v;
}
static void h_strtol(y0_ctx* c) { RET(c, (uint32_t)(int32_t)parse_int((cs)c->rcx, (char**)c->rdx, (int)c->r8, 32, 1)); }
static void h_strtoul(y0_ctx* c) { RET(c, (uint32_t)parse_int((cs)c->rcx, (char**)c->rdx, (int)c->r8, 32, 0)); }
static void h_strtoll(y0_ctx* c) { RET(c, parse_int((cs)c->rcx, (char**)c->rdx, (int)c->r8, 64, 1)); }
static void h_strtoull(y0_ctx* c) { RET(c, parse_int((cs)c->rcx, (char**)c->rdx, (int)c->r8, 64, 0)); }
static void h__strtoi64(y0_ctx* c) { h_strtoll(c); }
static void h__strtoui64(y0_ctx* c) { h_strtoull(c); }
static void h_strtoimax(y0_ctx* c) { h_strtoll(c); }
static void h_strtoumax(y0_ctx* c) { h_strtoull(c); }
static void h_atoi(y0_ctx* c) { RET(c, (uint32_t)(int32_t)parse_int((cs)c->rcx, NULL, 10, 32, 1)); }
static void h_atol(y0_ctx* c) { h_atoi(c); }
static void h_atoll(y0_ctx* c) { RET(c, parse_int((cs)c->rcx, NULL, 10, 64, 1)); }
static void h__atoi64(y0_ctx* c) { h_atoll(c); }
static const char* loc_num(const char* s, char* buf, size_t cap) {
    if (crt_dec == '.') return s;
    size_t i = 0;
    for (; s[i] && i + 1 < cap; i++) buf[i] = s[i] == '.' ? '#' : s[i] == crt_dec ? '.' : s[i];
    buf[i] = 0;
    return buf;
}
static double parse_dbl(const char* s, char** end) {
    char b[512];
    const char* p = loc_num(s, b, sizeof b);
    char* e;
    errno = 0;
    double v = strtod(p, &e);
    if (end) *end = (char*)s + (e - p);
    if (errno == ERANGE) t_errno = 34;
    return v;
}
static void h_strtod(y0_ctx* c) { RETD(c, parse_dbl((cs)c->rcx, (char**)c->rdx)); }
static void h_strtold(y0_ctx* c) { h_strtod(c); }
static void h_strtof(y0_ctx* c) {
    char b[512], *e;
    const char* p = loc_num((cs)c->rcx, b, sizeof b);
    errno = 0;
    float v = strtof(p, &e);
    if (c->rdx) *(char**)c->rdx = (char*)(cs)c->rcx + (e - p);
    if (errno == ERANGE) t_errno = 34;
    RETF(c, v);
}
static void h_atof(y0_ctx* c) { RETD(c, parse_dbl((cs)c->rcx, NULL)); }
static void h__atof_l(y0_ctx* c) { char d = crt_dec; crt_dec = '.'; h_atof(c); crt_dec = d; }
static void h__strtod_l(y0_ctx* c) { char d = crt_dec; crt_dec = '.'; h_strtod(c); crt_dec = d; }
static void wparse(y0_ctx* c, int kind) {
    char b[512];
    const wch* w = (const wch*)c->rcx;
    w2tmp(w, b, sizeof b);
    char* e = b;
    int64_t v = 0;
    double d = 0;
    if (kind == 0) v = (int32_t)parse_int(b, &e, (int)c->r8, 32, 1);
    else if (kind == 1) v = (uint32_t)parse_int(b, &e, (int)c->r8, 32, 0);
    else if (kind == 2) v = parse_int(b, &e, (int)c->r8, 64, 1);
    else if (kind == 3) v = parse_int(b, &e, (int)c->r8, 64, 0);
    else d = parse_dbl(b, &e);
    if (c->rdx) *(const wch**)c->rdx = w + (e - b);
    if (kind == 4) RETD(c, d);
    else RET(c, kind < 2 ? (uint64_t)(uint32_t)v : (uint64_t)v);
}
static void h_wcstol(y0_ctx* c) { wparse(c, 0); }
static void h_wcstoul(y0_ctx* c) { wparse(c, 1); }
static void h_wcstoll(y0_ctx* c) { wparse(c, 2); }
static void h_wcstoull(y0_ctx* c) { wparse(c, 3); }
static void h__wcstoi64(y0_ctx* c) { wparse(c, 2); }
static void h__wcstoui64(y0_ctx* c) { wparse(c, 3); }
static void h_wcstod(y0_ctx* c) { wparse(c, 4); }
static void h_wcstof(y0_ctx* c) { wparse(c, 4); RETF(c, c->xmm[0].g[0]); }
static void h__wtoi(y0_ctx* c) { c->rdx = 0; c->r8 = 10; wparse(c, 0); }
static void h__wtol(y0_ctx* c) { h__wtoi(c); }
static void h__wtoi64(y0_ctx* c) { c->rdx = 0; c->r8 = 10; wparse(c, 2); }
static void h__wtoll(y0_ctx* c) { h__wtoi64(c); }
static void h__wtof(y0_ctx* c) { c->rdx = 0; wparse(c, 4); }

static size_t to_radix(uint64_t v, int neg, int radix, char* out) {
    char t[72];
    int n = 0;
    if (radix < 2 || radix > 36) radix = 10;
    do { int d = (int)(v % (uint64_t)radix); t[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10); v /= (uint64_t)radix; } while (v);
    size_t o = 0;
    if (neg) out[o++] = '-';
    while (n) out[o++] = t[--n];
    out[o] = 0;
    return o;
}
static void itoa_any(y0_ctx* c, int64_t v, int is_signed, int bits, int wide, int secure) {
    int radix = (int)(secure ? c->r9 : c->r8);
    uint64_t m = bits == 32 ? (uint64_t)(uint32_t)v : (uint64_t)v;
    int neg = 0;
    if (is_signed && radix == 10 && v < 0) { neg = 1; m = 0 - (uint64_t)v; if (bits == 32) m &= 0xffffffffu; }
    char b[72];
    size_t n = to_radix(m, neg, radix, b);
    if (secure && n + 1 > c->r8) { if (c->rdx && c->r8) { if (wide) *(wch*)c->rdx = 0; else *(char*)c->rdx = 0; } RET(c, 34); return; }
    if (wide) { wch* w = (wch*)c->rdx; for (size_t i = 0; i <= n; i++) w[i] = (uint8_t)b[i]; }
    else memcpy((void*)c->rdx, b, n + 1);
    RET(c, secure ? 0 : c->rdx);
}
static void h__itoa(y0_ctx* c) { itoa_any(c, (int32_t)c->rcx, 1, 32, 0, 0); }
static void h__ltoa(y0_ctx* c) { itoa_any(c, (int32_t)c->rcx, 1, 32, 0, 0); }
static void h__ultoa(y0_ctx* c) { itoa_any(c, (uint32_t)c->rcx, 0, 32, 0, 0); }
static void h__i64toa(y0_ctx* c) { itoa_any(c, (int64_t)c->rcx, 1, 64, 0, 0); }
static void h__ui64toa(y0_ctx* c) { itoa_any(c, (int64_t)c->rcx, 0, 64, 0, 0); }
static void h__itow(y0_ctx* c) { itoa_any(c, (int32_t)c->rcx, 1, 32, 1, 0); }
static void h__ltow(y0_ctx* c) { itoa_any(c, (int32_t)c->rcx, 1, 32, 1, 0); }
static void h__ultow(y0_ctx* c) { itoa_any(c, (uint32_t)c->rcx, 0, 32, 1, 0); }
static void h__i64tow(y0_ctx* c) { itoa_any(c, (int64_t)c->rcx, 1, 64, 1, 0); }
static void h__ui64tow(y0_ctx* c) { itoa_any(c, (int64_t)c->rcx, 0, 64, 1, 0); }
static void h__itoa_s(y0_ctx* c) { itoa_any(c, (int32_t)c->rcx, 1, 32, 0, 1); }
static void h__ltoa_s(y0_ctx* c) { itoa_any(c, (int32_t)c->rcx, 1, 32, 0, 1); }
static void h__ultoa_s(y0_ctx* c) { itoa_any(c, (uint32_t)c->rcx, 0, 32, 0, 1); }
static void h__i64toa_s(y0_ctx* c) { itoa_any(c, (int64_t)c->rcx, 1, 64, 0, 1); }
static void h__ui64toa_s(y0_ctx* c) { itoa_any(c, (int64_t)c->rcx, 0, 64, 0, 1); }
static void h__itow_s(y0_ctx* c) { itoa_any(c, (int32_t)c->rcx, 1, 32, 1, 1); }
static void h__i64tow_s(y0_ctx* c) { itoa_any(c, (int64_t)c->rcx, 1, 64, 1, 1); }

int k32_cp_a2w(uint32_t cp, const char* s, int n, uint16_t* out, int cap);
int k32_cp_w2a(uint32_t cp, const uint16_t* s, int n, char* out, int cap);
int k32_cp_lead(uint32_t cp, uint8_t b);
static int crt_a2w(const char* s, int n, wch* out, int cap) {
    if (crt_cp) return k32_cp_a2w(crt_cp, s, n, out, cap);
    if (n < 0) n = (int)strlen(s) + 1;
    if (!out) return n;
    int k = n < cap ? n : cap;
    for (int i = 0; i < k; i++) out[i] = (uint8_t)s[i];
    return k;
}
static int crt_w2a(const wch* s, int n, char* out, int cap) {
    if (crt_cp) return k32_cp_w2a(crt_cp, s, n, out, cap);
    if (n < 0) n = (int)wlen(s) + 1;
    for (int i = 0; i < n; i++) if (s[i] > 255) return -1;
    if (!out) return n;
    int k = n < cap ? n : cap;
    for (int i = 0; i < k; i++) out[i] = (char)s[i];
    return k;
}
static int crt_mblen(const char* s, size_t n) {
    if (!n) return -1;
    uint8_t b = (uint8_t)s[0];
    if (!b) return 0;
    if (crt_cp == 65001) {
        int l = b < 0x80 ? 1 : b >= 0xc2 && b < 0xe0 ? 2 : b >= 0xe0 && b < 0xf0 ? 3 : b >= 0xf0 && b < 0xf5 ? 4 : -1;
        if (l < 0 || (size_t)l > n) return -1;
        for (int i = 1; i < l; i++) if (((uint8_t)s[i] & 0xc0) != 0x80) return -1;
        return l;
    }
    if (crt_cp && k32_cp_lead(crt_cp, b)) return n >= 2 && s[1] ? 2 : -1;
    return 1;
}
static void h_mbstowcs(y0_ctx* c) {
    const char* s = (cs)c->rdx;
    wch* d = (wch*)c->rcx;
    size_t n = (size_t)c->r8, l = strlen(s);
    int need = crt_a2w(s, (int)l, NULL, 0);
    if (!d) { RET(c, need); return; }
    wch* tmp = malloc(((size_t)need + 1) * 2);
    crt_a2w(s, (int)l, tmp, need);
    size_t k = (size_t)need < n ? (size_t)need : n;
    memcpy(d, tmp, k * 2);
    if (k < n) d[k] = 0;
    free(tmp);
    RET(c, k);
}
static void h_wcstombs(y0_ctx* c) {
    const wch* s = (const wch*)c->rdx;
    char* d = (char*)c->rcx;
    size_t n = (size_t)c->r8, l = wlen(s);
    int need = l ? crt_w2a(s, (int)l, NULL, 0) : 0;
    if (!d) { RET(c, need); return; }
    char* tmp = malloc((size_t)need + 1);
    if (l) crt_w2a(s, (int)l, tmp, need);
    size_t k = (size_t)need < n ? (size_t)need : n;
    memcpy(d, tmp, k);
    if (k < n) d[k] = 0;
    free(tmp);
    RET(c, k);
}
static void h_mbstowcs_s(y0_ctx* c) {
    size_t* ret = (size_t*)c->rcx;
    wch* d = (wch*)c->rdx;
    size_t dsz = (size_t)c->r8, cnt = (size_t)ARG(c, 4);
    const char* s = (cs)c->r9;
    size_t l = strnlen(s, cnt == (size_t)-1 ? SIZE_MAX : cnt);
    int need = l ? crt_a2w(s, (int)l, NULL, 0) : 0;
    if (ret) *ret = (size_t)need + 1;
    if (!d) { RET(c, 0); return; }
    if ((size_t)need + 1 > dsz && cnt != (size_t)-1) { if (dsz) d[0] = 0; RET(c, 34); return; }
    int k = need < (int)dsz - 1 ? need : (int)dsz - 1;
    if (l) { wch* t = malloc((size_t)need * 2 + 2); crt_a2w(s, (int)l, t, need); memcpy(d, t, (size_t)k * 2); free(t); }
    d[k] = 0;
    if (ret) *ret = (size_t)k + 1;
    RET(c, 0);
}
static void h_wcstombs_s(y0_ctx* c) {
    size_t* ret = (size_t*)c->rcx;
    char* d = (char*)c->rdx;
    size_t dsz = (size_t)c->r8, cnt = (size_t)ARG(c, 4);
    const wch* s = (const wch*)c->r9;
    size_t l = wnlen(s, cnt == (size_t)-1 ? SIZE_MAX : cnt);
    int need = l ? crt_w2a(s, (int)l, NULL, 0) : 0;
    if (ret) *ret = (size_t)need + 1;
    if (!d) { RET(c, 0); return; }
    if ((size_t)need + 1 > dsz && cnt != (size_t)-1) { if (dsz) d[0] = 0; RET(c, 34); return; }
    int k = need < (int)dsz - 1 ? need : (int)dsz - 1;
    if (l) { char* t = malloc((size_t)need + 1); crt_w2a(s, (int)l, t, need); memcpy(d, t, (size_t)k); free(t); }
    d[k] = 0;
    if (ret) *ret = (size_t)k + 1;
    RET(c, 0);
}
static void h_mbtowc(y0_ctx* c) {
    const char* s = (cs)c->rdx;
    if (!s) { RET(c, 0); return; }
    if (!c->r8) { RET(c, (uint32_t)-1); return; }
    if (!*s) { if (c->rcx) *(wch*)c->rcx = 0; RET(c, 0); return; }
    int l = crt_mblen(s, (size_t)c->r8);
    wch w[2] = { 0, 0 };
    if (l < 0 || crt_a2w(s, l, w, 2) <= 0) { t_errno = 42; RET(c, (uint32_t)-1); return; }
    if (c->rcx) *(wch*)c->rcx = w[0];
    RET(c, (uint32_t)l);
}
static void h_wctomb(y0_ctx* c) {
    if (!c->rcx) { RET(c, 0); return; }
    wch w = (wch)c->rdx;
    int n = crt_w2a(&w, 1, (char*)c->rcx, 4);
    RET(c, (uint32_t)(n > 0 ? n : -1));
}
static void h_wctomb_s(y0_ctx* c) {
    wch w = (wch)c->r9;
    char b[8];
    int n = crt_w2a(&w, 1, b, sizeof b);
    if (c->rcx) *(int*)c->rcx = n;
    if (c->rdx && (size_t)n <= c->r8) memcpy((void*)c->rdx, b, (size_t)n);
    RET(c, 0);
}
static void h_mblen(y0_ctx* c) { const char* s = (cs)c->rcx; RET(c, !s ? 0 : (uint32_t)crt_mblen(s, (size_t)c->rdx)); }
static void h_btowc(y0_ctx* c) { int ch = (int)c->rcx; if (ch == EOF) { RET(c, 0xffff); return; } char b = (char)ch; wch w = 0; crt_a2w(&b, 1, &w, 1); RET(c, w); }
static void h_wctob(y0_ctx* c) { wch w = (wch)c->rcx; char b[4]; int n = crt_w2a(&w, 1, b, 4); RET(c, n == 1 ? (uint32_t)(uint8_t)b[0] : (uint32_t)EOF); }
static void h_mbrtowc(y0_ctx* c) {
    const char* s = (cs)c->rdx;
    if (!s) { RET(c, 0); return; }
    if (!c->r8) { RET(c, (uint64_t)-2); return; }
    if (!*s) { if (c->rcx) *(wch*)c->rcx = 0; RET(c, 0); return; }
    int l = crt_mblen(s, (size_t)c->r8);
    wch w[2] = { 0, 0 };
    if (l < 0) {
        int full = crt_mblen(s, 8);
        if (full > 0 && (size_t)full > (size_t)c->r8) { RET(c, (uint64_t)-2); return; }
        t_errno = 42;
        RET(c, (uint64_t)-1);
        return;
    }
    crt_a2w(s, l, w, 2);
    if (c->rcx) *(wch*)c->rcx = w[0];
    RET(c, (uint64_t)l);
}
static void h_wcrtomb(y0_ctx* c) { if (!c->rcx) { RET(c, 1); return; } wch w = (wch)c->rdx; int n = crt_w2a(&w, 1, (char*)c->rcx, 4); RET(c, n > 0 ? (uint64_t)n : (uint64_t)-1); }
static void h_mbsinit(y0_ctx* c) { RET(c, 1); }

typedef struct { y0_ctx* c; uint64_t fn, ctx; int with_ctx; } cmpctx;
static int guest_cmp(void* p, const void* a, const void* b) {
    cmpctx* k = p;
    uint64_t args[3];
    if (k->with_ctx) { args[0] = k->ctx; args[1] = (uint64_t)a; args[2] = (uint64_t)b; }
    else { args[0] = (uint64_t)a; args[1] = (uint64_t)b; }
    return (int)(int32_t)y0_guest_call(k->c, k->fn, k->with_ctx ? 3 : 2, args);
}
static void h_qsort(y0_ctx* c) { cmpctx k = { c, c->r9, 0, 0 }; qsort_r((void*)c->rcx, (size_t)c->rdx, (size_t)c->r8, &k, guest_cmp); }
static void h_qsort_s(y0_ctx* c) { cmpctx k = { c, c->r9, ARG(c, 4), 1 }; qsort_r((void*)c->rcx, (size_t)c->rdx, (size_t)c->r8, &k, guest_cmp); }
static uint64_t bsearch_any(cmpctx* k, const void* key, const uint8_t* base, size_t n, size_t sz) {
    size_t lo = 0, hi = n;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        int r = guest_cmp(k, key, base + mid * sz);
        if (!r) return (uint64_t)(base + mid * sz);
        if (r < 0) hi = mid; else lo = mid + 1;
    }
    return 0;
}
static void h_bsearch(y0_ctx* c) { cmpctx k = { c, ARG(c, 4), 0, 0 }; RET(c, bsearch_any(&k, (const void*)c->rcx, (const uint8_t*)c->rdx, (size_t)c->r8, (size_t)c->r9)); }
static void h_bsearch_s(y0_ctx* c) { cmpctx k = { c, ARG(c, 4), ARG(c, 5), 1 }; RET(c, bsearch_any(&k, (const void*)c->rcx, (const uint8_t*)c->rdx, (size_t)c->r8, (size_t)c->r9)); }
static void h__lfind(y0_ctx* c) {
    cmpctx k = { c, ARG(c, 4), 0, 0 };
    const uint8_t* b = (const uint8_t*)c->rdx;
    unsigned n = *(unsigned*)c->r8;
    for (unsigned i = 0; i < n; i++) if (!guest_cmp(&k, (const void*)c->rcx, b + (size_t)i * c->r9)) { RET(c, b + (size_t)i * c->r9); return; }
    RET(c, 0);
}
static __thread uint32_t holdrand = 1;
static void h_srand(y0_ctx* c) { holdrand = (uint32_t)c->rcx; }
static void h_rand(y0_ctx* c) { holdrand = holdrand * 214013u + 2531011u; RET(c, (holdrand >> 16) & 0x7fff); }
static void h_rand_s(y0_ctx* c) { if (!c->rcx) { RET(c, 22); return; } *(uint32_t*)c->rcx = arc4random(); RET(c, 0); }
static void h_abs(y0_ctx* c) { int32_t v = (int32_t)c->rcx; RET(c, (uint32_t)(v < 0 ? -v : v)); }
static void h_labs(y0_ctx* c) { h_abs(c); }
static void h_llabs(y0_ctx* c) { int64_t v = (int64_t)c->rcx; RET(c, (uint64_t)(v < 0 ? -v : v)); }
static void h__abs64(y0_ctx* c) { h_llabs(c); }
static void h_imaxabs(y0_ctx* c) { h_llabs(c); }
static void h_div(y0_ctx* c) {
    int32_t a = (int32_t)c->rcx, b = (int32_t)c->rdx;
    if (!b) { RET(c, 0); return; }
    RET(c, (uint64_t)(uint32_t)(a / b) | (uint64_t)(uint32_t)(a % b) << 32);
}
static void h_ldiv(y0_ctx* c) { h_div(c); }
static void h_lldiv(y0_ctx* c) {
    int64_t* r = (int64_t*)c->rcx;
    int64_t a = (int64_t)c->rdx, b = (int64_t)c->r8;
    if (b) { r[0] = a / b; r[1] = a % b; }
    RET(c, r);
}
static void h_imaxdiv(y0_ctx* c) { h_lldiv(c); }

const char* k32_locale_lookup(const char* name, uint32_t* lcid, uint32_t* acp, const char** lang, const char** ctry, const char** dec, const char** thou);
int k32_cp_valid(uint32_t cp);
static char cat_name[6][96] = { "C", "C", "C", "C", "C", "C" };
static char crt_dec = '.';
static char crt_thou[8];
static char lc_all_buf[600];
static const char* const cat_label[6] = { "", "LC_COLLATE", "LC_CTYPE", "LC_MONETARY", "LC_NUMERIC", "LC_TIME" };
static int resolve_locale(const char* in, char* out, size_t cap, uint32_t* cp_out, char* dec, char* thou) {
    uint32_t lcid, acp;
    const char *lang, *ctry, *d = ".", *t = "";
    if (!strcmp(in, "C") || !strcmp(in, "POSIX")) { snprintf(out, cap, "C"); *cp_out = 0; *dec = '.'; thou[0] = 0; return 1; }
    char base[96];
    const char* dotp = strrchr(in, '.');
    size_t bl = dotp ? (size_t)(dotp - in) : strlen(in);
    if (bl >= sizeof base) return 0;
    memcpy(base, in, bl);
    base[bl] = 0;
    const char* name = k32_locale_lookup(bl ? base : NULL, &lcid, &acp, &lang, &ctry, &d, &t);
    if (!name) return 0;
    uint32_t cp = acp;

    if (dotp) {
        const char* q = dotp + 1;
        if (!strcasecmp(q, "utf8") || !strcasecmp(q, "utf-8") || !strcmp(q, "65001")) cp = 65001;
        else if (!strcasecmp(q, "ACP")) cp = acp;
        else if (!strcasecmp(q, "OCP")) return 0;
        else {
            char* e;
            unsigned long v = strtoul(q, &e, 10);
            if (*e || !v || v == 1200 || v == 1201 || !k32_cp_valid((uint32_t)v)) return 0;
            cp = (uint32_t)v;
        }
    }
    if (bl && strchr(base, '-')) snprintf(out, cap, "%s%s%s", base, dotp ? "." : "", dotp ? dotp + 1 : "");
    else if (cp == 65001) snprintf(out, cap, "%s_%s.utf8", lang, ctry);
    else snprintf(out, cap, "%s_%s.%u", lang, ctry, cp);
    *cp_out = cp;
    *dec = d[0] && !d[1] ? d[0] : '.';
    snprintf(thou, 8, "%s", t);
    return 1;
}
static uint32_t crt_collate_cp(void) {
    const char* d = strrchr(cat_name[1], '.');
    return !d ? 0 : !strcasecmp(d + 1, "utf8") || !strcasecmp(d + 1, "utf-8") ? 65001 : (uint32_t)strtoul(d + 1, NULL, 10);
}
static const char* lc_all(void) {
    int same = 1;
    for (int i = 2; i < 6; i++) same &= !strcmp(cat_name[i], cat_name[1]);
    if (same) return cat_name[1];
    size_t k = 0;
    for (int i = 1; i < 6; i++) k += (size_t)snprintf(lc_all_buf + k, sizeof lc_all_buf - k, "%s%s=%s", i > 1 ? ";" : "", cat_label[i], cat_name[i]);
    return lc_all_buf;
}
static void h_setlocale(y0_ctx* c) {
    int cat = (int)c->rcx;
    const char* l = (cs)c->rdx;
    if (cat < 0 || cat > 5) { t_errno = 22; RET(c, 0); return; }
    if (!l) { RET(c, cat == 0 ? lc_all() : cat_name[cat]); return; }
    char out[96], thou[8], dec;
    uint32_t cp;
    if (!resolve_locale(l, out, sizeof out, &cp, &dec, thou)) { RET(c, 0); return; }
    for (int i = 1; i < 6; i++) {
        if (cat && cat != i) continue;
        snprintf(cat_name[i], sizeof cat_name[i], "%s", out);
        if (i == 2) crt_cp = cp;
        if (i == 4) { crt_dec = dec; snprintf(crt_thou, sizeof crt_thou, "%s", thou); }
    }
    RET(c, cat == 0 ? lc_all() : cat_name[cat]);
}
static void h__wsetlocale(y0_ctx* c) {
    static wch out[600];
    char n[128];
    if (c->rdx) { w2n((const wch*)c->rdx, n, sizeof n); c->rdx = (uint64_t)n; }
    h_setlocale(c);
    if (!c->rax) return;
    k32_a2w((cs)c->rax, -1, out, 600);
    RET(c, out);
}
static uint8_t lconv_buf[160];
static void h_localeconv(y0_ctx* c) {
    static wch wdot[2], wthou[8], wempty[] = { 0 };
    static char dot[2], thou[8], grouping[2], empty[] = "";
    dot[0] = crt_dec;
    snprintf(thou, sizeof thou, "%s", crt_thou);
    grouping[0] = crt_thou[0] ? 3 : 0;
    wdot[0] = (wch)(uint8_t)crt_dec;
    k32_a2w(thou, -1, wthou, 8);
    uint64_t* p = (uint64_t*)lconv_buf;
    p[0] = (uint64_t)dot;
    p[1] = (uint64_t)thou;
    p[2] = (uint64_t)grouping;
    for (int i = 3; i < 10; i++) p[i] = (uint64_t)empty;
    memset(lconv_buf + 80, 0x7f, 8);
    uint64_t* w = (uint64_t*)(lconv_buf + 88);
    w[0] = (uint64_t)wdot;
    w[1] = (uint64_t)wthou;
    for (int i = 2; i < 9; i++) w[i] = (uint64_t)wempty;
    RET(c, lconv_buf);
}
static void h__create_locale(y0_ctx* c) { static uint64_t loc[2]; RET(c, loc); }
static void h__free_locale(y0_ctx* c) { }
static void h___initialize_lconv_for_unsigned_char(y0_ctx* c) { RET(c, 0); }
static void h___telemetry_main_invoke_trigger(y0_ctx* c) { (void)c; }
static void h___telemetry_main_return_trigger(y0_ctx* c) { (void)c; }
static void h__get_current_locale(y0_ctx* c) { h__create_locale(c); }
static void h__lock_locales(y0_ctx* c) { }
static void h__unlock_locales(y0_ctx* c) { }
static void h____acrt_get_locale_data_prefix(y0_ctx* c) { h__create_locale(c); }

typedef struct { int32_t sec, min, hour, mday, mon, year, wday, yday, isdst; } wtm;
static void to_wtm(const struct tm* t, wtm* w) { *w = (wtm){ t->tm_sec, t->tm_min, t->tm_hour, t->tm_mday, t->tm_mon, t->tm_year, t->tm_wday, t->tm_yday, t->tm_isdst }; }
static void from_wtm(const wtm* w, struct tm* t) { memset(t, 0, sizeof *t); t->tm_sec = w->sec; t->tm_min = w->min; t->tm_hour = w->hour; t->tm_mday = w->mday; t->tm_mon = w->mon; t->tm_year = w->year; t->tm_wday = w->wday; t->tm_yday = w->yday; t->tm_isdst = w->isdst; }
static __thread wtm tm_buf;
static void h__time64(y0_ctx* c) { int64_t t = (int64_t)time(NULL); if (c->rcx) *(int64_t*)c->rcx = t; RET(c, t); }
static void h__time32(y0_ctx* c) { int32_t t = (int32_t)time(NULL); if (c->rcx) *(int32_t*)c->rcx = t; RET(c, (uint32_t)t); }
static int tm_conv(int64_t t, wtm* out, int local) {
    if (t < 0 || t > 32535215999ll) { t_errno = 22; return 22; }
    time_t tt = (time_t)t;
    struct tm r;
    if (!(local ? localtime_r(&tt, &r) : gmtime_r(&tt, &r))) return 22;
    to_wtm(&r, out);
    return 0;
}
static void h__gmtime64(y0_ctx* c) { RET(c, c->rcx && !tm_conv(*(int64_t*)c->rcx, &tm_buf, 0) ? &tm_buf : NULL); }
static void h__localtime64(y0_ctx* c) { RET(c, c->rcx && !tm_conv(*(int64_t*)c->rcx, &tm_buf, 1) ? &tm_buf : NULL); }
static void h__gmtime32(y0_ctx* c) { RET(c, c->rcx && !tm_conv(*(int32_t*)c->rcx, &tm_buf, 0) ? &tm_buf : NULL); }
static void h__localtime32(y0_ctx* c) { RET(c, c->rcx && !tm_conv(*(int32_t*)c->rcx, &tm_buf, 1) ? &tm_buf : NULL); }
static void h__gmtime64_s(y0_ctx* c) { RET(c, c->rcx && c->rdx ? tm_conv(*(int64_t*)c->rdx, (wtm*)c->rcx, 0) : 22); }
static void h__localtime64_s(y0_ctx* c) { RET(c, c->rcx && c->rdx ? tm_conv(*(int64_t*)c->rdx, (wtm*)c->rcx, 1) : 22); }
static void h__gmtime32_s(y0_ctx* c) { RET(c, c->rcx && c->rdx ? tm_conv(*(int32_t*)c->rdx, (wtm*)c->rcx, 0) : 22); }
static void h__localtime32_s(y0_ctx* c) { RET(c, c->rcx && c->rdx ? tm_conv(*(int32_t*)c->rdx, (wtm*)c->rcx, 1) : 22); }
static void mk(y0_ctx* c, int gm, int bits) {
    wtm* w = (wtm*)c->rcx;
    struct tm t;
    from_wtm(w, &t);
    time_t r = gm ? timegm(&t) : mktime(&t);
    if (r == (time_t)-1) { RET(c, (uint64_t)-1); return; }
    to_wtm(&t, w);
    RET(c, bits == 32 ? (uint64_t)(uint32_t)(int32_t)r : (uint64_t)(int64_t)r);
}
static void h__mktime64(y0_ctx* c) { mk(c, 0, 64); }
static void h__mktime32(y0_ctx* c) { mk(c, 0, 32); }
static void h__mkgmtime64(y0_ctx* c) { mk(c, 1, 64); }
static void h__mkgmtime32(y0_ctx* c) { mk(c, 1, 32); }
static void h__difftime64(y0_ctx* c) { RETD(c, (double)((int64_t)c->rcx - (int64_t)c->rdx)); }
static void h__difftime32(y0_ctx* c) { RETD(c, (double)((int32_t)c->rcx - (int32_t)c->rdx)); }
static uint64_t start_ns;
__attribute__((constructor)) static void crt_start(void) { start_ns = clock_gettime_nsec_np(CLOCK_MONOTONIC); }
static void h_clock(y0_ctx* c) { RET(c, (uint32_t)((clock_gettime_nsec_np(CLOCK_MONOTONIC) - start_ns) / 1000000ull)); }
static size_t win_strftime(char* out, size_t max, const char* fmt, const wtm* w) {
    struct tm t;
    from_wtm(w, &t);
    char f2[1024];
    size_t o = 0;
    for (const char* p = fmt; *p && o < sizeof f2 - 24; p++) {
        if (*p != '%') { f2[o++] = *p; continue; }
        p++;
        if (*p == '#') p++;
        if (!*p) break;
        const char* rep = NULL;
        switch (*p) {
        case 'c': rep = "%m/%d/%y %H:%M:%S"; break;
        case 'x': rep = "%m/%d/%y"; break;
        case 'X': rep = "%H:%M:%S"; break;
        case 'z': rep = t.tm_isdst > 0 ? "-0400" : "-0500"; break;
        default: f2[o++] = '%'; f2[o++] = *p; continue;
        }
        size_t l = strlen(rep);
        memcpy(f2 + o, rep, l);
        o += l;
    }
    f2[o] = 0;
    return strftime(out, max, f2, &t);
}
static void h_strftime(y0_ctx* c) { RET(c, win_strftime((char*)c->rcx, (size_t)c->rdx, (cs)c->r8, (const wtm*)c->r9)); }
static void h__strftime_l(y0_ctx* c) { h_strftime(c); }
static void h_wcsftime(y0_ctx* c) {
    char f[1024], o[2048];
    w2n((const wch*)c->r8, f, sizeof f);
    size_t n = win_strftime(o, sizeof o, f, (const wtm*)c->r9);
    if (!n || n >= c->rdx) { RET(c, 0); return; }
    k32_a2w(o, (int)n + 1, (wch*)c->rcx, (int)c->rdx);
    RET(c, n);
}
static void h__tzset(y0_ctx* c) { tzset(); }
static int32_t tz_timezone, tz_daylight;
static void tzfill(void) { tzset(); time_t now = time(NULL); struct tm l; localtime_r(&now, &l); tz_timezone = (int32_t)timezone; tz_daylight = daylight; }
static void h__get_timezone(y0_ctx* c) { tzfill(); if (c->rcx) *(int32_t*)c->rcx = tz_timezone; RET(c, 0); }
static void h__get_daylight(y0_ctx* c) { tzfill(); if (c->rcx) *(int32_t*)c->rcx = tz_daylight; RET(c, 0); }
static void h__get_dstbias(y0_ctx* c) { if (c->rcx) *(int32_t*)c->rcx = -3600; RET(c, 0); }
static void h___timezone(y0_ctx* c) { tzfill(); RET(c, &tz_timezone); }
static void h___daylight(y0_ctx* c) { tzfill(); RET(c, &tz_daylight); }
static void h___tzname(y0_ctx* c) { static char a[64], b[64]; static char* p[2] = { a, b }; tzset(); snprintf(a, 64, "%s", tzname[0]); snprintf(b, 64, "%s", tzname[1]); RET(c, p); }
static void h__ftime64(y0_ctx* c) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    uint8_t* b = (uint8_t*)c->rcx;
    int64_t s = ts.tv_sec;
    uint16_t ms = (uint16_t)(ts.tv_nsec / 1000000);
    tzfill();
    int16_t tz = (int16_t)(tz_timezone / 60), dst = (int16_t)tz_daylight;
    memcpy(b, &s, 8); memcpy(b + 8, &ms, 2); memcpy(b + 10, &tz, 2); memcpy(b + 12, &dst, 2);
}
static void h__ftime64_s(y0_ctx* c) { h__ftime64(c); RET(c, 0); }
static void h__timespec64_get(y0_ctx* c) {
    if ((int)c->rdx != 1) { RET(c, 0); return; }
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    int64_t s = ts.tv_sec;
    int32_t ns = (int32_t)ts.tv_nsec;
    memcpy((void*)c->rcx, &s, 8);
    memcpy((uint8_t*)c->rcx + 8, &ns, 4);
    RET(c, 1);
}
static void h_timespec_get(y0_ctx* c) { h__timespec64_get(c); }
static void h__strdate(y0_ctx* c) { time_t t = time(NULL); struct tm l; localtime_r(&t, &l); strftime((char*)c->rcx, 9, "%m/%d/%y", &l); RET(c, c->rcx); }
static void h__strtime(y0_ctx* c) { time_t t = time(NULL); struct tm l; localtime_r(&t, &l); strftime((char*)c->rcx, 9, "%H:%M:%S", &l); RET(c, c->rcx); }
static void asctime_into(char* b, const wtm* w) {
    static const char* d[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
    static const char* m[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    snprintf(b, 26, "%s %s %02d %02d:%02d:%02d %d\n", d[(w->wday % 7 + 7) % 7], m[(w->mon % 12 + 12) % 12], w->mday, w->hour, w->min, w->sec, w->year + 1900);
}
static __thread char asc_buf[32];
static void h_asctime(y0_ctx* c) { asctime_into(asc_buf, (const wtm*)c->rcx); RET(c, asc_buf); }
static void h__ctime64(y0_ctx* c) { wtm w; if (!c->rcx || tm_conv(*(int64_t*)c->rcx, &w, 1)) { RET(c, 0); return; } asctime_into(asc_buf, &w); RET(c, asc_buf); }

static int map_oflags(int f) {
    int r = (f & 3) == 1 ? O_WRONLY : (f & 3) == 2 ? O_RDWR : O_RDONLY;
    if (f & 8) r |= O_APPEND;
    if (f & 0x100) r |= O_CREAT;
    if (f & 0x200) r |= O_TRUNC;
    if (f & 0x400) r |= O_EXCL;
    return r | O_CLOEXEC;
}
static int crt_open(const char* path, int flags, int mode) {
    char hp[1024];
    if (!path || !k32_to_host(path, hp)) { t_errno = 2; return -1; }
    struct stat st;
    if (!stat(hp, &st) && S_ISDIR(st.st_mode)) { t_errno = 13; return -1; }
    int fd = open(hp, map_oflags(flags), (mode & 0x80) ? 0644 : 0444);
    if (fd < 0) { seterr(errno); return -1; }
    return fd;
}
static void h__open(y0_ctx* c) { RET(c, (uint32_t)crt_open((cs)c->rcx, (int)c->rdx, (int)c->r8)); }
static void h__wopen(y0_ctx* c) { char p[1024]; w2n((const wch*)c->rcx, p, sizeof p); RET(c, (uint32_t)crt_open(p, (int)c->rdx, (int)c->r8)); }
static void h__sopen(y0_ctx* c) { RET(c, (uint32_t)crt_open((cs)c->rcx, (int)c->rdx, (int)c->r9)); }
static void h__sopen_s(y0_ctx* c) { int fd = crt_open((cs)c->rdx, (int)c->r8, (int)ARG(c, 4)); *(int*)c->rcx = fd; RET(c, fd < 0 ? t_errno : 0); }
static void h__wsopen_s(y0_ctx* c) { char p[1024]; w2n((const wch*)c->rdx, p, sizeof p); int fd = crt_open(p, (int)c->r8, (int)ARG(c, 4)); *(int*)c->rcx = fd; RET(c, fd < 0 ? t_errno : 0); }
static void h__sopen_dispatch(y0_ctx* c) { int fd = crt_open((cs)c->rcx, (int)c->rdx, (int)c->r9); *(int*)ARG(c, 4) = fd; RET(c, fd < 0 ? t_errno : 0); }
static void h__wsopen_dispatch(y0_ctx* c) { char p[1024]; w2n((const wch*)c->rcx, p, sizeof p); int fd = crt_open(p, (int)c->rdx, (int)c->r9); *(int*)ARG(c, 4) = fd; RET(c, fd < 0 ? t_errno : 0); }
static void h__read(y0_ctx* c) { ssize_t r = read((int)c->rcx, (void*)c->rdx, (uint32_t)c->r8); if (r < 0) seterr(errno); RET(c, (uint32_t)(int32_t)r); }
static void h__write(y0_ctx* c) { ssize_t r = write((int)c->rcx, (const void*)c->rdx, (uint32_t)c->r8); if (r < 0) seterr(errno); RET(c, (uint32_t)(int32_t)r); }
static void h__close(y0_ctx* c) { int fd = (int)c->rcx; if (fd < 3 && fd >= 0) { RET(c, 0); return; } int r = close(fd); if (r) seterr(errno); RET(c, (uint32_t)r); }
static void h__lseek(y0_ctx* c) { off_t r = lseek((int)c->rcx, (int32_t)c->rdx, (int)c->r8); if (r < 0) seterr(errno); RET(c, (uint32_t)(int32_t)r); }
static void h__lseeki64(y0_ctx* c) { off_t r = lseek((int)c->rcx, (int64_t)c->rdx, (int)c->r8); if (r < 0) seterr(errno); RET(c, (uint64_t)r); }
static void h__tell(y0_ctx* c) { RET(c, (uint32_t)(int32_t)lseek((int)c->rcx, 0, SEEK_CUR)); }
static void h__telli64(y0_ctx* c) { RET(c, (uint64_t)lseek((int)c->rcx, 0, SEEK_CUR)); }
static void h__filelength(y0_ctx* c) { struct stat st; RET(c, fstat((int)c->rcx, &st) ? (uint32_t)-1 : (uint32_t)st.st_size); }
static void h__filelengthi64(y0_ctx* c) { struct stat st; RET(c, fstat((int)c->rcx, &st) ? (uint64_t)-1 : (uint64_t)st.st_size); }
static void h__chsize_s(y0_ctx* c) { RET(c, ftruncate((int)c->rcx, (off_t)c->rdx) ? (uint32_t)win_errno(errno) : 0); }
static void h__chsize(y0_ctx* c) { RET(c, ftruncate((int)c->rcx, (off_t)(int32_t)c->rdx) ? (uint32_t)-1 : 0); }
static void h__eof(y0_ctx* c) { int fd = (int)c->rcx; off_t p = lseek(fd, 0, SEEK_CUR); struct stat st; if (p < 0 || fstat(fd, &st)) { RET(c, (uint32_t)-1); return; } RET(c, p >= st.st_size); }
static void h__dup(y0_ctx* c) { int r = dup((int)c->rcx); if (r < 0) seterr(errno); RET(c, (uint32_t)r); }
static void h__dup2(y0_ctx* c) { int r = dup2((int)c->rcx, (int)c->rdx); RET(c, r < 0 ? (uint32_t)-1 : 0); }
static void h__commit(y0_ctx* c) { RET(c, fsync((int)c->rcx) ? (uint32_t)-1 : 0); }
static void h__locking(y0_ctx* c) { RET(c, 0); }
static void h__umask(y0_ctx* c) { RET(c, 0); }
static void h__get_osfhandle(y0_ctx* c) { t_errno = 9; RET(c, (uint64_t)-1); }
static void h__open_osfhandle(y0_ctx* c) { t_errno = 24; RET(c, (uint32_t)-1); }

static uint16_t win_mode(const struct stat* st) {
    uint16_t m = S_ISDIR(st->st_mode) ? 0x4000 : S_ISREG(st->st_mode) ? 0x8000 : 0x2000;
    m |= 0x100;
    if (st->st_mode & S_IWUSR) m |= 0x80;
    if (S_ISDIR(st->st_mode)) m |= 0x40;
    m |= (uint16_t)((m & 0x1c0) >> 3 | (m & 0x1c0) >> 6);
    return m;
}
static void fill_stat(uint8_t* b, const struct stat* st, int big_size, int big_time) {
    uint32_t dev = 2;
    uint16_t mode = win_mode(st);
    int16_t nlink = 1;
    memset(b, 0, !big_time ? 36 : !big_size ? 48 : 56);
    memcpy(b, &dev, 4);
    memcpy(b + 6, &mode, 2);
    memcpy(b + 8, &nlink, 2);
    memcpy(b + 16, &dev, 4);
    int64_t a = st->st_atimespec.tv_sec, m = st->st_mtimespec.tv_sec, cr = st->st_birthtimespec.tv_sec;
    if (!big_time) {
        int32_t sz = (int32_t)st->st_size, a3 = (int32_t)a, m3 = (int32_t)m, c3 = (int32_t)cr;
        memcpy(b + 20, &sz, 4); memcpy(b + 24, &a3, 4); memcpy(b + 28, &m3, 4); memcpy(b + 32, &c3, 4);
    } else if (!big_size) {
        int32_t sz = (int32_t)st->st_size;
        memcpy(b + 20, &sz, 4); memcpy(b + 24, &a, 8); memcpy(b + 32, &m, 8); memcpy(b + 40, &cr, 8);
    } else {
        int64_t sz = st->st_size;
        memcpy(b + 24, &sz, 8); memcpy(b + 32, &a, 8); memcpy(b + 40, &m, 8); memcpy(b + 48, &cr, 8);
    }
}
static int stat_path(const char* p, struct stat* st) {
    char hp[1024];
    if (!p || !*p || !k32_to_host(p, hp)) { t_errno = 2; return -1; }
    size_t l = strlen(p);
    if (l > 1 && (p[l - 1] == '\\' || p[l - 1] == '/') && !(l == 3 && p[1] == ':')) {
        if (stat(hp, st) || !S_ISDIR(st->st_mode)) { t_errno = 2; return -1; }
        return 0;
    }
    if (stat(hp, st)) { seterr(errno); return -1; }
    return 0;
}
static void stat_any(y0_ctx* c, int wide, int bs, int bt) {
    char p[1024];
    if (wide) w2n((const wch*)c->rcx, p, sizeof p); else snprintf(p, sizeof p, "%s", (cs)c->rcx);
    struct stat st;
    if (stat_path(p, &st)) { RET(c, (uint32_t)-1); return; }
    fill_stat((uint8_t*)c->rdx, &st, bs, bt);
    RET(c, 0);
}
static void fstat_any(y0_ctx* c, int bs, int bt) {
    struct stat st;
    if (fstat((int)c->rcx, &st)) { t_errno = 9; RET(c, (uint32_t)-1); return; }
    fill_stat((uint8_t*)c->rdx, &st, bs, bt);
    RET(c, 0);
}
static void h__stat64i32(y0_ctx* c) { stat_any(c, 0, 0, 1); }
static void h__stat64(y0_ctx* c) { stat_any(c, 0, 1, 1); }
static void h__stat32(y0_ctx* c) { stat_any(c, 0, 0, 0); }
static void h__stat32i64(y0_ctx* c) { stat_any(c, 0, 1, 0); }
static void h__wstat64i32(y0_ctx* c) { stat_any(c, 1, 0, 1); }
static void h__wstat64(y0_ctx* c) { stat_any(c, 1, 1, 1); }
static void h__wstat32(y0_ctx* c) { stat_any(c, 1, 0, 0); }
static void h__fstat64i32(y0_ctx* c) { fstat_any(c, 0, 1); }
static void h__fstat64(y0_ctx* c) { fstat_any(c, 1, 1); }
static void h__fstat32(y0_ctx* c) { fstat_any(c, 0, 0); }
static int access_path(const char* p, int mode) {
    struct stat st;
    if (stat_path(p, &st)) return -1;
    if ((mode & 2) && !(st.st_mode & S_IWUSR)) { t_errno = 13; return -1; }
    return 0;
}
static void h__access(y0_ctx* c) { RET(c, (uint32_t)access_path((cs)c->rcx, (int)c->rdx)); }
static void h__access_s(y0_ctx* c) { RET(c, access_path((cs)c->rcx, (int)c->rdx) ? (uint32_t)t_errno : 0); }
static void h__waccess(y0_ctx* c) { char p[1024]; w2n((const wch*)c->rcx, p, sizeof p); RET(c, (uint32_t)access_path(p, (int)c->rdx)); }
static void h__waccess_s(y0_ctx* c) { char p[1024]; w2n((const wch*)c->rcx, p, sizeof p); RET(c, access_path(p, (int)c->rdx) ? (uint32_t)t_errno : 0); }
static int path_op(const char* p, int op, const char* p2) {
    char hp[1024], hp2[1024];
    if (!p || !k32_to_host(p, hp)) { t_errno = 2; return -1; }
    int r;
    struct stat st;
    switch (op) {
    case 0: r = (!stat(hp, &st) && S_ISDIR(st.st_mode)) ? (errno = EACCES, -1) : unlink(hp); break;
    case 1: r = mkdir(hp, 0755); break;
    case 2: r = rmdir(hp); break;
    case 3:
        if (!p2 || !k32_to_host(p2, hp2)) { t_errno = 2; return -1; }
        if (!stat(hp2, &st)) { t_errno = 13; return -1; }
        r = rename(hp, hp2);
        break;
    case 4: {
        if (stat(hp, &st)) { r = -1; break; }
        r = chmod(hp, (st.st_mode & ~0222u) | ((intptr_t)p2 & 0x80 ? 0200 : 0));
        break;
    }
    default: r = -1;
    }
    if (r) { seterr(errno); return -1; }
    return 0;
}
static void h_remove(y0_ctx* c) { RET(c, (uint32_t)path_op((cs)c->rcx, 0, NULL)); }
static void h__unlink(y0_ctx* c) { h_remove(c); }
static void h__mkdir(y0_ctx* c) { RET(c, (uint32_t)path_op((cs)c->rcx, 1, NULL)); }
static void h__rmdir(y0_ctx* c) { RET(c, (uint32_t)path_op((cs)c->rcx, 2, NULL)); }
static void h_rename(y0_ctx* c) { RET(c, (uint32_t)path_op((cs)c->rcx, 3, (cs)c->rdx)); }
static void h__chmod(y0_ctx* c) { RET(c, (uint32_t)path_op((cs)c->rcx, 4, (cs)(intptr_t)c->rdx)); }
static void wpath_op(y0_ctx* c, int op) {
    char p[1024], p2[1024];
    w2n((const wch*)c->rcx, p, sizeof p);
    if (op == 3) w2n((const wch*)c->rdx, p2, sizeof p2);
    RET(c, (uint32_t)path_op(p, op, op == 3 ? p2 : op == 4 ? (cs)(intptr_t)c->rdx : NULL));
}
static void h__wremove(y0_ctx* c) { wpath_op(c, 0); }
static void h__wunlink(y0_ctx* c) { wpath_op(c, 0); }
static void h__wmkdir(y0_ctx* c) { wpath_op(c, 1); }
static void h__wrmdir(y0_ctx* c) { wpath_op(c, 2); }
static void h__wrename(y0_ctx* c) { wpath_op(c, 3); }
static void h__wchmod(y0_ctx* c) { wpath_op(c, 4); }
static uint64_t k32call(y0_ctx* c, const char* fn, uint64_t a, uint64_t b, uint64_t d, uint64_t e) {
    y0_ctx t = *c;
    t.rcx = a; t.rdx = b; t.r8 = d; t.r9 = e;
    y0_host_impl("kernel32", fn)(&t);
    return t.rax;
}
static void h__chdir(y0_ctx* c) { RET(c, k32call(c, "SetCurrentDirectoryA", c->rcx, 0, 0, 0) ? 0 : (uint64_t)-1); }
static void h__wchdir(y0_ctx* c) { RET(c, k32call(c, "SetCurrentDirectoryW", c->rcx, 0, 0, 0) ? 0 : (uint64_t)-1); }
static void fullpath(y0_ctx* c, int w) {
    uint64_t buf = c->rcx, n = c->r8 ? c->r8 : 260;
    if (!buf) buf = (uint64_t)calloc(n, w ? 2 : 1);
    uint32_t r = (uint32_t)k32call(c, w ? "GetFullPathNameW" : "GetFullPathNameA", c->rdx, n, buf, 0);
    RET(c, r && r < n ? buf : 0);
}
static void h__fullpath(y0_ctx* c) { fullpath(c, 0); }
static void h__wfullpath(y0_ctx* c) { fullpath(c, 1); }
static void h__assert(y0_ctx* c) {
    fprintf(stderr, "[y0 crt] assertion failed: %s (%s:%u)\n", (const char*)c->rcx, (const char*)c->rdx, (unsigned)c->r8);
    abort();
}
static void h__wassert(y0_ctx* c) {
    char m[512], f[512];
    w2n((const wch*)c->rcx, m, sizeof m);
    w2n((const wch*)c->rdx, f, sizeof f);
    fprintf(stderr, "[y0 crt] assertion failed: %s (%s:%u)\n", m, f, (unsigned)c->r8);
    abort();
}
static void find_conv(const uint8_t* fd, uint8_t* o, int tb, int sb, int w) {
    int so = tb == 8 ? 32 : 16, no = so + sb;
    *(uint32_t*)o = *(const uint32_t*)fd;
    for (int i = 0; i < 3; i++) {
        int64_t t = (int64_t)((*(const uint64_t*)(fd + 4 + 8 * i) - 116444736000000000ull) / 10000000ull);
        if (tb == 8) *(int64_t*)(o + 8 + 8 * i) = t; else *(int32_t*)(o + 4 + 4 * i) = (int32_t)t;
    }
    uint64_t sz = ((uint64_t)*(const uint32_t*)(fd + 28) << 32) | *(const uint32_t*)(fd + 32);
    if (sb == 8) *(uint64_t*)(o + so) = sz; else *(uint32_t*)(o + so) = (uint32_t)sz;
    memcpy(o + no, fd + 44, w ? 520 : 260);
}
static void findfirst(y0_ctx* c, int tb, int sb, int w) {
    uint8_t fd[600];
    uint64_t h = k32call(c, w ? "FindFirstFileW" : "FindFirstFileA", c->rcx, (uint64_t)fd, 0, 0);
    if (h == INVALID_HANDLE) { t_errno = 2; RET(c, (uint64_t)-1); return; }
    find_conv(fd, (uint8_t*)c->rdx, tb, sb, w);
    RET(c, h);
}
static void findnext(y0_ctx* c, int tb, int sb, int w) {
    uint8_t fd[600];
    if (!k32call(c, w ? "FindNextFileW" : "FindNextFileA", c->rcx, (uint64_t)fd, 0, 0)) { t_errno = 2; RET(c, (uint64_t)-1); return; }
    find_conv(fd, (uint8_t*)c->rdx, tb, sb, w);
    RET(c, 0);
}
#define FINDS(sfx, tb, sb) \
    static void h__findfirst##sfx(y0_ctx* c) { findfirst(c, tb, sb, 0); } \
    static void h__findnext##sfx(y0_ctx* c) { findnext(c, tb, sb, 0); } \
    static void h__wfindfirst##sfx(y0_ctx* c) { findfirst(c, tb, sb, 1); } \
    static void h__wfindnext##sfx(y0_ctx* c) { findnext(c, tb, sb, 1); }
FINDS(32, 4, 4)
FINDS(32i64, 4, 8)
FINDS(64i32, 8, 4)
FINDS(64, 8, 8)
FINDS(, 8, 4)
FINDS(i64, 8, 8)
static void h__findclose(y0_ctx* c) { RET(c, k32call(c, "FindClose", c->rcx, 0, 0, 0) ? 0 : (uint64_t)-1); }
static void h__getcwd(y0_ctx* c) {
    const char* w = k32_cwd();
    size_t n = strlen(w) + 1;
    char* b = (char*)c->rcx;
    if (!b) { size_t cap = (int)c->rdx > (int)n ? (size_t)(int)c->rdx : n; b = malloc(cap); memcpy(b, w, n); RET(c, b); return; }
    if (n > (size_t)(int)c->rdx) { t_errno = 34; RET(c, 0); return; }
    memcpy(b, w, n);
    RET(c, b);
}
static void h__wgetcwd(y0_ctx* c) {
    const char* w = k32_cwd();
    int n = (int)strlen(w) + 1;
    wch* b = (wch*)c->rcx;
    if (!b) { int cap = (int)c->rdx > n ? (int)c->rdx : n; b = calloc((size_t)cap, 2); k32_a2w(w, -1, b, cap); RET(c, b); return; }
    if (n > (int)c->rdx) { t_errno = 34; RET(c, 0); return; }
    k32_a2w(w, -1, b, (int)c->rdx);
    RET(c, b);
}
static void h__getdrive(y0_ctx* c) { RET(c, 3); }

typedef struct { uint64_t frame, rbx, rsp, rbp, rsi, rdi, r12, r13, r14, r15, rip; uint32_t mxcsr; uint16_t fpcsr, spare; y0_xmm x[10]; } jbuf;
static void h__setjmp(y0_ctx* c) {
    jbuf* b = (jbuf*)c->rcx;
    b->frame = c->rdx;
    b->rbx = c->rbx; b->rbp = c->rbp; b->rsi = c->rsi; b->rdi = c->rdi;
    b->r12 = c->r12; b->r13 = c->r13; b->r14 = c->r14; b->r15 = c->r15;
    b->rsp = c->rsp + 8;
    b->rip = *(uint64_t*)c->rsp;
    b->mxcsr = c->mxcsr;
    b->fpcsr = 0x27f;
    for (int i = 0; i < 10; i++) b->x[i] = c->xmm[6 + i];
    RET(c, 0);
}
static void h_longjmp(y0_ctx* c) {
    jbuf* b = (jbuf*)c->rcx;
    int v = (int)c->rdx;
    c->rbx = b->rbx; c->rbp = b->rbp; c->rsi = b->rsi; c->rdi = b->rdi;
    c->r12 = b->r12; c->r13 = b->r13; c->r14 = b->r14; c->r15 = b->r15;
    c->rsp = b->rsp;
    c->mxcsr = b->mxcsr;
    for (int i = 0; i < 10; i++) c->xmm[6 + i] = b->x[i];
    c->rax = (uint32_t)(v ? v : 1);
    y0_resume_at(c, b->rip);
}

static void h___C_specific_handler(y0_ctx* c) {
    uint8_t* rec = (uint8_t*)c->rcx;
    uint64_t frame = c->rdx;
    uint8_t* ctx = (uint8_t*)c->r8;
    uint64_t* dc = (uint64_t*)c->r9;
    uint64_t pc = dc[0], base = dc[1], target_ip = dc[4];
    const uint32_t* st = (const uint32_t*)dc[7];
    uint32_t* scope_index = (uint32_t*)&dc[8];
    uint32_t flags = *(uint32_t*)(rec + 4);
    uint32_t n = st[0];
    uint32_t rva = (uint32_t)(pc - base);
    for (uint32_t i = *scope_index; i < n; i++) {
        const uint32_t* e = st + 1 + 4 * i;
        if (rva < e[0] || rva >= e[1]) continue;
        if (!(flags & 6)) {
            if (!e[3]) continue;
            int32_t r = 1;
            if (e[2] != 1) {
                uint64_t ptrs[2] = { (uint64_t)rec, (uint64_t)ctx };
                uint64_t a[2] = { (uint64_t)ptrs, frame };
                r = (int32_t)y0_guest_call(c, base + e[2], 2, a);
            }
            if (r < 0) { RET(c, 0); return; }
            if (r > 0) {
                c->rcx = frame;
                c->rdx = base + e[3];
                c->r8 = (uint64_t)rec;
                c->r9 = *(uint32_t*)rec;
                y0_unwind_ex(c);
            }
        } else {
            if ((flags & 0x20) && e[3] && target_ip == base + e[3]) break;
            if (e[3]) {
                if ((flags & 0x20)) {
                    int inside = 0;
                    for (uint32_t k = i; k < n; k++) { const uint32_t* t = st + 1 + 4 * k; if (target_ip - base >= t[0] && target_ip - base < t[1] && t[3]) inside = 1; }
                    if (inside) break;
                }
                continue;
            }
            *scope_index = i + 1;
            uint64_t a[2] = { 1, frame };
            y0_guest_call(c, base + e[2], 2, a);
        }
    }
    RET(c, 1);
}

static __thread uint64_t cur_exc, cur_exc_ctx;
static __thread int processing_throw;
static void h___current_exception(y0_ctx* c) { RET(c, &cur_exc); }
static void h___current_exception_context(y0_ctx* c) { RET(c, &cur_exc_ctx); }
static void h___processing_throw(y0_ctx* c) { RET(c, &processing_throw); }

static uint8_t* rtti_col(uint64_t obj, uint64_t* base) {
    uint8_t* col = (uint8_t*)(*(uint64_t**)obj)[-1];
    *base = (uint64_t)col - *(uint32_t*)(col + 20);
    return col;
}
static uint64_t rtti_complete(uint64_t obj, uint8_t* col) {
    int64_t off = *(int32_t*)(col + 4);
    uint32_t cd = *(uint32_t*)(col + 8);
    if (cd) off += *(int32_t*)(obj - cd);
    return obj - off;
}
static void h___RTtypeid(y0_ctx* c) {
    if (!c->rcx) y0_fatal("typeid of null pointer (std::bad_typeid)");
    uint64_t base;
    uint8_t* col = rtti_col(c->rcx, &base);
    RET(c, base + *(uint32_t*)(col + 12));
}
static void h___RTCastToVoid(y0_ctx* c) {
    if (!c->rcx) { RET(c, 0); return; }
    uint64_t base;
    RET(c, rtti_complete(c->rcx, rtti_col(c->rcx, &base)));
}
static void h___RTDynamicCast(y0_ctx* c) {
    uint64_t in = c->rcx;
    const char* want = (const char*)(c->r9 + 16);
    int isref = *(int32_t*)(c->rsp + 40);
    if (!in) { RET(c, 0); return; }
    uint64_t base;
    uint8_t* col = rtti_col(in, &base);
    uint64_t full = rtti_complete(in, col);
    uint8_t* chd = (uint8_t*)(base + *(uint32_t*)(col + 16));
    uint32_t n = *(uint32_t*)(chd + 8);
    uint32_t* arr = (uint32_t*)(base + *(uint32_t*)(chd + 12));
    for (uint32_t i = 0; i < n; i++) {
        uint8_t* bcd = (uint8_t*)(base + arr[i]);
        const char* nm = (const char*)(base + *(uint32_t*)bcd + 16);
        if (strcmp(nm, want) || (*(uint32_t*)(bcd + 20) & 3)) continue;
        int32_t mdisp = *(int32_t*)(bcd + 8), pdisp = *(int32_t*)(bcd + 12), vdisp = *(int32_t*)(bcd + 16);
        int64_t off = mdisp;
        if (pdisp >= 0) off += pdisp + *(int32_t*)(*(uint64_t*)(full + pdisp) + vdisp);
        RET(c, full + off);
        return;
    }
    if (isref) y0_fatal("dynamic_cast to %s failed (std::bad_cast)", want);
    RET(c, 0);
}
static void h___std_type_info_destroy_list(y0_ctx* c) { }
static void h___std_type_info_compare(y0_ctx* c) {
    const char* a = *(const char**)(c->rcx + 8) ? (const char*)(c->rcx + 16) : (const char*)(c->rcx + 16);
    const char* b = (const char*)(c->rdx + 16);
    RET(c, (uint32_t)strcmp(a + 1, b + 1));
}
static void h___std_type_info_hash(y0_ctx* c) {
    const uint8_t* s = (const uint8_t*)(c->rcx + 17);
    uint64_t h = 0xcbf29ce484222325ull;
    for (; *s; s++) h = (h ^ *s) * 0x100000001b3ull;
    RET(c, h);
}
static void h___std_type_info_name(y0_ctx* c) { RET(c, (const char*)(c->rcx + 17)); }
static void h___std_exception_copy(y0_ctx* c) {
    uint64_t* src = (uint64_t*)c->rcx;
    uint64_t* dst = (uint64_t*)c->rdx;
    if (src[1] && src[0]) { dst[0] = (uint64_t)strdup((const char*)src[0]); dst[1] = 1; }
    else { dst[0] = src[0]; dst[1] = 0; }
}
static void h___std_exception_destroy(y0_ctx* c) { uint64_t* d = (uint64_t*)c->rcx; if (d[1]) free((void*)d[0]); d[0] = 0; d[1] = 0; }
void y0_raise_exception(y0_ctx* c);
int y0_eh_depth(void);
void y0_cont_push(uint8_t* ctx);
void y0_cont_pop(void);
int y0_unwind_frames(y0_ctx* c, uint8_t* rec, uint64_t skip_from, uint64_t target, uint8_t* out);
_Noreturn void y0_resume_ctx(y0_ctx* c, const uint8_t* ctx, uint64_t ip, int depth);
#define CXX_CODE 0xE06D7363u
typedef struct { uint64_t obj, ti, base; } cur_cxx;
static __thread cur_cxx cxx_cur;
static __thread int cxx_uncaught;
static void h__CxxThrowException(y0_ctx* c) {
    uint64_t obj = c->rcx, ti = c->rdx, base = ti ? y0_image_base_of(ti) : 0;
    if (!obj && !ti) {
        if (!cxx_cur.ti) { fprintf(stderr, "[y0 crt] rethrow with no active exception\n"); finish(3); }
        obj = cxx_cur.obj; ti = cxx_cur.ti; base = cxx_cur.base;
    }
    uint64_t params[4] = { 0x19930520, obj, ti, base };
    c->rcx = CXX_CODE;
    c->rdx = 1;
    c->r8 = 4;
    c->r9 = (uint64_t)params;
    cxx_uncaught++;
    y0_raise_exception(c);
    fprintf(stderr, "[y0 crt] C++ exception was not caught\n");
    finish(3);
}

typedef struct { uint32_t magic; int32_t max_state; uint32_t unwind_map, ntry, try_map, nip, ip_map; int32_t unwind_help; uint32_t es, flags; } fh3_info;
typedef struct { int32_t low, high, catch_high, ncatch; uint32_t handlers; } fh3_try;
typedef struct { uint32_t adj, type; int32_t catch_obj; uint32_t handler, frame; } fh3_handler;
typedef struct { uint32_t props, type; int32_t mdisp, pdisp, vdisp, size; uint32_t copy; } cxx_ctype;
static int fh3_ipstate(const fh3_info* fi, uint64_t base, uint64_t pc) {
    const int32_t* m = (const int32_t*)(base + fi->ip_map);
    uint32_t rva = (uint32_t)(pc - base);
    int st = -1;
    for (uint32_t i = 0; i < fi->nip; i++) { if ((uint32_t)m[2 * i] > rva) break; st = m[2 * i + 1]; }
    return st;
}
static uint64_t fh3_parent(const fh3_info* fi, uint64_t base, uint64_t frame, int st) {
    const fh3_try* t = (const fh3_try*)(base + fi->try_map);
    for (int i = (int)fi->ntry - 1; i >= 0; i--)
        if (st > t[i].high && st <= t[i].catch_high) {
            const fh3_handler* h = (const fh3_handler*)(base + t[i].handlers);
            return *(uint64_t*)(frame + h[0].frame);
        }
    return frame;
}
static int32_t* fh3_help(const fh3_info* fi, uint64_t frame) { return fi->unwind_help ? (int32_t*)(frame + fi->unwind_help) : NULL; }
static void fh3_unwind_to(y0_ctx* c, const fh3_info* fi, uint64_t base, uint64_t frame, int cur, int target) {
    const int32_t* um = (const int32_t*)(base + fi->unwind_map);
    int32_t* help = fh3_help(fi, frame);
    while (cur > target && cur >= 0 && cur < fi->max_state) {
        int next = um[2 * cur];
        uint32_t act = (uint32_t)um[2 * cur + 1];
        cur = next;
        if (help) help[0] = cur;
        if (act) { uint64_t a[2] = { frame, frame }; y0_guest_call(c, base + act, 2, a); }
    }
    if (help) help[0] = cur;
}
static uint64_t adjust_ptr(uint64_t p, const cxx_ctype* ct) {
    uint64_t r = p + (int64_t)ct->mdisp;
    if (ct->pdisp >= 0) {
        uint64_t vbt = *(uint64_t*)(p + (int64_t)ct->pdisp);
        r += (int64_t)*(int32_t*)(vbt + (int64_t)ct->vdisp) + ct->pdisp;
    }
    return r;
}
static const cxx_ctype* cxx_match(const fh3_handler* h, uint64_t hbase, uint64_t ti, uint64_t tbase) {
    const uint32_t* tinfo = (const uint32_t*)ti;
    const int32_t* arr = (const int32_t*)(tbase + tinfo[3]);
    const char* want = h->type ? (const char*)(hbase + h->type + 16) : NULL;
    for (int i = 0; i < arr[0]; i++) {
        const cxx_ctype* ct = (const cxx_ctype*)(tbase + (uint32_t)arr[1 + i]);
        if (!want || !*want) return ct;
        const char* have = (const char*)(tbase + ct->type + 16);
        if (hbase + h->type != tbase + ct->type && strcmp(want, have)) continue;
        if ((ct->props & 2) && !(h->adj & 8)) continue;
        return ct;
    }
    return NULL;
}
static void cxx_build_catch_obj(y0_ctx* c, const fh3_handler* h, uint64_t hbase, const cxx_ctype* ct, uint64_t tbase, uint64_t obj, uint64_t frame) {
    if (!h->catch_obj || !h->type || !*(const char*)(hbase + h->type + 16)) return;
    uint64_t dst = frame + (int64_t)h->catch_obj;
    if (h->adj & 8) { *(uint64_t*)dst = adjust_ptr(obj, ct); return; }
    if (ct->props & 1) {
        memcpy((void*)dst, (const void*)obj, (size_t)ct->size);
        if (ct->size == 8 && *(uint64_t*)dst) *(uint64_t*)dst = adjust_ptr(*(uint64_t*)dst, ct);
        return;
    }
    uint64_t src = adjust_ptr(obj, ct);
    if (!ct->copy) { memcpy((void*)dst, (const void*)src, (size_t)ct->size); return; }
    uint64_t a[3] = { dst, src, 1 };
    y0_guest_call(c, tbase + ct->copy, (ct->props & 4) ? 3 : 2, a);
}
static void h___CxxFrameHandler3(y0_ctx* c) {
    uint8_t* rec = (uint8_t*)c->rcx;
    uint64_t frame = c->rdx;
    uint64_t* dc = (uint64_t*)c->r9;
    uint64_t pc = dc[0], base = dc[1];
    const fh3_info* fi = (const fh3_info*)(base + *(const uint32_t*)dc[7]);
    uint32_t flags = *(uint32_t*)(rec + 4), code = *(uint32_t*)rec;
    int ip = fh3_ipstate(fi, base, pc);
    uint64_t est = fh3_parent(fi, base, frame, ip);
    int32_t* help = fh3_help(fi, est);
    if (flags & 6) {
        if (!(flags & 0x20)) {
            int cur = help && help[0] != -2 && help[0] < ip ? help[0] : ip;
            fh3_unwind_to(c, fi, base, est, cur, -1);
        }
        RET(c, 1);
        return;
    }
    const uint64_t* prm = (const uint64_t*)(rec + 32);
    if (code != CXX_CODE || *(uint32_t*)(rec + 24) < 3 || (prm[0] - 0x19930520u) > 2 || !prm[2]) { RET(c, 1); return; }
    uint64_t obj = prm[1], ti = prm[2], tbase = *(uint32_t*)(rec + 24) >= 4 ? prm[3] : 0;
    int st = ip;
    if (help && help[1] > st) st = help[1];
    const fh3_try* t = (const fh3_try*)(base + fi->try_map);
    for (uint32_t i = 0; i < fi->ntry; i++) {
        if (st < t[i].low || st > t[i].high) continue;
        const fh3_handler* hs = (const fh3_handler*)(base + t[i].handlers);
        for (int k = 0; k < t[i].ncatch; k++) {
            const cxx_ctype* ct = cxx_match(&hs[k], base, ti, tbase);
            if (!ct) continue;
            int depth = y0_eh_depth() - 1;
            cxx_build_catch_obj(c, &hs[k], base, ct, tbase, obj, est);
            uint8_t* fctx = malloc(0x4d0);
            if (!y0_unwind_frames(c, rec, frame, est, fctx)) y0_fatal("C++ catch: could not unwind to frame %llx", (unsigned long long)est);
            fh3_unwind_to(c, fi, base, est, st > t[i].high ? st : ip, t[i].low);
            if (help) help[1] = t[i].high + 1;
            cur_cxx saved = cxx_cur;
            cxx_cur = (cur_cxx){ obj, ti, tbase };
            cxx_uncaught--;
            cur_exc = (uint64_t)rec;
            y0_cont_push(fctx);
            uint64_t a[2] = { est, est };
            uint64_t cont = y0_guest_call(c, base + hs[k].handler, 2, a);
            y0_cont_pop();
            if (help) { help[0] = -2; help[1] = -1; }
            uint32_t dtor = ((const uint32_t*)ti)[1];
            if (dtor) { uint64_t d[1] = { obj }; y0_guest_call(c, tbase + dtor, 1, d); }
            cxx_cur = saved;
            cur_exc = 0;
            y0_resume_ctx(c, fctx, cont, depth);
        }
    }
    RET(c, 1);
}
static void h___CxxFrameHandler(y0_ctx* c) { h___CxxFrameHandler3(c); }
static uint32_t fh4_u(const uint8_t** b) {
    const uint8_t* p = *b;
    uint32_t r;
    if (!(p[0] & 1)) { r = p[0] >> 1; p += 1; }
    else if ((p[0] & 3) == 1) { r = (p[0] >> 2) | ((uint32_t)p[1] << 6); p += 2; }
    else if ((p[0] & 7) == 3) { r = (p[0] >> 3) | ((uint32_t)p[1] << 5) | ((uint32_t)p[2] << 13); p += 3; }
    else if ((p[0] & 15) == 7) { r = (p[0] >> 4) | ((uint32_t)p[1] << 4) | ((uint32_t)p[2] << 12) | ((uint32_t)p[3] << 20); p += 4; }
    else { memcpy(&r, p + 1, 4); p += 5; }
    *b = p;
    return r;
}
static uint32_t fh4_rva(const uint8_t** b) { uint32_t r; memcpy(&r, *b, 4); *b += 4; return r; }
typedef struct { uint8_t hdr; uint32_t unwind_map, try_map, ip_map, frame; } fh4_info;
static void fh4_read_info(const uint8_t* p, fh4_info* fi) {
    memset(fi, 0, sizeof *fi);
    fi->hdr = *p++;
    if (fi->hdr & 4) fh4_u(&p);
    if (fi->hdr & 8) fi->unwind_map = fh4_rva(&p);
    if (fi->hdr & 16) fi->try_map = fh4_rva(&p);
    fi->ip_map = fh4_rva(&p);
    if (fi->hdr & 1) fi->frame = fh4_u(&p);
}
static int fh4_ipstate(const fh4_info* fi, uint64_t base, uint64_t fstart, uint64_t pc) {
    const uint8_t* p = (const uint8_t*)(base + fi->ip_map);
    if (fi->hdr & 2) {
        uint32_t n = fh4_u(&p), map = 0;
        for (uint32_t i = 0; i < n; i++) {
            uint32_t fn = fh4_rva(&p), m = fh4_rva(&p);
            if (base + fn == fstart) map = m;
        }
        if (!map) return -1;
        p = (const uint8_t*)(base + map);
    }
    uint32_t n = fh4_u(&p), off = 0;
    int st = -1;
    for (uint32_t i = 0; i < n; i++) {
        off += fh4_u(&p);
        if (off > pc - fstart) break;
        st = (int)fh4_u(&p) - 1;
    }
    return st;
}
typedef struct { int prev; uint8_t type; uint32_t action, obj; } fh4_uw;
static int fh4_unwind_map(const fh4_info* fi, uint64_t base, fh4_uw** out) {
    *out = NULL;
    if (!fi->unwind_map) return 0;
    const uint8_t* p = (const uint8_t*)(base + fi->unwind_map);
    uint32_t n = fh4_u(&p);
    const uint8_t* start = p;
    fh4_uw* e = calloc(n ? n : 1, sizeof *e);
    uint32_t* at = calloc(n ? n : 1, 4);
    for (uint32_t i = 0; i < n; i++) {
        at[i] = (uint32_t)(p - start);
        uint32_t v = fh4_u(&p), back = v >> 2;
        e[i].type = v & 3;
        e[i].prev = -1;
        if (back) for (uint32_t k = 0; k < i; k++) if (at[k] == at[i] - back) e[i].prev = (int)k;
        if (e[i].type) { e[i].action = fh4_rva(&p); if (e[i].type != 3) e[i].obj = fh4_u(&p); }
    }
    free(at);
    *out = e;
    return (int)n;
}
static void fh4_unwind_to(y0_ctx* c, const fh4_info* fi, uint64_t base, uint64_t frame, int cur, int target) {
    fh4_uw* e;
    int n = fh4_unwind_map(fi, base, &e);
    while (cur > target && cur >= 0 && cur < n) {
        fh4_uw u = e[cur];
        cur = u.prev;
        if (!u.type || !u.action) continue;
        if (u.type == 3) { uint64_t a[2] = { frame, frame }; y0_guest_call(c, base + u.action, 2, a); continue; }
        uint64_t obj = frame + u.obj;
        if (u.type == 2) obj = *(uint64_t*)obj;
        uint64_t a[1] = { obj };
        y0_guest_call(c, base + u.action, 1, a);
    }
    free(e);
}
static void h___CxxFrameHandler4(y0_ctx* c) {
    uint8_t* rec = (uint8_t*)c->rcx;
    uint64_t frame = c->rdx;
    uint64_t* dc = (uint64_t*)c->r9;
    uint64_t pc = dc[0], base = dc[1];
    uint64_t fstart = base + *(const uint32_t*)dc[2];
    fh4_info fi;
    fh4_read_info((const uint8_t*)(base + *(const uint32_t*)dc[7]), &fi);
    uint32_t flags = *(uint32_t*)(rec + 4), code = *(uint32_t*)rec;
    int ip = fh4_ipstate(&fi, base, fstart, pc);
    uint64_t est = (fi.hdr & 1) ? *(uint64_t*)(frame + fi.frame) : frame;
    if (flags & 6) {
        if (!(flags & 0x20)) fh4_unwind_to(c, &fi, base, est, ip, -1);
        RET(c, 1);
        return;
    }
    const uint64_t* prm = (const uint64_t*)(rec + 32);
    if (code != CXX_CODE || *(uint32_t*)(rec + 24) < 3 || (prm[0] - 0x19930520u) > 2 || !prm[2] || !fi.try_map) { RET(c, 1); return; }
    uint64_t obj = prm[1], ti = prm[2], tbase = *(uint32_t*)(rec + 24) >= 4 ? prm[3] : 0;
    const uint8_t* tp = (const uint8_t*)(base + fi.try_map);
    uint32_t ntry = fh4_u(&tp);
    for (uint32_t i = 0; i < ntry; i++) {
        int low = (int)fh4_u(&tp), high = (int)fh4_u(&tp);
        fh4_u(&tp);
        uint32_t harr = fh4_rva(&tp);
        if (ip < low || ip > high) continue;
        const uint8_t* hp = (const uint8_t*)(base + harr);
        uint32_t nh = fh4_u(&hp);
        for (uint32_t k = 0; k < nh; k++) {
            uint8_t hh = *hp++;
            fh3_handler h = { 0 };
            if (hh & 1) h.adj = fh4_u(&hp);
            if (hh & 2) h.type = fh4_rva(&hp);
            if (hh & 4) h.catch_obj = (int32_t)fh4_u(&hp);
            h.handler = fh4_rva(&hp);
            uint64_t cont[2] = { 0, 0 };
            int ncont = (hh >> 4) & 3;
            for (int q = 0; q < ncont && q < 2; q++) cont[q] = (hh & 8) ? base + fh4_rva(&hp) : fstart + fh4_u(&hp);
            const cxx_ctype* ct = cxx_match(&h, base, ti, tbase);
            if (!ct) continue;
            int depth = y0_eh_depth() - 1;
            cxx_build_catch_obj(c, &h, base, ct, tbase, obj, est);
            uint8_t* fctx = malloc(0x4d0);
            if (!y0_unwind_frames(c, rec, frame, est, fctx)) y0_fatal("C++ catch: could not unwind to frame %llx", (unsigned long long)est);
            fh4_unwind_to(c, &fi, base, est, ip, low);
            cur_cxx saved = cxx_cur;
            cxx_cur = (cur_cxx){ obj, ti, tbase };
            cxx_uncaught--;
            cur_exc = (uint64_t)rec;
            y0_cont_push(fctx);
            uint64_t a[2] = { est, est };
            uint64_t r = y0_guest_call(c, base + h.handler, 2, a);
            y0_cont_pop();
            uint64_t contaddr = ncont ? (ncont > 1 && r == 1 ? cont[1] : cont[0]) : r;
            uint32_t dtor = ((const uint32_t*)ti)[1];
            if (dtor) { uint64_t d[1] = { obj }; y0_guest_call(c, tbase + dtor, 1, d); }
            cxx_cur = saved;
            cur_exc = 0;
            y0_resume_ctx(c, fctx, contaddr, depth);
        }
    }
    RET(c, 1);
}
static void h___AdjustPointer(y0_ctx* c) { RET(c, adjust_ptr(c->rcx, (const cxx_ctype*)(c->rdx - 8))); }
static void h___std_terminate(y0_ctx* c) { fprintf(stderr, "terminate called\n"); finish(3); }
static void h___uncaught_exceptions(y0_ctx* c) { RET(c, cxx_uncaught > 0 ? cxx_uncaught : 0); }
static void h___uncaught_exception(y0_ctx* c) { RET(c, cxx_uncaught > 0); }
static void h__beginthreadex(y0_ctx* c) { y0_host_impl("kernel32", "CreateThread")(c); }
static void h__beginthread(y0_ctx* c) {
    uint64_t* sp = (uint64_t*)c->rsp;
    uint64_t start = c->rcx, stack = (uint32_t)c->rdx, arg = c->r8, s5 = sp[5], s6 = sp[6];
    c->rcx = 0; c->rdx = stack; c->r8 = start; c->r9 = arg; sp[5] = 0; sp[6] = 0;
    y0_host_impl("kernel32", "CreateThread")(c);
    sp[5] = s5; sp[6] = s6;
    if (!c->rax) c->rax = (uint64_t)-1;
}
static void h__endthreadex(y0_ctx* c) { y0_hostfn fn = y0_host_impl("kernel32", "ExitThread"); fn(c); }
static void h__endthread(y0_ctx* c) { c->rcx = 0; h__endthreadex(c); }
static void h_system(y0_ctx* c) { RET(c, c->rcx ? (uint32_t)-1 : 0); }

#define M1(n) static void h_##n(y0_ctx* c) { RETD(c, n(XD(c, 0))); }
#define M2(n) static void h_##n(y0_ctx* c) { RETD(c, n(XD(c, 0), XD(c, 1))); }
#define F1(n) static void h_##n(y0_ctx* c) { RETF(c, n(XF(c, 0))); }
#define F2(n) static void h_##n(y0_ctx* c) { RETF(c, n(XF(c, 0), XF(c, 1))); }
M1(acos) M1(asin) M1(atan) M1(ceil) M1(cos) M1(cosh) M1(exp) M1(fabs) M1(floor) M1(log) M1(log10) M1(sin) M1(sinh) M1(sqrt)
M1(tan) M1(tanh) M1(cbrt) M1(exp2) M1(log2) M1(log1p) M1(expm1) M1(round) M1(trunc) M1(rint) M1(nearbyint) M1(erf) M1(erfc)
M1(lgamma) M1(tgamma) M1(acosh) M1(asinh) M1(atanh) M1(logb)
M2(atan2) M2(fmod) M2(pow) M2(hypot) M2(fmin) M2(fmax) M2(fdim) M2(copysign) M2(remainder) M2(nextafter)
F1(acosf) F1(asinf) F1(atanf) F1(ceilf) F1(cosf) F1(coshf) F1(expf) F1(fabsf) F1(floorf) F1(logf) F1(log10f) F1(sinf) F1(sinhf)
F1(sqrtf) F1(tanf) F1(tanhf) F1(cbrtf) F1(exp2f) F1(log2f) F1(log1pf) F1(expm1f) F1(roundf) F1(truncf) F1(rintf) F1(nearbyintf)
F1(erff) F1(erfcf) F1(lgammaf) F1(tgammaf) F1(acoshf) F1(asinhf) F1(atanhf) F1(logbf)
F2(atan2f) F2(fmodf) F2(powf) F2(hypotf) F2(fminf) F2(fmaxf) F2(fdimf) F2(copysignf) F2(remainderf) F2(nextafterf)
static void h__hypot(y0_ctx* c) { h_hypot(c); }
static void h__hypotf(y0_ctx* c) { h_hypotf(c); }
static void h__copysign(y0_ctx* c) { h_copysign(c); }
static void h__nextafter(y0_ctx* c) { h_nextafter(c); }
static void h__logb(y0_ctx* c) { h_logb(c); }
static void h__chgsign(y0_ctx* c) { RETD(c, -XD(c, 0)); }
static void h_fma(y0_ctx* c) { RETD(c, fma(XD(c, 0), XD(c, 1), XD(c, 2))); }
static void h_fmaf(y0_ctx* c) { RETF(c, fmaf(XF(c, 0), XF(c, 1), XF(c, 2))); }
static void h_ldexp(y0_ctx* c) { RETD(c, ldexp(XD(c, 0), (int)c->rdx)); }
static void h_ldexpf(y0_ctx* c) { RETF(c, ldexpf(XF(c, 0), (int)c->rdx)); }
static void h_scalbn(y0_ctx* c) { h_ldexp(c); }
static void h_scalbnf(y0_ctx* c) { h_ldexpf(c); }
static void h_frexp(y0_ctx* c) { int e = 0; double m = frexp(XD(c, 0), &e); if (c->rdx) *(int*)c->rdx = e; RETD(c, m); }
static void h_frexpf(y0_ctx* c) { int e = 0; float m = frexpf(XF(c, 0), &e); if (c->rdx) *(int*)c->rdx = e; RETF(c, m); }
static void h_modf(y0_ctx* c) { double ip; double f = modf(XD(c, 0), &ip); if (c->rdx) *(double*)c->rdx = ip; RETD(c, f); }
static void h_modff(y0_ctx* c) { float ip; float f = modff(XF(c, 0), &ip); if (c->rdx) *(float*)c->rdx = ip; RETF(c, f); }
static void h_remquo(y0_ctx* c) { int q; double r = remquo(XD(c, 0), XD(c, 1), &q); if (c->r8) *(int*)c->r8 = q; RETD(c, r); }
static void h_ilogb(y0_ctx* c) { RET(c, (uint32_t)ilogb(XD(c, 0))); }
static void h_lround(y0_ctx* c) { RET(c, (uint32_t)(int32_t)lround(XD(c, 0))); }
static void h_llround(y0_ctx* c) { RET(c, (uint64_t)llround(XD(c, 0))); }
static void h_lrint(y0_ctx* c) { RET(c, (uint32_t)(int32_t)lrint(XD(c, 0))); }
static void h_llrint(y0_ctx* c) { RET(c, (uint64_t)llrint(XD(c, 0))); }
static void h_lroundf(y0_ctx* c) { RET(c, (uint32_t)(int32_t)lroundf(XF(c, 0))); }
static void h_lrintf(y0_ctx* c) { RET(c, (uint32_t)(int32_t)lrintf(XF(c, 0))); }
static void h_nan(y0_ctx* c) { RETD(c, NAN); }
static void h_nanf(y0_ctx* c) { RETF(c, NAN); }
static void h__isnan(y0_ctx* c) { RET(c, isnan(XD(c, 0)) ? 1 : 0); }
static void h__isnanf(y0_ctx* c) { RET(c, isnan(XF(c, 0)) ? 1 : 0); }
static void h__finite(y0_ctx* c) { RET(c, isfinite(XD(c, 0)) ? 1 : 0); }
static void h__finitef(y0_ctx* c) { RET(c, isfinite(XF(c, 0)) ? 1 : 0); }
static int dclass(double v) { return isnan(v) ? 2 : isinf(v) ? 1 : v == 0 ? 0 : isnormal(v) ? -1 : -2; }
static void h__dclass(y0_ctx* c) { RET(c, (uint32_t)(int16_t)dclass(XD(c, 0))); }
static void h__fdclass(y0_ctx* c) { RET(c, (uint32_t)(int16_t)dclass(XF(c, 0))); }
static void h__dtest(y0_ctx* c) { RET(c, (uint32_t)(int16_t)dclass(*(double*)c->rcx)); }
static void h__fdtest(y0_ctx* c) { RET(c, (uint32_t)(int16_t)dclass(*(float*)c->rcx)); }
static void h__dsign(y0_ctx* c) { RET(c, signbit(XD(c, 0)) ? 0x8000 : 0); }
static void h__fdsign(y0_ctx* c) { RET(c, signbit(XF(c, 0)) ? 0x8000 : 0); }
static void h__fpclass(y0_ctx* c) {
    double v = XD(c, 0);
    int neg = signbit(v) != 0;
    uint32_t r = isnan(v) ? 2 : isinf(v) ? (neg ? 4 : 0x200) : v == 0 ? (neg ? 0x20 : 0x40) : isnormal(v) ? (neg ? 8 : 0x100) : (neg ? 0x10 : 0x80);
    RET(c, r);
}
static void h__set_SSE2_enable(y0_ctx* c) { RET(c, 1); }
static uint32_t fe_bits(uint32_t e) { return e & 0x1f; }
static void h_feclearexcept(y0_ctx* c) { uint32_t e = (uint32_t)c->rcx; if (e & ~0x1fu) { RET(c, 1); return; } fp_clear(fe_bits(e)); RET(c, 0); }
static void h_fetestexcept(y0_ctx* c) { RET(c, fp_status() & fe_bits((uint32_t)c->rcx)); }
static void fe_raise(y0_ctx* c) {
    uint32_t e = (uint32_t)c->rcx;
    if (e & ~0x1fu) { RET(c, 1); return; }
    uint64_t fpsr;
    __asm__ volatile("mrs %0, fpsr" : "=r"(fpsr));
    if (e & 0x10) fpsr |= 1;
    if (e & 0x8) fpsr |= 2;
    if (e & 0x4) fpsr |= 4;
    if (e & 0x2) fpsr |= 8;
    if (e & 0x1) fpsr |= 16;
    __asm__ volatile("msr fpsr, %0" : : "r"(fpsr));
    RET(c, 0);
}
static void h_fegetround(y0_ctx* c) { RET(c, cw_from_mxcsr(c->mxcsr) & 0x300); }
static void h_fesetround(y0_ctx* c) {
    uint32_t r = (uint32_t)c->rcx;
    if (r & ~0x300u) { RET(c, 1); return; }
    fp_control(c, r, 0x300);
    RET(c, 0);
}
static void h_fegetenv(y0_ctx* c) {
    uint32_t* e = (uint32_t*)c->rcx;
    if (!e) { RET(c, 1); return; }
    e[0] = cw_from_mxcsr(c->mxcsr);
    e[1] = fp_status();
    RET(c, 0);
}
static void h_fesetenv(y0_ctx* c) {
    const uint32_t* e = (const uint32_t*)c->rcx;
    if (!e) { RET(c, 1); return; }
    fp_control(c, e[0], 0x8001f | 0x300 | 0x03000000);
    fp_clear(0x8001f);
    uint32_t s = e[1];
    y0_ctx t = *c;
    t.rcx = s & 0x1f;
    fe_raise(&t);
    RET(c, 0);
}
static void h_feholdexcept(y0_ctx* c) {
    uint32_t* e = (uint32_t*)c->rcx;
    if (!e) { RET(c, 1); return; }
    e[0] = cw_from_mxcsr(c->mxcsr);
    e[1] = fp_status();
    fp_clear(0x8001f);
    fp_control(c, 0x8001f, 0x8001f);
    RET(c, 0);
}
static void h_fegetexceptflag(y0_ctx* c) { if (!c->rcx) { RET(c, 1); return; } *(uint32_t*)c->rcx = fp_status() & fe_bits((uint32_t)c->rdx); RET(c, 0); }
static void h_fesetexceptflag(y0_ctx* c) {
    if (!c->rcx) { RET(c, 1); return; }
    uint32_t want = fe_bits((uint32_t)c->rdx);
    fp_clear(want);
    y0_ctx t = *c;
    t.rcx = *(const uint32_t*)c->rcx & want;
    fe_raise(&t);
    RET(c, 0);
}

static void h_getc(y0_ctx* c) { h_fgetc(c); }
static void h__fgetc_nolock(y0_ctx* c) { h_fgetc(c); }
static void h_putc(y0_ctx* c) { h_fputc(c); }
static void h__fputc_nolock(y0_ctx* c) { h_fputc(c); }
static void h__fread_nolock(y0_ctx* c) { h_fread(c); }
static void h__fwrite_nolock(y0_ctx* c) { h_fwrite(c); }
static void h__fseek_nolock(y0_ctx* c) { h_fseek(c); }
static void h__ftell_nolock(y0_ctx* c) { h_ftell(c); }
static void h__fflush_nolock(y0_ctx* c) { h_fflush(c); }
static void h_putwc(y0_ctx* c) { h_fputwc(c); }
static void h_getwc(y0_ctx* c) { h_fgetwc(c); }
static void h__strcmpi(y0_ctx* c) { h__stricmp(c); }
static void h___intrinsic_setjmp(y0_ctx* c) { h__setjmp(c); }
static void h__setjmpex(y0_ctx* c) { h__setjmp(c); }
static void h___intrinsic_setjmpex(y0_ctx* c) { h__setjmp(c); }
static void h_setjmp(y0_ctx* c) { h__setjmp(c); }
static void h___getmainargs(y0_ctx* c) {
    build_argv();
    pthread_mutex_lock(&envlk); build_env(); pthread_mutex_unlock(&envlk);
    if (c->rcx) *(int*)c->rcx = argc_v;
    if (c->rdx) *(char***)c->rdx = argv_v;
    if (c->r8) *(char***)c->r8 = environ_v;
    RET(c, 0);
}
static void h___wgetmainargs(y0_ctx* c) {
    build_argv();
    pthread_mutex_lock(&envlk); build_env(); pthread_mutex_unlock(&envlk);
    if (c->rcx) *(int*)c->rcx = argc_v;
    if (c->rdx) *(wch***)c->rdx = wargv_v;
    if (c->r8) *(wch***)c->r8 = wenviron_v;
    RET(c, 0);
}
static void h___set_app_type(y0_ctx* c) { h__set_app_type(c); }
static void h__amsg_exit(y0_ctx* c) { fprintf(stderr, "runtime error R60%02d\n", (int)c->rcx); finish(255); }
static pthread_mutex_t crt_locks[64];
static pthread_once_t crt_locks_once = PTHREAD_ONCE_INIT;
static void crt_locks_init(void) {
    pthread_mutexattr_t a;
    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
    for (int i = 0; i < 64; i++) pthread_mutex_init(&crt_locks[i], &a);
}
static void h__lock(y0_ctx* c) { pthread_once(&crt_locks_once, crt_locks_init); pthread_mutex_lock(&crt_locks[c->rcx & 63]); }
static void h__unlock(y0_ctx* c) { pthread_once(&crt_locks_once, crt_locks_init); pthread_mutex_unlock(&crt_locks[c->rcx & 63]); }
static void h__stat(y0_ctx* c) { h__stat64i32(c); }
static void h__wstat(y0_ctx* c) { h__wstat64i32(c); }
static void h__fstat(y0_ctx* c) { h__fstat64i32(c); }
static void h_difftime(y0_ctx* c) { h__difftime64(c); }
static void h_time(y0_ctx* c) { h__time64(c); }
static void h_gmtime(y0_ctx* c) { h__gmtime64(c); }
static void h_localtime(y0_ctx* c) { h__localtime64(c); }
static void h_mktime(y0_ctx* c) { h__mktime64(c); }
static void h_ctime(y0_ctx* c) { h__ctime64(c); }
static void h__ftime(y0_ctx* c) { h__ftime64(c); }
static char* initenv_v;
static void h___dllonexit(y0_ctx* c) {
    uint64_t fn = c->rcx;
    uint64_t** pbegin = (uint64_t**)c->rdx;
    uint64_t** pend = (uint64_t**)c->r8;
    if (!pbegin || !pend) { RET(c, 0); return; }
    size_t n = *pbegin && *pend ? (size_t)(*pend - *pbegin) : 0;
    uint64_t* t = realloc(*pbegin, (n + 1) * 8);
    if (!t) { RET(c, 0); return; }
    t[n] = fn;
    *pbegin = t;
    *pend = t + n + 1;
    RET(c, fn);
}
static void h__XcptFilter(y0_ctx* c) { RET(c, 0); }
static void h___p___initenv(y0_ctx* c) { pthread_mutex_lock(&envlk); build_env(); pthread_mutex_unlock(&envlk); RET(c, &environ_v); }
static void h___p___winitenv(y0_ctx* c) { pthread_mutex_lock(&envlk); build_env(); pthread_mutex_unlock(&envlk); RET(c, &wenviron_v); }
uint64_t y0_crt_data(const char* dll, const char* name) {
    char d[16];
    size_t i = 0;
    for (; dll[i] && dll[i] != '.' && i < sizeof d - 1; i++) d[i] = (char)(dll[i] | 0x20);
    d[i] = 0;
    if (strcmp(d, "msvcrt") && strcmp(d, "ucrtbase")) return 0;
    build_argv();
    pthread_mutex_lock(&envlk); build_env(); pthread_mutex_unlock(&envlk);
    pthread_once(&std_once, std_init);
    (void)initenv_v;
    if (!strcmp(name, "__argc")) return (uint64_t)&argc_v;
    if (!strcmp(name, "__argv")) return (uint64_t)&argv_v;
    if (!strcmp(name, "__wargv")) return (uint64_t)&wargv_v;
    if (!strcmp(name, "_environ") || !strcmp(name, "__initenv")) return (uint64_t)&environ_v;
    if (!strcmp(name, "_wenviron") || !strcmp(name, "__winitenv")) return (uint64_t)&wenviron_v;
    if (!strcmp(name, "_acmdln")) return (uint64_t)&acmdln;
    if (!strcmp(name, "_wcmdln")) return (uint64_t)&wcmdln;
    if (!strcmp(name, "_fmode")) return (uint64_t)&fmode_v;
    if (!strcmp(name, "_commode")) return (uint64_t)&commode_v;
    if (!strcmp(name, "_iob")) return (uint64_t)stdf;
    if (!strcmp(name, "_pctype")) { static uint64_t p; p = (uint64_t)ct(); return (uint64_t)&p; }
    if (!strcmp(name, "__mb_cur_max")) { static int one = 1; return (uint64_t)&one; }
    if (!strcmp(name, "_timezone")) { tzfill(); return (uint64_t)&tz_timezone; }
    if (!strcmp(name, "_daylight")) { tzfill(); return (uint64_t)&tz_daylight; }
    return 0;
}
static void h____lc_locale_name_func(y0_ctx* c) { static uint64_t names[6]; RET(c, names); }
static void h_lgammal(y0_ctx* c) { RETD(c, lgamma(XD(c, 0))); }
static void h__invoke_watson(y0_ctx* c) { fprintf(stderr, "[y0 crt] _invoke_watson\n"); finish(3); }
static void h___strncnt(y0_ctx* c) { RET(c, c->rcx ? strnlen((const char*)c->rcx, (size_t)c->rdx) : 0); }
static const char* const day_names[] = { "Sun", "Sunday", "Mon", "Monday", "Tue", "Tuesday", "Wed", "Wednesday", "Thu", "Thursday", "Fri", "Friday", "Sat", "Saturday" };
static const char* const mon_names[] = { "Jan", "January", "Feb", "February", "Mar", "March", "Apr", "April", "May", "May", "Jun", "June", "Jul", "July", "Aug", "August", "Sep", "September", "Oct", "October", "Nov", "November", "Dec", "December" };
static void* name_list(const char* const* v, int n, int wide) {
    size_t len = 1;
    for (int i = 0; i < n; i++) len += strlen(v[i]) + 1;
    uint8_t* out = malloc(len * (wide ? 2 : 1));
    size_t k = 0;
    for (int i = 0; i < n; i++) {
        const char* p = v[i];
        if (wide) ((wch*)out)[k++] = ':'; else out[k++] = ':';
        for (; *p; p++) { if (wide) ((wch*)out)[k++] = (wch)*p; else out[k++] = (uint8_t)*p; }
    }
    if (wide) ((wch*)out)[k] = 0; else out[k] = 0;
    return out;
}
static void h__Getdays(y0_ctx* c) { RET(c, name_list(day_names, 14, 0)); }
static void h__Getmonths(y0_ctx* c) { RET(c, name_list(mon_names, 24, 0)); }
static void h__W_Getdays(y0_ctx* c) { RET(c, name_list(day_names, 14, 1)); }
static void h__W_Getmonths(y0_ctx* c) { RET(c, name_list(mon_names, 24, 1)); }
static void* tnames(void) {
    static const char* const ampm[] = { "AM", "PM" }, * const fmts[] = { "MM/dd/yy", "dddd, MMMM dd, yyyy", "HH:mm:ss" };
    const char* nar[43];
    int k = 0;
    for (int i = 0; i < 7; i++) nar[k++] = day_names[2 * i];
    for (int i = 0; i < 7; i++) nar[k++] = day_names[2 * i + 1];
    for (int i = 0; i < 12; i++) nar[k++] = mon_names[2 * i];
    for (int i = 0; i < 12; i++) nar[k++] = mon_names[2 * i + 1];
    nar[k++] = ampm[0]; nar[k++] = ampm[1];
    for (int i = 0; i < 3; i++) nar[k++] = fmts[i];
    size_t strs = 0;
    for (int i = 0; i < 43; i++) strs += (strlen(nar[i]) + 1) * 3;
    size_t hdr = 43 * 8 + 8 + 44 * 8;
    uint8_t* b = calloc(1, hdr + strs + 16);
    uint64_t* np = (uint64_t*)b;
    int32_t* ints = (int32_t*)(b + 43 * 8);
    uint64_t* wp = (uint64_t*)(b + 43 * 8 + 8);
    uint8_t* sp = b + hdr;
    ints[0] = 1;
    ints[1] = 1;
    for (int i = 0; i < 43; i++) {
        size_t l = strlen(nar[i]) + 1;
        memcpy(sp, nar[i], l);
        np[i] = (uint64_t)sp;
        sp += l;
    }
    sp = (uint8_t*)(((uint64_t)sp + 1) & ~1ull);
    for (int i = 0; i < 43; i++) {
        wch* w = (wch*)sp;
        size_t l = strlen(nar[i]);
        for (size_t q = 0; q <= l; q++) w[q] = (wch)(uint8_t)nar[i][q];
        wp[i] = (uint64_t)w;
        sp += (l + 1) * 2;
    }
    static const wch en[] = { 'e', 'n', '-', 'U', 'S', 0 };
    wp[43] = (uint64_t)en;
    return b;
}
static void h__Gettnames(y0_ctx* c) { RET(c, tnames()); }
static void h__W_Gettnames(y0_ctx* c) { RET(c, tnames()); }
static void h__Strftime(y0_ctx* c) { h_strftime(c); }
static void h__Wcsftime(y0_ctx* c) { h_wcsftime(c); }
static void h__mbspbrk(y0_ctx* c) { RET(c, (uint64_t)strpbrk((const char*)c->rcx, (const char*)c->rdx)); }
static void h__cputs(y0_ctx* c) { fputs((const char*)c->rcx, stderr); RET(c, 0); }
static void h__dpcomp(y0_ctx* c) { double a = XD(c, 0), b = XD(c, 1); RET(c, a < b ? 1 : a == b ? 2 : a > b ? 4 : 0); }
#define E(n) { "ucrtbase", #n, h_##n },
const y0_export y0_crt_exports[] = {
    E(_errno) E(__doserrno) E(_get_errno) E(_set_errno) E(strerror) E(strerror_s) E(_wcserror) E(perror)
    E(__p___argc) E(__p___argv) E(__p___wargv) E(__p__acmdln) E(__p__wcmdln) E(__p__environ) E(__p__wenviron) E(__p__pgmptr)
    E(_configure_narrow_argv) E(_configure_wide_argv) E(__initialize_lconv_for_unsigned_char) E(__telemetry_main_invoke_trigger) E(__telemetry_main_return_trigger) E(_initialize_narrow_environment) E(_initialize_wide_environment) E(_get_initial_narrow_environment) E(_get_initial_wide_environment)
    E(_get_narrow_winmain_command_line) E(_get_wide_winmain_command_line)
    E(getenv) E(_wgetenv) E(getenv_s) E(_dupenv_s) E(_putenv) E(_wputenv) E(_putenv_s)
    E(_initialize_onexit_table) E(_register_onexit_function) E(_execute_onexit_table) E(_crt_atexit) E(atexit) E(_onexit)
    E(_crt_at_quick_exit) E(at_quick_exit) E(exit) E(_exit) E(_Exit) E(quick_exit) E(_cexit) E(_c_exit) E(abort) E(terminate)
    E(_invalid_parameter_noinfo) E(_invalid_parameter_noinfo_noreturn) E(_initterm) E(_initterm_e) E(_set_app_type)
    E(__setusermatherr) E(_set_new_mode) E(_query_new_mode) E(_set_new_handler) E(_query_new_handler) E(_callnewh)
    E(_configthreadlocale) E(_set_invalid_parameter_handler) E(_get_invalid_parameter_handler)
    E(_set_thread_local_invalid_parameter_handler) E(_set_purecall_handler) E(_purecall) E(__p__fmode) E(__p__commode)
    E(_set_fmode) E(_get_fmode) E(_seh_filter_exe) E(_seh_filter_dll) E(_register_thread_local_exe_atexit_callback)
    E(_set_abort_behavior) E(signal) E(raise) E(_crt_debugger_hook) E(__acrt_initialize) E(_controlfp) E(_controlfp_s)
    E(_control87) E(_clearfp) E(_statusfp) E(_fpreset) E(__fpe_flt_rounds) E(_resetstkoflw) E(_getpid)
    E(malloc) E(calloc) E(realloc) E(_recalloc) E(free) E(_msize) E(_expand) E(_aligned_malloc) E(_aligned_free)
    E(_aligned_realloc) E(_aligned_msize) E(_aligned_offset_malloc) E(_heapchk) E(_get_heap_handle)
    E(__acrt_iob_func) E(__iob_func) E(fopen) E(fopen_s) E(_fsopen) E(_wfopen) E(_wfopen_s) E(_wfsopen) E(freopen) E(fclose)
    E(_fcloseall) E(fgetc) E(getc) E(_fgetc_nolock) E(getchar) E(fputc) E(putc) E(_fputc_nolock) E(putchar) E(fputs) E(puts) E(fgets) E(fread)
    E(_fread_nolock) E(fwrite) E(_fwrite_nolock) E(ungetc) E(fseek) E(_fseeki64) E(_fseek_nolock) E(ftell) E(_ftelli64) E(_ftell_nolock) E(rewind) E(fgetpos)
    E(fsetpos) E(feof) E(ferror) E(clearerr) E(clearerr_s) E(fflush) E(_fflush_nolock) E(_fileno) E(setvbuf) E(setbuf) E(_lock_file) E(_unlock_file)
    E(tmpfile) E(_setmode) E(_isatty)
    E(__stdio_common_vsprintf) E(__stdio_common_vswprintf) E(__stdio_common_vsprintf_p) E(__stdio_common_vswprintf_p) E(__stdio_common_vsprintf_s) E(__stdio_common_vswprintf_s)
    E(__stdio_common_vsnprintf_s) E(__stdio_common_vsnwprintf_s) E(__stdio_common_vfprintf) E(__stdio_common_vfwprintf)
    E(__stdio_common_vfprintf_s) E(__stdio_common_vfwprintf_s) E(__stdio_common_vfprintf_p) E(_set_printf_count_output)
    E(_get_printf_count_output) E(__stdio_common_vsscanf) E(__stdio_common_vswscanf) E(__stdio_common_vfscanf)
    E(__stdio_common_vfwscanf) E(fputwc) E(putwc) E(putwchar) E(fputws) E(_putws) E(fgetwc) E(getwc) E(getwchar) E(ungetwc) E(fgetws)
    E(memcpy) E(memmove) E(memchr) E(memset) E(memcmp) E(strlen) E(strnlen) E(strcpy) E(strncpy) E(strcat) E(strncat) E(strchr)
    E(strrchr) E(strstr) E(strspn) E(strcspn) E(strpbrk) E(strcmp) E(strncmp) E(strcoll) E(_stricoll) E(strxfrm) E(_stricmp)
    E(_strcmpi) E(_strnicmp) E(_strdup) E(_strlwr) E(_strupr) E(_strlwr_s) E(_strupr_s) E(_strrev) E(_strset) E(_strnset) E(strtok)
    E(strtok_s) E(strcpy_s) E(strncpy_s) E(strcat_s) E(strncat_s) E(memcpy_s) E(memmove_s)
    E(__pctype_func) E(__pwctype_func) E(_isctype) E(_isctype_l) E(___mb_cur_max_func) E(__ctype_get_mb_cur_max) E(___lc_codepage_func)
    E(___lc_collate_cp_func) E(isalpha) E(isupper) E(islower) E(isdigit) E(isxdigit) E(isspace) E(ispunct) E(isalnum) E(isprint)
    E(isgraph) E(iscntrl) E(isblank) E(toupper) E(tolower) E(_toupper) E(_tolower) E(__isascii) E(__toascii) E(iswalpha)
    E(iswupper) E(iswlower) E(iswdigit) E(iswxdigit) E(iswspace) E(iswpunct) E(iswalnum) E(iswprint) E(iswgraph) E(iswcntrl)
    E(iswblank) E(iswctype) E(towupper) E(towlower)
    E(wcslen) E(wcsnlen) E(wcscpy) E(wcsncpy) E(wcscat) E(wcsncat) E(wcscmp) E(wcsncmp) E(_wcsicmp) E(_wcsnicmp) E(wcscoll)
    E(_wcsicoll) E(wcschr) E(wcsrchr) E(wcsstr) E(wcsspn) E(wcscspn) E(wcspbrk) E(wcstok) E(wcstok_s) E(_wcsdup) E(_wcslwr)
    E(_wcsupr) E(_wcslwr_s) E(_wcsupr_s) E(wcscpy_s) E(wcsncpy_s) E(wcscat_s) E(wcsncat_s) E(wmemcpy) E(wmemmove) E(wmemset)
    E(wmemcmp) E(wmemchr)
    E(strtol) E(strtoul) E(strtoll) E(strtoull) E(_strtoi64) E(_strtoui64) E(strtoimax) E(strtoumax) E(atoi) E(atol) E(atoll)
    E(_atoi64) E(strtod) E(strtold) E(strtof) E(atof) E(_atof_l) E(_strtod_l) E(wcstol) E(wcstoul) E(wcstoll) E(wcstoull)
    E(_wcstoi64) E(_wcstoui64) E(wcstod) E(wcstof) E(_wtoi) E(_wtol) E(_wtoi64) E(_wtoll) E(_wtof)
    E(_itoa) E(_ltoa) E(_ultoa) E(_i64toa) E(_ui64toa) E(_itow) E(_ltow) E(_ultow) E(_i64tow) E(_ui64tow) E(_itoa_s) E(_ltoa_s)
    E(_ultoa_s) E(_i64toa_s) E(_ui64toa_s) E(_itow_s) E(_i64tow_s)
    E(mbstowcs) E(wcstombs) E(mbstowcs_s) E(wcstombs_s) E(mbtowc) E(wctomb) E(wctomb_s) E(mblen) E(btowc) E(wctob) E(mbrtowc)
    E(wcrtomb) E(mbsinit)
    E(qsort) E(qsort_s) E(bsearch) E(bsearch_s) E(_lfind) E(srand) E(rand) E(rand_s) E(abs) E(labs) E(llabs) E(_abs64) E(imaxabs)
    E(div) E(ldiv) E(lldiv) E(imaxdiv)
    E(setlocale) E(_wsetlocale) E(localeconv) E(_create_locale) E(_free_locale) E(_get_current_locale) E(_lock_locales)
    E(_unlock_locales) E(___acrt_get_locale_data_prefix)
    E(_time64) E(_time32) E(_gmtime64) E(_localtime64) E(_gmtime32) E(_localtime32) E(_gmtime64_s) E(_localtime64_s)
    E(_gmtime32_s) E(_localtime32_s) E(_mktime64) E(_mktime32) E(_mkgmtime64) E(_mkgmtime32) E(_difftime64) E(_difftime32)
    E(clock) E(strftime) E(_strftime_l) E(wcsftime) E(_tzset) E(_get_timezone) E(_get_daylight) E(_get_dstbias) E(__timezone)
    E(__daylight) E(__tzname) E(_ftime64) E(_ftime64_s) E(_timespec64_get) E(timespec_get) E(_strdate) E(_strtime) E(asctime)
    E(_ctime64)
    E(_open) E(_wopen) E(_sopen) E(_sopen_s) E(_wsopen_s) E(_sopen_dispatch) E(_wsopen_dispatch) E(_read) E(_write) E(_close)
    E(_lseek) E(_lseeki64) E(_tell) E(_telli64) E(_filelength) E(_filelengthi64) E(_chsize_s) E(_chsize) E(_eof) E(_dup)
    E(_dup2) E(_commit) E(_locking) E(_umask) E(_get_osfhandle) E(_open_osfhandle)
    E(_stat64i32) E(_stat64) E(_stat32) E(_stat32i64) E(_wstat64i32) E(_wstat64) E(_wstat32) E(_fstat64i32) E(_fstat64)
    E(_fstat32) E(_access) E(_access_s) E(_waccess) E(_waccess_s) E(remove) E(_unlink) E(_mkdir) E(_rmdir) E(rename) E(_chmod)
    E(_wremove) E(_wunlink) E(_wmkdir) E(_wrmdir) E(_wrename) E(_wchmod) E(_getcwd) E(_wgetcwd) E(_getdrive)
    E(_get_stream_buffer_pointers) E(_chdir) E(_wchdir) E(_fullpath) E(_wfullpath) E(_assert) E(_wassert) E(_findclose)
    E(_findfirst32) E(_findnext32) E(_wfindfirst32) E(_wfindnext32) E(_findfirst32i64) E(_findnext32i64) E(_wfindfirst32i64)
    E(_wfindnext32i64) E(_findfirst64i32) E(_findnext64i32) E(_wfindfirst64i32) E(_wfindnext64i32) E(_findfirst64)
    E(_findnext64) E(_wfindfirst64) E(_wfindnext64) E(_findfirst) E(_findnext) E(_wfindfirst) E(_wfindnext)
    E(_findfirsti64) E(_findnexti64) E(_wfindfirsti64) E(_wfindnexti64)
    E(_setjmp) E(__intrinsic_setjmp) E(_setjmpex) E(__intrinsic_setjmpex) E(setjmp) E(longjmp)
    E(__C_specific_handler) E(__current_exception) E(__current_exception_context) E(__processing_throw)
    E(__RTtypeid) E(__RTCastToVoid) E(__RTDynamicCast) E(__std_type_info_destroy_list) E(__std_type_info_compare) E(__std_type_info_hash) E(__std_type_info_name)
    E(__std_exception_copy) E(__std_exception_destroy) E(_CxxThrowException) E(__CxxFrameHandler3) E(__CxxFrameHandler) E(__CxxFrameHandler4) E(__AdjustPointer)
    E(_mbspbrk) E(_cputs) E(_dpcomp) E(___lc_locale_name_func) E(lgammal) E(_invoke_watson) E(__strncnt) E(_Getdays) E(_Getmonths) E(_W_Getdays) E(_W_Getmonths) E(_Gettnames) E(_W_Gettnames) E(_Strftime) E(_Wcsftime)
    E(__std_terminate) E(__uncaught_exceptions) E(__uncaught_exception)
    E(_beginthreadex) E(_beginthread) E(_endthreadex) E(_endthread) E(system)
    E(acos) E(asin) E(atan) E(ceil) E(cos) E(cosh) E(exp) E(fabs) E(floor) E(log) E(log10) E(sin) E(sinh) E(sqrt) E(tan) E(tanh)
    E(cbrt) E(exp2) E(log2) E(log1p) E(expm1) E(round) E(trunc) E(rint) E(nearbyint) E(erf) E(erfc) E(lgamma) E(tgamma)
    E(acosh) E(asinh) E(atanh) E(logb) E(atan2) E(fmod) E(pow) E(hypot) E(fmin) E(fmax) E(fdim) E(copysign) E(remainder)
    E(nextafter) E(acosf) E(asinf) E(atanf) E(ceilf) E(cosf) E(coshf) E(expf) E(fabsf) E(floorf) E(logf) E(log10f) E(sinf)
    E(sinhf) E(sqrtf) E(tanf) E(tanhf) E(cbrtf) E(exp2f) E(log2f) E(log1pf) E(expm1f) E(roundf) E(truncf) E(rintf)
    E(nearbyintf) E(erff) E(erfcf) E(lgammaf) E(tgammaf) E(acoshf) E(asinhf) E(atanhf) E(logbf) E(atan2f) E(fmodf) E(powf)
    E(hypotf) E(fminf) E(fmaxf) E(fdimf) E(copysignf) E(remainderf) E(nextafterf) E(_hypot) E(_hypotf) E(_copysign)
    E(_nextafter) E(_logb) E(_chgsign) E(fma) E(fmaf) E(ldexp) E(ldexpf) E(scalbn) E(scalbnf) E(frexp) E(frexpf) E(modf)
    E(modff) E(remquo) E(ilogb) E(lround) E(llround) E(lrint) E(llrint) E(lroundf) E(lrintf) E(nan) E(nanf) E(_isnan)
    E(_isnanf) E(_finite) E(_finitef) E(_dclass) E(_fdclass) E(_dtest) E(_fdtest) E(_dsign) E(_fdsign) E(_fpclass)
    E(fprintf) E(fwprintf) E(printf) E(wprintf) E(vfprintf) E(vfwprintf) E(vprintf) E(sprintf) E(swprintf) E(_snprintf)
    E(_snwprintf) E(vsprintf) E(_vsnprintf) E(_vsnwprintf) E(_vscprintf) E(_scprintf) E(sscanf) E(swscanf) E(fscanf)
    E(__getmainargs) E(__wgetmainargs) E(__set_app_type) E(_amsg_exit) E(_lock) E(_unlock) E(_stat) E(_wstat) E(_fstat)
    E(__dllonexit) E(_XcptFilter) E(__p___initenv) E(__p___winitenv)
    E(difftime) E(time) E(gmtime) E(localtime) E(mktime) E(ctime) E(_ftime)
    E(_set_SSE2_enable) E(feclearexcept) E(fetestexcept) E(fegetround) E(fesetround) E(fegetenv) E(fesetenv) E(feholdexcept) E(fegetexceptflag) E(fesetexceptflag)
};
const size_t y0_crt_nexports = sizeof y0_crt_exports / sizeof y0_crt_exports[0];
