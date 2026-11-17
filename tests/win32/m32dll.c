#define WIN32_LEAN_AND_MEAN
#include <windows.h>

__declspec(dllexport) int dll_value = 42;
static int attaches, detaches, threads, counter_v;
static char path[MAX_PATH];

BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r) {
    if (why == DLL_PROCESS_ATTACH) { attaches++; GetModuleFileNameA(h, path, MAX_PATH); }
    if (why == DLL_PROCESS_DETACH) detaches++;
    if (why == DLL_THREAD_ATTACH) threads++;
    return TRUE;
}
#ifdef __MINGW32__
BOOL WINAPI DllMainCRTStartup(HINSTANCE h, DWORD why, LPVOID r) { return DllMain(h, why, r); }
#endif
__declspec(dllexport) int add(int a, int b) { return a + b; }
__declspec(dllexport) int counter(void) { return ++counter_v; }
__declspec(dllexport) int attach_count(void) { return attaches; }
__declspec(dllexport) int thread_count(void) { return threads; }
__declspec(dllexport) int call_back(int (*fn)(int), int v) { return fn(v) * 2; }
__declspec(dllexport) const char* message(void) { return "from dll"; }
__declspec(dllexport) const char* own_path(void) { return path; }
__declspec(dllexport) HMODULE exe_handle(void) { return GetModuleHandleA(NULL); }
__declspec(dllexport) int by_ordinal(void) { return 77; }
