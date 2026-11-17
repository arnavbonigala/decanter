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
static void h_CreateToolhelp32Snapshot(y0_ctx* c) { SETERR(50); RET(c, (uint64_t)-1); }
static void h_Thread32First(y0_ctx* c) { SETERR(18); RET(c, 0); }
static void h_Thread32Next(y0_ctx* c) { SETERR(18); RET(c, 0); }
static void h_GetThreadContext(y0_ctx* c) { SETERR(50); RET(c, 0); }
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

static void h_GetFileVersionInfoSizeA(y0_ctx* c) { if (c->rdx) *(uint32_t*)c->rdx = 0; SETERR(1813); RET(c, 0); }
static void h_GetFileVersionInfoA(y0_ctx* c) { SETERR(1813); RET(c, 0); }
static void h_VerQueryValueA(y0_ctx* c) { RET(c, 0); }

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

static void h_wglGetProcAddress(y0_ctx* c) { RET(c, 0); }
static void h_wglDeleteContext(y0_ctx* c) { RET(c, 0); }
static void h_wglMakeCurrent(y0_ctx* c) { RET(c, 0); }
static void h_wglGetCurrentDC(y0_ctx* c) { RET(c, 0); }
static void h_wglCreateContext(y0_ctx* c) { SETERR(2000); RET(c, 0); }
static void h_wglGetCurrentContext(y0_ctx* c) { RET(c, 0); }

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

static void h_CertOpenStore(y0_ctx* c) { SETERR(2); RET(c, 0); }
static void h_CertCloseStore(y0_ctx* c) { RET(c, 1); }
static void h_CertAddEncodedCertificateToStore(y0_ctx* c) { SETERR(0x80092002u); RET(c, 0); }
static void h_CertGetCertificateChain(y0_ctx* c) { SETERR(0x80092002u); RET(c, 0); }
static void h_CertVerifyCertificateChainPolicy(y0_ctx* c) { RET(c, 0); }
static void h_CertFreeCertificateChain(y0_ctx* c) { (void)c; }
static void h_CertFreeCertificateContext(y0_ctx* c) { RET(c, 1); }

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
static void h_WSAWaitForMultipleEvents(y0_ctx* c) { RET(c, (uint64_t)(uint32_t)-1); }
static void h_WSAResetEvent(y0_ctx* c) { RET(c, 1); }
static void h_WSASendDisconnect(y0_ctx* c) { RET(c, SOCKET_ERROR); }

static void h_DwmSetWindowAttribute(y0_ctx* c) { RET(c, 0); }
static void h_DwmGetWindowAttribute(y0_ctx* c) { RET(c, E_INVALIDARG); }

#define X(d, n) { d, #n, h_##n },
const y0_export y0_winextra_exports[] = {
    X("kernel32", InitializeProcThreadAttributeList) X("kernel32", UpdateProcThreadAttribute) X("kernel32", DeleteProcThreadAttributeList)
    X("kernel32", CreateToolhelp32Snapshot) X("kernel32", Thread32First) X("kernel32", Thread32Next) X("kernel32", GetThreadContext)
    X("kernel32", K32GetProcessMemoryInfo) X("psapi", K32GetProcessMemoryInfo) X("kernel32", FreeLibraryAndExitThread)
    X("user32", GetRawInputBuffer) X("user32", GetRawInputDeviceList) X("user32", GetRawInputDeviceInfoW) X("user32", SetDlgItemTextW)
    X("user32", SetDlgItemTextA) X("user32", SendDlgItemMessageW) X("user32", GetUserObjectInformationA) X("user32", GetThreadDesktop)
    X("user32", OpenClipboard) X("user32", CloseClipboard) X("user32", EmptyClipboard) X("user32", IsClipboardFormatAvailable)
    X("user32", GetClipboardData) X("user32", SetClipboardData) X("user32", GetDisplayConfigBufferSizes) X("user32", QueryDisplayConfig)
    X("user32", DisplayConfigGetDeviceInfo) X("user32", DragDetect)
    X("version", GetFileVersionInfoSizeA) X("version", GetFileVersionInfoA) X("version", VerQueryValueA)
    X("ole32", PropVariantCopy) X("ole32", RoGetAgileReference) X("ole32", CoCreateFreeThreadedMarshaler)
    X("shlwapi", SHDeleteKeyW) X("shell32", SHFileOperationW) X("shell32", DllGetVersion)
    X("opengl32", wglGetProcAddress) X("opengl32", wglDeleteContext) X("opengl32", wglMakeCurrent) X("opengl32", wglGetCurrentDC)
    X("opengl32", wglCreateContext) X("opengl32", wglGetCurrentContext)
    X("winmm", waveInOpen) X("winmm", waveInGetDevCapsW) X("winmm", waveInGetDevCapsA) X("winmm", waveInClose) X("winmm", waveInPrepareHeader)
    X("winmm", waveInUnprepareHeader) X("winmm", waveInAddBuffer) X("winmm", waveInStart) X("winmm", waveInReset)
    { "oleaut32", "#12", h_VariantChangeType }, X("oleaut32", VariantChangeType)
    X("imm32", ImmGetContext) X("imm32", ImmReleaseContext) X("imm32", ImmAssociateContext) X("imm32", ImmAssociateContextEx)
    X("imm32", ImmGetCompositionStringW) X("imm32", ImmSetCompositionStringW) X("imm32", ImmNotifyIME) X("imm32", ImmGetConversionStatus)
    X("hid", HidP_GetData) X("hid", HidP_MaxDataListLength)
    X("combase", RoInitialize) X("combase", RoUninitialize) X("combase", RoActivateInstance) X("combase", RoGetActivationFactory)
    X("combase", WindowsCreateString) X("combase", WindowsCreateStringReference) X("combase", WindowsDeleteString)
    X("combase", WindowsDuplicateString) X("combase", WindowsGetStringRawBuffer) X("combase", WindowsCompareStringOrdinal)
    X("d3d11", D3D11On12CreateDevice)
    X("crypt32", CertOpenStore) X("crypt32", CertCloseStore) X("crypt32", CertAddEncodedCertificateToStore) X("crypt32", CertGetCertificateChain)
    X("crypt32", CertVerifyCertificateChainPolicy) X("crypt32", CertFreeCertificateChain) X("crypt32", CertFreeCertificateContext)
    { "ws2_32", "#53", h_getprotobyname }, X("ws2_32", getprotobyname) { "ws2_32", "#103", h_WSAAsyncGetHostByName }, X("ws2_32", WSAAsyncGetHostByName)
    { "ws2_32", "#108", h_WSACancelAsyncRequest }, X("ws2_32", WSACancelAsyncRequest) X("ws2_32", WSAEventSelect) X("ws2_32", WSAEnumNetworkEvents)
    X("ws2_32", WSAWaitForMultipleEvents) X("ws2_32", WSAResetEvent) X("ws2_32", WSASendDisconnect)
    X("dwmapi", DwmSetWindowAttribute) X("dwmapi", DwmGetWindowAttribute)
};
const size_t y0_winextra_nexports = sizeof y0_winextra_exports / sizeof y0_winextra_exports[0];
