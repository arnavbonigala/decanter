#include "com.h"
#include <string.h>
#include <pthread.h>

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

void com_call(y0_ctx* c, const char* iface, const char* meth, int kind) {
    com_obj* o = com_this(c);
    if (o && o->cls && o->cls->impl)
        for (const com_method* m = o->cls->impl; m->name; m++)
            if (!strcmp(m->name, meth)) { m->fn(c); return; }
    if (!strcmp(meth, "AddRef")) { RET(c, __atomic_add_fetch(&o->refs, 1, __ATOMIC_ACQ_REL)); return; }
    if (!strcmp(meth, "Release")) {
        int64_t r = __atomic_sub_fetch(&o->refs, 1, __ATOMIC_ACQ_REL);
        if (r == 0 && o->cls->destroy) o->cls->destroy(o->host);
        RET(c, r < 0 ? 0 : r);
        return;
    }
    if (!strcmp(meth, "QueryInterface")) {
        const uint32_t* g = (const uint32_t*)c->rdx;
        y0_log("%s::QueryInterface {%08x-...} -> self", o->cls->name, g ? g[0] : 0);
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
