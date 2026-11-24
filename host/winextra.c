#include "host.h"
#include "k32.h"
#include <mach/mach.h>
#include <netdb.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int y0_module_free(uint64_t base);

#define E_NOTIMPL 0x80004001u
#define E_NOINTERFACE 0x80004002u
#define E_INVALIDARG 0x80070057u
#define CLASS_E_NOTREG 0x80040154u

static void h_InitializeProcThreadAttributeList(y0_ctx* c) {
    uint64_t* size = (uint64_t*)c->r9;
    if (!c->rcx) { if (size) *size = 64; SETERR(122); RET(c, 0); return; }
    memset((void*)c->rcx, 0, size ? *size : 64);
    RET(c, 1);
}
static void h_UpdateProcThreadAttribute(y0_ctx* c) { RET(c, 1); }
static void h_DeleteProcThreadAttributeList(y0_ctx* c) { (void)c; }
y0_hostfn y0_host_impl(const char* dll, const char* name);
static void h_CreateToolhelp32Snapshot(y0_ctx* c) { SETERR(50); RET(c, (uint64_t)-1); }
static void h_Thread32First(y0_ctx* c) { SETERR(18); RET(c, 0); }
static void h_Thread32Next(y0_ctx* c) { SETERR(18); RET(c, 0); }
static void h_K32GetProcessMemoryInfo(y0_ctx* c) {
    uint8_t* p = (uint8_t*)c->rdx;
    uint32_t cb = (uint32_t)c->r8;
    if (!p || cb < 72) { SETERR(122); RET(c, 0); return; }
    struct mach_task_basic_info ti;
    mach_msg_type_number_t n = MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO, (task_info_t)&ti, &n) != KERN_SUCCESS) memset(&ti, 0, sizeof ti);
    memset(p, 0, cb);
    *(uint32_t*)p = cb < 80 ? 72 : 80;
    uint64_t rs = ti.resident_size, peak = ti.resident_size_max;
    memcpy(p + 8, &peak, 8);
    memcpy(p + 16, &rs, 8);
    memcpy(p + 56, &rs, 8);
    memcpy(p + 64, &peak, 8);
    if (cb >= 80) memcpy(p + 72, &rs, 8);
    RET(c, 1);
}
static void h_FreeLibraryAndExitThread(y0_ctx* c) {
    y0_module_free(c->rcx);
    size_t n;
    const y0_export* ex = y0_exports(&n);
    for (size_t i = 0; i < n; i++)
        if (!strcmp(ex[i].name, "ExitThread")) { c->rcx = c->rdx; ex[i].fn(c); return; }
}

static void h_SetDlgItemTextW(y0_ctx* c) { RET(c, 0); }
static void h_SetDlgItemTextA(y0_ctx* c) { RET(c, 0); }
static void h_SendDlgItemMessageW(y0_ctx* c) { RET(c, 0); }
static void h_GetUserObjectInformationA(y0_ctx* c) { SETERR(50); RET(c, 0); }
static void h_GetThreadDesktop(y0_ctx* c) { RET(c, 0x7d0); }
static void h_GetDisplayConfigBufferSizes(y0_ctx* c) { RET(c, 50); }
static void h_QueryDisplayConfig(y0_ctx* c) { RET(c, 50); }
static void h_DisplayConfigGetDeviceInfo(y0_ctx* c) { RET(c, 50); }
static void h_DragDetect(y0_ctx* c) { RET(c, 0); }

static uint32_t pe_rva_off(const uint8_t* f, size_t n, uint32_t pe, uint32_t rva) {
    uint16_t ns = *(const uint16_t*)(f + pe + 6), opt = *(const uint16_t*)(f + pe + 20);
    for (uint32_t i = 0; i < ns; i++) {
        const uint8_t* s = f + pe + 24 + opt + 40 * i;
        if (s + 40 > f + n) return 0;
        uint32_t va = *(const uint32_t*)(s + 12), vs = *(const uint32_t*)(s + 8), raw = *(const uint32_t*)(s + 20), rs = *(const uint32_t*)(s + 16);
        if (rva >= va && rva < va + (vs > rs ? vs : rs)) return rva - va + raw;
    }
    return 0;
}
static uint32_t res_first(const uint8_t* f, size_t n, uint32_t root, uint32_t dir, int want) {
    if (root + dir + 16 > n) return 0;
    const uint8_t* d = f + root + dir;
    uint32_t cnt = *(const uint16_t*)(d + 12) + *(const uint16_t*)(d + 14);
    for (uint32_t i = 0; i < cnt; i++) {
        const uint8_t* e = d + 16 + 8 * i;
        if (e + 8 > f + n) return 0;
        uint32_t id = *(const uint32_t*)e, off = *(const uint32_t*)(e + 4);
        if (want < 0 || (!(id >> 31) && id == (uint32_t)want)) return off;
    }
    return 0;
}
static uint32_t ver_load(const char* win, uint8_t** out, uint32_t* len) {
    char hp[1024];
    k32_to_host(win, hp);
    FILE* fp = fopen(hp, "rb");
    if (!fp) return 2;
    fseek(fp, 0, SEEK_END);
    long n = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    uint8_t* f = n > 0 ? malloc((size_t)n) : NULL;
    if (!f || fread(f, 1, (size_t)n, fp) != (size_t)n) { fclose(fp); free(f); return 1812; }
    fclose(fp);
    uint32_t err = 1812, pe;
    if (n < 0x40 || f[0] != 'M' || f[1] != 'Z' || (pe = *(uint32_t*)(f + 0x3c)) > (uint32_t)n - 0x108 || memcmp(f + pe, "PE\0\0", 4)) goto done;
    err = 1813;
    uint32_t dd = pe + 24 + (*(uint16_t*)(f + pe + 24) == 0x20b ? 112 : 96);
    uint32_t root = *(uint32_t*)(f + dd + 16) ? pe_rva_off(f, (size_t)n, pe, *(uint32_t*)(f + dd + 16)) : 0;
    if (!root) goto done;
    uint32_t t = res_first(f, (size_t)n, root, 0, 16);
    if (!(t >> 31)) goto done;
    uint32_t nm = res_first(f, (size_t)n, root, t & 0x7fffffff, -1);
    if (!(nm >> 31)) goto done;
    uint32_t lg = res_first(f, (size_t)n, root, nm & 0x7fffffff, -1);
    if (!lg || (lg >> 31) || root + lg + 8 > (uint32_t)n) goto done;
    uint32_t data = pe_rva_off(f, (size_t)n, pe, *(uint32_t*)(f + root + lg)), sz = *(uint32_t*)(f + root + lg + 4);
    if (!data || data + sz > (uint32_t)n || sz < 6) goto done;
    *out = malloc(sz);
    memcpy(*out, f + data, sz);
    *len = sz;
    err = 0;
done:
    free(f);
    return err;
}
static void ver_size(y0_ctx* c, const char* win, uint64_t ph) {
    uint8_t* r;
    uint32_t n;
    if (ph) *(uint32_t*)ph = 0;
    uint32_t e = ver_load(win, &r, &n);
    if (e) { SETERR(e); RET(c, 0); return; }
    uint32_t wl = *(uint16_t*)r;
    free(r);
    RET(c, wl * 2 + 4);
}
static void ver_get(y0_ctx* c, const char* win, uint32_t cap, uint8_t* out) {
    uint8_t* r;
    uint32_t n;
    uint32_t e = ver_load(win, &r, &n);
    if (e) { SETERR(e); RET(c, 0); return; }
    uint32_t wl = *(uint16_t*)r;
    if (wl > n) wl = n;
    if (cap < wl) { free(r); SETERR(122); RET(c, 0); return; }
    memcpy(out, r, wl);
    if (cap >= wl + 4) memcpy(out + wl, "FE2X", 4);
    free(r);
    RET(c, 1);
}
static void h_GetFileVersionInfoSizeW(y0_ctx* c) { W2U(c->rcx, p); ver_size(c, p, c->rdx); }
static void h_GetFileVersionInfoSizeA(y0_ctx* c) { ver_size(c, (const char*)c->rcx, c->rdx); }
static void h_GetFileVersionInfoSizeExW(y0_ctx* c) { W2U(c->rdx, p); ver_size(c, p, c->r8); }
static void h_GetFileVersionInfoSizeExA(y0_ctx* c) { ver_size(c, (const char*)c->rdx, c->r8); }
static void h_GetFileVersionInfoW(y0_ctx* c) { W2U(c->rcx, p); ver_get(c, p, (uint32_t)c->r8, (uint8_t*)c->r9); }
static void h_GetFileVersionInfoA(y0_ctx* c) { ver_get(c, (const char*)c->rcx, (uint32_t)c->r8, (uint8_t*)c->r9); }
static void h_GetFileVersionInfoExW(y0_ctx* c) { W2U(c->rdx, p); ver_get(c, p, (uint32_t)c->r9, (uint8_t*)ARG(c, 4)); }
static void h_GetFileVersionInfoExA(y0_ctx* c) { ver_get(c, (const char*)c->rdx, (uint32_t)c->r9, (uint8_t*)ARG(c, 4)); }
static uint32_t al4(uint32_t x) { return (x + 3) & ~3u; }
static uint16_t wlow(uint16_t ch) { return ch >= 'A' && ch <= 'Z' ? ch + 32 : ch; }
static const uint8_t* ver_find(const uint8_t* blk, const uint16_t* path, const uint8_t** val) {
    const uint8_t* node = blk;
    for (;;) {
        while (*path == '\\') path++;
        if (!*path) break;
        const uint16_t* end = path;
        while (*end && *end != '\\') end++;
        uint32_t len = *(const uint16_t*)node, vl = *(const uint16_t*)(node + 2), ty = *(const uint16_t*)(node + 4);
        uint32_t ko = 6;
        while (*(const uint16_t*)(node + ko)) ko += 2;
        uint32_t off = al4(al4(ko + 2) + vl * (ty ? 2 : 1));
        const uint8_t* hit = NULL;
        while (off + 6 < len) {
            const uint8_t* ch = node + off;
            uint32_t cl = *(const uint16_t*)ch;
            if (!cl) break;
            const uint16_t* k = (const uint16_t*)(ch + 6);
            size_t i = 0;
            while (path + i < end && k[i] && wlow(k[i]) == wlow(path[i])) i++;
            if (path + i == end && !k[i]) { hit = ch; break; }
            off = al4(off + cl);
        }
        if (!hit) return NULL;
        node = hit;
        path = end;
    }
    uint32_t ko = 6;
    while (*(const uint16_t*)(node + ko)) ko += 2;
    *val = node + (*(const uint16_t*)(node + 2) ? al4(ko + 2) : ko);
    return node;
}
static int ver_query(y0_ctx* c, const uint8_t* blk, const uint16_t* path, int ansi) {
    uint64_t* pp = (uint64_t*)c->r8;
    uint32_t* pl = (uint32_t*)c->r9;
    const uint8_t* v;
    const uint8_t* node = blk && path ? ver_find(blk, path, &v) : NULL;
    if (!node) { if (pp) *pp = 0; if (pl) *pl = 0; SETERR(1813); return 0; }
    uint32_t vl = *(const uint16_t*)(node + 2);
    if (ansi && node != blk && *(const uint16_t*)(node + 4) == 1) {
        uint32_t pos = (uint32_t)(v - blk), wl = *(const uint16_t*)blk;
        char* dst = (char*)blk + wl + 4 + pos;
        int n = k32_w2a((const uint16_t*)v, (int)vl, dst, (int)(wl - pos));
        if (!vl) { *dst = 0; n = 1; }
        if (pp) *pp = (uint64_t)dst;
        if (pl) *pl = (uint32_t)n;
        return 1;
    }
    if (pp) *pp = (uint64_t)v;
    if (pl) *pl = vl;
    return 1;
}
static void h_VerQueryValueW(y0_ctx* c) { RET(c, ver_query(c, (const uint8_t*)c->rcx, (const uint16_t*)c->rdx, 0)); }
static void h_VerQueryValueA(y0_ctx* c) {
    uint16_t w[512];
    if (c->rdx) k32_u2w((const char*)c->rdx, w, 512);
    RET(c, ver_query(c, (const uint8_t*)c->rcx, c->rdx ? w : NULL, 1));
}

static void h_PropVariantCopy(y0_ctx* c) { memcpy((void*)c->rcx, (void*)c->rdx, 24); RET(c, 0); }
static void h_RoGetAgileReference(y0_ctx* c) { RET(c, E_NOTIMPL); }
static void h_CoCreateFreeThreadedMarshaler(y0_ctx* c) { RET(c, E_NOTIMPL); }
static void h_DllGetVersion(y0_ctx* c) {
    uint32_t* v = (uint32_t*)c->rcx;
    if (!v || v[0] < 20) { RET(c, E_INVALIDARG); return; }
    v[1] = 10;
    v[2] = 0;
    v[3] = 19041;
    v[4] = 2;
    RET(c, 0);
}
static void h_SHDeleteKeyW(y0_ctx* c) { RET(c, 2); }
static void h_SHFileOperationW(y0_ctx* c) { RET(c, 1); }


#define MMSYSERR_NODRIVER 6
#define MMSYSERR_BADDEVICEID 2
static void h_waveInOpen(y0_ctx* c) { RET(c, MMSYSERR_NODRIVER); }
static void h_waveInGetDevCapsW(y0_ctx* c) { RET(c, MMSYSERR_BADDEVICEID); }
static void h_waveInGetDevCapsA(y0_ctx* c) { RET(c, MMSYSERR_BADDEVICEID); }
static void h_waveInClose(y0_ctx* c) { RET(c, 5); }
static void h_waveInPrepareHeader(y0_ctx* c) { RET(c, 5); }
static void h_waveInUnprepareHeader(y0_ctx* c) { RET(c, 5); }
static void h_waveInAddBuffer(y0_ctx* c) { RET(c, 5); }
static void h_waveInStart(y0_ctx* c) { RET(c, 5); }
static void h_waveInReset(y0_ctx* c) { RET(c, 5); }

static void h_VariantChangeType(y0_ctx* c) { RET(c, 0x80020005u); }


static void h_HidP_GetData(y0_ctx* c) { RET(c, 0xC0110001u); }
static void h_HidP_MaxDataListLength(y0_ctx* c) { RET(c, 0); }

static void h_RoInitialize(y0_ctx* c) { RET(c, 0); }
static void h_RoUninitialize(y0_ctx* c) { (void)c; }
static void h_RoActivateInstance(y0_ctx* c) { if (c->rdx) *(uint64_t*)c->rdx = 0; RET(c, CLASS_E_NOTREG); }
static void h_RoGetActivationFactory(y0_ctx* c) { if (c->r8) *(uint64_t*)c->r8 = 0; RET(c, CLASS_E_NOTREG); }

static _Atomic uint32_t sym_opts = 0x16;
static void h_SymSetOptions(y0_ctx* c) { sym_opts = (uint32_t)c->rcx; RET(c, sym_opts); }
static void h_SymGetOptions(y0_ctx* c) { RET(c, sym_opts); }
static void h_SymInitialize(y0_ctx* c) { RET(c, 1); }
static void h_SymInitializeW(y0_ctx* c) { RET(c, 1); }
static void h_SymCleanup(y0_ctx* c) { RET(c, 1); }
static void h_ImageNtHeader(y0_ctx* c) {
    const uint8_t* b = (const uint8_t*)c->rcx;
    if (!b || b[0] != 'M' || b[1] != 'Z') { SETERR(193); RET(c, 0); return; }
    const uint8_t* nt = b + *(const int32_t*)(b + 0x3c);
    if (memcmp(nt, "PE\0\0", 4)) { SETERR(193); RET(c, 0); return; }
    RET(c, (uint64_t)nt);
}
static void h_SymFromAddr(y0_ctx* c) { if (c->r8) *(uint64_t*)c->r8 = 0; SETERR(126); RET(c, 0); }
static void h_SymFromAddrW(y0_ctx* c) { if (c->r8) *(uint64_t*)c->r8 = 0; SETERR(126); RET(c, 0); }
static void h_SymGetLineFromAddr64(y0_ctx* c) { if (c->r8) *(uint32_t*)c->r8 = 0; SETERR(126); RET(c, 0); }
static void h_SymGetLineFromAddrW64(y0_ctx* c) { if (c->r8) *(uint32_t*)c->r8 = 0; SETERR(126); RET(c, 0); }

static _Atomic uint32_t ro_err_flags;
static void h_RoSetErrorReportingFlags(y0_ctx* c) { ro_err_flags = (uint32_t)c->rcx; RET(c, 0); }
static void h_RoGetErrorReportingFlags(y0_ctx* c) { if (!c->rcx) { RET(c, 0x80004003u); return; } *(uint32_t*)c->rcx = ro_err_flags; RET(c, 0); }
static void h_RoOriginateError(y0_ctx* c) { RET(c, (int32_t)c->rcx < 0); }
static void h_RoOriginateErrorW(y0_ctx* c) { RET(c, (int32_t)c->rcx < 0); }
static void h_RoOriginateLanguageException(y0_ctx* c) { RET(c, (int32_t)c->rcx < 0); }
static void h_RoTransformError(y0_ctx* c) { RET(c, (int32_t)c->rcx < 0 || (int32_t)c->rdx < 0); }
static void h_RoTransformErrorW(y0_ctx* c) { RET(c, (int32_t)c->rcx < 0 || (int32_t)c->rdx < 0); }
static void h_GetRestrictedErrorInfo(y0_ctx* c) { if (!c->rcx) { RET(c, 0x80070057u); return; } *(uint64_t*)c->rcx = 0; RET(c, 1); }
static void h_SetRestrictedErrorInfo(y0_ctx* c) { RET(c, 0); }
static void h_RoClearError(y0_ctx* c) { (void)c; }
static void h_RoCaptureErrorContext(y0_ctx* c) { RET(c, 0); }
static void h_RoFailFastWithErrorContext(y0_ctx* c) { y0_fatal("RoFailFastWithErrorContext(0x%08x): the program terminated itself", (uint32_t)c->rcx); }

typedef struct { uint32_t len, ref; const uint16_t* buf; } hstr;
static uint64_t hs_new(const uint16_t* s, uint32_t n) {
    hstr* h = malloc(sizeof *h + 2 * (size_t)n + 2);
    uint16_t* d = (uint16_t*)(h + 1);
    if (n) memcpy(d, s, 2 * (size_t)n);
    d[n] = 0;
    h->len = n;
    h->ref = 0;
    h->buf = d;
    return (uint64_t)h;
}
static void h_WindowsCreateString(y0_ctx* c) {
    uint32_t n = (uint32_t)c->rdx;
    if (!c->r8) { RET(c, E_INVALIDARG); return; }
    if (!c->rcx && n) { RET(c, 0x80004003u); return; }
    *(uint64_t*)c->r8 = n ? hs_new((const uint16_t*)c->rcx, n) : 0;
    RET(c, 0);
}
static void h_WindowsCreateStringReference(y0_ctx* c) {
    uint32_t n = (uint32_t)c->rdx;
    if (!c->r8 || !c->r9) { RET(c, E_INVALIDARG); return; }
    if (!n) { *(uint64_t*)c->r9 = 0; RET(c, 0); return; }
    hstr* h = (hstr*)c->r8;
    h->len = n;
    h->ref = 1;
    h->buf = (const uint16_t*)c->rcx;
    *(uint64_t*)c->r9 = (uint64_t)h;
    RET(c, 0);
}
static void h_WindowsDeleteString(y0_ctx* c) {
    hstr* h = (hstr*)c->rcx;
    if (h && !h->ref) free(h);
    RET(c, 0);
}
static void h_WindowsDuplicateString(y0_ctx* c) {
    hstr* h = (hstr*)c->rcx;
    *(uint64_t*)c->rdx = h ? hs_new(h->buf, h->len) : 0;
    RET(c, 0);
}
static void h_WindowsGetStringRawBuffer(y0_ctx* c) {
    static const uint16_t empty[1];
    hstr* h = (hstr*)c->rcx;
    if (c->rdx) *(uint32_t*)c->rdx = h ? h->len : 0;
    RET(c, h ? (uint64_t)h->buf : (uint64_t)empty);
}
static void h_WindowsCompareStringOrdinal(y0_ctx* c) {
    hstr* a = (hstr*)c->rcx;
    hstr* b = (hstr*)c->rdx;
    uint32_t la = a ? a->len : 0, lb = b ? b->len : 0;
    int r = 0;
    for (uint32_t i = 0; i < la && i < lb && !r; i++) r = (a->buf[i] > b->buf[i]) - (a->buf[i] < b->buf[i]);
    if (!r) r = (la > lb) - (la < lb);
    *(int32_t*)c->r8 = r;
    RET(c, 0);
}

static void h_D3D11On12CreateDevice(y0_ctx* c) { RET(c, E_NOTIMPL); }


#define SOCKET_ERROR ((uint64_t)(uint32_t)-1)
static void h_getprotobyname(y0_ctx* c) {
    static __thread struct { uint64_t name, aliases; int16_t proto; } pe;
    static __thread char nm[64];
    static __thread uint64_t noalias[1];
    struct protoent* p = getprotobyname((const char*)c->rcx);
    if (!p) { RET(c, 0); return; }
    snprintf(nm, sizeof nm, "%s", p->p_name);
    pe.name = (uint64_t)nm;
    pe.aliases = (uint64_t)noalias;
    pe.proto = (int16_t)p->p_proto;
    RET(c, (uint64_t)&pe);
}
static void h_WSAAsyncGetHostByName(y0_ctx* c) { RET(c, 0); }
static void h_WSACancelAsyncRequest(y0_ctx* c) { RET(c, SOCKET_ERROR); }

static void h_DwmSetWindowAttribute(y0_ctx* c) { RET(c, 0); }
static void h_DwmIsCompositionEnabled(y0_ctx* c) { if (c->rcx) *(uint32_t*)c->rcx = 1; RET(c, 0); }
static void h_DwmFlush(y0_ctx* c) { RET(c, 0); }
static void h_DwmEnableBlurBehindWindow(y0_ctx* c) { RET(c, 0); }
static void h_DwmGetColorizationColor(y0_ctx* c) {
    if (c->rcx) *(uint32_t*)c->rcx = 0xc40078d7u;
    if (c->rdx) *(uint32_t*)c->rdx = 0;
    RET(c, 0);
}
static void h_ChangeWindowMessageFilterEx(y0_ctx* c) {
    if (c->r9) { *(uint32_t*)(c->r9 + 4) = 0; }
    RET(c, 1);
}
static void h_ChangeWindowMessageFilter(y0_ctx* c) { RET(c, 1); }
static void h_DragAcceptFiles(y0_ctx* c) { RET(c, 0); }
static void h_DragFinish(y0_ctx* c) { RET(c, 0); }
static void h_DragQueryFileW(y0_ctx* c) { RET(c, 0); }
static void h_DragQueryFileA(y0_ctx* c) { RET(c, 0); }
static void h_DragQueryPoint(y0_ctx* c) { if (c->rdx) memset((void*)c->rdx, 0, 8); RET(c, 0); }
static void h_GetLayeredWindowAttributes(y0_ctx* c) { SETERR(87); RET(c, 0); }
static void h_DwmGetWindowAttribute(y0_ctx* c) { RET(c, E_INVALIDARG); }

static void h_InitCommonControlsEx(y0_ctx* c) { RET(c, c->rcx && *(const uint32_t*)c->rcx == 8); }
static void h_InitCommonControls(y0_ctx* c) { RET(c, 0); }
static void h_DwmDefWindowProc(y0_ctx* c) { int64_t* r = (int64_t*)ARG(c, 4); if (r) *r = 0; RET(c, 0); }
static void h_DwmExtendFrameIntoClientArea(y0_ctx* c) { RET(c, c->rdx ? 0 : 0x80070057u); }

typedef uint16_t wch16;
static void h_IsProcessInJob(y0_ctx* c) { if (!c->r8) { SETERR(87); RET(c, 0); return; } *(uint32_t*)c->r8 = 0; RET(c, 1); }
static void h_CreateJobObjectW(y0_ctx* c) { RET(c, k32_handle_new(H_TOKEN)); }
static void h_SetInformationJobObject(y0_ctx* c) { RET(c, k32_hget(c->rcx) ? 1 : (SETERR(6), 0)); }
static void h_QueryInformationJobObject(y0_ctx* c) {
    if (c->r8) memset((void*)c->r8, 0, (uint32_t)c->r9);
    uint32_t* ret = *(uint32_t**)(c->rsp + 40);
    if (ret) *ret = (uint32_t)c->r9;
    RET(c, 1);
}
static void h_AssignProcessToJobObject(y0_ctx* c) { RET(c, 1); }
static void h_GetCurrentThreadStackLimits(y0_ctx* c) {
    uint8_t* t = (uint8_t*)c->gs_base;
    uint64_t hi = *(uint64_t*)(t + 8), lo = *(uint64_t*)(t + 0x1478);
    if (!lo) lo = *(uint64_t*)(t + 0x10);
    *(uint64_t*)c->rcx = lo;
    *(uint64_t*)c->rdx = hi;
}
static void h_GetDllDirectoryW(y0_ctx* c) { if (c->rcx && c->rdx) *(wch16*)c->rdx = 0; SETERR(0); RET(c, 0); }
static void h_GetNumaProcessorNode(y0_ctx* c) {
    if ((uint8_t)c->rcx >= sysconf(_SC_NPROCESSORS_ONLN)) { *(uint8_t*)c->rdx = 0xff; SETERR(87); RET(c, 0); return; }
    *(uint8_t*)c->rdx = 0; RET(c, 1);
}
static void h_CreateMemoryResourceNotification(y0_ctx* c) { RET(c, k32_handle_new(H_EVENT)); }
static void h_QueryMemoryResourceNotification(y0_ctx* c) { *(uint32_t*)c->rdx = 0; RET(c, 1); }
static void h_SetConsoleScreenBufferSize(y0_ctx* c) { SETERR(6); RET(c, 0); }
static void h_SetConsoleWindowInfo(y0_ctx* c) { SETERR(6); RET(c, 0); }
static void h_Process32FirstW(y0_ctx* c) { SETERR(6); RET(c, 0); }
static void h_Process32NextW(y0_ctx* c) { SETERR(6); RET(c, 0); }

static void h_NtSetInformationThread(y0_ctx* c) { RET(c, 0); }
static void h_RtlInitUnicodeString(y0_ctx* c) {
    uint8_t* d = (uint8_t*)c->rcx;
    const wch16* w = (const wch16*)c->rdx;
    size_t n = 0;
    if (w) while (w[n]) n++;
    *(uint16_t*)d = (uint16_t)(n * 2);
    *(uint16_t*)(d + 2) = w ? (uint16_t)(n * 2 + 2) : 0;
    *(uint64_t*)(d + 8) = (uint64_t)w;
}
static void h_RtlNtStatusToDosError(y0_ctx* c) {
    static const uint32_t m[][2] = { { 0, 0 }, { 0x103, 997 }, { 0xC0000001, 31 }, { 0xC0000008, 6 }, { 0xC000000D, 87 }, { 0xC0000017, 8 },
        { 0xC0000022, 5 }, { 0xC0000023, 122 }, { 0xC0000034, 2 }, { 0xC000003A, 3 }, { 0xC0000035, 183 }, { 0xC0000043, 32 }, { 0xC00000BB, 50 },
        { 0x80000005, 234 }, { 0xC0000120, 995 }, { 0x102, 258 } };
    uint32_t st = (uint32_t)c->rcx;
    for (size_t i = 0; i < sizeof m / sizeof m[0]; i++) if (m[i][0] == st) { RET(c, m[i][1]); return; }
    RET(c, (st & 0xffff0000) == 0x80070000 ? (st & 0xffff) : 317);
}
static void h_RtlUTF8ToUnicodeN(y0_ctx* c) {
    wch16* d = (wch16*)c->rcx;
    uint32_t cap = (uint32_t)c->rdx / 2, *outn = (uint32_t*)c->r8;
    const uint8_t* s = (const uint8_t*)c->r9;
    uint32_t sn = *(uint32_t*)(c->rsp + 40), o = 0, bad = 0;
    for (uint32_t i = 0; i < sn;) {
        uint32_t ch = s[i], k = ch < 0x80 ? 0 : (ch & 0xe0) == 0xc0 ? 1 : (ch & 0xf0) == 0xe0 ? 2 : (ch & 0xf8) == 0xf0 ? 3 : 4;
        if (k == 4 || i + k >= sn + (k ? 0 : 1)) { ch = 0xfffd; i++; bad = 1; }
        else {
            if (k) ch &= 0x3f >> k;
            for (uint32_t j = 1; j <= k; j++) {
                if ((s[i + j] & 0xc0) != 0x80) { ch = 0xfffd; k = j - 1; bad = 1; break; }
                ch = ch << 6 | (s[i + j] & 0x3f);
            }
            i += k + 1;
        }
        uint32_t need = ch >= 0x10000 ? 2 : 1;
        if (d && o + need > cap) { if (outn) *outn = o * 2; RET(c, 0xC0000023); return; }
        if (d) { if (need == 2) { ch -= 0x10000; d[o] = 0xd800 | ch >> 10; d[o + 1] = 0xdc00 | (ch & 0x3ff); } else d[o] = (wch16)ch; }
        o += need;
    }
    if (outn) *outn = o * 2;
    RET(c, bad ? 0x00000107 : 0);
}

static void h_DisableProcessWindowsGhosting(y0_ctx* c) { (void)c; }
static void h_RegisterTouchWindow(y0_ctx* c) { RET(c, 1); }
static void h_CloseTouchInputHandle(y0_ctx* c) { RET(c, 1); }
static void h_GetTouchInputInfo(y0_ctx* c) { SETERR(6); RET(c, 0); }
static void h_AddClipboardFormatListener(y0_ctx* c) { RET(c, 1); }
static void h_GetWindowDisplayAffinity(y0_ctx* c) { *(uint32_t*)c->rdx = 0; RET(c, 1); }
static void h_SetWindowDisplayAffinity(y0_ctx* c) { RET(c, 1); }
static void h_RegisterHotKey(y0_ctx* c) { SETERR(1409); RET(c, 0); }
static void h_UnregisterHotKey(y0_ctx* c) { SETERR(1419); RET(c, 0); }
static void h_GetProcessWindowStation(y0_ctx* c) { RET(c, 0x7c0); }
static void h_GetUserObjectInformationW(y0_ctx* c) { SETERR(50); RET(c, 0); }
static void h_SetWindowTheme(y0_ctx* c) { RET(c, 0); }
static void h_ImmGetProperty(y0_ctx* c) { RET(c, 0); }

static void h_UiaClientsAreListening(y0_ctx* c) { RET(c, 0); }
static void h_UiaRaiseAutomationEvent(y0_ctx* c) { RET(c, 0); }
static void h_UiaRaiseAutomationPropertyChangedEvent(y0_ctx* c) { RET(c, 0); }
static void h_UiaReturnRawElementProvider(y0_ctx* c) { RET(c, 0); }
static void h_UiaHostProviderFromHwnd(y0_ctx* c) { if (c->rdx) *(uint64_t*)c->rdx = 0; RET(c, E_NOTIMPL); }

static void h_GetCurrentPackageFullName(y0_ctx* c) { if (c->rcx) *(uint32_t*)c->rcx = 0; RET(c, 15700); }
static void h_EventActivityIdControl(y0_ctx* c) {
    static __thread uint8_t cur[16];
    uint8_t* g = (uint8_t*)c->rdx;
    uint32_t op = (uint32_t)c->rcx;
    if (!g) { RET(c, 87); return; }
    uint8_t t[16];
    if (op == 1) memcpy(g, cur, 16);
    else if (op == 2) memcpy(cur, g, 16);
    else if (op == 3) { arc4random_buf(g, 16); g[7] = (g[7] & 0x0f) | 0x40; }
    else if (op == 4) { memcpy(t, cur, 16); memcpy(cur, g, 16); memcpy(g, t, 16); }
    else if (op == 5) { arc4random_buf(cur, 16); cur[7] = (cur[7] & 0x0f) | 0x40; memcpy(t, g, 16); memcpy(g, cur, 16); (void)t; }
    else { RET(c, 87); return; }
    RET(c, 0);
}
static size_t w16len(const wch16* w) { size_t n = 0; while (w[n]) n++; return n; }
static void h_PathCchRemoveBackslash(y0_ctx* c) {
    wch16* p = (wch16*)c->rcx;
    size_t n = w16len(p);
    if (n && p[n - 1] == '\\' && !(n == 3 && p[1] == ':') && !(n == 1)) { p[n - 1] = 0; RET(c, 0); return; }
    RET(c, 1);
}
static void h_PathCchRemoveFileSpec(y0_ctx* c) {
    wch16* p = (wch16*)c->rcx;
    size_t n = w16len(p), root = n >= 2 && p[1] == ':' ? (n >= 3 && p[2] == '\\' ? 3 : 2) : (n && p[0] == '\\' ? 1 : 0);
    size_t i = n;
    while (i > root && p[i - 1] != '\\') i--;
    size_t cut = i > root ? i - 1 : root;
    if (cut >= n) { RET(c, 1); return; }
    p[cut] = 0;
    RET(c, 0);
}
static void h_AllocateLocallyUniqueId(y0_ctx* c) { static uint64_t next = 0x10000; *(uint64_t*)c->rcx = __atomic_fetch_add(&next, 1, __ATOMIC_RELAXED); RET(c, 1); }
static void h_GetCurrentThreadCompartmentId(y0_ctx* c) { RET(c, 1); }
static void h_SetCurrentThreadCompartmentId(y0_ctx* c) { RET(c, (uint32_t)c->rcx == 1 ? 0 : 87); }
static void h_UuidToStringA(y0_ctx* c) {
    const uint8_t* g = (const uint8_t*)c->rcx;
    char* s = malloc(37);
    snprintf(s, 37, "%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x", *(uint32_t*)g, *(uint16_t*)(g + 4), *(uint16_t*)(g + 6),
             g[8], g[9], g[10], g[11], g[12], g[13], g[14], g[15]);
    *(char**)c->rdx = s;
    RET(c, 0);
}
static void h_RpcStringFreeA(y0_ctx* c) { char** p = (char**)c->rcx; if (p && *p) { free(*p); *p = 0; } RET(c, 0); }
static void h_WinVerifyTrust(y0_ctx* c) { RET(c, 0x800B0100); }
static void h_QISearch(y0_ctx* c) {
    static const uint8_t unk[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0xc0, 0, 0, 0, 0, 0, 0, 0x46 };
    uint8_t* that = (uint8_t*)c->rcx;
    const uint8_t* tab = (const uint8_t*)c->rdx;
    const uint8_t* iid = (const uint8_t*)c->r8;
    uint64_t* ppv = (uint64_t*)c->r9;
    if (!ppv) { RET(c, 0x80004003); return; }
    *ppv = 0;
    for (const uint8_t* e = tab; *(uint64_t*)e; e += 16) {
        if (!memcmp(*(void**)e, iid, 16) || (e == tab && !memcmp(iid, unk, 16))) {
            uint64_t obj = (uint64_t)(that + *(uint32_t*)(e + 8));
            *ppv = obj;
            uint64_t a[1] = { obj };
            y0_guest_call(c, (*(uint64_t**)obj)[1], 1, a);
            RET(c, 0);
            return;
        }
    }
    RET(c, E_NOINTERFACE);
}

#define X(d, n) { d, #n, h_##n },
static void h_DirectSoundCreate(y0_ctx* c) { if (c->rdx) *(uint64_t*)c->rdx = 0; RET(c, 0x88780078u); }
static void h_DirectSoundEnumerateW(y0_ctx* c) { RET(c, 0); }
static void h_GetDeviceID(y0_ctx* c) { RET(c, 0x88780078u); }
const y0_export y0_winextra_exports[] = {
    X("kernel32", IsProcessInJob) X("kernel32", CreateJobObjectW) X("kernel32", SetInformationJobObject) X("kernel32", QueryInformationJobObject)
    X("kernel32", AssignProcessToJobObject) X("kernel32", GetCurrentThreadStackLimits) X("kernel32", GetDllDirectoryW) X("kernel32", GetNumaProcessorNode)
    X("kernel32", CreateMemoryResourceNotification) X("kernel32", QueryMemoryResourceNotification) X("kernel32", SetConsoleScreenBufferSize)
    X("kernel32", SetConsoleWindowInfo) X("kernel32", Process32FirstW) X("kernel32", Process32NextW)
    X("ntdll", NtSetInformationThread) X("ntdll", RtlInitUnicodeString) X("ntdll", RtlNtStatusToDosError) X("ntdll", RtlUTF8ToUnicodeN)
    X("user32", DisableProcessWindowsGhosting) X("user32", RegisterTouchWindow) X("user32", CloseTouchInputHandle) X("user32", GetTouchInputInfo)
    X("user32", AddClipboardFormatListener) X("user32", GetWindowDisplayAffinity) X("user32", SetWindowDisplayAffinity) X("user32", RegisterHotKey)
    X("user32", UnregisterHotKey) X("user32", GetProcessWindowStation) X("user32", GetUserObjectInformationW) X("uxtheme", SetWindowTheme) X("imm32", ImmGetProperty)
    X("uiautomationcore", UiaClientsAreListening) X("uiautomationcore", UiaRaiseAutomationEvent) X("uiautomationcore", UiaRaiseAutomationPropertyChangedEvent)
    X("uiautomationcore", UiaReturnRawElementProvider) X("uiautomationcore", UiaHostProviderFromHwnd)
    X("api-ms-win-appmodel-runtime-l1-1-0", GetCurrentPackageFullName) X("kernel32", GetCurrentPackageFullName)
    X("api-ms-win-eventing-provider-l1-1-0", EventActivityIdControl) X("advapi32", EventActivityIdControl)
    X("api-ms-win-core-path-l1-1-0", PathCchRemoveBackslash) X("api-ms-win-core-path-l1-1-0", PathCchRemoveFileSpec)
    X("advapi32", AllocateLocallyUniqueId) X("iphlpapi", GetCurrentThreadCompartmentId) X("iphlpapi", SetCurrentThreadCompartmentId)
    X("rpcrt4", UuidToStringA) X("rpcrt4", RpcStringFreeA) X("wintrust", WinVerifyTrust) { "shlwapi", "#219", h_QISearch }, { "dsound", "#1", h_DirectSoundCreate }, { "dsound", "#11", h_DirectSoundCreate }, { "dsound", "#6", h_DirectSoundCreate }, { "dsound", "#12", h_DirectSoundCreate },
    { "dsound", "DirectSoundCreate", h_DirectSoundCreate }, { "dsound", "DirectSoundCreate8", h_DirectSoundCreate }, { "dsound", "DirectSoundCaptureCreate", h_DirectSoundCreate }, { "dsound", "DirectSoundCaptureCreate8", h_DirectSoundCreate },
    { "dsound", "#2", h_DirectSoundEnumerateW }, { "dsound", "#3", h_DirectSoundEnumerateW }, { "dsound", "#7", h_DirectSoundEnumerateW }, { "dsound", "#8", h_DirectSoundEnumerateW },
    { "dsound", "DirectSoundEnumerateA", h_DirectSoundEnumerateW }, { "dsound", "DirectSoundEnumerateW", h_DirectSoundEnumerateW }, { "dsound", "DirectSoundCaptureEnumerateA", h_DirectSoundEnumerateW }, { "dsound", "DirectSoundCaptureEnumerateW", h_DirectSoundEnumerateW },
    { "dsound", "#9", h_GetDeviceID }, { "dsound", "GetDeviceID", h_GetDeviceID }, X("shlwapi", QISearch)
    X("kernel32", InitializeProcThreadAttributeList) X("kernel32", UpdateProcThreadAttribute) X("kernel32", DeleteProcThreadAttributeList)
    X("kernel32", CreateToolhelp32Snapshot) X("kernel32", Thread32First) X("kernel32", Thread32Next)
    X("kernel32", K32GetProcessMemoryInfo) X("psapi", K32GetProcessMemoryInfo) { "psapi", "GetProcessMemoryInfo", h_K32GetProcessMemoryInfo }, X("kernel32", FreeLibraryAndExitThread)
    X("user32", SetDlgItemTextW)
    X("user32", SetDlgItemTextA) X("user32", SendDlgItemMessageW) X("user32", GetUserObjectInformationA) X("user32", GetThreadDesktop)
    X("user32", GetDisplayConfigBufferSizes) X("user32", QueryDisplayConfig)
    X("user32", DisplayConfigGetDeviceInfo) X("user32", DragDetect)
    X("version", GetFileVersionInfoSizeA) X("version", GetFileVersionInfoA) X("version", VerQueryValueA)
    X("version", GetFileVersionInfoSizeW) X("version", GetFileVersionInfoW) X("version", VerQueryValueW)
    X("version", GetFileVersionInfoSizeExW) X("version", GetFileVersionInfoSizeExA) X("version", GetFileVersionInfoExW)
    X("version", GetFileVersionInfoExA)
    X("ole32", PropVariantCopy) X("ole32", RoGetAgileReference) X("ole32", CoCreateFreeThreadedMarshaler)
    X("shlwapi", SHDeleteKeyW) X("shell32", SHFileOperationW) X("shell32", DllGetVersion)
    X("winmm", waveInOpen) X("winmm", waveInGetDevCapsW) X("winmm", waveInGetDevCapsA) X("winmm", waveInClose) X("winmm", waveInPrepareHeader)
    X("winmm", waveInUnprepareHeader) X("winmm", waveInAddBuffer) X("winmm", waveInStart) X("winmm", waveInReset)
    { "oleaut32", "#12", h_VariantChangeType }, X("oleaut32", VariantChangeType)

    X("hid", HidP_GetData) X("hid", HidP_MaxDataListLength)
    X("dbghelp", SymSetOptions) X("dbghelp", SymGetOptions) X("dbghelp", SymInitialize) X("dbghelp", SymInitializeW) X("dbghelp", SymCleanup) X("dbghelp", ImageNtHeader)
    X("dbghelp", SymFromAddr) X("dbghelp", SymFromAddrW) X("dbghelp", SymGetLineFromAddr64) X("dbghelp", SymGetLineFromAddrW64)
    X("combase", RoSetErrorReportingFlags) X("combase", RoGetErrorReportingFlags) X("combase", RoOriginateError) X("combase", RoOriginateErrorW)
    X("combase", RoOriginateLanguageException) X("combase", RoTransformError) X("combase", RoTransformErrorW) X("combase", GetRestrictedErrorInfo)
    X("combase", SetRestrictedErrorInfo) X("combase", RoClearError) X("combase", RoCaptureErrorContext) X("combase", RoFailFastWithErrorContext)
    X("combase", RoInitialize) X("combase", RoUninitialize) X("combase", RoActivateInstance) X("combase", RoGetActivationFactory)
    X("combase", WindowsCreateString) X("combase", WindowsCreateStringReference) X("combase", WindowsDeleteString)
    X("combase", WindowsDuplicateString) X("combase", WindowsGetStringRawBuffer) X("combase", WindowsCompareStringOrdinal)
    X("d3d11", D3D11On12CreateDevice)
    { "ws2_32", "#53", h_getprotobyname }, X("ws2_32", getprotobyname) { "ws2_32", "#103", h_WSAAsyncGetHostByName }, X("ws2_32", WSAAsyncGetHostByName)
    { "ws2_32", "#108", h_WSACancelAsyncRequest }, X("ws2_32", WSACancelAsyncRequest)
   
    X("comctl32", InitCommonControlsEx) X("comctl32", InitCommonControls)
    { "comctl32", "#17", h_InitCommonControls },
    X("dwmapi", DwmSetWindowAttribute) X("dwmapi", DwmGetWindowAttribute) X("dwmapi", DwmIsCompositionEnabled) X("dwmapi", DwmFlush) X("dwmapi", DwmDefWindowProc) X("dwmapi", DwmExtendFrameIntoClientArea)
    X("dwmapi", DwmEnableBlurBehindWindow) X("dwmapi", DwmGetColorizationColor) X("user32", ChangeWindowMessageFilterEx) X("user32", ChangeWindowMessageFilter)
    X("shell32", DragAcceptFiles) X("shell32", DragFinish) X("shell32", DragQueryFileW) X("shell32", DragQueryFileA) X("shell32", DragQueryPoint)
    X("user32", GetLayeredWindowAttributes)
};
const size_t y0_winextra_nexports = sizeof y0_winextra_exports / sizeof y0_winextra_exports[0];
