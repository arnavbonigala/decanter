#include <stdlib.h>
#include "com.h"
#include <string.h>
#include <stdio.h>
#include <pthread.h>
#include <stdatomic.h>

static const com_iface* find_iface(const char* n) {
    for (int i = 0; i < com_nifaces; i++) if (!strcmp(com_ifaces[i].name, n)) return &com_ifaces[i];
    y0_fatal("unknown COM interface %s", n);
}

static uint64_t vtable_for(const char* iface) {
    static struct { const char* n; uint64_t vt; } cache[64];
    static int ncache;
    static pthread_mutex_t lk = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&lk);
    for (int i = 0; i < ncache; i++) if (!strcmp(cache[i].n, iface)) { pthread_mutex_unlock(&lk); return cache[i].vt; }
    const com_iface* f = find_iface(iface);
    uint64_t* vt = calloc((size_t)f->n, 8);
    for (int i = 0; i < f->n; i++) {
        char nm[160];
        snprintf(nm, sizeof nm, "%s::%s", iface, f->m[i].name);
        vt[i] = y0_thunk_new("com", nm, f->m[i].fn);
    }
    cache[ncache].n = iface;
    cache[ncache++].vt = (uint64_t)vt;
    pthread_mutex_unlock(&lk);
    return (uint64_t)vt;
}

const char* com_iid_name(const void* iid) {
    for (int i = 0; i < com_niids; i++) if (!memcmp(com_iids[i].iid, iid, 16)) return com_iids[i].name;
    return NULL;
}
static const char* com_iid_base(const char* n) {
    for (int i = 0; i < com_niids; i++) if (!strcmp(com_iids[i].name, n)) return com_iids[i].base;
    for (int i = 0; i < com_nifaces; i++) if (!strcmp(com_ifaces[i].name, n)) return com_ifaces[i].base;
    return NULL;
}

int com_is_a(const com_class* cls, const void* iid) {
    const char* want = iid ? com_iid_name(iid) : NULL;
    if (!want) return 0;
    if (!strcmp(want, "IUnknown")) return 1;
    for (const char* n = cls->iface; n; n = com_iid_base(n)) if (!strcmp(n, want)) return 1;
    return 0;
}

static pthread_mutex_t tear_lk = PTHREAD_MUTEX_INITIALIZER;
com_obj* com_tearoff(com_obj* o, const char* iface, const com_class* cls) {
    if (o->primary) o = o->primary;
    pthread_mutex_lock(&tear_lk);
    com_obj* t = o->tears;
    while (t && t->cls != cls) t = t->tears;
    if (!t) {
        t = calloc(1, sizeof *t + 256);
        t->vtbl = vtable_for(iface);
        t->cls = cls;
        t->host = o->host;
        t->primary = o;
        t->tears = o->tears;
        o->tears = t;
    }
    pthread_mutex_unlock(&tear_lk);
    __atomic_add_fetch(&o->refs, 1, __ATOMIC_ACQ_REL);
    return t;
}

com_obj* com_new(const com_class* cls, void* host) {
    com_obj* o = calloc(1, sizeof *o + 256);
    o->vtbl = vtable_for(cls->iface);
    o->cls = cls;
    o->host = host;
    o->refs = 1;
    return o;
}

com_obj* com_this(y0_ctx* c) { return (com_obj*)c->rcx; }

void com_out(uint64_t slot, com_obj* o) { if (slot) *(uint64_t*)slot = (uint64_t)o; }

typedef struct pdata { struct pdata* next; void* obj; uint8_t guid[16]; uint32_t size; uint8_t* data; } pdata;
static pdata* pdata_list;
static pthread_mutex_t pdata_lock = PTHREAD_MUTEX_INITIALIZER;
static pdata** pdata_find(void* obj, const void* guid) {
    pdata** p = &pdata_list;
    while (*p && ((*p)->obj != obj || memcmp((*p)->guid, guid, 16))) p = &(*p)->next;
    return p;
}
void (*com_defer)(void (*fn)(void*), void* arg);
static void com_free_now(void* obj) {
    pthread_mutex_lock(&pdata_lock);
    for (pdata** p = &pdata_list; *p;) {
        if ((*p)->obj == obj) { pdata* d = *p; *p = d->next; free(d->data); free(d); }
        else p = &(*p)->next;
    }
    pthread_mutex_unlock(&pdata_lock);
    free(obj);
}
static void pdata_set(void* obj, const void* guid, uint32_t size, const void* data) {
    pthread_mutex_lock(&pdata_lock);
    pdata** p = pdata_find(obj, guid);
    if (*p) { pdata* d = *p; *p = d->next; free(d->data); free(d); }
    if (data && size) {
        pdata* d = calloc(1, sizeof *d);
        d->obj = obj;
        memcpy(d->guid, guid, 16);
        d->size = size;
        d->data = malloc(size);
        memcpy(d->data, data, size);
        d->next = pdata_list;
        pdata_list = d;
    }
    pthread_mutex_unlock(&pdata_lock);
}
static void pd_get(y0_ctx* c) {
    uint32_t* size = (uint32_t*)c->r8;
    uint8_t* out = (uint8_t*)c->r9;
    uint32_t hr = HR_OK;
    pthread_mutex_lock(&pdata_lock);
    pdata* d = *pdata_find(com_this(c), (const void*)c->rdx);
    if (!d) { *size = 0; hr = DXGI_ERROR_NOT_FOUND_; }
    else if (!out) *size = d->size;
    else if (*size < d->size) { *size = d->size; hr = 0x887A0003u; }
    else { memcpy(out, d->data, d->size); *size = d->size; }
    pthread_mutex_unlock(&pdata_lock);
    RET(c, hr);
}
static void pd_set(y0_ctx* c) { pdata_set(com_this(c), (const void*)c->rdx, (uint32_t)c->r8, (const void*)c->r9); RET(c, HR_OK); }
static void pd_set_iface(y0_ctx* c) { uint64_t p = c->r8; pdata_set(com_this(c), (const void*)c->rdx, p ? 8 : 0, &p); RET(c, HR_OK); }

typedef struct { const void* _Atomic a; const void* b; const void* v; } memo_ent;
static memo_ent memo_tab[1 << 15];
static pthread_mutex_t memo_lock = PTHREAD_MUTEX_INITIALIZER;
const void* com_memo(const void* a, const void* b, const void* (*compute)(const void* a, const void* b)) {
    uint32_t h = (uint32_t)(((uintptr_t)a * 0x9E3779B97F4A7C15ull ^ (uintptr_t)b * 0xC2B2AE3D27D4EB4Full) >> 40) & ((1 << 15) - 1);
    for (uint32_t j = h;; j = (j + 1) & ((1 << 15) - 1)) {
        const void* ea = atomic_load_explicit(&memo_tab[j].a, memory_order_acquire);
        if (!ea) break;
        if (ea == a && memo_tab[j].b == b) return memo_tab[j].v;
    }
    const void* v = compute(a, b);
    pthread_mutex_lock(&memo_lock);
    for (uint32_t j = h;; j = (j + 1) & ((1 << 15) - 1)) {
        const void* ea = atomic_load_explicit(&memo_tab[j].a, memory_order_relaxed);
        if (ea == a && memo_tab[j].b == b) break;
        if (ea) continue;
        memo_tab[j].b = b;
        memo_tab[j].v = v;
        atomic_store_explicit(&memo_tab[j].a, a, memory_order_release);
        break;
    }
    pthread_mutex_unlock(&memo_lock);
    return v;
}
static const com_method no_method;
static const void* find_impl(const void* cls, const void* meth) {
    for (const com_method* m = ((const com_class*)cls)->impl; m->name; m++)
        if (!strcmp(m->name, meth)) return m;
    return &no_method;
}

static const void* fallback_ok(const void* a, const void* meth) {
    return strcmp(meth, "AddRef") && strcmp(meth, "Release") && strcmp(meth, "QueryInterface") && !strstr(meth, "PrivateData") ? &no_method : NULL;
}

void* objc_autoreleasePoolPush(void);
void objc_autoreleasePoolPop(void* pool);
static void com_call_inner(y0_ctx* c, const char* iface, const char* meth, int kind);
void com_call(y0_ctx* c, const char* iface, const char* meth, int kind) {
    com_obj* o = com_this(c);
    pthread_mutex_t* l = o && o->cls && o->cls->lock && *o->cls->lock_on ? o->cls->lock : NULL;
    if (l) pthread_mutex_lock(l);
    if (o && o->cls && (o->cls->nopool == 1 || (o->cls->nopool == 2 && !strncmp(meth, "Present", 7)))) com_call_inner(c, iface, meth, kind);
    else {
        void* pool = objc_autoreleasePoolPush();
        com_call_inner(c, iface, meth, kind);
        objc_autoreleasePoolPop(pool);
    }
    if (l) pthread_mutex_unlock(l);
}
static void com_call_inner(y0_ctx* c, const char* iface, const char* meth, int kind) {
    com_obj* o = com_this(c);
    if (o && o->cls && o->cls->impl) {
        const com_method* m = com_memo(o->cls, meth, find_impl);
        if (m->fn) { m->fn(c); return; }
    }
    if (o && o->cls && o->cls->fallback && com_memo(&no_method, meth, fallback_ok) == &no_method) { o->cls->fallback(c, meth, kind); return; }
    if (o->primary && (!strcmp(meth, "AddRef") || !strcmp(meth, "Release") || !strcmp(meth, "QueryInterface"))) {
        c->rcx = (uint64_t)o->primary;
        com_call_inner(c, iface, meth, kind);
        return;
    }
    if (!strcmp(meth, "AddRef")) { RET(c, __atomic_add_fetch(&o->refs, 1, __ATOMIC_ACQ_REL)); return; }
    if (!strcmp(meth, "Release")) {
        int64_t r = __atomic_sub_fetch(&o->refs, 1, __ATOMIC_ACQ_REL);
        if (r == 0) {
            pthread_mutex_lock(&tear_lk);
            for (com_obj* t = o->tears; t;) { com_obj* n = t->tears; free(t); t = n; }
            o->tears = NULL;
            pthread_mutex_unlock(&tear_lk);
        }
        if (r == 0 && o->cls->destroy) {
            o->cls->destroy(o->host);
            if (com_defer) com_defer(com_free_now, o); else com_free_now(o);
        }
        RET(c, r < 0 ? 0 : r);
        return;
    }
    if (!strcmp(meth, "GetPrivateData")) { pd_get(c); return; }
    if (!strcmp(meth, "SetPrivateData")) { pd_set(c); return; }
    if (!strcmp(meth, "SetPrivateDataInterface")) { pd_set_iface(c); return; }
    if (!strcmp(meth, "QueryInterface")) {
        const char* want = c->rdx ? com_iid_name((const void*)c->rdx) : NULL;
        int ok = com_is_a(o->cls, (const void*)c->rdx);
        if (!ok && o->cls->query && o->cls->query(o, c)) return;
        if (!ok) {
            const uint32_t* g = (const uint32_t*)c->rdx;
            fprintf(stderr, "[y0 com] %s::QueryInterface(%s {%08x}) -> E_NOINTERFACE\n", o->cls->name, want ? want : "unknown IID", g ? g[0] : 0);
            com_out(c->r8, NULL);
            RET(c, 0x80004002u);
            return;
        }
        __atomic_add_fetch(&o->refs, 1, __ATOMIC_ACQ_REL);
        com_out(c->r8, o);
        RET(c, HR_OK);
        return;
    }
    static int warned[4096];
    unsigned hsh = 0;
    for (const char* p = meth; *p; p++) hsh = hsh * 31 + (unsigned char)*p;
    if (!warned[hsh % 4096]++) fprintf(stderr, "[y0 com] unimplemented %s::%s on %s\n", iface, meth, o && o->cls ? o->cls->name : "?");
    RET(c, kind == COM_HR ? E_NOTIMPL_ : 0);
}
