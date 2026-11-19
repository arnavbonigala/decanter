#include <math.h>
#include <dirent.h>
#include "host.h"
#include "com.h"
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <strings.h>
#include <arpa/inet.h>
#include <sys/stat.h>
#include <unistd.h>

enum { SK_NONE, SK_CLIENT, SK_USER, SK_FRIENDS, SK_UTILS, SK_USERSTATS, SK_APPS, SK_REMOTE, SK_OTHER };
static const char* const steam_names[] = { "?", "Client", "User", "Friends", "Utils", "UserStats", "Apps", "RemoteStorage", "Other" };
static uint64_t steam_vt[64];
static uint64_t steam_obj[64][2];
static int steam_nobj;
static pthread_mutex_t steam_lock = PTHREAD_MUTEX_INITIALIZER;

static uint64_t steam_new(int kind) {
    pthread_mutex_lock(&steam_lock);
    uint64_t r = 0;
    for (int i = 0; i < steam_nobj; i++) if ((int)steam_obj[i][1] == kind && kind != SK_OTHER) r = (uint64_t)steam_obj[i];
    if (!r && steam_nobj < 64) {
        uint64_t* o = steam_obj[steam_nobj++];
        o[0] = (uint64_t)steam_vt;
        o[1] = (uint64_t)kind;
        r = (uint64_t)o;
    }
    pthread_mutex_unlock(&steam_lock);
    return r;
}

static void remote_path(const char* name, char* out, size_t cap) {
    const char* home = getenv("HOME");
    char dir[1024];
    snprintf(dir, sizeof dir, "%s/Library/Application Support/%s/steam_remote", home ? home : "/tmp", y0_game_name);
    mkdir(dir, 0755);
    char clean[512];
    size_t k = 0;
    for (const char* p = name; *p && k < sizeof clean - 1; p++) clean[k++] = (*p == '/' || *p == '\\') ? '_' : *p;
    clean[k] = 0;
    snprintf(out, cap, "%s/%s", dir, clean);
}

static uint64_t steam_remote(y0_ctx* c, int slot) {
    char path[1600];
    struct stat sb;
    switch (slot) {
    case 0: {
        remote_path((const char*)c->rdx, path, sizeof path);
        FILE* f = fopen(path, "wb");
        if (!f) return 0;
        size_t n = fwrite((const void*)c->r8, 1, (uint32_t)c->r9, f);
        fclose(f);
        return n == (uint32_t)c->r9;
    }
    case 1: {
        remote_path((const char*)c->rdx, path, sizeof path);
        FILE* f = fopen(path, "rb");
        if (!f) return 0;
        size_t n = fread((void*)c->r8, 1, (uint32_t)c->r9, f);
        fclose(f);
        return (uint32_t)n;
    }
    case 5: return 1;
    case 6: remote_path((const char*)c->rdx, path, sizeof path); return unlink(path) == 0;
    case 13: case 14: remote_path((const char*)c->rdx, path, sizeof path); return stat(path, &sb) == 0;
    case 15: remote_path((const char*)c->rdx, path, sizeof path); return stat(path, &sb) == 0 ? (uint32_t)sb.st_size : 0;
    case 16: remote_path((const char*)c->rdx, path, sizeof path); return stat(path, &sb) == 0 ? (uint64_t)sb.st_mtime : 0;
    case 18: case 19: {
        static char names[256][256];
        static int32_t sizes[256];
        int n = 0;
        remote_path("", path, sizeof path);
        DIR* d = opendir(path);
        struct dirent* e;
        while (d && (e = readdir(d)) && n < 256) {
            if (e->d_name[0] == '.') continue;
            char full[1900];
            snprintf(full, sizeof full, "%s/%s", path, e->d_name);
            if (stat(full, &sb) || !S_ISREG(sb.st_mode)) continue;
            snprintf(names[n], sizeof names[n], "%s", e->d_name);
            sizes[n++] = (int32_t)sb.st_size;
        }
        if (d) closedir(d);
        if (slot == 18) return n;
        int i = (int)c->rdx;
        if (i < 0 || i >= n) return 0;
        if (c->r8) *(int32_t*)c->r8 = sizes[i];
        return (uint64_t)names[i];
    }
    case 20: if (c->rdx) *(uint64_t*)c->rdx = 1ull << 30; if (c->r8) *(uint64_t*)c->r8 = 1ull << 30; return 1;
    default: return 0;
    }
}

static uint64_t steam_dispatch(y0_ctx* c, int kind, int slot) {
    static const char lang[] = "english";
    static const char country[] = "US";
    switch (kind) {
    case SK_CLIENT:
        switch (slot) {
        case 0: case 2: case 3: return 1;
        case 5: return steam_new(SK_USER);
        case 8: return steam_new(SK_FRIENDS);
        case 9: return steam_new(SK_UTILS);
        case 13: return steam_new(SK_USERSTATS);
        case 15: return steam_new(SK_APPS);
        case 17: return steam_new(SK_REMOTE);
        case 6: case 10: case 11: case 12: case 14: case 16: case 18: case 23: case 24: case 25: case 26: case 27:
        case 28: case 29: case 30: case 34: case 35: case 36: return steam_new(SK_OTHER);
        default: return 0;
        }
    case SK_USER:
        if (slot == 0) return 1;
        if (slot == 1) return 1;
        if (slot == 2) { *(uint64_t*)c->rdx = 76561197960265729ull; return c->rdx; }
        return 0;
    case SK_APPS:
        if (slot == 0 || slot == 6) return 1;
        if (slot == 4 || slot == 5) return (uint64_t)lang;
        return 0;
    case SK_UTILS:
        if (slot == 2) return 1;
        if (slot == 3) return (uint64_t)time(NULL);
        if (slot == 4) return (uint64_t)country;
        if (slot == 8) return 255;
        if (slot == 9) return 638970;
        return 0;
    case SK_REMOTE: return steam_remote(c, slot);
    default: return 0;
    }
}

static void steam_slot(y0_ctx* c, int slot) {
    uint64_t* o = (uint64_t*)c->rcx;
    int kind = o ? (int)o[1] : 0;
    uint64_t r = steam_dispatch(c, kind, slot);
    static int seen[16][64];
    if (kind < 16 && !seen[kind][slot]++) fprintf(stderr, "[y0 steam] %s slot %d -> %llx\n", steam_names[kind < 9 ? kind : 0], slot, (unsigned long long)r);
    RET(c, r);
}
#define S(n) static void steam_s##n(y0_ctx* c) { steam_slot(c, n); }
S(0) S(1) S(2) S(3) S(4) S(5) S(6) S(7) S(8) S(9) S(10) S(11) S(12) S(13) S(14) S(15) S(16) S(17) S(18) S(19) S(20) S(21) S(22) S(23) S(24) S(25) S(26) S(27) S(28) S(29) S(30) S(31) S(32) S(33) S(34) S(35) S(36) S(37) S(38) S(39) S(40) S(41) S(42) S(43) S(44) S(45) S(46) S(47) S(48) S(49) S(50) S(51) S(52) S(53) S(54) S(55) S(56) S(57) S(58) S(59) S(60) S(61) S(62) S(63) 
#undef S
#define S(n) steam_s##n,
static const y0_hostfn steam_fns[64] = { S(0) S(1) S(2) S(3) S(4) S(5) S(6) S(7) S(8) S(9) S(10) S(11) S(12) S(13) S(14) S(15) S(16) S(17) S(18) S(19) S(20) S(21) S(22) S(23) S(24) S(25) S(26) S(27) S(28) S(29) S(30) S(31) S(32) S(33) S(34) S(35) S(36) S(37) S(38) S(39) S(40) S(41) S(42) S(43) S(44) S(45) S(46) S(47) S(48) S(49) S(50) S(51) S(52) S(53) S(54) S(55) S(56) S(57) S(58) S(59) S(60) S(61) S(62) S(63)  };
#undef S

static uint64_t steam_interface(const char* ver) {
    if (!steam_vt[0]) for (int i = 0; i < 64; i++) steam_vt[i] = y0_thunk_new("steam", "method", steam_fns[i]);
    int kind = SK_OTHER;
    if (ver && !strncmp(ver, "SteamClient", 11)) kind = SK_CLIENT;
    y0_log("Steam interface %s", ver ? ver : "?");
    return steam_new(kind);
}

static void h_SteamAPI_RestartAppIfNecessary(y0_ctx* c) { RET(c, 0); }
static void h_SteamAPI_Init(y0_ctx* c) { RET(c, 1); }
static void h_SteamAPI_Shutdown(y0_ctx* c) { (void)c; }
static void h_SteamAPI_RunCallbacks(y0_ctx* c) { (void)c; }
static void h_SteamAPI_RegisterCallback(y0_ctx* c) { (void)c; }
static void h_SteamAPI_UnregisterCallback(y0_ctx* c) { (void)c; }
static void h_SteamAPI_RegisterCallResult(y0_ctx* c) { (void)c; }
static void h_SteamAPI_UnregisterCallResult(y0_ctx* c) { (void)c; }
static void h_SteamAPI_GetHSteamUser(y0_ctx* c) { RET(c, 1); }
static void h_SteamAPI_GetHSteamPipe(y0_ctx* c) { RET(c, 1); }
static void h_SteamInternal_CreateInterface(y0_ctx* c) { RET(c, steam_interface((const char*)c->rcx)); }
static void h_SteamInternal_ContextInit(y0_ctx* c) {
    uint64_t p = c->rcx;
    static uint64_t counter = 1;
    if (*(uint64_t*)(p + 8) != counter) {
        memset((void*)(p + 16), 0, 8 * 16);
        uint64_t a[1] = { p + 16 };
        y0_guest_call(c, *(uint64_t*)p, 1, a);
        *(uint64_t*)(p + 8) = counter;
    }
    RET(c, p + 16);
}

static void h_ImageDirectoryEntryToData(y0_ctx* c) {
    uint8_t* base = (uint8_t*)c->rcx;
    uint16_t dir = (uint16_t)c->r8;
    if (!base) { if (c->r9) *(uint32_t*)c->r9 = 0; RET(c, 0); return; }
    uint8_t* nt = base + *(uint32_t*)(base + 0x3c);
    uint8_t* dirs = nt + 24 + 112;
    uint32_t rva = *(uint32_t*)(dirs + dir * 8), size = *(uint32_t*)(dirs + dir * 8 + 4);
    if (c->r9) *(uint32_t*)c->r9 = size;
    RET(c, rva ? base + rva : NULL);
}

static void h_ArcadeTestDLL_InitRom(y0_ctx* c) { RET(c, 0); }
static void h_ArcadeTestDLL_Update(y0_ctx* c) { RET(c, 0); }
static void h_ArcadeTestDLL_Shutdown(y0_ctx* c) { RET(c, 0); }
static void h_ArcadeTestDLL_CanInsertCoin(y0_ctx* c) { RET(c, 0); }
static void h_ArcadeTestDLL_CanStartGame(y0_ctx* c) { RET(c, 0); }

y0_hostfn y0_host_impl(const char* dll, const char* name);
#define DIERR_INVALIDPARAM 0x80070057u
#define DIERR_NOTACQUIRED 0x8007000Cu
#define DIERR_ACQUIRED 0x800700AAu
#define DIERR_NOTBUFFERED 0x80040207u
#define DIERR_UNSUPPORTED 0x80004001u
#define DIERR_DEVICENOTREG 0x80040154u
#define DIERR_NOTFOUND 0x80070002u
#define DIERR_OBJECTNOTFOUND 0x80070002u
#define DIERR_NOTINITIALIZED 0x80070015u
typedef struct { uint32_t obj, data, ts, seq; } di_event;
typedef struct { uint8_t g; uint32_t type; uint32_t flags; const char* name; uint16_t page, usage; } di_objdef;
enum { G_X, G_Y, G_Z, G_RX, G_RY, G_RZ, G_SLIDER, G_BUTTON, G_KEY, G_POV, G_UNKNOWN };
static const uint32_t g_d1[11] = { 0xA36D02E0, 0xA36D02E1, 0xA36D02E2, 0xA36D02F4, 0xA36D02F5, 0xA36D02E3, 0xA36D02E4, 0xA36D02F0, 0x55728220, 0xA36D02F2, 0xA36D02F3 };
typedef struct di_dev {
    int kind, ansi, acquired, fmt_set, overflow, slot;
    uint32_t bufsize, head, tail, seq, datasize, coop, axismode;
    uint64_t event, hwnd;
    int nobj;
    di_objdef obj[256];
    int32_t ofs[256];
    int32_t val[256];
    int32_t lmin[8], lmax[8], dz[8], sat[8];
    di_event ring[1024];
    struct di_dev* next;
} di_dev;
static di_dev* di_list;
static pthread_mutex_t di_lock = PTHREAD_MUTEX_INITIALIZER;
static const uint32_t di_tail[3] = { 0x11cfc9f3, 0x4544c7bf, 0x00005453 };
static void guid_of(uint8_t g, uint8_t* out) {
    uint32_t t[4] = { g_d1[g], di_tail[0], di_tail[1], di_tail[2] };
    if (g == G_KEY) t[1] = 0x11cfd33c;
    memcpy(out, t, 16);
}
static void di_objects(di_dev* d) {
    static const char* kn[256];
    d->nobj = 0;
    if (d->kind == 0) {
        static const char* mn[3] = { "X-axis", "Y-axis", "Wheel" };
        for (int i = 0; i < 3; i++) d->obj[d->nobj++] = (di_objdef){ (uint8_t)(G_X + i), 1u | (uint32_t)i << 8, 0, mn[i], 1, (uint16_t)(0x30 + (i == 2 ? 8 : i)) };
        static const char* bn[5] = { "Left Button", "Right Button", "Wheel Button", "Button 3", "Button 4" };
        for (int i = 0; i < 5; i++) d->obj[d->nobj++] = (di_objdef){ G_BUTTON, 4u | (uint32_t)i << 8, 0, bn[i], 9, (uint16_t)(i + 1) };
    } else if (d->kind == 1) {
        (void)kn;
        for (int i = 1; i < 256; i++) {
            int ok = (i >= 1 && i <= 0x58) || i == 0x9c || i == 0x9d || i == 0xb5 || i == 0xb7 || i == 0xb8 || i == 0xc5 || i == 0xc7 || i == 0xc8 || i == 0xc9 || i == 0xcb || i == 0xcd || i == 0xcf || i == 0xd0 || i == 0xd1 || i == 0xd2 || i == 0xd3 || i == 0xdb || i == 0xdc || i == 0xdd;
            if (ok) d->obj[d->nobj++] = (di_objdef){ G_KEY, 4u | (uint32_t)i << 8, 0, NULL, 7, 0 };
        }
    } else {
        static const uint8_t ag[5] = { G_X, G_Y, G_Z, G_RX, G_RY };
        static const char* an[5] = { "X Axis", "Y Axis", "Z Axis", "X Rotation", "Y Rotation" };
        for (int i = 0; i < 5; i++) d->obj[d->nobj++] = (di_objdef){ ag[i], 2u | (uint32_t)i << 8, 0x100, an[i], 1, (uint16_t)(0x30 + i) };
        static const char* bn[10] = { "Button 0", "Button 1", "Button 2", "Button 3", "Button 4", "Button 5", "Button 6", "Button 7", "Button 8", "Button 9" };
        for (int i = 0; i < 10; i++) d->obj[d->nobj++] = (di_objdef){ G_BUTTON, 4u | (uint32_t)i << 8, 0, bn[i], 9, (uint16_t)(i + 1) };
        d->obj[d->nobj++] = (di_objdef){ G_POV, 0x10u, 0, "Hat Switch", 1, 0x39 };
    }
    for (int i = 0; i < 256; i++) { d->ofs[i] = -1; d->val[i] = 0; }
    for (int i = 0; i < d->nobj; i++) if (d->obj[i].g == G_POV) d->val[i] = -1;
    for (int i = 0; i < 8; i++) { d->lmin[i] = 0; d->lmax[i] = 65535; d->dz[i] = 0; d->sat[i] = 10000; }
    if (d->kind == 2) for (int i = 0; i < 5; i++) d->val[i] = 32767;
}
static int obj_size(const di_objdef* o) { return o->g == G_BUTTON || o->g == G_KEY ? 1 : 4; }
static int native_ofs(di_dev* d, int i) {
    if (d->kind == 1) return (int)(d->obj[i].type >> 8 & 0xff);
    if (d->kind == 0) return i < 3 ? i * 4 : 12 + (i - 3);
    return i < 5 ? i * 4 : i < 15 ? 32 + (i - 5) : 20;
}
static int obj_ofs(di_dev* d, int i) { return d->fmt_set ? d->ofs[i] : native_ofs(d, i); }
static void di_signal(di_dev* d) {
    if (!d->event) return;
    y0_ctx t = { 0 };
    t.rcx = d->event;
    y0_host_impl("kernel32", "SetEvent")(&t);
}
static void di_change(di_dev* d, int i, int32_t v) {
    if (d->val[i] == v && !(d->kind == 0 && i < 3)) return;
    if (d->kind == 0 && i < 3) d->val[i] += v; else d->val[i] = v;
    if (!d->acquired) return;
    if (d->bufsize && d->ofs[i] >= 0) {
        uint32_t next = (d->head + 1) % 1024;
        if ((d->head - d->tail + 1024) % 1024 >= d->bufsize) d->overflow = 1;
        else {
            struct timespec ts;
            clock_gettime(CLOCK_MONOTONIC, &ts);
            d->ring[d->head] = (di_event){ (uint32_t)i, (uint32_t)(d->kind == 0 && i < 3 && !d->axismode ? v : d->val[i]), (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000), d->seq++ };
            d->head = next;
        }
    }
    di_signal(d);
}
void y0_di_mouse(uint32_t ofs, int32_t v) {
    pthread_mutex_lock(&di_lock);
    int i = ofs < 12 ? (int)ofs / 4 : (int)ofs - 12 + 3;
    for (di_dev* d = di_list; d; d = d->next) if (d->kind == 0 && i < d->nobj) di_change(d, i, v);
    pthread_mutex_unlock(&di_lock);
}
void y0_di_key(uint8_t dik, int down) {
    pthread_mutex_lock(&di_lock);
    for (di_dev* d = di_list; d; d = d->next) if (d->kind == 1) for (int i = 0; i < d->nobj; i++) if ((d->obj[i].type >> 8 & 0xff) == dik) { di_change(d, i, down ? 0x80 : 0); break; }
    pthread_mutex_unlock(&di_lock);
}
void y0_di_reset_keys(void) {
    pthread_mutex_lock(&di_lock);
    for (di_dev* d = di_list; d; d = d->next) if (d->kind == 1) for (int i = 0; i < d->nobj; i++) if (d->val[i]) di_change(d, i, 0);
    pthread_mutex_unlock(&di_lock);
}
int y0_pad_raw(uint32_t i, uint8_t* gp, char* name, int cap);
static int32_t joy_axis(di_dev* d, int a, int32_t raw) {
    int32_t lo = d->lmin[a], hi = d->lmax[a];
    double n = (raw + 32768) / 65535.0 * 2 - 1;
    double m = fabs(n) * 10000;
    if (m < d->dz[a]) n = 0;
    else if (m >= d->sat[a]) n = n < 0 ? -1 : 1;
    else n = (n < 0 ? -1 : 1) * (m - d->dz[a]) / (double)(d->sat[a] - d->dz[a] > 0 ? d->sat[a] - d->dz[a] : 1);
    return (int32_t)lround(lo + (n + 1) / 2 * (hi - lo));
}
static int joy_poll(di_dev* d) {
    uint8_t gp[12];
    if (!y0_pad_raw((uint32_t)d->slot, gp, NULL, 0)) return 0;
    uint16_t b;
    int16_t ax[4];
    memcpy(&b, gp, 2);
    memcpy(ax, gp + 4, 8);
    int32_t raw[5] = { ax[0], -1 - ax[1], 32767 + (gp[2] - gp[3]) * 128, ax[2], -1 - ax[3] };
    for (int a = 0; a < 5; a++) { if (raw[a] < -32768) raw[a] = -32768; if (raw[a] > 32767) raw[a] = 32767; di_change(d, a, joy_axis(d, a, raw[a])); }
    static const uint16_t bm[10] = { 0x1000, 0x2000, 0x4000, 0x8000, 0x100, 0x200, 0x20, 0x10, 0x40, 0x80 };
    for (int k = 0; k < 10; k++) di_change(d, 5 + k, b & bm[k] ? 0x80 : 0);
    int u = b & 1, dn = (b >> 1) & 1, l = (b >> 2) & 1, r = (b >> 3) & 1;
    int32_t pov = u && r ? 4500 : r && dn ? 13500 : dn && l ? 22500 : l && u ? 31500 : u ? 0 : r ? 9000 : dn ? 18000 : l ? 27000 : -1;
    di_change(d, 15, pov);
    return 1;
}
static void* joy_thread(void* p) {
    for (;;) {
        usleep(8000);
        pthread_mutex_lock(&di_lock);
        for (di_dev* d = di_list; d; d = d->next) if (d->kind == 2 && d->acquired && d->event) joy_poll(d);
        pthread_mutex_unlock(&di_lock);
    }
    return p;
}
static di_dev* di_this(y0_ctx* c) { return com_this(c)->host; }
static int find_obj(di_dev* d, uint32_t obj, uint32_t how) {
    if (how == 0) return -2;
    for (int i = 0; i < d->nobj; i++) {
        if (how == 1 && obj_ofs(d, i) == (int32_t)obj && obj_ofs(d, i) >= 0) return i;
        if (how == 2 && (d->obj[i].type & 0xffffff) == (obj & 0xffffff)) return i;
        if (how == 3 && d->obj[i].page == (obj >> 16) && d->obj[i].usage == (obj & 0xffff)) return i;
    }
    return -1;
}
static void dd_SetDataFormat(y0_ctx* c) {
    di_dev* d = di_this(c);
    const uint8_t* f = (const uint8_t*)c->rdx;
    if (!f) { RET(c, 0x80004003u); return; }
    if (d->acquired) { RET(c, DIERR_ACQUIRED); return; }
    uint32_t sz = *(const uint32_t*)f, osz = *(const uint32_t*)(f + 4), fl = *(const uint32_t*)(f + 8), dsz = *(const uint32_t*)(f + 12), n = *(const uint32_t*)(f + 16);
    const uint8_t* rg = *(const uint8_t* const*)(f + 24);
    if (sz != 32 || osz != 24 || dsz % 4 || (n && !rg)) { RET(c, DIERR_INVALIDPARAM); return; }
    pthread_mutex_lock(&di_lock);
    int used[256] = { 0 };
    for (int i = 0; i < 256; i++) d->ofs[i] = -1;
    for (uint32_t k = 0; k < n; k++) {
        const uint8_t* e = rg + 24 * k;
        const uint8_t* pg = *(const uint8_t* const*)e;
        uint32_t ofs = *(const uint32_t*)(e + 8), type = *(const uint32_t*)(e + 12);
        uint32_t inst = type >> 8 & 0xffff;
        for (int i = 0; i < d->nobj; i++) {
            if (used[i]) continue;
            uint8_t gg[16];
            guid_of(d->obj[i].g, gg);
            if (pg && memcmp(pg, gg, 16)) continue;
            if ((type & 0xff) && !(type & 0xff & d->obj[i].type)) continue;
            if (inst != 0xffff && inst != (d->obj[i].type >> 8 & 0xffff)) continue;
            if (ofs + (uint32_t)obj_size(&d->obj[i]) > dsz) continue;
            used[i] = 1;
            d->ofs[i] = (int32_t)ofs;
            break;
        }
    }
    d->datasize = dsz;
    d->axismode = fl & 2 ? 1 : 0;
    d->fmt_set = 1;
    pthread_mutex_unlock(&di_lock);
    RET(c, HR_OK);
}
static void dd_SetCooperativeLevel(y0_ctx* c) {
    di_dev* d = di_this(c);
    uint32_t f = (uint32_t)c->r8;
    int ex = f & 1, nex = f & 2, fg = f & 4, bg = f & 8;
    if (ex == !!nex || !fg == !bg || (f & ~0x1fu) || ((f & 0x10) && d->kind != 1)) { RET(c, DIERR_INVALIDPARAM); return; }
    if (d->kind == 1 && ex && bg) { RET(c, DIERR_UNSUPPORTED); return; }
    if ((fg || ex) && !c->rdx) { RET(c, DIERR_INVALIDPARAM); return; }
    if (d->acquired) { RET(c, DIERR_ACQUIRED); return; }
    d->coop = f;
    d->hwnd = c->rdx;
    RET(c, HR_OK);
}
static void dd_SetEventNotification(y0_ctx* c) {
    di_dev* d = di_this(c);
    if (d->acquired) { RET(c, DIERR_ACQUIRED); return; }
    pthread_mutex_lock(&di_lock);
    d->event = c->rdx;
    pthread_mutex_unlock(&di_lock);
    RET(c, HR_OK);
}
static void dd_SetProperty(y0_ctx* c) {
    di_dev* d = di_this(c);
    uint64_t prop = c->rdx;
    const uint8_t* h = (const uint8_t*)c->r8;
    if (!h || prop >> 16) { RET(c, prop >> 16 ? DIERR_UNSUPPORTED : DIERR_INVALIDPARAM); return; }
    uint32_t size = *(const uint32_t*)h, hs = *(const uint32_t*)(h + 4), obj = *(const uint32_t*)(h + 8), how = *(const uint32_t*)(h + 12);
    if (hs != 16 || how > 3) { RET(c, DIERR_INVALIDPARAM); return; }
    int idx = find_obj(d, obj, how);
    if (idx == -1) { RET(c, DIERR_OBJECTNOTFOUND); return; }
    pthread_mutex_lock(&di_lock);
    uint32_t r = HR_OK;
    uint32_t v = *(const uint32_t*)(h + 16);
    switch (prop) {
    case 1:
        if (size != 20 || idx != -2) r = DIERR_INVALIDPARAM;
        else if (d->acquired) r = DIERR_ACQUIRED;
        else d->bufsize = v < 1023 ? v : 1023;
        break;
    case 2:
        if (size != 20 || idx != -2) r = DIERR_INVALIDPARAM;
        else if (d->acquired) r = DIERR_ACQUIRED;
        else if (v > 1) r = DIERR_INVALIDPARAM;
        else d->axismode = v;
        break;
    case 4: case 5: case 6: {
        int32_t lo = *(const int32_t*)(h + 16), hi = *(const int32_t*)(h + 20);
        if (size != (prop == 4 ? 24u : 20u)) { r = DIERR_INVALIDPARAM; break; }
        if (d->kind != 2) { r = DIERR_UNSUPPORTED; break; }
        if (prop == 4 && lo >= hi) { r = DIERR_INVALIDPARAM; break; }
        if (prop != 4 && v > 10000) { r = DIERR_INVALIDPARAM; break; }
        if (d->acquired) { r = DIERR_ACQUIRED; break; }
        for (int a = 0; a < 5; a++) {
            if (idx >= 0 && idx != a) continue;
            if (prop == 4) { d->lmin[a] = lo; d->lmax[a] = hi; }
            else if (prop == 5) d->dz[a] = (int32_t)v;
            else d->sat[a] = (int32_t)v;
        }
        if (idx >= 5) r = DIERR_UNSUPPORTED;
        break;
    }
    default: r = DIERR_UNSUPPORTED;
    }
    pthread_mutex_unlock(&di_lock);
    RET(c, r);
}
static void put_name(uint8_t* p, const char* s, int ansi, int cap) {
    if (ansi) { snprintf((char*)p, (size_t)cap, "%s", s); return; }
    int i = 0;
    for (; s[i] && i < cap - 1; i++) ((uint16_t*)p)[i] = (uint8_t)s[i];
    ((uint16_t*)p)[i] = 0;
}
static const char* dev_name(di_dev* d) { return d->kind == 0 ? "Mouse" : d->kind == 1 ? "Keyboard" : "Controller (Xbox One For Windows)"; }
static void dd_GetProperty(y0_ctx* c) {
    di_dev* d = di_this(c);
    uint64_t prop = c->rdx;
    uint8_t* h = (uint8_t*)c->r8;
    if (!h || prop >> 16) { RET(c, prop >> 16 ? DIERR_UNSUPPORTED : DIERR_INVALIDPARAM); return; }
    uint32_t size = *(uint32_t*)h, hs = *(uint32_t*)(h + 4), obj = *(uint32_t*)(h + 8), how = *(uint32_t*)(h + 12);
    if (hs != 16 || how > 3) { RET(c, DIERR_INVALIDPARAM); return; }
    int idx = find_obj(d, obj, how);
    if (idx == -1) { RET(c, DIERR_OBJECTNOTFOUND); return; }
    uint32_t* v = (uint32_t*)(h + 16);
    switch (prop) {
    case 1: if (size != 20 || idx != -2) { RET(c, DIERR_INVALIDPARAM); return; } *v = d->bufsize; break;
    case 2: if (size != 20 || idx != -2) { RET(c, DIERR_INVALIDPARAM); return; } *v = d->axismode; break;
    case 3:
        if (size != 20 || idx < 0) { RET(c, DIERR_INVALIDPARAM); return; }
        if (d->obj[idx].g > G_SLIDER) { RET(c, DIERR_UNSUPPORTED); return; }
        *v = d->kind == 0 && idx == 2 ? 120 : 1;
        break;
    case 4: case 5: case 6:
        if (size != (prop == 4 ? 24u : 20u) || idx < 0) { RET(c, DIERR_INVALIDPARAM); return; }
        if (d->kind != 2 || idx >= 5) { RET(c, DIERR_UNSUPPORTED); return; }
        if (prop == 4) { ((int32_t*)v)[0] = d->lmin[idx]; ((int32_t*)v)[1] = d->lmax[idx]; }
        else *v = (uint32_t)(prop == 5 ? d->dz[idx] : d->sat[idx]);
        break;
    case 13: case 14:
        if (size != 16 + 520 || idx != -2) { RET(c, DIERR_INVALIDPARAM); return; }
        put_name(h + 16, dev_name(d), 0, 260);
        break;
    case 24:
        if (size != 20 || idx != -2) { RET(c, DIERR_INVALIDPARAM); return; }
        if (d->kind != 2) { RET(c, DIERR_UNSUPPORTED); return; }
        *v = 0x028e045eu;
        break;
    case 12: {
        if (size != 16 + 16 + 520 || idx != -2) { RET(c, DIERR_INVALIDPARAM); return; }
        if (d->kind != 2) { RET(c, DIERR_UNSUPPORTED); return; }
        static const uint32_t hidclass[4] = { 0x745a17a0, 0x11d074d3, 0xa000feb6, 0xda570fc9 };
        memcpy(h + 16, hidclass, 16);
        char path[200];
        snprintf(path, sizeof path, "\\\\?\\hid#vid_045e&pid_028e&ig_%02d#%d&0&0&0000#{4d1e55b2-f16f-11cf-88cb-001111000030}", d->slot, d->slot + 1);
        put_name(h + 32, path, 0, 260);
        break;
    }
    default: RET(c, DIERR_UNSUPPORTED); return;
    }
    RET(c, HR_OK);
}
static void dd_Acquire(y0_ctx* c) {
    di_dev* d = di_this(c);
    if (!d->fmt_set) { RET(c, DIERR_INVALIDPARAM); return; }
    pthread_mutex_lock(&di_lock);
    int was = d->acquired;
    if (!was) {
        d->acquired = 1;
        d->head = d->tail = 0;
        d->overflow = 0;
        if (d->kind == 0) for (int i = 0; i < 3; i++) d->val[i] = 0;
        if (d->kind == 2) {
            static int started;
            if (!started++) { pthread_t t; pthread_create(&t, NULL, joy_thread, NULL); pthread_detach(t); }
            joy_poll(d);
        }
    }
    pthread_mutex_unlock(&di_lock);
    RET(c, was ? 1 : HR_OK);
}
static void dd_Unacquire(y0_ctx* c) { di_dev* d = di_this(c); pthread_mutex_lock(&di_lock); int was = d->acquired; d->acquired = 0; pthread_mutex_unlock(&di_lock); RET(c, was ? HR_OK : 1); }
static void dd_Poll(y0_ctx* c) {
    di_dev* d = di_this(c);
    if (!d->acquired) { RET(c, DIERR_NOTACQUIRED); return; }
    if (d->kind != 2) { RET(c, 1); return; }
    pthread_mutex_lock(&di_lock);
    int ok = joy_poll(d);
    pthread_mutex_unlock(&di_lock);
    RET(c, ok ? HR_OK : 0x8007001Eu);
}
static void dd_GetDeviceState(y0_ctx* c) {
    di_dev* d = di_this(c);
    uint32_t n = (uint32_t)c->rdx;
    uint8_t* out = (uint8_t*)c->r8;
    if (!d->acquired) { RET(c, DIERR_NOTACQUIRED); return; }
    if (!out || n != d->datasize) { RET(c, DIERR_INVALIDPARAM); return; }
    pthread_mutex_lock(&di_lock);
    if (d->kind == 2 && !joy_poll(d)) { pthread_mutex_unlock(&di_lock); RET(c, 0x8007001Eu); return; }
    memset(out, 0, n);
    for (int i = 0; i < d->nobj; i++) {
        if (d->ofs[i] < 0) continue;
        if (obj_size(&d->obj[i]) == 1) out[d->ofs[i]] = (uint8_t)d->val[i];
        else memcpy(out + d->ofs[i], &d->val[i], 4);
    }
    if (d->kind == 0 && !d->axismode) for (int i = 0; i < 3; i++) d->val[i] = 0;
    pthread_mutex_unlock(&di_lock);
    RET(c, HR_OK);
}
static void dd_GetDeviceData(y0_ctx* c) {
    di_dev* d = di_this(c);
    uint32_t cb = (uint32_t)c->rdx;
    uint8_t* out = (uint8_t*)c->r8;
    uint32_t* inout = (uint32_t*)c->r9;
    uint32_t flags = (uint32_t)ARG(c, 4);
    if (!inout || (cb != 24 && cb != 16) || (flags & ~1u)) { RET(c, DIERR_INVALIDPARAM); return; }
    if (!d->acquired) { RET(c, DIERR_NOTACQUIRED); return; }
    if (!d->bufsize) { RET(c, DIERR_NOTBUFFERED); return; }
    pthread_mutex_lock(&di_lock);
    if (d->kind == 2) joy_poll(d);
    uint32_t want = *inout, got = 0, t = d->tail;
    while (got < want && t != d->head) {
        di_event* e = &d->ring[t];
        if (out) {
            uint8_t* o = out + (size_t)got * cb;
            memset(o, 0, cb);
            uint32_t rec[4] = { (uint32_t)d->ofs[e->obj], e->data, e->ts, e->seq };
            memcpy(o, rec, 16);
        }
        t = (t + 1) % 1024;
        got++;
    }
    if (!(flags & 1)) d->tail = t;
    uint32_t r = d->overflow ? 1 : HR_OK;
    if (!(flags & 1)) d->overflow = 0;
    pthread_mutex_unlock(&di_lock);
    *inout = got;
    RET(c, r);
}
static uint32_t dev_type(di_dev* d) { return d->kind == 0 ? 0x212 : d->kind == 1 ? 0x413 : 0x10215; }
static void dd_GetCapabilities(y0_ctx* c) {
    di_dev* d = di_this(c);
    uint32_t* caps = (uint32_t*)c->rdx;
    if (!caps) { RET(c, 0x80004003u); return; }
    if (caps[0] != 44 && caps[0] != 24) { RET(c, DIERR_INVALIDPARAM); return; }
    memset(caps + 1, 0, caps[0] - 4);
    int axes = 0, btn = 0, pov = 0;
    for (int i = 0; i < d->nobj; i++) { if (d->obj[i].g <= G_SLIDER) axes++; else if (d->obj[i].g == G_POV) pov++; else btn++; }
    caps[1] = d->kind == 2 ? 1 : 5;
    caps[2] = dev_type(d);
    caps[3] = (uint32_t)axes;
    caps[4] = (uint32_t)btn;
    caps[5] = (uint32_t)pov;
    RET(c, HR_OK);
}
static void fill_objinst(di_dev* d, int i, uint8_t* p, int ansi) {
    uint32_t sz = ansi ? 316 : 576;
    memset(p, 0, sz);
    *(uint32_t*)p = sz;
    guid_of(d->obj[i].g, p + 4);
    *(uint32_t*)(p + 20) = (uint32_t)obj_ofs(d, i);
    *(uint32_t*)(p + 24) = d->obj[i].type;
    *(uint32_t*)(p + 28) = d->obj[i].flags;
    char kb[32];
    const char* n = d->obj[i].name;
    if (!n) { snprintf(kb, sizeof kb, "Key %u", (unsigned)(d->obj[i].type >> 8 & 0xff)); n = kb; }
    put_name(p + 32, n, ansi, 260);
    uint8_t* t = p + (ansi ? 292 : 552);
    *(uint16_t*)(t + 12) = d->obj[i].page;
    *(uint16_t*)(t + 14) = d->obj[i].usage;
}
static void dd_EnumObjects(y0_ctx* c) {
    di_dev* d = di_this(c);
    uint64_t cb = c->rdx, ref = c->r8;
    uint32_t fl = (uint32_t)c->r9;
    if (!cb) { RET(c, DIERR_INVALIDPARAM); return; }
    static __thread uint8_t inst[576];
    for (int i = 0; i < d->nobj; i++) {
        uint32_t t = d->obj[i].type & 0xff;
        if (fl & 0xff && !(fl & 0xff & t)) continue;
        if (fl & 0x3000000) continue;
        fill_objinst(d, i, inst, d->ansi);
        uint64_t a[2] = { (uint64_t)inst, ref };
        if (!(uint32_t)y0_guest_call(c, cb, 2, a)) break;
    }
    RET(c, HR_OK);
}
static void dd_GetObjectInfo(y0_ctx* c) {
    di_dev* d = di_this(c);
    uint8_t* p = (uint8_t*)c->rdx;
    if (!p) { RET(c, 0x80004003u); return; }
    uint32_t sz = *(uint32_t*)p;
    if (sz != (d->ansi ? 316u : 576u) && sz != (d->ansi ? 292u : 552u)) { RET(c, DIERR_INVALIDPARAM); return; }
    int i = find_obj(d, (uint32_t)c->r8, (uint32_t)c->r9);
    if (i < 0) { RET(c, i == -2 ? DIERR_INVALIDPARAM : DIERR_OBJECTNOTFOUND); return; }
    uint8_t tmp[576];
    fill_objinst(d, i, tmp, d->ansi);
    memcpy(p, tmp, sz);
    *(uint32_t*)p = sz;
    RET(c, HR_OK);
}
static void di_instance(uint8_t* p, int kind, int slot, int ansi) {
    uint32_t sz = ansi ? 580 : 1100;
    memset(p, 0, sz);
    *(uint32_t*)p = sz;
    uint32_t g[4] = { 0x6F1D2B60u + (uint32_t)kind, 0x11cfd5a0, 0x4544c7bf, 0x00005453 };
    if (kind == 2) { g[0] = 0x9e573ed0u + (uint32_t)slot; g[1] = 0x11ee7f27; g[2] = 0x45440080; g[3] = 0x00005453; }
    memcpy(p + 4, g, 16);
    uint32_t pg[4] = { g[0], g[1], g[2], g[3] };
    if (kind == 2) { pg[0] = 0x028e045e; pg[1] = 0; pg[2] = 0x49500000; pg[3] = 0x44495644; }
    memcpy(p + 20, pg, 16);
    *(uint32_t*)(p + 36) = kind == 0 ? 0x212 : kind == 1 ? 0x413 : 0x10215;
    const char* n = kind == 0 ? "Mouse" : kind == 1 ? "Keyboard" : "Controller (Xbox One For Windows)";
    put_name(p + 40, n, ansi, 260);
    put_name(p + (ansi ? 300 : 560), n, ansi, 260);
    uint8_t* t = p + (ansi ? 560 : 1080);
    *(uint16_t*)(t + 16) = 1;
    *(uint16_t*)(t + 18) = kind == 0 ? 2 : kind == 1 ? 6 : 5;
}
static void dd_GetDeviceInfo(y0_ctx* c) {
    di_dev* d = di_this(c);
    uint8_t* p = (uint8_t*)c->rdx;
    if (!p) { RET(c, 0x80004003u); return; }
    uint32_t want = d->ansi ? 580 : 1100, old = d->ansi ? 560 : 1080;
    if (*(uint32_t*)p != want && *(uint32_t*)p != old) { RET(c, DIERR_INVALIDPARAM); return; }
    uint32_t sz = *(uint32_t*)p;
    uint8_t tmp[1100];
    di_instance(tmp, d->kind, d->slot, d->ansi);
    memcpy(p, tmp, sz);
    *(uint32_t*)p = sz;
    RET(c, HR_OK);
}
static void dd_unsupported(y0_ctx* c) { RET(c, DIERR_UNSUPPORTED); }
static void dd_CreateEffect(y0_ctx* c) { if (c->r9) *(uint64_t*)c->r9 = 0; RET(c, DIERR_UNSUPPORTED); }
static void dd_EnumEffects(y0_ctx* c) { RET(c, c->rdx ? HR_OK : DIERR_INVALIDPARAM); }
static void dd_EnumCreatedEffectObjects(y0_ctx* c) { RET(c, c->rdx ? HR_OK : DIERR_INVALIDPARAM); }
static void dd_Initialize(y0_ctx* c) { RET(c, (uint32_t)c->r8 == 0x800 ? 1 : (uint32_t)c->r8 < 0x800 ? 0x80070481u : 0x8007047Eu); }
static void dd_RunControlPanel(y0_ctx* c) { fprintf(stderr, "[y0 input] DirectInput RunControlPanel: macOS has no game controller control panel\n"); RET(c, DIERR_UNSUPPORTED); }
static void di_destroy(void* p) {
    pthread_mutex_lock(&di_lock);
    for (di_dev** q = &di_list; *q; q = &(*q)->next) if (*q == p) { *q = ((di_dev*)p)->next; break; }
    pthread_mutex_unlock(&di_lock);
    free(p);
}
static const com_method dd_methods[] = {
    { "SetDataFormat", dd_SetDataFormat }, { "SetCooperativeLevel", dd_SetCooperativeLevel }, { "SetEventNotification", dd_SetEventNotification },
    { "SetProperty", dd_SetProperty }, { "GetProperty", dd_GetProperty }, { "Acquire", dd_Acquire }, { "Unacquire", dd_Unacquire },
    { "Poll", dd_Poll }, { "GetDeviceState", dd_GetDeviceState }, { "GetDeviceData", dd_GetDeviceData },
    { "GetCapabilities", dd_GetCapabilities }, { "GetDeviceInfo", dd_GetDeviceInfo }, { "EnumObjects", dd_EnumObjects }, { "GetObjectInfo", dd_GetObjectInfo },
    { "CreateEffect", dd_CreateEffect }, { "EnumEffects", dd_EnumEffects }, { "GetEffectInfo", dd_unsupported }, { "GetForceFeedbackState", dd_unsupported },
    { "SendForceFeedbackCommand", dd_unsupported }, { "EnumCreatedEffectObjects", dd_EnumCreatedEffectObjects }, { "Escape", dd_unsupported },
    { "SendDeviceEffect", dd_unsupported }, { "Initialize", dd_Initialize }, { "RunControlPanel", dd_RunControlPanel }, { NULL, NULL } };
static const com_class cls_didev = { "DirectInputDevice", "IDirectInputDevice8W", dd_methods, di_destroy };
static int pad_present(int slot) { uint8_t gp[12]; return y0_pad_raw((uint32_t)slot, gp, NULL, 0); }
static int di_match(int kind, uint32_t cls) {
    uint32_t t = kind == 0 ? 0x12 : kind == 1 ? 0x13 : 0x15;
    if (cls == 0) return 1;
    if (cls == 1) return 0;
    if (cls == 2) return kind == 0;
    if (cls == 3) return kind == 1;
    if (cls == 4) return kind == 2;
    return (cls & 0xff) == t;
}
static int di_ansi(y0_ctx* c) { return (int)(intptr_t)com_this(c)->host == 2; }
static void di_EnumDevices(y0_ctx* c) {
    uint32_t cls = (uint32_t)c->rdx, fl = (uint32_t)ARG(c, 4);
    uint64_t cb = c->r8, ref = c->r9;
    if (!cb || (fl & ~0x70101u) || (cls > 4 && ((cls & 0xff) < 0x11 || (cls & 0xff) > 0x1c))) { RET(c, DIERR_INVALIDPARAM); return; }
    static __thread uint8_t inst[1100];
    int ansi = di_ansi(c);
    for (int k = 0; k < 6; k++) {
        int kind = k < 2 ? k : 2, slot = k < 2 ? 0 : k - 2;
        if (!di_match(kind, cls)) continue;
        if (fl & 0x100) continue;
        if (kind == 2 && !pad_present(slot)) continue;
        di_instance(inst, kind, slot, ansi);
        uint64_t a[2] = { (uint64_t)inst, ref };
        if (!(uint32_t)y0_guest_call(c, cb, 2, a)) break;
    }
    RET(c, HR_OK);
}
static int guid_kind(const uint32_t* g, int* slot) {
    static const uint32_t sys_tail[3] = { 0x11cfd5a0, 0x4544c7bf, 0x00005453 };
    if ((g[0] == 0x6f1d2b60 || g[0] == 0x6f1d2b61) && !memcmp(g + 1, sys_tail, 12)) { *slot = 0; return g[0] == 0x6f1d2b60 ? 0 : 1; }
    if (g[0] >= 0x9e573ed0 && g[0] < 0x9e573ed4 && g[1] == 0x11ee7f27 && g[2] == 0x45440080 && g[3] == 0x00005453) { *slot = (int)(g[0] - 0x9e573ed0); return 2; }
    return -1;
}
static void di_GetDeviceStatus(y0_ctx* c) {
    int slot;
    const uint32_t* g = (const uint32_t*)c->rdx;
    if (!g) { RET(c, 0x80004003u); return; }
    int k = guid_kind(g, &slot);
    if (k < 0) { RET(c, DIERR_DEVICENOTREG); return; }
    RET(c, k < 2 || pad_present(slot) ? HR_OK : 1);
}
static void di_CreateDevice(y0_ctx* c) {
    const uint32_t* g = (const uint32_t*)c->rdx;
    if (!c->r8) { RET(c, 0x80004003u); return; }
    *(uint64_t*)c->r8 = 0;
    if (!g) { RET(c, DIERR_INVALIDPARAM); return; }
    if (c->r9) { RET(c, 0x80040110u); return; }
    int slot = 0, k = guid_kind(g, &slot);
    if (k < 0) { RET(c, DIERR_DEVICENOTREG); return; }
    if (k == 2 && !pad_present(slot)) { RET(c, DIERR_DEVICENOTREG); return; }
    di_dev* d = calloc(1, sizeof *d);
    d->kind = k;
    d->slot = slot;
    d->ansi = di_ansi(c);
    di_objects(d);
    pthread_mutex_lock(&di_lock);
    d->next = di_list;
    di_list = d;
    pthread_mutex_unlock(&di_lock);
    com_out(c->r8, com_new(&cls_didev, d));
    RET(c, HR_OK);
}
static void di_Initialize(y0_ctx* c) { RET(c, !c->rdx ? DIERR_INVALIDPARAM : (uint32_t)c->r8 == 0x800 ? HR_OK : (uint32_t)c->r8 < 0x800 ? 0x80070481u : 0x8007047Eu); }
static void di_RunControlPanel(y0_ctx* c) { fprintf(stderr, "[y0 input] DirectInput RunControlPanel: macOS has no game controller control panel\n"); RET(c, DIERR_UNSUPPORTED); }
static void di_FindDevice(y0_ctx* c) { fprintf(stderr, "[y0 input] DirectInput FindDevice: no HID device names are registered on macOS\n"); RET(c, DIERR_DEVICENOTREG); }
static const com_method di_methods[] = { { "EnumDevices", di_EnumDevices }, { "GetDeviceStatus", di_GetDeviceStatus },
                                         { "CreateDevice", di_CreateDevice }, { "Initialize", di_Initialize }, { "RunControlPanel", di_RunControlPanel },
                                         { "FindDevice", di_FindDevice }, { NULL, NULL } };
static const com_class cls_dinput = { "DirectInput8", "IDirectInput8W", di_methods, NULL };
static void h_DirectInput8Create(y0_ctx* c) {
    uint32_t ver = (uint32_t)c->rdx;
    const uint32_t* iid = (const uint32_t*)c->r8;
    if (!c->r9) { RET(c, 0x80004003u); return; }
    *(uint64_t*)c->r9 = 0;
    if (!c->rcx) { RET(c, DIERR_INVALIDPARAM); return; }
    if (ver != 0x800) { RET(c, ver < 0x800 ? 0x80070481u : 0x8007047Eu); return; }
    static const uint32_t tail[3] = { 0x4da2483a, 0x645d99aa, 0x009736ed };
    if (!iid || (iid[0] != 0xbf798030 && iid[0] != 0xbf798031) || memcmp(iid + 1, tail, 12)) { RET(c, E_NOINTERFACE_); return; }
    if (ARG(c, 4)) { RET(c, 0x80040110u); return; }
    com_out(c->r9, com_new(&cls_dinput, (void*)(intptr_t)(iid[0] == 0xbf798030 ? 2 : 1)));
    RET(c, HR_OK);
}

#define E(d, n) { d, #n, h_##n },
const y0_export y0_misc_exports[] = {
    E("GalaxySteamWrapper64", SteamAPI_RestartAppIfNecessary) E("GalaxySteamWrapper64", SteamAPI_Init)
    E("GalaxySteamWrapper64", SteamAPI_Shutdown) E("GalaxySteamWrapper64", SteamAPI_RunCallbacks)
    E("GalaxySteamWrapper64", SteamAPI_RegisterCallback) E("GalaxySteamWrapper64", SteamAPI_UnregisterCallback)
    E("GalaxySteamWrapper64", SteamAPI_RegisterCallResult) E("GalaxySteamWrapper64", SteamAPI_UnregisterCallResult)
    E("GalaxySteamWrapper64", SteamAPI_GetHSteamUser) E("GalaxySteamWrapper64", SteamAPI_GetHSteamPipe)
    E("GalaxySteamWrapper64", SteamInternal_CreateInterface) E("GalaxySteamWrapper64", SteamInternal_ContextInit)
    E("dbghelp", ImageDirectoryEntryToData) E("dinput8", DirectInput8Create) E("libtgsa", ArcadeTestDLL_InitRom)
    E("libtgsa", ArcadeTestDLL_Update) E("libtgsa", ArcadeTestDLL_Shutdown) E("libtgsa", ArcadeTestDLL_CanInsertCoin)
    E("libtgsa", ArcadeTestDLL_CanStartGame)
};
const size_t y0_misc_nexports = sizeof y0_misc_exports / sizeof y0_misc_exports[0];
