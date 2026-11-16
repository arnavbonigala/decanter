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

static void h_htonl(y0_ctx* c) { RET(c, htonl((uint32_t)c->rcx)); }
static void h_ntohl(y0_ctx* c) { RET(c, ntohl((uint32_t)c->rcx)); }
static void h_htons(y0_ctx* c) { RET(c, htons((uint16_t)c->rcx)); }
static void h_ntohs(y0_ctx* c) { RET(c, ntohs((uint16_t)c->rcx)); }
static void h_WSAStartup(y0_ctx* c) {
    if (c->rdx) { memset((void*)c->rdx, 0, 408); *(uint16_t*)c->rdx = 0x0202; *(uint16_t*)(c->rdx + 2) = 0x0202; }
    RET(c, 0);
}
static void h_WSACleanup(y0_ctx* c) { RET(c, 0); }

static void h_CoInitializeEx(y0_ctx* c) { RET(c, 0); }
static void h_CoInitialize(y0_ctx* c) { RET(c, 0); }
static void h_CoUninitialize(y0_ctx* c) { (void)c; }
static void h_CoSetProxyBlanket(y0_ctx* c) { RET(c, 0); }
static void h_CoTaskMemFree(y0_ctx* c) { free((void*)c->rcx); }
uint64_t y0_xaudio2_create(void);
static void h_CoCreateInstance(y0_ctx* c) {
    const uint8_t* g = (const uint8_t*)c->rcx;
    if (*(uint32_t*)g == 0x5a508685 || *(uint32_t*)g == 0xdb05ea35) {
        *(uint64_t*)ARG(c, 4) = y0_xaudio2_create();
        RET(c, 0);
        return;
    }
    y0_log("CoCreateInstance clsid %08x-%04x-%04x", *(uint32_t*)g, *(uint16_t*)(g + 4), *(uint16_t*)(g + 6));
    if (ARG(c, 4)) *(uint64_t*)ARG(c, 4) = 0;
    RET(c, 0x80040154u);
}

static void h_SysAllocString(y0_ctx* c) {
    const uint16_t* s = (const uint16_t*)c->rcx;
    if (!s) { RET(c, 0); return; }
    uint32_t n = 0;
    while (s[n]) n++;
    uint8_t* b = malloc(4 + (size_t)n * 2 + 2);
    uint32_t bytes = n * 2;
    memcpy(b, &bytes, 4);
    memcpy(b + 4, s, (size_t)n * 2 + 2);
    RET(c, b + 4);
}
static void h_SysFreeString(y0_ctx* c) { if (c->rcx) free((uint8_t*)c->rcx - 4); }

static const uint16_t* wfind_last(const uint16_t* s, uint16_t ch) {
    const uint16_t* r = NULL;
    for (; *s; s++) if (*s == ch) r = s;
    return r;
}
static void h_PathFindFileNameW(y0_ctx* c) {
    const uint16_t* s = (const uint16_t*)c->rcx;
    const uint16_t* a = wfind_last(s, '\\');
    const uint16_t* b = wfind_last(s, '/');
    const uint16_t* r = a > b ? a : b;
    RET(c, r ? r + 1 : s);
}
static void h_PathFindExtensionW(y0_ctx* c) {
    const uint16_t* s = (const uint16_t*)c->rcx;
    const uint16_t* dot = NULL;
    for (const uint16_t* p = s; *p; p++) {
        if (*p == '.') dot = p;
        else if (*p == '\\' || *p == '/' || *p == ' ') dot = NULL;
    }
    if (!dot) { dot = s; while (*dot) dot++; }
    RET(c, dot);
}
uint32_t y0_file_attrs_w(const uint16_t* w);
static void h_PathFileExistsW(y0_ctx* c) { RET(c, y0_file_attrs_w((const uint16_t*)c->rcx) != 0xffffffffu); }

static void h_SHGetKnownFolderPath(y0_ctx* c) {
    const uint32_t* g = (const uint32_t*)c->rcx;
    const char* path = g && g[0] == 0x3eb685db ? "C:\\Users\\Player\\AppData\\Local" :
                       g && g[0] == 0x3eb685db + 1 ? "C:\\Users\\Player\\AppData" : "C:\\Users\\Player\\Documents";
    if (g && g[0] == 0xf1b32785) path = "C:\\Users\\Player\\AppData\\Local";
    if (g && g[0] == 0x4c5c32ff) path = "C:\\Users\\Player\\Saved Games";
    uint16_t* w = malloc(512);
    size_t i = 0;
    for (; path[i] && i < 250; i++) w[i] = (uint8_t)path[i];
    w[i] = 0;
    *(uint64_t*)c->r9 = (uint64_t)w;
    RET(c, 0);
}

static void h_XInputGetState(y0_ctx* c) { RET(c, 1167); }
static void h_XInputGetCapabilities(y0_ctx* c) { RET(c, 1167); }
static void h_XInputSetState(y0_ctx* c) { RET(c, 1167); }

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

static void di_GetDeviceStatus(y0_ctx* c) { RET(c, 1); }
typedef struct { uint32_t ofs, data, ts, seq; uint64_t app; } di_event;
typedef struct {
    int mouse, acquired;
    uint32_t bufsize, head, tail, seq;
    di_event ring[1024];
    uint8_t keys[256], buttons[8];
    int32_t dx, dy, dz;
} di_dev;
static di_dev di_devs[2];
static pthread_mutex_t di_lock = PTHREAD_MUTEX_INITIALIZER;

static void di_push(di_dev* d, uint32_t ofs, uint32_t data) {
    if (!d->acquired || !d->bufsize) return;
    uint32_t next = (d->head + 1) % 1024;
    if (next == d->tail || (d->head - d->tail + 1024) % 1024 >= d->bufsize) return;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    d->ring[d->head] = (di_event){ ofs, data, (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000), d->seq++, 0 };
    d->head = next;
}
void y0_di_mouse(uint32_t ofs, int32_t v) {
    pthread_mutex_lock(&di_lock);
    di_dev* d = &di_devs[0];
    if (ofs == 0) d->dx += v;
    else if (ofs == 4) d->dy += v;
    else if (ofs == 8) d->dz += v;
    else if (ofs >= 12 && ofs < 20) d->buttons[ofs - 12] = (uint8_t)v;
    di_push(d, ofs, (uint32_t)v);
    pthread_mutex_unlock(&di_lock);
}
void y0_di_key(uint8_t dik, int down) {
    pthread_mutex_lock(&di_lock);
    di_dev* d = &di_devs[1];
    if (!dik || (d->keys[dik] != 0) == (down != 0)) { pthread_mutex_unlock(&di_lock); return; }
    d->keys[dik] = down ? 0x80 : 0;
    di_push(d, dik, down ? 0x80 : 0);
    pthread_mutex_unlock(&di_lock);
}
void y0_di_reset_keys(void) {
    pthread_mutex_lock(&di_lock);
    for (int i = 0; i < 256; i++) if (di_devs[1].keys[i]) { di_devs[1].keys[i] = 0; di_push(&di_devs[1], (uint32_t)i, 0); }
    pthread_mutex_unlock(&di_lock);
}
static di_dev* di_this(y0_ctx* c) { return com_this(c)->host; }
static void dd_ok(y0_ctx* c) { RET(c, HR_OK); }
static void dd_SetProperty(y0_ctx* c) {
    if (c->rdx == 1 && c->r8) { pthread_mutex_lock(&di_lock); di_this(c)->bufsize = *(uint32_t*)(c->r8 + 16) < 1023 ? *(uint32_t*)(c->r8 + 16) : 1023; pthread_mutex_unlock(&di_lock); }
    RET(c, HR_OK);
}
static void dd_GetProperty(y0_ctx* c) {
    if (c->rdx == 1 && c->r8) { *(uint32_t*)(c->r8 + 16) = di_this(c)->bufsize; RET(c, HR_OK); return; }
    RET(c, 0x80004001u);
}
static void dd_Acquire(y0_ctx* c) { di_dev* d = di_this(c); int was = d->acquired; d->acquired = 1; RET(c, was ? 1 : HR_OK); }
static void dd_Unacquire(y0_ctx* c) { di_dev* d = di_this(c); int was = d->acquired; d->acquired = 0; RET(c, was ? HR_OK : 1); }
static void dd_Poll(y0_ctx* c) { RET(c, di_this(c)->acquired ? 1 : 0x8007000Cu); }
static void dd_GetDeviceState(y0_ctx* c) {
    di_dev* d = di_this(c);
    if (!d->acquired) { RET(c, 0x8007000Cu); return; }
    uint32_t n = (uint32_t)c->rdx;
    uint8_t* out = (uint8_t*)c->r8;
    pthread_mutex_lock(&di_lock);
    memset(out, 0, n);
    if (d->mouse) {
        int32_t v[3] = { d->dx, d->dy, d->dz };
        memcpy(out, v, n < 12 ? n : 12);
        if (n > 12) memcpy(out + 12, d->buttons, n - 12 < 8 ? n - 12 : 8);
        d->dx = d->dy = d->dz = 0;
    } else memcpy(out, d->keys, n < 256 ? n : 256);
    pthread_mutex_unlock(&di_lock);
    RET(c, HR_OK);
}
static void dd_GetDeviceData(y0_ctx* c) {
    di_dev* d = di_this(c);
    uint32_t cb = (uint32_t)c->rdx;
    uint8_t* out = (uint8_t*)c->r8;
    uint32_t* inout = (uint32_t*)c->r9;
    uint32_t flags = (uint32_t)ARG(c, 4);
    if (!d->acquired) { RET(c, 0x8007000Cu); return; }
    pthread_mutex_lock(&di_lock);
    uint32_t want = *inout, got = 0, t = d->tail;
    while (got < want && t != d->head) {
        if (out) memcpy(out + (size_t)got * cb, &d->ring[t], cb < sizeof(di_event) ? cb : sizeof(di_event));
        t = (t + 1) % 1024;
        got++;
    }
    if (!(flags & 1)) d->tail = t;
    pthread_mutex_unlock(&di_lock);
    *inout = got;
    RET(c, HR_OK);
}
static void dd_GetCapabilities(y0_ctx* c) {
    di_dev* d = di_this(c);
    uint32_t* caps = (uint32_t*)c->rdx;
    uint32_t sz = caps[0];
    memset(caps + 1, 0, sz - 4);
    caps[1] = 1;
    caps[2] = d->mouse ? 0x212 : 0x413;
    caps[3] = d->mouse ? 3 : 0;
    caps[4] = d->mouse ? 5 : 128;
    RET(c, HR_OK);
}
static void di_GetDeviceInfo(y0_ctx* c);
static const com_method dd_methods[] = {
    { "SetDataFormat", dd_ok }, { "SetCooperativeLevel", dd_ok }, { "SetEventNotification", dd_ok },
    { "SetProperty", dd_SetProperty }, { "GetProperty", dd_GetProperty }, { "Acquire", dd_Acquire }, { "Unacquire", dd_Unacquire },
    { "Poll", dd_Poll }, { "GetDeviceState", dd_GetDeviceState }, { "GetDeviceData", dd_GetDeviceData },
    { "GetCapabilities", dd_GetCapabilities }, { "GetDeviceInfo", di_GetDeviceInfo }, { NULL, NULL } };
static const com_class cls_didev = { "DirectInputDevice", "IDirectInputDevice8W", dd_methods, NULL };
static const uint8_t guid_sysmouse[16] = { 0x60, 0x2b, 0x1d, 0x6f, 0xa0, 0xd5, 0xcf, 0x11, 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0, 0 };
static void di_instance(uint8_t* d, int mouse) {
    memset(d, 0, 1100);
    *(uint32_t*)d = 1100;
    memcpy(d + 4, guid_sysmouse, 16);
    d[4] += mouse ? 0 : 1;
    memcpy(d + 20, d + 4, 16);
    *(uint32_t*)(d + 36) = mouse ? 0x212 : 0x413;
    const char* n = mouse ? "Mouse" : "Keyboard";
    for (int i = 0; n[i]; i++) ((uint16_t*)(d + 40))[i] = ((uint16_t*)(d + 560))[i] = (uint16_t)n[i];
    *(uint16_t*)(d + 1096) = 1;
    *(uint16_t*)(d + 1098) = mouse ? 2 : 6;
}
static void di_EnumDevices(y0_ctx* c) {
    uint32_t cls = (uint32_t)c->rdx;
    uint64_t cb = c->r8, ref = c->r9;
    static uint8_t inst[2][1100];
    int want[2] = { cls == 0 || cls == 2, cls == 0 || cls == 3 };
    for (int k = 0; k < 2; k++) {
        if (!want[k]) continue;
        di_instance(inst[k], k == 0);
        uint64_t a[2] = { (uint64_t)inst[k], ref };
        if (!(uint32_t)y0_guest_call(c, cb, 2, a)) break;
    }
    RET(c, HR_OK);
}
static void di_GetDeviceInfo(y0_ctx* c) { di_instance((uint8_t*)c->rdx, di_this(c)->mouse); RET(c, HR_OK); }
static void di_CreateDevice(y0_ctx* c) {
    const uint32_t* g = (const uint32_t*)c->rdx;
    static const uint32_t sys_tail[3] = { 0x11cfd5a0, 0x4544c7bf, 0x00005453 };
    if (g && (g[0] == 0x6f1d2b60 || g[0] == 0x6f1d2b61) && !memcmp(g + 1, sys_tail, 12)) {
        di_dev* d = &di_devs[g[0] == 0x6f1d2b61];
        d->mouse = g[0] == 0x6f1d2b60;
        fprintf(stderr, "[y0 input] DirectInput %s created\n", d->mouse ? "mouse" : "keyboard");
        com_out(c->r8, com_new(&cls_didev, d));
        RET(c, HR_OK);
        return;
    }
    if (c->r8) *(uint64_t*)c->r8 = 0;
    RET(c, 0x80040154u);
}
static const com_method di_methods[] = { { "EnumDevices", di_EnumDevices }, { "GetDeviceStatus", di_GetDeviceStatus },
                                         { "CreateDevice", di_CreateDevice }, { NULL, NULL } };
static const com_class cls_dinput = { "DirectInput8", "IDirectInput8W", di_methods, NULL };
static void h_DirectInput8Create(y0_ctx* c) { com_out(c->r9, com_new(&cls_dinput, NULL)); RET(c, HR_OK); }

#define E(d, n) { d, #n, h_##n },
const y0_export y0_misc_exports[] = {
    E("GalaxySteamWrapper64", SteamAPI_RestartAppIfNecessary) E("GalaxySteamWrapper64", SteamAPI_Init)
    E("GalaxySteamWrapper64", SteamAPI_Shutdown) E("GalaxySteamWrapper64", SteamAPI_RunCallbacks)
    E("GalaxySteamWrapper64", SteamAPI_RegisterCallback) E("GalaxySteamWrapper64", SteamAPI_UnregisterCallback)
    E("GalaxySteamWrapper64", SteamAPI_RegisterCallResult) E("GalaxySteamWrapper64", SteamAPI_UnregisterCallResult)
    E("GalaxySteamWrapper64", SteamAPI_GetHSteamUser) E("GalaxySteamWrapper64", SteamAPI_GetHSteamPipe)
    E("GalaxySteamWrapper64", SteamInternal_CreateInterface) E("GalaxySteamWrapper64", SteamInternal_ContextInit)
    E("ws2_32", htonl) E("ws2_32", ntohl) E("ws2_32", htons) E("ws2_32", ntohs) E("ws2_32", WSAStartup) E("ws2_32", WSACleanup)
    E("ole32", CoInitializeEx) E("ole32", CoInitialize) E("ole32", CoUninitialize) E("ole32", CoSetProxyBlanket)
    E("ole32", CoTaskMemFree) E("ole32", CoCreateInstance) E("oleaut32", SysAllocString) E("oleaut32", SysFreeString)
    E("shlwapi", PathFindFileNameW) E("shlwapi", PathFindExtensionW) E("shlwapi", PathFileExistsW)
    E("shell32", SHGetKnownFolderPath) { "xinput1_3", "#2", h_XInputGetState }, E("xinput9_1_0", XInputGetCapabilities)
    E("xinput9_1_0", XInputSetState) E("dbghelp", ImageDirectoryEntryToData) E("dinput8", DirectInput8Create)
    E("libtgsa", ArcadeTestDLL_InitRom) E("libtgsa", ArcadeTestDLL_Update) E("libtgsa", ArcadeTestDLL_Shutdown)
    E("libtgsa", ArcadeTestDLL_CanInsertCoin) E("libtgsa", ArcadeTestDLL_CanStartGame)
    { "ws2_32", "#8", h_htonl }, { "ws2_32", "#9", h_htons }, { "ws2_32", "#14", h_ntohl }, { "ws2_32", "#15", h_ntohs },
    { "ws2_32", "#115", h_WSAStartup }, { "ws2_32", "#116", h_WSACleanup }, { "oleaut32", "#2", h_SysAllocString },
    { "oleaut32", "#6", h_SysFreeString },
};
const size_t y0_misc_nexports = sizeof y0_misc_exports / sizeof y0_misc_exports[0];
