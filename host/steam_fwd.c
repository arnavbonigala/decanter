#include "host.h"
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STEAM_MAX 1200
typedef uint64_t (*fn8)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
extern void* y0_steam_handle;
void* y0_steam_shim(const char* name);
void* y0_steam_override(const char* name);
static int tried;
static pthread_mutex_t lk = PTHREAD_MUTEX_INITIALIZER;
static int n;
static void* target[STEAM_MAX];
static uint8_t kind[STEAM_MAX];
static int old_user;
enum { K_INT, K_STATF, K_AVG, K_GS_STATF, K_GS_AVG, K_AUTH_TICKET };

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

static void fwd(y0_ctx* c, int i) {
    void* t = target[i];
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
    RET(c, f && f(err) == 0);
}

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
    if (!strcmp(name, "SteamAPI_RestartAppIfNecessary")) return st_restart;
    if (!strcmp(name, "SteamAPI_Init")) return st_init_bool;
    pthread_mutex_lock(&lk);
    void* f = y0_steam_override(name);
    if (!f) f = dlsym(y0_steam_handle, name);
    if (!f) f = versioned(name);
    if (!f) f = y0_steam_shim(name);
    y0_hostfn r = st_zero;
    if (f && n < STEAM_MAX) {
        target[n] = f;
        kind[n] = (uint8_t)kind_of(name);
        r = fws[n++];
    } else if (!f) y0_log("steam: %s not in Mac steam_api, returning 0", name);
    pthread_mutex_unlock(&lk);
    return r;
}
