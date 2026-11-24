#include "k32.h"
#include <IOKit/pwr_mgt/IOPMLib.h>
#include <sys/resource.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <mach/mach.h>
#include <mach/mach_time.h>

char y0_game_name[64] = "Yakuza0";
static char user_root[1024];
const char* k32_user_root(void) { return user_root; }
static char cmdline_a[2048];
static uint16_t cmdline_w[2048];
static char exe_path[1024];

static char** envv;
static int envn;
static pthread_mutex_t env_m = PTHREAD_MUTEX_INITIALIZER;

static int env_find(const char* name) {
    size_t l = strlen(name);
    for (int i = 0; i < envn; i++) if (!strncasecmp(envv[i], name, l) && envv[i][l] == '=') return i;
    return -1;
}
static void env_set(const char* name, const char* val) {
    pthread_mutex_lock(&env_m);
    int i = env_find(name);
    if (!val) {
        if (i >= 0) { free(envv[i]); envv[i] = envv[--envn]; }
        pthread_mutex_unlock(&env_m);
        return;
    }
    size_t n = strlen(name) + strlen(val) + 2;
    char* s = malloc(n);
    snprintf(s, n, "%s=%s", name, val);
    if (i >= 0) { free(envv[i]); envv[i] = s; }
    else { envv = realloc(envv, sizeof *envv * (size_t)(envn + 1)); envv[envn++] = s; }
    pthread_mutex_unlock(&env_m);
}
static int env_get(const char* name, char* out, size_t cap) {
    pthread_mutex_lock(&env_m);
    int i = env_find(name);
    if (i < 0) { pthread_mutex_unlock(&env_m); return -1; }
    snprintf(out, cap, "%s", strchr(envv[i], '=') + 1);
    pthread_mutex_unlock(&env_m);
    return (int)strlen(out);
}
static int env_cmp(const void* a, const void* b) { return strcasecmp(*(char* const*)a, *(char* const*)b); }
static void env_init(void) {
    char n[16];
    snprintf(n, sizeof n, "%ld", sysconf(_SC_NPROCESSORS_ONLN));
    const char* defs[][2] = {
        { "ALLUSERSPROFILE", "C:\\ProgramData" }, { "APPDATA", "C:\\Users\\Player\\AppData\\Roaming" },
        { "CommonProgramFiles", "C:\\Program Files\\Common Files" }, { "CommonProgramFiles(x86)", "C:\\Program Files (x86)\\Common Files" },
        { "COMPUTERNAME", "DESKTOP-Y0" }, { "ComSpec", "C:\\Windows\\system32\\cmd.exe" }, { "HOMEDRIVE", "C:" },
        { "HOMEPATH", "\\Users\\Player" }, { "LOCALAPPDATA", "C:\\Users\\Player\\AppData\\Local" }, { "NUMBER_OF_PROCESSORS", n },
        { "OS", "Windows_NT" }, { "Path", "C:\\Windows\\system32;C:\\Windows;C:\\Windows\\System32\\Wbem" },
        { "PATHEXT", ".COM;.EXE;.BAT;.CMD;.VBS;.VBE;.JS;.JSE;.WSF;.WSH;.MSC" }, { "PROCESSOR_ARCHITECTURE", "AMD64" },
        { "PROCESSOR_IDENTIFIER", "Intel64 Family 6 Model 60 Stepping 3, GenuineIntel" }, { "PROCESSOR_LEVEL", "6" },
        { "PROCESSOR_REVISION", "3c03" }, { "ProgramData", "C:\\ProgramData" }, { "ProgramFiles", "C:\\Program Files" },
        { "ProgramFiles(x86)", "C:\\Program Files (x86)" }, { "ProgramW6432", "C:\\Program Files" }, { "PUBLIC", "C:\\Users\\Public" },
        { "SystemDrive", "C:" }, { "SystemRoot", "C:\\Windows" }, { "TEMP", "C:\\Users\\Player\\AppData\\Local\\Temp" },
        { "TMP", "C:\\Users\\Player\\AppData\\Local\\Temp" }, { "USERDOMAIN", "DESKTOP-Y0" }, { "USERNAME", "Player" },
        { "USERPROFILE", "C:\\Users\\Player" }, { "windir", "C:\\Windows" },
    };
    for (size_t i = 0; i < sizeof defs / sizeof *defs; i++) env_set(defs[i][0], defs[i][1]);
    const char* pass[] = { "SteamAppId", "SteamGameId", "SteamOverlayGameId" };
    for (size_t i = 0; i < 3; i++) if (getenv(pass[i])) env_set(pass[i], getenv(pass[i]));
    extern char** environ;
    for (char** e = environ; *e; e++) {
        if (strncmp(*e, "Y0_ENV_", 7)) continue;
        const char* eq = strchr(*e, '=');
        if (!eq || eq == *e + 7) continue;
        char k[256];
        snprintf(k, sizeof k, "%.*s", (int)(eq - *e - 7), *e + 7);
        env_set(k, eq + 1);
    }
    qsort(envv, (size_t)envn, sizeof *envv, env_cmp);
}

static uint32_t ret_str_a(const char* s, char* out, uint32_t cap) {
    size_t n = strlen(s);
    if (n + 1 > cap) return (uint32_t)n + 1;
    memcpy(out, s, n + 1);
    return (uint32_t)n;
}
static uint32_t ret_str_w(const char* s, uint16_t* out, uint32_t cap) {
    uint16_t w[4096];
    size_t n = k32_u2w(s, w, 4096);
    if (n + 1 > cap) return (uint32_t)n + 1;
    memcpy(out, w, (n + 1) * 2);
    return (uint32_t)n;
}

static void h_GetEnvironmentVariableA(y0_ctx* c) {
    char v[4096];
    if (env_get((const char*)c->rcx, v, sizeof v) < 0) { SETERR(203); RET(c, 0); return; }
    RET(c, ret_str_a(v, (char*)c->rdx, (uint32_t)c->r8));
}
static void h_GetEnvironmentVariableW(y0_ctx* c) {
    W2U(c->rcx, n);
    char v[4096];
    if (env_get(n, v, sizeof v) < 0) { SETERR(203); RET(c, 0); return; }
    RET(c, ret_str_w(v, (uint16_t*)c->rdx, (uint32_t)c->r8));
}
static void h_SetEnvironmentVariableA(y0_ctx* c) { env_set((const char*)c->rcx, (const char*)c->rdx); RET(c, 1); }
static void h_SetEnvironmentVariableW(y0_ctx* c) {
    W2U(c->rcx, n);
    if (!c->rdx) { env_set(n, NULL); RET(c, 1); return; }
    char v[4096];
    k32_w2u((const uint16_t*)c->rdx, v, sizeof v);
    env_set(n, v);
    RET(c, 1);
}
void k32_expand_env(const char* in, char* out, size_t cap);
int k32_getenv(const char* name, char* out, size_t cap) { return env_get(name, out, cap); }
void k32_setenv(const char* name, const char* val) { env_set(name, val); }
char* k32_env_strings(void) {
    pthread_mutex_lock(&env_m);
    size_t total = 1;
    for (int i = 0; i < envn; i++) total += strlen(envv[i]) + 1;
    char* b = malloc(total);
    size_t o = 0;
    for (int i = 0; i < envn; i++) { size_t l = strlen(envv[i]) + 1; memcpy(b + o, envv[i], l); o += l; }
    b[o] = 0;
    pthread_mutex_unlock(&env_m);
    return b;
}
const char* k32_cmdline(void) { return cmdline_a; }
void k32_expand_env(const char* in, char* out, size_t cap) {
    size_t o = 0;
    for (const char* p = in; *p && o + 1 < cap;) {
        if (*p == '%') {
            const char* e = strchr(p + 1, '%');
            if (e && e > p + 1) {
                char name[256], v[4096];
                snprintf(name, sizeof name, "%.*s", (int)(e - p - 1), p + 1);
                if (env_get(name, v, sizeof v) >= 0) {
                    size_t l = strlen(v);
                    if (o + l >= cap) l = cap - o - 1;
                    memcpy(out + o, v, l);
                    o += l;
                    p = e + 1;
                    continue;
                }
                size_t l = (size_t)(e - p);
                if (o + l >= cap) l = cap - o - 1;
                memcpy(out + o, p, l);
                o += l;
                p = e;
                continue;
            }
        }
        out[o++] = *p++;
    }
    out[o] = 0;
}
static void h_ExpandEnvironmentStringsA(y0_ctx* c) {
    char out[8192];
    k32_expand_env((const char*)c->rcx, out, sizeof out);
    size_t n = strlen(out) + 1;
    if (n <= (uint32_t)c->r8) memcpy((char*)c->rdx, out, n);
    RET(c, n);
}
static void h_ExpandEnvironmentStringsW(y0_ctx* c) {
    char in[8192], out[8192];
    k32_w2u((const uint16_t*)c->rcx, in, sizeof in);
    k32_expand_env(in, out, sizeof out);
    uint16_t w[8192];
    size_t n = k32_u2w(out, w, 8192) + 1;
    if (n <= (uint32_t)c->r8) memcpy((void*)c->rdx, w, n * 2);
    RET(c, n);
}
static void* env_block(int wide) {
    pthread_mutex_lock(&env_m);
    size_t total = 2;
    for (int i = 0; i < envn; i++) total += strlen(envv[i]) + 1;
    uint8_t* b = k32_alloc(0x100000, total * (wide ? 2 : 1) + 4, 1);
    size_t o = 0;
    for (int i = 0; i < envn; i++) {
        if (wide) o += k32_u2w(envv[i], (uint16_t*)b + o, total - o) + 1;
        else { size_t l = strlen(envv[i]) + 1; memcpy(b + o, envv[i], l); o += l; }
    }
    pthread_mutex_unlock(&env_m);
    return b;
}
static void h_GetEnvironmentStrings(y0_ctx* c) { RET(c, env_block(0)); }
static void h_GetEnvironmentStringsA(y0_ctx* c) { RET(c, env_block(0)); }
static void h_GetEnvironmentStringsW(y0_ctx* c) { RET(c, env_block(1)); }
static void h_FreeEnvironmentStringsA(y0_ctx* c) { k32_free((void*)c->rcx); RET(c, 1); }
static void h_FreeEnvironmentStringsW(y0_ctx* c) { k32_free((void*)c->rcx); RET(c, 1); }

static void h_GetCommandLineA(y0_ctx* c) { RET(c, cmdline_a); }
static void h_GetCommandLineW(y0_ctx* c) { RET(c, cmdline_w); }
static void h_GetStartupInfoW(y0_ctx* c) {
    memset((void*)c->rcx, 0, 104);
    *(uint32_t*)c->rcx = 104;
    *(uint64_t*)(c->rcx + 80) = (uint64_t)-10;
    *(uint64_t*)(c->rcx + 88) = (uint64_t)-11;
    *(uint64_t*)(c->rcx + 96) = (uint64_t)-12;
}
static void h_GetStartupInfoA(y0_ctx* c) { h_GetStartupInfoW(c); }

static void h_GetSystemInfo(y0_ctx* c) {
    uint8_t* si = (uint8_t*)c->rcx;
    memset(si, 0, 48);
    uint32_t ncpu = (uint32_t)sysconf(_SC_NPROCESSORS_ONLN);
    *(uint16_t*)si = 9;
    *(uint32_t*)(si + 4) = 4096;
    *(uint64_t*)(si + 8) = 0x10000;
    *(uint64_t*)(si + 16) = 0x7ffffffeffffull;
    *(uint64_t*)(si + 24) = (1ull << ncpu) - 1;
    *(uint32_t*)(si + 32) = ncpu;
    *(uint32_t*)(si + 36) = 8664;
    *(uint32_t*)(si + 40) = 65536;
    *(uint16_t*)(si + 44) = 6;
    *(uint16_t*)(si + 46) = 0x3c03;
}
static void h_GetNativeSystemInfo(y0_ctx* c) { h_GetSystemInfo(c); }
static void h_IsProcessorFeaturePresent(y0_ctx* c) {
    uint32_t f = (uint32_t)c->rcx;
    static const uint8_t yes[] = { 2, 3, 6, 7, 8, 9, 10, 12, 13, 17, 18, 20, 23, 28, 36, 37, 38, 39, 40 };
    int r = 0;
    for (size_t i = 0; i < sizeof yes; i++) if (yes[i] == f) r = 1;
    RET(c, r);
}
static uint64_t cpu_mask(void) { return (1ull << sysconf(_SC_NPROCESSORS_ONLN)) - 1; }
static void h_GetProcessAffinityMask(y0_ctx* c) {
    if (c->rdx) *(uint64_t*)c->rdx = cpu_mask();
    if (c->r8) *(uint64_t*)c->r8 = cpu_mask();
    RET(c, 1);
}
static void h_SetProcessAffinityMask(y0_ctx* c) { RET(c, 1); }
static void h_GetActiveProcessorCount(y0_ctx* c) { RET(c, (uint32_t)sysconf(_SC_NPROCESSORS_ONLN)); }
static void h_GetMaximumProcessorCount(y0_ctx* c) { RET(c, (uint32_t)sysconf(_SC_NPROCESSORS_ONLN)); }
static void h_GetActiveProcessorGroupCount(y0_ctx* c) { RET(c, 1); }
static void h_GetMaximumProcessorGroupCount(y0_ctx* c) { RET(c, 1); }
static void h_GetNumaHighestNodeNumber(y0_ctx* c) { *(uint32_t*)c->rcx = 0; RET(c, 1); }
static void h_GetNumaNodeProcessorMask(y0_ctx* c) { *(uint64_t*)c->rdx = cpu_mask(); RET(c, 1); }
static void h_GetCurrentProcessorNumberEx(y0_ctx* c) { memset((void*)c->rcx, 0, 4); }
static int perf_cores(void) { int n = 0; size_t l = sizeof n; if (sysctlbyname("hw.perflevel0.physicalcpu", &n, &l, NULL, 0)) n = (int)sysconf(_SC_NPROCESSORS_ONLN); return n; }
static void h_GetLogicalProcessorInformation(y0_ctx* c) {
    int ncpu = (int)sysconf(_SC_NPROCESSORS_ONLN);
    uint32_t need = (uint32_t)(ncpu + 4) * 32;
    uint32_t* len = (uint32_t*)c->rdx;
    if (!c->rcx || *len < need) { *len = need; SETERR(122); RET(c, 0); return; }
    uint8_t* o = (uint8_t*)c->rcx;
    memset(o, 0, need);
    int k = 0;
    for (int i = 0; i < ncpu; i++, k++) { *(uint64_t*)(o + 32 * k) = 1ull << i; *(uint32_t*)(o + 32 * k + 8) = 0; o[32 * k + 16] = 1; }
    *(uint64_t*)(o + 32 * k) = cpu_mask(); *(uint32_t*)(o + 32 * k + 8) = 3; k++;
    *(uint64_t*)(o + 32 * k) = cpu_mask(); *(uint32_t*)(o + 32 * k + 8) = 1; k++;
    *(uint64_t*)(o + 32 * k) = cpu_mask(); *(uint32_t*)(o + 32 * k + 8) = 2; o[32 * k + 16] = 2; o[32 * k + 17] = 8; *(uint16_t*)(o + 32 * k + 18) = 64; *(uint32_t*)(o + 32 * k + 20) = 4 << 20; k++;
    *(uint64_t*)(o + 32 * k) = cpu_mask(); *(uint32_t*)(o + 32 * k + 8) = 2; o[32 * k + 16] = 1; o[32 * k + 17] = 8; *(uint16_t*)(o + 32 * k + 18) = 64; *(uint32_t*)(o + 32 * k + 20) = 128 << 10; k++;
    *len = (uint32_t)k * 32;
    (void)perf_cores;
    RET(c, 1);
}
static void h_GetLogicalProcessorInformationEx(y0_ctx* c) {
    uint32_t rel = (uint32_t)c->rcx;
    int ncpu = (int)sysconf(_SC_NPROCESSORS_ONLN);
    uint32_t* len = (uint32_t*)c->r8;
    uint32_t core_sz = 48, pkg_sz = 48, grp_sz = 80;
    uint32_t need = 0;
    if (rel == 0 || rel == 0xffff) need += core_sz * (uint32_t)ncpu;
    if (rel == 3 || rel == 0xffff) need += pkg_sz;
    if (rel == 4 || rel == 0xffff) need += grp_sz;
    if (rel == 1 || rel == 0xffff) need += 80;
    if (!need) { *len = 0; RET(c, 1); return; }
    if (!c->rdx || *len < need) { *len = need; SETERR(122); RET(c, 0); return; }
    uint8_t* o = (uint8_t*)c->rdx;
    memset(o, 0, need);
    uint32_t off = 0;
    if (rel == 0 || rel == 0xffff)
        for (int i = 0; i < ncpu; i++, off += core_sz) {
            *(uint32_t*)(o + off) = 0; *(uint32_t*)(o + off + 4) = core_sz;
            o[off + 8] = 0; o[off + 9] = 0;
            *(uint16_t*)(o + off + 30) = 1;
            *(uint64_t*)(o + off + 32) = 1ull << i;
        }
    if (rel == 3 || rel == 0xffff) { *(uint32_t*)(o + off) = 3; *(uint32_t*)(o + off + 4) = pkg_sz; *(uint16_t*)(o + off + 30) = 1; *(uint64_t*)(o + off + 32) = cpu_mask(); off += pkg_sz; }
    if (rel == 1 || rel == 0xffff) { *(uint32_t*)(o + off) = 1; *(uint32_t*)(o + off + 4) = 80; *(uint64_t*)(o + off + 32) = cpu_mask(); off += 80; }
    if (rel == 4 || rel == 0xffff) {
        *(uint32_t*)(o + off) = 4; *(uint32_t*)(o + off + 4) = grp_sz;
        *(uint16_t*)(o + off + 8) = 1; *(uint16_t*)(o + off + 10) = 1;
        o[off + 32] = (uint8_t)ncpu; o[off + 33] = (uint8_t)ncpu; *(uint64_t*)(o + off + 72) = cpu_mask();
        off += grp_sz;
    }
    *len = off;
    RET(c, 1);
}

static const uint32_t* os_version(void) {
    static const uint32_t win10[3] = { 10, 0, 19045 }, win8[3] = { 6, 2, 9200 };
    static int known = -1;
    if (known < 0) {
        static const char guid[] = "8e0f7a12-bfb3-4fe8-b9a5-48fd50a15a9a";
        known = y0_main.base && memmem(y0_main.base, y0_main.size, guid, sizeof guid - 1) != NULL;
    }
    return known ? win10 : win8;
}
static void fill_version(uint8_t* v, int wide) {
    const uint32_t* ov = os_version();
    *(uint32_t*)(v + 4) = ov[0];
    *(uint32_t*)(v + 8) = ov[1];
    *(uint32_t*)(v + 12) = ov[2];
    *(uint32_t*)(v + 16) = 2;
    memset(v + 20, 0, wide ? 256 : 128);
    uint32_t sz = *(uint32_t*)v;
    if ((wide && sz >= 284) || (!wide && sz >= 156)) {
        uint8_t* e = v + 20 + (wide ? 256 : 128);
        *(uint16_t*)e = 0; *(uint16_t*)(e + 2) = 0; *(uint16_t*)(e + 4) = 0x100; e[6] = 1; e[7] = 0;
    }
}
static void h_GetVersionExA(y0_ctx* c) { fill_version((uint8_t*)c->rcx, 0); RET(c, 1); }
static void h_GetVersionExW(y0_ctx* c) { fill_version((uint8_t*)c->rcx, 1); RET(c, 1); }
static void h_GetVersion(y0_ctx* c) { const uint32_t* ov = os_version(); RET(c, ov[0] | ov[1] << 8 | ov[2] << 16); }
static void h_RtlGetVersion(y0_ctx* c) {
    uint8_t* v = (uint8_t*)c->rcx;
    fill_version(v, 1);
    *(uint32_t*)(v + 4) = 10;
    *(uint32_t*)(v + 8) = 0;
    *(uint32_t*)(v + 12) = 19045;
    RET(c, 0);
}
static void h_RtlGetNtVersionNumbers(y0_ctx* c) {
    if (c->rcx) *(uint32_t*)c->rcx = 10;
    if (c->rdx) *(uint32_t*)c->rdx = 0;
    if (c->r8) *(uint32_t*)c->r8 = 19045 | 0xf0000000u;
}
static void h_VerSetConditionMask(y0_ctx* c) {
    uint64_t mask = c->rcx;
    uint32_t type = (uint32_t)c->rdx;
    uint8_t cond = (uint8_t)c->r8;
    for (int i = 0; i < 8; i++) if (type & (1u << i)) { mask &= ~(7ull << (i * 3)); mask |= (uint64_t)(cond & 7) << (i * 3); }
    RET(c, mask);
}
static int ver_cmp(uint32_t have, uint32_t want, int cond) {
    switch (cond) {
    case 1: return have == want;
    case 2: return have > want;
    case 3: return have >= want;
    case 4: return have < want;
    case 5: return have <= want;
    }
    return 1;
}
static int verify_version(const y0_ctx* c, const uint32_t* have) {
    const uint8_t* v = (const uint8_t*)c->rcx;
    uint32_t type = (uint32_t)c->rdx;
    uint64_t mask = c->r8;
    uint32_t want[3] = { *(const uint32_t*)(v + 4), *(const uint32_t*)(v + 8), *(const uint32_t*)(v + 12) };
    if ((type & 3) == 3) {
        int cm = (int)((mask >> 3) & 7), cmaj = (int)(mask & 7);
        if (have[0] != want[0]) { if (!ver_cmp(have[0], want[0], cmaj)) return 0; }
        else if (!ver_cmp(have[1], want[1], cm)) return 0;
        if (type & 4 && have[0] == want[0] && have[1] == want[1] && !ver_cmp(have[2], want[2], (int)((mask >> 6) & 7))) return 0;
        return 1;
    }
    for (int i = 0; i < 3; i++)
        if ((type & (1u << i)) && !ver_cmp(have[i], want[i], (int)((mask >> (i * 3)) & 7))) return 0;
    return 1;
}
static void h_VerifyVersionInfoW(y0_ctx* c) {
    if (!verify_version(c, os_version())) { SETERR(1150); RET(c, 0); return; }
    RET(c, 1);
}
static void h_RtlVerifyVersionInfo(y0_ctx* c) {
    static const uint32_t have[3] = { 10, 0, 19045 };
    RET(c, verify_version(c, have) ? 0 : 0xC0000059u);
}
static void h_VerifyVersionInfoA(y0_ctx* c) { h_VerifyVersionInfoW(c); }
static void h_GetProductInfo(y0_ctx* c) { *(uint32_t*)ARG(c, 4) = 0x30; RET(c, 1); }

static void h_GetSystemDirectoryA(y0_ctx* c) { RET(c, ret_str_a("C:\\Windows\\system32", (char*)c->rcx, (uint32_t)c->rdx)); }
static void h_GetSystemDirectoryW(y0_ctx* c) { RET(c, ret_str_w("C:\\Windows\\system32", (uint16_t*)c->rcx, (uint32_t)c->rdx)); }
static void h_GetWindowsDirectoryA(y0_ctx* c) { RET(c, ret_str_a("C:\\Windows", (char*)c->rcx, (uint32_t)c->rdx)); }
static void h_GetWindowsDirectoryW(y0_ctx* c) { RET(c, ret_str_w("C:\\Windows", (uint16_t*)c->rcx, (uint32_t)c->rdx)); }
static void h_GetSystemWindowsDirectoryA(y0_ctx* c) { h_GetWindowsDirectoryA(c); }
static void h_GetSystemWindowsDirectoryW(y0_ctx* c) { h_GetWindowsDirectoryW(c); }
static void h_GetSystemWow64DirectoryA(y0_ctx* c) { RET(c, ret_str_a("C:\\Windows\\SysWOW64", (char*)c->rcx, (uint32_t)c->rdx)); }
static void h_GetSystemWow64DirectoryW(y0_ctx* c) { RET(c, ret_str_w("C:\\Windows\\SysWOW64", (uint16_t*)c->rcx, (uint32_t)c->rdx)); }
static void computer_name(y0_ctx* c, int wide) {
    const char* n = "DESKTOP-Y0";
    uint32_t* len = (uint32_t*)c->rdx;
    uint32_t l = (uint32_t)strlen(n);
    if (*len < l + 1) { *len = l + 1; SETERR(111); RET(c, 0); return; }
    if (wide) k32_u2w(n, (uint16_t*)c->rcx, l + 1); else memcpy((void*)c->rcx, n, l + 1);
    *len = l;
    RET(c, 1);
}
static void h_GetComputerNameA(y0_ctx* c) { computer_name(c, 0); }
static void h_GetComputerNameW(y0_ctx* c) { computer_name(c, 1); }
static void h_GetComputerNameExW(y0_ctx* c) { c->rcx = c->rdx; c->rdx = c->r8; computer_name(c, 1); }
static void h_GetComputerNameExA(y0_ctx* c) { c->rcx = c->rdx; c->rdx = c->r8; computer_name(c, 0); }

static uint32_t error_mode, thread_error_mode;
static void h_SetErrorMode(y0_ctx* c) { uint32_t o = error_mode; error_mode = (uint32_t)c->rcx; RET(c, o); }
static void h_GetErrorMode(y0_ctx* c) { RET(c, error_mode); }
static void h_SetThreadErrorMode(y0_ctx* c) { if (c->rdx) *(uint32_t*)c->rdx = thread_error_mode; thread_error_mode = (uint32_t)c->rcx; RET(c, 1); }
static void h_GetThreadErrorMode(y0_ctx* c) { RET(c, thread_error_mode); }
static void h_IsDebuggerPresent(y0_ctx* c) { RET(c, 0); }
static void h_CheckRemoteDebuggerPresent(y0_ctx* c) { if (c->rdx) *(uint32_t*)c->rdx = 0; RET(c, 1); }
static void h_OutputDebugStringA(y0_ctx* c) { y0_log("ODS: %s", (const char*)c->rcx); }
static void h_OutputDebugStringW(y0_ctx* c) { W2U(c->rcx, b); y0_log("ODS: %s", b); }
static void h_DebugBreak(y0_ctx* c) {
    void y0_raise_at(y0_ctx* c, uint32_t code, uint64_t addr, int from_thunk);
    y0_raise_at(c, 0x80000003u, *(uint64_t*)c->rsp, 1);
}
static void h_FatalAppExitA(y0_ctx* c) { fprintf(stderr, "[y0] FatalAppExit: %s\n", (const char*)c->rdx); fflush(NULL); _exit(255); }
static void h_FatalAppExitW(y0_ctx* c) { W2U(c->rdx, b); fprintf(stderr, "[y0] FatalAppExit: %s\n", b); fflush(NULL); _exit(255); }
static void h_FatalExit(y0_ctx* c) { fflush(NULL); _exit((int)c->rcx); }

static uint32_t priority_class = 0x20;
static void h_GetPriorityClass(y0_ctx* c) { RET(c, priority_class); }
static void h_SetPriorityClass(y0_ctx* c) {
    uint32_t pc = (uint32_t)c->rdx;
    int nice;
    switch (pc) {
    case 0x40: nice = 10; break;
    case 0x4000: nice = 5; break;
    case 0x20: nice = 0; break;
    case 0x8000: nice = -5; break;
    case 0x80: nice = -10; break;
    case 0x100: nice = -15; break;
    case 0x100000: case 0x200000:
        if (c->rcx != (uint64_t)-1) { SETERR(87); RET(c, 0); return; }
        setpriority(PRIO_DARWIN_PROCESS, 0, pc == 0x100000 ? PRIO_DARWIN_BG : 0);
        RET(c, 1);
        return;
    default: SETERR(87); RET(c, 0); return;
    }
    if (setpriority(PRIO_PROCESS, 0, nice) && nice < 0) setpriority(PRIO_PROCESS, 0, 0);
    priority_class = pc;
    RET(c, 1);
}
static void h_GetProcessPriorityBoost(y0_ctx* c) { *(uint32_t*)c->rdx = 0; RET(c, 1); }
static void h_SetProcessPriorityBoost(y0_ctx* c) { RET(c, 1); }
static void h_IsWow64Process(y0_ctx* c) { *(uint32_t*)c->rdx = 0; RET(c, 1); }
static void h_IsWow64Process2(y0_ctx* c) { *(uint16_t*)c->rdx = 0; if (c->r8) *(uint16_t*)c->r8 = 0x8664; RET(c, 1); }
static void h_GetProcessVersion(y0_ctx* c) { RET(c, 0x60002); }
static void h_GetProcessWorkingSetSize(y0_ctx* c) { *(uint64_t*)c->rdx = 200 << 10; *(uint64_t*)c->r8 = 1380 << 10; RET(c, 1); }
static void h_SetProcessWorkingSetSize(y0_ctx* c) { RET(c, 1); }
static void h_SetProcessWorkingSetSizeEx(y0_ctx* c) { RET(c, 1); }
static void h_GetProcessHandleCount(y0_ctx* c) { *(uint32_t*)c->rdx = 64; RET(c, 1); }
static uint64_t tv_100ns(struct timeval t) { return (uint64_t)t.tv_sec * 10000000ull + (uint64_t)t.tv_usec * 10; }
static uint64_t start_ft;
static void h_GetProcessTimes(y0_ctx* c) {
    struct rusage ru;
    getrusage(RUSAGE_SELF, &ru);
    *(uint64_t*)c->rdx = start_ft;
    *(uint64_t*)c->r8 = 0;
    *(uint64_t*)c->r9 = tv_100ns(ru.ru_stime);
    *(uint64_t*)ARG(c, 4) = tv_100ns(ru.ru_utime);
    RET(c, 1);
}
static void h_GetThreadTimes(y0_ctx* c) {
    thread_basic_info_data_t ti;
    mach_msg_type_number_t n = THREAD_BASIC_INFO_COUNT;
    mach_port_t th = mach_thread_self();
    thread_info(th, THREAD_BASIC_INFO, (thread_info_t)&ti, &n);
    mach_port_deallocate(mach_task_self(), th);
    *(uint64_t*)c->rdx = start_ft;
    *(uint64_t*)c->r8 = 0;
    *(uint64_t*)c->r9 = (uint64_t)ti.system_time.seconds * 10000000ull + (uint64_t)ti.system_time.microseconds * 10;
    *(uint64_t*)ARG(c, 4) = (uint64_t)ti.user_time.seconds * 10000000ull + (uint64_t)ti.user_time.microseconds * 10;
    RET(c, 1);
}
static void h_QueryThreadCycleTime(y0_ctx* c) { *(uint64_t*)c->rdx = clock_gettime_nsec_np(CLOCK_THREAD_CPUTIME_ID) * 3; RET(c, 1); }
static void h_QueryProcessCycleTime(y0_ctx* c) { *(uint64_t*)c->rdx = clock_gettime_nsec_np(CLOCK_PROCESS_CPUTIME_ID) * 3; RET(c, 1); }
static void h_GetExitCodeProcess(y0_ctx* c) { *(uint32_t*)c->rdx = 259; RET(c, 1); }
static void h_OpenProcess(y0_ctx* c) {
    if ((uint32_t)c->r8 == (uint32_t)getpid()) { RET(c, (uint64_t)-1); return; }
    SETERR(87);
    RET(c, 0);
}
static void h_CreateProcessA(y0_ctx* c) { y0_log("CreateProcessA %s", c->rcx ? (const char*)c->rcx : (const char*)c->rdx); SETERR(2); RET(c, 0); }
static void h_CreateProcessW(y0_ctx* c) { SETERR(2); RET(c, 0); }
static void h_TerminateProcess(y0_ctx* c) {
    if (c->rcx != (uint64_t)-1) { SETERR(5); RET(c, 0); return; }
    fflush(NULL);
    _exit((int)c->rdx);
}
void y0_dll_process_detach(void);
static void h_ExitProcess(y0_ctx* c) { y0_dll_process_detach(); fflush(NULL); _exit((int)c->rcx); }
static void h_QueryFullProcessImageNameW(y0_ctx* c) {
    uint32_t* len = (uint32_t*)c->r9;
    uint32_t r = ret_str_w(exe_path, (uint16_t*)c->r8, *len);
    if (r >= *len) { SETERR(122); RET(c, 0); return; }
    *len = r;
    RET(c, 1);
}
static void h_QueryFullProcessImageNameA(y0_ctx* c) {
    uint32_t* len = (uint32_t*)c->r9;
    uint32_t r = ret_str_a(exe_path, (char*)c->r8, *len);
    if (r >= *len) { SETERR(122); RET(c, 0); return; }
    *len = r;
    RET(c, 1);
}
static void h_GetSystemPowerStatus(y0_ctx* c) {
    uint8_t* s = (uint8_t*)c->rcx;
    memset(s, 0, 12);
    s[0] = 1; s[1] = 128; s[2] = 255;
    *(uint32_t*)(s + 4) = 0xffffffffu;
    *(uint32_t*)(s + 8) = 0xffffffffu;
    RET(c, 1);
}
static uint32_t exec_state = 0x80000000u;
static IOPMAssertionID pm_sys, pm_disp;
static void h_SetThreadExecutionState(y0_ctx* c) {
    uint32_t f = (uint32_t)c->rcx;
    if (f & ~(0x80000000u | 0x1 | 0x2 | 0x4 | 0x40)) { RET(c, 0); return; }
    uint32_t prev = exec_state;
    uint32_t want = f & 0x43;
    if (!(f & 0x80000000u)) {
        IOPMAssertionID id = 0;
        if (want) IOPMAssertionDeclareUserActivity(CFSTR("Windows game activity"), kIOPMUserActiveLocal, &id);
        RET(c, prev);
        return;
    }
    if (pm_sys) { IOPMAssertionRelease(pm_sys); pm_sys = 0; }
    if (pm_disp) { IOPMAssertionRelease(pm_disp); pm_disp = 0; }
    if (want & 2) IOPMAssertionCreateWithName(kIOPMAssertionTypePreventUserIdleDisplaySleep, kIOPMAssertionLevelOn, CFSTR("Windows game requested display on"), &pm_disp);
    if (want & 0x41) IOPMAssertionCreateWithName(kIOPMAssertionTypePreventUserIdleSystemSleep, kIOPMAssertionLevelOn, CFSTR("Windows game requested system on"), &pm_sys);
    exec_state = 0x80000000u | want;
    RET(c, prev);
}
static void h_GetFirmwareType(y0_ctx* c) { *(uint32_t*)c->rcx = 2; RET(c, 1); }
static void h_GetSystemFirmwareTable(y0_ctx* c) { RET(c, 0); }
static void h_Beep(y0_ctx* c) { RET(c, 1); }
static void h_EncodePointer(y0_ctx* c) { RET(c, c->rcx); }
static void h_DecodePointer(y0_ctx* c) { RET(c, c->rcx); }
static void h_EncodeSystemPointer(y0_ctx* c) { RET(c, c->rcx); }
static void h_DecodeSystemPointer(y0_ctx* c) { RET(c, c->rcx); }
static void h_RtlEncodePointer(y0_ctx* c) { RET(c, c->rcx); }
static void h_RtlDecodePointer(y0_ctx* c) { RET(c, c->rcx); }
static void h_GetSystemDEPPolicy(y0_ctx* c) { RET(c, 3); }
static void h_SetProcessDEPPolicy(y0_ctx* c) { RET(c, 1); }
static void h_GetProcessDEPPolicy(y0_ctx* c) { *(uint32_t*)c->rdx = 1; *(uint32_t*)c->r8 = 1; RET(c, 1); }
static void h_SetProcessMitigationPolicy(y0_ctx* c) { RET(c, 1); }
static void h_GetProcessMitigationPolicy(y0_ctx* c) { memset((void*)c->r8, 0, c->r9); RET(c, 1); }
static void h_SetSearchPathMode(y0_ctx* c) { RET(c, 1); }

static uint64_t unhandled_filter;
uint64_t y0_unhandled_filter(void) { return unhandled_filter; }
static void h_SetUnhandledExceptionFilter(y0_ctx* c) { uint64_t o = unhandled_filter; unhandled_filter = c->rcx; RET(c, o); }
static void h_UnhandledExceptionFilter(y0_ctx* c) {
    if (unhandled_filter) { uint64_t a[1] = { c->rcx }; RET(c, (uint32_t)y0_guest_call(c, unhandled_filter, 1, a)); return; }
    RET(c, 0);
}
static struct veh { uint64_t fn; struct veh* next; }* veh_list;
static pthread_mutex_t veh_mu = PTHREAD_MUTEX_INITIALIZER;
static void h_AddVectoredExceptionHandler(y0_ctx* c) {
    struct veh* v = calloc(1, sizeof *v);
    v->fn = c->rdx;
    pthread_mutex_lock(&veh_mu);
    if (c->rcx || !veh_list) { v->next = veh_list; veh_list = v; }
    else { struct veh* t = veh_list; while (t->next) t = t->next; t->next = v; }
    pthread_mutex_unlock(&veh_mu);
    RET(c, (uint64_t)v);
}
static void h_RemoveVectoredExceptionHandler(y0_ctx* c) {
    pthread_mutex_lock(&veh_mu);
    int ok = 0;
    for (struct veh** p = &veh_list; *p; p = &(*p)->next)
        if ((uint64_t)*p == c->rcx) { *p = (*p)->next; ok = 1; break; }
    pthread_mutex_unlock(&veh_mu);
    RET(c, ok);
}
int y0_veh_dispatch(y0_ctx* c, uint8_t* rec, uint8_t* ctx) {
    uint64_t ep[2] = { (uint64_t)rec, (uint64_t)ctx };
    for (struct veh* v = veh_list; v; v = v->next) {
        uint64_t a[1] = { (uint64_t)ep };
        if ((int32_t)y0_guest_call(c, v->fn, 1, a) == -1) return 1;
    }
    return 0;
}
static void h_RaiseException(y0_ctx* c) {
    if ((uint32_t)c->rcx == 0x406D1388u) {
        const uint64_t* info = (const uint64_t*)c->r9;
        if (info && (uint32_t)info[0] == 0x1000 && info[1]) y0_log("thread name: %s", (const char*)info[1]);
        return;
    }
    void y0_raise_exception(y0_ctx* c);
    y0_raise_exception(c);
}

static uint8_t fake_module[0x1000] __attribute__((aligned(4096)));
static uint64_t fake_base(void) {
    if (!fake_module[0]) {
        *(uint32_t*)(fake_module + 0x3c) = 0x80;
        memcpy(fake_module + 0x80, "PE\0\0", 4);
        *(uint16_t*)(fake_module + 0x84) = 0x8664;
        *(uint16_t*)(fake_module + 0x94) = 240;
        *(uint16_t*)(fake_module + 0x98) = 0x20b;
        *(uint32_t*)(fake_module + 0x98 + 56) = sizeof fake_module;
        *(uint32_t*)(fake_module + 0x98 + 60) = 0x400;
        *(uint32_t*)(fake_module + 0x98 + 108) = 16;
        fake_module[1] = 'Z';
        fake_module[0] = 'M';
    }
    return (uint64_t)fake_module;
}
#define MAXFAKE 256
static uint8_t (*fake_mods)[0x1000];
static char fake_names[MAXFAKE][48];
static int nfake;
static pthread_mutex_t fake_lk = PTHREAD_MUTEX_INITIALIZER;
static uint64_t fake_for(const char* stem) {
    if (!strcmp(stem, "kernel32")) return fake_base();
    pthread_mutex_lock(&fake_lk);
    for (int i = 0; i < nfake; i++) if (!strcmp(fake_names[i], stem)) { pthread_mutex_unlock(&fake_lk); return (uint64_t)fake_mods[i]; }
    if (!fake_mods) fake_mods = mmap(NULL, (size_t)MAXFAKE * 0x1000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (nfake >= MAXFAKE) y0_fatal("too many distinct system DLL handles");
    fake_base();
    memcpy(fake_mods[nfake], fake_module, 0x1000);
    snprintf(fake_names[nfake], sizeof fake_names[nfake], "%s", stem);
    uint64_t r = (uint64_t)fake_mods[nfake++];
    pthread_mutex_unlock(&fake_lk);
    return r;
}
static const char* fake_name(uint64_t h) {
    if (h == (uint64_t)fake_module) return "kernel32";
    if (!fake_mods || h < (uint64_t)fake_mods || h >= (uint64_t)fake_mods + (uint64_t)nfake * 0x1000 || (h & 0xfff)) return NULL;
    return fake_names[(h - (uint64_t)fake_mods) / 0x1000];
}
static uint8_t steam_module[0x1000] __attribute__((aligned(4096)));
static uint64_t steam_base(void) {
    if (!steam_module[0]) { fake_base(); memcpy(steam_module, fake_module, sizeof steam_module); }
    return (uint64_t)steam_module;
}
y0_hostfn y0_steam_proc(const char* name);
static const char* const known_dlls[] = { "kernel32", "kernelbase", "ntdll", "user32", "gdi32", "advapi32", "shell32", "ole32", "oleaut32",
                                          "ws2_32", "winmm", "version", "shlwapi", "dbghelp", "imm32", "setupapi", "hid", "crypt32", "bcrypt",
                                          "winhttp", "wininet", "iphlpapi", "secur32", "psapi", "dwmapi", "uxtheme", "comctl32", "comdlg32",
                                          "powrprof", "xinput1_3", "xinput1_4", "xinput9_1_0", "dinput8", "d3d11", "dxgi", "d3d12", "d3dcompiler_47",
                                          "d3dcompiler_43", "xaudio2_7", "xaudio2_8", "xaudio2_9", "mfplat", "userenv", "wintrust", "rpcrt4", "dsound", "cfgmgr32", "msimg32",
                                          "vcruntime140", "vcruntime140_1", "msvcrt", "riched20", "msftedit" };
uint64_t y0_module_load(const char* name);
int y0_module_mapped(const char* name);
uint64_t y0_module_handle(const char* name);
int y0_module_free(uint64_t base);
uint64_t y0_module_proc(uint64_t base, const char* name, uint32_t ord);
int y0_is_module(uint64_t base);
const char* y0_module_name(uint64_t base);
uint64_t y0_module_of(uint64_t addr);
static uint64_t module_for(const char* name) {
    if (!name) return y0_main.image_base;
    uint64_t own = y0_module_handle(name);
    if (own) return own;
    const char* b = name;
    for (const char* p = name; *p; p++) if (*p == '\\' || *p == '/') b = p + 1;
    char low[128];
    size_t i = 0;
    for (; b[i] && i < sizeof low - 1; i++) low[i] = (char)(b[i] >= 'A' && b[i] <= 'Z' ? b[i] + 32 : b[i]);
    low[i] = 0;
    size_t gl = strlen(y0_game_name);
    if (!strncasecmp(low, y0_game_name, gl) && (!low[gl] || !strcmp(low + gl, ".exe"))) return y0_main.image_base;
    char stem[128];
    snprintf(stem, sizeof stem, "%s", low);
    char* dot = strrchr(stem, '.');
    if (dot && (!strcmp(dot, ".dll") || !strcmp(dot, ".drv"))) *dot = 0;
    int found = !strncmp(stem, "api-ms-win-", 11) || !strncmp(stem, "ext-ms-win-", 11);
    for (size_t k = 0; !found && k < sizeof known_dlls / sizeof *known_dlls; k++) found = !strcmp(known_dlls[k], stem);
    if (!found) {
        size_t n;
        const y0_export* ex = y0_exports(&n);
        for (size_t k = 0; k < n && !found; k++) found = !strcasecmp(ex[k].dll, stem);
    }
    if (!strcmp(stem, "steam_api64") || !strcmp(stem, "steam_api")) return steam_base();
    if (!found) { SETERR(126); return 0; }
    return !strncmp(stem, "api-ms-win-", 11) || !strncmp(stem, "ext-ms-win-", 11) ? fake_base() : fake_for(stem);
}
static void h_GetModuleHandleA(y0_ctx* c) { RET(c, module_for((const char*)c->rcx)); }
static void h_GetModuleHandleW(y0_ctx* c) {
    if (!c->rcx) { RET(c, y0_main.image_base); return; }
    W2U(c->rcx, b);
    RET(c, module_for(b));
}
static void module_ex(y0_ctx* c, const char* name) {
    uint32_t fl = (uint32_t)c->rcx;
    uint64_t r;
    if (fl & 4) {
        uint64_t a = c->rdx;
        r = y0_module_of(a);
        if (!r) SETERR(126);
    } else {
        r = module_for(name);
        if (!r) SETERR(126);
    }
    if (r && !(fl & 2)) { void y0_module_addref(uint64_t base, int pin); y0_module_addref(r, fl & 1); }
    if (c->r8) *(uint64_t*)c->r8 = r;
    RET(c, r != 0);
}
static void h_GetModuleHandleExA(y0_ctx* c) { module_ex(c, ((uint32_t)c->rcx & 4) ? NULL : (const char*)c->rdx); }
static void h_GetModuleHandleExW(y0_ctx* c) {
    if (((uint32_t)c->rcx & 4) || !c->rdx) { module_ex(c, NULL); return; }
    W2U(c->rdx, b);
    module_ex(c, b);
}
static const char* module_path(uint64_t h, char* buf) {
    if (!h || h == y0_main.image_base) return exe_path;
    if (h == (uint64_t)fake_module) return "C:\\Windows\\System32\\KERNEL32.DLL";
    const char* fn = fake_name(h);
    if (fn) {
        snprintf(buf, 1100, "C:\\Windows\\System32\\%s.dll", fn);
        for (char* q = buf + 20; *q; q++) if (*q >= 'a' && *q <= 'z') *q -= 32;
        return buf;
    }
    const char* n = y0_module_name(h);
    if (!n) return NULL;
    const char* sl = strrchr(exe_path, '\\');
    snprintf(buf, 1100, "%.*s%s", sl ? (int)(sl - exe_path + 1) : 0, exe_path, n);
    return buf;
}
static void h_GetModuleFileNameA(y0_ctx* c) {
    uint32_t cap = (uint32_t)c->r8;
    char modpath[1100];
    const char* exe_path = module_path(c->rcx, modpath);
    if (!exe_path) { SETERR(126); RET(c, 0); return; }
    size_t n = strlen(exe_path);
    if (n + 1 > cap) {
        if (cap) { memcpy((char*)c->rdx, exe_path, cap - 1); ((char*)c->rdx)[cap - 1] = 0; }
        SETERR(122);
        RET(c, cap);
        return;
    }
    memcpy((char*)c->rdx, exe_path, n + 1);
    SETERR(0);
    RET(c, n);
}
static void h_GetModuleFileNameW(y0_ctx* c) {
    uint32_t cap = (uint32_t)c->r8;
    char modpath[1100];
    const char* exe_path = module_path(c->rcx, modpath);
    if (!exe_path) { SETERR(126); RET(c, 0); return; }
    uint16_t w[1024];
    size_t n = k32_u2w(exe_path, w, 1024);
    uint16_t* out = (uint16_t*)c->rdx;
    if (n + 1 > cap) {
        if (cap) { memcpy(out, w, (cap - 1) * 2); out[cap - 1] = 0; }
        SETERR(122);
        RET(c, cap);
        return;
    }
    memcpy(out, w, (n + 1) * 2);
    SETERR(0);
    RET(c, n);
}
int y0_module_list(uint64_t* out, int cap);
static int own_process(uint64_t h) {
    if (h == (uint64_t)-1) return 1;
    SETERR(6);
    return 0;
}
static int module_bases(uint64_t* out, int cap) {
    if (cap > 0) out[0] = y0_main.image_base;
    if (cap > 1) out[1] = fake_base();
    return 2 + y0_module_list(out + 2, cap > 2 ? cap - 2 : 0);
}
static void h_K32EnumProcessModules(y0_ctx* c) {
    if (!own_process(c->rcx)) { RET(c, 0); return; }
    uint64_t all[64];
    int n = module_bases(all, 64);
    uint32_t cap = (uint32_t)c->r8 / 8;
    for (uint32_t i = 0; i < cap && i < (uint32_t)n; i++) ((uint64_t*)c->rdx)[i] = all[i];
    *(uint32_t*)c->r9 = (uint32_t)n * 8;
    RET(c, 1);
}
static void h_K32EnumProcessModulesEx(y0_ctx* c) { h_K32EnumProcessModules(c); }
static int module_known(uint64_t h) { return h == y0_main.image_base || fake_name(h) || y0_is_module(h); }
static void h_K32GetModuleInformation(y0_ctx* c) {
    if (!own_process(c->rcx)) { RET(c, 0); return; }
    if ((uint32_t)ARG(c, 3) < 24) { SETERR(122); RET(c, 0); return; }
    uint64_t h = c->rdx ? c->rdx : y0_main.image_base;
    if (!module_known(h)) { SETERR(6); RET(c, 0); return; }
    const uint8_t* nt = (const uint8_t*)h + *(const uint32_t*)(h + 0x3c);
    uint32_t ep = *(const uint32_t*)(nt + 40);
    uint64_t* mi = (uint64_t*)c->r8;
    mi[0] = h;
    mi[1] = *(const uint32_t*)(nt + 80);
    mi[2] = ep ? h + ep : 0;
    RET(c, 1);
}
static void module_name_ex(y0_ctx* c, int base, int wide) {
    if (!own_process(c->rcx)) { RET(c, 0); return; }
    uint64_t h = c->rdx ? c->rdx : y0_main.image_base;
    char buf[1100];
    const char* p = module_known(h) ? module_path(h, buf) : NULL;
    if (!p) { SETERR(6); RET(c, 0); return; }
    if (base) { const char* s = strrchr(p, '\\'); if (s) p = s + 1; }
    uint32_t cap = (uint32_t)ARG(c, 3);
    if (!cap) { SETERR(122); RET(c, 0); return; }
    uint16_t w[1100];
    size_t n = k32_u2w(p, w, 1100);
    if (n >= cap) n = cap - 1;
    if (wide) { memcpy((void*)c->r8, w, n * 2); ((uint16_t*)c->r8)[n] = 0; }
    else { n = (size_t)k32_w2a(w, (int)n, (char*)c->r8, (int)cap - 1); ((char*)c->r8)[n] = 0; }
    RET(c, n + (n == cap - 1 && n < k32_wlen(w) ? 1 : 0));
}
static void h_K32GetModuleBaseNameW(y0_ctx* c) { module_name_ex(c, 1, 1); }
static void h_K32GetModuleBaseNameA(y0_ctx* c) { module_name_ex(c, 1, 0); }
static void h_K32GetModuleFileNameExW(y0_ctx* c) { module_name_ex(c, 0, 1); }
static void h_K32GetModuleFileNameExA(y0_ctx* c) { module_name_ex(c, 0, 0); }
static void h_K32EnumProcesses(y0_ctx* c) {
    if ((uint32_t)c->rdx >= 4) *(uint32_t*)c->rcx = (uint32_t)getpid();
    *(uint32_t*)c->r8 = (uint32_t)c->rdx >= 4 ? 4 : 0;
    RET(c, 1);
}
static void h_SetHandleCount(y0_ctx* c) { RET(c, (uint32_t)c->rcx); }
static void h_WaitForInputIdle(y0_ctx* c) {
    if (c->rcx != (uint64_t)-1) { SETERR(6); RET(c, 0xffffffffu); return; }
    const uint8_t* nt = (const uint8_t*)y0_main.image_base + *(const uint32_t*)(y0_main.image_base + 0x3c);
    if (*(const uint16_t*)(nt + 24 + 68) == 2) { RET(c, 0); return; }
    SETERR(1471);
    RET(c, 0xffffffffu);
}
uint64_t y0_module_export(uint64_t module, const char* name);
static void h_GetProcAddress(y0_ctx* c) {
    const char* name = c->rdx >> 16 ? (const char*)c->rdx : NULL;
    if (y0_is_module(c->rcx)) {
        uint64_t r = y0_module_proc(c->rcx, name, (uint32_t)c->rdx);
        if (!r) SETERR(127);
        RET(c, r);
        return;
    }
    if (c->rcx == (uint64_t)steam_module && name) {
        RET(c, y0_thunk_new("steam_api64", name, y0_steam_proc(name)));
        return;
    }
    if (c->rcx == y0_main.image_base) {
        uint64_t r = name ? y0_module_export(c->rcx, name) : 0;
        if (!r) SETERR(127);
        RET(c, r);
        return;
    }
    size_t n;
    const y0_export* ex = y0_exports(&n);
    if (!name) {
        const char* fn = fake_name(c->rcx);
        char ord[16];
        snprintf(ord, sizeof ord, "#%u", (unsigned)(uint16_t)c->rdx);
        for (size_t i = 0; fn && i < n; i++)
            if (!strcasecmp(ex[i].dll, fn) && !strcmp(ex[i].name, ord)) { RET(c, y0_thunk_for(ex[i].dll, ord)); return; }
        y0_log("GetProcAddress(%s, ordinal %u) not available", fn ? fn : "?", (unsigned)(uint16_t)c->rdx);
        SETERR(127);
        RET(c, 0);
        return;
    }
    for (size_t i = 0; i < n; i++)
        if (!strcmp(ex[i].name, name)) { RET(c, y0_thunk_for(ex[i].dll, name)); return; }
    if (!strncmp(name, "__vcrt_", 7))
        for (size_t i = 0; i < n; i++)
            if (!strcmp(ex[i].dll, "kernel32") && !strcmp(ex[i].name, name + 7)) { RET(c, y0_thunk_for("vcruntime140", name)); return; }
    y0_log("GetProcAddress(%s) not available", name);
    SETERR(127);
    RET(c, 0);
}
static uint64_t load_library(const char* name) {
    if (!name) { SETERR(87); return 0; }
    uint64_t own = y0_module_load(name);
    if (!own && y0_module_mapped(name)) { SETERR(1114); return 0; }
    return own ? own : module_for(name);
}
static void h_LoadLibraryA(y0_ctx* c) { y0_log("LoadLibraryA(%s)", (const char*)c->rcx); RET(c, load_library((const char*)c->rcx)); }
static void h_LoadLibraryW(y0_ctx* c) { W2U(c->rcx, b); y0_log("LoadLibraryW(%s)", b); RET(c, load_library(b)); }
static void h_LoadLibraryExA(y0_ctx* c) { h_LoadLibraryA(c); }
static void h_LoadLibraryExW(y0_ctx* c) { h_LoadLibraryW(c); }
static void h_FreeLibrary(y0_ctx* c) { int r = y0_module_free(c->rcx); RET(c, r != 0); }
int y0_module_disable_thread_calls(uint64_t base);
static void h_DisableThreadLibraryCalls(y0_ctx* c) { int r = y0_module_disable_thread_calls(c->rcx); if (!r) SETERR(6); RET(c, r); }
static void h_SetDllDirectoryA(y0_ctx* c) { RET(c, 1); }
static void h_SetDllDirectoryW(y0_ctx* c) { RET(c, 1); }
static void h_AddDllDirectory(y0_ctx* c) { RET(c, 1); }
static void h_RemoveDllDirectory(y0_ctx* c) { RET(c, 1); }
static void h_SetDefaultDllDirectories(y0_ctx* c) { RET(c, 1); }

static const uint8_t* res_dir(uint64_t module) {
    uint64_t base = module ? module : y0_main.image_base;
    if (base != y0_main.image_base) return NULL;
    const uint8_t* b = (const uint8_t*)base;
    uint32_t pe = *(const uint32_t*)(b + 0x3c);
    uint32_t rva = *(const uint32_t*)(b + pe + 24 + 112 + 2 * 8);
    return rva ? b + rva : NULL;
}
static int res_match(const uint8_t* root, const uint8_t* entry, uint64_t want) {
    uint32_t nm = *(const uint32_t*)entry;
    if (want >> 16) {
        if (!(nm & 0x80000000u)) return 0;
        const uint16_t* s = (const uint16_t*)(root + (nm & 0x7fffffff));
        const uint16_t* w = (const uint16_t*)want;
        uint16_t n = s[0];
        for (uint16_t i = 0; i < n; i++) {
            uint16_t a = s[1 + i], z = w[i];
            if (a >= 'a' && a <= 'z') a -= 32;
            if (z >= 'a' && z <= 'z') z -= 32;
            if (a != z) return 0;
        }
        return w[n] == 0;
    }
    return !(nm & 0x80000000u) && (nm & 0xffff) == (want & 0xffff);
}
static const uint8_t* res_child(const uint8_t* root, const uint8_t* dir, uint64_t want, int any) {
    uint16_t nn = *(const uint16_t*)(dir + 12), ni = *(const uint16_t*)(dir + 14);
    const uint8_t* e = dir + 16;
    for (int i = 0; i < nn + ni; i++, e += 8)
        if (any || res_match(root, e, want)) return e;
    return NULL;
}
static uint64_t find_resource(uint64_t module, uint64_t name, uint64_t type, int has_lang, uint16_t lang) {
    const uint8_t* root = res_dir(module);
    if (!root) { SETERR(1812); return 0; }
    const uint8_t* e = res_child(root, root, type, 0);
    if (!e || !(*(const uint32_t*)(e + 4) & 0x80000000u)) { SETERR(1813); return 0; }
    const uint8_t* d = root + (*(const uint32_t*)(e + 4) & 0x7fffffff);
    e = res_child(root, d, name, 0);
    if (!e || !(*(const uint32_t*)(e + 4) & 0x80000000u)) { SETERR(1814); return 0; }
    d = root + (*(const uint32_t*)(e + 4) & 0x7fffffff);
    const uint8_t* le = has_lang ? res_child(root, d, lang, 0) : NULL;
    if (!le) le = res_child(root, d, 0, 1);
    if (!le) { SETERR(1815); return 0; }
    return (uint64_t)(root + *(const uint32_t*)(le + 4));
}
static void enum_names(y0_ctx* c, int wide) {
    uint64_t module = c->rcx, type = c->rdx, fn = c->r8, lp = c->r9;
    uint16_t tb[256];
    uint64_t want = wide ? type : (type >> 16 ? 0 : type);
    if (!wide && type >> 16) { const char* t = (const char*)type; int i = 0; for (; t[i] && i < 255; i++) tb[i] = (uint8_t)t[i]; tb[i] = 0; want = (uint64_t)tb; }
    const uint8_t* root = res_dir(module);
    if (!root) { SETERR(1812); RET(c, 0); return; }
    const uint8_t* e = res_child(root, root, want, 0);
    if (!e || !(*(const uint32_t*)(e + 4) & 0x80000000u)) { SETERR(1813); RET(c, 0); return; }
    const uint8_t* d = root + (*(const uint32_t*)(e + 4) & 0x7fffffff);
    uint16_t nn = *(const uint16_t*)(d + 12), ni = *(const uint16_t*)(d + 14);
    const uint8_t* x = d + 16;
    for (int i = 0; i < nn + ni; i++, x += 8) {
        uint32_t nm = *(const uint32_t*)x;
        uint64_t name;
        uint8_t buf[520];
        if (nm & 0x80000000u) {
            const uint16_t* s = (const uint16_t*)(root + (nm & 0x7fffffff));
            uint16_t n = s[0] < 255 ? s[0] : 255;
            if (wide) { memcpy(buf, s + 1, 2u * n); ((uint16_t*)buf)[n] = 0; }
            else { for (uint16_t k = 0; k < n; k++) buf[k] = s[1 + k] < 128 ? (uint8_t)s[1 + k] : '?'; buf[n] = 0; }
            name = (uint64_t)buf;
        } else name = nm & 0xffff;
        uint64_t args[4] = { module ? module : y0_main.image_base, type, name, lp };
        if (!(uint32_t)y0_guest_call(c, fn, 4, args)) { SETERR(15106); RET(c, 0); return; }
    }
    RET(c, 1);
}
static void h_EnumResourceNamesW(y0_ctx* c) { enum_names(c, 1); }
static void h_EnumResourceNamesA(y0_ctx* c) { enum_names(c, 0); }
static void h_EnumResourceNamesExW(y0_ctx* c) { enum_names(c, 1); }
static void h_EnumResourceNamesExA(y0_ctx* c) { enum_names(c, 0); }
const void* k32_resource(uint64_t module, uint64_t name, uint64_t type, uint32_t* size) {
    uint64_t e = find_resource(module, name, type, 0, 0);
    if (!e) return NULL;
    if (size) *size = *(const uint32_t*)(e + 4);
    return (const void*)((module ? module : y0_main.image_base) + *(const uint32_t*)e);
}
static uint64_t res_id(uint64_t p, int wide, uint16_t* buf) {
    if (!(p >> 16)) return p;
    if (wide) return p;
    const char* s = (const char*)p;
    if (s[0] == '#') return (uint64_t)strtoul(s + 1, NULL, 10);
    size_t i = 0;
    for (; s[i] && i < 255; i++) buf[i] = (uint8_t)s[i];
    buf[i] = 0;
    return (uint64_t)buf;
}
static void h_FindResourceW(y0_ctx* c) { RET(c, find_resource(c->rcx, c->rdx, c->r8, 0, 0)); }
static void h_FindResourceA(y0_ctx* c) { uint16_t a[256], b[256]; RET(c, find_resource(c->rcx, res_id(c->rdx, 0, a), res_id(c->r8, 0, b), 0, 0)); }
static void h_FindResourceExW(y0_ctx* c) { RET(c, find_resource(c->rcx, c->r8, c->rdx, 1, (uint16_t)c->r9)); }
static void h_FindResourceExA(y0_ctx* c) { uint16_t a[256], b[256]; RET(c, find_resource(c->rcx, res_id(c->r8, 0, a), res_id(c->rdx, 0, b), 1, (uint16_t)c->r9)); }
static void h_LoadResource(y0_ctx* c) {
    if (!c->rdx) { SETERR(6); RET(c, 0); return; }
    uint64_t base = c->rcx ? c->rcx : y0_main.image_base;
    RET(c, base + *(const uint32_t*)c->rdx);
}
static void h_LockResource(y0_ctx* c) { RET(c, c->rcx); }
static void h_SizeofResource(y0_ctx* c) { RET(c, c->rdx ? *(const uint32_t*)(c->rdx + 4) : 0); }
static void h_FreeResource(y0_ctx* c) { RET(c, 0); }

static char atoms[256][256];
static void h_GlobalAddAtomA(y0_ctx* c) {
    const char* s = (const char*)c->rcx;
    if (!(c->rcx >> 16)) { RET(c, c->rcx); return; }
    for (int i = 0; i < 256; i++) if (atoms[i][0] && !strcasecmp(atoms[i], s)) { RET(c, 0xc000 + i); return; }
    for (int i = 0; i < 256; i++) if (!atoms[i][0]) { snprintf(atoms[i], 256, "%s", s); RET(c, 0xc000 + i); return; }
    RET(c, 0);
}
static void h_GlobalAddAtomW(y0_ctx* c) {
    if (!(c->rcx >> 16)) { RET(c, c->rcx); return; }
    W2U(c->rcx, b);
    c->rcx = (uint64_t)b;
    h_GlobalAddAtomA(c);
}
static void h_GlobalFindAtomA(y0_ctx* c) {
    for (int i = 0; i < 256; i++) if (atoms[i][0] && !strcasecmp(atoms[i], (const char*)c->rcx)) { RET(c, 0xc000 + i); return; }
    SETERR(2);
    RET(c, 0);
}
static void h_GlobalFindAtomW(y0_ctx* c) { W2U(c->rcx, b); c->rcx = (uint64_t)b; h_GlobalFindAtomA(c); }
static void h_GlobalDeleteAtom(y0_ctx* c) { uint32_t a = (uint16_t)c->rcx; if (a >= 0xc000 && a < 0xc100) atoms[a - 0xc000][0] = 0; RET(c, 0); }
static void h_GlobalGetAtomNameA(y0_ctx* c) {
    uint32_t a = (uint16_t)c->rcx;
    if (a < 0xc000 || a >= 0xc100 || !atoms[a - 0xc000][0]) { SETERR(6); RET(c, 0); return; }
    RET(c, ret_str_a(atoms[a - 0xc000], (char*)c->rdx, (uint32_t)c->r8));
}
static void h_GlobalGetAtomNameW(y0_ctx* c) {
    uint32_t a = (uint16_t)c->rcx;
    if (a < 0xc000 || a >= 0xc100 || !atoms[a - 0xc000][0]) { SETERR(6); RET(c, 0); return; }
    RET(c, ret_str_w(atoms[a - 0xc000], (uint16_t*)c->rdx, (uint32_t)c->r8));
}
static void h_AddAtomA(y0_ctx* c) { h_GlobalAddAtomA(c); }
static void h_AddAtomW(y0_ctx* c) { h_GlobalAddAtomW(c); }
static void h_FindAtomA(y0_ctx* c) { h_GlobalFindAtomA(c); }
static void h_FindAtomW(y0_ctx* c) { h_GlobalFindAtomW(c); }
static void h_DeleteAtom(y0_ctx* c) { h_GlobalDeleteAtom(c); }

static char* read_text(const char* winpath, size_t* len) {
    char hp[1024];
    k32_winpath(winpath, hp, sizeof hp);
    int fd = open(hp, O_RDONLY);
    if (fd < 0) return NULL;
    struct stat st;
    fstat(fd, &st);
    char* b = malloc((size_t)st.st_size + 1);
    ssize_t r = read(fd, b, (size_t)st.st_size);
    close(fd);
    b[r > 0 ? r : 0] = 0;
    *len = r > 0 ? (size_t)r : 0;
    return b;
}
static void ini_path(const char* file, char* out, size_t cap) {
    if (!file) { snprintf(out, cap, "C:\\Windows\\win.ini"); return; }
    if (strchr(file, '\\') || strchr(file, '/')) snprintf(out, cap, "%s", file);
    else snprintf(out, cap, "C:\\Windows\\%s", file);
}
static void trim(char* s) {
    size_t l = strlen(s);
    while (l && (s[l - 1] == ' ' || s[l - 1] == '\t' || s[l - 1] == '\r')) s[--l] = 0;
    size_t i = 0;
    while (s[i] == ' ' || s[i] == '\t') i++;
    memmove(s, s + i, strlen(s + i) + 1);
}
static int ini_get(const char* file, const char* sec, const char* key, char* out, size_t cap) {
    char path[1024];
    ini_path(file, path, sizeof path);
    size_t len;
    char* t = read_text(path, &len);
    if (!t) return -1;
    char* save = NULL;
    int in = 0;
    size_t o = 0;
    int found = -1;
    for (char* line = strtok_r(t, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        char l[2048];
        snprintf(l, sizeof l, "%s", line);
        trim(l);
        if (l[0] == '[') {
            char* e = strchr(l, ']');
            if (e) *e = 0;
            in = sec && !strcasecmp(l + 1, sec);
            if (!sec) { size_t n = strlen(l + 1); if (o + n + 2 < cap) { memcpy(out + o, l + 1, n + 1); o += n + 1; } found = 0; }
            continue;
        }
        if (!in || !l[0] || l[0] == ';') continue;
        char* eq = strchr(l, '=');
        if (!eq) continue;
        *eq = 0;
        char k[512], v[1536];
        snprintf(k, sizeof k, "%s", l);
        snprintf(v, sizeof v, "%s", eq + 1);
        trim(k);
        trim(v);
        size_t vl = strlen(v);
        if (vl >= 2 && (v[0] == '"' || v[0] == '\'') && v[vl - 1] == v[0]) { v[vl - 1] = 0; memmove(v, v + 1, vl - 1); }
        if (!key) { size_t n = strlen(k); if (o + n + 2 < cap) { memcpy(out + o, k, n + 1); o += n + 1; } found = 0; continue; }
        if (!strcasecmp(k, key)) { snprintf(out, cap, "%s", v); found = (int)strlen(out); break; }
    }
    free(t);
    if ((!key || !sec) && found == 0) { out[o] = 0; return (int)o; }
    return found;
}
static uint32_t profile_string(const char* sec, const char* key, const char* def, char* out, uint32_t cap, const char* file) {
    if (!cap) return 0;
    char v[8192];
    int r = ini_get(file, sec, key, v, sizeof v);
    if (!key || !sec) {
        if (r < 0) { out[0] = out[1] = 0; return 0; }
        uint32_t n = (uint32_t)r;
        if (n + 1 > cap) { n = cap > 2 ? cap - 2 : 0; v[n] = 0; v[n + 1] = 0; memcpy(out, v, n + 2 > cap ? cap : n + 2); return cap - 2; }
        memcpy(out, v, n + 1);
        out[n] = 0;
        return n;
    }
    const char* s = r >= 0 ? v : (def ? def : "");
    char d[1024];
    if (r < 0 && def) { snprintf(d, sizeof d, "%s", def); trim(d); s = d; }
    size_t n = strlen(s);
    if (n + 1 > cap) { memcpy(out, s, cap - 1); out[cap - 1] = 0; return cap - 1; }
    memcpy(out, s, n + 1);
    return (uint32_t)n;
}
static void h_GetPrivateProfileStringA(y0_ctx* c) { RET(c, profile_string((const char*)c->rcx, (const char*)c->rdx, (const char*)c->r8, (char*)c->r9, (uint32_t)ARG(c, 4), (const char*)ARG(c, 5))); }
static void h_GetProfileStringA(y0_ctx* c) { RET(c, profile_string((const char*)c->rcx, (const char*)c->rdx, (const char*)c->r8, (char*)c->r9, (uint32_t)ARG(c, 4), NULL)); }
static void h_GetPrivateProfileStringW(y0_ctx* c) {
    char sec[512], key[512], def[1024], file[1024];
    if (c->rcx) k32_w2u((const uint16_t*)c->rcx, sec, sizeof sec);
    if (c->rdx) k32_w2u((const uint16_t*)c->rdx, key, sizeof key);
    if (c->r8) k32_w2u((const uint16_t*)c->r8, def, sizeof def);
    if (ARG(c, 5)) k32_w2u((const uint16_t*)ARG(c, 5), file, sizeof file);
    uint32_t cap = (uint32_t)ARG(c, 4);
    char out[8192];
    uint32_t n = profile_string(c->rcx ? sec : NULL, c->rdx ? key : NULL, c->r8 ? def : NULL, out, cap < sizeof out ? cap : sizeof out, ARG(c, 5) ? file : NULL);
    uint16_t* w = (uint16_t*)c->r9;
    if (!c->rcx || !c->rdx) {
        size_t o = 0;
        for (const char* p = out; *p && o + 2 < cap; p += strlen(p) + 1) o += k32_u2w(p, w + o, cap - o) + 1;
        if (cap) w[o < cap ? o : cap - 1] = 0;
        RET(c, o ? o - 1 + 0 : 0);
        (void)n;
        return;
    }
    if (cap) k32_u2w(out, w, cap);
    RET(c, n);
}
static void h_GetPrivateProfileIntA(y0_ctx* c) {
    char v[256];
    if (ini_get((const char*)c->r9, (const char*)c->rcx, (const char*)c->rdx, v, sizeof v) < 0) { RET(c, (uint32_t)c->r8); return; }
    RET(c, (uint32_t)strtol(v, NULL, 10));
}
static void h_GetPrivateProfileIntW(y0_ctx* c) {
    W2U(c->rcx, sec);
    W2U(c->rdx, key);
    char file[1024];
    if (c->r9) k32_w2u((const uint16_t*)c->r9, file, sizeof file);
    char v[256];
    if (ini_get(c->r9 ? file : NULL, sec, key, v, sizeof v) < 0) { RET(c, (uint32_t)c->r8); return; }
    RET(c, (uint32_t)strtol(v, NULL, 10));
}
static int ini_write(const char* file, const char* sec, const char* key, const char* val) {
    char path[1024], hp[1024];
    ini_path(file, path, sizeof path);
    k32_winpath(path, hp, sizeof hp);
    size_t len = 0;
    char* t = read_text(path, &len);
    if (!t) { t = calloc(1, 1); len = 0; }
    size_t cap = len + strlen(sec) + (key ? strlen(key) : 0) + (val ? strlen(val) : 0) + 64;
    char* out = malloc(cap);
    size_t o = 0;
    int in = 0, done = 0, sec_seen = 0;
    char* p = t;
    while (*p) {
        char* nl = strchr(p, '\n');
        size_t ll = nl ? (size_t)(nl - p) + 1 : strlen(p);
        char l[2048];
        snprintf(l, sizeof l, "%.*s", (int)ll, p);
        char tl[2048];
        snprintf(tl, sizeof tl, "%s", l);
        trim(tl);
        if (tl[strlen(tl) - (strlen(tl) && tl[strlen(tl) - 1] == '\n')] == 0) {}
        char* nlp = strchr(tl, '\n');
        if (nlp) *nlp = 0;
        trim(tl);
        if (tl[0] == '[') {
            if (in && !done && key && val) { o += (size_t)sprintf(out + o, "%s=%s\r\n", key, val); done = 1; }
            char* e = strchr(tl, ']');
            if (e) *e = 0;
            in = !strcasecmp(tl + 1, sec);
            if (in) sec_seen = 1;
            if (in && !key) { p += ll; while (*p && *p != '[') { char* n2 = strchr(p, '\n'); p = n2 ? n2 + 1 : p + strlen(p); } in = 0; done = 1; continue; }
        } else if (in && key) {
            char* eq = strchr(tl, '=');
            if (eq) {
                *eq = 0;
                trim(tl);
                if (!strcasecmp(tl, key)) {
                    if (val && !done) o += (size_t)sprintf(out + o, "%s=%s\r\n", key, val);
                    done = 1;
                    p += ll;
                    continue;
                }
            }
        }
        memcpy(out + o, p, ll);
        o += ll;
        p += ll;
    }
    if (!done && key && val) {
        if (o && out[o - 1] != '\n') { out[o++] = '\r'; out[o++] = '\n'; }
        if (!sec_seen) o += (size_t)sprintf(out + o, "[%s]\r\n", sec);
        o += (size_t)sprintf(out + o, "%s=%s\r\n", key, val);
    }
    int fd = open(hp, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    int ok = fd >= 0 && write(fd, out, o) == (ssize_t)o;
    if (fd >= 0) close(fd);
    free(t);
    free(out);
    if (!ok) SETERR(3);
    return ok;
}
static void h_WritePrivateProfileStringA(y0_ctx* c) { RET(c, ini_write((const char*)c->r9, (const char*)c->rcx, (const char*)c->rdx, (const char*)c->r8)); }
static void h_WritePrivateProfileStringW(y0_ctx* c) {
    char sec[512], key[512], val[2048], file[1024];
    k32_w2u((const uint16_t*)c->rcx, sec, sizeof sec);
    if (c->rdx) k32_w2u((const uint16_t*)c->rdx, key, sizeof key);
    if (c->r8) k32_w2u((const uint16_t*)c->r8, val, sizeof val);
    if (c->r9) k32_w2u((const uint16_t*)c->r9, file, sizeof file);
    RET(c, ini_write(c->r9 ? file : NULL, sec, c->rdx ? key : NULL, c->r8 ? val : NULL));
}
static void h_GetPrivateProfileSectionNamesA(y0_ctx* c) { RET(c, profile_string(NULL, NULL, NULL, (char*)c->rcx, (uint32_t)c->rdx, (const char*)c->r8)); }

uint64_t y0_module_export(uint64_t module, const char* name) {
    const uint8_t* b = (const uint8_t*)module;
    uint32_t pe = *(const uint32_t*)(b + 0x3c);
    uint32_t rva = *(const uint32_t*)(b + pe + 24 + 112), size = *(const uint32_t*)(b + pe + 24 + 116);
    if (!rva) return 0;
    const uint8_t* d = b + rva;
    uint32_t nnames = *(const uint32_t*)(d + 24);
    const uint32_t* funcs = (const uint32_t*)(b + *(const uint32_t*)(d + 28));
    const uint32_t* names = (const uint32_t*)(b + *(const uint32_t*)(d + 32));
    const uint16_t* ords = (const uint16_t*)(b + *(const uint32_t*)(d + 36));
    for (uint32_t i = 0; i < nnames; i++)
        if (!strcmp((const char*)(b + names[i]), name)) {
            uint32_t f = funcs[ords[i]];
            if (f >= rva && f < rva + size) return 0;
            return module + f;
        }
    return 0;
}

static y0_image* tls_imgs[1024];
static int ntls = 1, tls_main;
static uint64_t* tls_tebs;
static int ntebs, captebs;
static pthread_mutex_t tlsm = PTHREAD_MUTEX_INITIALIZER;
static void tls_alloc(uint64_t teb, int i) {
    y0_image* img = tls_imgs[i];
    if (!img) return;
    uint64_t arr;
    memcpy(&arr, (uint8_t*)teb + 0x58, 8);
    if (!arr) { arr = (uint64_t)calloc(1024, 8); memcpy((uint8_t*)teb + 0x58, &arr, 8); }
    uint64_t n = img->tls_end - img->tls_start;
    size_t need = n + img->tls_zero_fill, span = (need + 16383) & ~(size_t)16383;
    uint8_t* map = mmap(NULL, span + 16384, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (map == MAP_FAILED) y0_fatal("out of memory allocating thread-local storage");
    mprotect(map + span, 16384, PROT_NONE);
    uint8_t* blk = map + ((span - need) & ~(size_t)15);
    memcpy(blk, (void*)img->tls_start, n);
    ((uint64_t*)arr)[i] = (uint64_t)blk;
}
static void tls_add_locked(y0_image* img) {
    if (!img->tls_start || ntls == 1024) return;
    if (img == &y0_main && tls_main) return;
    int i = img == &y0_main ? 0 : ntls++;
    if (img == &y0_main) tls_main = 1;
    tls_imgs[i] = img;
    *(uint32_t*)(img->base + img->tls_index_va_rva) = (uint32_t)i;
    for (int k = 0; k < ntebs; k++) tls_alloc(tls_tebs[k], i);
}
void y0_tls_add_image(y0_image* img) {
    pthread_mutex_lock(&tlsm);
    tls_add_locked(&y0_main);
    if (img != &y0_main) tls_add_locked(img);
    pthread_mutex_unlock(&tlsm);
}
void y0_thread_tls_init(uint64_t teb) {
    pthread_mutex_lock(&tlsm);
    tls_add_locked(&y0_main);
    if (ntebs == captebs) { captebs = captebs ? captebs * 2 : 64; tls_tebs = realloc(tls_tebs, (size_t)captebs * 8); }
    tls_tebs[ntebs++] = teb;
    for (int i = 0; i < ntls; i++) tls_alloc(teb, i);
    pthread_mutex_unlock(&tlsm);
}

void y0_k32_init(const char* root, const char* exe_win_path) {
    const char* home = getenv("HOME");
    char d[1200];
    snprintf(user_root, sizeof user_root, "%s/Library/Application Support/%s", home ? home : "/tmp", y0_game_name);
    snprintf(d, sizeof d, "%s/home/AppData/Local", user_root);
    int legacy = access(d, F_OK) == 0;
    mkdir(user_root, 0755);
    static const char* const profile[] = { "home", "home/Documents", "home/AppData", "home/AppData/Local", "home/AppData/LocalLow",
                                           "home/AppData/Roaming", "home/Saved Games", "home/Desktop", "home/Music", "home/Pictures",
                                           "home/Videos", "home/Downloads", "home/AppData/Local/Temp", "c", "c/Windows", "c/ProgramData" };
    for (size_t i = 0; i < sizeof profile / sizeof *profile; i++) {
        snprintf(d, sizeof d, "%s/%s", user_root, profile[i]);
        mkdir(d, 0755);
    }
    snprintf(d, sizeof d, "%s/home/AppData/.roaming", user_root);
    if (access(d, F_OK)) {
        if (legacy) {
            char local[1100], dst[1200];
            snprintf(local, sizeof local, "%s/home/AppData/Local", user_root);
            DIR* dir = opendir(local);
            for (struct dirent* e; dir && (e = readdir(dir));) {
                if (e->d_name[0] == '.' || !strcmp(e->d_name, "Temp") || e->d_type != DT_DIR) continue;
                snprintf(dst, sizeof dst, "%s/home/AppData/Roaming/%s", user_root, e->d_name);
                char rel[300];
                snprintf(rel, sizeof rel, "../Local/%s", e->d_name);
                if (access(dst, F_OK)) symlink(rel, dst);
            }
            if (dir) closedir(dir);
        }
        close(open(d, O_CREAT | O_WRONLY, 0644));
    }
    k32_file_init(root, user_root);
    void k32_set_cwd_from_exe(const char* exe_win_path);
    k32_set_cwd_from_exe(exe_win_path);
    snprintf(exe_path, sizeof exe_path, "%s", exe_win_path);
    snprintf(cmdline_a, sizeof cmdline_a, "\"%s\"%s%s", exe_win_path, getenv("Y0_ARGS") ? " " : "", getenv("Y0_ARGS") ? getenv("Y0_ARGS") : "");
    k32_u2w(cmdline_a, cmdline_w, 2048);
    env_init();
    start_ft = k32_filetime_now();
    chdir(root);
}

#define X(n) { "kernel32", #n, h_##n },
const y0_export y0_k32_exports[] = {
    X(GetEnvironmentVariableA) X(GetEnvironmentVariableW) X(SetEnvironmentVariableA) X(SetEnvironmentVariableW)
    X(ExpandEnvironmentStringsA) X(ExpandEnvironmentStringsW) X(GetEnvironmentStrings) X(GetEnvironmentStringsA) X(GetEnvironmentStringsW)
    X(FreeEnvironmentStringsA) X(FreeEnvironmentStringsW) X(GetCommandLineA) X(GetCommandLineW) X(GetStartupInfoW) X(GetStartupInfoA)
    X(GetSystemInfo) X(GetNativeSystemInfo) X(IsProcessorFeaturePresent) X(GetProcessAffinityMask) X(SetProcessAffinityMask)
    X(GetActiveProcessorCount) X(GetMaximumProcessorCount) X(GetActiveProcessorGroupCount) X(GetMaximumProcessorGroupCount)
    X(GetNumaHighestNodeNumber) X(GetNumaNodeProcessorMask) X(GetCurrentProcessorNumberEx) X(GetLogicalProcessorInformation)
    X(GetLogicalProcessorInformationEx) X(GetVersionExA) X(GetVersionExW) X(GetVersion) X(VerSetConditionMask) X(VerifyVersionInfoW)
    X(VerifyVersionInfoA) X(GetProductInfo) X(GetSystemDirectoryA) X(GetSystemDirectoryW) X(GetWindowsDirectoryA) X(GetWindowsDirectoryW)
    X(GetSystemWindowsDirectoryA) X(GetSystemWindowsDirectoryW) X(GetSystemWow64DirectoryA) X(GetSystemWow64DirectoryW)
    X(GetComputerNameA) X(GetComputerNameW) X(GetComputerNameExW) X(GetComputerNameExA) X(SetErrorMode) X(GetErrorMode)
    X(SetThreadErrorMode) X(GetThreadErrorMode) X(IsDebuggerPresent) X(CheckRemoteDebuggerPresent) X(OutputDebugStringA)
    X(OutputDebugStringW) X(DebugBreak) X(FatalAppExitA) X(FatalAppExitW) X(FatalExit) X(GetPriorityClass) X(SetPriorityClass)
    X(GetProcessPriorityBoost) X(SetProcessPriorityBoost) X(IsWow64Process) X(IsWow64Process2) X(GetProcessVersion)
    X(GetProcessWorkingSetSize) X(SetProcessWorkingSetSize) X(SetProcessWorkingSetSizeEx) X(GetProcessHandleCount) X(GetProcessTimes)
    X(GetThreadTimes) X(QueryThreadCycleTime) X(QueryProcessCycleTime) X(GetExitCodeProcess) X(OpenProcess) X(CreateProcessA)
    X(CreateProcessW) X(TerminateProcess) X(ExitProcess) X(QueryFullProcessImageNameW) X(QueryFullProcessImageNameA)
    X(GetSystemPowerStatus) X(SetThreadExecutionState) X(GetFirmwareType) X(GetSystemFirmwareTable) X(Beep) X(EncodePointer)
    X(DecodePointer) X(EncodeSystemPointer) X(DecodeSystemPointer) X(GetSystemDEPPolicy) X(SetProcessDEPPolicy) X(GetProcessDEPPolicy)
    X(SetProcessMitigationPolicy) X(GetProcessMitigationPolicy) X(SetSearchPathMode) X(SetUnhandledExceptionFilter)
    X(UnhandledExceptionFilter) X(RaiseException) X(AddVectoredExceptionHandler) X(RemoveVectoredExceptionHandler) X(GetModuleHandleA) X(GetModuleHandleW) X(GetModuleHandleExA) X(GetModuleHandleExW)
    X(GetModuleFileNameA) X(GetModuleFileNameW) X(GetProcAddress) X(LoadLibraryA) X(LoadLibraryW) X(LoadLibraryExA) X(LoadLibraryExW)
    X(FreeLibrary) X(DisableThreadLibraryCalls) X(SetDllDirectoryA) X(SetDllDirectoryW) X(AddDllDirectory) X(RemoveDllDirectory)
    X(SetDefaultDllDirectories) X(EnumResourceNamesW) X(EnumResourceNamesA) X(EnumResourceNamesExW) X(EnumResourceNamesExA) X(FindResourceW) X(FindResourceA) X(FindResourceExW) X(FindResourceExA) X(LoadResource) X(LockResource)
    X(SizeofResource) X(FreeResource) X(GlobalAddAtomA) X(GlobalAddAtomW) X(GlobalFindAtomA) X(GlobalFindAtomW) X(GlobalDeleteAtom)
    X(GlobalGetAtomNameA) X(GlobalGetAtomNameW) X(AddAtomA) X(AddAtomW) X(FindAtomA) X(FindAtomW) X(DeleteAtom)
    X(GetPrivateProfileStringA) X(GetProfileStringA) X(GetPrivateProfileStringW) X(GetPrivateProfileIntA) X(GetPrivateProfileIntW)
    X(WritePrivateProfileStringA) X(WritePrivateProfileStringW) X(GetPrivateProfileSectionNamesA)
    { "ntdll", "RtlGetVersion", h_RtlGetVersion }, { "ntdll", "RtlVerifyVersionInfo", h_RtlVerifyVersionInfo }, { "ntdll", "RtlGetNtVersionNumbers", h_RtlGetNtVersionNumbers },
    { "ntdll", "RtlEncodePointer", h_RtlEncodePointer }, { "ntdll", "RtlDecodePointer", h_RtlDecodePointer },
    X(K32EnumProcessModules) X(K32EnumProcessModulesEx) X(K32GetModuleInformation) X(K32GetModuleBaseNameW) X(K32GetModuleBaseNameA)
    X(K32GetModuleFileNameExW) X(K32GetModuleFileNameExA) X(K32EnumProcesses) X(SetHandleCount)
    { "psapi", "EnumProcessModules", h_K32EnumProcessModules }, { "psapi", "EnumProcessModulesEx", h_K32EnumProcessModulesEx },
    { "psapi", "GetModuleInformation", h_K32GetModuleInformation }, { "psapi", "GetModuleBaseNameW", h_K32GetModuleBaseNameW },
    { "psapi", "GetModuleBaseNameA", h_K32GetModuleBaseNameA }, { "psapi", "GetModuleFileNameExW", h_K32GetModuleFileNameExW },
    { "psapi", "GetModuleFileNameExA", h_K32GetModuleFileNameExA }, { "psapi", "EnumProcesses", h_K32EnumProcesses },
    { "user32", "WaitForInputIdle", h_WaitForInputIdle },
};
const size_t y0_k32_nexports = sizeof y0_k32_exports / sizeof y0_k32_exports[0];
