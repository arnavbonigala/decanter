#include "host.h"
#include <string.h>
#include <strings.h>
#include <arpa/inet.h>
#include <sys/stat.h>

static void h_SteamAPI_RestartAppIfNecessary(y0_ctx* c) { RET(c, 0); }
static void h_SteamAPI_Init(y0_ctx* c) { RET(c, 0); }
static void h_SteamAPI_Shutdown(y0_ctx* c) { (void)c; }
static void h_SteamAPI_RunCallbacks(y0_ctx* c) { (void)c; }
static void h_SteamAPI_RegisterCallback(y0_ctx* c) { (void)c; }
static void h_SteamAPI_UnregisterCallback(y0_ctx* c) { (void)c; }
static void h_SteamAPI_RegisterCallResult(y0_ctx* c) { (void)c; }
static void h_SteamAPI_UnregisterCallResult(y0_ctx* c) { (void)c; }
static void h_SteamAPI_GetHSteamUser(y0_ctx* c) { RET(c, 0); }
static void h_SteamAPI_GetHSteamPipe(y0_ctx* c) { RET(c, 0); }
static void h_SteamInternal_CreateInterface(y0_ctx* c) { RET(c, 0); }
static void h_SteamInternal_ContextInit(y0_ctx* c) { RET(c, 0); }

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
static void h_PathFileExistsW(y0_ctx* c) {
    char b[1024];
    size_t o = 0;
    for (const uint16_t* p = (const uint16_t*)c->rcx; *p && o < 1000; p++) b[o++] = *p == '\\' ? '/' : (char)*p;
    b[o] = 0;
    struct stat st;
    RET(c, stat(b, &st) == 0);
}

static void h_SHGetKnownFolderPath(y0_ctx* c) {
    const char* home = getenv("HOME");
    char path[1024];
    snprintf(path, sizeof path, "%s/Library/Application Support/Yakuza0", home ? home : "/tmp");
    mkdir(path, 0755);
    uint16_t* w = malloc(2048);
    size_t i = 0;
    for (; path[i] && i < 1000; i++) w[i] = (uint8_t)path[i];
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

static void h_DirectInput8Create(y0_ctx* c) { if (ARG(c, 3)) *(uint64_t*)c->r9 = 0; RET(c, 0x80004005u); }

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
