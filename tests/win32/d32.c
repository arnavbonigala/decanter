#define COBJMACROS
#include <windows.h>
#include <initguid.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <d3dcompiler.h>
#include <d3d11shader.h>
#include <stdarg.h>

#ifndef ID3D11ShaderReflection_GetDesc
#define V(o) ((o)->lpVtbl)
#define ID3D11ShaderReflectionType_GetDesc(t, d) V(t)->GetDesc(t, d)
#define ID3D11ShaderReflectionType_GetMemberTypeName(t, i) V(t)->GetMemberTypeName(t, i)
#define ID3D11ShaderReflectionType_GetMemberTypeByIndex(t, i) V(t)->GetMemberTypeByIndex(t, i)
#define ID3D11ShaderReflection_GetDesc(r, d) V(r)->GetDesc(r, d)
#define ID3D11ShaderReflection_GetConstantBufferByIndex(r, i) V(r)->GetConstantBufferByIndex(r, i)
#define ID3D11ShaderReflection_GetConstantBufferByName(r, n) V(r)->GetConstantBufferByName(r, n)
#define ID3D11ShaderReflection_GetVariableByName(r, n) V(r)->GetVariableByName(r, n)
#define ID3D11ShaderReflection_GetResourceBindingDesc(r, i, d) V(r)->GetResourceBindingDesc(r, i, d)
#define ID3D11ShaderReflection_GetResourceBindingDescByName(r, n, d) V(r)->GetResourceBindingDescByName(r, n, d)
#define ID3D11ShaderReflection_GetInputParameterDesc(r, i, d) V(r)->GetInputParameterDesc(r, i, d)
#define ID3D11ShaderReflection_GetOutputParameterDesc(r, i, d) V(r)->GetOutputParameterDesc(r, i, d)
#define ID3D11ShaderReflection_GetThreadGroupSize(r, x, y, z) V(r)->GetThreadGroupSize(r, x, y, z)
#define ID3D11ShaderReflection_GetMinFeatureLevel(r, l) V(r)->GetMinFeatureLevel(r, l)
#define ID3D11ShaderReflection_Release(r) V(r)->Release(r)
#define ID3D11ShaderReflectionConstantBuffer_GetDesc(b, d) V(b)->GetDesc(b, d)
#define ID3D11ShaderReflectionConstantBuffer_GetVariableByIndex(b, i) V(b)->GetVariableByIndex(b, i)
#define ID3D11ShaderReflectionVariable_GetDesc(v, d) V(v)->GetDesc(v, d)
#define ID3D11ShaderReflectionVariable_GetType(v) V(v)->GetType(v)
#define ID3D11ShaderReflectionVariable_GetBuffer(v) V(v)->GetBuffer(v)
#endif

#ifdef __MINGW32__
void* memset(void* d, int v, size_t n) { volatile unsigned char* p = d; while (n--) *p++ = (unsigned char)v; return d; }
void* memcpy(void* d, const void* s, size_t n) { volatile unsigned char* p = d; const unsigned char* q = s; while (n--) *p++ = *q++; return d; }
int memcmp(const void* a, const void* b, size_t n) { const unsigned char *p = a, *q = b; for (; n; n--, p++, q++) if (*p != *q) return *p - *q; return 0; }
void __main(void) {}
int main(void);
void mainCRTStartup(void) { ExitProcess((UINT)main()); }
int _fltused;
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
static unsigned long H(HRESULT h) { return (unsigned long)h; }

static const char src[] =
    "cbuffer CB0 : register(b0) { float4x4 wvp; float3 tint; float k; int2 ofs; };\n"
    "struct S { float a; float2 b; };\n"
    "cbuffer CB1 : register(b2) { S items[3]; float last; };\n"
    "Texture2D tex : register(t1);\n"
    "Texture1D ramp : register(t3);\n"
    "SamplerState smp : register(s0);\n"
    "struct VI { float3 pos : POSITION; float2 uv : TEXCOORD0; uint id : SV_VertexID; };\n"
    "struct VO { float4 pos : SV_Position; float2 uv : TEXCOORD0; float4 col : COLOR1; };\n"
    "VO vs(VI i) { VO o; o.pos = mul(float4(i.pos, 1), wvp); o.uv = i.uv + ofs; o.col = float4(tint * k + items[i.id % 3].b.x + last, 1); return o; }\n"
    "float4 ps(VO i) : SV_Target { return tex.Sample(smp, i.uv) * ramp.Sample(smp, i.uv.x) * i.col; }\n"
    "RWStructuredBuffer<uint> outb : register(u0);\n"
    "[numthreads(8, 4, 2)] void cs(uint3 t : SV_DispatchThreadID) { outb[t.x] = t.y; }\n";

static void dump_type(ID3D11ShaderReflectionType* t, int depth) {
    D3D11_SHADER_TYPE_DESC d;
    if (FAILED(ID3D11ShaderReflectionType_GetDesc(t, &d))) { L("d%d type: fail", depth); return; }
    L("d%d type class=%u type=%u rows=%u cols=%u elems=%u members=%u", depth, d.Class, d.Type, d.Rows, d.Columns, d.Elements, d.Members);
    for (UINT i = 0; i < d.Members; i++) {
        const char* n = ID3D11ShaderReflectionType_GetMemberTypeName(t, i);
        L("d%d member %s", depth, n ? n : "(null)");
        dump_type(ID3D11ShaderReflectionType_GetMemberTypeByIndex(t, i), depth + 1);
    }
}

static void reflect(const char* entry, const char* target) {
    ID3DBlob *code = NULL, *err = NULL;
    HRESULT hr = D3DCompile(src, sizeof src - 1, "d32.hlsl", NULL, NULL, entry, target, 0, 0, &code, &err);
    L("== reflect %s %s", entry, target);
    L("compile %lx", H(hr));
    if (FAILED(hr)) { if (err) L("err %s", (const char*)ID3D10Blob_GetBufferPointer(err)); return; }
    ID3D11ShaderReflection* r = NULL;
    hr = D3DReflect(ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), &IID_ID3D11ShaderReflection, (void**)&r);
    L("reflect %lx", H(hr));
    if (FAILED(hr)) return;
    D3D11_SHADER_DESC sd;
    ID3D11ShaderReflection_GetDesc(r, &sd);
    L("version %x cbs=%u res=%u in=%u out=%u", sd.Version, sd.ConstantBuffers, sd.BoundResources, sd.InputParameters, sd.OutputParameters);
    for (UINT i = 0; i < sd.ConstantBuffers; i++) {
        ID3D11ShaderReflectionConstantBuffer* cb = ID3D11ShaderReflection_GetConstantBufferByIndex(r, i);
        D3D11_SHADER_BUFFER_DESC bd;
        ID3D11ShaderReflectionConstantBuffer_GetDesc(cb, &bd);
        L("cb %s type=%u vars=%u size=%u", bd.Name, bd.Type, bd.Variables, bd.Size);
        for (UINT k = 0; k < bd.Variables; k++) {
            ID3D11ShaderReflectionVariable* v = ID3D11ShaderReflectionConstantBuffer_GetVariableByIndex(cb, k);
            D3D11_SHADER_VARIABLE_DESC vd;
            ID3D11ShaderReflectionVariable_GetDesc(v, &vd);
            L("var %s start=%u size=%u", vd.Name, vd.StartOffset, vd.Size);
            dump_type(ID3D11ShaderReflectionVariable_GetType(v), 1);
            L("buffer-of-var same=%d", ID3D11ShaderReflectionVariable_GetBuffer(v) == cb);
        }
    }
    D3D11_SHADER_VARIABLE_DESC nd;
    L("missing var getdesc %lx", H(ID3D11ShaderReflectionVariable_GetDesc(ID3D11ShaderReflection_GetVariableByName(r, "nope"), &nd)));
    D3D11_SHADER_BUFFER_DESC nb;
    L("missing cb getdesc %lx", H(ID3D11ShaderReflectionConstantBuffer_GetDesc(ID3D11ShaderReflection_GetConstantBufferByName(r, "nope"), &nb)));
    for (UINT i = 0; i < sd.BoundResources; i++) {
        D3D11_SHADER_INPUT_BIND_DESC b;
        ID3D11ShaderReflection_GetResourceBindingDesc(r, i, &b);
        L("bind %s type=%u point=%u count=%u ret=%u dim=%u", b.Name, b.Type, b.BindPoint, b.BindCount, b.ReturnType, b.Dimension);
    }
    D3D11_SHADER_INPUT_BIND_DESC bb;
    L("bind by name tex %lx", H(ID3D11ShaderReflection_GetResourceBindingDescByName(r, "tex", &bb)));
    for (UINT i = 0; i < sd.InputParameters; i++) {
        D3D11_SIGNATURE_PARAMETER_DESC p;
        ID3D11ShaderReflection_GetInputParameterDesc(r, i, &p);
        L("in %s%u reg=%u sv=%u comp=%u mask=%x", p.SemanticName, p.SemanticIndex, p.Register, p.SystemValueType, p.ComponentType, p.Mask);
    }
    for (UINT i = 0; i < sd.OutputParameters; i++) {
        D3D11_SIGNATURE_PARAMETER_DESC p;
        ID3D11ShaderReflection_GetOutputParameterDesc(r, i, &p);
        L("out %s%u reg=%u sv=%u comp=%u mask=%x", p.SemanticName, p.SemanticIndex, p.Register, p.SystemValueType, p.ComponentType, p.Mask);
    }
    UINT x = 0, y = 0, z = 0;
    UINT tot = ID3D11ShaderReflection_GetThreadGroupSize(r, &x, &y, &z);
    L("threads %u %u %u total %u", x, y, z, tot);
    D3D_FEATURE_LEVEL fl = 0;
    ID3D11ShaderReflection_GetMinFeatureLevel(r, &fl);
    L("min level %x", fl);
    ID3DBlob* part = NULL;
    hr = D3DGetBlobPart(ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), D3D_BLOB_INPUT_SIGNATURE_BLOB, 0, &part);
    L("input sig blob %lx dxbc=%d", H(hr), part && !memcmp(ID3D10Blob_GetBufferPointer(part), "DXBC", 4));
    ID3DBlob* strip = NULL;
    hr = D3DStripShader(ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), D3DCOMPILER_STRIP_REFLECTION_DATA, &strip);
    L("strip %lx smaller=%d", H(hr), strip && ID3D10Blob_GetBufferSize(strip) < ID3D10Blob_GetBufferSize(code));
    ID3D11ShaderReflection_Release(r);
}

static LRESULT CALLBACK wp(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcA(h, m, w, l); }

int main(void) {
    lg = CreateFileA("d32.log", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    L("== device");
    D3D_FEATURE_LEVEL got = 0;
    D3D_FEATURE_LEVEL l1[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1 };
    D3D_FEATURE_LEVEL l2[] = { D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0 };
    D3D_FEATURE_LEVEL l3[] = { (D3D_FEATURE_LEVEL)0xc000 };
    L("probe %lx", H(D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, l1, 2, D3D11_SDK_VERSION, NULL, &got, NULL)));
    L("probe level %x", got);
    ID3D11Device* dv = NULL;
    ID3D11DeviceContext* cx = NULL;
    L("create 10_x %lx", H(D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, l2, 2, D3D11_SDK_VERSION, &dv, &got, &cx)));
    L("level %x", got);
    if (dv) { ID3D11DeviceContext_Release(cx); ID3D11Device_Release(dv); dv = NULL; }
    HRESULT hr12 = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, l3, 1, D3D11_SDK_VERSION, &dv, &got, &cx);
    L("only 12_0 failed %d", FAILED(hr12));

    WNDCLASSA wc = { 0 };
    wc.lpfnWndProc = wp;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.lpszClassName = "d32";
    RegisterClassA(&wc);
    HWND w = CreateWindowA("d32", "d32", WS_OVERLAPPEDWINDOW, 0, 0, 400, 300, NULL, NULL, wc.hInstance, NULL);
    DXGI_SWAP_CHAIN_DESC scd = { 0 };
    scd.BufferDesc.Width = 320;
    scd.BufferDesc.Height = 240;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.SampleDesc.Count = 1;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.BufferCount = 2;
    scd.OutputWindow = w;
    scd.Windowed = TRUE;
    scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    IDXGISwapChain* sc = NULL;
    L("== swapchain");
    L("create and swap %lx", H(D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, l1, 2, D3D11_SDK_VERSION, &scd, &sc, &dv, &got, &cx)));
    L("level %x", got);
    DXGI_SWAP_CHAIN_DESC g;
    IDXGISwapChain_GetDesc(sc, &g);
    L("desc %ux%u fmt=%u count=%u flags=%x", g.BufferDesc.Width, g.BufferDesc.Height, g.BufferDesc.Format, g.BufferCount, g.Flags);
    IDXGISwapChain2* sc2 = NULL;
    if (SUCCEEDED(IDXGISwapChain_QueryInterface(sc, &IID_IDXGISwapChain2, (void**)&sc2))) {
        UINT ml = 99;
        L("set latency non-waitable %lx", H(IDXGISwapChain2_SetMaximumFrameLatency(sc2, 2)));
        L("get latency non-waitable %lx", H(IDXGISwapChain2_GetMaximumFrameLatency(sc2, &ml)));
        IDXGISwapChain2_Release(sc2);
    } else L("no swapchain2");
    DXGI_MODE_DESC md = { 0 };
    md.Width = 400;
    md.Height = 300;
    md.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    L("resize target %lx", H(IDXGISwapChain_ResizeTarget(sc, &md)));
    RECT cr;
    GetClientRect(w, &cr);
    L("client after resize %ldx%ld", cr.right - cr.left, cr.bottom - cr.top);
    L("resize target null %lx", H(IDXGISwapChain_ResizeTarget(sc, NULL)));
    IDXGIOutput* out = NULL;
    L("containing output %lx", H(IDXGISwapChain_GetContainingOutput(sc, &out)));
    if (out) {
        DXGI_OUTPUT_DESC od;
        IDXGIOutput_GetDesc(out, &od);
        L("output attached=%d rotation=%u monitor-nonnull=%d", od.AttachedToDesktop, od.Rotation, od.Monitor != NULL);
        DXGI_MODE_DESC want = { 0 }, best = { 0 };
        want.Width = 1281;
        want.Height = 719;
        want.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        L("closest %lx", H(IDXGIOutput_FindClosestMatchingMode(out, &want, &best, (IUnknown*)dv)));
        UINT n = 0;
        IDXGIOutput_GetDisplayModeList(out, DXGI_FORMAT_R8G8B8A8_UNORM, 0, &n, NULL);
        DXGI_MODE_DESC* ml = HeapAlloc(GetProcessHeap(), 0, sizeof *ml * (n ? n : 1));
        IDXGIOutput_GetDisplayModeList(out, DXGI_FORMAT_R8G8B8A8_UNORM, 0, &n, ml);
        int listed = 0;
        for (UINT i = 0; i < n; i++) if (ml[i].Width == best.Width && ml[i].Height == best.Height) listed = 1;
        L("closest is a listed mode %d fmt=%u", listed, best.Format);
        DXGI_MODE_DESC bad = { 0 };
        L("closest unknown fmt no device %lx", H(IDXGIOutput_FindClosestMatchingMode(out, &bad, &best, NULL)));
        LARGE_INTEGER f, a, b;
        QueryPerformanceFrequency(&f);
        QueryPerformanceCounter(&a);
        for (int i = 0; i < 3; i++) IDXGIOutput_WaitForVBlank(out);
        QueryPerformanceCounter(&b);
        LONGLONG us = (b.QuadPart - a.QuadPart) * 1000000 / f.QuadPart;
        L("three vblanks took >= 8ms %d", us >= 8000);
        IDXGIOutput_Release(out);
    }

    L("== multithread");
    {
        static const GUID iid_mt = { 0x9b7e4e00, 0x342c, 0x4106, { 0xa1, 0x9f, 0x4f, 0x27, 0x04, 0xf6, 0x89, 0xf0 } };
        typedef struct mtv { HRESULT (WINAPI* qi)(void*, REFIID, void**); ULONG (WINAPI* ar)(void*); ULONG (WINAPI* rl)(void*);
            void (WINAPI* enter)(void*); void (WINAPI* leave)(void*); BOOL (WINAPI* set)(void*, BOOL); BOOL (WINAPI* get)(void*); } mtv;
        typedef struct { mtv* v; } mto;
        mto* m = NULL;
        L("ctx qi %lx", H(ID3D11DeviceContext_QueryInterface(cx, &iid_mt, (void**)&m)));
        if (m) {
            L("initial %d", m->v->get(m));
            L("set1 prev %d", m->v->set(m, TRUE));
            L("now %d", m->v->get(m));
            m->v->enter(m);
            ID3D11DeviceContext_Flush(cx);
            m->v->leave(m);
            L("set0 prev %d", m->v->set(m, FALSE));
            mto* m2 = NULL;
            L("dev qi %lx", H(ID3D11Device_QueryInterface(dv, &iid_mt, (void**)&m2)));
            if (m2) { L("dev view %d", m2->v->get(m2)); m2->v->rl(m2); }
            m->v->rl(m);
        }
    }
    L("== texture1d");
    D3D11_TEXTURE1D_DESC t1 = { 64, 0, 1, DXGI_FORMAT_R8G8B8A8_UNORM, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET, 0, 0 };
    ID3D11Texture1D* tx = NULL;
    L("create %lx", H(ID3D11Device_CreateTexture1D(dv, &t1, NULL, &tx)));
    if (tx) {
        D3D11_TEXTURE1D_DESC t2;
        ID3D11Texture1D_GetDesc(tx, &t2);
        L("desc w=%u mips=%u arr=%u fmt=%u bind=%x", t2.Width, t2.MipLevels, t2.ArraySize, t2.Format, t2.BindFlags);
        D3D11_RESOURCE_DIMENSION dim;
        ID3D11Texture1D_GetType(tx, &dim);
        L("type %u", dim);
        ID3D11ShaderResourceView* sv = NULL;
        L("srv %lx", H(ID3D11Device_CreateShaderResourceView(dv, (ID3D11Resource*)tx, NULL, &sv)));
        D3D11_SHADER_RESOURCE_VIEW_DESC vd;
        if (sv) { ID3D11ShaderResourceView_GetDesc(sv, &vd); L("srv dim=%u mips=%u", vd.ViewDimension, vd.Texture1D.MipLevels); }
        D3D11_RENDER_TARGET_VIEW_DESC rd = { DXGI_FORMAT_R8G8B8A8_UNORM, D3D11_RTV_DIMENSION_TEXTURE1D };
        rd.Texture1D.MipSlice = 2;
        ID3D11RenderTargetView* rv = NULL;
        L("rtv %lx", H(ID3D11Device_CreateRenderTargetView(dv, (ID3D11Resource*)tx, &rd, &rv)));
        if (rv) { D3D11_RENDER_TARGET_VIEW_DESC r2; ID3D11RenderTargetView_GetDesc(rv, &r2); L("rtv dim=%u mip=%u", r2.ViewDimension, r2.Texture1D.MipSlice); }
        float red[4] = { 1, 0, 0, 1 };
        if (rv) ID3D11DeviceContext_ClearRenderTargetView(cx, rv, red);
    }

    L("== formats");
    static const DXGI_FORMAT fm[] = { 28, 29, 87, 91, 24, 10, 2, 41, 42, 57, 54, 61, 6, 71, 77, 98, 40, 45, 55, 27 };
    for (UINT i = 0; i < sizeof fm / sizeof fm[0]; i++) {
        UINT s = 0;
        HRESULT h = ID3D11Device_CheckFormatSupport(dv, fm[i], &s);
        UINT core = D3D11_FORMAT_SUPPORT_BUFFER | D3D11_FORMAT_SUPPORT_IA_VERTEX_BUFFER | D3D11_FORMAT_SUPPORT_IA_INDEX_BUFFER | D3D11_FORMAT_SUPPORT_TEXTURE2D |
                    D3D11_FORMAT_SUPPORT_SHADER_SAMPLE | D3D11_FORMAT_SUPPORT_RENDER_TARGET | D3D11_FORMAT_SUPPORT_BLENDABLE | D3D11_FORMAT_SUPPORT_DEPTH_STENCIL |
                    D3D11_FORMAT_SUPPORT_DISPLAY | D3D11_FORMAT_SUPPORT_TYPED_UNORDERED_ACCESS_VIEW | D3D11_FORMAT_SUPPORT_SHADER_SAMPLE_COMPARISON;
        UINT q = 0;
        ID3D11Device_CheckMultisampleQualityLevels(dv, fm[i], 4, &q);
        L("fmt %u hr=%lx core=%x msaa4=%d", fm[i], H(h), s & core, q > 0);
    }
    D3D11_FEATURE_DATA_FORMAT_SUPPORT2 f2 = { DXGI_FORMAT_R32_UINT, 0 };
    ID3D11Device_CheckFeatureSupport(dv, D3D11_FEATURE_FORMAT_SUPPORT2, &f2, sizeof f2);
    L("r32 uint atomics add=%d cmpstore=%d logicop=%d", !!(f2.OutFormatSupport2 & 1), !!(f2.OutFormatSupport2 & 4), !!(f2.OutFormatSupport2 & 0x100));

    L("== queries");
    D3D11_QUERY_DESC qd = { D3D11_QUERY_EVENT, 0 };
    ID3D11Query* q = NULL;
    ID3D11Device_CreateQuery(dv, &qd, &q);
    ID3D11DeviceContext_End(cx, (ID3D11Asynchronous*)q);
    BOOL done = FALSE;
    int spins = 0;
    while (ID3D11DeviceContext_GetData(cx, (ID3D11Asynchronous*)q, &done, sizeof done, 0) == S_FALSE && spins < 100000) spins++;
    L("event done=%d", done);
    D3D11_QUERY_DESC dd = { D3D11_QUERY_TIMESTAMP_DISJOINT, 0 }, td = { D3D11_QUERY_TIMESTAMP, 0 };
    ID3D11Query *qj = NULL, *t0 = NULL, *t1q = NULL;
    ID3D11Device_CreateQuery(dv, &dd, &qj);
    ID3D11Device_CreateQuery(dv, &td, &t0);
    ID3D11Device_CreateQuery(dv, &td, &t1q);
    ID3D11DeviceContext_Begin(cx, (ID3D11Asynchronous*)qj);
    ID3D11DeviceContext_End(cx, (ID3D11Asynchronous*)t0);
    ID3D11DeviceContext_End(cx, (ID3D11Asynchronous*)t1q);
    ID3D11DeviceContext_End(cx, (ID3D11Asynchronous*)qj);
    D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj;
    while (ID3D11DeviceContext_GetData(cx, (ID3D11Asynchronous*)qj, &dj, sizeof dj, 0) == S_FALSE) {}
    UINT64 a0 = 0, a1 = 0;
    while (ID3D11DeviceContext_GetData(cx, (ID3D11Asynchronous*)t0, &a0, sizeof a0, 0) == S_FALSE) {}
    while (ID3D11DeviceContext_GetData(cx, (ID3D11Asynchronous*)t1q, &a1, sizeof a1, 0) == S_FALSE) {}
    L("disjoint freq-nonzero=%d ordered=%d", dj.Frequency != 0, a1 >= a0 && a0 != 0);

    reflect("vs", "vs_5_0");
    reflect("ps", "ps_5_0");
    reflect("cs", "cs_5_0");
    ID3DBlob* pre = NULL;
    L("== preprocess");
    L("preprocess %lx", H(D3DPreprocess("#define X 3\nint y = X;\n", 22, NULL, NULL, NULL, &pre, NULL)));
    if (pre) {
        const char* t = ID3D10Blob_GetBufferPointer(pre);
        SIZE_T n = ID3D10Blob_GetBufferSize(pre);
        int has = 0;
        for (SIZE_T i = 0; i < n; i++) if (t[i] == '3') has = 1;
        L("has value %d", has);
    }
    ID3DBlob* bl = NULL;
    L("create blob %lx size=%u", H(D3DCreateBlob(40, &bl)), bl ? (UINT)ID3D10Blob_GetBufferSize(bl) : 0);
    L("== end");
    CloseHandle(lg);
    return 0;
}
