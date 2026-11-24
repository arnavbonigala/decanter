#define COBJMACROS
#define WIDL_C_INLINE_WRAPPERS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <d3d12sdklayers.h>
#include "shaders.h"

void* memset(void* d, int c, size_t n) { unsigned char* p = d; while (n--) *p++ = (unsigned char)c; return d; }
void* memcpy(void* d, const void* s, size_t n) { unsigned char* p = d; const unsigned char* q = s; while (n--) *p++ = *q++; return d; }
int memcmp(const void* a, const void* b, size_t n) { const unsigned char *p = a, *q = b; for (; n; n--, p++, q++) if (*p != *q) return *p - *q; return 0; }

__declspec(dllexport) const UINT D3D12SDKVersion = 614;
__declspec(dllexport) const char* D3D12SDKPath = ".\\D3D12\\";

static ID3D12Device* dev;
static ID3D12CommandQueue* q;
static ID3D12CommandAllocator* alloc;
static ID3D12GraphicsCommandList* cl;
static ID3D12Fence* fence;
static HANDLE fev;
static UINT64 fval;
static char info[8192];
static int info_n;
enum { W = 64, H = 64 };

static void log_line(const char* s) {
    DWORD n;
    HANDLE f = CreateFileA("d12t.log", FILE_APPEND_DATA, 0, NULL, OPEN_ALWAYS, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    WriteFile(f, s, lstrlenA(s), &n, NULL);
    WriteFile(f, "\r\n", 2, &n, NULL);
    CloseHandle(f);
}
static void save(const char* name, const void* data, DWORD len) {
    char path[64];
    lstrcpyA(path, name);
    lstrcatA(path, ".bin");
    HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    DWORD n;
    if (f != INVALID_HANDLE_VALUE) { WriteFile(f, data, len, &n, NULL); CloseHandle(f); }
    log_line(name);
    HRESULT rr = ID3D12Device_GetDeviceRemovedReason(dev);
    if (rr) { char m[64]; wsprintfA(m, "device removed %x", (UINT)rr); log_line(m); }
}
static void I(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    info_n += wvsprintfA(info + info_n, fmt, ap);
    va_end(ap);
    info[info_n++] = '\n';
}

static void run(void) {
    ID3D12GraphicsCommandList_Close(cl);
    ID3D12CommandList* l = (ID3D12CommandList*)cl;
    ID3D12CommandQueue_ExecuteCommandLists(q, 1, &l);
    ID3D12CommandQueue_Signal(q, fence, ++fval);
    if (ID3D12Fence_GetCompletedValue(fence) < fval) {
        ID3D12Fence_SetEventOnCompletion(fence, fval, fev);
        WaitForSingleObject(fev, 10000);
    }
    ID3D12CommandAllocator_Reset(alloc);
    ID3D12GraphicsCommandList_Reset(cl, alloc, NULL);
}
static ID3D12Resource* buffer(D3D12_HEAP_TYPE heap, UINT64 size, D3D12_RESOURCE_FLAGS flags, D3D12_RESOURCE_STATES st) {
    D3D12_HEAP_PROPERTIES hp = { heap, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 1, 1 };
    D3D12_RESOURCE_DESC d = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, size, 1, 1, 1, DXGI_FORMAT_UNKNOWN, { 1, 0 }, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, flags };
    ID3D12Resource* r = NULL;
    if (FAILED(ID3D12Device_CreateCommittedResource(dev, &hp, D3D12_HEAP_FLAG_NONE, &d, st, NULL, &IID_ID3D12Resource, (void**)&r))) log_line("buffer failed");
    return r;
}
static ID3D12Resource* texture(DXGI_FORMAT fmt, UINT w, UINT h, D3D12_RESOURCE_FLAGS flags, D3D12_RESOURCE_STATES st) {
    D3D12_HEAP_PROPERTIES hp = { D3D12_HEAP_TYPE_DEFAULT, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 1, 1 };
    D3D12_RESOURCE_DESC d = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, w, h, 1, 1, fmt, { 1, 0 }, D3D12_TEXTURE_LAYOUT_UNKNOWN, flags };
    ID3D12Resource* r = NULL;
    if (FAILED(ID3D12Device_CreateCommittedResource(dev, &hp, D3D12_HEAP_FLAG_NONE, &d, st, NULL, &IID_ID3D12Resource, (void**)&r))) log_line("texture failed");
    return r;
}
static void barrier(ID3D12Resource* r, D3D12_RESOURCE_STATES a, D3D12_RESOURCE_STATES b) {
    D3D12_RESOURCE_BARRIER br;
    memset(&br, 0, sizeof br);
    br.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    br.Transition.pResource = r;
    br.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    br.Transition.StateBefore = a;
    br.Transition.StateAfter = b;
    ID3D12GraphicsCommandList_ResourceBarrier(cl, 1, &br);
}
static void uav_barrier(ID3D12Resource* r) {
    D3D12_RESOURCE_BARRIER br;
    memset(&br, 0, sizeof br);
    br.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
    br.UAV.pResource = r;
    ID3D12GraphicsCommandList_ResourceBarrier(cl, 1, &br);
}
static void dump_buf(const char* name, ID3D12Resource* src, D3D12_RESOURCE_STATES st, UINT size) {
    ID3D12Resource* rb = buffer(D3D12_HEAP_TYPE_READBACK, size, 0, D3D12_RESOURCE_STATE_COPY_DEST);
    if (st != D3D12_RESOURCE_STATE_COPY_SOURCE) barrier(src, st, D3D12_RESOURCE_STATE_COPY_SOURCE);
    ID3D12GraphicsCommandList_CopyBufferRegion(cl, rb, 0, src, 0, size);
    if (st != D3D12_RESOURCE_STATE_COPY_SOURCE) barrier(src, D3D12_RESOURCE_STATE_COPY_SOURCE, st);
    run();
    void* p = NULL;
    D3D12_RANGE r = { 0, size };
    if (SUCCEEDED(ID3D12Resource_Map(rb, 0, &r, &p))) { save(name, p, size); ID3D12Resource_Unmap(rb, 0, NULL); }
    ID3D12Resource_Release(rb);
}
static void dump_tex(const char* name, ID3D12Resource* tex, D3D12_RESOURCE_STATES st, UINT bpp) {
    D3D12_RESOURCE_DESC d = ID3D12Resource_GetDesc(tex);
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp;
    UINT rows;
    UINT64 rowsize, total;
    ID3D12Device_GetCopyableFootprints(dev, &d, 0, 1, 0, &fp, &rows, &rowsize, &total);
    ID3D12Resource* rb = buffer(D3D12_HEAP_TYPE_READBACK, total, 0, D3D12_RESOURCE_STATE_COPY_DEST);
    barrier(tex, st, D3D12_RESOURCE_STATE_COPY_SOURCE);
    D3D12_TEXTURE_COPY_LOCATION dst = { rb, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT };
    dst.PlacedFootprint = fp;
    D3D12_TEXTURE_COPY_LOCATION src = { tex, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX };
    src.SubresourceIndex = 0;
    ID3D12GraphicsCommandList_CopyTextureRegion(cl, &dst, 0, 0, 0, &src, NULL);
    barrier(tex, D3D12_RESOURCE_STATE_COPY_SOURCE, st);
    run();
    static unsigned char px[W * H * 16];
    unsigned char* p = NULL;
    if (SUCCEEDED(ID3D12Resource_Map(rb, 0, NULL, (void**)&p))) {
        for (UINT y = 0; y < rows; y++) memcpy(px + y * d.Width * bpp, p + y * fp.Footprint.RowPitch, (size_t)d.Width * bpp);
        ID3D12Resource_Unmap(rb, 0, NULL);
        save(name, px, (DWORD)(d.Width * rows * bpp));
    }
    ID3D12Resource_Release(rb);
}
static ID3D12Resource* upload(const void* data, UINT size) {
    ID3D12Resource* up = buffer(D3D12_HEAP_TYPE_UPLOAD, size, 0, D3D12_RESOURCE_STATE_GENERIC_READ);
    void* p;
    ID3D12Resource_Map(up, 0, NULL, &p);
    memcpy(p, data, size);
    ID3D12Resource_Unmap(up, 0, NULL);
    return up;
}
static ID3D12RootSignature* root(const D3D12_ROOT_SIGNATURE_DESC* d) {
    ID3DBlob* blob = NULL;
    ID3DBlob* err = NULL;
    if (FAILED(D3D12SerializeRootSignature(d, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &err))) { log_line("serialize failed"); return NULL; }
    ID3D12RootSignature* rs = NULL;
    ID3D12Device_CreateRootSignature(dev, 0, ID3D10Blob_GetBufferPointer(blob), ID3D10Blob_GetBufferSize(blob), &IID_ID3D12RootSignature, (void**)&rs);
    ID3D10Blob_Release(blob);
    return rs;
}
static ID3D12PipelineState* compute(ID3D12RootSignature* rs, const void* cs, UINT n) {
    D3D12_COMPUTE_PIPELINE_STATE_DESC d;
    memset(&d, 0, sizeof d);
    d.pRootSignature = rs;
    d.CS.pShaderBytecode = cs;
    d.CS.BytecodeLength = n;
    ID3D12PipelineState* p = NULL;
    if (FAILED(ID3D12Device_CreateComputePipelineState(dev, &d, &IID_ID3D12PipelineState, (void**)&p))) log_line("compute pso failed");
    return p;
}

static void t_info(void) {
    D3D12_FEATURE_DATA_D3D12_OPTIONS o;
    memset(&o, 0, sizeof o);
    I("options %d", SUCCEEDED(ID3D12Device_CheckFeatureSupport(dev, D3D12_FEATURE_D3D12_OPTIONS, &o, sizeof o)));
    D3D_FEATURE_LEVEL want[3] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_12_0 };
    D3D12_FEATURE_DATA_FEATURE_LEVELS fl = { 3, want, 0 };
    ID3D12Device_CheckFeatureSupport(dev, D3D12_FEATURE_FEATURE_LEVELS, &fl, sizeof fl);
    I("max feature level at least 12_0 %d", fl.MaxSupportedFeatureLevel >= D3D_FEATURE_LEVEL_12_0);
    D3D12_FEATURE_DATA_FORMAT_SUPPORT fs = { DXGI_FORMAT_R8G8B8A8_UNORM, 0, 0 };
    ID3D12Device_CheckFeatureSupport(dev, D3D12_FEATURE_FORMAT_SUPPORT, &fs, sizeof fs);
    I("rgba8 rt %d srv %d", (fs.Support1 & D3D12_FORMAT_SUPPORT1_RENDER_TARGET) != 0, (fs.Support1 & D3D12_FORMAT_SUPPORT1_SHADER_SAMPLE) != 0);
    static const struct { DXGI_FORMAT f; UINT w, h; } fps[] = { { DXGI_FORMAT_R8G8B8A8_UNORM, 64, 64 }, { DXGI_FORMAT_R8_UNORM, 100, 7 }, { DXGI_FORMAT_BC1_UNORM, 128, 128 },
                                                                 { DXGI_FORMAT_R32G32B32A32_FLOAT, 3, 3 }, { DXGI_FORMAT_R16G16_FLOAT, 300, 2 } };
    for (int i = 0; i < 5; i++) {
        D3D12_RESOURCE_DESC d = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, fps[i].w, fps[i].h, 1, 1, fps[i].f, { 1, 0 }, D3D12_TEXTURE_LAYOUT_UNKNOWN, 0 };
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp;
        UINT rows;
        UINT64 rowsize, total;
        ID3D12Device_GetCopyableFootprints(dev, &d, 0, 1, 0, &fp, &rows, &rowsize, &total);
        I("footprint %d: pitch %u rows %u rowsize %u total %u", i, fp.Footprint.RowPitch, rows, (UINT)rowsize, (UINT)total);
    }
    D3D12_RESOURCE_DESC mip = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, 64, 32, 2, 4, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D12_TEXTURE_LAYOUT_UNKNOWN, 0 };
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp8[8];
    UINT rows8[8];
    UINT64 rs8[8], tot8;
    ID3D12Device_GetCopyableFootprints(dev, &mip, 0, 8, 0, fp8, rows8, rs8, &tot8);
    for (int i = 0; i < 8; i++) I("mip %d offset %u w %u h %u pitch %u", i, (UINT)fp8[i].Offset, fp8[i].Footprint.Width, fp8[i].Footprint.Height, fp8[i].Footprint.RowPitch);
    I("mip total %u", (UINT)tot8);
    D3D12_RESOURCE_DESC b = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, 1000, 1, 1, 1, DXGI_FORMAT_UNKNOWN, { 1, 0 }, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, 0 };
    D3D12_RESOURCE_ALLOCATION_INFO ai = ID3D12Device_GetResourceAllocationInfo(dev, 0, 1, &b);
    I("buffer alloc size %u align %u", (UINT)ai.SizeInBytes, (UINT)ai.Alignment);
    I("fence initial %u", (UINT)fval);
    UINT64 ts = 0;
    I("timestamp freq %d", SUCCEEDED(ID3D12CommandQueue_GetTimestampFrequency(q, &ts)) && ts > 0);
    D3D12_COMMAND_QUEUE_DESC qd = ID3D12CommandQueue_GetDesc(q);
    I("queue type %d priority %d", qd.Type, qd.Priority);
    ID3D12Fence* f2 = NULL;
    ID3D12Device_CreateFence(dev, 5, D3D12_FENCE_FLAG_NONE, &IID_ID3D12Fence, (void**)&f2);
    I("fence created value %u", (UINT)ID3D12Fence_GetCompletedValue(f2));
    ID3D12Fence_Signal(f2, 9);
    I("cpu signal %u", (UINT)ID3D12Fence_GetCompletedValue(f2));
    ID3D12CommandQueue_Wait(q, f2, 9);
    ID3D12CommandQueue_Signal(q, f2, 12);
    HANDLE e = CreateEventA(NULL, FALSE, FALSE, NULL);
    ID3D12Fence_SetEventOnCompletion(f2, 12, e);
    int waited = WaitForSingleObject(e, 5000) == WAIT_OBJECT_0;
    I("gpu signal waited %d value %u", waited, (UINT)ID3D12Fence_GetCompletedValue(f2));
    ID3D12Fence_Release(f2);
    save("info", info, (DWORD)info_n);
}

static void t_copy(void) {
    unsigned char src[512];
    for (int i = 0; i < 512; i++) src[i] = (unsigned char)(i * 7 + 3);
    ID3D12Resource* up = upload(src, 512);
    ID3D12Resource* def = buffer(D3D12_HEAP_TYPE_DEFAULT, 512, 0, D3D12_RESOURCE_STATE_COPY_DEST);
    ID3D12GraphicsCommandList_CopyBufferRegion(cl, def, 0, up, 0, 512);
    ID3D12GraphicsCommandList_CopyBufferRegion(cl, def, 100, up, 300, 50);
    barrier(def, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);
    run();
    dump_buf("copy", def, D3D12_RESOURCE_STATE_COPY_SOURCE, 512);
    ID3D12Resource* def2 = buffer(D3D12_HEAP_TYPE_DEFAULT, 512, 0, D3D12_RESOURCE_STATE_COPY_DEST);
    ID3D12GraphicsCommandList_CopyResource(cl, def2, def);
    barrier(def2, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);
    dump_buf("copy_resource", def2, D3D12_RESOURCE_STATE_COPY_SOURCE, 512);
    ID3D12Resource_Release(up);
    ID3D12Resource_Release(def);
    ID3D12Resource_Release(def2);
}

static ID3D12Resource* gradient;
static void t_texcopy(void) {
    static unsigned int px[W * H];
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) px[y * W + x] = 0xff000000u | (unsigned)(y * 4) << 8 | (unsigned)(x * 4) | (unsigned)((x ^ y) & 0x3f) << 18;
    static unsigned char padded[256 * H];
    for (int y = 0; y < H; y++) memcpy(padded + y * 256, px + y * W, W * 4);
    ID3D12Resource* up = upload(padded, sizeof padded);
    gradient = texture(DXGI_FORMAT_R8G8B8A8_UNORM, W, H, 0, D3D12_RESOURCE_STATE_COPY_DEST);
    D3D12_TEXTURE_COPY_LOCATION dst = { gradient, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX };
    dst.SubresourceIndex = 0;
    D3D12_TEXTURE_COPY_LOCATION src = { up, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT };
    src.PlacedFootprint.Offset = 0;
    src.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    src.PlacedFootprint.Footprint.Width = W;
    src.PlacedFootprint.Footprint.Height = H;
    src.PlacedFootprint.Footprint.Depth = 1;
    src.PlacedFootprint.Footprint.RowPitch = 256;
    ID3D12GraphicsCommandList_CopyTextureRegion(cl, &dst, 0, 0, 0, &src, NULL);
    D3D12_BOX box = { 0, 0, 0, 16, 8, 1 };
    ID3D12GraphicsCommandList_CopyTextureRegion(cl, &dst, 40, 50, 0, &src, &box);
    barrier(gradient, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    run();
    dump_tex("texcopy", gradient, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, 4);
    ID3D12Resource_Release(up);
}

static ID3D12DescriptorHeap* rtv_heap;
static ID3D12Resource* rt;
static D3D12_CPU_DESCRIPTOR_HANDLE rtv;
static void t_clear(void) {
    D3D12_DESCRIPTOR_HEAP_DESC hd = { D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 4, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0 };
    ID3D12Device_CreateDescriptorHeap(dev, &hd, &IID_ID3D12DescriptorHeap, (void**)&rtv_heap);
    rtv = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(rtv_heap);
    D3D12_CLEAR_VALUE cv = { DXGI_FORMAT_R8G8B8A8_UNORM, { { 0, 0, 0, 1 } } };
    D3D12_HEAP_PROPERTIES hp = { D3D12_HEAP_TYPE_DEFAULT, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 1, 1 };
    D3D12_RESOURCE_DESC d = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, W, H, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET };
    ID3D12Device_CreateCommittedResource(dev, &hp, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_RENDER_TARGET, &cv, &IID_ID3D12Resource, (void**)&rt);
    ID3D12Device_CreateRenderTargetView(dev, rt, NULL, rtv);
    float c1[4] = { 0.2f, 0.4f, 0.6f, 1.0f }, c2[4] = { 1.0f, 0.0f, 0.5f, 1.0f };
    ID3D12GraphicsCommandList_ClearRenderTargetView(cl, rtv, c1, 0, NULL);
    D3D12_RECT r[2] = { { 4, 4, 20, 12 }, { 40, 30, 64, 64 } };
    ID3D12GraphicsCommandList_ClearRenderTargetView(cl, rtv, c2, 2, r);
    dump_tex("clear", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
}

static void t_cs_root(void) {
    D3D12_ROOT_PARAMETER p[2];
    memset(p, 0, sizeof p);
    p[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    p[0].Constants.ShaderRegister = 0;
    p[0].Constants.Num32BitValues = 2;
    p[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    p[1].Descriptor.ShaderRegister = 0;
    D3D12_ROOT_SIGNATURE_DESC rd = { 2, p, 0, NULL, 0 };
    ID3D12RootSignature* rs = root(&rd);
    ID3D12PipelineState* pso = compute(rs, cs_root_cso, cs_root_cso_len);
    ID3D12Resource* out = buffer(D3D12_HEAP_TYPE_DEFAULT, 1024, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    ID3D12GraphicsCommandList_SetComputeRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
    ID3D12GraphicsCommandList_SetComputeRoot32BitConstant(cl, 0, 3, 0);
    ID3D12GraphicsCommandList_SetComputeRoot32BitConstant(cl, 0, 100, 1);
    ID3D12GraphicsCommandList_SetComputeRootUnorderedAccessView(cl, 1, ID3D12Resource_GetGPUVirtualAddress(out));
    ID3D12GraphicsCommandList_Dispatch(cl, 4, 1, 1);
    uav_barrier(out);
    dump_buf("cs_root", out, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, 1024);
    ID3D12Resource_Release(out);
    ID3D12PipelineState_Release(pso);
    ID3D12RootSignature_Release(rs);
}

static ID3D12DescriptorHeap* srv_heap;
static UINT srv_inc;
static D3D12_CPU_DESCRIPTOR_HANDLE cpu_at(int i) { D3D12_CPU_DESCRIPTOR_HANDLE h = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(srv_heap); h.ptr += (SIZE_T)i * srv_inc; return h; }
static D3D12_GPU_DESCRIPTOR_HANDLE gpu_at(int i) { D3D12_GPU_DESCRIPTOR_HANDLE h = ID3D12DescriptorHeap_GetGPUDescriptorHandleForHeapStart(srv_heap); h.ptr += (UINT64)i * srv_inc; return h; }
static void t_cs_table(void) {
    float in[64];
    for (int i = 0; i < 64; i++) in[i] = (float)i * 0.25f;
    ID3D12Resource* up = upload(in, sizeof in);
    ID3D12Resource* inb = buffer(D3D12_HEAP_TYPE_DEFAULT, sizeof in, 0, D3D12_RESOURCE_STATE_COPY_DEST);
    ID3D12GraphicsCommandList_CopyBufferRegion(cl, inb, 0, up, 0, sizeof in);
    barrier(inb, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    ID3D12Resource* out = buffer(D3D12_HEAP_TYPE_DEFAULT, sizeof in, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    D3D12_SHADER_RESOURCE_VIEW_DESC sd;
    memset(&sd, 0, sizeof sd);
    sd.Format = DXGI_FORMAT_UNKNOWN;
    sd.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
    sd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    sd.Buffer.NumElements = 16;
    sd.Buffer.StructureByteStride = 16;
    ID3D12Device_CreateShaderResourceView(dev, inb, &sd, cpu_at(2));
    D3D12_UNORDERED_ACCESS_VIEW_DESC ud;
    memset(&ud, 0, sizeof ud);
    ud.Format = DXGI_FORMAT_UNKNOWN;
    ud.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    ud.Buffer.NumElements = 16;
    ud.Buffer.StructureByteStride = 16;
    ID3D12Device_CreateUnorderedAccessView(dev, out, NULL, &ud, cpu_at(3));
    D3D12_DESCRIPTOR_RANGE rg[2] = { { D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, 0 }, { D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 1, 0, 1 } };
    D3D12_ROOT_PARAMETER p;
    memset(&p, 0, sizeof p);
    p.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    p.DescriptorTable.NumDescriptorRanges = 2;
    p.DescriptorTable.pDescriptorRanges = rg;
    D3D12_ROOT_SIGNATURE_DESC rd = { 1, &p, 0, NULL, 0 };
    ID3D12RootSignature* rs = root(&rd);
    ID3D12PipelineState* pso = compute(rs, cs_table_cso, cs_table_cso_len);
    ID3D12GraphicsCommandList_SetDescriptorHeaps(cl, 1, &srv_heap);
    ID3D12GraphicsCommandList_SetComputeRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
    ID3D12GraphicsCommandList_SetComputeRootDescriptorTable(cl, 0, gpu_at(2));
    ID3D12GraphicsCommandList_Dispatch(cl, 1, 1, 1);
    uav_barrier(out);
    dump_buf("cs_table", out, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, sizeof in);
    ID3D12Resource_Release(up);
    ID3D12Resource_Release(inb);
    ID3D12Resource_Release(out);
    ID3D12PipelineState_Release(pso);
    ID3D12RootSignature_Release(rs);
}

static void t_cs_tex(void) {
    ID3D12Resource* img = texture(DXGI_FORMAT_R8G8B8A8_UNORM, W, H, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    D3D12_UNORDERED_ACCESS_VIEW_DESC ud;
    memset(&ud, 0, sizeof ud);
    ud.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    ud.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
    ID3D12Device_CreateUnorderedAccessView(dev, img, NULL, &ud, cpu_at(5));
    D3D12_DESCRIPTOR_RANGE rg = { D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 0, 0, 0 };
    D3D12_ROOT_PARAMETER p;
    memset(&p, 0, sizeof p);
    p.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    p.DescriptorTable.NumDescriptorRanges = 1;
    p.DescriptorTable.pDescriptorRanges = &rg;
    D3D12_ROOT_SIGNATURE_DESC rd = { 1, &p, 0, NULL, 0 };
    ID3D12RootSignature* rs = root(&rd);
    ID3D12PipelineState* pso = compute(rs, cs_tex_cso, cs_tex_cso_len);
    ID3D12GraphicsCommandList_SetDescriptorHeaps(cl, 1, &srv_heap);
    ID3D12GraphicsCommandList_SetComputeRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
    ID3D12GraphicsCommandList_SetComputeRootDescriptorTable(cl, 0, gpu_at(5));
    ID3D12GraphicsCommandList_Dispatch(cl, W / 8, H / 8, 1);
    uav_barrier(img);
    dump_tex("cs_tex", img, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, 4);
    ID3D12Resource_Release(img);
    ID3D12PipelineState_Release(pso);
    ID3D12RootSignature_Release(rs);
}

static ID3D12PipelineState* graphics(ID3D12RootSignature* rs, const void* vs, UINT vn, const void* ps, UINT pn, const D3D12_INPUT_ELEMENT_DESC* il, UINT nil) {
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d;
    memset(&d, 0, sizeof d);
    d.pRootSignature = rs;
    d.VS.pShaderBytecode = vs;
    d.VS.BytecodeLength = vn;
    d.PS.pShaderBytecode = ps;
    d.PS.BytecodeLength = pn;
    d.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    d.BlendState.RenderTarget[0].SrcBlend = D3D12_BLEND_ONE;
    d.BlendState.RenderTarget[0].DestBlend = D3D12_BLEND_ZERO;
    d.BlendState.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
    d.BlendState.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
    d.BlendState.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;
    d.BlendState.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
    d.SampleMask = 0xffffffffu;
    d.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    d.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    d.RasterizerState.DepthClipEnable = TRUE;
    d.InputLayout.pInputElementDescs = il;
    d.InputLayout.NumElements = nil;
    d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    d.NumRenderTargets = 1;
    d.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    d.SampleDesc.Count = 1;
    ID3D12PipelineState* p = NULL;
    if (FAILED(ID3D12Device_CreateGraphicsPipelineState(dev, &d, &IID_ID3D12PipelineState, (void**)&p))) log_line("graphics pso failed");
    return p;
}
static void viewport(void) {
    D3D12_VIEWPORT vp = { 0, 0, W, H, 0, 1 };
    D3D12_RECT sc = { 0, 0, W, H };
    ID3D12GraphicsCommandList_RSSetViewports(cl, 1, &vp);
    ID3D12GraphicsCommandList_RSSetScissorRects(cl, 1, &sc);
    ID3D12GraphicsCommandList_OMSetRenderTargets(cl, 1, &rtv, FALSE, NULL);
}
static void t_triangle(void) {
    D3D12_ROOT_SIGNATURE_DESC rd = { 0, NULL, 0, NULL, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT };
    ID3D12RootSignature* rs = root(&rd);
    D3D12_INPUT_ELEMENT_DESC il[2] = { { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
                                       { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 } };
    ID3D12PipelineState* pso = graphics(rs, vs_tri_cso, vs_tri_cso_len, ps_tri_cso, ps_tri_cso_len, il, 2);
    float v[18] = { -0.8f, -0.8f, 1, 0, 0, 1, 0.0f, 0.8f, 0, 1, 0, 1, 0.8f, -0.8f, 0, 0, 1, 1 };
    ID3D12Resource* vb = upload(v, sizeof v);
    D3D12_VERTEX_BUFFER_VIEW vbv = { ID3D12Resource_GetGPUVirtualAddress(vb), sizeof v, 24 };
    float black[4] = { 0, 0, 0, 1 };
    ID3D12GraphicsCommandList_ClearRenderTargetView(cl, rtv, black, 0, NULL);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
    viewport();
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(cl, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D12GraphicsCommandList_IASetVertexBuffers(cl, 0, 1, &vbv);
    ID3D12GraphicsCommandList_DrawInstanced(cl, 3, 1, 0, 0);
    dump_tex("triangle", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12Resource_Release(vb);
    ID3D12PipelineState_Release(pso);
    ID3D12RootSignature_Release(rs);
}
static void t_texture(void) {
    D3D12_SHADER_RESOURCE_VIEW_DESC sd;
    memset(&sd, 0, sizeof sd);
    sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    sd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    sd.Texture2D.MipLevels = 1;
    ID3D12Device_CreateShaderResourceView(dev, gradient, &sd, cpu_at(7));
    D3D12_DESCRIPTOR_RANGE rg = { D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, 0 };
    D3D12_ROOT_PARAMETER p;
    memset(&p, 0, sizeof p);
    p.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    p.DescriptorTable.NumDescriptorRanges = 1;
    p.DescriptorTable.pDescriptorRanges = &rg;
    p.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_STATIC_SAMPLER_DESC ss;
    memset(&ss, 0, sizeof ss);
    ss.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    ss.AddressU = ss.AddressV = ss.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    ss.MaxLOD = 1000;
    ss.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_ROOT_SIGNATURE_DESC rd = { 1, &p, 1, &ss, 0 };
    ID3D12RootSignature* rs = root(&rd);
    ID3D12PipelineState* pso = graphics(rs, vs_quad_cso, vs_quad_cso_len, ps_tex_cso, ps_tex_cso_len, NULL, 0);
    ID3D12GraphicsCommandList_SetDescriptorHeaps(cl, 1, &srv_heap);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
    ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable(cl, 0, gpu_at(7));
    viewport();
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(cl, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D12GraphicsCommandList_DrawInstanced(cl, 3, 1, 0, 0);
    dump_tex("texture", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12PipelineState_Release(pso);
    ID3D12RootSignature_Release(rs);
}


static ID3D12RootSignature* root_k(UINT nk, D3D12_ROOT_SIGNATURE_FLAGS flags) {
    D3D12_ROOT_PARAMETER p;
    memset(&p, 0, sizeof p);
    p.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    p.Constants.Num32BitValues = nk;
    D3D12_ROOT_SIGNATURE_DESC rd = { nk ? 1 : 0, &p, 0, NULL, flags };
    return root(&rd);
}
static D3D12_GRAPHICS_PIPELINE_STATE_DESC gdesc(ID3D12RootSignature* rs, const void* vs, UINT vn, const void* ps, UINT pn) {
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d;
    memset(&d, 0, sizeof d);
    d.pRootSignature = rs;
    d.VS.pShaderBytecode = vs;
    d.VS.BytecodeLength = vn;
    d.PS.pShaderBytecode = ps;
    d.PS.BytecodeLength = pn;
    for (int i = 0; i < 8; i++) {
        d.BlendState.RenderTarget[i].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        d.BlendState.RenderTarget[i].SrcBlend = d.BlendState.RenderTarget[i].SrcBlendAlpha = D3D12_BLEND_ONE;
        d.BlendState.RenderTarget[i].DestBlend = d.BlendState.RenderTarget[i].DestBlendAlpha = D3D12_BLEND_ZERO;
        d.BlendState.RenderTarget[i].BlendOp = d.BlendState.RenderTarget[i].BlendOpAlpha = D3D12_BLEND_OP_ADD;
    }
    d.SampleMask = 0xffffffffu;
    d.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    d.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    d.RasterizerState.DepthClipEnable = TRUE;
    d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    d.NumRenderTargets = 1;
    d.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    d.SampleDesc.Count = 1;
    return d;
}
static ID3D12PipelineState* gpso(const D3D12_GRAPHICS_PIPELINE_STATE_DESC* d) {
    ID3D12PipelineState* p = NULL;
    if (FAILED(ID3D12Device_CreateGraphicsPipelineState(dev, d, &IID_ID3D12PipelineState, (void**)&p))) log_line("gpso failed");
    return p;
}
static ID3D12DescriptorHeap* dsv_heap;
static D3D12_CPU_DESCRIPTOR_HANDLE dsv_at(int i) { D3D12_CPU_DESCRIPTOR_HANDLE h = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(dsv_heap); h.ptr += (SIZE_T)i * ID3D12Device_GetDescriptorHandleIncrementSize(dev, D3D12_DESCRIPTOR_HEAP_TYPE_DSV); return h; }
static D3D12_CPU_DESCRIPTOR_HANDLE rtv_at(int i) { D3D12_CPU_DESCRIPTOR_HANDLE h = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(rtv_heap); h.ptr += (SIZE_T)i * ID3D12Device_GetDescriptorHandleIncrementSize(dev, D3D12_DESCRIPTOR_HEAP_TYPE_RTV); return h; }
static ID3D12Resource* depth_tex(DXGI_FORMAT f, UINT samples) {
    D3D12_HEAP_PROPERTIES hp = { D3D12_HEAP_TYPE_DEFAULT, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 1, 1 };
    D3D12_RESOURCE_DESC d = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, W, H, 1, 1, f, { samples, 0 }, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL };
    D3D12_CLEAR_VALUE cv;
    memset(&cv, 0, sizeof cv);
    cv.Format = f;
    cv.DepthStencil.Depth = 1;
    ID3D12Resource* r = NULL;
    if (FAILED(ID3D12Device_CreateCommittedResource(dev, &hp, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_DEPTH_WRITE, &cv, &IID_ID3D12Resource, (void**)&r))) log_line("depth failed");
    return r;
}
static void quad(float r, float g, float b, float a, float z) {
    float k[8] = { r, g, b, a, z, 0, 0, 0 };
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstants(cl, 0, 8, k, 0);
    ID3D12GraphicsCommandList_DrawInstanced(cl, 3, 1, 0, 0);
}
static void begin_draw(ID3D12RootSignature* rs, ID3D12PipelineState* ps, const D3D12_CPU_DESCRIPTOR_HANDLE* ds) {
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, ps);
    D3D12_VIEWPORT vp = { 0, 0, W, H, 0, 1 };
    D3D12_RECT sc = { 0, 0, W, H };
    ID3D12GraphicsCommandList_RSSetViewports(cl, 1, &vp);
    ID3D12GraphicsCommandList_RSSetScissorRects(cl, 1, &sc);
    ID3D12GraphicsCommandList_OMSetRenderTargets(cl, 1, &rtv, FALSE, ds);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(cl, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}
static void clear_black(void) { float c[4] = { 0, 0, 0, 1 }; ID3D12GraphicsCommandList_ClearRenderTargetView(cl, rtv, c, 0, NULL); }

static void t_depth(void) {
    D3D12_DESCRIPTOR_HEAP_DESC hd = { D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 4, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0 };
    ID3D12Device_CreateDescriptorHeap(dev, &hd, &IID_ID3D12DescriptorHeap, (void**)&dsv_heap);
    ID3D12Resource* ds = depth_tex(DXGI_FORMAT_D32_FLOAT, 1);
    D3D12_CPU_DESCRIPTOR_HANDLE dh = dsv_at(0);
    ID3D12Device_CreateDepthStencilView(dev, ds, NULL, dh);
    ID3D12RootSignature* rs = root_k(8, 0);
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_depth_cso, vs_depth_cso_len, ps_col_cso, ps_col_cso_len);
    d.DepthStencilState.DepthEnable = TRUE;
    d.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
    d.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
    d.DSVFormat = DXGI_FORMAT_D32_FLOAT;
    ID3D12PipelineState* less = gpso(&d);
    d.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_GREATER_EQUAL;
    d.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
    ID3D12PipelineState* ge = gpso(&d);
    clear_black();
    ID3D12GraphicsCommandList_ClearDepthStencilView(cl, dh, D3D12_CLEAR_FLAG_DEPTH, 0.6f, 0, 0, NULL);
    begin_draw(rs, less, &dh);
    D3D12_RECT left = { 0, 0, 32, 64 };
    ID3D12GraphicsCommandList_RSSetScissorRects(cl, 1, &left);
    quad(1, 0, 0, 1, 0.5f);
    D3D12_RECT all = { 0, 0, W, H };
    ID3D12GraphicsCommandList_RSSetScissorRects(cl, 1, &all);
    quad(0, 1, 0, 1, 0.55f);
    ID3D12GraphicsCommandList_SetPipelineState(cl, ge);
    quad(0, 0, 1, 1, 0.52f);
    dump_tex("depth_color", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    dump_tex("depth_values", ds, D3D12_RESOURCE_STATE_DEPTH_WRITE, 4);
    ID3D12PipelineState_Release(less);
    ID3D12PipelineState_Release(ge);
    ID3D12RootSignature_Release(rs);
    ID3D12Resource_Release(ds);
}
static void t_stencil(void) {
    ID3D12Resource* ds = depth_tex(DXGI_FORMAT_D24_UNORM_S8_UINT, 1);
    D3D12_CPU_DESCRIPTOR_HANDLE dh = dsv_at(1);
    ID3D12Device_CreateDepthStencilView(dev, ds, NULL, dh);
    ID3D12RootSignature* rs = root_k(8, 0);
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_depth_cso, vs_depth_cso_len, ps_col_cso, ps_col_cso_len);
    d.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
    d.DepthStencilState.StencilEnable = TRUE;
    d.DepthStencilState.StencilReadMask = 0xff;
    d.DepthStencilState.StencilWriteMask = 0xff;
    d.DepthStencilState.FrontFace.StencilFailOp = d.DepthStencilState.FrontFace.StencilDepthFailOp = D3D12_STENCIL_OP_KEEP;
    d.DepthStencilState.FrontFace.StencilPassOp = D3D12_STENCIL_OP_REPLACE;
    d.DepthStencilState.FrontFace.StencilFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    d.DepthStencilState.BackFace = d.DepthStencilState.FrontFace;
    ID3D12PipelineState* write = gpso(&d);
    d.DepthStencilState.FrontFace.StencilPassOp = D3D12_STENCIL_OP_INCR;
    d.DepthStencilState.FrontFace.StencilFunc = D3D12_COMPARISON_FUNC_EQUAL;
    d.DepthStencilState.BackFace = d.DepthStencilState.FrontFace;
    ID3D12PipelineState* test = gpso(&d);
    clear_black();
    ID3D12GraphicsCommandList_ClearDepthStencilView(cl, dh, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 3, 0, NULL);
    begin_draw(rs, write, &dh);
    D3D12_RECT top = { 0, 0, 64, 20 };
    ID3D12GraphicsCommandList_RSSetScissorRects(cl, 1, &top);
    ID3D12GraphicsCommandList_OMSetStencilRef(cl, 5);
    quad(0.2f, 0.2f, 0.2f, 1, 0.5f);
    D3D12_RECT all = { 0, 0, W, H };
    ID3D12GraphicsCommandList_RSSetScissorRects(cl, 1, &all);
    ID3D12GraphicsCommandList_SetPipelineState(cl, test);
    quad(1, 1, 0, 1, 0.5f);
    ID3D12GraphicsCommandList_OMSetStencilRef(cl, 3);
    quad(0, 1, 1, 1, 0.5f);
    ID3D12GraphicsCommandList_OMSetStencilRef(cl, 4);
    quad(1, 0, 1, 1, 0.5f);
    dump_tex("stencil", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12PipelineState_Release(write);
    ID3D12PipelineState_Release(test);
    ID3D12RootSignature_Release(rs);
    ID3D12Resource_Release(ds);
}
static void t_blend(void) {
    ID3D12RootSignature* rs = root_k(8, 0);
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_depth_cso, vs_depth_cso_len, ps_col_cso, ps_col_cso_len);
    d.BlendState.RenderTarget[0].BlendEnable = TRUE;
    d.BlendState.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
    d.BlendState.RenderTarget[0].DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
    ID3D12PipelineState* alpha = gpso(&d);
    d.BlendState.RenderTarget[0].SrcBlend = D3D12_BLEND_BLEND_FACTOR;
    d.BlendState.RenderTarget[0].DestBlend = D3D12_BLEND_ONE;
    d.BlendState.RenderTarget[0].BlendOp = D3D12_BLEND_OP_REV_SUBTRACT;
    d.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_RED | D3D12_COLOR_WRITE_ENABLE_GREEN;
    ID3D12PipelineState* fac = gpso(&d);
    float c[4] = { 0, 0, 1, 1 };
    ID3D12GraphicsCommandList_ClearRenderTargetView(cl, rtv, c, 0, NULL);
    begin_draw(rs, alpha, NULL);
    quad(1, 0, 0, 0.25f, 0.5f);
    D3D12_RECT half = { 0, 32, 64, 64 };
    ID3D12GraphicsCommandList_RSSetScissorRects(cl, 1, &half);
    ID3D12GraphicsCommandList_SetPipelineState(cl, fac);
    float bf[4] = { 0.5f, 0.25f, 1.0f, 1.0f };
    ID3D12GraphicsCommandList_OMSetBlendFactor(cl, bf);
    quad(0.4f, 0.4f, 0.4f, 1, 0.5f);
    dump_tex("blend", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12PipelineState_Release(alpha);
    ID3D12PipelineState_Release(fac);
    ID3D12RootSignature_Release(rs);
}
static void t_instanced(void) {
    ID3D12RootSignature* rs = root_k(0, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);
    D3D12_INPUT_ELEMENT_DESC il[3] = { { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
                                       { "OFFSET", 0, DXGI_FORMAT_R32G32_FLOAT, 1, 0, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
                                       { "COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 1, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 } };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_inst_cso, vs_inst_cso_len, ps_inst_cso, ps_inst_cso_len);
    d.InputLayout.pInputElementDescs = il;
    d.InputLayout.NumElements = 3;
    ID3D12PipelineState* ps = gpso(&d);
    float verts[16] = { 0, 0, 0, 0, -1, -1, -1, 1, 1, 1, 1, -1, 0.5f, 0.5f, 0.5f, -0.5f };
    struct { float x, y; unsigned col; } inst[5] = { { -0.6f, -0.6f, 0xff0000ffu }, { 0.6f, -0.6f, 0xff00ff00u }, { 0.0f, 0.6f, 0xffff0000u }, { -0.6f, 0.6f, 0xff00ffffu }, { 0.6f, 0.6f, 0xffffffffu } };
    unsigned short idx[9] = { 0, 1, 2, 0, 2, 3, 2, 4, 5 };
    ID3D12Resource* vb = upload(verts, sizeof verts);
    ID3D12Resource* ib_ = upload(inst, sizeof inst);
    ID3D12Resource* ix = upload(idx, sizeof idx);
    D3D12_VERTEX_BUFFER_VIEW v[2] = { { ID3D12Resource_GetGPUVirtualAddress(vb), sizeof verts, 8 }, { ID3D12Resource_GetGPUVirtualAddress(ib_), sizeof inst, 12 } };
    D3D12_INDEX_BUFFER_VIEW iv = { ID3D12Resource_GetGPUVirtualAddress(ix), sizeof idx, DXGI_FORMAT_R16_UINT };
    clear_black();
    begin_draw(rs, ps, NULL);
    ID3D12GraphicsCommandList_IASetVertexBuffers(cl, 0, 2, v);
    ID3D12GraphicsCommandList_IASetIndexBuffer(cl, &iv);
    ID3D12GraphicsCommandList_DrawIndexedInstanced(cl, 6, 3, 0, 1, 0);
    ID3D12GraphicsCommandList_DrawIndexedInstanced(cl, 3, 2, 6, 0, 3);
    dump_tex("instanced", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12Resource_Release(vb);
    ID3D12Resource_Release(ib_);
    ID3D12Resource_Release(ix);
    ID3D12PipelineState_Release(ps);
    ID3D12RootSignature_Release(rs);
}
static void t_msaa(void) {
    D3D12_HEAP_PROPERTIES hp = { D3D12_HEAP_TYPE_DEFAULT, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 1, 1 };
    D3D12_RESOURCE_DESC rd = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, W, H, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 4, 0 }, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET };
    ID3D12Resource* ms = NULL;
    ID3D12Device_CreateCommittedResource(dev, &hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_RENDER_TARGET, NULL, &IID_ID3D12Resource, (void**)&ms);
    D3D12_CPU_DESCRIPTOR_HANDLE mh = rtv_at(1);
    ID3D12Device_CreateRenderTargetView(dev, ms, NULL, mh);
    ID3D12RootSignature* rs = root_k(0, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);
    D3D12_INPUT_ELEMENT_DESC il[2] = { { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
                                       { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 } };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_tri_cso, vs_tri_cso_len, ps_tri_cso, ps_tri_cso_len);
    d.InputLayout.pInputElementDescs = il;
    d.InputLayout.NumElements = 2;
    d.SampleDesc.Count = 4;
    ID3D12PipelineState* ps = gpso(&d);
    float v[18] = { -0.9f, -0.7f, 1, 1, 1, 1, -0.2f, 0.9f, 1, 1, 1, 1, 0.9f, -0.9f, 1, 1, 1, 1 };
    ID3D12Resource* vb = upload(v, sizeof v);
    D3D12_VERTEX_BUFFER_VIEW vbv = { ID3D12Resource_GetGPUVirtualAddress(vb), sizeof v, 24 };
    float black[4] = { 0, 0, 0, 1 };
    ID3D12GraphicsCommandList_ClearRenderTargetView(cl, mh, black, 0, NULL);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, ps);
    D3D12_VIEWPORT vp = { 0, 0, W, H, 0, 1 };
    D3D12_RECT sc = { 0, 0, W, H };
    ID3D12GraphicsCommandList_RSSetViewports(cl, 1, &vp);
    ID3D12GraphicsCommandList_RSSetScissorRects(cl, 1, &sc);
    ID3D12GraphicsCommandList_OMSetRenderTargets(cl, 1, &mh, FALSE, NULL);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(cl, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D12GraphicsCommandList_IASetVertexBuffers(cl, 0, 1, &vbv);
    ID3D12GraphicsCommandList_DrawInstanced(cl, 3, 1, 0, 0);
    barrier(ms, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_RESOLVE_SOURCE);
    barrier(rt, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_RESOLVE_DEST);
    ID3D12GraphicsCommandList_ResolveSubresource(cl, rt, 0, ms, 0, DXGI_FORMAT_R8G8B8A8_UNORM);
    barrier(rt, D3D12_RESOURCE_STATE_RESOLVE_DEST, D3D12_RESOURCE_STATE_RENDER_TARGET);
    dump_tex("msaa_resolve", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12Resource_Release(vb);
    ID3D12Resource_Release(ms);
    ID3D12PipelineState_Release(ps);
    ID3D12RootSignature_Release(rs);
}
static ID3D12Resource* checker;
static void make_checker(void) {
    static unsigned int px[4 * 4];
    for (int i = 0; i < 16; i++) px[i] = ((i ^ (i >> 2)) & 1) ? 0xff2080f0u : 0xff101010u;
    static unsigned char padded[256 * 4];
    for (int y = 0; y < 4; y++) memcpy(padded + y * 256, px + y * 4, 16);
    ID3D12Resource* up = upload(padded, sizeof padded);
    checker = texture(DXGI_FORMAT_R8G8B8A8_UNORM, 4, 4, 0, D3D12_RESOURCE_STATE_COPY_DEST);
    D3D12_TEXTURE_COPY_LOCATION dst = { checker, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX };
    dst.SubresourceIndex = 0;
    D3D12_TEXTURE_COPY_LOCATION src = { up, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT };
    memset(&src.PlacedFootprint, 0, sizeof src.PlacedFootprint);
    src.PlacedFootprint.Footprint.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    src.PlacedFootprint.Footprint.Width = 4;
    src.PlacedFootprint.Footprint.Height = 4;
    src.PlacedFootprint.Footprint.Depth = 1;
    src.PlacedFootprint.Footprint.RowPitch = 256;
    ID3D12GraphicsCommandList_CopyTextureRegion(cl, &dst, 0, 0, 0, &src, NULL);
    barrier(checker, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    run();
    ID3D12Resource_Release(up);
}
static void t_array(void) {
    make_checker();
    D3D12_DESCRIPTOR_HEAP_DESC sh = { D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, 4, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0 };
    ID3D12DescriptorHeap* samp_heap = NULL;
    ID3D12Device_CreateDescriptorHeap(dev, &sh, &IID_ID3D12DescriptorHeap, (void**)&samp_heap);
    UINT sinc = ID3D12Device_GetDescriptorHandleIncrementSize(dev, D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
    D3D12_CPU_DESCRIPTOR_HANDLE s0 = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(samp_heap);
    D3D12_SAMPLER_DESC sd;
    memset(&sd, 0, sizeof sd);
    sd.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    sd.MaxLOD = 1000;
    s0.ptr += sinc;
    ID3D12Device_CreateSampler(dev, &sd, s0);
    sd.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D12_TEXTURE_ADDRESS_MODE_MIRROR;
    s0.ptr += sinc;
    ID3D12Device_CreateSampler(dev, &sd, s0);
    D3D12_SHADER_RESOURCE_VIEW_DESC sv;
    memset(&sv, 0, sizeof sv);
    sv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    sv.Texture2D.MipLevels = 1;
    ID3D12Device_CreateShaderResourceView(dev, checker, &sv, cpu_at(9));
    sv.Shader4ComponentMapping = D3D12_ENCODE_SHADER_4_COMPONENT_MAPPING(2, 1, 0, 3);
    ID3D12Device_CreateShaderResourceView(dev, gradient, &sv, cpu_at(10));
    D3D12_DESCRIPTOR_RANGE r1 = { D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 2, 0, 1, 0 };
    D3D12_DESCRIPTOR_RANGE r2 = { D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 2, 0, 1, 0 };
    D3D12_ROOT_PARAMETER p[2];
    memset(p, 0, sizeof p);
    p[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    p[0].DescriptorTable.NumDescriptorRanges = 1;
    p[0].DescriptorTable.pDescriptorRanges = &r1;
    p[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    p[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    p[1].DescriptorTable.NumDescriptorRanges = 1;
    p[1].DescriptorTable.pDescriptorRanges = &r2;
    p[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_ROOT_SIGNATURE_DESC rd = { 2, p, 0, NULL, 0 };
    ID3D12RootSignature* rs = root(&rd);
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_quad_cso, vs_quad_cso_len, ps_array_cso, ps_array_cso_len);
    ID3D12PipelineState* ps = gpso(&d);
    ID3D12DescriptorHeap* heaps[2] = { srv_heap, samp_heap };
    ID3D12GraphicsCommandList_SetDescriptorHeaps(cl, 2, heaps);
    begin_draw(rs, ps, NULL);
    ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable(cl, 0, gpu_at(9));
    D3D12_GPU_DESCRIPTOR_HANDLE g = ID3D12DescriptorHeap_GetGPUDescriptorHandleForHeapStart(samp_heap);
    g.ptr += sinc;
    ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable(cl, 1, g);
    ID3D12GraphicsCommandList_DrawInstanced(cl, 3, 1, 0, 0);
    dump_tex("array", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12PipelineState_Release(ps);
    ID3D12RootSignature_Release(rs);
    ID3D12DescriptorHeap_Release(samp_heap);
}
static ID3D12DescriptorHeap* cpu_heap;
static D3D12_CPU_DESCRIPTOR_HANDLE cpuh_at(int i) { D3D12_CPU_DESCRIPTOR_HANDLE h = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(cpu_heap); h.ptr += (SIZE_T)i * srv_inc; return h; }
static ID3D12RootSignature* table_rs(D3D12_DESCRIPTOR_RANGE_TYPE t0, D3D12_DESCRIPTOR_RANGE_TYPE t1, int n) {
    D3D12_DESCRIPTOR_RANGE rg[2] = { { t0, 1, 0, 0, 0 }, { t1, 1, 0, 0, 1 } };
    D3D12_ROOT_PARAMETER p;
    memset(&p, 0, sizeof p);
    p.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    p.DescriptorTable.NumDescriptorRanges = n;
    p.DescriptorTable.pDescriptorRanges = rg;
    D3D12_ROOT_SIGNATURE_DESC rd = { 1, &p, 0, NULL, 0 };
    return root(&rd);
}
static void t_atomic(void) {
    D3D12_DESCRIPTOR_HEAP_DESC hd = { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 16, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0 };
    ID3D12Device_CreateDescriptorHeap(dev, &hd, &IID_ID3D12DescriptorHeap, (void**)&cpu_heap);
    ID3D12Resource* buf = buffer(D3D12_HEAP_TYPE_DEFAULT, 64, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    D3D12_UNORDERED_ACCESS_VIEW_DESC ud;
    memset(&ud, 0, sizeof ud);
    ud.Format = DXGI_FORMAT_UNKNOWN;
    ud.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    ud.Buffer.NumElements = 16;
    ud.Buffer.StructureByteStride = 4;
    ID3D12Device_CreateUnorderedAccessView(dev, buf, NULL, &ud, cpu_at(11));
    ID3D12Device_CreateUnorderedAccessView(dev, buf, NULL, &ud, cpuh_at(0));
    ID3D12DescriptorHeap_Release(cpu_heap);
    ID3D12Device_CreateDescriptorHeap(dev, &hd, &IID_ID3D12DescriptorHeap, (void**)&cpu_heap);
    D3D12_UNORDERED_ACCESS_VIEW_DESC rv;
    memset(&rv, 0, sizeof rv);
    rv.Format = DXGI_FORMAT_R32_UINT;
    rv.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    rv.Buffer.NumElements = 16;
    ID3D12Device_CreateUnorderedAccessView(dev, buf, NULL, &rv, cpuh_at(0));
    ID3D12Device_CreateUnorderedAccessView(dev, buf, NULL, &rv, cpu_at(12));
    UINT v[4] = { 7, 7, 7, 7 };
    ID3D12GraphicsCommandList_SetDescriptorHeaps(cl, 1, &srv_heap);
    ID3D12GraphicsCommandList_ClearUnorderedAccessViewUint(cl, gpu_at(12), cpuh_at(0), buf, v, 0, NULL);
    uav_barrier(buf);
    ID3D12RootSignature* rs = table_rs(D3D12_DESCRIPTOR_RANGE_TYPE_UAV, D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1);
    ID3D12PipelineState* pso = compute(rs, cs_atomic_cso, cs_atomic_cso_len);
    ID3D12GraphicsCommandList_SetComputeRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
    ID3D12GraphicsCommandList_SetComputeRootDescriptorTable(cl, 0, gpu_at(11));
    ID3D12GraphicsCommandList_Dispatch(cl, 2, 1, 1);
    uav_barrier(buf);
    dump_buf("atomic", buf, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, 64);
    ID3D12PipelineState_Release(pso);
    ID3D12RootSignature_Release(rs);
    ID3D12Resource_Release(buf);
}
static void t_typed(void) {
    float in[32];
    for (int i = 0; i < 32; i++) in[i] = (float)i * 0.125f;
    ID3D12Resource* up = upload(in, sizeof in);
    ID3D12Resource* inb = buffer(D3D12_HEAP_TYPE_DEFAULT, sizeof in, 0, D3D12_RESOURCE_STATE_COPY_DEST);
    ID3D12GraphicsCommandList_CopyBufferRegion(cl, inb, 0, up, 0, sizeof in);
    barrier(inb, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    ID3D12Resource* out = buffer(D3D12_HEAP_TYPE_DEFAULT, 64, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    D3D12_SHADER_RESOURCE_VIEW_DESC sd;
    memset(&sd, 0, sizeof sd);
    sd.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
    sd.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
    sd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    sd.Buffer.NumElements = 8;
    ID3D12Device_CreateShaderResourceView(dev, inb, &sd, cpu_at(13));
    D3D12_UNORDERED_ACCESS_VIEW_DESC ud;
    memset(&ud, 0, sizeof ud);
    ud.Format = DXGI_FORMAT_R32_UINT;
    ud.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    ud.Buffer.FirstElement = 4;
    ud.Buffer.NumElements = 8;
    ID3D12Device_CreateUnorderedAccessView(dev, out, NULL, &ud, cpu_at(14));
    ID3D12RootSignature* rs = table_rs(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 2);
    ID3D12PipelineState* pso = compute(rs, cs_typed_cso, cs_typed_cso_len);
    ID3D12GraphicsCommandList_SetDescriptorHeaps(cl, 1, &srv_heap);
    ID3D12GraphicsCommandList_SetComputeRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
    ID3D12GraphicsCommandList_SetComputeRootDescriptorTable(cl, 0, gpu_at(13));
    ID3D12GraphicsCommandList_Dispatch(cl, 1, 1, 1);
    uav_barrier(out);
    dump_buf("typed", out, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, 64);
    ID3D12Resource_Release(up);
    ID3D12Resource_Release(inb);
    ID3D12Resource_Release(out);
    ID3D12PipelineState_Release(pso);
    ID3D12RootSignature_Release(rs);
}
static void t_shared(void) {
    D3D12_ROOT_PARAMETER p[2];
    memset(p, 0, sizeof p);
    p[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    p[0].Constants.Num32BitValues = 2;
    p[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    D3D12_ROOT_SIGNATURE_DESC rd = { 2, p, 0, NULL, 0 };
    ID3D12RootSignature* rs = root(&rd);
    ID3D12PipelineState* pso = compute(rs, cs_shared_cso, cs_shared_cso_len);
    ID3D12PipelineState* pr = compute(rs, cs_root_cso, cs_root_cso_len);
    ID3D12Resource* out = buffer(D3D12_HEAP_TYPE_DEFAULT, 1024, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    ID3D12GraphicsCommandList_SetComputeRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
    ID3D12GraphicsCommandList_SetComputeRootUnorderedAccessView(cl, 1, ID3D12Resource_GetGPUVirtualAddress(out));
    ID3D12GraphicsCommandList_Dispatch(cl, 2, 1, 1);
    uav_barrier(out);
    dump_buf("shared", out, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, 512);
    D3D12_INDIRECT_ARGUMENT_DESC a = { D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH };
    D3D12_COMMAND_SIGNATURE_DESC sdsc = { 12, 1, &a, 0 };
    ID3D12CommandSignature* sig = NULL;
    HRESULT shr = ID3D12Device_CreateCommandSignature(dev, &sdsc, NULL, &IID_ID3D12CommandSignature, (void**)&sig);
    if (FAILED(shr)) { char m[64]; wsprintfA(m, "dispatch sig hr %x", (UINT)shr); log_line(m); return; }
    UINT args[6] = { 1, 1, 1, 3, 1, 1 };
    ID3D12Resource* ab = upload(args, sizeof args);
    ID3D12GraphicsCommandList_SetComputeRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pr);
    ID3D12GraphicsCommandList_SetComputeRoot32BitConstant(cl, 0, 2, 0);
    ID3D12GraphicsCommandList_SetComputeRoot32BitConstant(cl, 0, 9, 1);
    ID3D12GraphicsCommandList_SetComputeRootUnorderedAccessView(cl, 1, ID3D12Resource_GetGPUVirtualAddress(out) + 512);
    ID3D12GraphicsCommandList_ExecuteIndirect(cl, sig, 1, ab, 12, NULL, 0);
    uav_barrier(out);
    dump_buf("indirect_dispatch", out, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, 1024);
    ID3D12Resource_Release(ab);
    ID3D12CommandSignature_Release(sig);
    ID3D12Resource_Release(out);
    ID3D12PipelineState_Release(pso);
    ID3D12PipelineState_Release(pr);
    ID3D12RootSignature_Release(rs);
}
static void t_indirect_draw(void) {
    D3D12_ROOT_SIGNATURE_DESC rd = { 0, NULL, 0, NULL, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT };
    ID3D12RootSignature* rs = root(&rd);
    D3D12_INPUT_ELEMENT_DESC il[2] = { { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
                                       { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 } };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_tri_cso, vs_tri_cso_len, ps_tri_cso, ps_tri_cso_len);
    d.InputLayout.pInputElementDescs = il;
    d.InputLayout.NumElements = 2;
    ID3D12PipelineState* ps = gpso(&d);
    float v[36] = { -1, -1, 1, 0, 0, 1, -1, 0, 1, 0, 0, 1, 0, -1, 1, 0, 0, 1,
                    0, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 1, 0, 0, 1, 0, 1 };
    ID3D12Resource* vb = upload(v, sizeof v);
    D3D12_VERTEX_BUFFER_VIEW vbv = { ID3D12Resource_GetGPUVirtualAddress(vb), sizeof v, 24 };
    D3D12_INDIRECT_ARGUMENT_DESC a = { D3D12_INDIRECT_ARGUMENT_TYPE_DRAW };
    D3D12_COMMAND_SIGNATURE_DESC sdsc = { 16, 1, &a, 0 };
    ID3D12CommandSignature* sig = NULL;
    ID3D12Device_CreateCommandSignature(dev, &sdsc, NULL, &IID_ID3D12CommandSignature, (void**)&sig);
    UINT args[9] = { 1, 3, 1, 0, 0, 3, 1, 3, 0 };
    ID3D12Resource* ab = upload(args, sizeof args);
    clear_black();
    begin_draw(rs, ps, NULL);
    ID3D12GraphicsCommandList_IASetVertexBuffers(cl, 0, 1, &vbv);
    ID3D12GraphicsCommandList_ExecuteIndirect(cl, sig, 2, ab, 4, ab, 0);
    dump_tex("indirect_count", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    clear_black();
    begin_draw(rs, ps, NULL);
    ID3D12GraphicsCommandList_IASetVertexBuffers(cl, 0, 1, &vbv);
    ID3D12GraphicsCommandList_ExecuteIndirect(cl, sig, 2, ab, 4, NULL, 0);
    dump_tex("indirect_draw", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12Resource_Release(ab);
    ID3D12Resource_Release(vb);
    ID3D12CommandSignature_Release(sig);
    ID3D12PipelineState_Release(ps);
    ID3D12RootSignature_Release(rs);
}
static ID3D12Resource* gpu_copy(const void* data, UINT size) {
    ID3D12Resource* up = upload(data, size);
    ID3D12Resource* b = buffer(D3D12_HEAP_TYPE_DEFAULT, size, 0, D3D12_RESOURCE_STATE_COPY_DEST);
    ID3D12GraphicsCommandList_CopyBufferRegion(cl, b, 0, up, 0, size);
    barrier(b, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT);
    run();
    ID3D12Resource_Release(up);
    return b;
}
static ID3D12CommandSignature* csig(ID3D12RootSignature* rs, UINT stride, UINT n, const D3D12_INDIRECT_ARGUMENT_DESC* a) {
    D3D12_COMMAND_SIGNATURE_DESC d = { stride, n, a, 0 };
    ID3D12CommandSignature* s = NULL;
    if (FAILED(ID3D12Device_CreateCommandSignature(dev, &d, rs, &IID_ID3D12CommandSignature, (void**)&s))) log_line("signature failed");
    return s;
}
static void t_indirect_multi(void) {
    D3D12_ROOT_PARAMETER p[2];
    memset(p, 0, sizeof p);
    p[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    p[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    p[1].Constants.Num32BitValues = 2;
    D3D12_ROOT_SIGNATURE_DESC rd = { 2, p, 0, NULL, 0 };
    ID3D12RootSignature* rs = root(&rd);
    ID3D12PipelineState* pso = compute(rs, cs_root_cso, cs_root_cso_len);
    ID3D12Resource* out = buffer(D3D12_HEAP_TYPE_DEFAULT, 1024, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    D3D12_INDIRECT_ARGUMENT_DESC a[3];
    memset(a, 0, sizeof a);
    a[0].Type = D3D12_INDIRECT_ARGUMENT_TYPE_UNORDERED_ACCESS_VIEW;
    a[0].UnorderedAccessView.RootParameterIndex = 0;
    a[1].Type = D3D12_INDIRECT_ARGUMENT_TYPE_CONSTANT;
    a[1].Constant.RootParameterIndex = 1;
    a[1].Constant.DestOffsetIn32BitValues = 1;
    a[1].Constant.Num32BitValuesToSet = 1;
    a[2].Type = D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH;
    ID3D12CommandSignature* sig = csig(rs, 24, 3, a);
    UINT64 va = ID3D12Resource_GetGPUVirtualAddress(out);
    UINT args[18];
    memset(args, 0, sizeof args);
    for (int i = 0; i < 3; i++) {
        UINT64 v = va + (UINT64)i * 256;
        memcpy(args + i * 6, &v, 8);
        args[i * 6 + 2] = 100 + 1000 * (UINT)i;
        args[i * 6 + 3] = 1;
        args[i * 6 + 4] = 1;
        args[i * 6 + 5] = 1;
    }
    args[6 + 3] = 2;
    ID3D12Resource* ab = gpu_copy(args, sizeof args);
    UINT cnt = 2;
    ID3D12Resource* cb = gpu_copy(&cnt, 4);
    ID3D12GraphicsCommandList_SetComputeRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
    ID3D12GraphicsCommandList_SetComputeRoot32BitConstant(cl, 1, 3, 0);
    ID3D12GraphicsCommandList_ExecuteIndirect(cl, sig, 3, ab, 0, cb, 0);
    uav_barrier(out);
    dump_buf("indirect_root_cs", out, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, 1024);
    ID3D12CommandSignature_Release(sig);
    ID3D12Resource_Release(ab);
    ID3D12Resource_Release(cb);
    ID3D12Resource_Release(out);
    ID3D12PipelineState_Release(pso);
    ID3D12RootSignature_Release(rs);

    rs = root_k(6, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);
    D3D12_INPUT_ELEMENT_DESC il = { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_ik_cso, vs_ik_cso_len, ps_col_cso, ps_col_cso_len);
    d.InputLayout.pInputElementDescs = &il;
    d.InputLayout.NumElements = 1;
    ID3D12PipelineState* gp = gpso(&d);
    float t0[6] = { -1, -1, -1, 0, 0, -1 };
    float t1[6] = { 0, 0, 1, 0, 1, 1 };
    float t2[8] = { -1, 0, 0, 0, -1, 1, 0, 1 };
    USHORT ix[6] = { 0, 1, 2, 2, 1, 3 };
    ID3D12Resource* v0 = upload(t0, sizeof t0);
    ID3D12Resource* v1 = upload(t1, sizeof t1);
    ID3D12Resource* v2 = upload(t2, sizeof t2);
    ID3D12Resource* ib = upload(ix, sizeof ix);
    D3D12_INDIRECT_ARGUMENT_DESC g[3];
    memset(g, 0, sizeof g);
    g[0].Type = D3D12_INDIRECT_ARGUMENT_TYPE_CONSTANT;
    g[0].Constant.Num32BitValuesToSet = 6;
    g[1].Type = D3D12_INDIRECT_ARGUMENT_TYPE_VERTEX_BUFFER_VIEW;
    g[1].VertexBuffer.Slot = 0;
    g[2].Type = D3D12_INDIRECT_ARGUMENT_TYPE_DRAW;
    ID3D12CommandSignature* gs = csig(rs, 56, 3, g);
    UINT ga[28];
    memset(ga, 0, sizeof ga);
    float c0[6] = { 1, 0, 0, 1, 0, 0 }, c1[6] = { 0, 1, 0, 1, 0, -0.25f };
    memcpy(ga, c0, 24);
    memcpy(ga + 14, c1, 24);
    D3D12_VERTEX_BUFFER_VIEW vb0 = { ID3D12Resource_GetGPUVirtualAddress(v0), sizeof t0, 8 };
    D3D12_VERTEX_BUFFER_VIEW vb1 = { ID3D12Resource_GetGPUVirtualAddress(v1), sizeof t1, 8 };
    memcpy(ga + 6, &vb0, 16);
    memcpy(ga + 20, &vb1, 16);
    ga[10] = 3; ga[11] = 1;
    ga[24] = 3; ga[25] = 1;
    ID3D12Resource* gab = gpu_copy(ga, sizeof ga);
    D3D12_INDIRECT_ARGUMENT_DESC h[3];
    memset(h, 0, sizeof h);
    h[0].Type = D3D12_INDIRECT_ARGUMENT_TYPE_CONSTANT;
    h[0].Constant.DestOffsetIn32BitValues = 4;
    h[0].Constant.Num32BitValuesToSet = 2;
    h[1].Type = D3D12_INDIRECT_ARGUMENT_TYPE_INDEX_BUFFER_VIEW;
    h[2].Type = D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED;
    ID3D12CommandSignature* hs = csig(rs, 48, 3, h);
    UINT ha[12];
    memset(ha, 0, sizeof ha);
    float ho[2] = { 0.5f, 0.25f };
    memcpy(ha, ho, 8);
    D3D12_INDEX_BUFFER_VIEW ibv = { ID3D12Resource_GetGPUVirtualAddress(ib), sizeof ix, DXGI_FORMAT_R16_UINT };
    memcpy(ha + 2, &ibv, 16);
    ha[6] = 6; ha[7] = 1;
    ID3D12Resource* hab = gpu_copy(ha, sizeof ha);
    D3D12_VERTEX_BUFFER_VIEW vb2 = { ID3D12Resource_GetGPUVirtualAddress(v2), sizeof t2, 8 };
    clear_black();
    begin_draw(rs, gp, NULL);
    ID3D12GraphicsCommandList_ExecuteIndirect(cl, gs, 2, gab, 0, NULL, 0);
    float k[6] = { 0, 0, 1, 1, 0, 0 };
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstants(cl, 0, 6, k, 0);
    ID3D12GraphicsCommandList_IASetVertexBuffers(cl, 0, 1, &vb2);
    ID3D12GraphicsCommandList_ExecuteIndirect(cl, hs, 1, hab, 0, NULL, 0);
    dump_tex("indirect_state", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12CommandSignature_Release(gs);
    ID3D12CommandSignature_Release(hs);
    ID3D12Resource_Release(gab);
    ID3D12Resource_Release(hab);
    ID3D12Resource_Release(v0);
    ID3D12Resource_Release(v1);
    ID3D12Resource_Release(v2);
    ID3D12Resource_Release(ib);
    ID3D12PipelineState_Release(gp);
    ID3D12RootSignature_Release(rs);
}
static void t_queries(void) {
    D3D12_QUERY_HEAP_DESC qd = { D3D12_QUERY_HEAP_TYPE_OCCLUSION, 4, 0 };
    ID3D12QueryHeap* oq = NULL;
    ID3D12Device_CreateQueryHeap(dev, &qd, &IID_ID3D12QueryHeap, (void**)&oq);
    D3D12_QUERY_HEAP_DESC td = { D3D12_QUERY_HEAP_TYPE_TIMESTAMP, 2, 0 };
    ID3D12QueryHeap* tq = NULL;
    ID3D12Device_CreateQueryHeap(dev, &td, &IID_ID3D12QueryHeap, (void**)&tq);
    ID3D12RootSignature* rs = root_k(8, 0);
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_depth_cso, vs_depth_cso_len, ps_col_cso, ps_col_cso_len);
    ID3D12PipelineState* ps = gpso(&d);
    ID3D12Resource* res = buffer(D3D12_HEAP_TYPE_DEFAULT, 64, 0, D3D12_RESOURCE_STATE_COPY_DEST);
    ID3D12GraphicsCommandList_EndQuery(cl, tq, D3D12_QUERY_TYPE_TIMESTAMP, 0);
    clear_black();
    begin_draw(rs, ps, NULL);
    ID3D12GraphicsCommandList_BeginQuery(cl, oq, D3D12_QUERY_TYPE_OCCLUSION, 0);
    D3D12_RECT part = { 8, 8, 24, 40 };
    ID3D12GraphicsCommandList_RSSetScissorRects(cl, 1, &part);
    quad(1, 1, 1, 1, 0.5f);
    ID3D12GraphicsCommandList_EndQuery(cl, oq, D3D12_QUERY_TYPE_OCCLUSION, 0);
    ID3D12GraphicsCommandList_BeginQuery(cl, oq, D3D12_QUERY_TYPE_BINARY_OCCLUSION, 1);
    quad(1, 1, 1, 1, 0.5f);
    ID3D12GraphicsCommandList_EndQuery(cl, oq, D3D12_QUERY_TYPE_BINARY_OCCLUSION, 1);
    D3D12_RECT none = { 8, 8, 8, 8 };
    ID3D12GraphicsCommandList_RSSetScissorRects(cl, 1, &none);
    ID3D12GraphicsCommandList_BeginQuery(cl, oq, D3D12_QUERY_TYPE_BINARY_OCCLUSION, 2);
    quad(1, 1, 1, 1, 0.5f);
    ID3D12GraphicsCommandList_EndQuery(cl, oq, D3D12_QUERY_TYPE_BINARY_OCCLUSION, 2);
    ID3D12GraphicsCommandList_EndQuery(cl, tq, D3D12_QUERY_TYPE_TIMESTAMP, 1);
    ID3D12GraphicsCommandList_ResolveQueryData(cl, oq, D3D12_QUERY_TYPE_OCCLUSION, 0, 1, res, 0);
    ID3D12GraphicsCommandList_ResolveQueryData(cl, oq, D3D12_QUERY_TYPE_BINARY_OCCLUSION, 1, 2, res, 8);
    ID3D12GraphicsCommandList_ResolveQueryData(cl, tq, D3D12_QUERY_TYPE_TIMESTAMP, 0, 2, res, 32);
    ID3D12Resource* rb = buffer(D3D12_HEAP_TYPE_READBACK, 64, 0, D3D12_RESOURCE_STATE_COPY_DEST);
    barrier(res, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);
    ID3D12GraphicsCommandList_CopyBufferRegion(cl, rb, 0, res, 0, 64);
    run();
    UINT64* q = NULL;
    ID3D12Resource_Map(rb, 0, NULL, (void**)&q);
    info_n = 0;
    I("occlusion %u binary %u %u timestamps ordered %d", (UINT)q[0], (UINT)q[1], (UINT)q[2], q[5] >= q[4] && q[4] != 0);
    ID3D12Resource_Unmap(rb, 0, NULL);
    save("queries", info, (DWORD)info_n);
    ID3D12Resource_Release(rb);
    ID3D12Resource_Release(res);
    ID3D12PipelineState_Release(ps);
    ID3D12RootSignature_Release(rs);
    ID3D12QueryHeap_Release(oq);
    ID3D12QueryHeap_Release(tq);
}
static void t_bundle(void) {
    ID3D12RootSignature* rs = root_k(8, 0);
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_depth_cso, vs_depth_cso_len, ps_col_cso, ps_col_cso_len);
    ID3D12PipelineState* ps = gpso(&d);
    ID3D12CommandAllocator* ba = NULL;
    ID3D12Device_CreateCommandAllocator(dev, D3D12_COMMAND_LIST_TYPE_BUNDLE, &IID_ID3D12CommandAllocator, (void**)&ba);
    ID3D12GraphicsCommandList* b = NULL;
    ID3D12Device_CreateCommandList(dev, 0, D3D12_COMMAND_LIST_TYPE_BUNDLE, ba, ps, &IID_ID3D12GraphicsCommandList, (void**)&b);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(b, rs);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(b, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    float k[8] = { 0.25f, 0.5f, 0.75f, 1, 0.5f, 0, 0, 0 };
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstants(b, 0, 8, k, 0);
    ID3D12GraphicsCommandList_DrawInstanced(b, 3, 1, 0, 0);
    ID3D12GraphicsCommandList_Close(b);
    clear_black();
    D3D12_VIEWPORT vp = { 16, 16, 32, 32, 0, 1 };
    D3D12_RECT sc = { 0, 0, W, H };
    ID3D12GraphicsCommandList_RSSetViewports(cl, 1, &vp);
    ID3D12GraphicsCommandList_RSSetScissorRects(cl, 1, &sc);
    ID3D12GraphicsCommandList_OMSetRenderTargets(cl, 1, &rtv, FALSE, NULL);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(cl, rs);
    ID3D12GraphicsCommandList_ExecuteBundle(cl, b);
    dump_tex("bundle", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12GraphicsCommandList_Release(b);
    ID3D12CommandAllocator_Release(ba);
    ID3D12PipelineState_Release(ps);
    ID3D12RootSignature_Release(rs);
}
static void t_renderpass(void) {
    ID3D12GraphicsCommandList4* l4 = NULL;
    if (FAILED(ID3D12GraphicsCommandList_QueryInterface(cl, &IID_ID3D12GraphicsCommandList4, (void**)&l4))) { log_line("no list4"); return; }
    ID3D12RootSignature* rs = root_k(8, 0);
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_depth_cso, vs_depth_cso_len, ps_col_cso, ps_col_cso_len);
    ID3D12PipelineState* ps = gpso(&d);
    D3D12_RENDER_PASS_RENDER_TARGET_DESC r;
    memset(&r, 0, sizeof r);
    r.cpuDescriptor = rtv;
    r.BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR;
    r.BeginningAccess.Clear.ClearValue.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    r.BeginningAccess.Clear.ClearValue.Color[0] = 0.1f;
    r.BeginningAccess.Clear.ClearValue.Color[1] = 0.9f;
    r.BeginningAccess.Clear.ClearValue.Color[2] = 0.3f;
    r.BeginningAccess.Clear.ClearValue.Color[3] = 1.0f;
    r.EndingAccess.Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
    ID3D12GraphicsCommandList4_BeginRenderPass(l4, 1, &r, NULL, D3D12_RENDER_PASS_FLAG_NONE);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, ps);
    D3D12_VIEWPORT vp = { 0, 0, W, H, 0, 1 };
    D3D12_RECT sc = { 40, 0, 64, 64 };
    ID3D12GraphicsCommandList_RSSetViewports(cl, 1, &vp);
    ID3D12GraphicsCommandList_RSSetScissorRects(cl, 1, &sc);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(cl, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    quad(0.9f, 0.1f, 0.1f, 1, 0.5f);
    ID3D12GraphicsCommandList4_EndRenderPass(l4);
    ID3D12GraphicsCommandList4_Release(l4);
    dump_tex("renderpass", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12PipelineState_Release(ps);
    ID3D12RootSignature_Release(rs);
}
typedef struct { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t; ID3D12RootSignature* v; } so_rs;
typedef struct { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t; D3D12_SHADER_BYTECODE v; } so_sh;
typedef struct { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t; struct D3D12_RT_FORMAT_ARRAY v; } so_rt;
typedef struct { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t; D3D12_PRIMITIVE_TOPOLOGY_TYPE v; } so_tp;
typedef struct { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t; D3D12_RASTERIZER_DESC v; } so_ra;
typedef struct { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t; D3D12_DEPTH_STENCIL_DESC1 v; } so_ds;
static void t_stream(void) {
    ID3D12Device2* d2 = NULL;
    if (FAILED(ID3D12Device_QueryInterface(dev, &IID_ID3D12Device2, (void**)&d2))) { log_line("no device2"); return; }
    ID3D12RootSignature* rs = root_k(8, 0);
    struct {
        __attribute__((aligned(8))) so_rs rs;
        __attribute__((aligned(8))) so_sh vs;
        __attribute__((aligned(8))) so_sh ps;
        __attribute__((aligned(8))) so_rt rt;
        __attribute__((aligned(8))) so_tp tp;
        __attribute__((aligned(8))) so_ra ra;
        __attribute__((aligned(8))) so_ds ds;
    } st;
    memset(&st, 0, sizeof st);
    st.rs.t = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_ROOT_SIGNATURE; st.rs.v = rs;
    st.vs.t = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS; st.vs.v.pShaderBytecode = vs_depth_cso; st.vs.v.BytecodeLength = vs_depth_cso_len;
    st.ps.t = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS; st.ps.v.pShaderBytecode = ps_col_cso; st.ps.v.BytecodeLength = ps_col_cso_len;
    st.rt.t = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RENDER_TARGET_FORMATS; st.rt.v.NumRenderTargets = 1; st.rt.v.RTFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    st.tp.t = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PRIMITIVE_TOPOLOGY; st.tp.v = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    st.ra.t = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RASTERIZER; st.ra.v.FillMode = D3D12_FILL_MODE_SOLID; st.ra.v.CullMode = D3D12_CULL_MODE_NONE; st.ra.v.DepthClipEnable = TRUE;
    st.ds.t = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL1;
    D3D12_PIPELINE_STATE_STREAM_DESC sd = { sizeof st, &st };
    ID3D12PipelineState* ps = NULL;
    if (FAILED(ID3D12Device2_CreatePipelineState(d2, &sd, &IID_ID3D12PipelineState, (void**)&ps))) { log_line("stream pso failed"); ID3D12Device2_Release(d2); return; }
    clear_black();
    begin_draw(rs, ps, NULL);
    quad(0.6f, 0.3f, 0.9f, 1, 0.5f);
    dump_tex("stream", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12PipelineState_Release(ps);
    ID3D12RootSignature_Release(rs);
    ID3D12Device2_Release(d2);
}
static void t_mips(void) {
    D3D12_HEAP_PROPERTIES hp = { D3D12_HEAP_TYPE_DEFAULT, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 1, 1 };
    D3D12_RESOURCE_DESC rd = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, 16, 16, 1, 0, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D12_TEXTURE_LAYOUT_UNKNOWN, 0 };
    ID3D12Resource* t = NULL;
    ID3D12Device_CreateCommittedResource(dev, &hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_COPY_DEST, NULL, &IID_ID3D12Resource, (void**)&t);
    D3D12_RESOURCE_DESC got = ID3D12Resource_GetDesc(t);
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp[5];
    UINT rows[5];
    UINT64 rs8[5], total;
    ID3D12Device_GetCopyableFootprints(dev, &got, 0, 5, 0, fp, rows, rs8, &total);
    static unsigned char data[8192];
    for (int m = 0; m < 5; m++)
        for (UINT y = 0; y < rows[m]; y++)
            for (UINT x = 0; x < fp[m].Footprint.Width; x++) {
                unsigned char* p = data + fp[m].Offset + y * fp[m].Footprint.RowPitch + x * 4;
                p[0] = (unsigned char)(m * 60); p[1] = (unsigned char)(x * 16); p[2] = (unsigned char)(y * 16); p[3] = 255;
            }
    ID3D12Resource* up = upload(data, (UINT)total);
    for (int m = 0; m < 5; m++) {
        D3D12_TEXTURE_COPY_LOCATION dst = { t, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX };
        dst.SubresourceIndex = m;
        D3D12_TEXTURE_COPY_LOCATION src = { up, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT };
        src.PlacedFootprint = fp[m];
        ID3D12GraphicsCommandList_CopyTextureRegion(cl, &dst, 0, 0, 0, &src, NULL);
    }
    barrier(t, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);
    ID3D12Resource* rb = buffer(D3D12_HEAP_TYPE_READBACK, total, 0, D3D12_RESOURCE_STATE_COPY_DEST);
    for (int m = 1; m < 5; m += 2) {
        D3D12_TEXTURE_COPY_LOCATION dst = { rb, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT };
        dst.PlacedFootprint = fp[m];
        D3D12_TEXTURE_COPY_LOCATION src = { t, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX };
        src.SubresourceIndex = m;
        ID3D12GraphicsCommandList_CopyTextureRegion(cl, &dst, 0, 0, 0, &src, NULL);
    }
    D3D12_TEXTURE_COPY_LOCATION dst = { rb, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT };
    dst.PlacedFootprint = fp[0];
    D3D12_TEXTURE_COPY_LOCATION src = { t, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX };
    src.SubresourceIndex = 0;
    D3D12_BOX box = { 4, 2, 0, 12, 10, 1 };
    ID3D12GraphicsCommandList_CopyTextureRegion(cl, &dst, 2, 3, 0, &src, &box);
    run();
    void* p = NULL;
    ID3D12Resource_Map(rb, 0, NULL, &p);
    memcpy(data, p, (size_t)total);
    ID3D12Resource_Unmap(rb, 0, NULL);
    for (UINT y = 0; y < rows[0]; y++)
        for (UINT x = 0; x < 16; x++) {
            int inside = x >= 2 && x < 10 && y >= 3 && y < 11;
            if (!inside) memset(data + y * fp[0].Footprint.RowPitch + x * 4, 0, 4);
        }
    for (int m = 2; m < 5; m += 2) memset(data + fp[m].Offset, 0, (size_t)rows[m] * fp[m].Footprint.RowPitch);
    save("mips", data, (DWORD)total);
    info_n = 0;
    I("mips %u", got.MipLevels);
    save("mips_info", info, (DWORD)info_n);
    ID3D12Resource_Release(rb);
    ID3D12Resource_Release(up);
    ID3D12Resource_Release(t);
}
static void t_bc1(void) {
    static unsigned char blocks[8 * 4 * 4];
    for (int i = 0; i < 16; i++) {
        unsigned short c0 = (unsigned short)(0xf800 | (i << 5)), c1 = (unsigned short)(0x001f | (i << 7));
        memcpy(blocks + i * 8, &c0, 2);
        memcpy(blocks + i * 8 + 2, &c1, 2);
        unsigned int bits = 0x1b1b1b1bu ^ (unsigned)(i * 0x01010101u);
        memcpy(blocks + i * 8 + 4, &bits, 4);
    }
    static unsigned char padded[256 * 4];
    for (int r = 0; r < 4; r++) memcpy(padded + r * 256, blocks + r * 32, 32);
    ID3D12Resource* up = upload(padded, sizeof padded);
    ID3D12Resource* t = texture(DXGI_FORMAT_BC1_UNORM, 16, 16, 0, D3D12_RESOURCE_STATE_COPY_DEST);
    D3D12_TEXTURE_COPY_LOCATION dst = { t, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX };
    dst.SubresourceIndex = 0;
    D3D12_TEXTURE_COPY_LOCATION src = { up, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT };
    memset(&src.PlacedFootprint, 0, sizeof src.PlacedFootprint);
    src.PlacedFootprint.Footprint.Format = DXGI_FORMAT_BC1_UNORM;
    src.PlacedFootprint.Footprint.Width = 16;
    src.PlacedFootprint.Footprint.Height = 16;
    src.PlacedFootprint.Footprint.Depth = 1;
    src.PlacedFootprint.Footprint.RowPitch = 256;
    ID3D12GraphicsCommandList_CopyTextureRegion(cl, &dst, 0, 0, 0, &src, NULL);
    barrier(t, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    D3D12_SHADER_RESOURCE_VIEW_DESC sv;
    memset(&sv, 0, sizeof sv);
    sv.Format = DXGI_FORMAT_BC1_UNORM;
    sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    sv.Texture2D.MipLevels = 1;
    ID3D12Device_CreateShaderResourceView(dev, t, &sv, cpu_at(15));
    D3D12_DESCRIPTOR_RANGE rg = { D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, 0 };
    D3D12_ROOT_PARAMETER p;
    memset(&p, 0, sizeof p);
    p.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    p.DescriptorTable.NumDescriptorRanges = 1;
    p.DescriptorTable.pDescriptorRanges = &rg;
    D3D12_STATIC_SAMPLER_DESC ss;
    memset(&ss, 0, sizeof ss);
    ss.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    ss.AddressU = ss.AddressV = ss.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    ss.MaxLOD = 1000;
    D3D12_ROOT_SIGNATURE_DESC rd = { 1, &p, 1, &ss, 0 };
    ID3D12RootSignature* rs = root(&rd);
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_quad_cso, vs_quad_cso_len, ps_tex_cso, ps_tex_cso_len);
    ID3D12PipelineState* ps = gpso(&d);
    ID3D12GraphicsCommandList_SetDescriptorHeaps(cl, 1, &srv_heap);
    begin_draw(rs, ps, NULL);
    ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable(cl, 0, gpu_at(15));
    ID3D12GraphicsCommandList_DrawInstanced(cl, 3, 1, 0, 0);
    dump_tex("bc1", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12PipelineState_Release(ps);
    ID3D12RootSignature_Release(rs);
    ID3D12Resource_Release(t);
    ID3D12Resource_Release(up);
}
static LRESULT CALLBACK swap_proc(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcW(h, m, w, l); }
static void swap_desc(IDXGISwapChain3* sc, const char* tag) {
    DXGI_SWAP_CHAIN_DESC1 d;
    memset(&d, 0, sizeof d);
    HRESULT hr = IDXGISwapChain3_GetDesc1(sc, &d);
    I("%s hr %x size %ux%u fmt %u count %u index %u", tag, (UINT)hr, d.Width, d.Height, (UINT)d.Format, d.BufferCount, IDXGISwapChain3_GetCurrentBackBufferIndex(sc));
}
static void swap_frame(IDXGISwapChain3* sc, ID3D12Resource** seen, int n, int frame) {
    UINT i = IDXGISwapChain3_GetCurrentBackBufferIndex(sc);
    ID3D12Resource* bb = NULL;
    HRESULT hr = IDXGISwapChain3_GetBuffer(sc, i, &IID_ID3D12Resource, (void**)&bb);
    int same = -1;
    for (int k = 0; k < n; k++) if (seen[k] == bb) same = k;
    D3D12_RESOURCE_DESC d = ID3D12Resource_GetDesc(bb);
    I("frame %d index %u hr %x same %d desc %ux%u fmt %u", frame, i, (UINT)hr, same, (UINT)d.Width, d.Height, (UINT)d.Format);
    D3D12_CPU_DESCRIPTOR_HANDLE h = rtv_at(3);
    ID3D12Device_CreateRenderTargetView(dev, bb, NULL, h);
    float col[4] = { 0.25f * (float)(i + 1), 0.5f, 1.0f - 0.25f * (float)frame, 1 };
    barrier(bb, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    ID3D12GraphicsCommandList_ClearRenderTargetView(cl, h, col, 0, NULL);
    char name[32];
    wsprintfA(name, "swap_bb%d", frame);
    dump_tex(name, bb, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    barrier(bb, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    run();
    ID3D12Resource_Release(bb);
    hr = IDXGISwapChain3_Present(sc, 0, 0);
    I("present hr ok %d", hr == S_OK || hr == DXGI_STATUS_OCCLUDED);
}
static void t_swap(void) {
    info_n = 0;
    WNDCLASSW wc;
    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = swap_proc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"d12tswap";
    RegisterClassW(&wc);
    HWND hw = CreateWindowExW(0, L"d12tswap", L"d12t", WS_POPUP, 0, 0, 48, 32, NULL, NULL, wc.hInstance, NULL);
    RECT rc;
    GetClientRect(hw, &rc);
    I("window %d client %dx%d", hw != NULL, (int)(rc.right - rc.left), (int)(rc.bottom - rc.top));
    IDXGIFactory2* f = NULL;
    CreateDXGIFactory1(&IID_IDXGIFactory2, (void**)&f);
    DXGI_SWAP_CHAIN_DESC1 sd;
    memset(&sd, 0, sizeof sd);
    sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = 3;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    IDXGISwapChain1* sc1 = NULL;
    HRESULT hr = IDXGIFactory2_CreateSwapChainForHwnd(f, (IUnknown*)q, hw, &sd, NULL, NULL, &sc1);
    IDXGISwapChain3* sc = NULL;
    if (sc1) IDXGISwapChain1_QueryInterface(sc1, &IID_IDXGISwapChain3, (void**)&sc);
    I("swapchain hr %x qi %d", (UINT)hr, sc != NULL);
    if (!sc) { log_line(hr == DXGI_ERROR_NOT_CURRENTLY_AVAILABLE ? "swap skipped: no interactive desktop" : "swap failed"); info_n = 0; IDXGIFactory2_Release(f); DestroyWindow(hw); return; }
    swap_desc(sc, "created");
    ID3D12Resource* seen[3];
    for (UINT k = 0; k < 3; k++) { IDXGISwapChain3_GetBuffer(sc, k, &IID_ID3D12Resource, (void**)&seen[k]); ID3D12Resource_Release(seen[k]); }
    I("buffers distinct %d", seen[0] != seen[1] && seen[1] != seen[2] && seen[0] != seen[2]);
    for (int k = 0; k < 4; k++) swap_frame(sc, seen, 3, k);
    hr = IDXGISwapChain3_Present(sc, 0, DXGI_PRESENT_TEST);
    I("present test ok %d index %u", hr == S_OK || hr == DXGI_STATUS_OCCLUDED, IDXGISwapChain3_GetCurrentBackBufferIndex(sc));
    ID3D12CommandQueue_Signal(q, fence, ++fval);
    ID3D12Fence_SetEventOnCompletion(fence, fval, fev);
    WaitForSingleObject(fev, 10000);
    hr = IDXGISwapChain3_ResizeBuffers(sc, 0, 24, 16, DXGI_FORMAT_UNKNOWN, 0);
    I("resize hr %x", (UINT)hr);
    swap_desc(sc, "resized");
    swap_frame(sc, seen, 0, 4);
    SetWindowPos(hw, NULL, 0, 0, 40, 20, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    ID3D12CommandQueue_Signal(q, fence, ++fval);
    ID3D12Fence_SetEventOnCompletion(fence, fval, fev);
    WaitForSingleObject(fev, 10000);
    hr = IDXGISwapChain3_ResizeBuffers(sc, 2, 0, 0, DXGI_FORMAT_UNKNOWN, 0);
    I("resize client hr %x", (UINT)hr);
    swap_desc(sc, "client");
    swap_frame(sc, seen, 0, 5);
    ID3D12CommandQueue_Signal(q, fence, ++fval);
    ID3D12Fence_SetEventOnCompletion(fence, fval, fev);
    WaitForSingleObject(fev, 10000);
    IDXGISwapChain3_Release(sc);
    IDXGISwapChain1_Release(sc1);
    IDXGIFactory2_Release(f);
    DestroyWindow(hw);
    save("swap_info", info, info_n);
    info_n = 0;
}
static void t_device_extra(void) {
    info_n = 0;
    ID3D12Device9* d9 = NULL;
    ID3D12Device_QueryInterface(dev, &IID_ID3D12Device9, (void**)&d9);
    I("device9 %d", d9 != NULL);
    if (!d9) { save("device_extra", info, info_n); info_n = 0; return; }
    D3D12_RESOURCE_DESC d[2] = { { D3D12_RESOURCE_DIMENSION_BUFFER, 0, 1000, 1, 1, 1, DXGI_FORMAT_UNKNOWN, { 1, 0 }, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, 0 },
                                 { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, 256, 256, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D12_TEXTURE_LAYOUT_UNKNOWN, 0 } };
    D3D12_RESOURCE_DESC1 d1[2];
    memset(d1, 0, sizeof d1);
    for (int i = 0; i < 2; i++) memcpy(&d1[i], &d[i], sizeof d[i]);
    D3D12_RESOURCE_ALLOCATION_INFO1 a1[2], a2[2];
    D3D12_RESOURCE_ALLOCATION_INFO r1 = ID3D12Device9_GetResourceAllocationInfo1(d9, 0, 2, d, a1);
    D3D12_RESOURCE_ALLOCATION_INFO r2 = ID3D12Device9_GetResourceAllocationInfo2(d9, 0, 2, d1, a2);
    I("info2 matches info1 %d", r1.SizeInBytes == r2.SizeInBytes && r1.Alignment == r2.Alignment && a1[1].Offset == a2[1].Offset && a1[1].SizeInBytes == a2[1].SizeInBytes);
    HRESULT hr = ID3D12Device9_SetBackgroundProcessingMode(d9, D3D12_BACKGROUND_PROCESSING_MODE_ALLOWED, D3D12_MEASUREMENTS_ACTION_KEEP_ALL, NULL, NULL);
    I("background hr %x", (UINT)hr);
    D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 0 };
    ID3D12CommandQueue* q1 = NULL;
    hr = ID3D12Device9_CreateCommandQueue1(d9, &qd, &IID_ID3D12CommandQueue, &IID_ID3D12CommandQueue, (void**)&q1);
    int sig = 0;
    if (q1) {
        ID3D12CommandQueue_Signal(q1, fence, ++fval);
        ID3D12Fence_SetEventOnCompletion(fence, fval, fev);
        sig = WaitForSingleObject(fev, 5000) == WAIT_OBJECT_0;
        D3D12_COMMAND_QUEUE_DESC g = ID3D12CommandQueue_GetDesc(q1);
        sig += g.Type == D3D12_COMMAND_LIST_TYPE_DIRECT;
        ID3D12CommandQueue_Release(q1);
    }
    I("queue1 hr %x works %d", (UINT)hr, sig);
    ID3D12Device9_Release(d9);
    save("device_extra", info, info_n);
    info_n = 0;
}
static void t_serialize(void) {
    D3D12_DESCRIPTOR_RANGE rg[2] = { { D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 3, 1, 2, 0 }, { D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 2, 0, 0, D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND } };
    D3D12_ROOT_PARAMETER p[2];
    memset(p, 0, sizeof p);
    p[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    p[0].DescriptorTable.NumDescriptorRanges = 2;
    p[0].DescriptorTable.pDescriptorRanges = rg;
    p[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    p[1].Constants.ShaderRegister = 3;
    p[1].Constants.Num32BitValues = 5;
    p[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_ROOT_SIGNATURE_DESC rd = { 2, p, 0, NULL, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT };
    ID3DBlob* blob = NULL;
    ID3DBlob* err = NULL;
    HRESULT hr = D3D12SerializeRootSignature(&rd, D3D_ROOT_SIGNATURE_VERSION_1_0, &blob, &err);
    info_n = 0;
    I("serialize hr %x", (UINT)hr);
    ID3D12RootSignatureDeserializer* ds = NULL;
    hr = D3D12CreateRootSignatureDeserializer(ID3D10Blob_GetBufferPointer(blob), ID3D10Blob_GetBufferSize(blob), &IID_ID3D12RootSignatureDeserializer, (void**)&ds);
    I("deserializer hr %x", (UINT)hr);
    if (SUCCEEDED(hr)) {
        const D3D12_ROOT_SIGNATURE_DESC* d = ID3D12RootSignatureDeserializer_GetRootSignatureDesc(ds);
        I("params %u flags %x", d->NumParameters, d->Flags);
        I("table ranges %u: %u %u %u %u %x; %u %u %u %u %x", d->pParameters[0].DescriptorTable.NumDescriptorRanges,
          d->pParameters[0].DescriptorTable.pDescriptorRanges[0].RangeType, d->pParameters[0].DescriptorTable.pDescriptorRanges[0].NumDescriptors,
          d->pParameters[0].DescriptorTable.pDescriptorRanges[0].BaseShaderRegister, d->pParameters[0].DescriptorTable.pDescriptorRanges[0].RegisterSpace,
          d->pParameters[0].DescriptorTable.pDescriptorRanges[0].OffsetInDescriptorsFromTableStart,
          d->pParameters[0].DescriptorTable.pDescriptorRanges[1].RangeType, d->pParameters[0].DescriptorTable.pDescriptorRanges[1].NumDescriptors,
          d->pParameters[0].DescriptorTable.pDescriptorRanges[1].BaseShaderRegister, d->pParameters[0].DescriptorTable.pDescriptorRanges[1].RegisterSpace,
          d->pParameters[0].DescriptorTable.pDescriptorRanges[1].OffsetInDescriptorsFromTableStart);
        I("constants reg %u n %u vis %u", d->pParameters[1].Constants.ShaderRegister, d->pParameters[1].Constants.Num32BitValues, d->pParameters[1].ShaderVisibility);
        ID3D12RootSignatureDeserializer_Release(ds);
    }
    ID3D12RootSignature* rs = NULL;
    hr = ID3D12Device_CreateRootSignature(dev, 0, ID3D10Blob_GetBufferPointer(blob), ID3D10Blob_GetBufferSize(blob), &IID_ID3D12RootSignature, (void**)&rs);
    I("create hr %x", (UINT)hr);
    if (rs) ID3D12RootSignature_Release(rs);
    ID3D10Blob_Release(blob);
    hr = ID3D12Device_CreateRootSignature(dev, 0, "junk", 4, &IID_ID3D12RootSignature, (void**)&rs);
    I("junk hr fails %d", FAILED(hr));
    ID3D12Device* none = NULL;
    I("probe hr %x", (UINT)D3D12CreateDevice(NULL, D3D_FEATURE_LEVEL_11_0, &IID_ID3D12Device, NULL));
    (void)none;
    ID3D12Device2* d2 = NULL;
    I("qi device2 %x", (UINT)ID3D12Device_QueryInterface(dev, &IID_ID3D12Device2, (void**)&d2));
    if (d2) ID3D12Device2_Release(d2);
    void* bad = NULL;
    I("qi info queue fails %d", FAILED(ID3D12Device_QueryInterface(dev, &IID_ID3D12InfoQueue, &bad)) || bad != NULL);
    save("serialize", info, (DWORD)info_n);
}

static ID3D12DescriptorHeap* big_heap;
static ID3D12DescriptorHeap* big_samp;
static D3D12_CPU_DESCRIPTOR_HANDLE big_cpu(int i) { D3D12_CPU_DESCRIPTOR_HANDLE h = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(big_heap); h.ptr += (SIZE_T)i * srv_inc; return h; }
static D3D12_GPU_DESCRIPTOR_HANDLE big_gpu(int i) { D3D12_GPU_DESCRIPTOR_HANDLE h = ID3D12DescriptorHeap_GetGPUDescriptorHandleForHeapStart(big_heap); h.ptr += (UINT64)i * srv_inc; return h; }
static ID3D12RootSignature* root11(const D3D12_ROOT_PARAMETER1* p, UINT n, const D3D12_STATIC_SAMPLER_DESC* ss, UINT nss, D3D12_ROOT_SIGNATURE_FLAGS flags) {
    D3D12_VERSIONED_ROOT_SIGNATURE_DESC vd;
    memset(&vd, 0, sizeof vd);
    vd.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
    vd.Desc_1_1.NumParameters = n;
    vd.Desc_1_1.pParameters = p;
    vd.Desc_1_1.NumStaticSamplers = nss;
    vd.Desc_1_1.pStaticSamplers = ss;
    vd.Desc_1_1.Flags = flags;
    ID3DBlob* blob = NULL;
    ID3DBlob* err = NULL;
    if (FAILED(D3D12SerializeVersionedRootSignature(&vd, &blob, &err))) { log_line("serialize 1.1 failed"); if (err) log_line((const char*)ID3D10Blob_GetBufferPointer(err)); return NULL; }
    ID3D12RootSignature* rs = NULL;
    ID3D12Device_CreateRootSignature(dev, 0, ID3D10Blob_GetBufferPointer(blob), ID3D10Blob_GetBufferSize(blob), &IID_ID3D12RootSignature, (void**)&rs);
    ID3D10Blob_Release(blob);
    return rs;
}
static void tex_srv(ID3D12Resource* t, UINT map, D3D12_CPU_DESCRIPTOR_HANDLE h) {
    D3D12_SHADER_RESOURCE_VIEW_DESC sv;
    memset(&sv, 0, sizeof sv);
    sv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    sv.Shader4ComponentMapping = map;
    sv.Texture2D.MipLevels = 1;
    ID3D12Device_CreateShaderResourceView(dev, t, &sv, h);
}
static void t_bindless(void) {
    D3D12_FEATURE_DATA_D3D12_OPTIONS o;
    memset(&o, 0, sizeof o);
    ID3D12Device_CheckFeatureSupport(dev, D3D12_FEATURE_D3D12_OPTIONS, &o, sizeof o);
    D3D12_FEATURE_DATA_SHADER_MODEL sm = { D3D_SHADER_MODEL_6_6 };
    HRESULT smr = ID3D12Device_CheckFeatureSupport(dev, D3D12_FEATURE_SHADER_MODEL, &sm, sizeof sm);
    info_n = 0;
    I("binding tier 3 %d", o.ResourceBindingTier >= D3D12_RESOURCE_BINDING_TIER_3);
    I("shader model 6.6 %d", SUCCEEDED(smr) && sm.HighestShaderModel >= D3D_SHADER_MODEL_6_6);
    save("bindless_info", info, (DWORD)info_n);

    D3D12_DESCRIPTOR_HEAP_DESC hd = { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 64, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0 };
    ID3D12Device_CreateDescriptorHeap(dev, &hd, &IID_ID3D12DescriptorHeap, (void**)&big_heap);
    D3D12_DESCRIPTOR_HEAP_DESC sd = { D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, 8, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0 };
    ID3D12Device_CreateDescriptorHeap(dev, &sd, &IID_ID3D12DescriptorHeap, (void**)&big_samp);
    UINT sinc = ID3D12Device_GetDescriptorHandleIncrementSize(dev, D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
    D3D12_SAMPLER_DESC smp;
    memset(&smp, 0, sizeof smp);
    smp.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    smp.AddressU = smp.AddressV = smp.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    smp.MaxLOD = 1000;
    D3D12_CPU_DESCRIPTOR_HANDLE s3 = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(big_samp);
    s3.ptr += 3 * sinc;
    ID3D12Device_CreateSampler(dev, &smp, s3);
    ID3D12DescriptorHeap* heaps[2] = { big_heap, big_samp };

    barrier(gradient, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    barrier(checker, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    tex_srv(gradient, D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING, big_cpu(20));
    tex_srv(checker, D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING, big_cpu(21));
    D3D12_DESCRIPTOR_HEAP_DESC ch = { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 4, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0 };
    ID3D12DescriptorHeap* stage = NULL;
    ID3D12Device_CreateDescriptorHeap(dev, &ch, &IID_ID3D12DescriptorHeap, (void**)&stage);
    tex_srv(gradient, D3D12_ENCODE_SHADER_4_COMPONENT_MAPPING(2, 1, 0, 3), ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(stage));
    ID3D12Device_CopyDescriptorsSimple(dev, 1, big_cpu(22), ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(stage), D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    D3D12_DESCRIPTOR_RANGE1 ur = { D3D12_DESCRIPTOR_RANGE_TYPE_SRV, (UINT)-1, 0, 2, D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE, 0 };
    D3D12_ROOT_PARAMETER1 up[2];
    memset(up, 0, sizeof up);
    up[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    up[0].Constants.RegisterSpace = 2;
    up[0].Constants.Num32BitValues = 2;
    up[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    up[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    up[1].DescriptorTable.NumDescriptorRanges = 1;
    up[1].DescriptorTable.pDescriptorRanges = &ur;
    up[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_STATIC_SAMPLER_DESC ss;
    memset(&ss, 0, sizeof ss);
    ss.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    ss.AddressU = ss.AddressV = ss.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    ss.MaxLOD = 1000;
    ss.RegisterSpace = 2;
    ss.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    ID3D12RootSignature* rs = root11(up, 2, &ss, 1, 0);
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_quad_cso, vs_quad_cso_len, ps_unb_cso, ps_unb_cso_len);
    ID3D12PipelineState* ps = gpso(&d);
    clear_black();
    ID3D12GraphicsCommandList_SetDescriptorHeaps(cl, 2, heaps);
    begin_draw(rs, ps, NULL);
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstant(cl, 0, 2, 0);
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstant(cl, 0, 4, 1);
    ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable(cl, 1, big_gpu(18));
    ID3D12GraphicsCommandList_DrawInstanced(cl, 3, 1, 0, 0);
    dump_tex("unbounded_ps", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12PipelineState_Release(ps);
    ID3D12RootSignature_Release(rs);

    UINT bdata[4][16];
    ID3D12Resource* bufs[4];
    for (int b = 0; b < 4; b++) {
        for (int i = 0; i < 16; i++) bdata[b][i] = (UINT)(b * 100 + i);
        ID3D12Resource* upb = upload(bdata[b], sizeof bdata[b]);
        bufs[b] = buffer(D3D12_HEAP_TYPE_DEFAULT, sizeof bdata[b], 0, D3D12_RESOURCE_STATE_COPY_DEST);
        ID3D12GraphicsCommandList_CopyBufferRegion(cl, bufs[b], 0, upb, 0, sizeof bdata[b]);
        barrier(bufs[b], D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
        run();
        ID3D12Resource_Release(upb);
        D3D12_SHADER_RESOURCE_VIEW_DESC sv;
        memset(&sv, 0, sizeof sv);
        sv.Format = DXGI_FORMAT_R32_UINT;
        sv.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
        sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        sv.Buffer.NumElements = 16;
        ID3D12Device_CreateShaderResourceView(dev, bufs[b], &sv, big_cpu(30 + b));
    }
    ID3D12Resource* outs[2];
    for (int k = 0; k < 2; k++) {
        outs[k] = buffer(D3D12_HEAP_TYPE_DEFAULT, 64, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        D3D12_UNORDERED_ACCESS_VIEW_DESC uv;
        memset(&uv, 0, sizeof uv);
        uv.Format = DXGI_FORMAT_UNKNOWN;
        uv.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
        uv.Buffer.NumElements = 16;
        uv.Buffer.StructureByteStride = 4;
        ID3D12Device_CreateUnorderedAccessView(dev, outs[k], NULL, &uv, big_cpu(34 + k));
    }
    UINT cbd[128];
    memset(cbd, 0, sizeof cbd);
    cbd[0] = 7;
    cbd[64] = 9;
    cbd[65] = 0x55;
    ID3D12Resource* cb = upload(cbd, sizeof cbd);
    for (int k = 0; k < 2; k++) {
        D3D12_CONSTANT_BUFFER_VIEW_DESC cv = { ID3D12Resource_GetGPUVirtualAddress(cb) + 256 * k, 256 };
        ID3D12Device_CreateConstantBufferView(dev, &cv, big_cpu(36 + k));
    }
    D3D12_DESCRIPTOR_RANGE1 cr[3] = { { D3D12_DESCRIPTOR_RANGE_TYPE_SRV, (UINT)-1, 0, 3, D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE, 0 },
                                      { D3D12_DESCRIPTOR_RANGE_TYPE_UAV, (UINT)-1, 0, 3, D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE, 0 },
                                      { D3D12_DESCRIPTOR_RANGE_TYPE_CBV, (UINT)-1, 0, 3, D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE, 0 } };
    D3D12_ROOT_PARAMETER1 cp[3];
    memset(cp, 0, sizeof cp);
    for (int k = 0; k < 3; k++) {
        cp[k].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        cp[k].DescriptorTable.NumDescriptorRanges = 1;
        cp[k].DescriptorTable.pDescriptorRanges = &cr[k];
    }
    rs = root11(cp, 3, NULL, 0, 0);
    ID3D12PipelineState* pso = compute(rs, cs_unb_cso, cs_unb_cso_len);
    ID3D12GraphicsCommandList_SetDescriptorHeaps(cl, 2, heaps);
    ID3D12GraphicsCommandList_SetComputeRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
    ID3D12GraphicsCommandList_SetComputeRootDescriptorTable(cl, 0, big_gpu(30));
    ID3D12GraphicsCommandList_SetComputeRootDescriptorTable(cl, 1, big_gpu(34));
    ID3D12GraphicsCommandList_SetComputeRootDescriptorTable(cl, 2, big_gpu(36));
    ID3D12GraphicsCommandList_Dispatch(cl, 1, 1, 1);
    uav_barrier(NULL);
    dump_buf("unbounded_cs0", outs[0], D3D12_RESOURCE_STATE_UNORDERED_ACCESS, 64);
    dump_buf("unbounded_cs1", outs[1], D3D12_RESOURCE_STATE_UNORDERED_ACCESS, 64);
    ID3D12PipelineState_Release(pso);
    ID3D12RootSignature_Release(rs);

    D3D12_ROOT_PARAMETER1 hp;
    memset(&hp, 0, sizeof hp);
    hp.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    hp.Constants.Num32BitValues = 5;
    rs = root11(&hp, 1, NULL, 0, D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED | D3D12_ROOT_SIGNATURE_FLAG_SAMPLER_HEAP_DIRECTLY_INDEXED);
    ID3D12Resource* hout = buffer(D3D12_HEAP_TYPE_DEFAULT, 64, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    D3D12_UNORDERED_ACCESS_VIEW_DESC uv;
    memset(&uv, 0, sizeof uv);
    uv.Format = DXGI_FORMAT_UNKNOWN;
    uv.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    uv.Buffer.NumElements = 16;
    uv.Buffer.StructureByteStride = 4;
    ID3D12Device_CreateUnorderedAccessView(dev, hout, NULL, &uv, big_cpu(40));
    D3D12_SHADER_RESOURCE_VIEW_DESC rv;
    memset(&rv, 0, sizeof rv);
    rv.Format = DXGI_FORMAT_R32_TYPELESS;
    rv.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
    rv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    rv.Buffer.NumElements = 16;
    rv.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_RAW;
    ID3D12Device_CreateShaderResourceView(dev, bufs[2], &rv, big_cpu(41));
    UINT hk[5] = { 20, 3, 41, 40, 37 };
    pso = compute(rs, cs_heap_cso, cs_heap_cso_len);
    ID3D12GraphicsCommandList_SetDescriptorHeaps(cl, 2, heaps);
    ID3D12GraphicsCommandList_SetComputeRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
    ID3D12GraphicsCommandList_SetComputeRoot32BitConstants(cl, 0, 5, hk, 0);
    ID3D12GraphicsCommandList_Dispatch(cl, 1, 1, 1);
    uav_barrier(hout);
    dump_buf("heap_cs", hout, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, 64);
    ID3D12PipelineState_Release(pso);
    ID3D12Resource* araw = buffer(D3D12_HEAP_TYPE_DEFAULT, 128, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    ID3D12Resource* astr = buffer(D3D12_HEAP_TYPE_DEFAULT, 64, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    D3D12_UNORDERED_ACCESS_VIEW_DESC ar;
    memset(&ar, 0, sizeof ar);
    ar.Format = DXGI_FORMAT_R32_TYPELESS;
    ar.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
    ar.Buffer.NumElements = 32;
    ar.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
    ID3D12Device_CreateUnorderedAccessView(dev, araw, NULL, &ar, big_cpu(42));
    ID3D12Device_CreateUnorderedAccessView(dev, astr, NULL, &uv, big_cpu(43));
    UINT ak[5] = { 0, 0, 0, 42, 0 };
    pso = compute(rs, cs_hatom_cso, cs_hatom_cso_len);
    ID3D12GraphicsCommandList_SetDescriptorHeaps(cl, 2, heaps);
    ID3D12GraphicsCommandList_SetComputeRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
    ID3D12GraphicsCommandList_SetComputeRoot32BitConstants(cl, 0, 5, ak, 0);
    ID3D12GraphicsCommandList_Dispatch(cl, 1, 1, 1);
    uav_barrier(NULL);
    dump_buf("heap_atomic_raw", araw, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, 128);
    dump_buf("heap_atomic_struct", astr, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, 64);
    ID3D12PipelineState_Release(pso);
    ID3D12Resource_Release(araw);
    ID3D12Resource_Release(astr);
    d = gdesc(rs, vs_quad_cso, vs_quad_cso_len, ps_heap_cso, ps_heap_cso_len);
    ps = gpso(&d);
    clear_black();
    ID3D12GraphicsCommandList_SetDescriptorHeaps(cl, 2, heaps);
    begin_draw(rs, ps, NULL);
    hk[0] = 21;
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstants(cl, 0, 5, hk, 0);
    ID3D12GraphicsCommandList_DrawInstanced(cl, 3, 1, 0, 0);
    dump_tex("heap_ps", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12PipelineState_Release(ps);
    ID3D12RootSignature_Release(rs);

    rs = root_k(8, 0);
    d = gdesc(rs, vs_depth_cso, vs_depth_cso_len, ps_col66_cso, ps_col66_cso_len);
    ps = gpso(&d);
    clear_black();
    begin_draw(rs, ps, NULL);
    quad(0.8f, 0.4f, 0.2f, 1, 0.5f);
    dump_tex("sm66_ps", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12PipelineState_Release(ps);
    ID3D12RootSignature_Release(rs);
    D3D12_ROOT_PARAMETER p2[2];
    memset(p2, 0, sizeof p2);
    p2[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    p2[0].Constants.Num32BitValues = 2;
    p2[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    D3D12_ROOT_SIGNATURE_DESC rd = { 2, p2, 0, NULL, 0 };
    rs = root(&rd);
    pso = compute(rs, cs_root66_cso, cs_root66_cso_len);
    ID3D12Resource* o66 = buffer(D3D12_HEAP_TYPE_DEFAULT, 256, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    ID3D12GraphicsCommandList_SetComputeRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
    ID3D12GraphicsCommandList_SetComputeRoot32BitConstant(cl, 0, 5, 0);
    ID3D12GraphicsCommandList_SetComputeRoot32BitConstant(cl, 0, 11, 1);
    ID3D12GraphicsCommandList_SetComputeRootUnorderedAccessView(cl, 1, ID3D12Resource_GetGPUVirtualAddress(o66));
    ID3D12GraphicsCommandList_Dispatch(cl, 1, 1, 1);
    uav_barrier(o66);
    dump_buf("sm66_cs", o66, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, 256);
    ID3D12PipelineState_Release(pso);
    ID3D12RootSignature_Release(rs);
    ID3D12Resource_Release(o66);
    ID3D12Resource_Release(hout);
    ID3D12Resource_Release(cb);
    for (int k = 0; k < 2; k++) ID3D12Resource_Release(outs[k]);
    for (int b = 0; b < 4; b++) ID3D12Resource_Release(bufs[b]);
    ID3D12DescriptorHeap_Release(stage);
    barrier(gradient, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    barrier(checker, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

static void t_gs(void) {
    D3D12_ROOT_SIGNATURE_DESC rd = { 0, NULL, 0, NULL, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT };
    ID3D12RootSignature* rs = root(&rd);
    D3D12_INPUT_ELEMENT_DESC il[2] = { { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
                                       { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 } };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_tri_cso, vs_tri_cso_len, ps_tri_cso, ps_tri_cso_len);
    d.InputLayout.pInputElementDescs = il;
    d.InputLayout.NumElements = 2;
    d.GS.pShaderBytecode = gs_quad_cso;
    d.GS.BytecodeLength = gs_quad_cso_len;
    d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT;
    ID3D12PipelineState* pq = gpso(&d);
    d.GS.pShaderBytecode = gs_dup_cso;
    d.GS.BytecodeLength = gs_dup_cso_len;
    d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    ID3D12PipelineState* pd = gpso(&d);
    float v[36] = { -0.5f, -0.5f, 1, 0, 0, 1, 0.0f, 0.5f, 0, 1, 0, 1, 0.5f, -0.4f, 0, 0, 1, 1,
                    -0.3f, 0.6f, 1, 1, 0, 1, 0.3f, 0.6f, 0, 1, 1, 1, 0.0f, 0.9f, 1, 0, 1, 1 };
    ID3D12Resource* vb = upload(v, sizeof v);
    D3D12_VERTEX_BUFFER_VIEW vbv = { ID3D12Resource_GetGPUVirtualAddress(vb), sizeof v, 24 };
    clear_black();
    begin_draw(rs, pq, NULL);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(cl, D3D_PRIMITIVE_TOPOLOGY_POINTLIST);
    ID3D12GraphicsCommandList_IASetVertexBuffers(cl, 0, 1, &vbv);
    ID3D12GraphicsCommandList_DrawInstanced(cl, 3, 1, 0, 0);
    dump_tex("gs_points", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    unsigned short idx[6] = { 0, 1, 2, 3, 5, 4 };
    ID3D12Resource* ix = upload(idx, sizeof idx);
    D3D12_INDEX_BUFFER_VIEW iv = { ID3D12Resource_GetGPUVirtualAddress(ix), sizeof idx, DXGI_FORMAT_R16_UINT };
    clear_black();
    begin_draw(rs, pd, NULL);
    ID3D12GraphicsCommandList_IASetVertexBuffers(cl, 0, 1, &vbv);
    ID3D12GraphicsCommandList_IASetIndexBuffer(cl, &iv);
    ID3D12GraphicsCommandList_DrawIndexedInstanced(cl, 6, 1, 0, 0, 0);
    dump_tex("gs_indexed", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    clear_black();
    begin_draw(rs, pd, NULL);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(cl, D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ID3D12GraphicsCommandList_IASetVertexBuffers(cl, 0, 1, &vbv);
    ID3D12GraphicsCommandList_DrawInstanced(cl, 4, 1, 1, 0);
    dump_tex("gs_strip", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12Resource_Release(ix);
    ID3D12Resource_Release(vb);
    ID3D12PipelineState_Release(pq);
    ID3D12PipelineState_Release(pd);
    ID3D12RootSignature_Release(rs);
}

static void t_tess(void) {
    D3D12_ROOT_SIGNATURE_DESC rd = { 0, NULL, 0, NULL, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT };
    ID3D12RootSignature* rs = root(&rd);
    D3D12_INPUT_ELEMENT_DESC il[2] = { { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
                                       { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 } };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_tess_cso, vs_tess_cso_len, ps_tri_cso, ps_tri_cso_len);
    d.InputLayout.pInputElementDescs = il;
    d.InputLayout.NumElements = 2;
    d.HS.pShaderBytecode = hs_tri_cso;
    d.HS.BytecodeLength = hs_tri_cso_len;
    d.DS.pShaderBytecode = ds_tri_cso;
    d.DS.BytecodeLength = ds_tri_cso_len;
    d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_PATCH;
    d.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    ID3D12PipelineState* pt = gpso(&d);
    d.HS.pShaderBytecode = hs_quad_cso;
    d.HS.BytecodeLength = hs_quad_cso_len;
    d.DS.pShaderBytecode = ds_quad_cso;
    d.DS.BytecodeLength = ds_quad_cso_len;
    ID3D12PipelineState* pq = gpso(&d);
    float v[42] = { -0.9f, 0.9f, 1, 1, 1, 1, 0.2f, 0.9f, 1, 1, 1, 1, -0.9f, -0.2f, 1, 1, 1, 1,
                    0.1f, -0.1f, 0, 0, 0.5f, 1, 0.9f, -0.1f, 0, 0, 0.5f, 1, 0.9f, -0.9f, 0, 0, 0.5f, 1, 0.1f, -0.9f, 0, 0, 0.5f, 1 };
    ID3D12Resource* vb = upload(v, sizeof v);
    D3D12_VERTEX_BUFFER_VIEW vbv = { ID3D12Resource_GetGPUVirtualAddress(vb), sizeof v, 24 };
    clear_black();
    begin_draw(rs, pt, NULL);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(cl, D3D_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST);
    ID3D12GraphicsCommandList_IASetVertexBuffers(cl, 0, 1, &vbv);
    ID3D12GraphicsCommandList_DrawInstanced(cl, 3, 1, 0, 0);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pq);
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(cl, D3D_PRIMITIVE_TOPOLOGY_4_CONTROL_POINT_PATCHLIST);
    ID3D12GraphicsCommandList_DrawInstanced(cl, 4, 1, 3, 0);
    dump_tex("tess", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12Resource_Release(vb);
    ID3D12PipelineState_Release(pt);
    ID3D12PipelineState_Release(pq);
    ID3D12RootSignature_Release(rs);
}

static ID3D12Resource* place(ID3D12Heap* h, UINT64 off, const D3D12_RESOURCE_DESC* d, D3D12_RESOURCE_STATES st, const D3D12_CLEAR_VALUE* cv) {
    ID3D12Resource* r = NULL;
    HRESULT hr = ID3D12Device_CreatePlacedResource(dev, h, off, d, st, cv, &IID_ID3D12Resource, (void**)&r);
    if (FAILED(hr)) { char m[64]; wsprintfA(m, "placed failed %x", (UINT)hr); log_line(m); }
    return r;
}
static void alias_barrier(ID3D12Resource* a, ID3D12Resource* b) {
    D3D12_RESOURCE_BARRIER br;
    memset(&br, 0, sizeof br);
    br.Type = D3D12_RESOURCE_BARRIER_TYPE_ALIASING;
    br.Aliasing.pResourceBefore = a;
    br.Aliasing.pResourceAfter = b;
    ID3D12GraphicsCommandList_ResourceBarrier(cl, 1, &br);
}
static void t_placed(void) {
    D3D12_HEAP_DESC hd;
    memset(&hd, 0, sizeof hd);
    hd.SizeInBytes = 4 << 20;
    hd.Properties.Type = D3D12_HEAP_TYPE_DEFAULT;
    hd.Alignment = D3D12_DEFAULT_RESOURCE_PLACEMENT_ALIGNMENT;
    ID3D12Heap* heap = NULL;
    if (FAILED(ID3D12Device_CreateHeap(dev, &hd, &IID_ID3D12Heap, (void**)&heap))) { log_line("heap failed"); return; }
    D3D12_HEAP_DESC up = hd;
    up.SizeInBytes = 1 << 20;
    up.Properties.Type = D3D12_HEAP_TYPE_UPLOAD;
    ID3D12Heap* uheap = NULL;
    ID3D12Device_CreateHeap(dev, &up, &IID_ID3D12Heap, (void**)&uheap);
    D3D12_HEAP_DESC got = ID3D12Heap_GetDesc(heap);
    info_n = 0;
    I("heap size %u type %d align %u", (UINT)got.SizeInBytes, got.Properties.Type, (UINT)got.Alignment);
    D3D12_RESOURCE_DESC bd = { D3D12_RESOURCE_DIMENSION_BUFFER, 0, 4096, 1, 1, 1, DXGI_FORMAT_UNKNOWN, { 1, 0 }, D3D12_TEXTURE_LAYOUT_ROW_MAJOR, 0 };
    ID3D12Resource* a = place(heap, 0, &bd, D3D12_RESOURCE_STATE_COPY_DEST, NULL);
    ID3D12Resource* c2 = place(heap, 65536, &bd, D3D12_RESOURCE_STATE_COPY_DEST, NULL);
    ID3D12Resource* staging = place(uheap, 65536, &bd, D3D12_RESOURCE_STATE_GENERIC_READ, NULL);
    unsigned char* m = NULL;
    ID3D12Resource_Map(staging, 0, NULL, (void**)&m);
    for (int i = 0; i < 4096; i++) m[i] = (unsigned char)(i * 13 + 5);
    ID3D12Resource_Unmap(staging, 0, NULL);
    unsigned char other[256];
    for (int i = 0; i < 256; i++) other[i] = (unsigned char)(255 - i);
    ID3D12Resource* up2 = upload(other, sizeof other);
    ID3D12GraphicsCommandList_CopyBufferRegion(cl, a, 0, staging, 0, 4096);
    ID3D12GraphicsCommandList_CopyBufferRegion(cl, c2, 0, up2, 0, 256);
    ID3D12Resource* b = place(heap, 0, &bd, D3D12_RESOURCE_STATE_COPY_SOURCE, NULL);
    alias_barrier(a, b);
    barrier(c2, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);
    dump_buf("placed_alias", b, D3D12_RESOURCE_STATE_COPY_SOURCE, 4096);
    dump_buf("placed_other", c2, D3D12_RESOURCE_STATE_COPY_SOURCE, 256);
    I("placed va distinct %d", ID3D12Resource_GetGPUVirtualAddress(c2) != ID3D12Resource_GetGPUVirtualAddress(a));
    D3D12_HEAP_PROPERTIES hp;
    D3D12_HEAP_FLAGS hf;
    ID3D12Resource_GetHeapProperties(b, &hp, &hf);
    I("placed heap type %d", hp.Type);
    D3D12_RESOURCE_DESC td = { D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, W, H, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D12_TEXTURE_LAYOUT_UNKNOWN, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET };
    D3D12_RESOURCE_ALLOCATION_INFO ai = ID3D12Device_GetResourceAllocationInfo(dev, 0, 1, &td);
    I("texture alloc fits %d aligned %d", ai.SizeInBytes >= W * H * 4 && ai.SizeInBytes <= (1 << 20), (ai.Alignment & 0xffff) == 0);
    D3D12_CLEAR_VALUE cv = { DXGI_FORMAT_R8G8B8A8_UNORM, { { 0, 0, 0, 1 } } };
    UINT64 toff = (2 << 20);
    ID3D12Resource* t1 = place(heap, toff, &td, D3D12_RESOURCE_STATE_RENDER_TARGET, &cv);
    ID3D12Resource* t2 = place(heap, toff, &td, D3D12_RESOURCE_STATE_RENDER_TARGET, &cv);
    D3D12_CPU_DESCRIPTOR_HANDLE h2 = rtv_at(2), h3 = rtv_at(3);
    ID3D12Device_CreateRenderTargetView(dev, t1, NULL, h2);
    ID3D12Device_CreateRenderTargetView(dev, t2, NULL, h3);
    float c1[4] = { 1, 0.5f, 0, 1 }, c3[4] = { 0, 0.25f, 1, 1 };
    D3D12_RECT r1 = { 0, 0, 32, 64 };
    ID3D12GraphicsCommandList_ClearRenderTargetView(cl, h2, c1, 0, NULL);
    alias_barrier(t1, t2);
    ID3D12GraphicsCommandList_ClearRenderTargetView(cl, h3, c3, 0, NULL);
    ID3D12GraphicsCommandList_ClearRenderTargetView(cl, h3, c1, 1, &r1);
    dump_tex("placed_tex", t2, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    save("placed_info", info, (DWORD)info_n);
    ID3D12Resource_Release(t1);
    ID3D12Resource_Release(t2);
    ID3D12Resource_Release(a);
    ID3D12Resource_Release(b);
    ID3D12Resource_Release(c2);
    ID3D12Resource_Release(staging);
    ID3D12Resource_Release(up2);
    ID3D12Heap_Release(uheap);
    ID3D12Heap_Release(heap);
}

static void t_wave(void) {
    D3D12_FEATURE_DATA_D3D12_OPTIONS1 o1;
    memset(&o1, 0, sizeof o1);
    ID3D12Device_CheckFeatureSupport(dev, D3D12_FEATURE_D3D12_OPTIONS1, &o1, sizeof o1);
    char m[128];
    int n = wsprintfA(m, "wave ops %d lanes %u-%u int64 %d\n", o1.WaveOps, o1.WaveLaneCountMin, o1.WaveLaneCountMax, o1.Int64ShaderOps);
    save("wave_info", m, (DWORD)n);
    D3D12_ROOT_PARAMETER p[2];
    memset(p, 0, sizeof p);
    p[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    p[0].Constants.Num32BitValues = 2;
    p[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    D3D12_ROOT_SIGNATURE_DESC rd = { 2, p, 0, NULL, 0 };
    ID3D12RootSignature* rs = root(&rd);
    ID3D12Resource* out = buffer(D3D12_HEAP_TYPE_DEFAULT, 4096, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    static const struct { const char* name; const unsigned char* cs; UINT n; UINT size; } k[2] = { { "wave_cs", cs_wave_cso, sizeof cs_wave_cso, 4096 }, { "int64_cs", cs_int64_cso, sizeof cs_int64_cso, 2048 } };
    for (int i = 0; i < 2; i++) {
        ID3D12PipelineState* pso = compute(rs, k[i].cs, k[i].n);
        ID3D12GraphicsCommandList_SetComputeRootSignature(cl, rs);
        ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
        ID3D12GraphicsCommandList_SetComputeRootUnorderedAccessView(cl, 1, ID3D12Resource_GetGPUVirtualAddress(out));
        ID3D12GraphicsCommandList_Dispatch(cl, 1, 1, 1);
        uav_barrier(out);
        dump_buf(k[i].name, out, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, k[i].size);
        ID3D12PipelineState_Release(pso);
    }
    ID3D12Resource_Release(out);
    ID3D12RootSignature_Release(rs);
    rs = root_k(0, 0);
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = gdesc(rs, vs_quad_cso, vs_quad_cso_len, ps_quad_cso, ps_quad_cso_len);
    ID3D12PipelineState* ps = gpso(&d);
    clear_black();
    begin_draw(rs, ps, NULL);
    ID3D12GraphicsCommandList_DrawInstanced(cl, 3, 1, 0, 0);
    dump_tex("wave_quad", rt, D3D12_RESOURCE_STATE_RENDER_TARGET, 4);
    ID3D12PipelineState_Release(ps);
    ID3D12RootSignature_Release(rs);
}

static ID3D12Resource* vtex(D3D12_RESOURCE_DIMENSION dim, UINT w, UINT h, UINT n, UINT mips, DXGI_FORMAT f, D3D12_RESOURCE_FLAGS flags, D3D12_RESOURCE_STATES st, const D3D12_CLEAR_VALUE* cv) {
    D3D12_HEAP_PROPERTIES hp = { D3D12_HEAP_TYPE_DEFAULT, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 1, 1 };
    D3D12_RESOURCE_DESC d = { dim, 0, w, h, (UINT16)n, (UINT16)mips, f, { 1, 0 }, D3D12_TEXTURE_LAYOUT_UNKNOWN, flags };
    ID3D12Resource* r = NULL;
    if (FAILED(ID3D12Device_CreateCommittedResource(dev, &hp, D3D12_HEAP_FLAG_NONE, &d, st, cv, &IID_ID3D12Resource, (void**)&r))) log_line("view texture failed");
    return r;
}
static void vfill(ID3D12Resource* t, UINT nsub) {
    D3D12_RESOURCE_DESC d = ID3D12Resource_GetDesc(t);
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp[8];
    UINT rows[8];
    UINT64 rs[8], total;
    ID3D12Device_GetCopyableFootprints(dev, &d, 0, nsub, 0, fp, rows, rs, &total);
    static unsigned char data[65536];
    memset(data, 0, sizeof data);
    for (UINT s = 0; s < nsub; s++)
        for (UINT z = 0; z < fp[s].Footprint.Depth; z++)
            for (UINT y = 0; y < rows[s]; y++)
                for (UINT x = 0; x < (UINT)rs[s]; x++) data[fp[s].Offset + (z * rows[s] + y) * fp[s].Footprint.RowPitch + x] = (unsigned char)(s * 37 + z * 53 + y * 17 + (x >> 2) * 5 + (x & 3) * 64);
    ID3D12Resource* up = upload(data, (UINT)total);
    for (UINT s = 0; s < nsub; s++) {
        D3D12_TEXTURE_COPY_LOCATION dst = { t, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX };
        dst.SubresourceIndex = s;
        D3D12_TEXTURE_COPY_LOCATION src = { up, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT };
        src.PlacedFootprint = fp[s];
        ID3D12GraphicsCommandList_CopyTextureRegion(cl, &dst, 0, 0, 0, &src, NULL);
    }
    barrier(t, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
    run();
    ID3D12Resource_Release(up);
}
static void vdump(const char* name, ID3D12Resource* t, UINT nsub, D3D12_RESOURCE_STATES st) {
    D3D12_RESOURCE_DESC d = ID3D12Resource_GetDesc(t);
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp[8];
    UINT rows[8];
    UINT64 rs[8], total;
    ID3D12Device_GetCopyableFootprints(dev, &d, 0, nsub, 0, fp, rows, rs, &total);
    ID3D12Resource* rb = buffer(D3D12_HEAP_TYPE_READBACK, total, 0, D3D12_RESOURCE_STATE_COPY_DEST);
    barrier(t, st, D3D12_RESOURCE_STATE_COPY_SOURCE);
    for (UINT s = 0; s < nsub; s++) {
        D3D12_TEXTURE_COPY_LOCATION dst = { rb, D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT };
        dst.PlacedFootprint = fp[s];
        D3D12_TEXTURE_COPY_LOCATION src = { t, D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX };
        src.SubresourceIndex = s;
        ID3D12GraphicsCommandList_CopyTextureRegion(cl, &dst, 0, 0, 0, &src, NULL);
    }
    barrier(t, D3D12_RESOURCE_STATE_COPY_SOURCE, st);
    run();
    static unsigned char px[65536];
    UINT n = 0;
    unsigned char* p = NULL;
    if (SUCCEEDED(ID3D12Resource_Map(rb, 0, NULL, (void**)&p))) {
        for (UINT s = 0; s < nsub; s++)
            for (UINT r = 0; r < rows[s] * fp[s].Footprint.Depth; r++) { memcpy(px + n, p + fp[s].Offset + r * fp[s].Footprint.RowPitch, (size_t)rs[s]); n += (UINT)rs[s]; }
        ID3D12Resource_Unmap(rb, 0, NULL);
        save(name, px, n);
    }
    ID3D12Resource_Release(rb);
}
static void t_views(void) {
    D3D12_RESOURCE_STATES srv = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
    ID3D12Resource* arr = vtex(D3D12_RESOURCE_DIMENSION_TEXTURE2D, 4, 4, 4, 1, DXGI_FORMAT_R8G8B8A8_UNORM, 0, D3D12_RESOURCE_STATE_COPY_DEST, NULL);
    ID3D12Resource* cube = vtex(D3D12_RESOURCE_DIMENSION_TEXTURE2D, 4, 4, 6, 1, DXGI_FORMAT_R8G8B8A8_UNORM, 0, D3D12_RESOURCE_STATE_COPY_DEST, NULL);
    ID3D12Resource* vol = vtex(D3D12_RESOURCE_DIMENSION_TEXTURE3D, 4, 4, 4, 1, DXGI_FORMAT_R8G8B8A8_UNORM, 0, D3D12_RESOURCE_STATE_COPY_DEST, NULL);
    ID3D12Resource* mip = vtex(D3D12_RESOURCE_DIMENSION_TEXTURE2D, 8, 8, 1, 2, DXGI_FORMAT_R8G8B8A8_UNORM, 0, D3D12_RESOURCE_STATE_COPY_DEST, NULL);
    vfill(arr, 4);
    vfill(cube, 6);
    vfill(vol, 1);
    vfill(mip, 2);
    D3D12_CLEAR_VALUE cv;
    memset(&cv, 0, sizeof cv);
    cv.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    cv.DepthStencil.Depth = 1;
    ID3D12Resource* d24 = vtex(D3D12_RESOURCE_DIMENSION_TEXTURE2D, W, H, 1, 1, DXGI_FORMAT_R24G8_TYPELESS, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL, D3D12_RESOURCE_STATE_DEPTH_WRITE, &cv);
    cv.Format = DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
    ID3D12Resource* d32 = vtex(D3D12_RESOURCE_DIMENSION_TEXTURE2D, W, H, 1, 1, DXGI_FORMAT_R32G8X24_TYPELESS, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL, D3D12_RESOURCE_STATE_DEPTH_WRITE, &cv);
    D3D12_DESCRIPTOR_HEAP_DESC hd = { D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 2, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0 };
    ID3D12DescriptorHeap* dh = NULL;
    ID3D12Device_CreateDescriptorHeap(dev, &hd, &IID_ID3D12DescriptorHeap, (void**)&dh);
    UINT dinc = ID3D12Device_GetDescriptorHandleIncrementSize(dev, D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
    D3D12_CPU_DESCRIPTOR_HANDLE dsv[2] = { ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(dh), ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(dh) };
    dsv[1].ptr += dinc;
    D3D12_DEPTH_STENCIL_VIEW_DESC dv;
    memset(&dv, 0, sizeof dv);
    dv.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
    dv.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    ID3D12Device_CreateDepthStencilView(dev, d24, &dv, dsv[0]);
    dv.Format = DXGI_FORMAT_D32_FLOAT_S8X24_UINT;
    ID3D12Device_CreateDepthStencilView(dev, d32, &dv, dsv[1]);
    D3D12_RECT right = { 32, 0, 64, 64 }, bottom = { 0, 40, 64, 64 };
    ID3D12GraphicsCommandList_ClearDepthStencilView(cl, dsv[0], D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0x11, 0, NULL);
    ID3D12GraphicsCommandList_ClearDepthStencilView(cl, dsv[0], D3D12_CLEAR_FLAG_DEPTH, 0.0f, 0, 1, &right);
    ID3D12GraphicsCommandList_ClearDepthStencilView(cl, dsv[0], D3D12_CLEAR_FLAG_STENCIL, 0.0f, 0xa5, 1, &bottom);
    ID3D12GraphicsCommandList_ClearDepthStencilView(cl, dsv[1], D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.3f, 0x42, 0, NULL);
    ID3D12GraphicsCommandList_ClearDepthStencilView(cl, dsv[1], D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.625f, 0x99, 1, &right);
    barrier(d24, D3D12_RESOURCE_STATE_DEPTH_WRITE, srv);
    barrier(d32, D3D12_RESOURCE_STATE_DEPTH_WRITE, srv);
    D3D12_DESCRIPTOR_HEAP_DESC sh = { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 16, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0 };
    ID3D12DescriptorHeap* vh = NULL;
    ID3D12Device_CreateDescriptorHeap(dev, &sh, &IID_ID3D12DescriptorHeap, (void**)&vh);
    D3D12_CPU_DESCRIPTOR_HANDLE c0 = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(vh);
    D3D12_GPU_DESCRIPTOR_HANDLE g0 = ID3D12DescriptorHeap_GetGPUDescriptorHandleForHeapStart(vh);
    D3D12_CPU_DESCRIPTOR_HANDLE ch[12];
    for (int i = 0; i < 12; i++) { ch[i] = c0; ch[i].ptr += (SIZE_T)i * srv_inc; }
    D3D12_SHADER_RESOURCE_VIEW_DESC sv;
    memset(&sv, 0, sizeof sv);
    sv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
    sv.Texture2DArray.MipLevels = 1;
    sv.Texture2DArray.FirstArraySlice = 1;
    sv.Texture2DArray.ArraySize = 3;
    ID3D12Device_CreateShaderResourceView(dev, arr, &sv, ch[0]);
    memset(&sv.Texture2DArray, 0, sizeof sv.Texture2DArray);
    sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
    sv.TextureCube.MipLevels = 1;
    ID3D12Device_CreateShaderResourceView(dev, cube, &sv, ch[1]);
    memset(&sv.TextureCube, 0, sizeof sv.TextureCube);
    sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE3D;
    sv.Texture3D.MipLevels = 1;
    ID3D12Device_CreateShaderResourceView(dev, vol, &sv, ch[2]);
    memset(&sv.Texture3D, 0, sizeof sv.Texture3D);
    sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    sv.Texture2D.MipLevels = 1;
    ID3D12Device_CreateShaderResourceView(dev, NULL, &sv, ch[3]);
    sv.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
    ID3D12Device_CreateShaderResourceView(dev, d24, &sv, ch[4]);
    sv.Format = DXGI_FORMAT_X24_TYPELESS_G8_UINT;
    sv.Texture2D.PlaneSlice = 1;
    ID3D12Device_CreateShaderResourceView(dev, d24, &sv, ch[5]);
    sv.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
    sv.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
    sv.Buffer.NumElements = 16;
    ID3D12Device_CreateShaderResourceView(dev, NULL, &sv, ch[6]);
    memset(&sv.Buffer, 0, sizeof sv.Buffer);
    sv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    sv.Texture2D.MostDetailedMip = 1;
    sv.Texture2D.MipLevels = 1;
    ID3D12Device_CreateShaderResourceView(dev, mip, &sv, ch[7]);
    sv.Texture2D.MostDetailedMip = 0;
    sv.Format = DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS;
    ID3D12Device_CreateShaderResourceView(dev, d32, &sv, ch[8]);
    sv.Format = DXGI_FORMAT_X32_TYPELESS_G8X24_UINT;
    sv.Texture2D.PlaneSlice = 1;
    ID3D12Device_CreateShaderResourceView(dev, d32, &sv, ch[9]);
    D3D12_DESCRIPTOR_RANGE rg = { D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 10, 0, 0, 0 };
    D3D12_ROOT_PARAMETER p[2];
    memset(p, 0, sizeof p);
    p[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    p[0].DescriptorTable.NumDescriptorRanges = 1;
    p[0].DescriptorTable.pDescriptorRanges = &rg;
    p[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    D3D12_STATIC_SAMPLER_DESC ss;
    memset(&ss, 0, sizeof ss);
    ss.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    ss.AddressU = ss.AddressV = ss.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    ss.MaxLOD = 1000;
    D3D12_ROOT_SIGNATURE_DESC rd = { 2, p, 1, &ss, 0 };
    ID3D12RootSignature* rs = root(&rd);
    ID3D12PipelineState* pso = compute(rs, cs_views_cso, cs_views_cso_len);
    ID3D12Resource* out = buffer(D3D12_HEAP_TYPE_DEFAULT, 16 * 10 * 16, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    ID3D12GraphicsCommandList_SetDescriptorHeaps(cl, 1, &vh);
    ID3D12GraphicsCommandList_SetComputeRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
    ID3D12GraphicsCommandList_SetComputeRootDescriptorTable(cl, 0, g0);
    ID3D12GraphicsCommandList_SetComputeRootUnorderedAccessView(cl, 1, ID3D12Resource_GetGPUVirtualAddress(out));
    ID3D12GraphicsCommandList_Dispatch(cl, 1, 1, 1);
    uav_barrier(out);
    dump_buf("views_srv", out, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, 16 * 10 * 16);
    ID3D12PipelineState_Release(pso);
    ID3D12RootSignature_Release(rs);
    ID3D12Resource* uvol = vtex(D3D12_RESOURCE_DIMENSION_TEXTURE3D, 4, 4, 4, 1, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_DEST, NULL);
    ID3D12Resource* umip = vtex(D3D12_RESOURCE_DIMENSION_TEXTURE2D, 8, 8, 2, 2, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_DEST, NULL);
    vfill(uvol, 1);
    vfill(umip, 4);
    barrier(uvol, srv, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    barrier(umip, srv, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    D3D12_UNORDERED_ACCESS_VIEW_DESC uv;
    memset(&uv, 0, sizeof uv);
    uv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    uv.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE3D;
    uv.Texture3D.WSize = 0xffffffffu;
    ID3D12Device_CreateUnorderedAccessView(dev, uvol, NULL, &uv, ch[10]);
    memset(&uv.Texture3D, 0, sizeof uv.Texture3D);
    uv.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2DARRAY;
    uv.Texture2DArray.MipSlice = 1;
    uv.Texture2DArray.FirstArraySlice = 1;
    uv.Texture2DArray.ArraySize = 1;
    ID3D12Device_CreateUnorderedAccessView(dev, umip, NULL, &uv, ch[11]);
    D3D12_DESCRIPTOR_RANGE ur = { D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 2, 0, 0, 0 };
    p[0].DescriptorTable.pDescriptorRanges = &ur;
    D3D12_ROOT_SIGNATURE_DESC ud = { 1, p, 0, NULL, 0 };
    rs = root(&ud);
    pso = compute(rs, cs_vol_cso, cs_vol_cso_len);
    D3D12_GPU_DESCRIPTOR_HANDLE g10 = g0;
    g10.ptr += (UINT64)10 * srv_inc;
    ID3D12GraphicsCommandList_SetDescriptorHeaps(cl, 1, &vh);
    ID3D12GraphicsCommandList_SetComputeRootSignature(cl, rs);
    ID3D12GraphicsCommandList_SetPipelineState(cl, pso);
    ID3D12GraphicsCommandList_SetComputeRootDescriptorTable(cl, 0, g10);
    ID3D12GraphicsCommandList_Dispatch(cl, 1, 1, 1);
    uav_barrier(NULL);
    vdump("views_uav_vol", uvol, 1, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    vdump("views_uav_mip", umip, 4, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    ID3D12PipelineState_Release(pso);
    ID3D12RootSignature_Release(rs);
    ID3D12Resource* rels[] = { arr, cube, vol, mip, d24, d32, out, uvol, umip };
    for (int i = 0; i < 9; i++) ID3D12Resource_Release(rels[i]);
    ID3D12DescriptorHeap_Release(dh);
    ID3D12DescriptorHeap_Release(vh);
}

static LONG WINAPI veh(EXCEPTION_POINTERS* e) {
    char m[128];
    HMODULE mod = NULL;
    char name[64] = "?";
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)e->ExceptionRecord->ExceptionAddress, &mod);
    if (mod) GetModuleFileNameA(mod, name, sizeof name);
    wsprintfA(m, "exception %x at %p in %s base %p", (UINT)e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress, name, mod);
    log_line(m);
    if (e->ExceptionRecord->ExceptionCode == 0xe06d7363 || e->ExceptionRecord->ExceptionCode == 0x406d1388 || e->ExceptionRecord->ExceptionCode < 0x80000000u) return EXCEPTION_CONTINUE_SEARCH;
    if (e->ExceptionRecord->ExceptionCode == 0xc0000005) { wsprintfA(m, "access %u addr %p", (UINT)e->ExceptionRecord->ExceptionInformation[0], (void*)e->ExceptionRecord->ExceptionInformation[1]); log_line(m); }
    ExitProcess(3);
    return 0;
}
void start(void) {
    DeleteFileA("d12t.log");
    AddVectoredExceptionHandler(1, veh);
    if (FAILED(D3D12CreateDevice(NULL, D3D_FEATURE_LEVEL_11_0, &IID_ID3D12Device, (void**)&dev))) { log_line("device failed"); ExitProcess(1); }
    D3D12_COMMAND_QUEUE_DESC qd = { D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 0 };
    ID3D12Device_CreateCommandQueue(dev, &qd, &IID_ID3D12CommandQueue, (void**)&q);
    ID3D12Device_CreateCommandAllocator(dev, D3D12_COMMAND_LIST_TYPE_DIRECT, &IID_ID3D12CommandAllocator, (void**)&alloc);
    ID3D12Device_CreateCommandList(dev, 0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc, NULL, &IID_ID3D12GraphicsCommandList, (void**)&cl);
    ID3D12Device_CreateFence(dev, 0, D3D12_FENCE_FLAG_NONE, &IID_ID3D12Fence, (void**)&fence);
    fev = CreateEventA(NULL, FALSE, FALSE, NULL);
    D3D12_DESCRIPTOR_HEAP_DESC hd = { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 16, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0 };
    ID3D12Device_CreateDescriptorHeap(dev, &hd, &IID_ID3D12DescriptorHeap, (void**)&srv_heap);
    srv_inc = ID3D12Device_GetDescriptorHandleIncrementSize(dev, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    t_info();
    t_copy();
    t_texcopy();
    t_clear();
    t_cs_root();
    t_cs_table();
    t_cs_tex();
    t_triangle();
    t_texture();
    t_depth();
    t_stencil();
    t_blend();
    t_instanced();
    t_msaa();
    t_array();
    t_atomic();
    t_typed();
    t_shared();
    t_indirect_draw();
    t_indirect_multi();
    t_queries();
    t_bundle();
    t_renderpass();
    t_stream();
    t_mips();
    t_bc1();
    t_bindless();
    t_gs();
    t_tess();
    t_placed();
    t_wave();
    t_views();
    t_swap();
    t_device_extra();
    t_serialize();
    log_line("done");
    ExitProcess(0);
}
