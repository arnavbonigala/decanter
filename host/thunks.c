#include "host.h"
#include <string.h>
#include <strings.h>
#include <pthread.h>
#include <unistd.h>

typedef struct { char dll[64]; char name[96]; y0_hostfn fn; } slot;

static slot slots[Y0_THUNK_MAX];
static int nslots;
static pthread_mutex_t lk = PTHREAD_MUTEX_INITIALIZER;

static void dll_base(const char* in, char* out, size_t n) {
    size_t i = 0;
    for (; in[i] && in[i] != '.' && i + 1 < n; i++) out[i] = (char)(in[i] >= 'A' && in[i] <= 'Z' ? in[i] + 32 : in[i]);
    out[i] = 0;
}

static y0_hostfn find_impl(const char* dll, const char* name) {
    size_t n;
    const y0_export* ex = y0_exports(&n);
    char want[64], have[64];
    dll_base(dll, want, sizeof want);
    for (size_t i = 0; i < n; i++) {
        dll_base(ex[i].dll, have, sizeof have);
        if (!strcmp(want, have) && !strcmp(ex[i].name, name)) return ex[i].fn;
    }
    if (!strcmp(want, "steam_api64") || !strcmp(want, "steam_api")) { y0_hostfn y0_steam_proc(const char* name); return y0_steam_proc(name); }
    if (strncmp(want, "api-ms-win-", 11) && strncmp(want, "ext-ms-win-", 11) && strcmp(want, "kernelbase") && strcmp(want, "ntdll") && strncmp(want, "vcruntime", 9) && strcmp(want, "ucrtbase") && strcmp(want, "msvcrt")) return NULL;
    for (size_t i = 0; i < n; i++)
        if (!strcmp(ex[i].name, name)) return ex[i].fn;
    if (!strncmp(want, "vcruntime", 9) && !strncmp(name, "__vcrt_", 7)) return find_impl("kernel32", name + 7);
    return NULL;
}

uint64_t y0_thunk_for(const char* dll, const char* name) {
    pthread_mutex_lock(&lk);
    char b[64];
    dll_base(dll, b, sizeof b);
    for (int i = 0; i < nslots; i++)
        if (!strcmp(slots[i].dll, b) && !strcmp(slots[i].name, name)) { pthread_mutex_unlock(&lk); return Y0_THUNK_BASE + 16ull * i; }
    if (nslots >= Y0_THUNK_MAX) y0_fatal("thunk table full");
    slot* s = &slots[nslots];
    snprintf(s->dll, sizeof s->dll, "%s", b);
    snprintf(s->name, sizeof s->name, "%s", name);
    s->fn = find_impl(dll, name);
    uint64_t va = Y0_THUNK_BASE + 16ull * nslots++;
    pthread_mutex_unlock(&lk);
    return va;
}

int y0_thunk_implemented(uint64_t va) {
    return y0_is_thunk(va) && slots[(va - Y0_THUNK_BASE) / 16].fn != NULL;
}

int y0_is_thunk(uint64_t va) {
    return va >= Y0_THUNK_BASE && va < Y0_THUNK_BASE + 16ull * nslots && (va & 15) == 0;
}

const char* y0_thunk_name(uint64_t va) {
    static __thread char buf[200];
    if (!y0_is_thunk(va)) return NULL;
    slot* s = &slots[(va - Y0_THUNK_BASE) / 16];
    snprintf(buf, sizeof buf, "%s!%s", s->dll, s->name);
    return buf;
}

void y0_call_thunk(y0_ctx* c, uint64_t va) {
    slot* s = &slots[(va - Y0_THUNK_BASE) / 16];
    if (!s->fn) y0_fatal("unimplemented import %s!%s called (rcx=%llx rdx=%llx)", s->dll, s->name,
                         (unsigned long long)c->rcx, (unsigned long long)c->rdx);
    y0_log("call %s!%s(%llx, %llx, %llx, %llx)", s->dll, s->name, (unsigned long long)c->rcx,
           (unsigned long long)c->rdx, (unsigned long long)c->r8, (unsigned long long)c->r9);
    s->fn(c);
    c->rsp += 8;
}

int y0_thunk_count(int* implemented) {
    int k = 0;
    for (int i = 0; i < nslots; i++) k += slots[i].fn != NULL;
    if (implemented) *implemented = k;
    return nslots;
}

void y0_thunk_dump_missing(FILE* f) {
    for (int i = 0; i < nslots; i++)
        if (!slots[i].fn) fprintf(f, "%s!%s\n", slots[i].dll, slots[i].name);
}

uint64_t y0_thunk_new(const char* dll, const char* name, y0_hostfn fn) {
    pthread_mutex_lock(&lk);
    if (nslots >= Y0_THUNK_MAX) y0_fatal("thunk table full");
    slot* s = &slots[nslots];
    snprintf(s->dll, sizeof s->dll, "%s", dll);
    snprintf(s->name, sizeof s->name, "%s", name);
    s->fn = fn;
    uint64_t va = Y0_THUNK_BASE + 16ull * nslots++;
    pthread_mutex_unlock(&lk);
    return va;
}

y0_hostfn y0_host_impl(const char* dll, const char* name) { return find_impl(dll, name); }
y0_hostfn y0_thunk_fn(uint64_t va) {
    if (!y0_is_thunk(va) || getenv("Y0_TRACE")) return NULL;
    return slots[(va - Y0_THUNK_BASE) / 16].fn;
}
