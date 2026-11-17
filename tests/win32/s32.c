#include <windows.h>

static HANDLE lg;
static void L(const char* fmt, ...) {
    char b[512];
    va_list ap;
    va_start(ap, fmt);
    int n = wvsprintfA(b, fmt, ap);
    va_end(ap);
    b[n++] = '\n';
    DWORD w;
    WriteFile(lg, b, (DWORD)n, &w, NULL);
}
static volatile int sink;
__declspec(noinline) static void poke(volatile int* p, int v) { *p = v; }
__declspec(noinline) static int peek(volatile int* p) { return *p; }
__declspec(noinline) static int deeper(volatile int* p, int n) { int r = n ? deeper(p, n - 1) + 1 : peek(p); sink = r; return r; }
static int filter(DWORD code, DWORD want, int* seen) { *seen = (int)code; return code == want ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH; }

int main(void) {
    lg = CreateFileA("s32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    L("== callee faults");
    int* ro = VirtualAlloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READONLY);
    int seen = 0, caught = 0, locals = 1234;
    __try { poke(ro, 1); } __except (filter(GetExceptionCode(), EXCEPTION_ACCESS_VIOLATION, &seen)) { caught = 1; }
    L("write in callee caught %d code %lx locals %d", caught, (unsigned long)seen, locals);
    caught = 0;
    __try { deeper((volatile int*)8, 6); } __except (filter(GetExceptionCode(), EXCEPTION_ACCESS_VIOLATION, &seen)) { caught = 1; }
    L("null read 7 frames down caught %d", caught);
    caught = 0;
    __try { __try { poke(ro, 2); } __except (filter(GetExceptionCode(), EXCEPTION_INT_DIVIDE_BY_ZERO, &seen)) { caught = 2; } }
    __except (EXCEPTION_EXECUTE_HANDLER) { caught = 1; }
    L("inner filter declined outer caught %d", caught);
    int fin = 0;
    __try { __try { poke(ro, 3); } __finally { fin = 1; } } __except (EXCEPTION_EXECUTE_HANDLER) { caught = 3; }
    L("finally ran %d caught %d", fin, caught);
    DWORD old;
    VirtualProtect(ro, 4096, PAGE_READWRITE, &old);
    poke(ro, 5);
    L("after unprotect %d", peek(ro));
    L("== done");
    CloseHandle(lg);
    return 0;
}
