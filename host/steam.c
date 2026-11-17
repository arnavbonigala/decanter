#include <dlfcn.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

extern void* y0_steam_handle;

static bool s_Init(void) {
    bool (*f)(void) = dlsym(y0_steam_handle, "SteamAPI_InitSafe");
    return f && f();
}
static int s_false(void) { return 0; }
static bool s_RequestCurrentStats(void* self) { (void)self; return true; }
static uint32_t s_GetUserRestrictions(void* self) { (void)self; return 0; }
static uint64_t s_SetPersonaName(void* self, const char* n) { (void)self; (void)n; return 0; }

static const struct { const char* name; void* fn; } shims[] = {
    { "SteamAPI_Init", (void*)s_Init },
    { "SteamAPI_ISteamUserStats_RequestCurrentStats", (void*)s_RequestCurrentStats },
    { "SteamAPI_ISteamFriends_GetUserRestrictions", (void*)s_GetUserRestrictions },
    { "SteamAPI_ISteamFriends_SetPersonaName", (void*)s_SetPersonaName },
    { "SteamAPI_ISteamUtils_IsSteamRunningOnSteamDeck", (void*)s_false },
    { "SteamAPI_CheckCallbackRegistered_t", (void*)s_false },
};

void* y0_steam_shim(const char* name) {
    for (size_t i = 0; i < sizeof shims / sizeof *shims; i++)
        if (!strcmp(shims[i].name, name)) return shims[i].fn;
    return NULL;
}
