#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#ifdef __MINGW32__
void* memset(void* d, int v, size_t n) { volatile unsigned char* p = d; while (n--) *p++ = (unsigned char)v; return d; }
void __main(void) {}
int main(void);
void mainCRTStartup(void) { ExitProcess((UINT)main()); }
#endif

__declspec(dllimport) int dll_value;
__declspec(dllimport) int add(int, int);
__declspec(dllimport) int counter(void);
__declspec(dllimport) int attach_count(void);
__declspec(dllimport) int thread_count(void);
__declspec(dllimport) int call_back(int (*)(int), int);
__declspec(dllimport) const char* message(void);
__declspec(dllimport) const char* own_path(void);
__declspec(dllimport) HMODULE exe_handle(void);

static HANDLE lg;
static void L(const char* fmt, ...) {
    char b[1100];
    va_list ap;
    va_start(ap, fmt);
    int n = wvsprintfA(b, fmt, ap);
    va_end(ap);
    if (n < 0) n = 0;
    b[n++] = '\n';
    DWORD w;
    WriteFile(lg, b, (DWORD)n, &w, NULL);
}
static int triple(int v) { return v * 3; }
static DWORD WINAPI worker(LPVOID p) { return 0; }
static const char* base_name(const char* p) { const char* r = p; for (; *p; p++) if (*p == '\\' || *p == '/') r = p + 1; return r; }

int main(void) {
    lg = CreateFileA("m32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    L("== imports");
    L("add %d", add(2, 40));
    int k1 = counter(), k2 = counter();
    L("counter %d %d", k1, k2);
    L("data export %d", dll_value);
    dll_value = 7;
    L("data write seen %d", add(dll_value, 0));
    L("attach %d", attach_count());
    L("callback %d", call_back(triple, 5));
    L("message '%s'", message());
    L("own path '%s'", base_name(own_path()));
    L("exe handle same %d", exe_handle() == GetModuleHandleA(NULL));
    L("== modules");
    HMODULE h = GetModuleHandleA("m32dll.dll");
    L("handle %d no ext %d case %d", h != NULL, GetModuleHandleA("m32dll") == h, GetModuleHandleA("M32DLL.DLL") == h);
    L("handle is base %d mz %d", ((ULONG_PTR)h & 0xffff) == 0, h && *(WORD*)h == 0x5a4d);
    char p[MAX_PATH];
    DWORD n = GetModuleFileNameA(h, p, MAX_PATH);
    L("filename %d '%s'", n > 0, base_name(p));
    FARPROC f = GetProcAddress(h, "add");
    L("getproc add %d same %d", f != NULL, f == (FARPROC)add);
    L("call via getproc %d", ((int (*)(int, int))f)(10, 20));
    f = GetProcAddress(h, MAKEINTRESOURCEA(20));
    L("getproc ordinal %d", f ? ((int (*)(void))f)() : -1);
    SetLastError(0);
    L("getproc missing %d err %lu", GetProcAddress(h, "nope") != NULL, GetLastError());
    L("loadlibrary same %d", LoadLibraryA("m32dll.dll") == h);
    L("attach after load %d", attach_count());
    L("free %d", FreeLibrary(h));
    L("still loaded %d", GetModuleHandleA("m32dll.dll") == h);
    HANDLE t = CreateThread(NULL, 0, worker, NULL, 0, NULL);
    WaitForSingleObject(t, INFINITE);
    CloseHandle(t);
    L("thread attach %d", thread_count());
    L("== dynamic");
    L("dyn before %d", GetModuleHandleA("m32dyn.dll") != NULL);
    HMODULE d = LoadLibraryA("m32dyn.dll");
    L("dyn load %d", d != NULL);
    int (*att)(void) = (int (*)(void))GetProcAddress(d, "dyn_attaches");
    int (*sq)(int) = (int (*)(int))GetProcAddress(d, "dyn_square");
    L("dyn attaches %d square %d", att ? att() : -1, sq ? sq(9) : -1);
    L("dyn load again %d attaches %d", LoadLibraryA("m32dyn.dll") == d, att ? att() : -1);
    L("dyn free %d %d", FreeLibrary(d), FreeLibrary(d));
    SetLastError(0);
    L("missing dll %d err %lu", LoadLibraryA("no_such_dll_here.dll") != NULL, GetLastError());
    L("== done");
    CloseHandle(lg);
    return 0;
}
