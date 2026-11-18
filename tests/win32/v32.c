#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <windows.h>
#include <oleauto.h>
#include <psapi.h>
#include <aclapi.h>
#include <sddl.h>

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

static void test_safearray(void) {
    SAFEARRAYBOUND b[2] = { { 3, 1 }, { 4, -2 } };
    SAFEARRAY* sa = SafeArrayCreate(VT_I4, 2, b);
    L("create ok %d dims %u elem %u feat %x locks %u", sa != NULL, sa->cDims, sa->cbElements, sa->fFeatures, sa->cLocks);
    L("bounds stored %u/%d %u/%d", sa->rgsabound[0].cElements, sa->rgsabound[0].lLbound, sa->rgsabound[1].cElements, sa->rgsabound[1].lLbound);
    LONG lo = 0, hi = 0;
    HRESULT r1 = SafeArrayGetLBound(sa, 1, &lo), r2 = SafeArrayGetUBound(sa, 1, &hi);
    L("dim1 %x %x lo %d hi %d", r1, r2, lo, hi);
    r1 = SafeArrayGetLBound(sa, 2, &lo), r2 = SafeArrayGetUBound(sa, 2, &hi);
    L("dim2 %x %x lo %d hi %d", r1, r2, lo, hi);
    L("dim3 %x %x", SafeArrayGetLBound(sa, 3, &lo), SafeArrayGetUBound(sa, 0, &hi));
    L("getdim %u elemsize %u nulldim %u", SafeArrayGetDim(sa), SafeArrayGetElemsize(sa), SafeArrayGetDim(NULL));
    VARTYPE vt = 0;
    L("vartype %x %u", SafeArrayGetVartype(sa, &vt), vt);
    for (LONG i = 1; i <= 3; i++)
        for (LONG j = -2; j <= 1; j++) {
            LONG idx[2] = { i, j }, v = i * 100 + j;
            HRESULT r = SafeArrayPutElement(sa, idx, &v);
            if (r) L("put %d %d %x", i, j, r);
        }
    LONG bad[2] = { 4, 0 }, v = 0;
    L("put out of range %x", SafeArrayPutElement(sa, bad, &v));
    bad[0] = 1; bad[1] = 2;
    L("get out of range %x", SafeArrayGetElement(sa, bad, &v));
    LONG* data = NULL;
    L("access %x locks %u", SafeArrayAccessData(sa, (void**)&data), sa->cLocks);
    char line[256];
    int o = 0;
    for (int k = 0; k < 12; k++) o += wsprintfA(line + o, "%d ", data[k]);
    L("layout %s", line);
    L("destroy locked %x", SafeArrayDestroy(sa));
    L("unaccess %x %x", SafeArrayUnaccessData(sa), SafeArrayUnlock(sa));
    LONG idx[2] = { 2, 0 };
    void* p = NULL;
    L("ptrofindex %x off %d", SafeArrayPtrOfIndex(sa, idx, &p), (int)((char*)p - (char*)sa->pvData));
    L("get %x %d", SafeArrayGetElement(sa, idx, &v), v);
    SAFEARRAY* cp = NULL;
    L("copy %x same %d", SafeArrayCopy(sa, &cp), cp && cp->pvData != sa->pvData);
    L("copy get %x %d dims %u feat %x", SafeArrayGetElement(cp, idx, &v), v, cp->cDims, cp->fFeatures);
    SAFEARRAYBOUND nb = { 2, 5 };
    L("redim %x", SafeArrayRedim(cp, &nb));
    L("redim bounds %u/%d %u/%d", cp->rgsabound[0].cElements, cp->rgsabound[0].lLbound, cp->rgsabound[1].cElements, cp->rgsabound[1].lLbound);
    L("destroy %x %x null %x", SafeArrayDestroy(sa), SafeArrayDestroy(cp), SafeArrayDestroy(NULL));

    SAFEARRAY* vb = SafeArrayCreateVector(VT_BSTR, 0, 3);
    L("vector ok %d dims %u elem %u feat %x", vb != NULL, vb->cDims, vb->cbElements, vb->fFeatures);
    L("vector vartype %x %u", SafeArrayGetVartype(vb, &vt), vt);
    BSTR s = SysAllocString(L"hello");
    LONG i0 = 1;
    L("put bstr %x", SafeArrayPutElement(vb, &i0, s));
    SysFreeString(s);
    BSTR got = NULL;
    L("get bstr %x len %u", SafeArrayGetElement(vb, &i0, &got), SysStringLen(got));
    SysFreeString(got);
    i0 = 0;
    got = (BSTR)1;
    L("get empty bstr %x null %d untouched %d len %u", SafeArrayGetElement(vb, &i0, &got), got == NULL, got == (BSTR)1, got && got != (BSTR)1 ? SysStringLen(got) : 99);
    SAFEARRAY* vc = NULL;
    L("copy bstr %x", SafeArrayCopy(vb, &vc));
    i0 = 1;
    BSTR* bd = NULL;
    SafeArrayAccessData(vc, (void**)&bd);
    BSTR* bo = NULL;
    SafeArrayAccessData(vb, (void**)&bo);
    L("deep copy %d len %u", bd[1] != bo[1], SysStringLen(bd[1]));
    SafeArrayUnaccessData(vc);
    SafeArrayUnaccessData(vb);
    L("destroy vectors %x %x", SafeArrayDestroy(vb), SafeArrayDestroy(vc));

    SAFEARRAY* vv = SafeArrayCreateVector(VT_VARIANT, 0, 2);
    L("variant vector elem %u feat %x", vv->cbElements, vv->fFeatures);
    VARIANT var;
    VariantInit(&var);
    var.vt = VT_BSTR;
    var.bstrVal = SysAllocString(L"xyz");
    i0 = 0;
    L("put variant %x", SafeArrayPutElement(vv, &i0, &var));
    VariantClear(&var);
    VARIANT out;
    VariantInit(&out);
    L("get variant %x vt %u len %u", SafeArrayGetElement(vv, &i0, &out), out.vt, SysStringLen(out.bstrVal));
    VariantClear(&out);
    VARIANT arr;
    VariantInit(&arr);
    arr.vt = VT_ARRAY | VT_VARIANT;
    arr.parray = vv;
    VARIANT arr2;
    VariantInit(&arr2);
    L("variantcopy array %x vt %x newarray %d", VariantCopy(&arr2, &arr), arr2.vt, arr2.parray && arr2.parray != vv);
    L("variantclear arrays %x %x", VariantClear(&arr), VariantClear(&arr2));

    SAFEARRAY* d = NULL;
    L("allocdesc %x dims %u feat %x", SafeArrayAllocDescriptor(1, &d), d->cDims, d->fFeatures);
    d->cbElements = 2;
    d->rgsabound[0].cElements = 5;
    d->rgsabound[0].lLbound = 0;
    L("allocdata %x data %d", SafeArrayAllocData(d), d->pvData != NULL);
    L("vartype nohave %x", SafeArrayGetVartype(d, &vt));
    L("destroydata %x data %d", SafeArrayDestroyData(d), d->pvData != NULL);
    L("destroydesc %x", SafeArrayDestroyDescriptor(d));
    L("allocdesc zero %x", SafeArrayAllocDescriptor(0, &d));
    L("allocdescex %x", SafeArrayAllocDescriptorEx(VT_I2, 1, &d));
    L("ex feat %x", d->fFeatures);
    L("ex vartype %x %u", SafeArrayGetVartype(d, &vt), vt);
    SafeArrayDestroyDescriptor(d);
    SAFEARRAYBOUND eb = { 0, 0 };
    SAFEARRAY* e = SafeArrayCreate(VT_UI1, 1, &eb);
    L("empty ok %d data %d", e != NULL, e && e->pvData != NULL);
    SafeArrayDestroy(e);
    L("create empty vt %d", SafeArrayCreate(VT_EMPTY, 1, b) == NULL);
    L("lock unlock %x %x %x", SafeArrayLock(NULL), SafeArrayUnlock(NULL), SafeArrayGetUBound(NULL, 1, &hi));
}

static void query_w(const BYTE* blk, const WCHAR* key) {
    void* p = NULL;
    UINT n = 12345;
    SetLastError(0);
    BOOL ok = VerQueryValueW(blk, key, &p, &n);
    char k[128];
    WideCharToMultiByte(CP_ACP, 0, key, -1, k, sizeof k, NULL, NULL);
    if (ok && p && n && lstrlenW(key) > 16 && !lstrcmpW(key + lstrlenW(key) - 11, L"Translation")) L("qw '%s' ok %d len %u off %d val %x", k, ok, n, (int)((BYTE*)p - blk), *(DWORD*)p);
    else if (ok && p && (!key[0] || (key[0] == '\\' && key[1] == 0))) L("qw root ok %d len %u off %d", ok, n, (int)((BYTE*)p - blk));
    else if (ok && p) L("qw '%s' ok %d len %u off %d str '%S'", k, ok, n, (int)((BYTE*)p - blk), (WCHAR*)p);
    else L("qw '%s' ok %d len %u err %u null %d", k, ok, n, GetLastError(), p == NULL);
}
static void query_a(const BYTE* blk, const char* key) {
    void* p = NULL;
    UINT n = 12345;
    SetLastError(0);
    BOOL ok = VerQueryValueA(blk, key, &p, &n);
    if (ok && p && lstrlenA(key) > 2 && key[1] == 'S') L("qa '%s' ok %d len %u off %d str '%s'", key, ok, n, (int)((BYTE*)p - blk), (char*)p);
    else if (ok && p) L("qa '%s' ok %d len %u off %d", key, ok, n, (int)((BYTE*)p - blk));
    else L("qa '%s' ok %d len %u err %u", key, ok, n, GetLastError());
}
static void test_version(void) {
    WCHAR self[MAX_PATH];
    GetModuleFileNameW(NULL, self, MAX_PATH);
    DWORD h = 77;
    SetLastError(0);
    DWORD sz = GetFileVersionInfoSizeW(self, &h);
    L("size %u handle %u err %u", sz, h, GetLastError());
    BYTE* buf = (BYTE*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sz + 64);
    for (DWORD i = 0; i < sz + 64; i++) buf[i] = 0xcc;
    SetLastError(0);
    L("get %d err %u", GetFileVersionInfoW(self, 0, sz, buf), GetLastError());
    WORD wl = *(WORD*)buf;
    L("header len %u vlen %u type %u key '%S'", wl, *(WORD*)(buf + 2), *(WORD*)(buf + 4), (WCHAR*)(buf + 6));
    L("tail %x %x %x %x %x %x %x %x", buf[wl], buf[wl + 1], buf[wl + 2], buf[wl + 3], buf[wl + 4], buf[wl + 5], buf[sz - 1], buf[sz]);
    VS_FIXEDFILEINFO* fi = NULL;
    UINT fl = 0;
    VerQueryValueW(buf, L"\\", (void**)&fi, &fl);
    L("fixed sig %x ver %x fv %x.%x pv %x.%x mask %x os %x type %x", fi->dwSignature, fi->dwStrucVersion, fi->dwFileVersionMS, fi->dwFileVersionLS, fi->dwProductVersionMS, fi->dwProductVersionLS, fi->dwFileFlagsMask, fi->dwFileOS, fi->dwFileType);
    query_w(buf, L"\\");
    query_w(buf, L"");
    query_w(buf, L"\\VarFileInfo\\Translation");
    query_w(buf, L"\\StringFileInfo\\040904b0\\ProductName");
    query_w(buf, L"\\StringFileInfo\\040904B0\\companyname");
    query_w(buf, L"StringFileInfo\\040904b0\\FileDescription");
    query_w(buf, L"\\StringFileInfo\\040904b0\\Empty");
    query_w(buf, L"\\StringFileInfo\\040904b0\\Missing");
    query_w(buf, L"\\StringFileInfo\\040904b0");
    query_w(buf, L"\\StringFileInfo\\\\040904b0\\ProductName");
    query_w(buf, L"\\StringFileInfo\\040904b0\\ProductName\\");
    query_a(buf, "\\");
    query_a(buf, "\\VarFileInfo\\Translation");
    query_a(buf, "\\StringFileInfo\\040904b0\\ProductName");
    query_a(buf, "\\StringFileInfo\\040904b0\\FileDescription");
    query_a(buf, "\\StringFileInfo\\040904b0\\Nope");
    char selfa[MAX_PATH];
    GetModuleFileNameA(NULL, selfa, MAX_PATH);
    DWORD sza = GetFileVersionInfoSizeA(selfa, &h);
    L("size a %u", sza);
    BYTE* bufa = (BYTE*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sza);
    L("get a %d same %d", GetFileVersionInfoA(selfa, 0, sza, bufa), !memcmp(bufa, buf, wl));
    query_a(bufa, "\\StringFileInfo\\040904b0\\CompanyName");
    query_w(bufa, L"\\StringFileInfo\\040904b0\\CompanyName");
    BYTE sm[64];
    for (int i = 0; i < 64; i++) sm[i] = 0xcc;
    SetLastError(0);
    L("get small %d err %u head %x %x tail %x", GetFileVersionInfoW(self, 0, sizeof sm, sm), GetLastError(), sm[0], sm[1], sm[63]);
    SetLastError(0);
    L("size missing %u err %u", GetFileVersionInfoSizeW(L"C:\\nonexistent\\nothere.dll", &h), GetLastError());
    SetLastError(0);
    L("size text %u err %u", GetFileVersionInfoSizeW(L"v32.log", &h), GetLastError());
    SetLastError(0);
    L("size ex %u err %u", GetFileVersionInfoSizeExW(FILE_VER_GET_NEUTRAL, self, &h), GetLastError());
    BYTE* bx = (BYTE*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sz);
    L("get ex %d same %d", GetFileVersionInfoExW(FILE_VER_GET_NEUTRAL, self, 0, sz, bx), !memcmp(bx, buf, wl));
    WCHAR ln[64];
    char lna[64];
    DWORD langs[] = { 0x409, 0x809, 0x407, 0x40c, 0x411, 0x0, 0x9, 0x7f, 0xffff };
    for (int i = 0; i < 9; i++) {
        DWORD n = VerLanguageNameW(langs[i], ln, 64);
        L("langname %x %u '%S'", langs[i], n, ln);
    }
    L("langname a %u '%s'", VerLanguageNameA(0x409, lna, 64), lna);
    L("langname short %u '%S'", VerLanguageNameW(0x409, ln, 5), ln);
}

static volatile LONG wait_hits, wait_timeouts;
static HANDLE wait_done;
static void CALLBACK wait_cb(PVOID ctx, BOOLEAN timed_out) {
    if (timed_out) InterlockedIncrement(&wait_timeouts);
    else InterlockedIncrement(&wait_hits);
    if (ctx) SetEvent((HANDLE)ctx);
}
static DWORD WINAPI guarantee_thread(LPVOID p) {
    ULONG g = 0;
    SetThreadStackGuarantee(&g);
    *(ULONG*)p = g;
    return 0;
}
static void test_process(void) {
    L("sethandlecount %u %u", SetHandleCount(20), SetHandleCount(500));
    ULONG g = 0;
    L("guarantee get %d %u", SetThreadStackGuarantee(&g), g);
    g = 0x10000;
    L("guarantee set %d prev %u", SetThreadStackGuarantee(&g), g);
    g = 0x8000;
    L("guarantee smaller %d prev %u", SetThreadStackGuarantee(&g), g);
    g = 0;
    L("guarantee now %d %u", SetThreadStackGuarantee(&g), g);
    ULONG tg = 99;
    HANDLE th = CreateThread(NULL, 0, guarantee_thread, &tg, 0, NULL);
    WaitForSingleObject(th, INFINITE);
    CloseHandle(th);
    L("guarantee other thread %u", tg);
    FlushProcessWriteBuffers();
    L("flushwritebuffers ok");

    HMODULE mods[256];
    DWORD need = 0;
    HMODULE self = GetModuleHandleW(NULL), k32 = GetModuleHandleW(L"kernel32.dll");
    L("enummods %d", K32EnumProcessModules(GetCurrentProcess(), mods, sizeof mods, &need));
    int has_k32 = 0;
    for (DWORD i = 0; i < need / sizeof(HMODULE) && i < 256; i++) has_k32 |= mods[i] == k32;
    L("enummods first self %d need mult %d nonzero %d has k32 %d", mods[0] == self, need % sizeof(HMODULE) == 0, need > 0, has_k32);
    need = 0;
    L("enummods small %d need ok %d", K32EnumProcessModules(GetCurrentProcess(), mods, 4, &need), need >= 2 * sizeof(HMODULE));
    L("enummodsex %d", K32EnumProcessModulesEx(GetCurrentProcess(), mods, sizeof mods, &need, LIST_MODULES_ALL));
    SetLastError(0);
    L("enummods badproc %d err %u", K32EnumProcessModules((HANDLE)0x1234, mods, sizeof mods, &need), GetLastError());
    MODULEINFO mi;
    L("modinfo %d", K32GetModuleInformation(GetCurrentProcess(), self, &mi, sizeof mi));
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)((BYTE*)self + ((IMAGE_DOS_HEADER*)self)->e_lfanew);
    L("modinfo base %d size %d entry %d", mi.lpBaseOfDll == self, mi.SizeOfImage == nt->OptionalHeader.SizeOfImage, (BYTE*)mi.EntryPoint == (BYTE*)self + nt->OptionalHeader.AddressOfEntryPoint);
    SetLastError(0);
    L("modinfo small %d err %u", K32GetModuleInformation(GetCurrentProcess(), self, &mi, 8), GetLastError());
    WCHAR nm[MAX_PATH];
    char nma[MAX_PATH];
    DWORD n = K32GetModuleBaseNameW(GetCurrentProcess(), self, nm, MAX_PATH);
    L("basename %u '%S'", n, nm);
    n = K32GetModuleBaseNameW(GetCurrentProcess(), NULL, nm, MAX_PATH);
    L("basename null %u '%S'", n, nm);
    n = K32GetModuleBaseNameA(GetCurrentProcess(), self, nma, MAX_PATH);
    L("basename a %u '%s'", n, nma);
    n = K32GetModuleBaseNameW(GetCurrentProcess(), k32, nm, MAX_PATH);
    L("basename k32 %u '%S'", n, nm);
    n = K32GetModuleBaseNameW(GetCurrentProcess(), self, nm, 4);
    L("basename short %u '%S'", n, nm);
    WCHAR fn[MAX_PATH], gm[MAX_PATH];
    GetModuleFileNameW(NULL, gm, MAX_PATH);
    n = K32GetModuleFileNameExW(GetCurrentProcess(), NULL, fn, MAX_PATH);
    L("filenameex len ok %d same %d", n == (DWORD)lstrlenW(gm), !lstrcmpW(fn, gm));
    SetLastError(0);
    n = K32GetModuleBaseNameW(GetCurrentProcess(), (HMODULE)0x12340000, nm, MAX_PATH);
    L("basename bad %u err %u", n, GetLastError());
    DWORD pids[4096];
    need = 0;
    L("enumprocs %d", K32EnumProcesses(pids, sizeof pids, &need));
    int has_self = 0;
    for (DWORD i = 0; i < need / 4; i++) has_self |= pids[i] == GetCurrentProcessId();
    L("enumprocs mult %d has self %d", need % 4 == 0, has_self);

    HANDLE ev = CreateEventW(NULL, FALSE, FALSE, NULL);
    wait_done = CreateEventW(NULL, FALSE, FALSE, NULL);
    HANDLE wh = NULL;
    L("registerwait %d", RegisterWaitForSingleObject(&wh, ev, wait_cb, wait_done, INFINITE, WT_EXECUTEDEFAULT));
    for (int i = 0; i < 3; i++) { SetEvent(ev); WaitForSingleObject(wait_done, 5000); }
    L("registerwait hits %d timeouts %d", wait_hits, wait_timeouts);
    L("unregisterwaitex %d", UnregisterWaitEx(wh, INVALID_HANDLE_VALUE));
    SetEvent(ev);
    Sleep(100);
    L("after unregister hits %d", wait_hits);
    wait_hits = 0;
    L("registerwait once %d", RegisterWaitForSingleObject(&wh, ev, wait_cb, wait_done, INFINITE, WT_EXECUTEONLYONCE));
    SetEvent(ev);
    WaitForSingleObject(wait_done, 5000);
    SetEvent(ev);
    Sleep(100);
    L("once hits %d", wait_hits);
    HANDLE cev = CreateEventW(NULL, TRUE, FALSE, NULL);
    L("unregisterwaitex event %d signaled %u", UnregisterWaitEx(wh, cev), WaitForSingleObject(cev, 5000));
    wait_timeouts = 0;
    L("registerwait timeout %d", RegisterWaitForSingleObject(&wh, ev, wait_cb, wait_done, 30, WT_EXECUTEONLYONCE));
    WaitForSingleObject(wait_done, 5000);
    L("timeouts %d", wait_timeouts);
    Sleep(50);
    L("unregisterwait %d err %u", UnregisterWait(wh), GetLastError());
    HANDLE manual = CreateEventW(NULL, TRUE, TRUE, NULL);
    wait_hits = 0;
    RegisterWaitForSingleObject(&wh, manual, wait_cb, NULL, INFINITE, WT_EXECUTEDEFAULT);
    Sleep(200);
    L("manual repeats %d", wait_hits > 1);
    UnregisterWaitEx(wh, INVALID_HANDLE_VALUE);
    SetLastError(0);
    L("unregister null %d err %u", UnregisterWait(NULL), GetLastError());
    CloseHandle(ev);
    CloseHandle(cev);
    CloseHandle(manual);

    SetLastError(0);
    L("waitforinputidle self %x err %u", WaitForInputIdle(GetCurrentProcess(), 0), GetLastError());
    SetLastError(0);
    L("waitforinputidle event %x err %u", WaitForInputIdle(wait_done, 0), GetLastError());

    HANDLE f = CreateFileW(L"v32_link_src.txt", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    DWORD w;
    WriteFile(f, "linkdata", 8, &w, NULL);
    CloseHandle(f);
    DeleteFileW(L"v32_hard.txt");
    SetLastError(0);
    L("hardlink %d err %u", CreateHardLinkW(L"v32_hard.txt", L"v32_link_src.txt", NULL), GetLastError());
    f = CreateFileW(L"v32_hard.txt", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    char rb[16] = { 0 };
    ReadFile(f, rb, 8, &w, NULL);
    BY_HANDLE_FILE_INFORMATION bi;
    GetFileInformationByHandle(f, &bi);
    CloseHandle(f);
    L("hardlink read '%s' links %u", rb, bi.nNumberOfLinks);
    SetLastError(0);
    L("hardlink exists %d err %u", CreateHardLinkW(L"v32_hard.txt", L"v32_link_src.txt", NULL), GetLastError());
    SetLastError(0);
    L("hardlink missing %d err %u", CreateHardLinkW(L"v32_hard2.txt", L"v32_nosuch.txt", NULL), GetLastError());
    DeleteFileW(L"v32_hard.txt");
    DeleteFileW(L"v32_link_src.txt");

    HANDLE in = CreateFileW(L"v32.log", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    INPUT_RECORD ir[4];
    DWORD got = 77;
    SetLastError(0);
    L("peekconsoleinput file %d err %u", PeekConsoleInputA(in, ir, 4, &got), GetLastError());
    SetLastError(0);
    L("readconsoleinput file %d err %u", ReadConsoleInputW(in, ir, 4, &got), GetLastError());
    CloseHandle(in);
}

static void a2s(const char* tag, struct sockaddr* sa, int len) {
    char buf[128];
    DWORD n = sizeof buf;
    int r = WSAAddressToStringA(sa, len, NULL, buf, &n);
    if (r) L("a2s %s %d err %d need %u", tag, r, WSAGetLastError(), n);
    else L("a2s %s '%s' len %u", tag, buf, n);
}
static void s2a(const char* s, int af) {
    struct sockaddr_storage ss;
    memset(&ss, 0xcc, sizeof ss);
    int len = sizeof ss;
    int r = WSAStringToAddressA((char*)s, af, NULL, (struct sockaddr*)&ss, &len);
    if (r) { L("s2a '%s' %d err %d", s, r, WSAGetLastError()); return; }
    if (ss.ss_family == AF_INET) {
        struct sockaddr_in* a = (struct sockaddr_in*)&ss;
        L("s2a '%s' len %d fam %u port %u addr %x zero %x", s, len, ss.ss_family, ntohs(a->sin_port), ntohl(a->sin_addr.s_addr), *(DWORD*)a->sin_zero);
    } else {
        struct sockaddr_in6* a = (struct sockaddr_in6*)&ss;
        L("s2a '%s' len %d fam %u port %u last %x flow %u scope %u", s, len, ss.ss_family, ntohs(a->sin6_port), a->sin6_addr.s6_addr[15], a->sin6_flowinfo, a->sin6_scope_id);
    }
}
static void test_net(void) {
    WSADATA wd;
    WSAStartup(MAKEWORD(2, 2), &wd);
    struct sockaddr_in a4 = { 0 };
    a4.sin_family = AF_INET;
    a4.sin_port = htons(8080);
    a4.sin_addr.s_addr = htonl(0x7f000001);
    char host[NI_MAXHOST], serv[NI_MAXSERV];
    int r = getnameinfo((struct sockaddr*)&a4, sizeof a4, host, sizeof host, serv, sizeof serv, NI_NUMERICHOST | NI_NUMERICSERV);
    L("getnameinfo numeric %d '%s' '%s'", r, host, serv);
    r = getnameinfo((struct sockaddr*)&a4, sizeof a4, host, sizeof host, NULL, 0, NI_NUMERICHOST);
    L("getnameinfo hostonly %d '%s'", r, host);
    r = getnameinfo((struct sockaddr*)&a4, 4, host, sizeof host, serv, sizeof serv, NI_NUMERICHOST);
    L("getnameinfo short %d err %d", r, WSAGetLastError());
    r = getnameinfo((struct sockaddr*)&a4, sizeof a4, host, 4, NULL, 0, NI_NUMERICHOST);
    L("getnameinfo smallbuf %d", r);
    struct sockaddr_in6 a6 = { 0 };
    a6.sin6_family = AF_INET6;
    a6.sin6_port = htons(443);
    a6.sin6_addr.s6_addr[15] = 1;
    r = getnameinfo((struct sockaddr*)&a6, sizeof a6, host, sizeof host, serv, sizeof serv, NI_NUMERICHOST | NI_NUMERICSERV);
    L("getnameinfo v6 %d '%s' '%s'", r, host, serv);
    WCHAR wh[NI_MAXHOST], ws[NI_MAXSERV];
    r = GetNameInfoW((struct sockaddr*)&a4, sizeof a4, wh, NI_MAXHOST, ws, NI_MAXSERV, NI_NUMERICHOST | NI_NUMERICSERV);
    L("getnameinfow %d '%S' '%S'", r, wh, ws);
    r = getnameinfo((struct sockaddr*)&a4, sizeof a4, host, sizeof host, serv, sizeof serv, NI_NUMERICHOST);
    L("getnameinfo service %d '%s'", r, serv);
    a4.sin_port = htons(80);
    r = getnameinfo((struct sockaddr*)&a4, sizeof a4, host, sizeof host, serv, sizeof serv, NI_NUMERICHOST | NI_DGRAM);
    L("getnameinfo http dgram %d '%s'", r, serv);
    a4.sin_port = htons(8080);

    a2s("v4", (struct sockaddr*)&a4, sizeof a4);
    a4.sin_port = 0;
    a2s("v4 noport", (struct sockaddr*)&a4, sizeof a4);
    a2s("v4 short", (struct sockaddr*)&a4, 8);
    a2s("v6", (struct sockaddr*)&a6, sizeof a6);
    a6.sin6_port = 0;
    a6.sin6_scope_id = 3;
    a2s("v6 scope", (struct sockaddr*)&a6, sizeof a6);
    a6.sin6_scope_id = 0;
    a6.sin6_addr.s6_addr[0] = 0xfe;
    a6.sin6_addr.s6_addr[1] = 0x80;
    a6.sin6_addr.s6_addr[15] = 0x12;
    a2s("v6 linklocal", (struct sockaddr*)&a6, sizeof a6);
    char tiny[4];
    DWORD tn = sizeof tiny;
    a4.sin_port = htons(8080);
    r = WSAAddressToStringA((struct sockaddr*)&a4, sizeof a4, NULL, tiny, &tn);
    L("a2s tiny %d err %d need %u", r, WSAGetLastError(), tn);
    WCHAR wb[64];
    DWORD wn = 64;
    r = WSAAddressToStringW((struct sockaddr*)&a4, sizeof a4, NULL, wb, &wn);
    L("a2s w %d '%S' len %u", r, wb, wn);
    s2a("10.1.2.3", AF_INET);
    s2a("10.1.2.3:99", AF_INET);
    s2a("10.1.2", AF_INET);
    s2a("garbage", AF_INET);
    s2a("[::1]:500", AF_INET6);
    s2a("::1", AF_INET6);
    s2a("fe80::1%7", AF_INET6);
    s2a("10.1.2.3", AF_INET6);
    struct sockaddr_in sm4;
    int sl = 4;
    r = WSAStringToAddressA((char*)"1.2.3.4", AF_INET, NULL, (struct sockaddr*)&sm4, &sl);
    L("s2a small %d err %d len %d", r, WSAGetLastError(), sl);
    struct sockaddr_storage wss;
    int wl = sizeof wss;
    r = WSAStringToAddressW((WCHAR*)L"192.168.0.1:1234", AF_INET, NULL, (struct sockaddr*)&wss, &wl);
    L("s2a w %d port %u", r, ntohs(((struct sockaddr_in*)&wss)->sin_port));

    WSAEVENT we = WSACreateEvent();
    L("wsaevent wait %u", WSAWaitForMultipleEvents(1, &we, FALSE, 0, FALSE));
    L("wsasetevent %d wait %u", WSASetEvent(we), WSAWaitForMultipleEvents(1, &we, FALSE, 0, FALSE));
    L("manual still %u", WSAWaitForMultipleEvents(1, &we, FALSE, 0, FALSE));
    L("wsaresetevent %d wait %u", WSAResetEvent(we), WSAWaitForMultipleEvents(1, &we, FALSE, 0, FALSE));
    WSAEVENT two[2] = { WSACreateEvent(), we };
    WSASetEvent(two[1]);
    L("wait second %u", WSAWaitForMultipleEvents(2, two, FALSE, 10, FALSE));
    L("wait all %u", WSAWaitForMultipleEvents(2, two, TRUE, 10, FALSE));
    WSACloseEvent(two[0]);

    SOCKET u1 = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP), u2 = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    struct sockaddr_in b = { 0 };
    b.sin_family = AF_INET;
    b.sin_addr.s_addr = htonl(0x7f000001);
    bind(u2, (struct sockaddr*)&b, sizeof b);
    int bl = sizeof b;
    getsockname(u2, (struct sockaddr*)&b, &bl);
    char p1[] = "hello", p2[] = "world";
    WSABUF bufs[2] = { { 5, p1 }, { 5, p2 } };
    DWORD sent = 0;
    r = WSASendTo(u1, bufs, 2, &sent, 0, (struct sockaddr*)&b, sizeof b, NULL, NULL);
    L("wsasendto %d sent %u", r, sent);
    char rb1[4], rb2[16] = { 0 };
    WSABUF rbufs[2] = { { 4, rb1 }, { 15, rb2 } };
    DWORD got = 0, flags = 0;
    struct sockaddr_in from;
    int fl = sizeof from;
    r = WSARecvFrom(u2, rbufs, 2, &got, &flags, (struct sockaddr*)&from, &fl, NULL, NULL);
    L("wsarecvfrom %d got %u flags %u from loop %d fl %d split '%.4s' '%s'", r, got, flags, from.sin_addr.s_addr == htonl(0x7f000001), fl, rb1, rb2);
    u_long nb = 1;
    ioctlsocket(u2, FIONBIO, &nb);
    r = WSARecvFrom(u2, rbufs, 2, &got, &flags, (struct sockaddr*)&from, &fl, NULL, NULL);
    L("wsarecvfrom empty %d err %d", r, WSAGetLastError());
    closesocket(u1);
    closesocket(u2);

    ULONG need = 0;
    r = GetAdaptersAddresses(AF_UNSPEC, 0, NULL, NULL, &need);
    L("gaa probe %d need nonzero %d", r, need > 0);
    IP_ADAPTER_ADDRESSES* aa = (IP_ADAPTER_ADDRESSES*)HeapAlloc(GetProcessHeap(), 0, need);
    r = GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_INCLUDE_PREFIX, NULL, aa, &need);
    L("gaa %d", r);
    int loops = 0;
    for (IP_ADAPTER_ADDRESSES* p = aa; p; p = p->Next) {
        if (p->IfType != IF_TYPE_SOFTWARE_LOOPBACK) continue;
        loops++;
        L("loopback len %u oper %u name nonempty %d desc nonempty %d physlen %u ipv4 %d ipv6 %d", p->Length, p->OperStatus, p->AdapterName && p->AdapterName[0], p->Description && p->Description[0], p->PhysicalAddressLength, (p->Flags & IP_ADAPTER_IPV4_ENABLED) != 0, (p->Flags & IP_ADAPTER_IPV6_ENABLED) != 0);
        for (IP_ADAPTER_UNICAST_ADDRESS* u = p->FirstUnicastAddress; u; u = u->Next) {
            char s[64];
            DWORD sn = sizeof s;
            WSAAddressToStringA(u->Address.lpSockaddr, u->Address.iSockaddrLength, NULL, s, &sn);
            L("  unicast %s salen %d prefix %u dad %u", s, u->Address.iSockaddrLength, u->OnLinkPrefixLength, u->DadState);
        }
    }
    L("loopback adapters %d", loops);
    ULONG need4 = 0;
    GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, NULL, NULL, &need4);
    aa = (IP_ADAPTER_ADDRESSES*)HeapAlloc(GetProcessHeap(), 0, need4);
    r = GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, NULL, aa, &need4);
    int v6 = 0;
    for (IP_ADAPTER_ADDRESSES* p = aa; p; p = p->Next)
        for (IP_ADAPTER_UNICAST_ADDRESS* u = p->FirstUnicastAddress; u; u = u->Next) v6 |= u->Address.lpSockaddr->sa_family != AF_INET;
    L("gaa inet %d only v4 %d", r, !v6);
    ULONG zero = 0;
    L("gaa bad family %d", GetAdaptersAddresses(99, 0, NULL, NULL, &zero));
    WSACleanup();
}

static void dump_acl(const char* tag, PACL acl) {
    if (!acl) { L("%s acl null", tag); return; }
    L("%s acl rev %u size %u count %u", tag, acl->AclRevision, acl->AclSize, acl->AceCount);
    for (DWORD i = 0; i < acl->AceCount; i++) {
        ACE_HEADER* h = NULL;
        GetAce(acl, i, (void**)&h);
        ACCESS_ALLOWED_ACE* a = (ACCESS_ALLOWED_ACE*)h;
        char s[96] = "?";
        LPSTR ss = NULL;
        if (ConvertSidToStringSidA((PSID)&a->SidStart, &ss)) { lstrcpynA(s, ss, sizeof s); LocalFree(ss); }
        L("%s  ace %u type %u flags %x size %u mask %x sid %s", tag, i, h->AceType, h->AceFlags, h->AceSize, a->Mask, s);
    }
}
static void lookup(const char* tag, PSID sid) {
    WCHAR n[64], d[64];
    DWORD nn = 64, dn = 64;
    SID_NAME_USE use = 0;
    SetLastError(0);
    BOOL ok = LookupAccountSidW(NULL, sid, n, &nn, d, &dn, &use);
    if (ok) L("lookup %s '%S' '%S' %u %u use %u", tag, n, d, nn, dn, use);
    else L("lookup %s fail err %u", tag, GetLastError());
}
static void test_security(void) {
    SID_IDENTIFIER_AUTHORITY world = SECURITY_WORLD_SID_AUTHORITY, nt = SECURITY_NT_AUTHORITY;
    PSID everyone, users, admins, system, auth, unknown;
    AllocateAndInitializeSid(&world, 1, SECURITY_WORLD_RID, 0, 0, 0, 0, 0, 0, 0, &everyone);
    AllocateAndInitializeSid(&nt, 2, SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_USERS, 0, 0, 0, 0, 0, 0, &users);
    AllocateAndInitializeSid(&nt, 2, SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &admins);
    AllocateAndInitializeSid(&nt, 1, SECURITY_LOCAL_SYSTEM_RID, 0, 0, 0, 0, 0, 0, 0, &system);
    AllocateAndInitializeSid(&nt, 1, SECURITY_AUTHENTICATED_USER_RID, 0, 0, 0, 0, 0, 0, 0, &auth);
    AllocateAndInitializeSid(&nt, 4, 21, 1, 2, 3, 0, 0, 0, 0, &unknown);
    BYTE ab[256];
    PACL acl = (PACL)ab;
    L("initacl %d", InitializeAcl(acl, sizeof ab, ACL_REVISION));
    L("initacl small %d err %u", InitializeAcl((PACL)ab, 4, ACL_REVISION), GetLastError());
    InitializeAcl(acl, sizeof ab, ACL_REVISION);
    L("valid empty %d", IsValidAcl(acl));
    L("add allowed %d", AddAccessAllowedAce(acl, ACL_REVISION, 0x1F01FF, everyone));
    L("add denied %d", AddAccessDeniedAce(acl, ACL_REVISION, FILE_WRITE_DATA, users));
    L("add allowed ex %d", AddAccessAllowedAceEx(acl, ACL_REVISION, CONTAINER_INHERIT_ACE | OBJECT_INHERIT_ACE, GENERIC_READ, admins));
    dump_acl("built", acl);
    ACL_SIZE_INFORMATION si;
    L("aclinfo %d count %u used %u free %u", GetAclInformation(acl, &si, sizeof si, AclSizeInformation), si.AceCount, si.AclBytesInUse, si.AclBytesFree);
    ACL_REVISION_INFORMATION ri;
    L("aclrev %d %u", GetAclInformation(acl, &ri, sizeof ri, AclRevisionInformation), ri.AclRevision);
    void* ap = NULL;
    SetLastError(0);
    L("getace oob %d err %u", GetAce(acl, 9, &ap), GetLastError());
    BYTE tiny[16];
    InitializeAcl((PACL)tiny, sizeof tiny, ACL_REVISION);
    SetLastError(0);
    L("add full %d err %u", AddAccessAllowedAce((PACL)tiny, ACL_REVISION, 1, everyone), GetLastError());
    BYTE ab2[128];
    InitializeAcl((PACL)ab2, sizeof ab2, ACL_REVISION);
    ACE_HEADER* first = NULL;
    GetAce(acl, 0, (void**)&first);
    L("addace %d", AddAce((PACL)ab2, ACL_REVISION, MAXDWORD, first, first->AceSize));
    dump_acl("copied", (PACL)ab2);

    SECURITY_DESCRIPTOR sd;
    L("initsd %d rev %u ctl %x", InitializeSecurityDescriptor(&sd, SECURITY_DESCRIPTOR_REVISION), sd.Revision, sd.Control);
    L("setdacl %d ctl %x", SetSecurityDescriptorDacl(&sd, TRUE, acl, FALSE), sd.Control);
    BOOL present = 0, def = 1;
    PACL got = NULL;
    L("getdacl %d present %d def %d same %d", GetSecurityDescriptorDacl(&sd, &present, &got, &def), present, def, got == acl);
    L("setowner %d ctl %x", SetSecurityDescriptorOwner(&sd, admins, TRUE), sd.Control);
    PSID own = NULL;
    L("getowner %d same %d def %d", GetSecurityDescriptorOwner(&sd, &own, &def), own == admins, def);
    L("setgroup %d", SetSecurityDescriptorGroup(&sd, users, FALSE));
    L("valid sd %d len %u", IsValidSecurityDescriptor(&sd), GetSecurityDescriptorLength(&sd));
    SECURITY_DESCRIPTOR_CONTROL ctl = 0;
    DWORD sdrev = 0;
    L("getctl %d %x rev %u", GetSecurityDescriptorControl(&sd, &ctl, &sdrev), ctl, sdrev);
    SetSecurityDescriptorDacl(&sd, FALSE, NULL, FALSE);
    L("cleardacl ctl %x", sd.Control);

    TRUSTEE_W tr;
    memset(&tr, 0xcc, sizeof tr);
    BuildTrusteeWithSidW(&tr, everyone);
    L("trustee multi %d op %u form %u type %u name %d", tr.pMultipleTrustee == NULL, tr.MultipleTrusteeOperation, tr.TrusteeForm, tr.TrusteeType, tr.ptstrName == (LPWSTR)everyone);
    EXPLICIT_ACCESS_W ea[2];
    memset(ea, 0, sizeof ea);
    ea[0].grfAccessPermissions = GENERIC_READ;
    ea[0].grfAccessMode = GRANT_ACCESS;
    ea[0].grfInheritance = NO_INHERITANCE;
    BuildTrusteeWithSidW(&ea[0].Trustee, everyone);
    ea[1].grfAccessPermissions = FILE_WRITE_DATA;
    ea[1].grfAccessMode = DENY_ACCESS;
    ea[1].grfInheritance = SUB_CONTAINERS_AND_OBJECTS_INHERIT;
    BuildTrusteeWithSidW(&ea[1].Trustee, users);
    PACL na = NULL;
    L("setentries new %u", SetEntriesInAclW(2, ea, NULL, &na));
    dump_acl("new", na);
    DWORD mask = 0;
    BuildTrusteeWithSidW(&tr, everyone);
    L("effective everyone %u %x", GetEffectiveRightsFromAclW(na, &tr, &mask), mask);
    BuildTrusteeWithSidW(&tr, users);
    L("effective users %u %x", GetEffectiveRightsFromAclW(na, &tr, &mask), mask);
    LocalFree(na);
    DWORD eb[32];
    InitializeAcl((PACL)eb, sizeof eb, ACL_REVISION);
    AddAccessDeniedAce((PACL)eb, ACL_REVISION, FILE_WRITE_DATA, users);
    AddAccessAllowedAce((PACL)eb, ACL_REVISION, 0x1F01FF, everyone);
    AddAccessAllowedAce((PACL)eb, ACL_REVISION, FILE_READ_DATA | DELETE, admins);
    GetAclInformation((PACL)eb, &si, sizeof si, AclSizeInformation);
    ((PACL)eb)->AclSize = (WORD)si.AclBytesInUse;
    BuildTrusteeWithSidW(&tr, everyone);
    L("effective2 everyone %u %x", GetEffectiveRightsFromAclW((PACL)eb, &tr, &mask), mask);
    BuildTrusteeWithSidW(&tr, users);
    L("effective2 users %u %x", GetEffectiveRightsFromAclW((PACL)eb, &tr, &mask), mask);
    BuildTrusteeWithSidW(&tr, admins);
    L("effective2 admins %u %x", GetEffectiveRightsFromAclW((PACL)eb, &tr, &mask), mask);
    BuildTrusteeWithSidW(&tr, system);
    L("effective2 system %u %x", GetEffectiveRightsFromAclW((PACL)eb, &tr, &mask), mask);
    memset(ea, 0, sizeof ea);
    ea[0].grfAccessPermissions = 0x1;
    ea[0].grfAccessMode = SET_ACCESS;
    BuildTrusteeWithSidW(&ea[0].Trustee, everyone);
    ea[1].grfAccessMode = REVOKE_ACCESS;
    BuildTrusteeWithSidW(&ea[1].Trustee, users);
    na = NULL;
    L("setentries merge %u", SetEntriesInAclW(2, ea, acl, &na));
    dump_acl("merged", na);
    LocalFree(na);
    memset(ea, 0, sizeof ea);
    ea[0].grfAccessPermissions = 0x2;
    ea[0].grfAccessMode = GRANT_ACCESS;
    BuildTrusteeWithSidW(&ea[0].Trustee, admins);
    na = NULL;
    L("setentries grant existing %u", SetEntriesInAclW(1, ea, acl, &na));
    dump_acl("granted", na);
    LocalFree(na);
    na = NULL;
    L("setentries none %u", SetEntriesInAclW(0, NULL, NULL, &na));
    dump_acl("none", na);
    if (na) LocalFree(na);

    lookup("everyone", everyone);
    lookup("users", users);
    lookup("admins", admins);
    lookup("system", system);
    lookup("auth", auth);
    lookup("unknown", unknown);
    WCHAR n[2], d[2];
    DWORD nn = 2, dn = 2;
    SID_NAME_USE use;
    SetLastError(0);
    L("lookup small %d err %u need %u %u", LookupAccountSidW(NULL, system, n, &nn, d, &dn, &use), GetLastError(), nn, dn);
    HANDLE tok = NULL;
    OpenProcessToken(GetCurrentProcess(), TOKEN_ALL_ACCESS, &tok);
    BYTE tu[256];
    DWORD tl = 0;
    GetTokenInformation(tok, TokenUser, tu, sizeof tu, &tl);
    PSID me = ((TOKEN_USER*)tu)->User.Sid;
    WCHAR un[64], dom[64], gu[64];
    DWORD unl = 64, doml = 64, gul = 64;
    GetUserNameW(gu, &gul);
    L("lookup self %d same name %d use %u", LookupAccountSidW(NULL, me, un, &unl, dom, &doml, &use), !lstrcmpiW(un, gu), use);
    HANDLE dup = NULL;
    L("duptoken %d", DuplicateToken(tok, SecurityImpersonation, &dup));
    TOKEN_TYPE tt = 0;
    L("toktype %d %u", GetTokenInformation(dup, TokenType, &tt, sizeof tt, &tl), tt);
    L("toktype primary %d %u", GetTokenInformation(tok, TokenType, &tt, sizeof tt, &tl), tt);
    HANDLE th = NULL;
    SetLastError(0);
    L("threadtoken before %d err %u", OpenThreadToken(GetCurrentThread(), TOKEN_QUERY, TRUE, &th), GetLastError());
    L("impersonate %d", ImpersonateLoggedOnUser(dup));
    L("threadtoken during %d", OpenThreadToken(GetCurrentThread(), TOKEN_QUERY, TRUE, &th));
    if (th) CloseHandle(th);
    L("revert %d", RevertToSelf());
    SetLastError(0);
    L("threadtoken after %d err %u", OpenThreadToken(GetCurrentThread(), TOKEN_QUERY, TRUE, &th), GetLastError());
    SetLastError(0);
    L("impersonate bad %d err %u", ImpersonateLoggedOnUser((HANDLE)0x1234), GetLastError());
    CloseHandle(dup);
    CloseHandle(tok);
    GENERIC_MAPPING gm = { FILE_GENERIC_READ, FILE_GENERIC_WRITE, FILE_GENERIC_EXECUTE, FILE_ALL_ACCESS };
    DWORD m = GENERIC_READ | GENERIC_WRITE | 0x10;
    MapGenericMask(&m, &gm);
    L("mapgeneric %x", m);

    HANDLE f = CreateFileW(L"v32_sec.txt", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    CloseHandle(f);
    PSID owner = NULL;
    PACL dacl = NULL;
    PSECURITY_DESCRIPTOR psd = NULL;
    DWORD r = GetNamedSecurityInfoW(L"v32_sec.txt", SE_FILE_OBJECT, OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION, &owner, NULL, &dacl, NULL, &psd);
    L("getnamedsec %u owner valid %d dacl %d sd %d inside %d", r, owner && IsValidSid(owner), dacl != NULL, psd != NULL, (BYTE*)owner > (BYTE*)psd && (BYTE*)owner < (BYTE*)psd + GetSecurityDescriptorLength(psd));
    LocalFree(psd);
    L("getnamedsec missing %u", GetNamedSecurityInfoW(L"v32_nosuch.txt", SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, NULL, NULL, &dacl, NULL, &psd));
    L("setnamedsec %u", SetNamedSecurityInfoW((LPWSTR)L"v32_sec.txt", SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, NULL, NULL, acl, NULL));
    L("setnamedsec missing %u", SetNamedSecurityInfoW((LPWSTR)L"v32_nosuch.txt", SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, NULL, NULL, acl, NULL));
    DeleteFileW(L"v32_sec.txt");
    FreeSid(everyone);
    FreeSid(users);
    FreeSid(admins);
    FreeSid(system);
    FreeSid(auth);
    FreeSid(unknown);
}

int main(void) {
    lg = CreateFileA("v32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    L("== safearray");
    test_safearray();
    L("== version");
    test_version();
    L("== process");
    test_process();
    L("== net");
    test_net();
    L("== security");
    test_security();
    L("== done");
    CloseHandle(lg);
    return 0;
}
