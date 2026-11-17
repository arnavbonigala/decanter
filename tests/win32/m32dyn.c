#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static int attaches;
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r) {
    if (why == DLL_PROCESS_ATTACH) attaches++;
    return TRUE;
}
#ifdef __MINGW32__
BOOL WINAPI DllMainCRTStartup(HINSTANCE h, DWORD why, LPVOID r) { return DllMain(h, why, r); }
#endif
__declspec(dllexport) int dyn_attaches(void) { return attaches; }
__declspec(dllexport) int dyn_square(int x) { return x * x; }
