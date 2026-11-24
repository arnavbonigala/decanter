#include "host.h"
#include "steam_gen.h"
#include <dlfcn.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STEAM_MAX 1200
typedef uint64_t (*fn8)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
extern void* y0_steam_handle;
void* y0_steam_shim(const char* name);
void* y0_steam_override(const char* name);
y0_ctx* y0_adopt_thread(void);
static int tried;
static pthread_mutex_t lk = PTHREAD_MUTEX_INITIALIZER;
static int n;
static void* target[STEAM_MAX];
static y0_hostfn gen[STEAM_MAX];
static int16_t acc[STEAM_MAX];
static uint8_t kind[STEAM_MAX];
static int old_user;
enum { K_INT, K_STATF, K_AVG, K_GS_STATF, K_GS_AVG, K_AUTH_TICKET, K_ACCESSOR };

void y0s_warn(const char* fmt, ...) {
    char b[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    static char seen[64][96];
    static int nseen;
    pthread_mutex_lock(&lk);
    for (int i = 0; i < nseen; i++)
        if (!strncmp(seen[i], b, sizeof seen[i] - 1)) { pthread_mutex_unlock(&lk); return; }
    if (nseen < 64) snprintf(seen[nseen++], sizeof seen[0], "%s", b);
    pthread_mutex_unlock(&lk);
    fprintf(stderr, "[y0 steam] %s\n", b);
}

static void* open_lib(void) {
    if (y0_steam_handle || tried) return y0_steam_handle;
    tried = 1;
    const char* e = getenv("Y0_STEAM_API");
    if (e && !*e) return NULL;
    char p[1024];
    snprintf(p, sizeof p, "%s/Library/Application Support/Steam/Steam.AppBundle/Steam/Contents/MacOS/Frameworks/Steam Helper.app/Contents/MacOS/libsteam_api.dylib", getenv("HOME") ? getenv("HOME") : "");
    y0_steam_handle = dlopen(e ? e : p, RTLD_NOW | RTLD_LOCAL);
    if (!y0_steam_handle) y0_log("steam: Mac steam_api not found, running without Steam");
    const char* id = getenv("Y0_STEAM_APPID");
    if (id) { setenv("SteamAppId", id, 0); setenv("SteamGameId", id, 0); }
    return y0_steam_handle;
}

static void* sym(const char* name) {
    void* f = dlsym(y0_steam_handle, name);
    if (!f) y0s_warn("%s missing from the Mac steam_api", name);
    return f;
}

static y0_ctx* gctx(void) { return y0_tls_ctx ? y0_tls_ctx : y0_adopt_thread(); }

typedef struct { uint64_t vt; void* native; int iface; } wrapper;
static wrapper pool[512];
static int npool;
static void* known[512];
static int nknown;
static uint64_t* guest_vt[64];
static pthread_mutex_t wl = PTHREAD_MUTEX_INITIALIZER;

static int is_wrapper(uint64_t p) { return p >= (uint64_t)pool && p < (uint64_t)(pool + npool); }

void* y0s_self(uint64_t g) { return is_wrapper(g) ? ((wrapper*)g)->native : (void*)g; }

static void mark_known(void* native) {
    pthread_mutex_lock(&wl);
    int i = 0;
    while (i < nknown && known[i] != native) i++;
    if (i == nknown && nknown < 512) { known[nknown] = native; __atomic_store_n(&nknown, nknown + 1, __ATOMIC_RELEASE); }
    pthread_mutex_unlock(&wl);
}

static int is_known(uint64_t p) {
    if (!p) return 0;
    if (is_wrapper(p)) return 1;
    for (int i = 0, k = __atomic_load_n(&nknown, __ATOMIC_ACQUIRE); i < k; i++) if ((uint64_t)known[i] == p) return 1;
    return 0;
}

uint64_t y0s_wrap(int iface, void* native) {
    if (!native) return 0;
    pthread_mutex_lock(&wl);
    for (int i = 0; i < npool; i++)
        if (pool[i].native == native && pool[i].iface == iface) { pthread_mutex_unlock(&wl); return (uint64_t)&pool[i]; }
    const y0s_iface* f = &y0s_ifaces[iface];
    if (!guest_vt[iface]) {
        uint64_t* vt = calloc(f->n, 8);
        for (int k = 0; k < f->n; k++) vt[k] = y0_thunk_new("steam_api64", f->cls, f->vt[k]);
        guest_vt[iface] = vt;
    }
    if (npool == 512) y0_fatal("steam: more than 512 interface objects");
    wrapper* w = &pool[npool++];
    w->vt = (uint64_t)guest_vt[iface];
    w->native = native;
    w->iface = iface;
    if (nknown < 512) { known[nknown] = native; __atomic_store_n(&nknown, nknown + 1, __ATOMIC_RELEASE); }
    pthread_mutex_unlock(&wl);
    return (uint64_t)w;
}

static int iface_for(const char* ver) {
    if (!ver) return -1;
    for (int i = 0; i < y0s_nifaces; i++)
        if (y0s_ifaces[i].ver[0] && !strcmp(y0s_ifaces[i].ver, ver)) return i;
    return -1;
}

uint64_t y0s_wrap_ver(const char* ver, void* native) {
    if (!native) return 0;
    int i = iface_for(ver);
    if (i >= 0) return y0s_wrap(i, native);
    size_t l = ver ? strlen(ver) : 0;
    while (l && ver[l - 1] >= '0' && ver[l - 1] <= '9') l--;
    for (int k = 0; k < y0s_nifaces && l; k++)
        if (!strncmp(y0s_ifaces[k].ver, ver, l) && y0s_ifaces[k].vt) {
            y0s_warn("interface %s is not the SDK 1.57 version %s; bridging with the 1.57 vtable", ver, y0s_ifaces[k].ver);
            return y0s_wrap(k, native);
        }
    y0s_warn("interface %s has no generated bridge; guest virtual calls on it will fail", ver ? ver : "?");
    return (uint64_t)native;
}

typedef struct { const void* const* vt; uint64_t guest; int iface; } proxy;
static proxy* proxies[256];
static int nproxies;

void* y0s_proxy(int iface, uint64_t guest) {
    if (!guest) return NULL;
    pthread_mutex_lock(&wl);
    for (int i = 0; i < nproxies; i++)
        if (proxies[i]->guest == guest && proxies[i]->iface == iface) { pthread_mutex_unlock(&wl); return proxies[i]; }
    proxy* p = calloc(1, sizeof *p);
    p->vt = y0s_ifaces[iface].proxy_vt;
    p->guest = guest;
    p->iface = iface;
    if (nproxies < 256) proxies[nproxies++] = p;
    else y0s_warn("more than 256 guest response objects; proxy for %llx is not cached", (unsigned long long)guest);
    pthread_mutex_unlock(&wl);
    return p;
}

static uint64_t gcall(uint64_t fn, int nargs, uint64_t* a, unsigned fmask) {
    y0_ctx* c = gctx();
    y0_ctx t = *c;
    for (int i = 0; i < 4 && i < nargs; i++)
        if (fmask >> i & 1) { memset(&t.xmm[i], 0, 16); t.xmm[i].q[0] = a[i]; }
    y0_ctx* prev = y0_tls_ctx;
    y0_tls_ctx = &t;
    uint64_t r = y0_guest_call(&t, fn, nargs, a);
    y0_tls_ctx = prev;
    c->mxcsr = t.mxcsr;
    return r;
}

static uint64_t vcall(uint64_t obj, int slot, int nargs, uint64_t* a, unsigned fmask) {
    a[0] = obj;
    return gcall((*(uint64_t**)obj)[slot], nargs, a, fmask);
}

static uint64_t hook_warn, hook_debug;
static void tramp_warn(int32_t sev, const char* text) { uint64_t a[2] = { (uint64_t)sev, (uint64_t)text }; gcall(hook_warn, 2, a, 0); }
static void tramp_debug(int32_t type, const char* text) { uint64_t a[2] = { (uint64_t)type, (uint64_t)text }; gcall(hook_debug, 2, a, 0); }

void* y0s_fnptr(const char* type, const char* method, uint64_t guest) {
    if (!guest) return NULL;
    if (!strcmp(type, "SteamAPIWarningMessageHook_t")) { hook_warn = guest; return (void*)tramp_warn; }
    if (!strcmp(type, "FSteamNetworkingSocketsDebugOutput")) { hook_debug = guest; return (void*)tramp_debug; }
    y0s_warn("%s: guest function pointer of type %s is not bridged, passing NULL", method, type);
    return NULL;
}

uint64_t y0s_guest_vcall(void* p, int slot, int nargs, uint64_t* a, unsigned fmask) {
    return vcall(((proxy*)p)->guest, slot, nargs, a, fmask);
}

static int differs(const y0s_layout* l) { return l->nspan || l->gsize != l->nsize; }

void y0s_n2g(int li, void* g, const void* nat) {
    const y0s_layout* l = &y0s_layouts[li];
    if (!differs(l)) { memcpy(g, nat, l->gsize); return; }
    memset(g, 0, l->gsize);
    for (int i = 0; i < l->nspan; i++) memcpy((uint8_t*)g + l->span[i].g, (const uint8_t*)nat + l->span[i].n, l->span[i].len);
}

void y0s_g2n(int li, void* nat, const void* g) {
    const y0s_layout* l = &y0s_layouts[li];
    if (!differs(l)) { memcpy(nat, g, l->nsize); return; }
    memset(nat, 0, l->nsize);
    for (int i = 0; i < l->nspan; i++) memcpy((uint8_t*)nat + l->span[i].n, (const uint8_t*)g + l->span[i].g, l->span[i].len);
}

void* y0s_in(int li, uint64_t g, uint32_t cnt) {
    if (!g) return NULL;
    const y0s_layout* l = &y0s_layouts[li];
    uint8_t* nat = calloc(cnt ? cnt : 1, l->nsize);
    for (uint32_t i = 0; i < cnt; i++) y0s_g2n(li, nat + (size_t)i * l->nsize, (const uint8_t*)g + (size_t)i * l->gsize);
    return nat;
}

void y0s_out(int li, uint64_t g, void* nat, uint32_t cnt) {
    if (!nat) return;
    const y0s_layout* l = &y0s_layouts[li];
    for (uint32_t i = 0; i < cnt; i++) y0s_n2g(li, (uint8_t*)g + (size_t)i * l->gsize, (const uint8_t*)nat + (size_t)i * l->nsize);
    free(nat);
}

void y0s_free(void* nat) { free(nat); }

uint64_t y0s_ret_struct(int li, const void* nat) {
    if (!nat) return 0;
    static __thread void* ring[8];
    static __thread int at;
    at = (at + 1) & 7;
    free(ring[at]);
    ring[at] = malloc(y0s_layouts[li].gsize);
    y0s_n2g(li, ring[at], nat);
    return (uint64_t)ring[at];
}

static int cb_layout(int id) {
    int lo = 0, hi = y0s_ncallbacks - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (y0s_callbacks[m].id == id) return y0s_callbacks[m].layout;
        if (y0s_callbacks[m].id < id) lo = m + 1; else hi = m - 1;
    }
    return -1;
}

static uint32_t guest_size(int id, uint32_t nsize) {
    int li = cb_layout(id);
    return li < 0 ? nsize : y0s_layouts[li].gsize;
}

#define CALL_COMPLETED 703

static void* payload_to_guest(int id, const void* nat, uint32_t nsize, uint32_t* gsize) {
    int li = cb_layout(id);
    if (li < 0) {
        y0s_warn("callback %d is not in the SDK 1.57 table; delivering the Mac layout", id);
        *gsize = nsize;
        return NULL;
    }
    const y0s_layout* l = &y0s_layouts[li];
    *gsize = l->gsize;
    if (!differs(l) && id != CALL_COMPLETED) return NULL;
    void* g = calloc(1, l->gsize);
    y0s_n2g(li, g, nat);
    if (id == CALL_COMPLETED) {
        uint8_t* p = g;
        *(uint32_t*)(p + 12) = guest_size(*(int32_t*)(p + 8), *(uint32_t*)(p + 12));
    }
    return g;
}

static _Bool get_result(void* fn, void* self, int32_t pipe, uint64_t call, void* buf, int32_t cub, int32_t id, void* failed) {
    if (self) return ((_Bool (*)(void*, uint64_t, void*, int32_t, int32_t, void*))fn)(self, call, buf, cub, id, failed);
    return ((_Bool (*)(int32_t, uint64_t, void*, int32_t, int32_t, void*))fn)(pipe, call, buf, cub, id, failed);
}

static _Bool call_result(void* fn, void* self, int32_t pipe, uint64_t call, uint64_t buf, int32_t cub, int32_t id, void* failed) {
    int li = cb_layout(id);
    if (li < 0 || !differs(&y0s_layouts[li])) {
        if (li < 0) y0s_warn("call result %d is not in the SDK 1.57 table; delivering the Mac layout", id);
        return get_result(fn, self, pipe, call, (void*)buf, cub, id, failed);
    }
    const y0s_layout* l = &y0s_layouts[li];
    void* nat = calloc(1, l->nsize);
    _Bool r = get_result(fn, self, pipe, call, nat, (int32_t)l->nsize, id, failed);
    if (r && buf && (uint32_t)cub >= l->gsize) y0s_n2g(li, (void*)buf, nat);
    else if (r) { y0s_warn("call result %d: guest buffer %d smaller than %u", id, cub, l->gsize); r = 0; }
    free(nat);
    return r;
}

_Bool y0s_api_call_result(void* self, int k, uint64_t call, uint64_t buf, int32_t cub, int32_t id, void* failed) {
    return call_result(y0s_vt(self, k), self, 0, call, buf, cub, id, failed);
}

static void h_md_get_api_call_result(y0_ctx* c) {
    static void* f;
    if (!f && !(f = sym("SteamAPI_ManualDispatch_GetAPICallResult"))) { RET(c, 0); return; }
    RET(c, call_result(f, NULL, (int32_t)c->rcx, c->rdx, c->r8, (int32_t)c->r9, (int32_t)ARG(c, 4), (void*)ARG(c, 5)));
}

static __thread void* md_payload;
static void h_md_get_next_callback(y0_ctx* c) {
    static _Bool (*f)(int32_t, void*);
    if (!f && !(f = sym("SteamAPI_ManualDispatch_GetNextCallback"))) { RET(c, 0); return; }
    uint8_t nm[32] = { 0 };
    _Bool r = f((int32_t)c->rcx, nm);
    uint8_t* g = (uint8_t*)c->rdx;
    if (r && g) {
        const uint16_t* N = y0s_cbmsg[1];
        const uint16_t* G = y0s_cbmsg[0];
        int32_t id = *(int32_t*)(nm + N[1]);
        void* np = *(void**)(nm + N[2]);
        uint32_t nsz = *(uint32_t*)(nm + N[3]), gsz;
        free(md_payload);
        md_payload = payload_to_guest(id, np, nsz, &gsz);
        memset(g, 0, G[4]);
        *(int32_t*)(g + G[0]) = *(int32_t*)(nm + N[0]);
        *(int32_t*)(g + G[1]) = id;
        *(void**)(g + G[2]) = md_payload ? md_payload : np;
        *(int32_t*)(g + G[3]) = (int32_t)gsz;
    }
    RET(c, r);
}
static void h_md_free_last_callback(y0_ctx* c) {
    static void (*f)(int32_t);
    free(md_payload);
    md_payload = NULL;
    if (f || (f = sym("SteamAPI_ManualDispatch_FreeLastCallback"))) f((int32_t)c->rcx);
}

typedef struct shadow { const void* vt; uint8_t flags; int32_t icb; uint64_t guest; struct shadow* next; } shadow;
static shadow* shadows;

static void deliver(shadow* s, void* p, int three, _Bool io, uint64_t call) {
    uint64_t guest = s->guest;
    if (!guest) { y0s_warn("callback %d fired on an object the guest already unregistered", s->icb); return; }
    uint32_t gsz;
    void* g = p ? payload_to_guest(s->icb, p, 0, &gsz) : NULL;
    *(uint8_t*)(guest + 8) = s->flags;
    if (three) {
        uint64_t a[4] = { 0, (uint64_t)(g ? g : p), (uint64_t)io, call };
        vcall(guest, y0s_cb_run3, 4, a, 0);
    } else {
        uint64_t a[2] = { 0, (uint64_t)(g ? g : p) };
        vcall(guest, y0s_cb_run1, 2, a, 0);
    }
    free(g);
}
static void sh_run1(shadow* s, void* p) { deliver(s, p, 0, 0, 0); }
static void sh_run3(shadow* s, void* p, _Bool io, uint64_t call) { deliver(s, p, 1, io, call); }
static int32_t sh_size(shadow* s) {
    int li = cb_layout(s->icb);
    if (li >= 0) return (int32_t)y0s_layouts[li].nsize;
    if (!s->guest) return 0;
    uint64_t a[1];
    return (int32_t)vcall(s->guest, y0s_cb_size, 1, a, 0);
}
static const void* const shadow_vt[] = { (const void*)sh_run1, (const void*)sh_run3, (const void*)sh_size };

static shadow* shadow_for(uint64_t guest, int create) {
    pthread_mutex_lock(&wl);
    shadow* s = shadows;
    while (s && s->guest != guest) s = s->next;
    if (!s && create) {
        for (s = shadows; s && s->guest; s = s->next) {}
        if (!s) { s = calloc(1, sizeof *s); s->next = shadows; shadows = s; }
        s->vt = shadow_vt;
        s->guest = guest;
    }
    pthread_mutex_unlock(&wl);
    return s;
}

static void sync_in(shadow* s) { s->flags = *(uint8_t*)(s->guest + 8); s->icb = *(int32_t*)(s->guest + 12); }
static void sync_out(shadow* s) { *(uint8_t*)(s->guest + 8) = s->flags; *(int32_t*)(s->guest + 12) = s->icb; }

static void h_register_callback(y0_ctx* c) {
    static void (*f)(void*, int32_t);
    if (!c->rcx || (!f && !(f = sym("SteamAPI_RegisterCallback")))) return;
    shadow* s = shadow_for(c->rcx, 1);
    sync_in(s);
    f(s, (int32_t)c->rdx);
    sync_out(s);
}
static void h_unregister_callback(y0_ctx* c) {
    static void (*f)(void*);
    shadow* s = c->rcx ? shadow_for(c->rcx, 0) : NULL;
    if (!s) { y0s_warn("UnregisterCallback on an object that was never registered"); return; }
    if (!f && !(f = sym("SteamAPI_UnregisterCallback"))) return;
    f(s);
    sync_out(s);
    s->guest = 0;
}
static void h_register_call_result(y0_ctx* c) {
    static void (*f)(void*, uint64_t);
    if (!c->rcx || (!f && !(f = sym("SteamAPI_RegisterCallResult")))) return;
    shadow* s = shadow_for(c->rcx, 1);
    sync_in(s);
    f(s, c->rdx);
    sync_out(s);
}
static void h_unregister_call_result(y0_ctx* c) {
    static void (*f)(void*, uint64_t);
    shadow* s = c->rcx ? shadow_for(c->rcx, 0) : NULL;
    if (!s) return;
    if (!f && !(f = sym("SteamAPI_UnregisterCallResult"))) return;
    f(s, c->rdx);
    sync_out(s);
}

static uint64_t counter = 1;
static void h_context_init(y0_ctx* c) {
    uint64_t p = c->rcx;
    if (*(uint64_t*)(p + 8) != counter) {
        uint64_t a[1] = { p + 16 };
        y0_guest_call(c, *(uint64_t*)p, 1, a);
        *(uint64_t*)(p + 8) = counter;
    }
    RET(c, p + 16);
}

static void* find_user(int32_t user, const char* ver) {
    static void* (*f)(int32_t, const char*);
    if (!f && !(f = sym("SteamInternal_FindOrCreateUserInterface"))) return NULL;
    return f(user, ver);
}
static void* find_gs(int32_t user, const char* ver) {
    static void* (*f)(int32_t, const char*);
    if (!f && !(f = sym("SteamInternal_FindOrCreateGameServerInterface"))) return NULL;
    return f(user, ver);
}
static void h_find_user(y0_ctx* c) { RET(c, y0s_wrap_ver((const char*)c->rdx, find_user((int32_t)c->rcx, (const char*)c->rdx))); }
static void h_find_gs(y0_ctx* c) { RET(c, y0s_wrap_ver((const char*)c->rdx, find_gs((int32_t)c->rcx, (const char*)c->rdx))); }
static void h_create_interface(y0_ctx* c) {
    static void* (*f)(const char*);
    if (!f && !(f = sym("SteamInternal_CreateInterface"))) { RET(c, 0); return; }
    RET(c, y0s_wrap_ver((const char*)c->rcx, f((const char*)c->rcx)));
}

static void* accessor(int row) {
    const y0s_flat* a = &y0s_flats[row];
    const char* ver = y0s_ifaces[a->iface].ver;
    void* r = NULL;
    if (!strcmp(a->kind, "user")) {
        int32_t (*u)(void) = dlsym(y0_steam_handle, "SteamAPI_GetHSteamUser");
        r = u ? find_user(u(), ver) : NULL;
    } else if (!strcmp(a->kind, "gameserver")) {
        int32_t (*u)(void) = dlsym(y0_steam_handle, "SteamGameServer_GetHSteamUser");
        r = u ? find_gs(u(), ver) : NULL;
    } else {
        r = find_user(0, ver);
        if (!r) r = find_gs(0, ver);
    }
    if (r) mark_known(r);
    return r;
}

static void fwd(y0_ctx* c, int i) {
    if (kind[i] == K_ACCESSOR) { RET(c, accessor(acc[i])); return; }
    if (gen[i] && (is_known(c->rcx) || is_known(c->rdx))) { gen[i](c); return; }
    void* t = target[i];
    if (!t) {
        y0s_warn("flat call %d on an object of an unknown interface version with no Mac export; returning 0", i);
        RET(c, 0);
        return;
    }
    uint64_t a[8];
    for (int k = 0; k < 8; k++) a[k] = ARG(c, k);
    switch (kind[i]) {
    case K_STATF: RET(c, ((uint8_t (*)(uint64_t, uint64_t, float))t)(a[0], a[1], c->xmm[2].f[0])); return;
    case K_AVG: RET(c, ((uint8_t (*)(uint64_t, uint64_t, float, double))t)(a[0], a[1], c->xmm[2].f[0], c->xmm[3].g[0])); return;
    case K_GS_STATF: RET(c, ((uint8_t (*)(uint64_t, uint64_t, uint64_t, float))t)(a[0], a[1], a[2], c->xmm[3].f[0])); return;
    case K_GS_AVG: RET(c, ((uint8_t (*)(uint64_t, uint64_t, uint64_t, float, double))t)(a[0], a[1], a[2], c->xmm[3].f[0], *(double*)(c->rsp + 0x28))); return;
    case K_AUTH_TICKET: if (old_user) a[4] = 0; break;
    }
    RET(c, ((fn8)t)(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7]));
}

#define F1(i) static void fw##i(y0_ctx* c) { fwd(c, i - 100); }
#define F10(i) F1(i##0) F1(i##1) F1(i##2) F1(i##3) F1(i##4) F1(i##5) F1(i##6) F1(i##7) F1(i##8) F1(i##9)
#define F100(i) F10(i##0) F10(i##1) F10(i##2) F10(i##3) F10(i##4) F10(i##5) F10(i##6) F10(i##7) F10(i##8) F10(i##9)
F100(1) F100(2) F100(3) F100(4) F100(5) F100(6) F100(7) F100(8) F100(9) F100(10) F100(11) F100(12)
#define R1(i) fw##i,
#define R10(i) R1(i##0) R1(i##1) R1(i##2) R1(i##3) R1(i##4) R1(i##5) R1(i##6) R1(i##7) R1(i##8) R1(i##9)
#define R100(i) R10(i##0) R10(i##1) R10(i##2) R10(i##3) R10(i##4) R10(i##5) R10(i##6) R10(i##7) R10(i##8) R10(i##9)
static const y0_hostfn fws[] = { R100(1) R100(2) R100(3) R100(4) R100(5) R100(6) R100(7) R100(8) R100(9) R100(10) R100(11) R100(12) };

static void st_zero(y0_ctx* c) { RET(c, 0); }
static void st_no_client(y0_ctx* c) { RET(c, 2); }
static void st_restart(y0_ctx* c) {
    char id[16];
    snprintf(id, sizeof id, "%u", (uint32_t)c->rcx);
    setenv("SteamAppId", id, 0);
    setenv("SteamGameId", id, 0);
    RET(c, 0);
}
static void st_init_bool(y0_ctx* c) {
    int (*f)(char*) = dlsym(y0_steam_handle, "SteamAPI_InitFlat");
    char err[1024];
    int ok = f && f(err) == 0;
    if (f && !ok) y0s_warn("SteamAPI_InitFlat failed: %s", err);
    counter++;
    RET(c, ok);
}
static void st_init_flat(y0_ctx* c) {
    int (*f)(char*) = dlsym(y0_steam_handle, "SteamAPI_InitFlat");
    counter++;
    RET(c, f ? (uint32_t)f((char*)c->rcx) : 2);
}
static void st_shutdown(y0_ctx* c) {
    void (*f)(void) = dlsym(y0_steam_handle, "SteamAPI_Shutdown");
    if (f) f();
    counter++;
}
static void st_gs_shutdown(y0_ctx* c) {
    void (*f)(void) = dlsym(y0_steam_handle, "SteamGameServer_Shutdown");
    if (f) f();
    counter++;
}
static void st_gs_init(y0_ctx* c) {
    _Bool (*f)(uint32_t, uint16_t, uint16_t, uint16_t, int32_t, const char*) = dlsym(y0_steam_handle, "SteamInternal_GameServer_Init");
    counter++;
    RET(c, f && f((uint32_t)c->rcx, (uint16_t)c->rdx, (uint16_t)c->r8, (uint16_t)c->r9, (int32_t)ARG(c, 4), (const char*)ARG(c, 5)));
}

static const struct { const char* name; y0_hostfn fn; } hosted[] = {
    { "SteamAPI_RestartAppIfNecessary", st_restart },
    { "SteamAPI_Init", st_init_bool },
    { "SteamAPI_InitSafe", st_init_bool },
    { "SteamAPI_InitFlat", st_init_flat },
    { "SteamInternal_SteamAPI_Init", st_init_flat },
    { "SteamAPI_Shutdown", st_shutdown },
    { "SteamGameServer_Shutdown", st_gs_shutdown },
    { "SteamInternal_GameServer_Init", st_gs_init },
    { "SteamAPI_RegisterCallback", h_register_callback },
    { "SteamAPI_UnregisterCallback", h_unregister_callback },
    { "SteamAPI_RegisterCallResult", h_register_call_result },
    { "SteamAPI_UnregisterCallResult", h_unregister_call_result },
    { "SteamInternal_ContextInit", h_context_init },
    { "SteamInternal_FindOrCreateUserInterface", h_find_user },
    { "SteamInternal_FindOrCreateGameServerInterface", h_find_gs },
    { "SteamInternal_CreateInterface", h_create_interface },
    { "SteamAPI_ManualDispatch_GetNextCallback", h_md_get_next_callback },
    { "SteamAPI_ManualDispatch_FreeLastCallback", h_md_free_last_callback },
    { "SteamAPI_ManualDispatch_GetAPICallResult", h_md_get_api_call_result },
};

static void* versioned(const char* name) {
    const char* v = strstr(name, "_v0");
    if (strncmp(name, "SteamAPI_Steam", 14) || !v) return NULL;
    char want[160];
    snprintf(want, sizeof want, "%.*s_v%%03d", (int)(v - name), name);
    if (!strncmp(name, "SteamAPI_SteamUser_v", 20) && atoi(v + 2) < 22) old_user = 1;
    for (int k = 999; k > 0; k--) {
        char s[170];
        snprintf(s, sizeof s, want, k);
        void* f = dlsym(y0_steam_handle, s);
        if (f) return f;
    }
    return NULL;
}

static int kind_of(const char* name) {
    if (!strcmp(name, "SteamAPI_ISteamUserStats_SetStatFloat")) return K_STATF;
    if (!strcmp(name, "SteamAPI_ISteamUserStats_UpdateAvgRateStat")) return K_AVG;
    if (!strcmp(name, "SteamAPI_ISteamGameServerStats_SetUserStatFloat")) return K_GS_STATF;
    if (!strcmp(name, "SteamAPI_ISteamGameServerStats_UpdateUserAvgRateStat")) return K_GS_AVG;
    if (!strcmp(name, "SteamAPI_ISteamUser_GetAuthSessionTicket")) return K_AUTH_TICKET;
    return K_INT;
}

y0_hostfn y0_steam_proc(const char* name) {
    int flat = !strcmp(name, "SteamAPI_InitFlat") || !strcmp(name, "SteamInternal_SteamAPI_Init");
    if (!open_lib()) return flat ? st_no_client : st_zero;
    for (size_t i = 0; i < sizeof hosted / sizeof *hosted; i++)
        if (!strcmp(hosted[i].name, name)) return hosted[i].fn;
    int row = -1;
    for (int i = 0; i < y0s_nflats && row < 0; i++)
        if (!strcmp(y0s_flats[i].name, name)) row = i;
    pthread_mutex_lock(&lk);
    void* f = NULL;
    if (row < 0 || y0s_flats[row].fn) {
        f = y0_steam_override(name);
        if (!f) f = dlsym(y0_steam_handle, name);
        if (!f) f = versioned(name);
        if (!f) f = y0_steam_shim(name);
    }
    y0_hostfn r = st_zero;
    if ((f || row >= 0) && n < STEAM_MAX) {
        target[n] = f;
        gen[n] = row >= 0 ? y0s_flats[row].fn : NULL;
        acc[n] = (int16_t)row;
        kind[n] = row >= 0 && !y0s_flats[row].fn ? K_ACCESSOR : (uint8_t)kind_of(name);
        r = fws[n++];
    } else if (!f) y0s_warn("%s not in Mac steam_api, returning 0", name);
    pthread_mutex_unlock(&lk);
    return r;
}
