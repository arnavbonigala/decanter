#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <intrin.h>
#include <limits.h>

static HANDLE lg;
static void L(const char* fmt, ...) {
    char b[1024];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(b, sizeof b - 2, fmt, ap);
    va_end(ap);
    if (n < 0) n = 0;
    if (n > (int)sizeof b - 2) n = (int)sizeof b - 2;
    b[n++] = '\n';
    DWORD w;
    WriteFile(lg, b, (DWORD)n, &w, NULL);
}
#define E() GetLastError()

static void test_files(void) {
    char buf[64];
    DWORD n;
    L("mkdir %d", CreateDirectoryA("t", NULL));
    L("mkdir again %d err %lu", CreateDirectoryA("t", NULL), E());
    L("mkdir missing parent %d err %lu", CreateDirectoryA("nope\\x", NULL), E());
    HANDLE h = CreateFileA("t\\a.txt", GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    L("create new %d", h != INVALID_HANDLE_VALUE);
    HANDLE h2 = CreateFileA("t\\a.txt", GENERIC_READ, FILE_SHARE_READ, NULL, CREATE_NEW, 0, NULL);
    L("create new again %d err %lu", h2 != INVALID_HANDLE_VALUE, E());
    h2 = CreateFileA("t\\a.txt", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    L("open while exclusive %d err %lu", h2 != INVALID_HANDLE_VALUE, E());
    if (h2 != INVALID_HANDLE_VALUE) CloseHandle(h2);
    L("write %d n %lu", WriteFile(h, "0123456789", 10, &n, NULL), n);
    L("seek %lu", SetFilePointer(h, 3, NULL, FILE_BEGIN));
    memset(buf, 0, sizeof buf);
    L("read %d n %lu '%s'", ReadFile(h, buf, 4, &n, NULL), n, buf);
    LARGE_INTEGER li, pos;
    li.QuadPart = -2;
    L("seek cur -2 %d", SetFilePointerEx(h, li, &pos, FILE_CURRENT));
    L("pos %lld", pos.QuadPart);
    L("seek before start %lu err %lu", SetFilePointer(h, -100, NULL, FILE_BEGIN), E());
    li.QuadPart = 0;
    SetFilePointerEx(h, li, &pos, FILE_END);
    L("end pos %lld", pos.QuadPart);
    L("read at eof %d n %lu", ReadFile(h, buf, 4, &n, NULL), n);
    li.QuadPart = 20;
    SetFilePointerEx(h, li, NULL, FILE_BEGIN);
    L("set eof %d", SetEndOfFile(h));
    GetFileSizeEx(h, &li);
    L("size after extend %lld", li.QuadPart);
    SetFilePointer(h, 12, NULL, FILE_BEGIN);
    memset(buf, 'x', 8);
    ReadFile(h, buf, 8, &n, NULL);
    L("extended bytes zero %d n %lu", buf[0] == 0 && buf[7] == 0, n);
    OVERLAPPED ov = { 0 };
    ov.Offset = 5;
    memset(buf, 0, sizeof buf);
    L("overlapped read %d n %lu '%.3s'", ReadFile(h, buf, 3, &n, &ov), n, buf);
    SetFilePointer(h, 2, NULL, FILE_BEGIN);
    L("truncate %d", SetEndOfFile(h));
    L("size %lu", GetFileSize(h, NULL));
    BY_HANDLE_FILE_INFORMATION bi;
    L("info %d attrs %lx links %lu size %lu", GetFileInformationByHandle(h, &bi), bi.dwFileAttributes, bi.nNumberOfLinks, bi.nFileSizeLow);
    L("filetype %lu", GetFileType(h));
    CloseHandle(h);
    h = CreateFileA("t\\a.txt", GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0, NULL);
    L("open always existing %d err %lu", h != INVALID_HANDLE_VALUE, E());
    CloseHandle(h);
    h = CreateFileA("t\\b.txt", GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0, NULL);
    L("open always new %d err %lu", h != INVALID_HANDLE_VALUE, E());
    WriteFile(h, "hello", 5, &n, NULL);
    CloseHandle(h);
    h = CreateFileA("t\\b.txt", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    L("create always existing %d err %lu size %lu", h != INVALID_HANDLE_VALUE, E(), GetFileSize(h, NULL));
    CloseHandle(h);
    h = CreateFileA("t\\b.txt", GENERIC_WRITE, 0, NULL, TRUNCATE_EXISTING, 0, NULL);
    L("truncate existing %d", h != INVALID_HANDLE_VALUE);
    CloseHandle(h);
    h = CreateFileA("t\\missing.txt", GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    L("open missing %d err %lu", h != INVALID_HANDLE_VALUE, E());
    h = CreateFileA("t\\nodir\\missing.txt", GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    L("open missing dir %d err %lu", h != INVALID_HANDLE_VALUE, E());
    h = CreateFileA("t\\Case.Txt", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    WriteFile(h, "case", 4, &n, NULL);
    CloseHandle(h);
    h = CreateFileA("T\\CASE.TXT", GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    L("case insensitive open %d", h != INVALID_HANDLE_VALUE);
    CloseHandle(h);
    h = CreateFileA("t/b.txt", GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    L("forward slash open %d", h != INVALID_HANDLE_VALUE);
    CloseHandle(h);
    h = CreateFileA(".\\t\\..\\t\\b.txt", GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    L("dotdot open %d", h != INVALID_HANDLE_VALUE);
    CloseHandle(h);
    h = CreateFileA("t\\b.txt.", GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    L("trailing dot open %d", h != INVALID_HANDLE_VALUE);
    CloseHandle(h);
    h = CreateFileA("t\\a.txt", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    h2 = CreateFileA("t\\a.txt", GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    L("share read then write %d err %lu", h2 != INVALID_HANDLE_VALUE, E());
    if (h2 != INVALID_HANDLE_VALUE) CloseHandle(h2);
    h2 = CreateFileA("t\\a.txt", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    L("share read then read %d", h2 != INVALID_HANDLE_VALUE);
    CloseHandle(h2);
    CloseHandle(h);
    L("attrs file %lx", GetFileAttributesA("t\\a.txt"));
    L("attrs dir %lx", GetFileAttributesA("t"));
    L("attrs missing %lx err %lu", GetFileAttributesA("t\\zz"), E());
    L("attrs missing dir %lx err %lu", GetFileAttributesA("zz\\zz"), E());
    L("set readonly %d", SetFileAttributesA("t\\b.txt", FILE_ATTRIBUTE_READONLY));
    L("attrs ro %lx", GetFileAttributesA("t\\b.txt"));
    h = CreateFileA("t\\b.txt", GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    L("open ro for write %d err %lu", h != INVALID_HANDLE_VALUE, E());
    L("delete ro %d err %lu", DeleteFileA("t\\b.txt"), E());
    SetFileAttributesA("t\\b.txt", FILE_ATTRIBUTE_NORMAL);
    WIN32_FILE_ATTRIBUTE_DATA ad;
    L("attr ex %d attrs %lx size %lu", GetFileAttributesExA("t\\Case.txt", GetFileExInfoStandard, &ad), ad.dwFileAttributes, ad.nFileSizeLow);
    CreateDirectoryA("t\\sub", NULL);
    CreateDirectoryA("t\\Zeta", NULL);
    h = CreateFileA("t\\_under", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    CloseHandle(h);
    h = CreateFileA("t\\a.txt.bak", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    CloseHandle(h);
    WIN32_FIND_DATAA fd;
    HANDLE f = FindFirstFileA("t\\*", &fd);
    char list[512] = "";
    if (f != INVALID_HANDLE_VALUE) {
        do { strcat(list, fd.cFileName); strcat(list, (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? "/ " : " "); } while (FindNextFileA(f, &fd));
        L("find next end err %lu", E());
        FindClose(f);
    }
    L("find all: %s", list);
    list[0] = 0;
    f = FindFirstFileA("t\\*.txt", &fd);
    if (f != INVALID_HANDLE_VALUE) {
        do { strcat(list, fd.cFileName); strcat(list, " "); } while (FindNextFileA(f, &fd));
        FindClose(f);
    }
    L("find *.txt: %s", list);
    list[0] = 0;
    f = FindFirstFileA("t\\?.txt", &fd);
    if (f != INVALID_HANDLE_VALUE) {
        do { strcat(list, fd.cFileName); strcat(list, " "); } while (FindNextFileA(f, &fd));
        FindClose(f);
    }
    L("find ?.txt: %s", list);
    f = FindFirstFileA("t\\nomatch*", &fd);
    L("find nomatch %d err %lu", f != INVALID_HANDLE_VALUE, E());
    f = FindFirstFileA("t\\a.txt", &fd);
    L("find exact %d name %s size %lu", f != INVALID_HANDLE_VALUE, fd.cFileName, fd.nFileSizeLow);
    FindClose(f);
    WIN32_FIND_DATAW fw;
    f = FindFirstFileW(L"t\\*.TXT", &fw);
    int cnt = 0;
    if (f != INVALID_HANDLE_VALUE) { do cnt++; while (FindNextFileW(f, &fw)); FindClose(f); }
    L("findW *.TXT count %d", cnt);
    L("copy %d", CopyFileA("t\\a.txt", "t\\c.txt", TRUE));
    L("copy exists %d err %lu", CopyFileA("t\\a.txt", "t\\c.txt", TRUE), E());
    L("copy overwrite %d", CopyFileA("t\\Case.txt", "t\\c.txt", FALSE));
    L("c size %lu", (GetFileAttributesExA("t\\c.txt", GetFileExInfoStandard, &ad), ad.nFileSizeLow));
    L("move %d", MoveFileA("t\\c.txt", "t\\d.txt"));
    L("move onto existing %d err %lu", MoveFileA("t\\d.txt", "t\\a.txt"), E());
    L("moveex replace %d", MoveFileExA("t\\d.txt", "t\\a.txt", MOVEFILE_REPLACE_EXISTING));
    L("a size %lu", (GetFileAttributesExA("t\\a.txt", GetFileExInfoStandard, &ad), ad.nFileSizeLow));
    L("move dir %d", MoveFileA("t\\sub", "t\\sub2"));
    L("delete missing %d err %lu", DeleteFileA("t\\nothere"), E());
    L("rmdir nonempty %d err %lu", RemoveDirectoryA("t"), E());
    L("rmdir %d", RemoveDirectoryA("t\\sub2"));
    L("delete dir as file %d err %lu", DeleteFileA("t\\Zeta"), E());
    h = CreateFileA("t\\tmp.del", GENERIC_WRITE, FILE_SHARE_DELETE, NULL, CREATE_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, NULL);
    L("delete on close exists before %d", GetFileAttributesA("t\\tmp.del") != INVALID_FILE_ATTRIBUTES);
    CloseHandle(h);
    L("delete on close exists after %d", GetFileAttributesA("t\\tmp.del") != INVALID_FILE_ATTRIBUTES);
    h = CreateFileW(L"t\\\x65e5\x672c\x8a9e.txt", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    L("unicode create %d", h != INVALID_HANDLE_VALUE);
    WriteFile(h, "jp", 2, &n, NULL);
    CloseHandle(h);
    f = FindFirstFileW(L"t\\\x65e5*", &fw);
    L("unicode find %d match %d", f != INVALID_HANDLE_VALUE, f != INVALID_HANDLE_VALUE && !wcscmp(fw.cFileName, L"\x65e5\x672c\x8a9e.txt"));
    if (f != INVALID_HANDLE_VALUE) FindClose(f);
    char full[MAX_PATH], cwd[MAX_PATH], *part = NULL;
    GetCurrentDirectoryA(MAX_PATH, cwd);
    DWORD fl = GetFullPathNameA("t\\..\\t\\.\\a.txt", MAX_PATH, full, &part);
    L("fullpath rel ok %d tail '%s' part '%s' len ok %d", !_strnicmp(full, cwd, strlen(cwd)), full + strlen(cwd), part ? part : "(null)", fl == strlen(full));
    GetFullPathNameA("C:\\a\\b\\..\\c/d.txt", MAX_PATH, full, &part);
    L("fullpath abs '%s' part '%s'", full, part);
    GetFullPathNameA("C:\\a\\b\\", MAX_PATH, full, &part);
    L("fullpath dir '%s' part %s", full, part ? part : "(null)");
    L("cwd has drive %d", cwd[1] == ':' && cwd[2] == '\\');
    L("setcwd %d", SetCurrentDirectoryA("t"));
    L("relative after cd %lx", GetFileAttributesA("a.txt"));
    SetCurrentDirectoryA("..");
    h = CreateFileA("t\\map.bin", GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    HANDLE m = CreateFileMappingA(h, NULL, PAGE_READWRITE, 0, 8192, NULL);
    L("mapping %d size %lu", m != NULL, GetFileSize(h, NULL));
    char* v = MapViewOfFile(m, FILE_MAP_ALL_ACCESS, 0, 4096, 4096);
    L("view unaligned offset %d err %lu", v != NULL, E());
    v = MapViewOfFile(m, FILE_MAP_ALL_ACCESS, 0, 0, 0);
    L("view %d", v != NULL);
    if (v) { memcpy(v + 4096, "MAPPED", 6); FlushViewOfFile(v, 0); UnmapViewOfFile(v); }
    CloseHandle(m);
    SetFilePointer(h, 4096, NULL, FILE_BEGIN);
    memset(buf, 0, sizeof buf);
    ReadFile(h, buf, 6, &n, NULL);
    L("mapped write visible '%s'", buf);
    CloseHandle(h);
    m = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, 65536, "Local\\y0map");
    L("named anon mapping %d err %lu", m != NULL, E());
    HANDLE m2 = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, 65536, "Local\\y0map");
    L("named anon mapping again %d err %lu", m2 != NULL, E());
    char* v1 = MapViewOfFile(m, FILE_MAP_ALL_ACCESS, 0, 0, 0);
    char* v2 = MapViewOfFile(m2, FILE_MAP_READ, 0, 0, 0);
    if (v1 && v2) { v1[100] = 42; L("shared views %d distinct %d zero %d", v2[100], v1 != v2, v1[0]); }
    UnmapViewOfFile(v1);
    UnmapViewOfFile(v2);
    CloseHandle(m);
    CloseHandle(m2);
    h = CreateFileA("t\\a.txt", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    FILETIME c1, a1, w1;
    L("filetime %d order ok %d", GetFileTime(h, &c1, &a1, &w1), CompareFileTime(&w1, &c1) >= 0);
    FILETIME setw = { 0x12345678, 0x01d00000 };
    CloseHandle(h);
    h = CreateFileA("t\\a.txt", FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    L("set filetime %d", SetFileTime(h, NULL, NULL, &setw));
    CloseHandle(h);
    GetFileAttributesExA("t\\a.txt", GetFileExInfoStandard, &ad);
    L("filetime roundtrip %lx %lx", ad.ftLastWriteTime.dwHighDateTime, ad.ftLastWriteTime.dwLowDateTime);
    char tmp[MAX_PATH];
    DWORD tl = GetTempPathA(MAX_PATH, tmp);
    L("temp path ends with slash %d len ok %d", tmp[tl - 1] == '\\', tl == strlen(tmp));
    char tname[MAX_PATH];
    L("tempfilename %u", GetTempFileNameA("t", "y0", 0x1234, tname));
    L("tempfilename name tail '%s'", strrchr(tname, '\\') + 1);
    L("drive type %u", GetDriveTypeA("C:\\"));
    L("logical drives has C %d", (GetLogicalDrives() >> 2) & 1);
    ULARGE_INTEGER fa, tot, fr;
    L("free space %d nonzero %d", GetDiskFreeSpaceExA("C:\\", &fa, &tot, &fr), tot.QuadPart > 0);
    HANDLE rp, wp;
    L("pipe %d", CreatePipe(&rp, &wp, NULL, 0));
    WriteFile(wp, "pipe!", 5, &n, NULL);
    DWORD avail = 0;
    PeekNamedPipe(rp, NULL, 0, NULL, &avail, NULL);
    memset(buf, 0, sizeof buf);
    ReadFile(rp, buf, 5, &n, NULL);
    L("pipe avail %lu read '%s' type %lu", avail, buf, GetFileType(rp));
    CloseHandle(wp);
    L("pipe read after close %d err %lu", ReadFile(rp, buf, 5, &n, NULL), E());
    CloseHandle(rp);
    L("close invalid %d err %lu", CloseHandle((HANDLE)(ULONG_PTR)0x123456), E());
    HANDLE dup;
    h = CreateFileA("t\\a.txt", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    L("duplicate %d", DuplicateHandle(GetCurrentProcess(), h, GetCurrentProcess(), &dup, 0, FALSE, DUPLICATE_SAME_ACCESS));
    CloseHandle(h);
    SetFilePointer(dup, 0, NULL, FILE_BEGIN);
    memset(buf, 0, sizeof buf);
    L("read via dup %d '%.4s'", ReadFile(dup, buf, 4, &n, NULL), buf);
    CloseHandle(dup);
    const char* rm[] = { "t\\a.txt", "t\\b.txt", "t\\Case.txt", "t\\_under", "t\\a.txt.bak", "t\\map.bin", "t\\y01234.tmp" };
    for (int i = 0; i < 7; i++) DeleteFileA(rm[i]);
    DeleteFileW(L"t\\\x65e5\x672c\x8a9e.txt");
    RemoveDirectoryA("t\\Zeta");
    L("cleanup rmdir %d", RemoveDirectoryA("t"));
}

static void test_memory(void) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    L("page %lu gran %lu arch %u procs>0 %d minaddr %p", si.dwPageSize, si.dwAllocationGranularity, si.wProcessorArchitecture, si.dwNumberOfProcessors > 0, si.lpMinimumApplicationAddress);
    char* r = VirtualAlloc(NULL, 1 << 20, MEM_RESERVE, PAGE_NOACCESS);
    L("reserve %d aligned64k %d", r != NULL, ((ULONG_PTR)r & 0xffff) == 0);
    MEMORY_BASIC_INFORMATION mi;
    VirtualQuery(r, &mi, sizeof mi);
    L("query reserved state %lx protect %lx type %lx size %zx allocprot %lx", mi.State, mi.Protect, mi.Type, mi.RegionSize, mi.AllocationProtect);
    char* c = VirtualAlloc(r + 8192, 4096, MEM_COMMIT, PAGE_READWRITE);
    L("commit inside %d same %d", c != NULL, c == r + 8192);
    VirtualQuery(r + 8192, &mi, sizeof mi);
    L("query committed state %lx protect %lx size %zx base ok %d", mi.State, mi.Protect, mi.RegionSize, mi.AllocationBase == r);
    VirtualQuery(r + 12288, &mi, sizeof mi);
    L("query after committed state %lx size %zx", mi.State, mi.RegionSize);
    L("committed is zero %d", c[0] == 0 && c[4095] == 0);
    c[0] = 1;
    DWORD old;
    L("protect %d old %lx", VirtualProtect(c, 4096, PAGE_READONLY, &old), old);
    VirtualQuery(c, &mi, sizeof mi);
    L("protect now %lx", mi.Protect);
    int faulted = 0;
    __try { c[1] = 2; } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { faulted = 1; }
    L("write to readonly faulted %d", faulted);
    VirtualProtect(c, 4096, PAGE_READWRITE, &old);
    L("protect back old %lx", old);
    L("protect uncommitted %d err %lu", VirtualProtect(r, 4096, PAGE_READWRITE, &old), E());
    L("decommit %d", VirtualFree(c, 4096, MEM_DECOMMIT));
    VirtualQuery(c, &mi, sizeof mi);
    L("after decommit state %lx", mi.State);
    L("release wrong size %d err %lu", VirtualFree(r, 4096, MEM_RELEASE), E());
    L("release %d", VirtualFree(r, 0, MEM_RELEASE));
    VirtualQuery(r, &mi, sizeof mi);
    L("after release state %lx", mi.State);
    char* rc = VirtualAlloc(NULL, 100, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    VirtualQuery(rc, &mi, sizeof mi);
    L("small alloc size %zx protect %lx", mi.RegionSize, mi.Protect);
    VirtualFree(rc, 0, MEM_RELEASE);
    char* fixed = VirtualAlloc((void*)0x200000000ull, 65536, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    L("alloc at address %d", fixed == (void*)0x200000000ull);
    char* fixed2 = VirtualAlloc((void*)0x200000000ull, 65536, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    L("alloc at taken address %d err %lu", fixed2 != NULL, E());
    VirtualFree(fixed, 0, MEM_RELEASE);
    L("bad protect %d err %lu", VirtualAlloc(NULL, 4096, MEM_COMMIT, 0x12345) != NULL, E());
    L("zero size %d err %lu", VirtualAlloc(NULL, 0, MEM_COMMIT, PAGE_READWRITE) != NULL, E());
    HANDLE hp = GetProcessHeap();
    char* a = HeapAlloc(hp, HEAP_ZERO_MEMORY, 100);
    L("heap zero %d size %zu aligned16 %d", a[0] == 0 && a[99] == 0, HeapSize(hp, 0, a), ((ULONG_PTR)a & 15) == 0);
    a = HeapReAlloc(hp, HEAP_ZERO_MEMORY, a, 200);
    L("realloc zero tail %d size %zu", a[150] == 0, HeapSize(hp, 0, a));
    char* inpl = HeapReAlloc(hp, HEAP_REALLOC_IN_PLACE_ONLY, a, 100000);
    L("realloc in place grow %d", inpl != NULL);
    L("heap free %d", HeapFree(hp, 0, a));
    L("heap free null %d", HeapFree(hp, 0, NULL));
    HANDLE priv = HeapCreate(0, 0, 0);
    L("heapcreate %d", priv != NULL);
    void* pa = HeapAlloc(priv, 0, 64);
    L("private alloc %d validate %d", pa != NULL, HeapValidate(priv, 0, NULL));
    L("heapdestroy %d", HeapDestroy(priv));
    HANDLE small = HeapCreate(0, 4096, 8192);
    void* big = HeapAlloc(small, 0, 1 << 20);
    L("fixed heap over max %d", big != NULL);
    HeapDestroy(small);
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, 64);
    char* gp = GlobalLock(g);
    L("global moveable lock %d zero %d size %zu flags %x", gp != NULL, gp[63] == 0, GlobalSize(g), GlobalFlags(g));
    GlobalUnlock(g);
    L("global free %d", GlobalFree(g) == NULL);
    HLOCAL lo = LocalAlloc(LPTR, 32);
    L("local %d size %zu", lo != NULL, LocalSize(lo));
    L("local free %d", LocalFree(lo) == NULL);
    MEMORYSTATUSEX ms = { sizeof ms };
    L("memstatus %d total>1G %d", GlobalMemoryStatusEx(&ms), ms.ullTotalPhys > (1ull << 30));
}

static volatile LONG counter;
static DWORD WINAPI add_thread(void* p) {
    for (int i = 0; i < 100000; i++) InterlockedIncrement(&counter);
    return (DWORD)(ULONG_PTR)p;
}
static DWORD WINAPI wait_thread(void* p) { WaitForSingleObject((HANDLE)p, INFINITE); return 7; }
static HANDLE mtx;
static DWORD WINAPI mutex_abandon(void* p) { (void)p; WaitForSingleObject(mtx, INFINITE); return 0; }
static DWORD tls_idx, fls_idx;
static volatile LONG fls_cb_count;
static void WINAPI fls_cb(void* v) { if (v) InterlockedIncrement(&fls_cb_count); }
static DWORD WINAPI tls_thread(void* p) {
    (void)p;
    LPVOID before = TlsGetValue(tls_idx);
    TlsSetValue(tls_idx, (void*)0x55);
    FlsSetValue(fls_idx, (void*)0x66);
    return before == NULL && TlsGetValue(tls_idx) == (void*)0x55;
}
static int apc_hits;
static void CALLBACK apc(ULONG_PTR v) { apc_hits += (int)v; }
static CRITICAL_SECTION cs;
static CONDITION_VARIABLE cv;
static int cv_ready;
static DWORD WINAPI cv_thread(void* p) {
    (void)p;
    Sleep(20);
    EnterCriticalSection(&cs);
    cv_ready = 1;
    LeaveCriticalSection(&cs);
    WakeConditionVariable(&cv);
    return 0;
}
static INIT_ONCE once = INIT_ONCE_STATIC_INIT;
static int once_calls;
static BOOL CALLBACK once_fn(PINIT_ONCE io, void* p, void** ctx) { (void)io; (void)p; once_calls++; *ctx = (void*)0x10; return TRUE; }
static volatile LONG work_count;
static void CALLBACK tp_work(PTP_CALLBACK_INSTANCE i, void* p, PTP_WORK w) { (void)i; (void)w; InterlockedAdd(&work_count, (LONG)(ULONG_PTR)p); }
static DWORD WINAPI qwi(void* p) { InterlockedAdd(&work_count, (LONG)(ULONG_PTR)p); return 0; }
static HANDLE timer_ev;
static volatile LONG timer_hits;
static void CALLBACK tq_cb(void* p, BOOLEAN fired) { (void)p; if (fired && InterlockedIncrement(&timer_hits) == 3) SetEvent(timer_ev); }
static volatile LONG wait_addr_val;
static DWORD WINAPI wake_addr(void* p) { (void)p; Sleep(20); wait_addr_val = 1; WakeByAddressSingle((void*)&wait_addr_val); return 0; }

static void test_sync(void) {
    HANDLE th[4];
    for (int i = 0; i < 4; i++) th[i] = CreateThread(NULL, 0, add_thread, (void*)(ULONG_PTR)(i + 10), 0, NULL);
    L("wait all %lu", WaitForMultipleObjects(4, th, TRUE, 10000));
    DWORD code;
    GetExitCodeThread(th[2], &code);
    L("counter %ld exit code %lu", counter, code);
    for (int i = 0; i < 4; i++) CloseHandle(th[i]);
    HANDLE ev = CreateEventA(NULL, TRUE, FALSE, NULL);
    HANDLE t = CreateThread(NULL, 0, wait_thread, ev, CREATE_SUSPENDED, NULL);
    GetExitCodeThread(t, &code);
    L("suspended exit code %lu", code);
    L("resume prev %lu", ResumeThread(t));
    L("wait thread timeout %lu", WaitForSingleObject(t, 30));
    SetEvent(ev);
    L("wait thread %lu", WaitForSingleObject(t, 5000));
    GetExitCodeThread(t, &code);
    L("thread exit %lu", code);
    CloseHandle(t);
    L("manual event still set %lu", WaitForSingleObject(ev, 0));
    ResetEvent(ev);
    L("after reset %lu", WaitForSingleObject(ev, 0));
    HANDLE ae = CreateEventA(NULL, FALSE, TRUE, NULL);
    L("auto event first %lu second %lu", WaitForSingleObject(ae, 0), WaitForSingleObject(ae, 0));
    HANDLE ne = CreateEventA(NULL, FALSE, FALSE, "y0test_event");
    L("named event err %lu", E());
    HANDLE ne2 = CreateEventA(NULL, FALSE, FALSE, "y0test_event");
    L("named event again err %lu", E());
    SetEvent(ne2);
    L("named shared %lu", WaitForSingleObject(ne, 0));
    HANDLE oe = OpenEventA(EVENT_ALL_ACCESS, FALSE, "y0test_event");
    L("open event %d", oe != NULL);
    HANDLE oe2 = OpenEventA(EVENT_ALL_ACCESS, FALSE, "y0test_nothere");
    L("open missing event %d err %lu", oe2 != NULL, E());
    CloseHandle(ne); CloseHandle(ne2); CloseHandle(oe);
    mtx = CreateMutexA(NULL, TRUE, NULL);
    L("mutex recursive %lu", WaitForSingleObject(mtx, 0));
    L("release1 %d release2 %d release3 %d err %lu", ReleaseMutex(mtx), ReleaseMutex(mtx), ReleaseMutex(mtx), E());
    t = CreateThread(NULL, 0, mutex_abandon, NULL, 0, NULL);
    WaitForSingleObject(t, 5000);
    CloseHandle(t);
    L("abandoned %lu", WaitForSingleObject(mtx, 1000));
    ReleaseMutex(mtx);
    HANDLE sem = CreateSemaphoreA(NULL, 1, 3, NULL);
    LONG prev = -1;
    L("sem release %d prev %ld", ReleaseSemaphore(sem, 2, &prev), prev);
    L("sem over max %d err %lu", ReleaseSemaphore(sem, 1, &prev), E());
    L("sem waits %lu %lu %lu %lu", WaitForSingleObject(sem, 0), WaitForSingleObject(sem, 0), WaitForSingleObject(sem, 0), WaitForSingleObject(sem, 0));
    HANDLE objs[3] = { CreateEventA(NULL, TRUE, FALSE, NULL), CreateEventA(NULL, TRUE, TRUE, NULL), CreateEventA(NULL, TRUE, TRUE, NULL) };
    L("wait any picks lowest %lu", WaitForMultipleObjects(3, objs, FALSE, 0));
    L("wait all not ready %lu", WaitForMultipleObjects(3, objs, TRUE, 0));
    SetEvent(objs[0]);
    L("wait all ready %lu", WaitForMultipleObjects(3, objs, TRUE, 0));
    L("wait invalid %lu err %lu", WaitForSingleObject((HANDLE)(ULONG_PTR)0x4444, 0), E());
    InitializeCriticalSection(&cs);
    EnterCriticalSection(&cs);
    L("cs try recursive %d", TryEnterCriticalSection(&cs));
    LeaveCriticalSection(&cs);
    InitializeConditionVariable(&cv);
    L("cv timeout %d err %lu", SleepConditionVariableCS(&cv, &cs, 10), E());
    t = CreateThread(NULL, 0, cv_thread, NULL, 0, NULL);
    while (!cv_ready) SleepConditionVariableCS(&cv, &cs, INFINITE);
    L("cv woke %d", cv_ready);
    LeaveCriticalSection(&cs);
    WaitForSingleObject(t, 5000);
    CloseHandle(t);
    SRWLOCK srw = SRWLOCK_INIT;
    AcquireSRWLockShared(&srw);
    L("srw shared+shared %d shared+excl %d", TryAcquireSRWLockShared(&srw), TryAcquireSRWLockExclusive(&srw));
    ReleaseSRWLockShared(&srw);
    ReleaseSRWLockShared(&srw);
    L("srw excl after release %d", TryAcquireSRWLockExclusive(&srw));
    ReleaseSRWLockExclusive(&srw);
    void* octx = NULL;
    InitOnceExecuteOnce(&once, once_fn, NULL, &octx);
    InitOnceExecuteOnce(&once, once_fn, NULL, &octx);
    L("init once calls %d ctx %p", once_calls, octx);
    tls_idx = TlsAlloc();
    fls_idx = FlsAlloc(fls_cb);
    TlsSetValue(tls_idx, (void*)0x11);
    t = CreateThread(NULL, 0, tls_thread, NULL, 0, NULL);
    WaitForSingleObject(t, 5000);
    GetExitCodeThread(t, &code);
    CloseHandle(t);
    L("tls isolated %lu main kept %d fls callbacks %ld", code, TlsGetValue(tls_idx) == (void*)0x11, fls_cb_count);
    L("tls free %d get freed err %lu", TlsFree(tls_idx), (TlsGetValue(tls_idx), E()));
    QueueUserAPC(apc, GetCurrentThread(), 5);
    QueueUserAPC(apc, GetCurrentThread(), 7);
    L("sleepex alertable %lu apc %d", SleepEx(1000, TRUE), apc_hits);
    PTP_WORK w = CreateThreadpoolWork(tp_work, (void*)3, NULL);
    for (int i = 0; i < 5; i++) SubmitThreadpoolWork(w);
    WaitForThreadpoolWorkCallbacks(w, FALSE);
    CloseThreadpoolWork(w);
    L("threadpool work %ld", work_count);
    work_count = 0;
    for (int i = 0; i < 4; i++) QueueUserWorkItem(qwi, (void*)(ULONG_PTR)(i + 1), WT_EXECUTEDEFAULT);
    for (int i = 0; i < 200 && work_count != 10; i++) Sleep(5);
    L("queueuserworkitem %ld", work_count);
    timer_ev = CreateEventA(NULL, TRUE, FALSE, NULL);
    HANDLE tq = NULL;
    L("timer queue timer %d", CreateTimerQueueTimer(&tq, NULL, tq_cb, NULL, 10, 10, 0));
    L("timer fired 3 %lu", WaitForSingleObject(timer_ev, 5000));
    DeleteTimerQueueTimer(NULL, tq, INVALID_HANDLE_VALUE);
    HANDLE wt = CreateWaitableTimerA(NULL, TRUE, NULL);
    LARGE_INTEGER due;
    due.QuadPart = -200000;
    SetWaitableTimer(wt, &due, 0, NULL, NULL, FALSE);
    L("waitable timer early %lu later %lu", WaitForSingleObject(wt, 0), WaitForSingleObject(wt, 5000));
    CloseHandle(wt);
    LONG cmp = 0;
    t = CreateThread(NULL, 0, wake_addr, NULL, 0, NULL);
    while (wait_addr_val == 0) WaitOnAddress((void*)&wait_addr_val, &cmp, sizeof cmp, INFINITE);
    L("wait on address woke %ld", wait_addr_val);
    WaitForSingleObject(t, 5000);
    CloseHandle(t);
    L("wait on address timeout %d err %lu", WaitOnAddress((void*)&wait_addr_val, (void*)&wait_addr_val, 4, 10), E());
    L("thread ids nonzero %d differ from pid %d", GetCurrentThreadId() != 0, GetCurrentThreadId() != GetCurrentProcessId());
    L("pseudo handles %p %p", GetCurrentProcess(), GetCurrentThread());
    L("thread priority %d set %d now %d", GetThreadPriority(GetCurrentThread()), SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL), GetThreadPriority(GetCurrentThread()));
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
    L("switch to thread %d", SwitchToThread() >= 0);
    SLIST_HEADER sl;
    InitializeSListHead(&sl);
    static SLIST_ENTRY items[3];
    for (int i = 0; i < 3; i++) InterlockedPushEntrySList(&sl, &items[i]);
    L("slist depth %u pop is last %d", QueryDepthSList(&sl), InterlockedPopEntrySList(&sl) == &items[2]);
}

static void test_strings(void) {
    WCHAR w[64];
    char a[64];
    int n = MultiByteToWideChar(CP_UTF8, 0, "h\xc3\xa9llo \xe2\x82\xac \xf0\x9f\x98\x80", -1, w, 64);
    L("utf8->w n %d chars %04x %04x %04x %04x", n, w[1], w[6], w[8], w[9]);
    n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, "a\xff" "b", -1, w, 64);
    L("utf8 invalid strict %d err %lu", n, E());
    n = MultiByteToWideChar(CP_UTF8, 0, "a\xff" "b\xc3", -1, w, 64);
    L("utf8 invalid lenient n %d %04x %04x %04x", n, w[1], w[2], w[3]);
    L("utf8 size query %d", MultiByteToWideChar(CP_UTF8, 0, "abc", 3, NULL, 0));
    L("utf8 too small %d err %lu", MultiByteToWideChar(CP_UTF8, 0, "abcdef", -1, w, 3), E());
    WCHAR src[] = { 0x48, 0xe9, 0x20ac, 0xd83d, 0xde00, 0x3042, 0 };
    n = WideCharToMultiByte(CP_UTF8, 0, src, -1, a, 64, NULL, NULL);
    L("w->utf8 n %d hex %02x%02x%02x%02x%02x%02x%02x", n, (BYTE)a[1], (BYTE)a[2], (BYTE)a[3], (BYTE)a[4], (BYTE)a[5], (BYTE)a[6], (BYTE)a[7]);
    WCHAR lone[] = { 0x41, 0xd800, 0x42, 0 };
    n = WideCharToMultiByte(CP_UTF8, 0, lone, -1, a, 64, NULL, NULL);
    L("lone surrogate n %d %02x%02x%02x", n, (BYTE)a[1], (BYTE)a[2], (BYTE)a[3]);
    BOOL used = FALSE;
    n = WideCharToMultiByte(1252, 0, src, -1, a, 64, "?", &used);
    L("w->1252 n %d '%s' used %d first %02x %02x", n, a, used, (BYTE)a[1], (BYTE)a[2]);
    n = MultiByteToWideChar(1252, 0, "\x80\x9f\xe9", 3, w, 64);
    L("1252->w %d %04x %04x %04x", n, w[0], w[1], w[2]);
    n = MultiByteToWideChar(CP_ACP, 0, "\x93q\x94", 3, w, 64);
    L("acp->w %d %04x %04x", n, w[0], w[2]);
    n = MultiByteToWideChar(932, 0, "\x82\xa0\x93\xfa", 4, w, 64);
    L("932->w %d %04x %04x", n, w[0], w[1]);
    n = WideCharToMultiByte(932, 0, L"\x3042\x65e5", 2, a, 64, NULL, NULL);
    L("w->932 %d %02x%02x%02x%02x", n, (BYTE)a[0], (BYTE)a[1], (BYTE)a[2], (BYTE)a[3]);
    L("acp %u oemcp %u valid 932 %d valid 12345 %d", GetACP(), GetOEMCP(), IsValidCodePage(932), IsValidCodePage(12345));
    CPINFO ci;
    L("cpinfo 932 %d maxchar %u lead0 %02x-%02x", GetCPInfo(932, &ci), ci.MaxCharSize, ci.LeadByte[0], ci.LeadByte[1]);
    L("cmp ci %d cs %d", CompareStringA(LOCALE_INVARIANT, NORM_IGNORECASE, "Hello", -1, "hELLO", -1), CompareStringA(LOCALE_INVARIANT, 0, "Hello", -1, "hELLO", -1));
    L("lstrcmp a-b ab %d co-op coop %d lstrcmpi %d", lstrcmpA("a-b", "ab"), lstrcmpA("co-op", "coop"), lstrcmpiA("ABC", "abd"));
    L("lstrcmp case %d %d digits %d", lstrcmpA("a", "B"), lstrcmpA("a", "A"), lstrcmpA("a10", "a9"));
    L("ordinal %d ordinal ci %d", CompareStringOrdinal(L"abc", -1, L"ABC", -1, FALSE), CompareStringOrdinal(L"abc", -1, L"ABC", -1, TRUE));
    L("cmpW accent %d", CompareStringW(LOCALE_INVARIANT, 0, L"\x00e9", -1, L"e", -1));
    L("cmpEx en-US %d", CompareStringEx(L"en-US", LINGUISTIC_IGNORECASE, L"Stra\x00df" L"e", -1, L"STRASSE", -1, NULL, NULL, 0));
    L("cmp sort order %d %d %d %d %d", CompareStringW(0x409, 0, L"!", -1, L"1", -1), CompareStringW(0x409, 0, L"1", -1, L"a", -1), CompareStringW(0x409, 0, L"_", -1, L"a", -1), CompareStringW(0x409, 0, L"Z", -1, L"a", -1), CompareStringW(0x409, SORT_STRINGSORT, L"a-b", -1, L"ab", -1));
    L("cmp ignore %d %d %d", CompareStringW(0x409, NORM_IGNORENONSPACE, L"\x00e9", -1, L"e", -1), CompareStringW(0x409, NORM_IGNORESYMBOLS, L"a.b", -1, L"ab", -1), CompareStringW(0x409, 0, L"abc", 2, L"abd", 2));
    strcpy(a, "abc\xe9xyz");
    CharUpperA(a);
    L("charupperA %02x %c", (BYTE)a[3], a[0]);
    lstrcpyW(w, L"\x00c9\x0130XYZ\x03a3");
    CharLowerW(w);
    L("charlowerW %04x %04x %04x", w[0], w[1], w[5]);
    n = LCMapStringW(LOCALE_INVARIANT, LCMAP_UPPERCASE, L"stra\x00df" L"e\x00ff", -1, w, 64);
    L("lcmap upper n %d %04x %04x %04x", n, w[4], w[5], w[6]);
    n = LCMapStringEx(L"en-US", LCMAP_LOWERCASE, L"ABC\x0130", -1, w, 64, NULL, NULL, 0);
    L("lcmapex lower n %d %04x", n, w[3]);
    n = LCMapStringW(LOCALE_INVARIANT, LCMAP_FULLWIDTH, L"A1", -1, w, 64);
    L("fullwidth %04x %04x", w[0], w[1]);
    WORD ct[4];
    GetStringTypeW(CT_CTYPE1, L"a1 \x00e9", 4, ct);
    L("ctype1 %04x %04x %04x %04x", ct[0], ct[1], ct[2], ct[3]);
    L("ischaralpha %d %d upper %d", IsCharAlphaW(0x00e9), IsCharAlphaA('1'), IsCharUpperW(0x00c9));
    L("lstrlenW %d lstrlenA null %d", lstrlenW(L"abcd"), lstrlenA(NULL));
    char fm[256];
    DWORD fl = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, 2, MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US), fm, sizeof fm, NULL);
    L("formatmessage err2 len %lu '%.*s'", fl, fl > 2 ? (int)fl - 2 : 0, fm);
    fl = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, 5, 0, fm, sizeof fm, NULL);
    L("formatmessage err5 '%.*s'", fl > 2 ? (int)fl - 2 : 0, fm);
    DWORD_PTR args[] = { (DWORD_PTR)"world", 42 };
    fl = FormatMessageA(FORMAT_MESSAGE_FROM_STRING | FORMAT_MESSAGE_ARGUMENT_ARRAY, "hello %1 %2!d! %%", 0, 0, fm, sizeof fm, (va_list*)args);
    L("formatmessage string '%s'", fm);
    WCHAR lname[LOCALE_NAME_MAX_LENGTH];
    GetUserDefaultLocaleName(lname, LOCALE_NAME_MAX_LENGTH);
    L("user locale %ls lcid %04x", lname, GetUserDefaultLCID());
    WCHAR info[64];
    GetLocaleInfoEx(L"en-US", LOCALE_SDECIMAL, info, 64);
    L("decimal '%ls'", info);
    GetLocaleInfoEx(L"en-US", LOCALE_SENGLISHLANGUAGENAME, info, 64);
    L("lang '%ls'", info);
    GetLocaleInfoEx(L"ja-JP", LOCALE_IDEFAULTANSICODEPAGE, info, 64);
    L("ja ansi cp '%ls'", info);
    GetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_SISO639LANGNAME, a, 64);
    L("iso639 '%s'", a);
    char num[64];
    GetNumberFormatA(0x409, 0, "1234567.891", NULL, num, 64);
    L("number format '%s'", num);
    SYSTEMTIME st = { 2024, 2, 4, 29, 13, 5, 9, 0 };
    GetDateFormatA(0x409, 0, &st, "dddd, MMMM d, yyyy", a, 64);
    L("date format '%s'", a);
    GetTimeFormatA(0x409, 0, &st, "hh:mm:ss tt", a, 64);
    L("time format '%s'", a);
    GetDateFormatEx(L"en-US", DATE_SHORTDATE, &st, NULL, info, 64, NULL);
    L("short date '%ls'", info);
    L("isdbcslead 932 %d %d", IsDBCSLeadByteEx(932, 0x82), IsDBCSLeadByteEx(932, 0x41));
    L("lcid to name %d", LCIDToLocaleName(0x411, info, 64, 0) > 0);
    L("name '%ls' lcid %04x", info, LocaleNameToLCID(L"ja-JP", 0));
}

static void test_time(void) {
    SYSTEMTIME st = { 2024, 2, 0, 29, 23, 59, 59, 999 }, back;
    FILETIME ft;
    L("st->ft %d %08lx%08lx", SystemTimeToFileTime(&st, &ft), ft.dwHighDateTime, ft.dwLowDateTime);
    FileTimeToSystemTime(&ft, &back);
    L("ft->st %u-%u-%u dow %u %u:%u:%u.%u", back.wYear, back.wMonth, back.wDay, back.wDayOfWeek, back.wHour, back.wMinute, back.wSecond, back.wMilliseconds);
    SYSTEMTIME bad = { 2023, 2, 0, 29, 0, 0, 0, 0 };
    L("invalid date %d err %lu", SystemTimeToFileTime(&bad, &ft), E());
    SYSTEMTIME epoch = { 1601, 1, 0, 1, 0, 0, 0, 0 };
    SystemTimeToFileTime(&epoch, &ft);
    L("epoch %lu %lu", ft.dwHighDateTime, ft.dwLowDateTime);
    SYSTEMTIME farst = { 30827, 12, 0, 31, 23, 59, 59, 999 };
    L("max date %d", SystemTimeToFileTime(&farst, &ft));
    FILETIME big = { 0xffffffff, 0x7fffffff };
    L("huge ft->st %d", FileTimeToSystemTime(&big, &back));
    FILETIME f1 = { 1, 1 }, f2 = { 2, 1 };
    L("compare %ld %ld %ld", CompareFileTime(&f1, &f2), CompareFileTime(&f2, &f1), CompareFileTime(&f1, &f1));
    LARGE_INTEGER fq, c1, c2;
    QueryPerformanceFrequency(&fq);
    L("qpf %lld", fq.QuadPart);
    QueryPerformanceCounter(&c1);
    ULONGLONG t0 = GetTickCount64();
    Sleep(50);
    QueryPerformanceCounter(&c2);
    double ms = (double)(c2.QuadPart - c1.QuadPart) * 1000.0 / (double)fq.QuadPart;
    ULONGLONG dt = GetTickCount64() - t0;
    L("sleep50 qpc in range %d tick in range %d", ms >= 45 && ms < 150, dt >= 30 && dt < 160);
    FILETIME a, b;
    GetSystemTimeAsFileTime(&a);
    GetSystemTimePreciseAsFileTime(&b);
    ULONGLONG ua = ((ULONGLONG)a.dwHighDateTime << 32) | a.dwLowDateTime, ub = ((ULONGLONG)b.dwHighDateTime << 32) | b.dwLowDateTime;
    L("system vs precise close %d after 2020 %d", (ub > ua ? ub - ua : ua - ub) < 1000000, ua > 132223104000000000ull);
    TIME_ZONE_INFORMATION tz;
    DWORD r = GetTimeZoneInformation(&tz);
    L("tz ret %lu bias %ld std '%ls' dst '%ls' stdbias %ld dstbias %ld", r, tz.Bias, tz.StandardName, tz.DaylightName, tz.StandardBias, tz.DaylightBias);
    L("tz rules std %u/%u dow %u h %u  dst %u/%u dow %u h %u", tz.StandardDate.wMonth, tz.StandardDate.wDay, tz.StandardDate.wDayOfWeek, tz.StandardDate.wHour, tz.DaylightDate.wMonth, tz.DaylightDate.wDay, tz.DaylightDate.wDayOfWeek, tz.DaylightDate.wHour);
    DYNAMIC_TIME_ZONE_INFORMATION dz;
    GetDynamicTimeZoneInformation(&dz);
    L("tz key '%ls'", dz.TimeZoneKeyName);
    SYSTEMTIME u = { 2024, 7, 0, 4, 12, 0, 0, 0 }, loc;
    SystemTimeToTzSpecificLocalTime(NULL, &u, &loc);
    L("utc 2024-07-04 12:00 -> local %u-%u %u:%u", loc.wMonth, loc.wDay, loc.wHour, loc.wMinute);
    SYSTEMTIME uw = { 2024, 1, 0, 4, 12, 0, 0, 0 };
    SystemTimeToTzSpecificLocalTime(NULL, &uw, &loc);
    L("utc 2024-01-04 12:00 -> local %u-%u %u:%u", loc.wMonth, loc.wDay, loc.wHour, loc.wMinute);
    SYSTEMTIME l = { 2024, 3, 0, 10, 12, 0, 0, 0 }, uu;
    TzSpecificLocalTimeToSystemTime(NULL, &l, &uu);
    L("local 2024-03-10 12:00 -> utc %u:%u", uu.wHour, uu.wMinute);
    FILETIME lft, ft2;
    SystemTimeToFileTime(&u, &ft2);
    FileTimeToLocalFileTime(&ft2, &lft);
    long long d100 = (long long)((ULONGLONG)lft.dwHighDateTime << 32 | lft.dwLowDateTime) - (long long)((ULONGLONG)ft2.dwHighDateTime << 32 | ft2.dwLowDateTime);
    L("ft->local delta hours %lld", d100 / 36000000000ll);
    SYSTEMTIME now, lnow;
    GetSystemTime(&now);
    GetLocalTime(&lnow);
    L("system time sane %d local sane %d", now.wYear >= 2024 && now.wMonth >= 1 && now.wMonth <= 12, lnow.wYear >= 2024);
    L("tick32 vs 64 %d", (GetTickCount() - (DWORD)GetTickCount64()) < 100);
    DWORD adj, inc;
    BOOL dis;
    L("time adjustment %d inc %lu", GetSystemTimeAdjustment(&adj, &inc, &dis), inc);
}

static int filter_hits;
static LONG CALLBACK veh(PEXCEPTION_POINTERS ep) {
    if (ep->ExceptionRecord->ExceptionCode == 0xE0000042) filter_hits++;
    return EXCEPTION_CONTINUE_SEARCH;
}
static int cleanup_ran;
static void finally_inner(void) {
    __try { RaiseException(0xE0000043, 0, 0, NULL); }
    __finally { cleanup_ran++; }
}
static int deep(int n) { if (!n) { RaiseException(0xE0000044, 0, 0, NULL); return 0; } return deep(n - 1) + 1; }

static void test_exceptions(void) {
    DWORD code = 0;
    ULONG_PTR info[2] = { 11, 22 };
    __try { RaiseException(0xE0000041, 0, 2, info); }
    __except (code = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) {}
    L("raise caught %08lx", code);
    __try { RaiseException(0xE0000041, 0, 2, info); }
    __except (code = (DWORD)GetExceptionInformation()->ExceptionRecord->ExceptionInformation[1], EXCEPTION_EXECUTE_HANDLER) {}
    L("raise params %lu", code);
    void* h = AddVectoredExceptionHandler(1, veh);
    __try { RaiseException(0xE0000042, 0, 0, NULL); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
    RemoveVectoredExceptionHandler(h);
    L("vectored saw it %d", filter_hits);
    __try { finally_inner(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
    L("finally ran %d", cleanup_ran);
    __try { deep(20); }
    __except (code = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) {}
    L("deep caught %08lx", code);
    volatile int* np = NULL;
    ULONG_PTR rw = 9, addr = 0;
    __try { *np = 1; }
    __except (code = GetExceptionCode(), rw = GetExceptionInformation()->ExceptionRecord->ExceptionInformation[0], addr = GetExceptionInformation()->ExceptionRecord->ExceptionInformation[1], EXCEPTION_EXECUTE_HANDLER) {}
    L("null write %08lx rw %llu addr %llx", code, (unsigned long long)rw, (unsigned long long)addr);
    __try { code = (DWORD)np[4]; }
    __except (code = GetExceptionCode(), rw = GetExceptionInformation()->ExceptionRecord->ExceptionInformation[0], addr = GetExceptionInformation()->ExceptionRecord->ExceptionInformation[1], EXCEPTION_EXECUTE_HANDLER) {}
    L("null read %08lx rw %llu addr %llx", code, (unsigned long long)rw, (unsigned long long)addr);
    volatile int z = 0, x = 10;
    __try { x = x / z; }
    __except (code = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) {}
    L("int divide by zero %08lx", code);
    volatile int mn = INT_MIN, m1 = -1;
    __try { x = mn / m1; }
    __except (code = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) {}
    L("int overflow %08lx", code);
    __try { __debugbreak(); }
    __except (code = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) {}
    L("breakpoint %08lx", code);
    int nested = 0;
    __try {
        __try { RaiseException(1, 0, 0, NULL); }
        __except (GetExceptionCode() == 2 ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { nested = 1; }
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { nested = 2; }
    L("nested filter %d", nested);
    int cont = 0;
    __try { RaiseException(0xE0000045, 0, 0, NULL); cont = 1; }
    __except (EXCEPTION_CONTINUE_EXECUTION) {}
    L("continue execution %d", cont);
    CONTEXT ctx;
    RtlCaptureContext(&ctx);
    DWORD64 ib = 0;
    PRUNTIME_FUNCTION rf = RtlLookupFunctionEntry(ctx.Rip, &ib, NULL);
    L("capture context rsp aligned %d lookup %d base is exe %d", (ctx.Rsp & 7) == 0, rf != NULL, ib == (DWORD64)GetModuleHandleA(NULL));
    void* frames[8];
    USHORT nf = RtlCaptureStackBackTrace(0, 8, frames, NULL);
    L("backtrace frames>=2 %d first in exe %d", nf >= 2, nf && (ULONG_PTR)frames[0] - ib < 0x1000000);
}

typedef DWORD(WINAPI* pGetTickCount)(void);
static void test_process(void) {
    L("pid nonzero %d", GetCurrentProcessId() != 0);
    HMODULE me = GetModuleHandleA(NULL);
    L("module handle is image %d mz %d", me != NULL, me && *(WORD*)me == 0x5a4d);
    char path[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, path, MAX_PATH);
    L("module filename tail '%s' len ok %d", strrchr(path, '\\') ? strrchr(path, '\\') + 1 : path, n == strlen(path));
    L("module filename small %lu err %lu", GetModuleFileNameA(NULL, path, 4), E());
    HMODULE k = GetModuleHandleA("kernel32.dll");
    HMODULE k2 = GetModuleHandleA("KERNEL32");
    L("kernel32 handle %d same %d", k != NULL, k == k2);
    pGetTickCount gt = (pGetTickCount)GetProcAddress(k, "GetTickCount");
    L("getprocaddress %d callable %d", gt != NULL, gt && gt() > 0);
    L("getprocaddress missing %d err %lu", GetProcAddress(k, "NoSuchFunction") != NULL, E());
    L("getmodulehandle missing %d err %lu", GetModuleHandleA("nosuch.dll") != NULL, E());
    L("loadlibrary missing %d err %lu", LoadLibraryA("nosuch_y0.dll") != NULL, E());
    HMODULE u = LoadLibraryA("user32.dll");
    L("loadlibrary user32 %d getproc %d", u != NULL, u && GetProcAddress(u, "MessageBoxA") != NULL);
    HMODULE hm = NULL;
    L("getmodulehandleex from addr %d is exe %d", GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)test_process, &hm), hm == me);
    char ev[64];
    L("getenv unset %lu err %lu", GetEnvironmentVariableA("Y0_NOT_SET_VAR", ev, 64), E());
    L("setenv %d", SetEnvironmentVariableA("Y0VAR", "value1"));
    L("getenv %lu '%s'", GetEnvironmentVariableA("y0var", ev, 64), ev);
    L("getenv small %lu", GetEnvironmentVariableA("Y0VAR", ev, 3));
    char ex[128];
    L("expand %lu '%s'", ExpandEnvironmentStringsA("[%Y0VAR%][%NOPE_Y0%]%", ex, 128), ex);
    char* es = GetEnvironmentStringsA();
    int found = 0;
    for (char* p = es; *p; p += strlen(p) + 1) if (!_strnicmp(p, "Y0VAR=", 6)) found = 1;
    FreeEnvironmentStringsA(es);
    L("env block has var %d", found);
    SetEnvironmentVariableA("Y0VAR", NULL);
    L("unset %lu", GetEnvironmentVariableA("Y0VAR", ev, 64));
    L("systemroot set %d", GetEnvironmentVariableA("SystemRoot", ev, 64) > 0);
    char* cl = GetCommandLineA();
    L("cmdline has exe %d", strstr(cl, "k32") != NULL);
    STARTUPINFOA si;
    GetStartupInfoA(&si);
    L("startupinfo cb %lu", si.cb);
    OSVERSIONINFOEXA ov = { sizeof ov };
#pragma warning(suppress : 4996)
    GetVersionExA((OSVERSIONINFOA*)&ov);
    L("version %lu.%lu platform %lu", ov.dwMajorVersion, ov.dwMinorVersion, ov.dwPlatformId);
    DWORD v = GetVersion();
    L("getversion %lu.%lu", v & 0xff, (v >> 8) & 0xff);
    L("feature sse2 %d sse3 %d nx %d rdrand %d", IsProcessorFeaturePresent(PF_XMMI64_INSTRUCTIONS_AVAILABLE), IsProcessorFeaturePresent(PF_SSE3_INSTRUCTIONS_AVAILABLE), IsProcessorFeaturePresent(PF_NX_ENABLED), IsProcessorFeaturePresent(PF_RDRAND_INSTRUCTION_AVAILABLE));
    L("error mode %u", SetErrorMode(SEM_FAILCRITICALERRORS));
    L("debugger %d", IsDebuggerPresent());
    DWORD_PTR pm, sm;
    L("affinity %d nonzero %d", GetProcessAffinityMask(GetCurrentProcess(), &pm, &sm), pm != 0);
    L("priority class %lx", GetPriorityClass(GetCurrentProcess()));
    char sysdir[MAX_PATH], windir[MAX_PATH];
    GetSystemDirectoryA(sysdir, MAX_PATH);
    GetWindowsDirectoryA(windir, MAX_PATH);
    L("sysdir '%s' windir '%s'", sysdir, windir);
    char cname[64];
    DWORD cn = 64;
    L("computer name %d nonempty %d", GetComputerNameA(cname, &cn), cn > 0);
    L("encode/decode %d", DecodePointer(EncodePointer((void*)0x1234)) == (void*)0x1234);
    L("lasterror roundtrip %lu", (SetLastError(1234), GetLastError()));
    BOOL wow = TRUE;
    L("iswow64 %d %d", IsWow64Process(GetCurrentProcess(), &wow), wow);
    DWORD hc = 0;
    L("handle count %d", GetProcessHandleCount(GetCurrentProcess(), &hc) && hc > 0);
    FILETIME ct, et, kt, ut;
    L("process times %d", GetProcessTimes(GetCurrentProcess(), &ct, &et, &kt, &ut));
    L("thread times %d", GetThreadTimes(GetCurrentThread(), &ct, &et, &kt, &ut));
    ULONG64 cyc;
    L("cycle time %d", QueryThreadCycleTime(GetCurrentThread(), &cyc));
    L("numa %d", (GetNumaHighestNodeNumber(&cn), 1));
    SYSTEM_LOGICAL_PROCESSOR_INFORMATION lpi[64];
    DWORD lpl = sizeof lpi;
    L("logical proc info %d", GetLogicalProcessorInformation(lpi, &lpl));
    L("active processors>0 %d", GetActiveProcessorCount(ALL_PROCESSOR_GROUPS) > 0);
}

static void test_cpu(void) {
    volatile double a = 1.0, b = 3.0;
    volatile float fa = 1.0f, fb = 3.0f;
    L("div %.17g %.9g", a / b, (double)(fa / fb));
    volatile double big = 1e308, tiny = 1e-310;
    L("inf %g denorm %g", big * 10, tiny);
    volatile double nan_ = 0.0 / (b - b);
    L("nan cmp %d", nan_ == nan_);
    volatile double h = 2.5, h2 = 3.5, hn = -2.5;
    L("cvt round half even %d %d %d", (int)_mm_cvtsd_si32(_mm_set_sd(h)), (int)_mm_cvtsd_si32(_mm_set_sd(h2)), (int)_mm_cvtsd_si32(_mm_set_sd(hn)));
    L("cvt nan to int %d big %d", _mm_cvtsd_si32(_mm_set_sd(nan_)), _mm_cvttsd_si32(_mm_set_sd(1e20)));
    L("cvt big to int64 %lld uint32 %u", _mm_cvttsd_si64(_mm_set_sd(1e30)), (unsigned)(unsigned long long)(double)4294967295.0);
    unsigned int csr = _mm_getcsr();
    L("mxcsr control %08x", csr & 0xffc0);
    _MM_SET_ROUNDING_MODE(_MM_ROUND_UP);
    volatile double r = 1.0;
    volatile double v21 = 2.1, vm29 = -2.9, v25 = 2.5;
    L("round up 1/3 %.17g cvt 2.1 %d", r / b, _mm_cvtsd_si32(_mm_set_sd(v21)));
    _MM_SET_ROUNDING_MODE(_MM_ROUND_DOWN);
    L("round down cvt 2.5 %d -2.9 %d 1/3 %.17g", _mm_cvtsd_si32(_mm_set_sd(v25)), _mm_cvtsd_si32(_mm_set_sd(vm29)), r / b);
    _MM_SET_ROUNDING_MODE(_MM_ROUND_TOWARD_ZERO);
    L("round toward zero cvt -2.9 %d", _mm_cvtsd_si32(_mm_set_sd(vm29)));
    _mm_setcsr(csr);
    _MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
    volatile double dm = 1e-300;
    volatile float ff = 1e-30f, fg = 1e-15f;
    L("ftz float %g", (double)(ff * fg));
    (void)dm;
    _mm_setcsr(csr);
    _mm_setcsr(csr | 0x40);
    volatile float dz = 1e-40f;
    L("daz %g", (double)(dz * 1.0f));
    _mm_setcsr(csr);
    int cpu[4];
    __cpuid(cpu, 0);
    L("cpuid max leaf>0 %d", cpu[0] > 0);
    __cpuid(cpu, 1);
    L("cpuid sse2 %d sse4.1 %d sse4.2 %d popcnt %d avx %d", (cpu[3] >> 26) & 1, (cpu[2] >> 19) & 1, (cpu[2] >> 20) & 1, (cpu[2] >> 23) & 1, (cpu[2] >> 28) & 1);
    volatile unsigned long long u = 0x8000000000000001ull;
    unsigned long idx;
    L("popcnt %u lzcnt via bsr %d tzcnt %d", (unsigned)__popcnt64(u), (int)(_BitScanReverse64(&idx, u), idx), (int)(_BitScanForward64(&idx, u), idx));
    unsigned long long hi;
    unsigned long long lo = _umul128(0xffffffffffffffffull, 3, &hi);
    L("umul128 %llx %llx", hi, lo);
    long long shi;
    long long slo = _mul128(-5, 0x7fffffffffffffffll, &shi);
    L("mul128 %llx %llx", shi, slo);
    L("rotl %llx", _rotl64(0x8000000000000001ull, 4));
    L("bswap %llx", _byteswap_uint64(0x0102030405060708ull));
    __m128i v = _mm_setr_epi8(1, -2, 3, -4, 5, -6, 7, -8, 9, -10, 11, -12, 13, -14, 15, -16);
    __m128i s = _mm_sad_epu8(v, _mm_setzero_si128());
    L("sad %d %d", _mm_extract_epi16(s, 0), _mm_extract_epi16(s, 4));
    __m128 q = _mm_rcp_ps(_mm_set1_ps(3.0f));
    float qf[4];
    _mm_storeu_ps(qf, q);
    L("rcp approx within 1e-3 %d", qf[0] > 0.3330f && qf[0] < 0.3337f);
    __m128 mn = _mm_min_ps(_mm_set1_ps((float)nan_), _mm_set1_ps(1.0f));
    _mm_storeu_ps(qf, mn);
    L("minps nan first -> %g", (double)qf[0]);
    mn = _mm_max_ps(_mm_set1_ps(1.0f), _mm_set1_ps((float)nan_));
    _mm_storeu_ps(qf, mn);
    L("maxps nan second -> %g", (double)qf[0]);
    __m128i pk = _mm_packs_epi32(_mm_setr_epi32(70000, -70000, 5, -5), _mm_setzero_si128());
    L("packs %d %d", (short)_mm_extract_epi16(pk, 0), (short)_mm_extract_epi16(pk, 1));
}

int main(void) {
    lg = CreateFileA("k32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    L("== files");
    test_files();
    L("== memory");
    test_memory();
    L("== sync");
    test_sync();
    L("== strings");
    test_strings();
    L("== time");
    test_time();
    L("== exceptions");
    test_exceptions();
    L("== process");
    test_process();
    L("== cpu");
    test_cpu();
    L("== done");
    CloseHandle(lg);
    return 0;
}
