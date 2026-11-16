#include "host.h"
#include <string.h>
#include <strings.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <dirent.h>
#include <fnmatch.h>
#include <time.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/sysctl.h>
#include <malloc/malloc.h>
#include <mach/mach_time.h>
#include <libgen.h>

enum { H_FREE, H_FILE, H_EVENT, H_SEM, H_MUTEX, H_THREAD, H_MAPPING, H_FIND };

typedef struct hobj {
    int type;
    int fd;
    pthread_mutex_t m;
    pthread_cond_t cv;
    int manual, signaled, suspended;
    long count, max;
    pthread_t owner;
    int recursion;
    pthread_t thread;
    uint64_t exit_code;
    DIR* dir;
    char pattern[256];
    char dirpath[1024];
    uint64_t map_size;
} hobj;

#define HMAX 65536
static hobj* handles[HMAX];
static pthread_mutex_t hlock = PTHREAD_MUTEX_INITIALIZER;
static __thread uint32_t last_error;

static uint64_t hnew(int type) {
    pthread_mutex_lock(&hlock);
    for (int i = 1; i < HMAX; i++)
        if (!handles[i]) {
            hobj* o = calloc(1, sizeof *o);
            o->type = type;
            o->fd = -1;
            pthread_mutex_init(&o->m, NULL);
            pthread_cond_init(&o->cv, NULL);
            handles[i] = o;
            pthread_mutex_unlock(&hlock);
            return (uint64_t)i * 4;
        }
    pthread_mutex_unlock(&hlock);
    y0_fatal("handle table full");
}

static hobj* hget(uint64_t h) {
    if (h & 3 || h / 4 >= HMAX) return NULL;
    return handles[h / 4];
}

static uint64_t stdhandles[3];

#define INVALID_HANDLE 0xffffffffffffffffull

static size_t wlen(const uint16_t* s) { size_t n = 0; while (s[n]) n++; return n; }

static void w2u(const uint16_t* w, char* out, size_t cap) {
    size_t o = 0;
    for (size_t i = 0; w[i] && o + 4 < cap; i++) {
        uint32_t cp = w[i];
        if (cp >= 0xd800 && cp < 0xdc00 && w[i + 1] >= 0xdc00 && w[i + 1] < 0xe000) { cp = 0x10000 + ((cp - 0xd800) << 10) + (w[i + 1] - 0xdc00); i++; }
        if (cp < 0x80) out[o++] = (char)cp;
        else if (cp < 0x800) { out[o++] = (char)(0xc0 | cp >> 6); out[o++] = (char)(0x80 | (cp & 63)); }
        else if (cp < 0x10000) { out[o++] = (char)(0xe0 | cp >> 12); out[o++] = (char)(0x80 | ((cp >> 6) & 63)); out[o++] = (char)(0x80 | (cp & 63)); }
        else { out[o++] = (char)(0xf0 | cp >> 18); out[o++] = (char)(0x80 | ((cp >> 12) & 63)); out[o++] = (char)(0x80 | ((cp >> 6) & 63)); out[o++] = (char)(0x80 | (cp & 63)); }
    }
    out[o] = 0;
}

static size_t u2w(const char* s, uint16_t* out, size_t cap) {
    size_t o = 0;
    const uint8_t* p = (const uint8_t*)s;
    while (*p && o + 2 < cap) {
        uint32_t cp;
        if (*p < 0x80) cp = *p++;
        else if ((*p & 0xe0) == 0xc0) { cp = (*p & 31) << 6 | (p[1] & 63); p += 2; }
        else if ((*p & 0xf0) == 0xe0) { cp = (*p & 15) << 12 | (p[1] & 63) << 6 | (p[2] & 63); p += 3; }
        else { cp = (*p & 7) << 18 | (p[1] & 63) << 12 | (p[2] & 63) << 6 | (p[3] & 63); p += 4; }
        if (cp >= 0x10000) { cp -= 0x10000; out[o++] = (uint16_t)(0xd800 + (cp >> 10)); out[o++] = (uint16_t)(0xdc00 + (cp & 0x3ff)); }
        else out[o++] = (uint16_t)cp;
    }
    out[o] = 0;
    return o;
}

static char game_root[1024];
char y0_game_name[64] = "Yakuza0";
static char user_root[1024];

static void winpath(const char* in, char* out, size_t cap) {
    char tmp[1024];
    snprintf(tmp, sizeof tmp, "%s", in);
    for (char* p = tmp; *p; p++) if (*p == '\\') *p = '/';
    const char* s = tmp;
    int drive = ((s[0] | 32) >= 'a' && (s[0] | 32) <= 'z') && s[1] == ':';
    if (!drive) { snprintf(out, cap, "%s", s); return; }
    s += 2;
    size_t gl = strlen(y0_game_name);
    if (s[0] == '/' && !strncasecmp(s + 1, y0_game_name, gl) && (s[gl + 1] == '/' || !s[gl + 1])) snprintf(out, cap, "%s%s", game_root, s + gl + 1);
    else if (!strncasecmp(s, "/users/player", 13) && (s[13] == '/' || !s[13])) snprintf(out, cap, "%s/home%s", user_root, s + 13);
    else snprintf(out, cap, "%s/c%s", user_root, s);
}

static uint32_t errno_to_win(int e) {
    switch (e) {
    case ENOENT: return 2;
    case ENOTDIR: return 3;
    case EACCES: case EPERM: return 5;
    case EEXIST: return 183;
    case ENOSPC: return 112;
    default: return 31;
    }
}

static void h_GetLastError(y0_ctx* c) { RET(c, last_error); }
static void h_SetLastError(y0_ctx* c) { last_error = (uint32_t)c->rcx; }

static void h_GetProcessHeap(y0_ctx* c) { RET(c, 0x100000); }

static void h_HeapAlloc(y0_ctx* c) {
    uint32_t flags = (uint32_t)c->rdx;
    size_t n = c->r8 ? c->r8 : 1;
    void* p = (flags & 8) ? calloc(1, n) : malloc(n);
    RET(c, p);
}
static void h_HeapFree(y0_ctx* c) { free((void*)c->r8); RET(c, 1); }
static void h_HeapReAlloc(y0_ctx* c) {
    uint32_t flags = (uint32_t)c->rdx;
    void* old = (void*)c->r8;
    size_t n = c->r9 ? c->r9 : 1;
    if (flags & 0x10) { RET(c, 0); return; }
    size_t was = old ? malloc_size(old) : 0;
    void* p = realloc(old, n);
    if (p && (flags & 8) && n > was) memset((char*)p + was, 0, n - was);
    RET(c, p);
}
static void h_HeapSize(y0_ctx* c) { RET(c, c->r8 ? malloc_size((void*)c->r8) : (uint64_t)-1); }
static void h_HeapQueryInformation(y0_ctx* c) { RET(c, 0); }

static void h_VirtualAlloc(y0_ctx* c) {
    uint64_t addr = c->rcx, size = c->rdx;
    uint32_t type = (uint32_t)c->r8;
    size = (size + 0xfff) & ~0xfffull;
    if (addr && (type & 0x1000) && !(type & 0x2000)) {
        addr &= ~0xfffull;
        RET(c, addr);
        return;
    }
    void* p = mmap((void*)addr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (p == MAP_FAILED || (addr && (uint64_t)p != addr)) {
        if (p != MAP_FAILED) munmap(p, size);
        last_error = 8;
        RET(c, 0);
        return;
    }
    RET(c, p);
}
static void h_VirtualFree(y0_ctx* c) {
    if (c->rdx) madvise((void*)c->rcx, c->rdx, MADV_FREE);
    RET(c, 1);
}
static void h_VirtualProtect(y0_ctx* c) {
    if (c->r9) *(uint32_t*)c->r9 = 0x04;
    RET(c, 1);
}
static void h_WriteProcessMemory(y0_ctx* c) {
    memcpy((void*)c->rdx, (void*)c->r8, c->r9);
    uint64_t* written = (uint64_t*)ARG(c, 4);
    if (written) *written = c->r9;
    RET(c, 1);
}

static void h_GetSystemInfo(y0_ctx* c) {
    uint8_t* si = (uint8_t*)c->rcx;
    memset(si, 0, 48);
    uint16_t arch = 9;
    uint32_t page = 4096, ncpu = (uint32_t)sysconf(_SC_NPROCESSORS_ONLN), gran = 65536;
    uint64_t minaddr = 0x10000, maxaddr = 0x7ffffffeffffull, mask = (1ull << ncpu) - 1;
    memcpy(si, &arch, 2);
    memcpy(si + 4, &page, 4);
    memcpy(si + 8, &minaddr, 8);
    memcpy(si + 16, &maxaddr, 8);
    memcpy(si + 24, &mask, 8);
    memcpy(si + 32, &ncpu, 4);
    uint32_t ptype = 8664;
    memcpy(si + 36, &ptype, 4);
    memcpy(si + 40, &gran, 4);
    uint16_t lvl = 6, rev = 0;
    memcpy(si + 44, &lvl, 2);
    memcpy(si + 46, &rev, 2);
}

static void h_GetProcessAffinityMask(y0_ctx* c) {
    uint64_t m = (1ull << sysconf(_SC_NPROCESSORS_ONLN)) - 1;
    if (c->rdx) *(uint64_t*)c->rdx = m;
    if (c->r8) *(uint64_t*)c->r8 = m;
    RET(c, 1);
}
static void h_SetThreadAffinityMask(y0_ctx* c) { RET(c, (1ull << sysconf(_SC_NPROCESSORS_ONLN)) - 1); }
static void h_IsProcessorFeaturePresent(y0_ctx* c) {
    uint32_t f = (uint32_t)c->rcx;
    RET(c, f == 10 || f == 13 || f == 17 || f == 23 || f == 6 || f == 3 || f == 12);
}

static mach_timebase_info_data_t tb;
static void h_QueryPerformanceFrequency(y0_ctx* c) { *(int64_t*)c->rcx = 10000000; RET(c, 1); }
static void h_QueryPerformanceCounter(y0_ctx* c) {
    if (!tb.denom) mach_timebase_info(&tb);
    uint64_t ns = mach_absolute_time() * tb.numer / tb.denom;
    *(int64_t*)c->rcx = (int64_t)(ns / 100);
    RET(c, 1);
}
static uint64_t ms_now(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000; }
static void h_GetTickCount(y0_ctx* c) { RET(c, (uint32_t)ms_now()); }
static void h_GetTickCount64(y0_ctx* c) { RET(c, ms_now()); }

static uint64_t filetime_now(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return ((uint64_t)tv.tv_sec + 11644473600ull) * 10000000ull + (uint64_t)tv.tv_usec * 10;
}
static void h_GetSystemTimeAsFileTime(y0_ctx* c) { *(uint64_t*)c->rcx = filetime_now(); }

static void ft_to_st(uint64_t ft, uint16_t* st, int local) {
    time_t t = (time_t)(ft / 10000000ull - 11644473600ull);
    struct tm tm;
    if (local) localtime_r(&t, &tm); else gmtime_r(&t, &tm);
    st[0] = (uint16_t)(tm.tm_year + 1900); st[1] = (uint16_t)(tm.tm_mon + 1); st[2] = (uint16_t)tm.tm_wday; st[3] = (uint16_t)tm.tm_mday;
    st[4] = (uint16_t)tm.tm_hour; st[5] = (uint16_t)tm.tm_min; st[6] = (uint16_t)tm.tm_sec; st[7] = (uint16_t)((ft / 10000) % 1000);
}
static void h_GetLocalTime(y0_ctx* c) { ft_to_st(filetime_now(), (uint16_t*)c->rcx, 1); }
static void h_FileTimeToSystemTime(y0_ctx* c) { ft_to_st(*(uint64_t*)c->rcx, (uint16_t*)c->rdx, 0); RET(c, 1); }
static void h_FileTimeToLocalFileTime(y0_ctx* c) {
    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);
    *(uint64_t*)c->rdx = *(uint64_t*)c->rcx + (int64_t)tm.tm_gmtoff * 10000000ll;
    RET(c, 1);
}

static void h_GetCurrentThreadId(y0_ctx* c) { uint64_t t; pthread_threadid_np(NULL, &t); RET(c, (uint32_t)t); }
static void h_GetCurrentProcess(y0_ctx* c) { RET(c, (uint64_t)-1); }
static void h_GetCurrentThread(y0_ctx* c) { RET(c, (uint64_t)-2); }
static void h_IsDebuggerPresent(y0_ctx* c) { RET(c, 0); }
static void h_OutputDebugStringA(y0_ctx* c) { y0_log("ODS: %s", (const char*)c->rcx); }
static void h_OutputDebugStringW(y0_ctx* c) { char b[2048]; w2u((const uint16_t*)c->rcx, b, sizeof b); y0_log("ODS: %s", b); }
static void h_SetUnhandledExceptionFilter(y0_ctx* c) { RET(c, 0); }
static void h_UnhandledExceptionFilter(y0_ctx* c) { RET(c, 0); }
static void h_SetPriorityClass(y0_ctx* c) { RET(c, 1); }
static void h_SetThreadPriority(y0_ctx* c) { RET(c, 1); }
static void h_GetThreadPriority(y0_ctx* c) { RET(c, 0); }
static void h_SetThreadExecutionState(y0_ctx* c) { RET(c, 0x80000000u); }
static void h_TerminateProcess(y0_ctx* c) { fflush(NULL); _exit((int)c->rdx); }
static void h_ExitProcess(y0_ctx* c) { fflush(NULL); _exit((int)c->rcx); }
static void h_EncodePointer(y0_ctx* c) { RET(c, c->rcx); }
static void h_DecodePointer(y0_ctx* c) { RET(c, c->rcx); }

#define FLS_MAX 256
static __thread uint64_t fls_vals[FLS_MAX];
static uint8_t fls_used[FLS_MAX];
static void h_FlsAlloc(y0_ctx* c) {
    pthread_mutex_lock(&hlock);
    for (int i = 0; i < FLS_MAX; i++) if (!fls_used[i]) { fls_used[i] = 1; pthread_mutex_unlock(&hlock); RET(c, i); return; }
    pthread_mutex_unlock(&hlock);
    RET(c, 0xffffffffu);
}
static void h_FlsFree(y0_ctx* c) { if (c->rcx < FLS_MAX) fls_used[c->rcx] = 0; RET(c, 1); }
static void h_FlsSetValue(y0_ctx* c) { if (c->rcx < FLS_MAX) fls_vals[c->rcx] = c->rdx; RET(c, c->rcx < FLS_MAX); }
static void h_FlsGetValue(y0_ctx* c) { RET(c, c->rcx < FLS_MAX ? fls_vals[c->rcx] : 0); }

static pthread_mutex_t* cs_mutex(uint64_t cs) {
    pthread_mutex_t** slot = (pthread_mutex_t**)cs;
    pthread_mutex_t* m = __atomic_load_n(slot, __ATOMIC_ACQUIRE);
    if (m) return m;
    pthread_mutex_t* nm = malloc(sizeof *nm);
    pthread_mutexattr_t a;
    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(nm, &a);
    pthread_mutex_t* expect = NULL;
    if (__atomic_compare_exchange_n(slot, &expect, nm, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) return nm;
    pthread_mutex_destroy(nm);
    free(nm);
    return expect;
}
static void cs_init(uint64_t cs) { memset((void*)cs, 0, 40); cs_mutex(cs); }
static void h_InitializeCriticalSection(y0_ctx* c) { cs_init(c->rcx); }
static void h_InitializeCriticalSectionAndSpinCount(y0_ctx* c) { cs_init(c->rcx); RET(c, 1); }
static void h_DeleteCriticalSection(y0_ctx* c) {
    pthread_mutex_t* m = *(pthread_mutex_t**)c->rcx;
    if (m) { pthread_mutex_destroy(m); free(m); }
    memset((void*)c->rcx, 0, 40);
}
static void h_EnterCriticalSection(y0_ctx* c) { pthread_mutex_lock(cs_mutex(c->rcx)); }
static void h_LeaveCriticalSection(y0_ctx* c) { pthread_mutex_unlock(cs_mutex(c->rcx)); }

static void h_InitOnceExecuteOnce(y0_ctx* c) {
    uint64_t* once = (uint64_t*)c->rcx;
    static pthread_mutex_t olk = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&olk);
    if (*once != 2) {
        uint64_t a[3] = { c->rcx, c->r8, c->r9 };
        if (!(uint32_t)y0_guest_call(c, c->rdx, 3, a)) { pthread_mutex_unlock(&olk); RET(c, 0); return; }
        *once = 2;
    }
    pthread_mutex_unlock(&olk);
    RET(c, 1);
}

static int64_t timeout_wait(hobj* o, uint32_t ms) {
    struct timespec ts;
    if (ms != 0xffffffffu) {
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += ms / 1000;
        ts.tv_nsec += (long)(ms % 1000) * 1000000;
        if (ts.tv_nsec >= 1000000000) { ts.tv_sec++; ts.tv_nsec -= 1000000000; }
    }
    for (;;) {
        int ready = o->type == H_EVENT ? o->signaled : o->type == H_SEM ? o->count > 0 : o->type == H_THREAD ? o->signaled :
                    o->type == H_MUTEX ? (o->recursion == 0 || pthread_equal(o->owner, pthread_self())) : 1;
        if (ready) {
            if (o->type == H_EVENT && !o->manual) o->signaled = 0;
            if (o->type == H_SEM) o->count--;
            if (o->type == H_MUTEX) { o->owner = pthread_self(); o->recursion++; }
            return 0;
        }
        if (ms == 0) return 0x102;
        int r = ms == 0xffffffffu ? pthread_cond_wait(&o->cv, &o->m) : pthread_cond_timedwait(&o->cv, &o->m, &ts);
        if (r == ETIMEDOUT) return 0x102;
    }
}

void* objc_autoreleasePoolPush(void);
void objc_autoreleasePoolPop(void* pool);
static __thread void* thread_pool;
static void drain_thread_pool(void) {
    if (!thread_pool) return;
    objc_autoreleasePoolPop(thread_pool);
    thread_pool = objc_autoreleasePoolPush();
}
static void h_WaitForSingleObject(y0_ctx* c) {
    drain_thread_pool();
    hobj* o = hget(c->rcx);
    if (c->rcx == (uint64_t)-1 || c->rcx == (uint64_t)-2) {
        uint32_t ms = (uint32_t)c->rdx;
        if (ms == 0xffffffffu) for (;;) pause();
        struct timespec d = { ms / 1000, (long)(ms % 1000) * 1000000 };
        nanosleep(&d, NULL);
        RET(c, 0x102);
        return;
    }
    if (!o) { last_error = 6; RET(c, 0xffffffffu); return; }
    pthread_mutex_lock(&o->m);
    int64_t r = timeout_wait(o, (uint32_t)c->rdx);
    pthread_mutex_unlock(&o->m);
    RET(c, r);
}

static void h_CreateEventA(y0_ctx* c) {
    uint64_t h = hnew(H_EVENT);
    hobj* o = hget(h);
    o->manual = (int)(uint32_t)c->rdx;
    o->signaled = (int)(uint32_t)c->r8;
    RET(c, h);
}
static void h_SetEvent(y0_ctx* c) {
    hobj* o = hget(c->rcx);
    if (!o) { RET(c, 0); return; }
    pthread_mutex_lock(&o->m);
    o->signaled = 1;
    pthread_cond_broadcast(&o->cv);
    pthread_mutex_unlock(&o->m);
    RET(c, 1);
}
static void h_ResetEvent(y0_ctx* c) {
    hobj* o = hget(c->rcx);
    if (!o) { RET(c, 0); return; }
    pthread_mutex_lock(&o->m);
    o->signaled = 0;
    pthread_mutex_unlock(&o->m);
    RET(c, 1);
}
static void h_CreateSemaphoreA(y0_ctx* c) {
    uint64_t h = hnew(H_SEM);
    hobj* o = hget(h);
    o->count = (long)(int32_t)c->rdx;
    o->max = (long)(int32_t)c->r8;
    RET(c, h);
}
static void h_ReleaseSemaphore(y0_ctx* c) {
    hobj* o = hget(c->rcx);
    if (!o) { RET(c, 0); return; }
    pthread_mutex_lock(&o->m);
    long prev = o->count;
    if (o->count + (long)(int32_t)c->rdx > o->max) { pthread_mutex_unlock(&o->m); last_error = 298; RET(c, 0); return; }
    o->count += (long)(int32_t)c->rdx;
    pthread_cond_broadcast(&o->cv);
    pthread_mutex_unlock(&o->m);
    if (c->r8) *(int32_t*)c->r8 = (int32_t)prev;
    RET(c, 1);
}
static void h_ReleaseMutex(y0_ctx* c) {
    hobj* o = hget(c->rcx);
    if (!o) { RET(c, 0); return; }
    pthread_mutex_lock(&o->m);
    if (o->recursion > 0) o->recursion--;
    pthread_cond_broadcast(&o->cv);
    pthread_mutex_unlock(&o->m);
    RET(c, 1);
}

static void h_Sleep(y0_ctx* c) {
    drain_thread_pool();
    uint32_t ms = (uint32_t)c->rcx;
    if (ms == 0) sched_yield();
    else if (ms == 0xffffffffu) for (;;) pause();
    else { struct timespec d = { ms / 1000, (long)(ms % 1000) * 1000000 }; nanosleep(&d, NULL); }
}
static void h_SleepEx(y0_ctx* c) { h_Sleep(c); RET(c, 0); }

typedef struct { uint64_t start, param, handle; } thread_start;

static void* thread_main(void* arg) {
    thread_start ts = *(thread_start*)arg;
    free(arg);
    size_t ssz = 8 << 20;
    uint8_t* stack = mmap(NULL, ssz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    y0_ctx* c = calloc(1, sizeof *c);
    y0_tls_ctx = c;
    c->mxcsr = 0x1f80;
    c->gs_base = y0_new_teb((uint64_t)stack + ssz, (uint64_t)stack);
    y0_thread_tls_init(c->gs_base);
    c->rsp = ((uint64_t)stack + ssz - 64) & ~0xfull;
    c->rsp -= 8;
    *(uint64_t*)c->rsp = 0;
    c->rcx = ts.param;
    hobj* o = hget(ts.handle);
    pthread_mutex_lock(&o->m);
    while (o->suspended) pthread_cond_wait(&o->cv, &o->m);
    pthread_mutex_unlock(&o->m);
    thread_pool = objc_autoreleasePoolPush();
    y0_dispatch(c, ts.start);
    objc_autoreleasePoolPop(thread_pool);
    thread_pool = NULL;
    pthread_mutex_lock(&o->m);
    o->exit_code = (uint32_t)c->rax;
    o->signaled = 1;
    pthread_cond_broadcast(&o->cv);
    pthread_mutex_unlock(&o->m);
    return NULL;
}

static void h_CreateThread(y0_ctx* c) {
    uint64_t h = hnew(H_THREAD);
    hobj* o = hget(h);
    o->exit_code = 259;
    thread_start* ts = malloc(sizeof *ts);
    ts->start = c->r8;
    ts->param = c->r9;
    ts->handle = h;
    uint32_t flags = (uint32_t)ARG(c, 4);
    uint32_t* tid = (uint32_t*)ARG(c, 5);
    o->suspended = (flags & 4) != 0;
    pthread_attr_t a;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, 16 << 20);
    pthread_create(&o->thread, &a, thread_main, ts);
    pthread_detach(o->thread);
    if (tid) { uint64_t t; pthread_threadid_np(o->thread, &t); *tid = (uint32_t)t; }
    RET(c, h);
}
static void h_ResumeThread(y0_ctx* c) {
    hobj* o = hget(c->rcx);
    if (!o) { RET(c, 0xffffffffu); return; }
    pthread_mutex_lock(&o->m);
    int prev = o->suspended;
    if (prev) o->suspended--;
    pthread_cond_broadcast(&o->cv);
    pthread_mutex_unlock(&o->m);
    RET(c, (uint32_t)prev);
}
static void h_GetExitCodeThread(y0_ctx* c) {
    hobj* o = hget(c->rcx);
    if (!o) { RET(c, 0); return; }
    *(uint32_t*)c->rdx = (uint32_t)o->exit_code;
    RET(c, 1);
}
static void h_ExitThread(y0_ctx* c) { (void)c; y0_fatal("ExitThread not supported yet"); }

static void h_CloseHandle(y0_ctx* c) {
    hobj* o = hget(c->rcx);
    if (!o) { RET(c, 1); return; }
    if (o->type == H_FILE && o->fd >= 0) close(o->fd);
    if (o->type == H_FIND && o->dir) closedir(o->dir);
    if (o->type != H_THREAD) { handles[c->rcx / 4] = NULL; free(o); }
    RET(c, 1);
}

static uint64_t open_file(const char* upath, uint32_t access, uint32_t disp) {
    char p[1024];
    winpath(upath, p, sizeof p);
    int fl = 0;
    if ((access & 0x40000000) && (access & 0x80000000)) fl = O_RDWR;
    else if (access & 0x40000000) fl = O_WRONLY;
    else fl = O_RDONLY;
    if (access & 0x10000000) fl = O_RDWR;
    switch (disp) {
    case 1: fl |= O_CREAT | O_EXCL; break;
    case 2: fl |= O_CREAT | O_TRUNC; break;
    case 4: fl |= O_CREAT; break;
    case 5: fl |= O_TRUNC; break;
    }
    struct stat pre;
    int existed = stat(p, &pre) == 0;
    int fd = open(p, fl, 0644);
    if (fd < 0) {
        int e = errno;
        last_error = e == EEXIST ? 80 : errno_to_win(e);
        if (e == ENOENT) {
            char d[1024];
            snprintf(d, sizeof d, "%s", p);
            char* sl = strrchr(d, '/');
            if (sl) { *sl = 0; struct stat ds; if (stat(d[0] ? d : "/", &ds)) last_error = 3; }
        } if (getenv("Y0_FILES")) fprintf(stderr, "[y0 file] open %s failed errno %d\n", p, errno); y0_log("CreateFile %s failed errno %d", p, errno); return INVALID_HANDLE; }
    struct stat st;
    fstat(fd, &st);
    if (S_ISDIR(st.st_mode)) { close(fd); last_error = 5; return INVALID_HANDLE; }
    last_error = existed && (disp == 2 || disp == 4) ? 183 : 0;
    uint64_t h = hnew(H_FILE);
    hget(h)->fd = fd;
    if (getenv("Y0_FILES")) fprintf(stderr, "[y0 file] open %s\n", p);
    y0_log("CreateFile %s -> %llx", p, (unsigned long long)h);
    return h;
}
static void h_CreateFileA(y0_ctx* c) { RET(c, open_file((const char*)c->rcx, (uint32_t)c->rdx, (uint32_t)ARG(c, 4))); }
static void h_CreateFileW(y0_ctx* c) { char b[1024]; w2u((const uint16_t*)c->rcx, b, sizeof b); RET(c, open_file(b, (uint32_t)c->rdx, (uint32_t)ARG(c, 4))); }
static void h__lopen(y0_ctx* c) {
    uint64_t h = open_file((const char*)c->rcx, (uint32_t)c->rdx & 3 ? 0xc0000000u : 0x80000000u, 3);
    RET(c, h == INVALID_HANDLE ? (uint64_t)-1 : h);
}

static int hfd(uint64_t h) {
    if (h >= 0xfffffffffffffff4ull) return h == 0xfffffffffffffff6ull ? 0 : h == 0xfffffffffffffff5ull ? 1 : 2;
    for (int i = 0; i < 3; i++) if (stdhandles[i] && h == stdhandles[i]) return i;
    hobj* o = hget(h);
    return o && o->type == H_FILE ? o->fd : -1;
}

static void ov_complete(uint64_t ov, size_t done, uint64_t status) {
    if (!ov) return;
    *(uint64_t*)ov = status;
    *(uint64_t*)(ov + 8) = done;
    uint64_t ev = *(uint64_t*)(ov + 24);
    hobj* o = ev ? hget(ev) : NULL;
    if (o) { pthread_mutex_lock(&o->m); o->signaled = 1; pthread_cond_broadcast(&o->cv); pthread_mutex_unlock(&o->m); }
}
static void h_ReadFile(y0_ctx* c) {
    int fd = hfd(c->rcx);
    uint32_t* got = (uint32_t*)c->r9;
    uint64_t ov = ARG(c, 4);
    if (fd < 0) { last_error = 6; RET(c, 0); return; }
    size_t want = (uint32_t)c->r8, done = 0;
    static int rlog = -1;
    if (rlog < 0) rlog = getenv("Y0_READS") != NULL;
    if (rlog) fprintf(stderr, "[y0 read] t=%.1f h=%llx n=%zu ov=%d off=%llx\n", (double)clock_gettime_nsec_np(CLOCK_MONOTONIC) / 1e9, (unsigned long long)c->rcx, want, ov != 0, ov ? (unsigned long long)(*(uint32_t*)(ov + 16) | (uint64_t)*(uint32_t*)(ov + 20) << 32) : 0ULL);
    if (ov) {
        off_t off = (off_t)(*(uint32_t*)(ov + 16) | (uint64_t)*(uint32_t*)(ov + 20) << 32);
        while (done < want) {
            ssize_t r = pread(fd, (char*)c->rdx + done, want - done, off + (off_t)done);
            if (r <= 0) break;
            done += (size_t)r;
        }
        lseek(fd, off + (off_t)done, SEEK_SET);
        ov_complete(ov, done, !done && want ? 0xC0000011u : 0);
        if (got) *got = (uint32_t)done;
        if (!done && want) { last_error = 38; RET(c, 0); return; }
        RET(c, 1);
        return;
    }
    while (done < want) {
        ssize_t r = read(fd, (char*)c->rdx + done, want - done);
        if (r <= 0) break;
        done += (size_t)r;
    }
    if (got) *got = (uint32_t)done;
    RET(c, 1);
}
static void h_WriteFile(y0_ctx* c) {
    int fd = hfd(c->rcx);
    uint32_t* put = (uint32_t*)c->r9;
    uint64_t ov = ARG(c, 4);
    if (fd < 0) { last_error = 6; RET(c, 0); return; }
    ssize_t r;
    if (ov) {
        off_t off = (off_t)(*(uint32_t*)(ov + 16) | (uint64_t)*(uint32_t*)(ov + 20) << 32);
        r = pwrite(fd, (const void*)c->rdx, (uint32_t)c->r8, off);
        if (r >= 0) lseek(fd, off + r, SEEK_SET);
        ov_complete(ov, r < 0 ? 0 : (size_t)r, 0);
    } else r = write(fd, (const void*)c->rdx, (uint32_t)c->r8);
    if (put) *put = r < 0 ? 0 : (uint32_t)r;
    RET(c, r >= 0);
}
static void h_GetFileSize(y0_ctx* c) {
    struct stat st;
    int fd = hfd(c->rcx);
    if (fd < 0 || fstat(fd, &st)) { last_error = 6; RET(c, 0xffffffffu); return; }
    last_error = 0;
    if (c->rdx) *(uint32_t*)c->rdx = (uint32_t)((uint64_t)st.st_size >> 32);
    RET(c, (uint32_t)st.st_size);
}
static void h_GetFileSizeEx(y0_ctx* c) {
    struct stat st;
    int fd = hfd(c->rcx);
    if (fd < 0 || fstat(fd, &st)) { last_error = 6; RET(c, 0); return; }
    *(int64_t*)c->rdx = st.st_size;
    RET(c, 1);
}
static void h_SetFilePointer(y0_ctx* c) {
    int fd = hfd(c->rcx);
    int64_t off = (int32_t)c->rdx;
    if (fd < 0) { last_error = 6; RET(c, 0xffffffffu); return; }
    if (c->r8) off = (int64_t)((uint64_t)*(int32_t*)c->r8 << 32 | (uint32_t)c->rdx);
    off_t r = lseek(fd, off, (int)c->r9);
    if (r < 0) { last_error = 131; RET(c, 0xffffffffu); return; }
    if (c->r8) *(int32_t*)c->r8 = (int32_t)(r >> 32);
    last_error = 0;
    RET(c, (uint32_t)r);
}
static void h_SetFilePointerEx(y0_ctx* c) {
    int fd = hfd(c->rcx);
    if (fd < 0) { last_error = 6; RET(c, 0); return; }
    off_t r = lseek(fd, (off_t)c->rdx, (int)c->r9);
    if (r < 0) { last_error = 131; RET(c, 0); return; }
    if (c->r8) *(int64_t*)c->r8 = r;
    RET(c, 1);
}
static void h_SetEndOfFile(y0_ctx* c) {
    int fd = hfd(c->rcx);
    RET(c, ftruncate(fd, lseek(fd, 0, SEEK_CUR)) == 0);
}
static void h_FlushFileBuffers(y0_ctx* c) { fsync(hfd(c->rcx)); RET(c, 1); }
static void h_GetFileType(y0_ctx* c) {
    int fd = hfd(c->rcx);
    if (fd < 0) { RET(c, 0); return; }
    RET(c, isatty(fd) ? 2 : 1);
}
static void h_GetStdHandle(y0_ctx* c) { RET(c, c->rcx); }
static void h_SetStdHandle(y0_ctx* c) { RET(c, 1); }
static void h_GetConsoleMode(y0_ctx* c) { RET(c, 0); }
static void h_GetConsoleCP(y0_ctx* c) { RET(c, 65001); }
static void h_ReadConsoleW(y0_ctx* c) { RET(c, 0); }
static void h_WriteConsoleW(y0_ctx* c) {
    char b[4096];
    uint16_t tmp[2048];
    uint32_t n = (uint32_t)c->r8 < 2047 ? (uint32_t)c->r8 : 2047;
    memcpy(tmp, (void*)c->rdx, n * 2);
    tmp[n] = 0;
    w2u(tmp, b, sizeof b);
    fputs(b, stderr);
    if (c->r9) *(uint32_t*)c->r9 = n;
    RET(c, 1);
}

static void fill_attr_data(const struct stat* st, uint8_t* out) {
    uint32_t attr = S_ISDIR(st->st_mode) ? 0x10 : 0x80;
    uint64_t mt = ((uint64_t)st->st_mtimespec.tv_sec + 11644473600ull) * 10000000ull;
    memcpy(out, &attr, 4);
    memcpy(out + 4, &mt, 8);
    memcpy(out + 12, &mt, 8);
    memcpy(out + 20, &mt, 8);
}

static void h_GetFileInformationByHandle(y0_ctx* c) {
    struct stat st;
    int fd = hfd(c->rcx);
    if (fd < 0 || fstat(fd, &st)) { RET(c, 0); return; }
    uint8_t* o = (uint8_t*)c->rdx;
    memset(o, 0, 52);
    fill_attr_data(&st, o);
    uint32_t hi = (uint32_t)((uint64_t)st.st_size >> 32), lo = (uint32_t)st.st_size, links = (uint32_t)st.st_nlink;
    uint32_t serial = (uint32_t)st.st_dev, idhi = (uint32_t)(st.st_ino >> 32), idlo = (uint32_t)st.st_ino;
    memcpy(o + 28, &serial, 4);
    memcpy(o + 32, &hi, 4);
    memcpy(o + 36, &lo, 4);
    memcpy(o + 40, &links, 4);
    memcpy(o + 44, &idhi, 4);
    memcpy(o + 48, &idlo, 4);
    RET(c, 1);
}

static uint32_t file_attrs(const char* upath) {
    char p[1024];
    winpath(upath, p, sizeof p);
    struct stat st;
    if (stat(p, &st)) { last_error = errno_to_win(errno); return 0xffffffffu; }
    return S_ISDIR(st.st_mode) ? 0x10 : 0x80;
}
static void h_GetFileAttributesA(y0_ctx* c) { RET(c, file_attrs((const char*)c->rcx)); }
uint32_t y0_file_attrs_w(const uint16_t* w) { char b[1024]; w2u(w, b, sizeof b); return file_attrs(b); }
static void h_GetFileAttributesW(y0_ctx* c) { char b[1024]; w2u((const uint16_t*)c->rcx, b, sizeof b); uint32_t a = file_attrs(b); y0_log("GetFileAttributes %s -> %x", b, a); RET(c, a); }

static void do_mkdir(const char* u, y0_ctx* c) {
    char p[1024];
    winpath(u, p, sizeof p);
    if (mkdir(p, 0755)) { last_error = errno_to_win(errno); RET(c, 0); return; }
    RET(c, 1);
}
static void h_CreateDirectoryA(y0_ctx* c) { do_mkdir((const char*)c->rcx, c); }
static void h_CreateDirectoryW(y0_ctx* c) { char b[1024]; w2u((const uint16_t*)c->rcx, b, sizeof b); do_mkdir(b, c); }
static void do_unlink(const char* u, y0_ctx* c) {
    char p[1024];
    winpath(u, p, sizeof p);
    if (unlink(p)) { last_error = errno_to_win(errno); RET(c, 0); return; }
    RET(c, 1);
}
static void h_lstrlenA(y0_ctx* c) { RET(c, c->rcx ? strlen((const char*)c->rcx) : 0); }
static void h_lstrcpyA(y0_ctx* c) { strcpy((char*)c->rcx, (const char*)c->rdx); RET(c, c->rcx); }
static void h_lstrcatA(y0_ctx* c) { strcat((char*)c->rcx, (const char*)c->rdx); RET(c, c->rcx); }
static void h_DeleteFileA(y0_ctx* c) { do_unlink((const char*)c->rcx, c); }
static void h_DeleteFileW(y0_ctx* c) { char b[1024]; w2u((const uint16_t*)c->rcx, b, sizeof b); do_unlink(b, c); }
static void h_MoveFileA(y0_ctx* c) {
    char a[1024], b[1024];
    winpath((const char*)c->rcx, a, sizeof a);
    winpath((const char*)c->rdx, b, sizeof b);
    struct stat st;
    if (!stat(b, &st)) { last_error = 183; RET(c, 0); return; }
    RET(c, rename(a, b) == 0);
}

static int find_next(hobj* o, uint8_t* out) {
    struct dirent* e;
    while ((e = readdir(o->dir))) {
        if (fnmatch(o->pattern, e->d_name, FNM_CASEFOLD)) continue;
        char full[2048];
        snprintf(full, sizeof full, "%s/%s", o->dirpath, e->d_name);
        struct stat st;
        if (stat(full, &st)) continue;
        memset(out, 0, 320);
        fill_attr_data(&st, out);
        uint32_t hi = (uint32_t)((uint64_t)st.st_size >> 32), lo = (uint32_t)st.st_size;
        memcpy(out + 28, &hi, 4);
        memcpy(out + 32, &lo, 4);
        snprintf((char*)out + 44, 260, "%s", e->d_name);
        return 1;
    }
    return 0;
}
static void h_FindFirstFileA(y0_ctx* c) {
    char p[1024];
    winpath((const char*)c->rcx, p, sizeof p);
    char* slash = strrchr(p, '/');
    uint64_t h = hnew(H_FIND);
    hobj* o = hget(h);
    if (slash) { *slash = 0; snprintf(o->dirpath, sizeof o->dirpath, "%s", p[0] ? p : "/"); snprintf(o->pattern, sizeof o->pattern, "%s", slash + 1); }
    else { snprintf(o->dirpath, sizeof o->dirpath, "."); snprintf(o->pattern, sizeof o->pattern, "%s", p); }
    if (!strcmp(o->pattern, "*.*")) snprintf(o->pattern, sizeof o->pattern, "*");
    o->dir = opendir(o->dirpath);
    if (!o->dir || !find_next(o, (uint8_t*)c->rdx)) {
        last_error = o->dir ? 2 : 3;
        if (o->dir) closedir(o->dir);
        handles[h / 4] = NULL;
        free(o);
        RET(c, INVALID_HANDLE);
        return;
    }
    RET(c, h);
}
static void h_FindNextFileA(y0_ctx* c) {
    hobj* o = hget(c->rcx);
    if (!o || !find_next(o, (uint8_t*)c->rdx)) { last_error = 18; RET(c, 0); return; }
    RET(c, 1);
}
static void h_FindClose(y0_ctx* c) { h_CloseHandle(c); RET(c, 1); }

static void h_CreateFileMappingA(y0_ctx* c) {
    uint64_t h = hnew(H_MAPPING);
    hobj* o = hget(h);
    o->fd = c->rcx == INVALID_HANDLE ? -1 : dup(hfd(c->rcx));
    o->map_size = (uint64_t)(uint32_t)ARG(c, 3) << 32 | (uint32_t)ARG(c, 4);
    RET(c, h);
}
static void h_MapViewOfFile(y0_ctx* c) {
    hobj* o = hget(c->rcx);
    if (!o) { RET(c, 0); return; }
    uint64_t off = (uint64_t)(uint32_t)c->r8 << 32 | (uint32_t)c->r9;
    uint64_t n = ARG(c, 4);
    if (!n) {
        struct stat st;
        if (o->fd >= 0 && !fstat(o->fd, &st)) n = (uint64_t)st.st_size - off;
        else n = o->map_size;
    }
    void* p = o->fd >= 0 ? mmap(NULL, n, PROT_READ | PROT_WRITE, MAP_PRIVATE, o->fd, (off_t)off)
                         : mmap(NULL, n, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
    RET(c, p == MAP_FAILED ? NULL : p);
}
static void h_UnmapViewOfFile(y0_ctx* c) { RET(c, 1); }

static char cmdline_a[2048];
static uint16_t cmdline_w[2048];
static char exe_path[1024];
static void h_GetCommandLineA(y0_ctx* c) { RET(c, cmdline_a); }
static void h_GetCommandLineW(y0_ctx* c) { RET(c, cmdline_w); }
static void h_GetModuleFileNameA(y0_ctx* c) {
    uint32_t cap = (uint32_t)c->r8;
    snprintf((char*)c->rdx, cap, "%s", exe_path);
    RET(c, strlen((char*)c->rdx));
}
static void h_GetModuleFileNameW(y0_ctx* c) {
    uint16_t* out = (uint16_t*)c->rdx;
    uint32_t cap = (uint32_t)c->r8;
    uint16_t tmp[1024];
    size_t n = u2w(exe_path, tmp, 1024);
    if (n >= cap) n = cap - 1;
    memcpy(out, tmp, n * 2);
    out[n] = 0;
    RET(c, n);
}
static void h_GetCurrentDirectoryA(y0_ctx* c) {
    char s[80];
    snprintf(s, sizeof s, "C:\\%s", y0_game_name);
    snprintf((char*)c->rdx, (uint32_t)c->rcx, "%s", s);
    RET(c, strlen(s));
}

static uint16_t env_block[4] = { 0, 0, 0, 0 };
static void h_GetEnvironmentStringsW(y0_ctx* c) { RET(c, env_block); }
static void h_FreeEnvironmentStringsW(y0_ctx* c) { RET(c, 1); }

static void h_GetStartupInfoW(y0_ctx* c) { memset((void*)c->rcx, 0, 104); *(uint32_t*)c->rcx = 104; }

static uint8_t fake_module[0x400] __attribute__((aligned(4096)));

static uint64_t module_for(const char* name) {
    if (!name) return y0_main.image_base;
    const char* b = name;
    for (const char* p = name; *p; p++) if (*p == '\\' || *p == '/') b = p + 1;
    char low[128];
    size_t i = 0;
    for (; b[i] && i < sizeof low - 1; i++) low[i] = (char)(b[i] >= 'A' && b[i] <= 'Z' ? b[i] + 32 : b[i]);
    low[i] = 0;
    size_t gl = strlen(y0_game_name);
    if (!strncasecmp(low, y0_game_name, gl) && (!low[gl] || !strcmp(low + gl, ".exe"))) return y0_main.image_base;
    size_t n;
    const y0_export* ex = y0_exports(&n);
    char stem[128];
    snprintf(stem, sizeof stem, "%s", low);
    char* dot = strchr(stem, '.');
    if (dot) *dot = 0;
    int com_dll = !strcmp(stem, "xaudio2_7");
    for (size_t k = 0; k < n || com_dll; k++)
        if (com_dll || !strcasecmp(ex[k].dll, stem)) {
            if (!fake_module[0]) {
                fake_module[0] = 'M';
                fake_module[1] = 'Z';
                *(uint32_t*)(fake_module + 0x3c) = 0x80;
                memcpy(fake_module + 0x80, "PE\0\0", 4);
                *(uint16_t*)(fake_module + 0x84) = 0x8664;
                *(uint16_t*)(fake_module + 0x94) = 240;
                *(uint16_t*)(fake_module + 0x98) = 0x20b;
                *(uint32_t*)(fake_module + 0x98 + 108) = 16;
            }
            return (uint64_t)fake_module;
        }
    last_error = 126;
    return 0;
}
static void h_GetModuleHandleA(y0_ctx* c) { RET(c, module_for((const char*)c->rcx)); }
static void h_GetModuleHandleW(y0_ctx* c) {
    if (!c->rcx) { RET(c, y0_main.image_base); return; }
    char b[512];
    w2u((const uint16_t*)c->rcx, b, sizeof b);
    RET(c, module_for(b));
}
static void h_GetModuleHandleExW(y0_ctx* c) {
    if (c->r8) *(uint64_t*)c->r8 = (c->rcx & 4) || !c->rdx ? y0_main.image_base : 0;
    RET(c, c->r8 && *(uint64_t*)c->r8);
}

static void h_GetProcAddress(y0_ctx* c) {
    const char* name = c->rdx >> 16 ? (const char*)c->rdx : NULL;
    if (!name) { RET(c, 0); return; }
    size_t n;
    const y0_export* ex = y0_exports(&n);
    for (size_t i = 0; i < n; i++)
        if (!strcmp(ex[i].name, name)) { RET(c, y0_thunk_for(ex[i].dll, name)); return; }
    y0_log("GetProcAddress(%s) not available", name);
    last_error = 127;
    RET(c, 0);
}
static void h_LoadLibraryA(y0_ctx* c) { y0_log("LoadLibraryA(%s)", (const char*)c->rcx); RET(c, module_for((const char*)c->rcx)); }
static void h_LoadLibraryW(y0_ctx* c) { char b[512]; w2u((const uint16_t*)c->rcx, b, sizeof b); y0_log("LoadLibraryW(%s)", b); RET(c, module_for(b)); }
static void h_LoadLibraryExW(y0_ctx* c) { h_LoadLibraryW(c); }
static void h_FreeLibrary(y0_ctx* c) { RET(c, 1); }

static void h_GetACP(y0_ctx* c) { RET(c, 1252); }
static void h_GetOEMCP(y0_ctx* c) { RET(c, 437); }
static void h_IsValidCodePage(y0_ctx* c) { uint32_t cp = (uint32_t)c->rcx; RET(c, cp == 1252 || cp == 65001 || cp == 437 || cp == 932); }
static void h_GetCPInfo(y0_ctx* c) {
    uint8_t* o = (uint8_t*)c->rdx;
    memset(o, 0, 20);
    *(uint32_t*)o = (uint32_t)c->rcx == 65001 ? 4 : 1;
    o[4] = '?';
    RET(c, 1);
}

static void h_MultiByteToWideChar(y0_ctx* c) {
    uint32_t cp = (uint32_t)c->rcx;
    const uint8_t* src = (const uint8_t*)c->r8;
    int32_t n = (int32_t)c->r9;
    uint16_t* dst = (uint16_t*)ARG(c, 4);
    int32_t cap = (int32_t)ARG(c, 5);
    size_t len = n < 0 ? strlen((const char*)src) + 1 : (size_t)n;
    uint16_t* tmp = malloc((len + 1) * 4);
    size_t o = 0;
    if (cp == 65001) {
        char* s = malloc(len + 1);
        memcpy(s, src, len);
        s[len] = 0;
        size_t i = 0;
        const uint8_t* p = (const uint8_t*)s;
        while (i < len) {
            uint32_t ch;
            int k;
            if (p[i] < 0x80) { ch = p[i]; k = 1; }
            else if ((p[i] & 0xe0) == 0xc0) { ch = p[i] & 31; k = 2; }
            else if ((p[i] & 0xf0) == 0xe0) { ch = p[i] & 15; k = 3; }
            else { ch = p[i] & 7; k = 4; }
            for (int j = 1; j < k && i + j < len; j++) ch = ch << 6 | (p[i + j] & 63);
            i += (size_t)k;
            if (ch >= 0x10000) { ch -= 0x10000; tmp[o++] = (uint16_t)(0xd800 + (ch >> 10)); tmp[o++] = (uint16_t)(0xdc00 + (ch & 0x3ff)); }
            else tmp[o++] = (uint16_t)ch;
        }
        free(s);
    } else {
        for (size_t i = 0; i < len; i++) tmp[o++] = src[i];
    }
    if (cap == 0) { free(tmp); RET(c, o); return; }
    if ((int32_t)o > cap) { free(tmp); last_error = 122; RET(c, 0); return; }
    memcpy(dst, tmp, o * 2);
    free(tmp);
    RET(c, o);
}

static void h_WideCharToMultiByte(y0_ctx* c) {
    uint32_t cp = (uint32_t)c->rcx;
    const uint16_t* src = (const uint16_t*)c->r8;
    int32_t n = (int32_t)c->r9;
    char* dst = (char*)ARG(c, 4);
    int32_t cap = (int32_t)ARG(c, 5);
    size_t len = n < 0 ? wlen(src) + 1 : (size_t)n;
    char* tmp = malloc(len * 4 + 4);
    size_t o = 0;
    for (size_t i = 0; i < len; i++) {
        uint32_t ch = src[i];
        if (cp != 65001) { tmp[o++] = ch < 256 ? (char)ch : '?'; continue; }
        if (ch >= 0xd800 && ch < 0xdc00 && i + 1 < len) { ch = 0x10000 + ((ch - 0xd800) << 10) + (src[i + 1] - 0xdc00); i++; }
        if (ch < 0x80) tmp[o++] = (char)ch;
        else if (ch < 0x800) { tmp[o++] = (char)(0xc0 | ch >> 6); tmp[o++] = (char)(0x80 | (ch & 63)); }
        else if (ch < 0x10000) { tmp[o++] = (char)(0xe0 | ch >> 12); tmp[o++] = (char)(0x80 | ((ch >> 6) & 63)); tmp[o++] = (char)(0x80 | (ch & 63)); }
        else { tmp[o++] = (char)(0xf0 | ch >> 18); tmp[o++] = (char)(0x80 | ((ch >> 12) & 63)); tmp[o++] = (char)(0x80 | ((ch >> 6) & 63)); tmp[o++] = (char)(0x80 | (ch & 63)); }
    }
    if (cap == 0) { free(tmp); RET(c, o); return; }
    if ((int32_t)o > cap) { free(tmp); last_error = 122; RET(c, 0); return; }
    memcpy(dst, tmp, o);
    free(tmp);
    RET(c, o);
}

static void h_GetStringTypeW(y0_ctx* c) {
    const uint16_t* s = (const uint16_t*)c->rdx;
    int32_t n = (int32_t)c->r8;
    uint16_t* out = (uint16_t*)c->r9;
    if (n < 0) n = (int32_t)wlen(s) + 1;
    for (int32_t i = 0; i < n; i++) {
        uint16_t ch = s[i], t = 0;
        if (ch >= 'A' && ch <= 'Z') t |= 0x001 | 0x100;
        if (ch >= 'a' && ch <= 'z') t |= 0x002 | 0x100;
        if (ch >= '0' && ch <= '9') t |= 0x004 | 0x080;
        if ((ch >= 'A' && ch <= 'F') || (ch >= 'a' && ch <= 'f')) t |= 0x080;
        if (ch == ' ' || (ch >= 9 && ch <= 13)) t |= 0x008;
        if (ch == ' ' || ch == '\t') t |= 0x040;
        if (ch < 32 || ch == 127) t |= 0x020;
        if (ch > 32 && ch < 127 && !(t & 0x107)) t |= 0x010;
        if (ch >= 128) t |= 0x100;
        out[i] = t;
    }
    RET(c, 1);
}

static void h_LCMapStringEx(y0_ctx* c) {
    uint32_t flags = (uint32_t)c->rdx;
    const uint16_t* src = (const uint16_t*)c->r8;
    int32_t n = (int32_t)c->r9;
    uint16_t* dst = (uint16_t*)ARG(c, 4);
    int32_t cap = (int32_t)ARG(c, 5);
    if (n < 0) n = (int32_t)wlen(src) + 1;
    if (cap == 0) { RET(c, n); return; }
    if (n > cap) { last_error = 122; RET(c, 0); return; }
    for (int32_t i = 0; i < n; i++) {
        uint16_t ch = src[i];
        if ((flags & 0x100) && ch >= 'A' && ch <= 'Z') ch += 32;
        if ((flags & 0x200) && ch >= 'a' && ch <= 'z') ch -= 32;
        dst[i] = ch;
    }
    RET(c, n);
}

static void h_lstrcmpiA(y0_ctx* c) { int r = strcasecmp((const char*)c->rcx, (const char*)c->rdx); RET(c, (uint32_t)(r < 0 ? -1 : r > 0)); }

static void h_GetDateFormatA(y0_ctx* c) {
    uint16_t st[8];
    if (c->r8) memcpy(st, (void*)c->r8, 16); else ft_to_st(filetime_now(), st, 1);
    char b[64];
    snprintf(b, sizeof b, "%02u/%02u/%02u", st[1], st[3], st[0] % 100);
    int32_t cap = (int32_t)ARG(c, 5);
    if (cap) snprintf((char*)ARG(c, 4), (size_t)cap, "%s", b);
    RET(c, strlen(b) + 1);
}
static void h_GetTimeFormatA(y0_ctx* c) {
    uint16_t st[8];
    if (c->r8) memcpy(st, (void*)c->r8, 16); else ft_to_st(filetime_now(), st, 1);
    char b[64];
    snprintf(b, sizeof b, "%02u:%02u:%02u", st[4], st[5], st[6]);
    int32_t cap = (int32_t)ARG(c, 5);
    if (cap) snprintf((char*)ARG(c, 4), (size_t)cap, "%s", b);
    RET(c, strlen(b) + 1);
}

static void h_RaiseException(y0_ctx* c) {
    if ((uint32_t)c->rcx == 0x406D1388u) {
        const uint64_t* info = (const uint64_t*)ARG(c, 3);
        if (info && (uint32_t)info[0] == 0x1000 && info[1]) y0_log("thread name: %s", (const char*)info[1]);
        return;
    }
    void y0_raise_exception(y0_ctx* c);
    y0_log("RaiseException code=%08x", (uint32_t)c->rcx);
    y0_raise_exception(c);
}

static uint8_t peb[0x1000] __attribute__((aligned(16)));

uint64_t y0_new_teb(uint64_t stack_base, uint64_t stack_limit) {
    uint8_t* t = calloc(1, 0x2000);
    uint64_t self = (uint64_t)t, pebp = (uint64_t)peb, tid;
    pthread_threadid_np(NULL, &tid);
    uint64_t pid = (uint64_t)getpid();
    memcpy(t + 0x08, &stack_base, 8);
    memcpy(t + 0x10, &stack_limit, 8);
    memcpy(t + 0x30, &self, 8);
    memcpy(t + 0x40, &pid, 8);
    memcpy(t + 0x48, &tid, 8);
    memcpy(t + 0x60, &pebp, 8);
    uint64_t base = y0_main.image_base;
    memcpy(peb + 0x10, &base, 8);
    uint64_t heap = 0x100000;
    memcpy(peb + 0x30, &heap, 8);
    return self;
}

void y0_thread_tls_init(uint64_t teb) {
    if (!y0_main.tls_start) return;
    uint64_t n = y0_main.tls_end - y0_main.tls_start;
    uint8_t* blk = calloc(1, n + y0_main.tls_zero_fill + 16);
    memcpy(blk, (void*)y0_main.tls_start, n);
    uint64_t* arr = calloc(64, 8);
    uint32_t idx = *(uint32_t*)(y0_main.base + y0_main.tls_index_va_rva);
    arr[idx] = (uint64_t)blk;
    uint64_t ap = (uint64_t)arr;
    memcpy((uint8_t*)teb + 0x58, &ap, 8);
}

void y0_k32_init(const char* root, const char* exe_win_path) {
    snprintf(game_root, sizeof game_root, "%s", root);
    const char* home = getenv("HOME");
    char d[1200];
    snprintf(user_root, sizeof user_root, "%s/Library/Application Support/%s", home ? home : "/tmp", y0_game_name);
    mkdir(user_root, 0755);
    static const char* const profile[] = { "home", "home/Documents", "home/AppData", "home/AppData/Local", "home/AppData/LocalLow",
                                           "home/AppData/Roaming", "home/Saved Games", "home/Desktop", "home/Music", "home/Pictures",
                                           "home/Videos", "home/Downloads", "home/AppData/Local/Temp" };
    for (size_t i = 0; i < sizeof profile / sizeof *profile; i++) {
        snprintf(d, sizeof d, "%s/%s", user_root, profile[i]);
        mkdir(d, 0755);
    }
    snprintf(d, sizeof d, "%s/c", user_root);
    mkdir(d, 0755);
    snprintf(exe_path, sizeof exe_path, "%s", exe_win_path);
    snprintf(cmdline_a, sizeof cmdline_a, "\"%s\"", exe_win_path);
    u2w(cmdline_a, cmdline_w, 2048);
    chdir(root);
}

#define X(n) { "kernel32", #n, h_##n },
const y0_export y0_k32_exports[] = {
    X(GetLastError) X(SetLastError) X(GetProcessHeap) X(HeapAlloc) X(HeapFree) X(HeapReAlloc) X(HeapSize) X(HeapQueryInformation)
    X(VirtualAlloc) X(VirtualFree) X(VirtualProtect) X(WriteProcessMemory) X(GetSystemInfo) X(GetProcessAffinityMask)
    X(SetThreadAffinityMask) X(IsProcessorFeaturePresent) X(QueryPerformanceFrequency) X(QueryPerformanceCounter) X(GetTickCount)
    X(GetTickCount64) X(GetSystemTimeAsFileTime) X(GetLocalTime) X(FileTimeToSystemTime) X(FileTimeToLocalFileTime)
    X(GetCurrentThreadId) X(GetCurrentProcess) X(GetCurrentThread) X(IsDebuggerPresent) X(OutputDebugStringA) X(OutputDebugStringW)
    X(SetUnhandledExceptionFilter) X(UnhandledExceptionFilter) X(SetPriorityClass) X(SetThreadPriority) X(GetThreadPriority)
    X(SetThreadExecutionState) X(TerminateProcess) X(ExitProcess) X(EncodePointer) X(DecodePointer) X(FlsAlloc) X(FlsFree)
    X(FlsSetValue) X(FlsGetValue) X(InitializeCriticalSection) X(InitializeCriticalSectionAndSpinCount) X(DeleteCriticalSection)
    X(EnterCriticalSection) X(LeaveCriticalSection) X(InitOnceExecuteOnce) X(WaitForSingleObject) X(CreateEventA) X(SetEvent)
    X(ResetEvent) X(CreateSemaphoreA) X(ReleaseSemaphore) X(ReleaseMutex) X(Sleep) X(SleepEx) X(CreateThread) X(ResumeThread)
    X(GetExitCodeThread) X(ExitThread) X(CloseHandle) X(CreateFileA) X(CreateFileW) X(_lopen) X(ReadFile) X(WriteFile)
    X(GetFileSize) X(GetFileSizeEx) X(SetFilePointer) X(SetFilePointerEx) X(SetEndOfFile) X(FlushFileBuffers) X(GetFileType)
    X(GetStdHandle) X(SetStdHandle) X(GetConsoleMode) X(GetConsoleCP) X(ReadConsoleW) X(WriteConsoleW) X(GetFileInformationByHandle)
    X(GetFileAttributesA) X(GetFileAttributesW) X(CreateDirectoryA) X(CreateDirectoryW) X(DeleteFileA) X(DeleteFileW) X(lstrlenA) X(lstrcpyA) X(lstrcatA) X(MoveFileA)
    X(FindFirstFileA) X(FindNextFileA) X(FindClose) X(CreateFileMappingA) X(MapViewOfFile) X(UnmapViewOfFile) X(GetCommandLineA)
    X(GetCommandLineW) X(GetModuleFileNameA) X(GetModuleFileNameW) X(GetCurrentDirectoryA) X(GetEnvironmentStringsW)
    X(FreeEnvironmentStringsW) X(GetStartupInfoW) X(GetModuleHandleW) X(GetModuleHandleA) X(GetModuleHandleExW) X(GetProcAddress)
    X(LoadLibraryA) X(LoadLibraryW) X(LoadLibraryExW) X(FreeLibrary) X(GetACP) X(GetOEMCP) X(IsValidCodePage) X(GetCPInfo)
    X(MultiByteToWideChar) X(WideCharToMultiByte) X(GetStringTypeW) X(LCMapStringEx) X(lstrcmpiA) X(GetDateFormatA)
    X(GetTimeFormatA) X(RaiseException)
};
const size_t y0_k32_nexports = sizeof y0_k32_exports / sizeof y0_k32_exports[0];
