#define COBJMACROS
#define WIDL_C_INLINE_WRAPPERS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include "shaders.h"

void* memset(void* d, int c, size_t n) { unsigned char* p = d; while (n--) *p++ = (unsigned char)c; return d; }
void* memcpy(void* d, const void* s, size_t n) { unsigned char* p = d; const unsigned char* q = s; while (n--) *p++ = *q++; return d; }
int memcmp(const void* a, const void* b, size_t n) { const unsigned char *p = a, *q = b; for (; n; n--, p++, q++) if (*p != *q) return *p - *q; return 0; }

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
    I("gpu signal waited %d value %u", WaitForSingleObject(e, 5000) == WAIT_OBJECT_0, (UINT)ID3D12Fence_GetCompletedValue(f2));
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

void start(void) {
    DeleteFileA("d12t.log");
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
    log_line("done");
    ExitProcess(0);
}
