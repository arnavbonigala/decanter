#include "host.h"
#include "k32.h"
#include <mach/mach.h>
#include <netdb.h>
#include <stdlib.h>
#include <string.h>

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
static void h_CreateNamedPipeW(y0_ctx* c) { c->rcx = 0; c->rdx = 1; c->r8 = 0; c->r9 = 0; y0_host_impl("kernel32", "CreateEventW")(c); }
static void h_CreateNamedPipeA(y0_ctx* c) { h_CreateNamedPipeW(c); }
static void h_WaitNamedPipeW(y0_ctx* c) { SETERR(2); RET(c, 0); }
static void h_WaitNamedPipeA(y0_ctx* c) { SETERR(2); RET(c, 0); }
static void h_TransactNamedPipe(y0_ctx* c) { SETERR(50); RET(c, 0); }
static void h_SetNamedPipeHandleState(y0_ctx* c) { SETERR(50); RET(c, 0); }
static void h_GetNamedPipeInfo(y0_ctx* c) { SETERR(50); RET(c, 0); }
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

static void h_GetRawInputBuffer(y0_ctx* c) { if (c->rdx) *(uint32_t*)c->rdx = 0; RET(c, 0); }
static void h_GetRawInputDeviceList(y0_ctx* c) { if (c->rdx) *(uint32_t*)c->rdx = 0; RET(c, 0); }
static void h_GetRawInputDeviceInfoW(y0_ctx* c) { SETERR(6); RET(c, (uint64_t)(uint32_t)-1); }
static void h_SetDlgItemTextW(y0_ctx* c) { RET(c, 0); }
static void h_SetDlgItemTextA(y0_ctx* c) { RET(c, 0); }
static void h_SendDlgItemMessageW(y0_ctx* c) { RET(c, 0); }
static void h_GetUserObjectInformationA(y0_ctx* c) { SETERR(50); RET(c, 0); }
static void h_GetThreadDesktop(y0_ctx* c) { RET(c, 0x7d0); }
static int clip_open;
static void h_OpenClipboard(y0_ctx* c) { RET(c, clip_open ? 0 : (clip_open = 1)); }
static void h_CloseClipboard(y0_ctx* c) { RET(c, clip_open ? !(clip_open = 0) : 0); }
static void h_EmptyClipboard(y0_ctx* c) { RET(c, clip_open); }
static void h_IsClipboardFormatAvailable(y0_ctx* c) { RET(c, 0); }
static void h_GetClipboardData(y0_ctx* c) { SETERR(1418); RET(c, 0); }
static void h_SetClipboardData(y0_ctx* c) { RET(c, clip_open ? c->rdx : 0); }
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

static void h_ImmGetContext(y0_ctx* c) { RET(c, 0); }
static void h_ImmReleaseContext(y0_ctx* c) { RET(c, 1); }
static void h_ImmAssociateContext(y0_ctx* c) { RET(c, 0); }
static void h_ImmAssociateContextEx(y0_ctx* c) { RET(c, 1); }
static void h_ImmGetCompositionStringW(y0_ctx* c) { RET(c, (uint64_t)(int64_t)-2); }
static void h_ImmSetCompositionStringW(y0_ctx* c) { RET(c, 0); }
static void h_ImmNotifyIME(y0_ctx* c) { RET(c, 0); }
static void h_ImmGetConversionStatus(y0_ctx* c) { RET(c, 0); }

static void h_HidP_GetData(y0_ctx* c) { RET(c, 0xC0110001u); }
static void h_HidP_MaxDataListLength(y0_ctx* c) { RET(c, 0); }

static void h_RoInitialize(y0_ctx* c) { RET(c, 0); }
static void h_RoUninitialize(y0_ctx* c) { (void)c; }
static void h_RoActivateInstance(y0_ctx* c) { if (c->rdx) *(uint64_t*)c->rdx = 0; RET(c, CLASS_E_NOTREG); }
static void h_RoGetActivationFactory(y0_ctx* c) { if (c->r8) *(uint64_t*)c->r8 = 0; RET(c, CLASS_E_NOTREG); }

static void sspi_missing(const char* fn, uint64_t name, int wide) {
    char n[128] = "";
    if (name) for (int i = 0; i < 127; i++) { uint32_t ch = wide ? ((uint16_t*)name)[i] : ((uint8_t*)name)[i]; if (!ch) break; n[i] = ch < 128 ? (char)ch : '?'; }
    fprintf(stderr, "[y0] SSPI %s(%s): security package not available (Schannel/Negotiate not implemented)\n", fn, n);
}
static void h_EnumerateSecurityPackagesW(y0_ctx* c) { if (c->rcx) *(uint32_t*)c->rcx = 0; if (c->rdx) *(uint64_t*)c->rdx = 0; sspi_missing("EnumerateSecurityPackages", 0, 0); RET(c, 0x80090305u); }
static void h_QuerySecurityPackageInfoW(y0_ctx* c) { if (c->rdx) *(uint64_t*)c->rdx = 0; sspi_missing("QuerySecurityPackageInfoW", c->rcx, 1); RET(c, 0x80090305u); }
static void h_QuerySecurityPackageInfoA(y0_ctx* c) { if (c->rdx) *(uint64_t*)c->rdx = 0; sspi_missing("QuerySecurityPackageInfoA", c->rcx, 0); RET(c, 0x80090305u); }
static void h_AcquireCredentialsHandleW(y0_ctx* c) { sspi_missing("AcquireCredentialsHandleW", c->rdx, 1); RET(c, 0x80090305u); }
static void h_AcquireCredentialsHandleA(y0_ctx* c) { sspi_missing("AcquireCredentialsHandleA", c->rdx, 0); RET(c, 0x80090305u); }
static void h_sspi_badhandle(y0_ctx* c) { RET(c, 0x80090301u); }
static void h_sspi_unsupported(y0_ctx* c) { RET(c, 0x80090302u); }
static void h_FreeContextBuffer(y0_ctx* c) { RET(c, 0); }
uint64_t y0_thunk_for(const char* dll, const char* name);
static uint64_t sspi_table(int wide) {
    static uint64_t tab[2][29];
    uint64_t* t = tab[wide];
    if (t[0]) return (uint64_t)t;
    static const char* nw[27] = { "EnumerateSecurityPackagesW", 0, "QueryCredentialsAttributesW", "AcquireCredentialsHandleW", "FreeCredentialsHandle", 0,
        "InitializeSecurityContextW", "AcceptSecurityContext", "CompleteAuthToken", "DeleteSecurityContext", "ApplyControlToken", "QueryContextAttributesW",
        "ImpersonateSecurityContext", "RevertSecurityContext", "MakeSignature", "VerifySignature", "FreeContextBuffer", "QuerySecurityPackageInfoW", 0, 0,
        "ExportSecurityContext", "ImportSecurityContextW", "AddCredentialsW", 0, "QuerySecurityContextToken", "EncryptMessage", "DecryptMessage" };
    for (int i = 0; i < 27; i++) {
        if (!nw[i]) continue;
        char nm[64];
        snprintf(nm, sizeof nm, "%s", nw[i]);
        size_t l = strlen(nm);
        if (!wide && nm[l - 1] == 'W') nm[l - 1] = 'A';
        t[1 + i] = y0_thunk_for("secur32", nm);
    }
    t[0] = 1;
    return (uint64_t)t;
}
static void h_InitSecurityInterfaceW(y0_ctx* c) { RET(c, sspi_table(1)); }
static void h_InitSecurityInterfaceA(y0_ctx* c) { RET(c, sspi_table(0)); }
#define SSPI_BAD(n) static void h_##n(y0_ctx* c) { h_sspi_badhandle(c); }
#define SSPI_UNS(n) static void h_##n(y0_ctx* c) { h_sspi_unsupported(c); }
SSPI_BAD(FreeCredentialsHandle) SSPI_BAD(QueryCredentialsAttributesW) SSPI_BAD(QueryCredentialsAttributesA) SSPI_BAD(InitializeSecurityContextW) SSPI_BAD(InitializeSecurityContextA)
SSPI_BAD(AcceptSecurityContext) SSPI_BAD(CompleteAuthToken) SSPI_BAD(DeleteSecurityContext) SSPI_BAD(ApplyControlToken) SSPI_BAD(QueryContextAttributesW) SSPI_BAD(QueryContextAttributesA)
SSPI_BAD(ImpersonateSecurityContext) SSPI_BAD(RevertSecurityContext) SSPI_BAD(MakeSignature) SSPI_BAD(VerifySignature) SSPI_BAD(ExportSecurityContext)
SSPI_BAD(ImportSecurityContextW) SSPI_BAD(ImportSecurityContextA) SSPI_BAD(QuerySecurityContextToken) SSPI_BAD(EncryptMessage) SSPI_BAD(DecryptMessage)
SSPI_UNS(AddCredentialsW) SSPI_UNS(AddCredentialsA)
static void h_EnumerateSecurityPackagesA(y0_ctx* c) { h_EnumerateSecurityPackagesW(c); }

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
static void h_WSAEventSelect(y0_ctx* c) { RET(c, SOCKET_ERROR); }
static void h_WSAEnumNetworkEvents(y0_ctx* c) { RET(c, SOCKET_ERROR); }
static void h_WSASendDisconnect(y0_ctx* c) { RET(c, SOCKET_ERROR); }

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

#define X(d, n) { d, #n, h_##n },
const y0_export y0_winextra_exports[] = {
    X("kernel32", InitializeProcThreadAttributeList) X("kernel32", UpdateProcThreadAttribute) X("kernel32", DeleteProcThreadAttributeList)
    X("kernel32", CreateNamedPipeW) X("kernel32", CreateNamedPipeA) X("kernel32", WaitNamedPipeW) X("kernel32", WaitNamedPipeA) X("kernel32", TransactNamedPipe) X("kernel32", SetNamedPipeHandleState) X("kernel32", GetNamedPipeInfo)
    X("kernel32", CreateToolhelp32Snapshot) X("kernel32", Thread32First) X("kernel32", Thread32Next)
    X("kernel32", K32GetProcessMemoryInfo) X("psapi", K32GetProcessMemoryInfo) { "psapi", "GetProcessMemoryInfo", h_K32GetProcessMemoryInfo }, X("kernel32", FreeLibraryAndExitThread)
    X("user32", GetRawInputBuffer) X("user32", GetRawInputDeviceList) X("user32", GetRawInputDeviceInfoW) { "user32", "GetRawInputDeviceInfoA", h_GetRawInputDeviceInfoW }, X("user32", SetDlgItemTextW)
    X("user32", SetDlgItemTextA) X("user32", SendDlgItemMessageW) X("user32", GetUserObjectInformationA) X("user32", GetThreadDesktop)
    X("user32", OpenClipboard) X("user32", CloseClipboard) X("user32", EmptyClipboard) X("user32", IsClipboardFormatAvailable)
    X("user32", GetClipboardData) X("user32", SetClipboardData) X("user32", GetDisplayConfigBufferSizes) X("user32", QueryDisplayConfig)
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
    X("imm32", ImmGetContext) X("imm32", ImmReleaseContext) X("imm32", ImmAssociateContext) X("imm32", ImmAssociateContextEx)
    X("imm32", ImmGetCompositionStringW) X("imm32", ImmSetCompositionStringW) X("imm32", ImmNotifyIME) X("imm32", ImmGetConversionStatus)
    X("hid", HidP_GetData) X("hid", HidP_MaxDataListLength)
    X("secur32", InitSecurityInterfaceW) X("secur32", InitSecurityInterfaceA) X("secur32", EnumerateSecurityPackagesW) X("secur32", EnumerateSecurityPackagesA) X("secur32", QuerySecurityPackageInfoW) X("secur32", QuerySecurityPackageInfoA) X("secur32", AcquireCredentialsHandleW) X("secur32", AcquireCredentialsHandleA) X("secur32", FreeContextBuffer) X("secur32", FreeCredentialsHandle) X("secur32", QueryCredentialsAttributesW) X("secur32", QueryCredentialsAttributesA) X("secur32", InitializeSecurityContextW) X("secur32", InitializeSecurityContextA) X("secur32", AcceptSecurityContext) X("secur32", CompleteAuthToken) X("secur32", DeleteSecurityContext) X("secur32", ApplyControlToken) X("secur32", QueryContextAttributesW) X("secur32", QueryContextAttributesA) X("secur32", ImpersonateSecurityContext) X("secur32", RevertSecurityContext) X("secur32", MakeSignature) X("secur32", VerifySignature) X("secur32", ExportSecurityContext) X("secur32", ImportSecurityContextW) X("secur32", ImportSecurityContextA) X("secur32", QuerySecurityContextToken) X("secur32", EncryptMessage) X("secur32", DecryptMessage) X("secur32", AddCredentialsW) X("secur32", AddCredentialsA)
    X("combase", RoSetErrorReportingFlags) X("combase", RoGetErrorReportingFlags) X("combase", RoOriginateError) X("combase", RoOriginateErrorW)
    X("combase", RoOriginateLanguageException) X("combase", RoTransformError) X("combase", RoTransformErrorW) X("combase", GetRestrictedErrorInfo)
    X("combase", SetRestrictedErrorInfo) X("combase", RoClearError) X("combase", RoCaptureErrorContext) X("combase", RoFailFastWithErrorContext)
    X("combase", RoInitialize) X("combase", RoUninitialize) X("combase", RoActivateInstance) X("combase", RoGetActivationFactory)
    X("combase", WindowsCreateString) X("combase", WindowsCreateStringReference) X("combase", WindowsDeleteString)
    X("combase", WindowsDuplicateString) X("combase", WindowsGetStringRawBuffer) X("combase", WindowsCompareStringOrdinal)
    X("d3d11", D3D11On12CreateDevice)
    { "ws2_32", "#53", h_getprotobyname }, X("ws2_32", getprotobyname) { "ws2_32", "#103", h_WSAAsyncGetHostByName }, X("ws2_32", WSAAsyncGetHostByName)
    { "ws2_32", "#108", h_WSACancelAsyncRequest }, X("ws2_32", WSACancelAsyncRequest) X("ws2_32", WSAEventSelect) X("ws2_32", WSAEnumNetworkEvents)
    X("ws2_32", WSASendDisconnect)
    X("comctl32", InitCommonControlsEx) X("comctl32", InitCommonControls)
    X("dwmapi", DwmSetWindowAttribute) X("dwmapi", DwmGetWindowAttribute) X("dwmapi", DwmIsCompositionEnabled) X("dwmapi", DwmFlush)
    X("dwmapi", DwmEnableBlurBehindWindow) X("dwmapi", DwmGetColorizationColor) X("user32", ChangeWindowMessageFilterEx) X("user32", ChangeWindowMessageFilter)
    X("shell32", DragAcceptFiles) X("shell32", DragFinish) X("shell32", DragQueryFileW) X("shell32", DragQueryFileA) X("shell32", DragQueryPoint)
    X("user32", GetLayeredWindowAttributes)
};
const size_t y0_winextra_nexports = sizeof y0_winextra_exports / sizeof y0_winextra_exports[0];
