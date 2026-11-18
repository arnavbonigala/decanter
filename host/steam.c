#include <dlfcn.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

extern void* y0_steam_handle;

static bool s_Init(void) {
    bool (*f)(void) = dlsym(y0_steam_handle, "SteamAPI_InitSafe");
    bool r = f && f();
    return r;
}
static int s_false(void) { return 0; }
static bool s_RequestCurrentStats(void* self) { (void)self; return true; }
static uint32_t s_GetUserRestrictions(void* self) { (void)self; return 0; }
static uint64_t s_SetPersonaName(void* self, const char* n) { (void)self; (void)n; return 0; }

static void* s_generic(void* self, int32_t user, int32_t pipe, const char* ver) {
    void* (*f)(void*, int32_t, int32_t, const char*) = dlsym(y0_steam_handle, "SteamAPI_ISteamClient_GetISteamGenericInterface");
    static void* dummy[64];
    void* r = f ? f(self, user, pipe, ver) : NULL;
    return r ? r : dummy;
}

static const struct { const char* name; void* fn; } shims[] = {
    { "SteamAPI_ISteamClient_GetISteamGameSearch", (void*)s_generic },
    { "SteamAPI_ISteamClient_GetISteamAppList", (void*)s_generic },
    { "SteamAPI_ISteamClient_GetISteamMusicRemote", (void*)s_generic },
    { "SteamAPI_Init", (void*)s_Init },
    { "SteamAPI_ISteamUserStats_RequestCurrentStats", (void*)s_RequestCurrentStats },
    { "SteamAPI_ISteamFriends_GetUserRestrictions", (void*)s_GetUserRestrictions },
    { "SteamAPI_ISteamFriends_SetPersonaName", (void*)s_SetPersonaName },
    { "SteamAPI_ISteamUtils_IsSteamRunningOnSteamDeck", (void*)s_false },
    { "SteamAPI_CheckCallbackRegistered_t", (void*)s_false },
};

void* y0_steam_override(const char* name) {
    static const char pre[] = "SteamAPI_ISteamClient_GetISteam";
    if (strncmp(name, pre, sizeof pre - 1)) return NULL;
    const char* t = name + sizeof pre - 1;
    return strcmp(t, "Utils") && strcmp(t, "GenericInterface") ? (void*)s_generic : NULL;
}

void* y0_steam_shim(const char* name) {
    for (size_t i = 0; i < sizeof shims / sizeof *shims; i++)
        if (!strcmp(shims[i].name, name)) return shims[i].fn;
    return NULL;
}
