#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincrypt.h>
#include <commctrl.h>

#ifdef __MINGW32__
void* memset(void* d, int v, size_t n) { volatile unsigned char* p = d; while (n--) *p++ = (unsigned char)v; return d; }
void* memcpy(void* d, const void* s, size_t n) { volatile unsigned char* p = d; const unsigned char* q = s; while (n--) *p++ = *q++; return d; }
void __main(void) {}
int main(void);
void mainCRTStartup(void) { ExitProcess((UINT)main()); }
#endif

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
#define E() GetLastError()
static void R(const char* what, const RECT* r) { L("%s %d %d %d %d", what, r->left, r->top, r->right, r->bottom); }

static void test_rects(void) {
    RECT a, b, c;
    SetRect(&a, 0, 0, 10, 10);
    SetRect(&b, 5, 5, 15, 20);
    L("intersect %d", IntersectRect(&c, &a, &b));
    R("intersect rect", &c);
    L("union %d", UnionRect(&c, &a, &b));
    R("union rect", &c);
    SetRect(&b, 20, 20, 30, 30);
    L("intersect disjoint %d", IntersectRect(&c, &a, &b));
    R("disjoint rect", &c);
    SetRect(&b, 0, 0, 5, 10);
    L("subtract %d", SubtractRect(&c, &a, &b));
    R("subtract rect", &c);
    SetRect(&b, 2, 2, 5, 5);
    L("subtract inner %d", SubtractRect(&c, &a, &b));
    R("subtract inner rect", &c);
    L("equal %d %d", EqualRect(&a, &a), EqualRect(&a, &b));
    SetRect(&c, 3, 3, 3, 9);
    L("empty %d %d", IsRectEmpty(&c), IsRectEmpty(&a));
    SetRectEmpty(&c);
    R("set empty", &c);
    CopyRect(&c, &a);
    OffsetRect(&c, -3, 4);
    R("offset", &c);
    InflateRect(&c, 2, -1);
    R("inflate", &c);
    POINT p = { 10, 5 };
    L("pt in rect edge %d inside %d", PtInRect(&a, p), PtInRect(&a, (POINT){ 9, 9 }));
    SetRect(&c, 10, 10, 0, 0);
    L("union with inverted %d", UnionRect(&c, &c, &a));
    R("union inverted rect", &c);
    RECT w = { 0, 0, 640, 480 };
    AdjustWindowRect(&w, WS_OVERLAPPEDWINDOW, FALSE);
    R("adjust overlapped", &w);
    SetRect(&w, 0, 0, 640, 480);
    AdjustWindowRectEx(&w, WS_POPUP, FALSE, 0);
    R("adjust popup", &w);
    SetRect(&w, 0, 0, 640, 480);
    AdjustWindowRectEx(&w, WS_CAPTION | WS_SYSMENU, TRUE, 0);
    R("adjust caption menu", &w);
    SetRect(&w, 0, 0, 640, 480);
    AdjustWindowRectEx(&w, WS_OVERLAPPED | WS_THICKFRAME, FALSE, WS_EX_CLIENTEDGE);
    R("adjust thick clientedge", &w);
    POINT pts[2] = { { 1, 2 }, { 3, 4 } };
    L("map points same window %d", MapWindowPoints(NULL, NULL, pts, 2));
}

static char trace[512];
static int tn;
static void T(const char* s) { while (*s && tn < 500) trace[tn++] = *s++; trace[tn++] = ' '; trace[tn] = 0; }
static LPARAM create_param;
static int destroyed;
static LRESULT CALLBACK wp(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_NCCREATE: T("nccreate"); break;
    case WM_CREATE: T("create"); create_param = (LPARAM)((CREATESTRUCTA*)l)->lpCreateParams; return 0;
    case WM_DESTROY: T("destroy"); destroyed++; return 0;
    case WM_NCDESTROY: T("ncdestroy"); break;
    case WM_USER + 1: return (LRESULT)(w * 3 + l);
    case WM_CLOSE: T("close"); break;
    case WM_SETTEXT: T("settext"); break;
    case WM_GETTEXT: T("gettext"); break;
    }
    return DefWindowProcA(h, m, w, l);
}

static void test_windows(void) {
    HINSTANCE hi = GetModuleHandleA(NULL);
    WNDCLASSEXA wc = { sizeof wc };
    wc.lpfnWndProc = wp;
    wc.hInstance = hi;
    wc.lpszClassName = "y0testclass";
    wc.cbWndExtra = 16;
    ATOM at = RegisterClassExA(&wc);
    L("register class %d", at != 0);
    L("register again %d err %lu", RegisterClassExA(&wc) != 0, E());
    WNDCLASSEXA got = { sizeof got };
    L("class info %d extra %d proc ok %d", GetClassInfoExA(hi, "y0testclass", &got) == at, got.cbWndExtra, got.lpfnWndProc == wp);
    L("class info missing %d err %lu", GetClassInfoExA(hi, "nosuchclass", &got), E());
    L("create bad class %d err %lu", CreateWindowExA(0, "nosuchclass", "x", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, NULL, NULL, hi, NULL) != NULL, E());
    HWND h = CreateWindowExA(0, "y0testclass", "hello", WS_OVERLAPPEDWINDOW, 10, 20, 300, 200, NULL, NULL, hi, (LPVOID)0x1234);
    L("create %d trace %s", h != NULL, trace);
    tn = 0; trace[0] = 0;
    L("create param %lx", (long)create_param);
    L("is window %d visible %d", IsWindow(h), IsWindowVisible(h));
    char t[64];
    L("text len %d", GetWindowTextLengthA(h));
    L("get text %d '%s'", GetWindowTextA(h, t, sizeof t), t);
    L("set text %d", SetWindowTextA(h, "world!"));
    L("get text %d '%s' small %d '%s'", GetWindowTextA(h, t, sizeof t), t, GetWindowTextA(h, t, 4), t);
    L("text trace %s", trace);
    tn = 0; trace[0] = 0;
    L("style %lx exstyle %lx", (unsigned long)GetWindowLongA(h, GWL_STYLE), (unsigned long)GetWindowLongA(h, GWL_EXSTYLE));
    SetLastError(0);
    L("userdata old %ld err %lu", (long)SetWindowLongPtrA(h, GWLP_USERDATA, 77), E());
    L("userdata %ld", (long)GetWindowLongPtrA(h, GWLP_USERDATA));
    L("extra set %ld get %ld", (long)SetWindowLongPtrA(h, 8, 99), (long)GetWindowLongPtrA(h, 8));
    SetLastError(0);
    L("extra out of range %ld err %lu", (long)GetWindowLongPtrA(h, 16), E());
    L("wndproc ok %d", (WNDPROC)GetWindowLongPtrA(h, GWLP_WNDPROC) == wp);
    RECT r;
    GetWindowRect(h, &r);
    R("window rect", &r);
    GetClientRect(h, &r);
    L("client rect origin %d %d", r.left, r.top);
    RECT adj = { 0, 0, 0, 0 };
    AdjustWindowRect(&adj, WS_OVERLAPPEDWINDOW, FALSE);
    L("client size %d %d", r.right, r.bottom);
    L("client matches adjust %d", r.right == 300 - (adj.right - adj.left) && r.bottom == 200 - (adj.bottom - adj.top));
    L("move %d", MoveWindow(h, 50, 60, 400, 300, FALSE));
    GetWindowRect(h, &r);
    R("moved rect", &r);
    L("setpos %d", SetWindowPos(h, NULL, 70, 80, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE));
    GetWindowRect(h, &r);
    R("setpos rect", &r);
    POINT p = { 0, 0 };
    ClientToScreen(h, &p);
    L("client to screen %d %d", p.x - r.left, p.y - r.top);
    ScreenToClient(h, &p);
    L("screen to client %d %d", p.x, p.y);
    L("send user %ld", (long)SendMessageA(h, WM_USER + 1, 5, 2));
    MSG m;
    while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) {}
    L("post %d", PostMessageA(h, WM_USER + 7, 11, 22));
    L("post thread %d", PostThreadMessageA(GetCurrentThreadId(), WM_USER + 8, 33, 44));
    L("peek filter miss %d", PeekMessageA(&m, NULL, WM_USER + 100, WM_USER + 200, PM_NOREMOVE));
    L("peek noremove %d msg %x", PeekMessageA(&m, NULL, WM_USER, WM_USER + 50, PM_NOREMOVE), m.message - WM_USER);
    L("peek remove %d msg %x w %d l %d hwnd ok %d", PeekMessageA(&m, NULL, WM_USER + 7, WM_USER + 7, PM_REMOVE), m.message - WM_USER, (int)m.wParam, (int)m.lParam, m.hwnd == h);
    L("peek thread msg %d msg %x hwnd null %d", PeekMessageA(&m, (HWND)-1, 0, 0, PM_REMOVE), m.message - WM_USER, m.hwnd == NULL);
    L("peek empty %d", PeekMessageA(&m, NULL, WM_USER, WM_USER + 50, PM_REMOVE));
    L("timer %d", (int)SetTimer(h, 5, 10, NULL));
    DWORD t0 = GetTickCount();
    int got_timer = 0;
    while (GetTickCount() - t0 < 2000 && !got_timer) {
        if (PeekMessageA(&m, h, WM_TIMER, WM_TIMER, PM_REMOVE)) got_timer = (int)m.wParam;
        else Sleep(1);
    }
    L("timer fired id %d", got_timer);
    L("kill timer %d again %d", KillTimer(h, 5), KillTimer(h, 5));
    L("send close");
    SendMessageA(h, WM_CLOSE, 0, 0);
    L("close trace %s", trace);
    tn = 0; trace[0] = 0;
    L("is window after %d destroyed %d", IsWindow(h), destroyed);
    L("destroy again %d err %lu", DestroyWindow(h), E());
    PostQuitMessage(7);
    BOOL gm = GetMessageA(&m, NULL, 0, 0);
    L("getmessage quit %d msg %x w %d", gm, m.message, (int)m.wParam);
    L("unregister %d", UnregisterClassA("y0testclass", hi));
    L("unregister again %d err %lu", UnregisterClassA("y0testclass", hi), E());
}

static void test_input(void) {
    L("vk to vsc A %x enter %x space %x", MapVirtualKeyA('A', MAPVK_VK_TO_VSC), MapVirtualKeyA(VK_RETURN, MAPVK_VK_TO_VSC), MapVirtualKeyA(VK_SPACE, MAPVK_VK_TO_VSC));
    L("vsc to vk 1e %x 1c %x 39 %x", MapVirtualKeyA(0x1e, MAPVK_VSC_TO_VK), MapVirtualKeyA(0x1c, MAPVK_VSC_TO_VK), MapVirtualKeyA(0x39, MAPVK_VSC_TO_VK));
    L("vk to char A %x 1 %x", MapVirtualKeyA('A', MAPVK_VK_TO_CHAR), MapVirtualKeyA('1', MAPVK_VK_TO_CHAR));
    L("vkkeyscan a %x A %x 1 %x", (unsigned)(USHORT)VkKeyScanA('a'), (unsigned)(USHORT)VkKeyScanA('A'), (unsigned)(USHORT)VkKeyScanA('1'));
    char kn[32];
    int n = GetKeyNameTextA(0x1e << 16, kn, sizeof kn);
    L("key name A %d '%s'", n, kn);
    n = GetKeyNameTextA(0x1c << 16, kn, sizeof kn);
    L("key name enter %d '%s'", n, kn);
    L("keystate shift %x", (unsigned)(USHORT)GetKeyState(VK_SHIFT) & 0x8000);
    BYTE ks[256];
    L("keyboard state %d", GetKeyboardState(ks));
    L("doubleclick %u", GetDoubleClickTime());
    L("swap buttons %d", GetSystemMetrics(SM_SWAPBUTTON));
    L("mouse present %d buttons %d", GetSystemMetrics(SM_MOUSEPRESENT), GetSystemMetrics(SM_CMOUSEBUTTONS) >= 2);
    L("screen sane %d", GetSystemMetrics(SM_CXSCREEN) >= 640 && GetSystemMetrics(SM_CYSCREEN) >= 480);
    L("caption %d frame %d %d", GetSystemMetrics(SM_CYCAPTION), GetSystemMetrics(SM_CXSIZEFRAME), GetSystemMetrics(SM_CXPADDEDBORDER));
    L("virtual screen sane %d", GetSystemMetrics(SM_CXVIRTUALSCREEN) >= GetSystemMetrics(SM_CXSCREEN));
    L("monitors %d", GetSystemMetrics(SM_CMONITORS) >= 1);
    RECT wa;
    L("workarea %d sane %d", SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0), wa.right > wa.left && wa.bottom > wa.top);
    int ms = 0;
    L("mouse speed %d %d", SystemParametersInfoA(SPI_GETMOUSESPEED, 0, &ms, 0), ms);
    POINT cp;
    L("cursor pos %d", GetCursorPos(&cp));
    L("show cursor %d %d", ShowCursor(FALSE), ShowCursor(TRUE));
    HMONITOR mon = MonitorFromPoint((POINT){ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi = { sizeof mi };
    L("monitor info %d primary %d origin %d %d", GetMonitorInfoA(mon, &mi), (int)(mi.dwFlags & MONITORINFOF_PRIMARY), mi.rcMonitor.left, mi.rcMonitor.top);
    DEVMODEA dm = { 0 };
    dm.dmSize = sizeof dm;
    L("display settings %d bpp %lu sane %d", EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &dm), dm.dmBitsPerPel, dm.dmPelsWidth >= 640);
    DISPLAY_DEVICEA dd = { sizeof dd };
    L("display device %d primary %d", EnumDisplayDevicesA(NULL, 0, &dd, 0), (dd.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE) != 0);
}

static void hex(char* o, const BYTE* b, int n) {
    static const char d[] = "0123456789abcdef";
    for (int i = 0; i < n; i++) { o[2 * i] = d[b[i] >> 4]; o[2 * i + 1] = d[b[i] & 15]; }
    o[2 * n] = 0;
}

static void test_registry(void) {
    HKEY k, s;
    DWORD disp = 0;
    RegDeleteTreeA(HKEY_CURRENT_USER, "Software\\y0test");
    L("create %ld disp %lu", RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\y0test", 0, NULL, 0, KEY_ALL_ACCESS, NULL, &k, &disp), disp);
    HKEY k2;
    L("create again %ld disp %lu", RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\y0test", 0, NULL, 0, KEY_ALL_ACCESS, NULL, &k2, &disp), disp);
    RegCloseKey(k2);
    DWORD dv = 0x12345678;
    L("set dword %ld", RegSetValueExA(k, "Dw", 0, REG_DWORD, (BYTE*)&dv, 4));
    L("set sz %ld", RegSetValueExA(k, "Str", 0, REG_SZ, (const BYTE*)"hello", 6));
    BYTE bin[5] = { 1, 2, 3, 4, 5 };
    L("set bin %ld", RegSetValueExA(k, "Bin", 0, REG_BINARY, bin, 5));
    ULONGLONG qv = 0x1122334455667788ull;
    L("set qword %ld", RegSetValueExA(k, "Qw", 0, REG_QWORD, (BYTE*)&qv, 8));
    L("set multi %ld", RegSetValueExA(k, "Multi", 0, REG_MULTI_SZ, (const BYTE*)"a\0bc\0\0", 6));
    L("set expand %ld", RegSetValueExA(k, "Exp", 0, REG_EXPAND_SZ, (const BYTE*)"%SystemRoot%\\x", 15));
    L("set default %ld", RegSetValueExA(k, NULL, 0, REG_SZ, (const BYTE*)"def", 4));
    DWORD type = 0, size = 0;
    L("query size %ld type %lu size %lu", RegQueryValueExA(k, "Str", NULL, &type, NULL, &size), type, size);
    char buf[64];
    size = 3;
    L("query small %ld size %lu", RegQueryValueExA(k, "Str", NULL, &type, (BYTE*)buf, &size), size);
    size = sizeof buf;
    L("query str %ld '%s' size %lu", RegQueryValueExA(k, "Str", NULL, &type, (BYTE*)buf, &size), buf, size);
    DWORD out = 0;
    size = 4;
    L("query dword %ld %lx type %lu", RegQueryValueExA(k, "Dw", NULL, &type, (BYTE*)&out, &size), out, type);
    size = sizeof buf;
    L("query bin %ld size %lu last %d", RegQueryValueExA(k, "Bin", NULL, &type, (BYTE*)buf, &size), size, buf[4]);
    size = sizeof buf;
    L("query default %ld '%s'", RegQueryValueExA(k, "", NULL, &type, (BYTE*)buf, &size), buf);
    L("query missing %ld", RegQueryValueExA(k, "Nope", NULL, &type, NULL, &size));
    size = 4;
    out = 0;
    L("getvalue dword %ld %lx", RegGetValueA(HKEY_CURRENT_USER, "Software\\y0test", "Dw", RRF_RT_REG_DWORD, &type, &out, &size), out);
    size = 4;
    L("getvalue wrong type %ld", RegGetValueA(HKEY_CURRENT_USER, "Software\\y0test", "Str", RRF_RT_REG_DWORD, &type, &out, &size));
    size = sizeof buf;
    L("getvalue expand %ld '%s'", RegGetValueA(k, NULL, "Exp", RRF_RT_REG_SZ, &type, buf, &size), buf);
    size = sizeof buf;
    L("getvalue noexpand %ld '%s' type %lu", RegGetValueA(k, NULL, "Exp", RRF_RT_ANY | RRF_NOEXPAND, &type, buf, &size), buf, type);
    L("subkey b %ld", RegCreateKeyExA(k, "bsub", 0, NULL, 0, KEY_ALL_ACCESS, NULL, &s, NULL));
    RegCloseKey(s);
    L("subkey a %ld", RegCreateKeyExA(k, "Asub\\deep", 0, NULL, 0, KEY_ALL_ACCESS, NULL, &s, NULL));
    RegCloseKey(s);
    DWORD nsub = 0, nval = 0, maxsub = 0, maxval = 0, maxdata = 0;
    L("info %ld subkeys %lu values %lu maxsub %lu maxval %lu maxdata %lu", RegQueryInfoKeyA(k, NULL, NULL, NULL, &nsub, &maxsub, NULL, &nval, &maxval, &maxdata, NULL, NULL), nsub, nval, maxsub, maxval, maxdata);
    for (DWORD i = 0;; i++) {
        char nm[64];
        DWORD nl = sizeof nm;
        LONG e = RegEnumKeyExA(k, i, nm, &nl, NULL, NULL, NULL, NULL);
        if (e) { L("enum keys end %ld at %lu", e, i); break; }
        L("enum key %lu '%s' len %lu", i, nm, nl);
    }
    int cnt = 0;
    for (DWORD i = 0;; i++) {
        char nm[64];
        DWORD nl = sizeof nm;
        LONG e = RegEnumValueA(k, i, nm, &nl, NULL, &type, NULL, NULL);
        if (e) { L("enum values end %ld count %d", e, cnt); break; }
        cnt++;
    }
    L("delete key with children %ld", RegDeleteKeyA(k, "Asub"));
    L("delete leaf %ld", RegDeleteKeyA(k, "Asub\\deep"));
    L("delete now %ld", RegDeleteKeyA(k, "Asub"));
    L("delete value %ld again %ld", RegDeleteValueA(k, "Bin"), RegDeleteValueA(k, "Bin"));
    L("open missing %ld", RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\y0test\\nope", 0, KEY_READ, &s));
    L("open existing %ld", RegOpenKeyExA(HKEY_CURRENT_USER, "SOFTWARE\\Y0TEST\\BSUB", 0, KEY_READ, &s));
    RegCloseKey(s);
    RegCloseKey(k);
    L("delete tree %ld", RegDeleteTreeA(HKEY_CURRENT_USER, "Software\\y0test"));
    L("open after delete %ld", RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\y0test", 0, KEY_READ, &s));
    L("hklm cv %ld", RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", 0, KEY_READ, &k));
    size = sizeof buf;
    L("product name %ld", RegQueryValueExA(k, "ProductName", NULL, &type, (BYTE*)buf, &size));
    size = sizeof buf;
    L("current build %ld '%s'", RegQueryValueExA(k, "CurrentBuildNumber", NULL, &type, (BYTE*)buf, &size), buf[0] ? "set" : "empty");
    RegCloseKey(k);
    L("close invalid %ld", RegCloseKey((HKEY)0x1234));
}

static void test_advapi(void) {
    char un[256];
    DWORD n = sizeof un;
    L("username %d len ok %d", GetUserNameA(un, &n), n > 1 && n < 256);
    n = 1;
    L("username small %d err %lu", GetUserNameA(un, &n), E());
    HCRYPTPROV p;
    L("acquire %d", CryptAcquireContextA(&p, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT));
    BYTE r1[16] = { 0 }, r2[16] = { 0 };
    L("genrandom %d", CryptGenRandom(p, 16, r1));
    CryptGenRandom(p, 16, r2);
    int same = 1;
    for (int i = 0; i < 16; i++) if (r1[i] != r2[i]) same = 0;
    L("random differs %d", !same);
    static const ALG_ID algs[] = { CALG_MD5, CALG_SHA1, CALG_SHA_256 };
    static const char* names[] = { "md5", "sha1", "sha256" };
    for (int a = 0; a < 3; a++) {
        HCRYPTHASH hh;
        BYTE d[32];
        DWORD dl = sizeof d, hl = 0, hs = 4;
        char hx[65];
        BOOL ok = CryptCreateHash(p, algs[a], 0, 0, &hh);
        CryptHashData(hh, (const BYTE*)"ab", 2, 0);
        CryptHashData(hh, (const BYTE*)"c", 1, 0);
        CryptGetHashParam(hh, HP_HASHSIZE, (BYTE*)&hl, &hs, 0);
        BOOL g = CryptGetHashParam(hh, HP_HASHVAL, d, &dl, 0);
        hex(hx, d, (int)dl);
        L("%s %d %d size %lu %s", names[a], ok, g, hl, hx);
        CryptDestroyHash(hh);
    }
    L("release %d", CryptReleaseContext(p, 0));
    HANDLE tok;
    L("open token %d", OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok));
    TOKEN_ELEVATION te;
    DWORD rl;
    L("token elevation %d", GetTokenInformation(tok, TokenElevation, &te, sizeof te, &rl));
    CloseHandle(tok);
}

int main(void) {
    lg = CreateFileA("u32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    L("== rects");
    test_rects();
    L("== windows");
    test_windows();
    L("== input");
    test_input();
    L("== registry");
    test_registry();
    L("== advapi");
    test_advapi();
    L("== comctl32");
    INITCOMMONCONTROLSEX icc = { sizeof icc, ICC_WIN95_CLASSES };
    L("init common controls ex %d", InitCommonControlsEx(&icc));
    INITCOMMONCONTROLSEX bad = { 0, ICC_WIN95_CLASSES };
    L("init common controls ex bad size %d", InitCommonControlsEx(&bad));
    L("== done");
    CloseHandle(lg);
    return 0;
}
