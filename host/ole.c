#include "k32.h"
#include <errno.h>
#include <string.h>
#include <sys/stat.h>

static __thread int com_count, com_model;
static void co_init(y0_ctx* c, uint32_t flags) {
    int model = (flags & 2) ? 2 : 1;
    if (com_count && com_model != model) { RET(c, 0x80010106u); return; }
    com_model = model;
    RET(c, com_count++ ? 1 : 0);
}
static void h_CoInitializeEx(y0_ctx* c) { co_init(c, (uint32_t)c->rdx); }
static void h_CoInitialize(y0_ctx* c) { co_init(c, 2); }
static void h_OleInitialize(y0_ctx* c) { co_init(c, 2); }
static void h_CoUninitialize(y0_ctx* c) { if (com_count) com_count--; }
static void h_OleUninitialize(y0_ctx* c) { h_CoUninitialize(c); }
static void h_CoSetProxyBlanket(y0_ctx* c) { RET(c, 0); }
static void h_CoInitializeSecurity(y0_ctx* c) { RET(c, 0); }
static void h_CoTaskMemAlloc(y0_ctx* c) { RET(c, malloc(c->rcx ? c->rcx : 1)); }
static void h_CoTaskMemRealloc(y0_ctx* c) { RET(c, realloc((void*)c->rcx, c->rdx ? c->rdx : 1)); }
static void h_CoTaskMemFree(y0_ctx* c) { free((void*)c->rcx); }
uint64_t y0_xaudio2_create(void);
uint32_t y0_mmdev_create(const void* iid, uint64_t* out);
static void h_CoCreateInstance(y0_ctx* c) {
    const uint8_t* g = (const uint8_t*)c->rcx;
    uint64_t* out = (uint64_t*)ARG(c, 4);
    if (!out) { RET(c, 0x80004003u); return; }
    if (g && (*(uint32_t*)g == 0x5a508685 || *(uint32_t*)g == 0xdb05ea35)) { *out = y0_xaudio2_create(); RET(c, 0); return; }
    if (g && *(uint32_t*)g == 0xbcde0395) { RET(c, y0_mmdev_create((const void*)c->r9, out)); return; }
    if (g) y0_log("CoCreateInstance clsid %08x-%04x-%04x", *(uint32_t*)g, *(uint16_t*)(g + 4), *(uint16_t*)(g + 6));
    *out = 0;
    RET(c, 0x80040154u);
}
static void h_CoGetClassObject(y0_ctx* c) { if (ARG(c, 4)) *(uint64_t*)ARG(c, 4) = 0; RET(c, 0x80040154u); }
static void h_CoWaitForMultipleHandles(y0_ctx* c) {
    uint32_t r = k32_wait((int)(uint32_t)c->r8, (const uint64_t*)c->r9, 0, (uint32_t)c->rdx, ((uint32_t)c->rcx & 8) != 0);
    if (r == 0x102) { RET(c, 0x80010115u); return; }
    if (ARG(c, 4)) *(uint32_t*)ARG(c, 4) = r;
    RET(c, 0);
}

static void h_CoCreateGuid(y0_ctx* c) {
    uint8_t* g = (uint8_t*)c->rcx;
    if (!g) { RET(c, 0x80070057u); return; }
    arc4random_buf(g, 16);
    g[7] = (uint8_t)((g[7] & 0x0f) | 0x40);
    g[8] = (uint8_t)((g[8] & 0x3f) | 0x80);
    RET(c, 0);
}
static void h_UuidCreate(y0_ctx* c) { h_CoCreateGuid(c); }
static int guid_str(const uint8_t* g, uint16_t* out) {
    char s[40];
    snprintf(s, sizeof s, "{%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}", *(const uint32_t*)g, *(const uint16_t*)(g + 4), *(const uint16_t*)(g + 6), g[8], g[9], g[10],
             g[11], g[12], g[13], g[14], g[15]);
    for (int i = 0; i < 39; i++) out[i] = (uint8_t)s[i];
    return 39;
}
static void h_StringFromGUID2(y0_ctx* c) {
    if (!c->rcx || !c->rdx || (int32_t)c->r8 < 39) { RET(c, 0); return; }
    RET(c, guid_str((const uint8_t*)c->rcx, (uint16_t*)c->rdx));
}
static void h_StringFromCLSID(y0_ctx* c) {
    uint16_t* s = malloc(80);
    guid_str((const uint8_t*)c->rcx, s);
    *(uint64_t*)c->rdx = (uint64_t)s;
    RET(c, 0);
}
static void h_StringFromIID(y0_ctx* c) { h_StringFromCLSID(c); }
static int hexv(uint16_t ch) { return ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10 : -1; }
static int parse_guid(const uint16_t* s, uint8_t* g) {
    if (!s || s[0] != '{' || k32_wlen(s) != 38 || s[37] != '}') return 0;
    static const int pos[16] = { 1, 3, 5, 7, 10, 12, 15, 17, 20, 22, 25, 27, 29, 31, 33, 35 };
    if (s[9] != '-' || s[14] != '-' || s[19] != '-' || s[24] != '-') return 0;
    uint8_t b[16];
    for (int i = 0; i < 16; i++) {
        int a = hexv(s[pos[i]]), z = hexv(s[pos[i] + 1]);
        if (a < 0 || z < 0) return 0;
        b[i] = (uint8_t)(a << 4 | z);
    }
    uint32_t d1 = (uint32_t)b[0] << 24 | (uint32_t)b[1] << 16 | (uint32_t)b[2] << 8 | b[3];
    uint16_t d2 = (uint16_t)(b[4] << 8 | b[5]), d3 = (uint16_t)(b[6] << 8 | b[7]);
    memcpy(g, &d1, 4);
    memcpy(g + 4, &d2, 2);
    memcpy(g + 6, &d3, 2);
    memcpy(g + 8, b + 8, 8);
    return 1;
}
static void h_CLSIDFromString(y0_ctx* c) {
    if (!c->rdx) { RET(c, 0x80070057u); return; }
    if (!c->rcx) { memset((void*)c->rdx, 0, 16); RET(c, 0); return; }
    RET(c, parse_guid((const uint16_t*)c->rcx, (uint8_t*)c->rdx) ? 0 : 0x800401f3u);
}
static void h_IIDFromString(y0_ctx* c) {
    if (!c->rdx) { RET(c, 0x80070057u); return; }
    if (!c->rcx) { memset((void*)c->rdx, 0, 16); RET(c, 0); return; }
    RET(c, parse_guid((const uint16_t*)c->rcx, (uint8_t*)c->rdx) ? 0 : 0x80070057u);
}
static void h_IsEqualGUID(y0_ctx* c) { RET(c, !memcmp((void*)c->rcx, (void*)c->rdx, 16)); }

static uint16_t* bstr_alloc(const void* src, uint32_t bytes) {
    uint8_t* b = malloc(4 + (size_t)bytes + 2);
    memcpy(b, &bytes, 4);
    if (src) memcpy(b + 4, src, bytes);
    else memset(b + 4, 0, bytes);
    b[4 + bytes] = 0;
    b[5 + bytes] = 0;
    return (uint16_t*)(b + 4);
}
static void h_SysAllocString(y0_ctx* c) { RET(c, c->rcx ? bstr_alloc((const void*)c->rcx, (uint32_t)k32_wlen((const uint16_t*)c->rcx) * 2) : NULL); }
static void h_SysAllocStringLen(y0_ctx* c) { RET(c, bstr_alloc((const void*)c->rcx, (uint32_t)c->rdx * 2)); }
static void h_SysAllocStringByteLen(y0_ctx* c) { RET(c, bstr_alloc((const void*)c->rcx, (uint32_t)c->rdx)); }
static void h_SysFreeString(y0_ctx* c) { if (c->rcx) free((uint8_t*)c->rcx - 4); }
static void h_SysStringLen(y0_ctx* c) { RET(c, c->rcx ? ((const uint32_t*)c->rcx)[-1] / 2 : 0); }
static void h_SysStringByteLen(y0_ctx* c) { RET(c, c->rcx ? ((const uint32_t*)c->rcx)[-1] : 0); }
static void h_SysReAllocString(y0_ctx* c) {
    uint64_t* pb = (uint64_t*)c->rcx;
    if (!pb) { RET(c, 0); return; }
    uint16_t* n = c->rdx ? bstr_alloc((const void*)c->rdx, (uint32_t)k32_wlen((const uint16_t*)c->rdx) * 2) : NULL;
    if (*pb) free((uint8_t*)*pb - 4);
    *pb = (uint64_t)n;
    RET(c, 1);
}
static void h_SysReAllocStringLen(y0_ctx* c) {
    uint64_t* pb = (uint64_t*)c->rcx;
    if (!pb) { RET(c, 0); return; }
    uint16_t* n = bstr_alloc((const void*)c->rdx, (uint32_t)c->r8 * 2);
    if (*pb) free((uint8_t*)*pb - 4);
    *pb = (uint64_t)n;
    RET(c, 1);
}
static void release_iface(y0_ctx* c, uint64_t p) {
    if (!p) return;
    uint64_t fn = (*(uint64_t**)p)[2];
    uint64_t a[1] = { p };
    y0_guest_call(c, fn, 1, a);
}
static void addref_iface(y0_ctx* c, uint64_t p) {
    if (!p) return;
    uint64_t fn = (*(uint64_t**)p)[1];
    uint64_t a[1] = { p };
    y0_guest_call(c, fn, 1, a);
}
static void h_VariantInit(y0_ctx* c) { if (c->rcx) memset((void*)c->rcx, 0, 8); }
static uint32_t variant_clear(y0_ctx* c, uint8_t* v) {
    if (!v) return 0x80070057u;
    uint16_t vt = *(uint16_t*)v;
    uint64_t val = *(uint64_t*)(v + 8);
    if (vt == 8 && val) free((uint8_t*)val - 4);
    if ((vt == 9 || vt == 13) && val) release_iface(c, val);
    memset(v, 0, 24);
    return 0;
}
static void h_VariantClear(y0_ctx* c) { RET(c, variant_clear(c, (uint8_t*)c->rcx)); }
static void h_VariantCopy(y0_ctx* c) {
    uint8_t *d = (uint8_t*)c->rcx, *s = (uint8_t*)c->rdx;
    if (!d || !s) { RET(c, 0x80070057u); return; }
    if (d == s) { RET(c, 0); return; }
    variant_clear(c, d);
    memcpy(d, s, 24);
    uint16_t vt = *(uint16_t*)s;
    uint64_t val = *(uint64_t*)(s + 8);
    if (vt == 8 && val) *(uint64_t*)(d + 8) = (uint64_t)bstr_alloc((const void*)val, ((const uint32_t*)val)[-1]);
    if ((vt == 9 || vt == 13) && val) addref_iface(c, val);
    RET(c, 0);
}
static void h_PropVariantClear(y0_ctx* c) {
    uint8_t* v = (uint8_t*)c->rcx;
    if (!v) { RET(c, 0); return; }
    uint16_t vt = *(uint16_t*)v;
    uint64_t val = *(uint64_t*)(v + 8);
    if ((vt == 31 || vt == 30 || vt == 72) && val) free((void*)val);
    else if (vt == 8 && val) free((uint8_t*)val - 4);
    else if ((vt == 9 || vt == 13) && val) release_iface(c, val);
    memset(v, 0, 24);
    RET(c, 0);
}

static const struct { uint32_t csidl; const uint8_t* guid; const char* path; } folders[] = {
    { 0x1a, (const uint8_t*)"\xdb\x85\xb6\x3e\xf9\x65\xf6\x4c\xa0\x3a\xe3\xef\x65\x72\x9f\x3d", "C:\\Users\\Player\\AppData\\Roaming" },
    { 0x1c, (const uint8_t*)"\x85\x27\xb3\xf1\xba\x6f\xcf\x4f\x9d\x55\x7b\x8e\x7f\x15\x70\x91", "C:\\Users\\Player\\AppData\\Local" },
    { 0xffff, (const uint8_t*)"\xa4\xa1\x20\xa5\x80\x17\xf6\x4f\xbd\x18\x16\x73\x43\xc5\xaf\x16", "C:\\Users\\Player\\AppData\\LocalLow" },
    { 0x05, (const uint8_t*)"\xd0\x9a\xd3\xfd\x8f\x23\xaf\x46\xad\xb4\x6c\x85\x48\x03\x69\xc7", "C:\\Users\\Player\\Documents" },
    { 0xffff, (const uint8_t*)"\xff\x32\x5c\x4c\x9d\xbb\xb0\x43\xb5\xb4\x2d\x72\xe5\x4e\xaa\xa4", "C:\\Users\\Player\\Saved Games" },
    { 0x23, (const uint8_t*)"\x82\x5d\xab\x62\xc1\xfd\xc3\x4d\xa9\xdd\x07\x0d\x1d\x49\x5d\x97", "C:\\ProgramData" },
    { 0x10, (const uint8_t*)"\x3a\xcc\xbf\xb4\x2c\xdb\x4c\x42\xb0\x29\x7f\xe9\x9a\x87\xc6\x41", "C:\\Users\\Player\\Desktop" },
    { 0x27, (const uint8_t*)"\x30\x81\xe2\x33\x1e\x4e\x76\x46\x83\x5a\x98\x39\x5c\x3b\xc3\xbb", "C:\\Users\\Player\\Pictures" },
    { 0x0d, (const uint8_t*)"\xd2\x8b\xd0\x4b\x05\x60\xd5\x42\xbd\x1e\x6d\x49\x10\x96\xc6\x5e", "C:\\Users\\Player\\Music" },
    { 0x0e, (const uint8_t*)"\x9c\x5d\x81\x18\xf8\x8c\x4c\x49\xa9\x12\x4a\x07\x9c\xf2\x7c\xb2", "C:\\Users\\Player\\Videos" },
    { 0xffff, (const uint8_t*)"\x90\xe2\x4d\x37\x3f\x12\x65\x45\x91\x64\x39\xc4\x92\x5e\x46\x7b", "C:\\Users\\Player\\Downloads" },
    { 0x28, (const uint8_t*)"\x8f\x85\x6c\x5e\x22\x0e\x60\x47\x9a\xfe\xea\x33\x17\xb6\x71\x73", "C:\\Users\\Player" },
    { 0x00, NULL, "C:\\Users\\Player\\Desktop" },
    { 0x26, NULL, "C:\\Program Files" },
    { 0x2a, NULL, "C:\\Program Files (x86)" },
    { 0x2b, NULL, "C:\\Program Files\\Common Files" },
    { 0x24, NULL, "C:\\Windows" },
    { 0x25, NULL, "C:\\Windows\\system32" },
    { 0x14, NULL, "C:\\Windows\\Fonts" },
    { 0x2e, NULL, "C:\\Users\\Public\\Documents" },
    { 0x2f, NULL, "C:\\ProgramData\\Microsoft\\Windows\\Start Menu\\Programs\\Administrative Tools" },
};
static const char* csidl_path(uint32_t id) {
    for (size_t i = 0; i < sizeof folders / sizeof *folders; i++) if (folders[i].csidl == (id & 0xff)) return folders[i].path;
    return NULL;
}
static void ensure_dir(const char* win) {
    char hp[1024];
    if (!k32_to_host(win, hp)) return;
    for (char* p = hp + 1; *p; p++) if (*p == '/') { *p = 0; mkdir(hp, 0755); *p = '/'; }
    mkdir(hp, 0755);
}
static void h_SHGetFolderPathW(y0_ctx* c) {
    const char* p = csidl_path((uint32_t)c->rdx);
    if (!p || !ARG(c, 4)) { RET(c, 0x80070057u); return; }
    if ((uint32_t)c->rdx & 0x8000) ensure_dir(p);
    k32_u2w(p, (uint16_t*)ARG(c, 4), 260);
    RET(c, 0);
}
static void h_SHGetFolderPathA(y0_ctx* c) {
    const char* p = csidl_path((uint32_t)c->rdx);
    if (!p || !ARG(c, 4)) { RET(c, 0x80070057u); return; }
    if ((uint32_t)c->rdx & 0x8000) ensure_dir(p);
    snprintf((char*)ARG(c, 4), 260, "%s", p);
    RET(c, 0);
}
static void h_SHGetSpecialFolderPathW(y0_ctx* c) {
    const char* p = csidl_path((uint32_t)c->r8);
    if (!p || !c->rdx) { RET(c, 0); return; }
    if ((uint32_t)c->r9) ensure_dir(p);
    k32_u2w(p, (uint16_t*)c->rdx, 260);
    RET(c, 1);
}
static void h_SHGetSpecialFolderPathA(y0_ctx* c) {
    const char* p = csidl_path((uint32_t)c->r8);
    if (!p || !c->rdx) { RET(c, 0); return; }
    if ((uint32_t)c->r9) ensure_dir(p);
    snprintf((char*)c->rdx, 260, "%s", p);
    RET(c, 1);
}
static void h_SHGetKnownFolderPath(y0_ctx* c) {
    const uint8_t* g = (const uint8_t*)c->rcx;
    uint64_t* out = (uint64_t*)c->r9;
    if (!out) { RET(c, 0x80070057u); return; }
    *out = 0;
    for (size_t i = 0; g && i < sizeof folders / sizeof *folders; i++) {
        if (!folders[i].guid || memcmp(folders[i].guid, g, 16)) continue;
        if ((uint32_t)c->rdx & 0x8000) ensure_dir(folders[i].path);
        size_t n = strlen(folders[i].path) + 1;
        uint16_t* w = malloc(n * 2);
        k32_u2w(folders[i].path, w, n);
        *out = (uint64_t)w;
        RET(c, 0);
        return;
    }
    RET(c, 0x80070002u);
}
static int mkdirs(const char* win) {
    char hp[1024];
    if (!win[0] || !(win[1] == ':' || (win[0] == '\\' && win[1] == '\\'))) return 161;
    if (!k32_to_host(win, hp)) return 161;
    struct stat st;
    if (!stat(hp, &st)) return 183;
    for (char* p = hp + 1; *p; p++) if (*p == '/') { *p = 0; mkdir(hp, 0755); *p = '/'; }
    if (mkdir(hp, 0755) && errno != EEXIST) return errno == ENOENT ? 3 : 5;
    return 0;
}
static void h_SHCreateDirectoryExW(y0_ctx* c) { if (!c->rdx) { RET(c, 161); return; } W2U(c->rdx, p); RET(c, mkdirs(p)); }
static void h_SHCreateDirectoryExA(y0_ctx* c) { RET(c, c->rdx ? mkdirs((const char*)c->rdx) : 161); }
static void h_SHCreateDirectory(y0_ctx* c) { h_SHCreateDirectoryExW(c); }
static void h_ShellExecuteW(y0_ctx* c) { y0_log("ShellExecute ignored"); RET(c, 42); }
static void h_ShellExecuteA(y0_ctx* c) { y0_log("ShellExecute ignored: %s", c->r8 ? (const char*)c->r8 : ""); RET(c, 42); }
static void h_ShellExecuteExW(y0_ctx* c) { RET(c, 1); }
static void h_CommandLineToArgvW(y0_ctx* c) {
    const uint16_t* s = (const uint16_t*)c->rcx;
    int32_t* argc = (int32_t*)c->rdx;
    if (!argc) { SETERR(87); RET(c, 0); return; }
    size_t n = s ? k32_wlen(s) : 0;
    uint16_t* buf = malloc((n + 2) * 2);
    uint64_t starts[512];
    int k = 0, o = 0;
    size_t i = 0;
    if (!s || !*s) { starts[k++] = 0; buf[o++] = 0; }
    else {
        starts[k++] = 0;
        if (s[0] == '"') { i = 1; while (i < n && s[i] != '"') buf[o++] = s[i++]; if (i < n) i++; }
        else while (i < n && s[i] != ' ' && s[i] != '\t') buf[o++] = s[i++];
        buf[o++] = 0;
        while (i < n) {
            while (i < n && (s[i] == ' ' || s[i] == '\t')) i++;
            if (i >= n || k >= 511) break;
            starts[k++] = (uint64_t)o;
            int q = 0;
            while (i < n && (q || (s[i] != ' ' && s[i] != '\t'))) {
                if (s[i] == '\\') {
                    size_t b = 0;
                    while (i < n && s[i] == '\\') { b++; i++; }
                    if (i < n && s[i] == '"') {
                        for (size_t j = 0; j < b / 2; j++) buf[o++] = '\\';
                        if (b % 2) { buf[o++] = '"'; i++; }
                    } else for (size_t j = 0; j < b; j++) buf[o++] = '\\';
                    continue;
                }
                if (s[i] == '"') {
                    if (q && i + 1 < n && s[i + 1] == '"') { buf[o++] = '"'; i += 2; continue; }
                    q = !q;
                    i++;
                    continue;
                }
                buf[o++] = s[i++];
            }
            buf[o++] = 0;
        }
    }
    uint8_t* blk = k32_alloc(0, 8 * ((size_t)k + 1) + (size_t)o * 2, 0);
    uint16_t* strs = (uint16_t*)(blk + 8 * ((size_t)k + 1));
    memcpy(strs, buf, (size_t)o * 2);
    for (int j = 0; j < k; j++) ((uint64_t*)blk)[j] = (uint64_t)(strs + starts[j]);
    ((uint64_t*)blk)[k] = 0;
    free(buf);
    *argc = k;
    RET(c, blk);
}

#define PATHFN(T, S)                                                                                                       \
    static int is_sep_##S(T ch) { return ch == '\\' || ch == '/'; }                                                        \
    static size_t len_##S(const T* s) { size_t n = 0; while (s[n]) n++; return n; }                                        \
    static void h_PathFindFileName##S(y0_ctx* c) {                                                                         \
        const T* s = (const T*)c->rcx;                                                                                     \
        if (!s) { RET(c, 0); return; }                                                                                     \
        const T* r = s;                                                                                                    \
        for (const T* p = s; *p; p++) if ((is_sep_##S(*p) || *p == ':') && p[1] && !is_sep_##S(p[1])) r = p + 1;          \
        RET(c, r);                                                                                                         \
    }                                                                                                                      \
    static void h_PathFindExtension##S(y0_ctx* c) {                                                                        \
        const T* s = (const T*)c->rcx;                                                                                     \
        if (!s) { RET(c, 0); return; }                                                                                     \
        const T* dot = NULL;                                                                                               \
        const T* p = s;                                                                                                    \
        for (; *p; p++) {                                                                                                  \
            if (*p == '.') dot = p;                                                                                        \
            else if (is_sep_##S(*p) || *p == ' ') dot = NULL;                                                              \
        }                                                                                                                  \
        RET(c, dot ? dot : p);                                                                                             \
    }                                                                                                                      \
    static void canon_##S(T* d, const T* s) {                                                                              \
        size_t o = 0, i = 0, n = len_##S(s), root = 0;                                                                     \
        if (n >= 2 && s[1] == ':') { d[o++] = s[0]; d[o++] = ':'; i = 2; if (i < n && is_sep_##S(s[i])) { d[o++] = '\\'; i++; } root = o; } \
        else if (n >= 2 && is_sep_##S(s[0]) && is_sep_##S(s[1])) { d[o++] = '\\'; d[o++] = '\\'; i = 2; root = o; }      \
        else if (n && is_sep_##S(s[0])) { d[o++] = '\\'; i = 1; root = o; }                                               \
        while (i < n) {                                                                                                    \
            size_t j = i;                                                                                                  \
            while (j < n && !is_sep_##S(s[j])) j++;                                                                        \
            size_t l = j - i;                                                                                              \
            if (l == 1 && s[i] == '.') {}                                                                                  \
            else if (l == 2 && s[i] == '.' && s[i + 1] == '.') {                                                           \
                if (o > root) { if (o && d[o - 1] == '\\') o--; while (o > root && d[o - 1] != '\\') o--; }               \
            } else {                                                                                                       \
                if (o > root && d[o - 1] != '\\') d[o++] = '\\';                                                           \
                for (size_t k = i; k < j; k++) d[o++] = s[k];                                                              \
            }                                                                                                              \
            i = j < n ? j + 1 : j;                                                                                         \
            if (j < n && j + 1 == n && o > root && d[o - 1] != '\\') d[o++] = '\\';                                       \
        }                                                                                                                  \
        if (!o) d[o++] = '\\';                                                                                             \
        d[o] = 0;                                                                                                          \
    }                                                                                                                      \
    static void h_PathCanonicalize##S(y0_ctx* c) {                                                                         \
        if (!c->rcx || !c->rdx) { RET(c, 0); return; }                                                                     \
        T tmp[1040];                                                                                                       \
        canon_##S(tmp, (const T*)c->rdx);                                                                                  \
        memcpy((void*)c->rcx, tmp, (len_##S(tmp) + 1) * sizeof(T));                                                        \
        RET(c, 1);                                                                                                         \
    }                                                                                                                      \
    static int is_abs_##S(const T* s) { return s[0] && (s[1] == ':' || is_sep_##S(s[0])); }                               \
    static void h_PathCombine##S(y0_ctx* c) {                                                                              \
        T* d = (T*)c->rcx;                                                                                                 \
        const T *a = (const T*)c->rdx, *b = (const T*)c->r8;                                                               \
        if (!d || (!a && !b)) { RET(c, 0); return; }                                                                       \
        T tmp[1040];                                                                                                       \
        size_t o = 0;                                                                                                      \
        if (b && is_abs_##S(b) && !(is_sep_##S(b[0]) && !is_sep_##S(b[1]) && a && a[0] && a[1] == ':')) {                 \
            for (size_t i = 0; b[i] && o < 1030; i++) tmp[o++] = b[i];                                                     \
        } else if (b && is_sep_##S(b[0]) && a && a[1] == ':') {                                                            \
            tmp[o++] = a[0]; tmp[o++] = ':';                                                                               \
            for (size_t i = 0; b[i] && o < 1030; i++) tmp[o++] = b[i];                                                     \
        } else {                                                                                                           \
            if (a) for (size_t i = 0; a[i] && o < 1030; i++) tmp[o++] = a[i];                                              \
            if (b && b[0]) { if (o && !is_sep_##S(tmp[o - 1])) tmp[o++] = '\\'; for (size_t i = 0; b[i] && o < 1030; i++) tmp[o++] = b[i]; } \
        }                                                                                                                  \
        tmp[o] = 0;                                                                                                        \
        T out[1040];                                                                                                       \
        canon_##S(out, tmp);                                                                                               \
        size_t n = len_##S(out);                                                                                           \
        if (n >= 260) { d[0] = 0; RET(c, 0); return; }                                                                     \
        memcpy(d, out, (n + 1) * sizeof(T));                                                                               \
        RET(c, d);                                                                                                         \
    }                                                                                                                      \
    static void h_PathAppend##S(y0_ctx* c) {                                                                               \
        T* p = (T*)c->rcx;                                                                                                 \
        const T* m = (const T*)c->rdx;                                                                                     \
        if (!p || !m) { RET(c, 0); return; }                                                                               \
        if (is_sep_##S(m[0]) && !is_sep_##S(m[1])) m++;                                                                    \
        c->rdx = (uint64_t)p;                                                                                              \
        c->r8 = (uint64_t)m;                                                                                               \
        T tmp[1040];                                                                                                       \
        c->rcx = (uint64_t)tmp;                                                                                            \
        h_PathCombine##S(c);                                                                                               \
        if (!c->rax) { RET(c, 0); return; }                                                                                \
        memcpy(p, tmp, (len_##S(tmp) + 1) * sizeof(T));                                                                   \
        RET(c, 1);                                                                                                         \
    }                                                                                                                      \
    static void h_PathRemoveFileSpec##S(y0_ctx* c) {                                                                       \
        T* s = (T*)c->rcx;                                                                                                 \
        if (!s) { RET(c, 0); return; }                                                                                     \
        size_t n = len_##S(s), cut = 0, has = 0;                                                                           \
        for (size_t i = 0; i < n; i++) if (is_sep_##S(s[i])) { cut = i; has = 1; }                                        \
        if (!has) { if (n >= 2 && s[1] == ':') { if (n == 2) { RET(c, 0); return; } s[2] = 0; RET(c, 1); return; } int r = n > 0; s[0] = 0; RET(c, r); return; } \
        if (cut == 0 || (cut == 2 && s[1] == ':')) { if (s[cut + 1] == 0) { RET(c, 0); return; } s[cut + 1] = 0; RET(c, 1); return; } \
        if (cut == 1 && is_sep_##S(s[0])) { RET(c, 0); return; }                                                           \
        s[cut] = 0;                                                                                                        \
        RET(c, 1);                                                                                                         \
    }                                                                                                                      \
    static void h_PathIsRelative##S(y0_ctx* c) { const T* s = (const T*)c->rcx; RET(c, !s || !*s || !is_abs_##S(s)); }   \
    static void h_PathIsRoot##S(y0_ctx* c) {                                                                               \
        const T* s = (const T*)c->rcx;                                                                                     \
        RET(c, s && ((is_sep_##S(s[0]) && !s[1]) || (s[0] && s[1] == ':' && is_sep_##S(s[2]) && !s[3])));                 \
    }                                                                                                                      \
    static void h_PathAddBackslash##S(y0_ctx* c) {                                                                         \
        T* s = (T*)c->rcx;                                                                                                 \
        if (!s) { RET(c, 0); return; }                                                                                     \
        size_t n = len_##S(s);                                                                                             \
        if (n && !is_sep_##S(s[n - 1])) { if (n + 1 >= 260) { RET(c, 0); return; } s[n++] = '\\'; s[n] = 0; }            \
        RET(c, s + n);                                                                                                     \
    }                                                                                                                      \
    static void h_PathRemoveBackslash##S(y0_ctx* c) {                                                                      \
        T* s = (T*)c->rcx;                                                                                                 \
        if (!s) { RET(c, 0); return; }                                                                                     \
        size_t n = len_##S(s);                                                                                             \
        if (n && is_sep_##S(s[n - 1]) && !(n == 3 && s[1] == ':') && n > 1) s[--n] = 0;                                   \
        RET(c, s + (n ? n - 1 : 0));                                                                                       \
    }                                                                                                                      \
    static void h_PathStripPath##S(y0_ctx* c) {                                                                            \
        T* s = (T*)c->rcx;                                                                                                 \
        if (!s) return;                                                                                                    \
        h_PathFindFileName##S(c);                                                                                          \
        const T* f = (const T*)c->rax;                                                                                     \
        if (f != s) memmove(s, f, (len_##S(f) + 1) * sizeof(T));                                                           \
    }                                                                                                                      \
    static void h_PathRemoveExtension##S(y0_ctx* c) {                                                                      \
        if (!c->rcx) return;                                                                                               \
        h_PathFindExtension##S(c);                                                                                         \
        *(T*)c->rax = 0;                                                                                                   \
    }                                                                                                                      \
    static void h_PathRenameExtension##S(y0_ctx* c) {                                                                      \
        T* s = (T*)c->rcx;                                                                                                 \
        const T* e = (const T*)c->rdx;                                                                                     \
        if (!s || !e) { RET(c, 0); return; }                                                                               \
        h_PathFindExtension##S(c);                                                                                         \
        T* x = (T*)c->rax;                                                                                                 \
        size_t base = (size_t)(x - s), el = len_##S(e);                                                                    \
        if (base + el >= 260) { RET(c, 0); return; }                                                                       \
        memcpy(x, e, (el + 1) * sizeof(T));                                                                                \
        RET(c, 1);                                                                                                         \
    }
PATHFN(uint16_t, W)
PATHFN(char, A)

static void h_PathFileExistsW(y0_ctx* c) { RET(c, c->rcx && y0_file_attrs_w((const uint16_t*)c->rcx) != 0xffffffffu); }
static void h_PathFileExistsA(y0_ctx* c) {
    if (!c->rcx) { RET(c, 0); return; }
    uint16_t w[1024];
    if (k32_a2w((const char*)c->rcx, -1, w, 1024) <= 0) { RET(c, 0); return; }
    RET(c, y0_file_attrs_w(w) != 0xffffffffu);
}
static void h_PathIsDirectoryW(y0_ctx* c) {
    uint32_t a = c->rcx ? y0_file_attrs_w((const uint16_t*)c->rcx) : 0xffffffffu;
    RET(c, a != 0xffffffffu && (a & 0x10) ? 0x10 : 0);
}
static void h_PathIsDirectoryA(y0_ctx* c) {
    uint16_t w[1024];
    if (!c->rcx || k32_a2w((const char*)c->rcx, -1, w, 1024) <= 0) { RET(c, 0); return; }
    uint32_t a = y0_file_attrs_w(w);
    RET(c, a != 0xffffffffu && (a & 0x10) ? 0x10 : 0);
}
static uint16_t wlow(uint16_t ch) { return ch >= 'A' && ch <= 'Z' ? ch + 32 : ch >= 0xc0 && ch <= 0xde && ch != 0xd7 ? ch + 32 : ch; }
static int wcmp(const uint16_t* a, const uint16_t* b, size_t n, int ic) {
    for (size_t i = 0; i < n; i++) {
        uint16_t x = ic ? wlow(a[i]) : a[i], y = ic ? wlow(b[i]) : b[i];
        if (x != y) return x < y ? -1 : 1;
        if (!x) return 0;
    }
    return 0;
}
static void h_StrCmpIW(y0_ctx* c) { RET(c, (uint32_t)wcmp((const uint16_t*)c->rcx, (const uint16_t*)c->rdx, (size_t)-1, 1)); }
static void h_StrCmpW(y0_ctx* c) { RET(c, (uint32_t)wcmp((const uint16_t*)c->rcx, (const uint16_t*)c->rdx, (size_t)-1, 0)); }
static void h_StrCmpNIW(y0_ctx* c) { RET(c, (uint32_t)wcmp((const uint16_t*)c->rcx, (const uint16_t*)c->rdx, (size_t)(int32_t)c->r8, 1)); }
static void h_StrCmpNW(y0_ctx* c) { RET(c, (uint32_t)wcmp((const uint16_t*)c->rcx, (const uint16_t*)c->rdx, (size_t)(int32_t)c->r8, 0)); }
static void str_str(y0_ctx* c, int ic) {
    const uint16_t *h = (const uint16_t*)c->rcx, *n = (const uint16_t*)c->rdx;
    if (!h || !n) { RET(c, 0); return; }
    size_t nl = k32_wlen(n);
    for (; *h; h++) if (!wcmp(h, n, nl, ic)) { RET(c, h); return; }
    RET(c, nl ? 0 : (uint64_t)h);
}
static void h_StrStrIW(y0_ctx* c) { str_str(c, 1); }
static void h_StrStrW(y0_ctx* c) { str_str(c, 0); }
static void h_StrChrW(y0_ctx* c) { const uint16_t* s = (const uint16_t*)c->rcx; for (; s && *s; s++) if (*s == (uint16_t)c->rdx) { RET(c, s); return; } RET(c, 0); }
static void h_StrRChrW(y0_ctx* c) {
    const uint16_t *s = (const uint16_t*)c->rcx, *e = (const uint16_t*)c->rdx, *r = NULL;
    for (; s && *s && (!e || s < e); s++) if (*s == (uint16_t)c->r8) r = s;
    RET(c, r);
}
static void h_StrToIntW(y0_ctx* c) {
    const uint16_t* s = (const uint16_t*)c->rcx;
    int neg = 0;
    int32_t v = 0;
    if (s && *s == '-') { neg = 1; s++; }
    while (s && *s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    RET(c, (uint32_t)(neg ? -v : v));
}
static void h_StrDupW(y0_ctx* c) {
    const uint16_t* s = (const uint16_t*)c->rcx;
    if (!s) { RET(c, 0); return; }
    size_t n = k32_wlen(s) + 1;
    uint16_t* d = k32_alloc(0, n * 2, 0);
    memcpy(d, s, n * 2);
    RET(c, d);
}

#define E(d, n) { #d, #n, h_##n },
const y0_export y0_ole_exports[] = {
    E(ole32, CoInitializeEx) E(ole32, CoInitialize) E(ole32, OleInitialize) E(ole32, CoUninitialize) E(ole32, OleUninitialize)
    E(ole32, CoSetProxyBlanket) E(ole32, CoInitializeSecurity) E(ole32, CoTaskMemAlloc) E(ole32, CoTaskMemRealloc) E(ole32, CoTaskMemFree)
    E(ole32, CoCreateInstance) E(ole32, CoGetClassObject) E(ole32, CoWaitForMultipleHandles) E(ole32, CoCreateGuid) E(rpcrt4, UuidCreate)
    E(ole32, StringFromGUID2) E(ole32, StringFromCLSID) E(ole32, StringFromIID) E(ole32, CLSIDFromString) E(ole32, IIDFromString)
    E(ole32, IsEqualGUID) E(ole32, PropVariantClear) E(oleaut32, SysAllocString) E(oleaut32, SysAllocStringLen) E(oleaut32, SysAllocStringByteLen)
    E(oleaut32, SysFreeString) E(oleaut32, SysStringLen) E(oleaut32, SysStringByteLen) E(oleaut32, SysReAllocString)
    E(oleaut32, SysReAllocStringLen) E(oleaut32, VariantInit) E(oleaut32, VariantClear) E(oleaut32, VariantCopy)
    E(shell32, SHGetFolderPathW) E(shell32, SHGetFolderPathA) E(shell32, SHGetSpecialFolderPathW) E(shell32, SHGetSpecialFolderPathA)
    E(shell32, SHGetKnownFolderPath) E(shell32, SHCreateDirectoryExW) E(shell32, SHCreateDirectoryExA) E(shell32, SHCreateDirectory)
    E(shell32, ShellExecuteW) E(shell32, ShellExecuteA) E(shell32, ShellExecuteExW) E(shell32, CommandLineToArgvW)
    E(shlwapi, PathFindFileNameW) E(shlwapi, PathFindFileNameA) E(shlwapi, PathFindExtensionW) E(shlwapi, PathFindExtensionA)
    E(shlwapi, PathCanonicalizeW) E(shlwapi, PathCanonicalizeA) E(shlwapi, PathCombineW) E(shlwapi, PathCombineA) E(shlwapi, PathAppendW)
    E(shlwapi, PathAppendA) E(shlwapi, PathRemoveFileSpecW) E(shlwapi, PathRemoveFileSpecA) E(shlwapi, PathIsRelativeW)
    E(shlwapi, PathIsRelativeA) E(shlwapi, PathIsRootW) E(shlwapi, PathIsRootA) E(shlwapi, PathAddBackslashW) E(shlwapi, PathAddBackslashA)
    E(shlwapi, PathRemoveBackslashW) E(shlwapi, PathRemoveBackslashA) E(shlwapi, PathStripPathW) E(shlwapi, PathStripPathA)
    E(shlwapi, PathRemoveExtensionW) E(shlwapi, PathRemoveExtensionA) E(shlwapi, PathRenameExtensionW) E(shlwapi, PathRenameExtensionA)
    E(shlwapi, PathFileExistsW) E(shlwapi, PathFileExistsA) E(shlwapi, PathIsDirectoryW) E(shlwapi, PathIsDirectoryA) E(shlwapi, StrCmpIW)
    E(shlwapi, StrCmpW) E(shlwapi, StrCmpNIW) E(shlwapi, StrCmpNW) E(shlwapi, StrStrIW) E(shlwapi, StrStrW) E(shlwapi, StrChrW)
    E(shlwapi, StrRChrW) E(shlwapi, StrToIntW) E(shlwapi, StrDupW)
    { "oleaut32", "#2", h_SysAllocString }, { "oleaut32", "#4", h_SysAllocStringLen }, { "oleaut32", "#6", h_SysFreeString },
    { "oleaut32", "#7", h_SysStringLen }, { "oleaut32", "#8", h_VariantInit }, { "oleaut32", "#9", h_VariantClear },
    { "oleaut32", "#10", h_VariantCopy }, { "oleaut32", "#149", h_SysStringByteLen }, { "oleaut32", "#150", h_SysAllocStringByteLen },
    { "oleaut32", "#3", h_SysReAllocString }, { "oleaut32", "#5", h_SysReAllocStringLen },
};
const size_t y0_ole_nexports = sizeof y0_ole_exports / sizeof y0_ole_exports[0];
