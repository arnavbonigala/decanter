extern "C" {
__declspec(dllimport) void* __stdcall CreateFileA(const char*, unsigned, unsigned, void*, unsigned, unsigned, void*);
__declspec(dllimport) int __stdcall WriteFile(void*, const void*, unsigned, unsigned*, void*);
__declspec(dllimport) int __stdcall CloseHandle(void*);
__declspec(dllimport) void __stdcall ExitProcess(unsigned);
__declspec(dllimport) int __cdecl wvsprintfA(char*, const char*, char*);
__declspec(dllimport) void* __stdcall GetProcessHeap();
__declspec(dllimport) void* __stdcall HeapAlloc(void*, unsigned, unsigned long long);
__declspec(dllimport) int __stdcall HeapFree(void*, unsigned, void*);
}
#ifdef __clang__
extern "C" int _fltused = 0;
#endif
void* operator new(unsigned long long n) { return HeapAlloc(GetProcessHeap(), 0, n); }
void operator delete(void* p) noexcept { HeapFree(GetProcessHeap(), 0, p); }
void operator delete(void* p, unsigned long long) noexcept { HeapFree(GetProcessHeap(), 0, p); }

static void* lg;
static void L(const char* fmt, ...) {
    char b[512];
    __builtin_va_list ap;
    __builtin_va_start(ap, fmt);
    int n = wvsprintfA(b, fmt, (char*)ap);
    __builtin_va_end(ap);
    b[n++] = '\n';
    unsigned w;
    WriteFile(lg, b, (unsigned)n, &w, 0);
}

static int live, dtors;
struct Probe {
    int id;
    explicit Probe(int i) : id(i) { live++; }
    ~Probe() { live--; dtors++; }
};
struct Err {
    int code;
    const char* msg;
    Err(int c, const char* m) : code(c), msg(m) { live++; }
    Err(const Err& o) : code(o.code), msg(o.msg) { live++; }
    virtual ~Err() { live--; }
    virtual int kind() const { return 1; }
};
struct SubErr : Err {
    SubErr(int c) : Err(c, "sub") {}
    int kind() const override { return 2; }
};
struct Other {};

static int __declspec(noinline) deep(int n) {
    Probe p(n);
    if (!n) throw Err(77, "deep");
    return deep(n - 1) + 1;
}
static void __declspec(noinline) rethrower() {
    try { throw 5; } catch (...) { throw; }
}
static int __declspec(noinline) ctor_throw() {
    struct T { Probe p{ 9 }; T() { throw Other(); } };
    try { T t; } catch (Other&) { return live; }
    return -1;
}

extern "C" void mainCRTStartup() {
    lg = CreateFileA("e32.log", 0x40000000, 1, 0, 2, 0, 0);
    L("== msvc eh");
    try { throw 42; } catch (int v) { L("int caught %d", v); }
    try { throw 'x'; } catch (int) { L("wrong"); } catch (char ch) { L("char caught %c", ch); }
    try { deep(4); } catch (Err& e) { L("deep caught %d '%s' live %d dtors %d", e.code, e.msg, live, dtors); }
    L("after deep live %d", live);
    try { throw SubErr(3); } catch (Err& e) { L("base ref caught kind %d code %d", e.kind(), e.code); }
    L("after sub live %d", live);
    try { throw SubErr(4); } catch (Err e) { L("by value kind %d code %d", e.kind(), e.code); }
    L("after value live %d", live);
    try { throw new SubErr(5); } catch (Err* p) { L("pointer kind %d", p->kind()); delete p; }
    try { rethrower(); } catch (int v) { L("rethrow %d", v); }
    L("ctor throw live %d", ctor_throw());
    try { try { throw 1; } catch (int) { throw 2.5; } } catch (double d) { L("nested %d", (int)(d * 10)); }
    int caught = 0;
    for (int i = 0; i < 300; i++) { try { Probe p(i); if (i % 3 == 0) throw i; } catch (int) { caught++; } }
    L("loop caught %d live %d", caught, live);
    try { throw Other(); } catch (...) { L("catch all"); }
    L("== done");
    CloseHandle(lg);
    ExitProcess(0);
}
