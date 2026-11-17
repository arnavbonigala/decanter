#include <windows.h>
#include <stdarg.h>

#ifdef __MINGW32__
void* memset(void* d, int v, size_t n) { volatile unsigned char* p = d; while (n--) *p++ = (unsigned char)v; return d; }
void* memcpy(void* d, const void* s, size_t n) { volatile unsigned char* p = d; const unsigned char* q = s; while (n--) *p++ = *q++; return d; }
void __main(void) {}
int main(void);
void mainCRTStartup(void) { ExitProcess((UINT)main()); }
#endif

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
static DWORD E(void) { return GetLastError(); }
static unsigned long X(DWORD v) { return (unsigned long)v; }

static HBITMAP dib(int w, int h, int bpp, int topdown, void** bits) {
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = topdown ? -h : h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = (WORD)bpp;
    bi.bmiHeader.biCompression = BI_RGB;
    return CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, bits, NULL, 0);
}

int main(void) {
    lg = CreateFileA("g32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    L("== stock objects");
    L("types brush %lu pen %lu font %lu palette %lu", X(GetObjectType(GetStockObject(WHITE_BRUSH))), X(GetObjectType(GetStockObject(BLACK_PEN))),
      X(GetObjectType(GetStockObject(DEFAULT_GUI_FONT))), X(GetObjectType(GetStockObject(DEFAULT_PALETTE))));
    LOGBRUSH lb;
    L("white brush size %d style %u color %06lx", GetObject(GetStockObject(WHITE_BRUSH), sizeof lb, &lb), lb.lbStyle, X(lb.lbColor));
    GetObject(GetStockObject(NULL_BRUSH), sizeof lb, &lb);
    L("null brush style %u", lb.lbStyle);
    LOGPEN lp;
    L("black pen size %d style %u width %ld color %06lx", GetObject(GetStockObject(BLACK_PEN), sizeof lp, &lp), lp.lopnStyle, lp.lopnWidth.x, X(lp.lopnColor));
    L("bad stock %d", GetStockObject(99) != NULL);
    L("delete stock %d", DeleteObject(GetStockObject(WHITE_BRUSH)));

    L("== brushes");
    HBRUSH br = CreateSolidBrush(RGB(0x12, 0x34, 0x56));
    L("solid type %lu", X(GetObjectType(br)));
    GetObject(br, sizeof lb, &lb);
    L("solid style %u color %06lx", lb.lbStyle, X(lb.lbColor));
    L("get object small %d", GetObject(br, 2, &lb));
    L("get object null size %d", GetObject(br, 0, NULL));
    HBRUSH hb = CreateHatchBrush(HS_CROSS, RGB(1, 2, 3));
    GetObject(hb, sizeof lb, &lb);
    L("hatch style %u hatch %lu", lb.lbStyle, (unsigned long)lb.lbHatch);
    L("delete %d delete again %d", DeleteObject(hb), DeleteObject(hb));
    L("type after delete %lu", X(GetObjectType(hb)));
    HPEN pen = CreatePen(PS_DASH, 3, RGB(9, 8, 7));
    GetObject(pen, sizeof lp, &lp);
    L("pen style %u width %ld color %06lx", lp.lopnStyle, lp.lopnWidth.x, X(lp.lopnColor));

    L("== memory dc");
    HDC screen = GetDC(NULL);
    L("screen dc type %lu", X(GetObjectType(screen)));
    HDC mdc = CreateCompatibleDC(NULL);
    L("memory dc type %lu", X(GetObjectType(mdc)));
    BITMAP bm;
    HGDIOBJ def = GetCurrentObject(mdc, OBJ_BITMAP);
    GetObject(def, sizeof bm, &bm);
    L("default bitmap %ldx%ld bpp %u planes %u", bm.bmWidth, bm.bmHeight, bm.bmBitsPixel, bm.bmPlanes);
    L("default brush is white %d pen is black %d", GetCurrentObject(mdc, OBJ_BRUSH) == GetStockObject(WHITE_BRUSH), GetCurrentObject(mdc, OBJ_PEN) == GetStockObject(BLACK_PEN));
    L("default font is system %d", GetCurrentObject(mdc, OBJ_FONT) == GetStockObject(SYSTEM_FONT));
    L("default text color %06lx bk %06lx mode %d", X(GetTextColor(mdc)), X(GetBkColor(mdc)), GetBkMode(mdc));
    unsigned int* bits = NULL;
    HBITMAP d32 = dib(8, 4, 32, 1, (void**)&bits);
    L("dib created %d bits %d", d32 != NULL, bits != NULL);
    DIBSECTION ds;
    L("dibsection size %d", GetObject(d32, sizeof ds, &ds));
    L("dib %ldx%ld bpp %u stride %ld bits match %d height %ld", ds.dsBm.bmWidth, ds.dsBm.bmHeight, ds.dsBm.bmBitsPixel, ds.dsBm.bmWidthBytes,
      ds.dsBm.bmBits == bits, ds.dsBmih.biHeight);
    L("bitmap size for dib %d", GetObject(d32, sizeof bm, &bm));
    L("select returns default %d", SelectObject(mdc, d32) == def);
    L("select twice returns dib %d", SelectObject(mdc, d32) == d32);
    L("delete selected %d", DeleteObject(d32));
    L("still valid %lu", X(GetObjectType(d32)));
    L("set pixel %06lx", X(SetPixel(mdc, 1, 1, RGB(1, 2, 3))));
    L("pixel word %08x get %06lx", bits[1 * 8 + 1], X(GetPixel(mdc, 1, 1)));
    L("pixel outside %08lx", X(GetPixel(mdc, 100, 100)));
    RECT r = { 2, 0, 5, 2 };
    L("fill rect %d", FillRect(mdc, &r, br));
    L("filled %08x %08x untouched %08x", bits[0 * 8 + 2], bits[1 * 8 + 4], bits[0 * 8 + 5]);
    L("patblt black %d word %08x", PatBlt(mdc, 0, 3, 8, 1, BLACKNESS), bits[3 * 8 + 0]);
    PatBlt(mdc, 0, 2, 8, 1, WHITENESS);
    L("whiteness %08x", bits[2 * 8 + 7]);
    SelectObject(mdc, br);
    PatBlt(mdc, 6, 0, 2, 2, PATCOPY);
    L("patcopy %08x", bits[0 * 8 + 6]);

    L("== blits");
    HDC m2 = CreateCompatibleDC(mdc);
    unsigned int* b2 = NULL;
    HBITMAP d2 = dib(8, 4, 32, 1, (void**)&b2);
    SelectObject(m2, d2);
    L("bitblt %d", BitBlt(m2, 0, 0, 8, 4, mdc, 0, 0, SRCCOPY));
    L("copied %08x %08x %08x", b2[1 * 8 + 1], b2[0 * 8 + 2], b2[3 * 8 + 0]);
    L("offset blit %d word %08x", BitBlt(m2, 1, 0, 2, 1, mdc, 2, 0, SRCCOPY), b2[1]);
    BitBlt(m2, 0, 0, 8, 4, NULL, 0, 0, BLACKNESS);
    L("blackness %08x", b2[9]);
    BitBlt(m2, 0, 0, 1, 1, mdc, 1, 1, SRCINVERT);
    L("srcinvert %08x", b2[0]);
    BitBlt(m2, 1, 0, 1, 1, mdc, 1, 1, NOTSRCCOPY);
    L("notsrccopy %08x", b2[1]);
    SetStretchBltMode(m2, COLORONCOLOR);
    L("stretch %d", StretchBlt(m2, 0, 0, 8, 4, mdc, 0, 0, 4, 2, SRCCOPY));
    L("stretched %08x %08x %08x", b2[2 * 8 + 2], b2[0 * 8 + 4], b2[3 * 8 + 7]);
    L("stretch mode %d", GetStretchBltMode(m2));

    L("== dib transfer");
    unsigned int out[32];
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    L("getdibits header %d", GetDIBits(mdc, d32, 0, 0, NULL, &bi, DIB_RGB_COLORS));
    L("header %ldx%ld bpp %u size image %lu compression %lu", bi.bmiHeader.biWidth, bi.bmiHeader.biHeight, bi.bmiHeader.biBitCount, bi.bmiHeader.biSizeImage, bi.bmiHeader.biCompression);
    bi.bmiHeader.biHeight = 4;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    L("getdibits rows %d", GetDIBits(mdc, d32, 0, 4, out, &bi, DIB_RGB_COLORS));
    L("bottom up row0 %08x row3 %08x", out[0], out[3 * 8 + 1]);
    unsigned int in[32];
    for (int i = 0; i < 32; i++) in[i] = 0x00102030u + (unsigned)i;
    bi.bmiHeader.biHeight = -4;
    L("setdibits rows %d", SetDIBits(mdc, d32, 0, 4, in, &bi, DIB_RGB_COLORS));
    L("set top down %08x %08x", bits[0], bits[31]);
    unsigned short r16[32];
    for (int i = 0; i < 32; i++) r16[i] = (unsigned short)(0x7c00 | i);
    bi.bmiHeader.biBitCount = 16;
    L("setdibits 16 %d", SetDIBits(mdc, d32, 0, 4, r16, &bi, DIB_RGB_COLORS));
    L("from 555 %08x %08x", bits[0], bits[31]);
    bi.bmiHeader.biBitCount = 24;
    bi.bmiHeader.biHeight = -1;
    unsigned char rgb[32] = { 1, 2, 3, 4, 5, 6 };
    L("setdibitstodevice %d", SetDIBitsToDevice(mdc, 0, 0, 2, 1, 0, 0, 0, 1, rgb, &bi, DIB_RGB_COLORS));
    L("from 24 %08x %08x", bits[0], bits[1]);
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biHeight = -4;
    bi.bmiHeader.biWidth = 2;
    L("stretchdibits %d", StretchDIBits(mdc, 0, 0, 8, 4, 0, 0, 2, 4, in, &bi, DIB_RGB_COLORS, SRCCOPY));
    L("stretched dib %08x %08x", bits[0], bits[7]);

    L("== bitmaps");
    HBITMAP cb = CreateCompatibleBitmap(screen, 16, 8);
    GetObject(cb, sizeof bm, &bm);
    L("compatible %ldx%ld bpp %u bits null %d", bm.bmWidth, bm.bmHeight, bm.bmBitsPixel, bm.bmBits == NULL);
    HBITMAP mono = CreateCompatibleBitmap(m2 == NULL ? screen : CreateCompatibleDC(NULL), 4, 4);
    GetObject(mono, sizeof bm, &bm);
    L("compatible with fresh memory dc bpp %u", bm.bmBitsPixel);
    unsigned char pix[8] = { 0xff, 0, 0, 0xff, 0, 0xff, 0, 0 };
    HBITMAP cbm = CreateBitmap(2, 1, 1, 32, pix);
    GetObject(cbm, sizeof bm, &bm);
    L("createbitmap %ldx%ld bpp %u stride %ld", bm.bmWidth, bm.bmHeight, bm.bmBitsPixel, bm.bmWidthBytes);
    unsigned char back[8] = { 0 };
    L("getbitmapbits %ld %02x %02x", GetBitmapBits(cbm, 8, back), back[0], back[5]);
    SIZE dim;
    L("dimension %d", GetBitmapDimensionEx(cbm, &dim));

    L("== fonts");
    LOGFONTW lf;
    memset(&lf, 0, sizeof lf);
    lf.lfHeight = -16;
    lf.lfWeight = FW_NORMAL;
    lf.lfCharSet = DEFAULT_CHARSET;
    lstrcpyW(lf.lfFaceName, L"Arial");
    HFONT f16 = CreateFontIndirectW(&lf);
    LOGFONTW back_lf;
    L("logfont size %d height %ld face %c%c%c%c%c", GetObjectW(f16, sizeof back_lf, &back_lf), back_lf.lfHeight, back_lf.lfFaceName[0], back_lf.lfFaceName[1],
      back_lf.lfFaceName[2], back_lf.lfFaceName[3], back_lf.lfFaceName[4]);
    SelectObject(mdc, f16);
    WCHAR face[64];
    L("text face %d", GetTextFaceW(mdc, 64, face));
    TEXTMETRICW tm;
    static const int sizes[] = { -12, -16, -24, -32, 20, 40 };
    for (int i = 0; i < 6; i++) {
        lf.lfHeight = sizes[i];
        HFONT f = CreateFontIndirectW(&lf);
        HGDIOBJ old = SelectObject(mdc, f);
        GetTextMetricsW(mdc, &tm);
        SIZE sz;
        GetTextExtentPoint32W(mdc, L"Hello, World", 12, &sz);
        SIZE s1;
        GetTextExtentPoint32W(mdc, L"i", 1, &s1);
        L("arial %d: height %ld ascent %ld descent %ld internal %ld external %ld ave %ld max %ld weight %ld extent %ldx%ld i %ld", sizes[i], tm.tmHeight, tm.tmAscent,
          tm.tmDescent, tm.tmInternalLeading, tm.tmExternalLeading, tm.tmAveCharWidth, tm.tmMaxCharWidth, tm.tmWeight, sz.cx, sz.cy, s1.cx);
        SelectObject(mdc, old);
        DeleteObject(f);
    }
    lf.lfHeight = -16;
    lf.lfWeight = FW_BOLD;
    HFONT fb = CreateFontIndirectW(&lf);
    SelectObject(mdc, fb);
    GetTextMetricsW(mdc, &tm);
    SIZE sz;
    GetTextExtentPoint32W(mdc, L"Hello, World", 12, &sz);
    L("arial bold -16: height %ld weight %ld extent %ld", tm.tmHeight, tm.tmWeight, sz.cx);
    lf.lfWeight = FW_NORMAL;
    lstrcpyW(lf.lfFaceName, L"Courier New");
    HFONT fc = CreateFontIndirectW(&lf);
    SelectObject(mdc, fc);
    GetTextMetricsW(mdc, &tm);
    GetTextExtentPoint32W(mdc, L"Hello, World", 12, &sz);
    L("courier -16: height %ld ave %ld max %ld extent %ld pitch %d", tm.tmHeight, tm.tmAveCharWidth, tm.tmMaxCharWidth, sz.cx, tm.tmPitchAndFamily & 1);
    SelectObject(mdc, f16);
    INT fit = 0;
    INT dx[12];
    GetTextExtentExPointW(mdc, L"Hello, World", 12, 40, &fit, dx, &sz);
    L("fit in 40 %d dx5 %d", fit, dx[4]);
    ABC abc;
    L("char abc %d width %d", GetCharABCWidthsW(mdc, 'W', 'W', &abc), abc.abcA + (int)abc.abcB + abc.abcC);

    L("== text drawing");
    unsigned int* tb = NULL;
    HBITMAP tbm = dib(64, 24, 32, 1, (void**)&tb);
    SelectObject(mdc, tbm);
    RECT all = { 0, 0, 64, 24 };
    FillRect(mdc, &all, (HBRUSH)GetStockObject(WHITE_BRUSH));
    SetTextColor(mdc, RGB(0, 0, 0));
    SetBkMode(mdc, TRANSPARENT);
    L("textout %d", TextOutW(mdc, 2, 2, L"Hi", 2));
    int ink = 0, minx = 99, maxx = -1, miny = 99, maxy = -1;
    for (int y = 0; y < 24; y++)
        for (int x = 0; x < 64; x++)
            if ((tb[y * 64 + x] & 0xff) < 0x80) { ink++; if (x < minx) minx = x; if (x > maxx) maxx = x; if (y < miny) miny = y; if (y > maxy) maxy = y; }
    GetTextExtentPoint32W(mdc, L"Hi", 2, &sz);
    L("ink drawn %d inside extent %d", ink > 10, minx >= 2 && maxx < 2 + sz.cx + 1 && miny >= 2 && maxy < 2 + sz.cy);
    FillRect(mdc, &all, (HBRUSH)GetStockObject(WHITE_BRUSH));
    SetBkMode(mdc, OPAQUE);
    SetBkColor(mdc, RGB(0, 0, 255));
    TextOutW(mdc, 0, 0, L"Hi", 2);
    L("opaque background %08x outside %08x", tb[(sz.cy - 1) * 64 + sz.cx - 1], tb[23 * 64 + 63]);
    RECT dr = { 0, 0, 64, 24 };
    L("drawtext height %d", DrawTextW(mdc, L"Hi", -1, &dr, DT_CALCRECT | DT_SINGLELINE));
    L("calcrect %ld %ld", dr.right, dr.bottom);
    SetTextAlign(mdc, TA_RIGHT | TA_BOTTOM);
    L("text align %u", GetTextAlign(mdc));

    L("== device caps");
    L("bitspixel %d planes %d technology %d", GetDeviceCaps(screen, BITSPIXEL), GetDeviceCaps(screen, PLANES), GetDeviceCaps(screen, TECHNOLOGY));
    L("logpixels %d %d", GetDeviceCaps(screen, LOGPIXELSX), GetDeviceCaps(screen, LOGPIXELSY));
    L("resolution positive %d refresh sane %d", GetDeviceCaps(screen, HORZRES) > 0 && GetDeviceCaps(screen, VERTRES) > 0, GetDeviceCaps(screen, VREFRESH) >= 24);
    L("rastercaps bitblt %d stretch %d numcolors %d", (GetDeviceCaps(screen, RASTERCAPS) & RC_BITBLT) != 0, (GetDeviceCaps(screen, RASTERCAPS) & RC_STRETCHBLT) != 0,
      GetDeviceCaps(screen, NUMCOLORS));
    L("memory dc bitspixel %d", GetDeviceCaps(mdc, BITSPIXEL));
    WORD ramp[3][256];
    L("gamma ramp %d", GetDeviceGammaRamp(screen, ramp));
    L("ramp ends %d", ramp[0][0] < 0x400 && ramp[0][255] > 0xf000);

    L("== pixel format");
    WNDCLASSW wc;
    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"g32";
    RegisterClassW(&wc);
    HWND w = CreateWindowExW(0, L"g32", L"g32", WS_OVERLAPPEDWINDOW, 0, 0, 64, 64, NULL, NULL, wc.hInstance, NULL);
    HDC wdc = GetDC(w);
    L("window dc type %lu", X(GetObjectType(wdc)));
    PIXELFORMATDESCRIPTOR pfd;
    memset(&pfd, 0, sizeof pfd);
    pfd.nSize = sizeof pfd;
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    pfd.cStencilBits = 8;
    int pf = ChoosePixelFormat(wdc, &pfd);
    L("choose %d", pf > 0);
    PIXELFORMATDESCRIPTOR got;
    int count = DescribePixelFormat(wdc, pf, sizeof got, &got);
    L("describe count %d flags ok %d color %u depth %u stencil %u", count > 0, (got.dwFlags & pfd.dwFlags) == pfd.dwFlags, got.cColorBits, got.cDepthBits, got.cStencilBits);
    L("get before set %d", GetPixelFormat(wdc));
    L("set %d get %d", SetPixelFormat(wdc, pf, &pfd), GetPixelFormat(wdc) == pf);
    L("set again other %d", SetPixelFormat(wdc, pf, &pfd));
    L("release %d", ReleaseDC(w, wdc));
    DestroyWindow(w);

    L("== cleanup");
    L("delete dc %d", DeleteDC(m2));
    L("delete dib after dc %d", DeleteObject(d2));
    L("delete memory dc %d type after %lu", DeleteDC(mdc), X(GetObjectType(mdc)));
    L("release screen %d", ReleaseDC(NULL, screen));
    L("delete bad dc %d err %lu", DeleteDC((HDC)(ULONG_PTR)0x1234), E());
    L("== done");
    CloseHandle(lg);
    return 0;
}
