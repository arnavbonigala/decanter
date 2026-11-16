#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include "shaders.h"

void* memset(void* d, int c, size_t n) { unsigned char* p = d; while (n--) *p++ = (unsigned char)c; return d; }
void* memcpy(void* d, const void* s, size_t n) { unsigned char* p = d; const unsigned char* q = s; while (n--) *p++ = *q++; return d; }
int memcmp(const void* a, const void* b, size_t n) { const unsigned char *p = a, *q = b; for (; n; n--, p++, q++) if (*p != *q) return *p - *q; return 0; }

static ID3D11Device* dev;
static ID3D11DeviceContext* ctx;
static ID3D11Texture2D* rt;
static ID3D11RenderTargetView* rtv;
static ID3D11Texture2D* ds;
static ID3D11DepthStencilView* dsv;
enum { W = 64, H = 64 };

static void log_line(const char* s) {
    DWORD n;
    HANDLE f = CreateFileA("d3dt.log", FILE_APPEND_DATA, 0, NULL, OPEN_ALWAYS, 0, NULL);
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

static void dump_sub(const char* name, ID3D11Texture2D* src, UINT sub, UINT bpp) {
    D3D11_TEXTURE2D_DESC d;
    ID3D11Texture2D_GetDesc(src, &d);
    UINT mip = d.MipLevels ? sub % d.MipLevels : 0;
    d.Width = d.Width >> mip ? d.Width >> mip : 1; d.Height = d.Height >> mip ? d.Height >> mip : 1;
    d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; d.MiscFlags = 0; d.MipLevels = 1; d.ArraySize = 1;
    d.SampleDesc.Count = 1; d.SampleDesc.Quality = 0;
    ID3D11Texture2D* st;
    if (FAILED(ID3D11Device_CreateTexture2D(dev, &d, NULL, &st))) { log_line("staging failed"); return; }
    ID3D11DeviceContext_CopySubresourceRegion(ctx, (ID3D11Resource*)st, 0, 0, 0, 0, (ID3D11Resource*)src, sub, NULL);
    D3D11_MAPPED_SUBRESOURCE m;
    static unsigned char px[W * H * 16];
    if (SUCCEEDED(ID3D11DeviceContext_Map(ctx, (ID3D11Resource*)st, 0, D3D11_MAP_READ, 0, &m))) {
        for (UINT y = 0; y < d.Height; y++) memcpy(px + y * d.Width * bpp, (char*)m.pData + y * m.RowPitch, d.Width * bpp);
        ID3D11DeviceContext_Unmap(ctx, (ID3D11Resource*)st, 0);
        save(name, px, d.Width * d.Height * bpp);
    }
    ID3D11Texture2D_Release(st);
}
static void dump_tex(const char* name, ID3D11Texture2D* src) { dump_sub(name, src, 0, 4); }

static void dump_buf(const char* name, ID3D11Buffer* src, UINT size) {
    D3D11_BUFFER_DESC d = { size, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0, 0 };
    ID3D11Buffer* st;
    if (FAILED(ID3D11Device_CreateBuffer(dev, &d, NULL, &st))) { log_line("staging buf failed"); return; }
    ID3D11DeviceContext_CopyResource(ctx, (ID3D11Resource*)st, (ID3D11Resource*)src);
    D3D11_MAPPED_SUBRESOURCE m;
    if (SUCCEEDED(ID3D11DeviceContext_Map(ctx, (ID3D11Resource*)st, 0, D3D11_MAP_READ, 0, &m))) {
        save(name, m.pData, size);
        ID3D11DeviceContext_Unmap(ctx, (ID3D11Resource*)st, 0);
    }
    ID3D11Buffer_Release(st);
}

static ID3D11Buffer* make_buf(UINT bind, const void* data, UINT size) {
    D3D11_BUFFER_DESC d = { size, D3D11_USAGE_DEFAULT, bind, 0, 0, 0 };
    D3D11_SUBRESOURCE_DATA s = { data, 0, 0 };
    ID3D11Buffer* b = NULL;
    ID3D11Device_CreateBuffer(dev, &d, data ? &s : NULL, &b);
    return b;
}

static void begin(float r, float g, float b) {
    float c[4] = { r, g, b, 1 };
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_ClearRenderTargetView(ctx, rtv, c);
    ID3D11DeviceContext_ClearDepthStencilView(ctx, dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 1, &rtv, dsv);
    D3D11_VIEWPORT vp = { 0, 0, W, H, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(ctx, 1, &vp);
}

#define VS(n) ID3D11VertexShader* n = NULL; ID3D11Device_CreateVertexShader(dev, n##_dxbc, n##_dxbc_len, NULL, &n)
#define PS(n) ID3D11PixelShader* n = NULL; ID3D11Device_CreatePixelShader(dev, n##_dxbc, n##_dxbc_len, NULL, &n)

typedef struct { float x, y, r, g, b, a; } V2;
static const D3D11_INPUT_ELEMENT_DESC el_color[] = {
    { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0 },
};

static void draw_color(const V2* v, UINT n, D3D11_PRIMITIVE_TOPOLOGY topo) {
    VS(vs_color); PS(ps_color);
    ID3D11InputLayout* il;
    ID3D11Device_CreateInputLayout(dev, el_color, 2, vs_color_dxbc, vs_color_dxbc_len, &il);
    ID3D11Buffer* vb = make_buf(D3D11_BIND_VERTEX_BUFFER, v, n * sizeof *v);
    UINT stride = sizeof *v, off = 0;
    ID3D11DeviceContext_IASetInputLayout(ctx, il);
    ID3D11DeviceContext_IASetVertexBuffers(ctx, 0, 1, &vb, &stride, &off);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, topo);
    ID3D11DeviceContext_VSSetShader(ctx, vs_color, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, ps_color, NULL, 0);
    ID3D11DeviceContext_Draw(ctx, n, 0);
    ID3D11Buffer_Release(vb); ID3D11InputLayout_Release(il);
    ID3D11VertexShader_Release(vs_color); ID3D11PixelShader_Release(ps_color);
}

static void t_clear(void) { begin(0.2f, 0.4f, 0.6f); dump_tex("clear", rt); }

static void t_triangle(void) {
    V2 v[3] = { { 0, 0.9f, 1, 0, 0, 1 }, { 0.9f, -0.9f, 0, 1, 0, 1 }, { -0.9f, -0.9f, 0, 0, 1, 1 } };
    begin(0, 0, 0);
    draw_color(v, 3, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    dump_tex("triangle", rt);
}

static void t_blend(void) {
    D3D11_BLEND_DESC bd = { 0 };
    bd.RenderTarget[0].BlendEnable = TRUE;
    bd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA; bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA; bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE; bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO; bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    ID3D11BlendState* bs;
    ID3D11Device_CreateBlendState(dev, &bd, &bs);
    begin(0, 0, 1);
    float f[4] = { 0 };
    ID3D11DeviceContext_OMSetBlendState(ctx, bs, f, 0xffffffff);
    V2 v[4] = { { -0.8f, 0.8f, 1, 0, 0, 0.5f }, { 0.8f, 0.8f, 1, 0, 0, 0.5f }, { -0.8f, -0.8f, 1, 1, 0, 0.25f }, { 0.8f, -0.8f, 1, 1, 0, 0.25f } };
    draw_color(v, 4, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    dump_tex("blend", rt);
    ID3D11BlendState_Release(bs);
}

static void t_depth(void) {
    typedef struct { float x, y, z, r, g, b, a; } V3;
    static const D3D11_INPUT_ELEMENT_DESC el[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    V3 v[12] = {
        { -0.8f, 0.8f, 0.3f, 0, 1, 0, 1 }, { 0.3f, 0.8f, 0.3f, 0, 1, 0, 1 }, { -0.8f, -0.3f, 0.3f, 0, 1, 0, 1 },
        { 0.3f, 0.8f, 0.3f, 0, 1, 0, 1 }, { 0.3f, -0.3f, 0.3f, 0, 1, 0, 1 }, { -0.8f, -0.3f, 0.3f, 0, 1, 0, 1 },
        { -0.3f, 0.3f, 0.7f, 1, 0, 0, 1 }, { 0.8f, 0.3f, 0.1f, 1, 0, 0, 1 }, { -0.3f, -0.8f, 0.7f, 1, 0, 0, 1 },
        { 0.8f, 0.3f, 0.1f, 1, 0, 0, 1 }, { 0.8f, -0.8f, 0.1f, 1, 0, 0, 1 }, { -0.3f, -0.8f, 0.7f, 1, 0, 0, 1 },
    };
    VS(vs_depth); PS(ps_color);
    ID3D11InputLayout* il;
    ID3D11Device_CreateInputLayout(dev, el, 2, vs_depth_dxbc, vs_depth_dxbc_len, &il);
    ID3D11Buffer* vb = make_buf(D3D11_BIND_VERTEX_BUFFER, v, sizeof v);
    D3D11_DEPTH_STENCIL_DESC dd = { TRUE, D3D11_DEPTH_WRITE_MASK_ALL, D3D11_COMPARISON_LESS };
    ID3D11DepthStencilState* dss;
    ID3D11Device_CreateDepthStencilState(dev, &dd, &dss);
    begin(0, 0, 0);
    UINT stride = sizeof *v, off = 0;
    ID3D11DeviceContext_OMSetDepthStencilState(ctx, dss, 0);
    ID3D11DeviceContext_IASetInputLayout(ctx, il);
    ID3D11DeviceContext_IASetVertexBuffers(ctx, 0, 1, &vb, &stride, &off);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(ctx, vs_depth, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, ps_color, NULL, 0);
    ID3D11DeviceContext_Draw(ctx, 12, 0);
    dump_tex("depth", rt);
    ID3D11DepthStencilState_Release(dss); ID3D11Buffer_Release(vb); ID3D11InputLayout_Release(il);
}

static ID3D11Texture2D* checker(UINT size, UINT mips, ID3D11ShaderResourceView** srv) {
    static unsigned int px[64 * 64];
    D3D11_TEXTURE2D_DESC td = { size, size, mips, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                D3D11_BIND_SHADER_RESOURCE | (mips != 1 ? D3D11_BIND_RENDER_TARGET : 0), 0, mips != 1 ? D3D11_RESOURCE_MISC_GENERATE_MIPS : 0 };
    for (UINT y = 0; y < size; y++) for (UINT x = 0; x < size; x++) px[y * size + x] = ((x ^ y) & 1) ? 0xff2080ffu : 0xffffff00u;
    ID3D11Texture2D* t = NULL;
    if (mips == 1) {
        D3D11_SUBRESOURCE_DATA s = { px, size * 4, 0 };
        ID3D11Device_CreateTexture2D(dev, &td, &s, &t);
    } else {
        ID3D11Device_CreateTexture2D(dev, &td, NULL, &t);
        ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource*)t, 0, NULL, px, size * 4, 0);
    }
    ID3D11Device_CreateShaderResourceView(dev, (ID3D11Resource*)t, NULL, srv);
    return t;
}

static ID3D11SamplerState* sampler(D3D11_FILTER f) {
    D3D11_SAMPLER_DESC sd = { f, D3D11_TEXTURE_ADDRESS_WRAP, D3D11_TEXTURE_ADDRESS_WRAP, D3D11_TEXTURE_ADDRESS_WRAP, 0, 1, D3D11_COMPARISON_NEVER, { 0 }, 0, D3D11_FLOAT32_MAX };
    ID3D11SamplerState* s = NULL;
    ID3D11Device_CreateSamplerState(dev, &sd, &s);
    return s;
}

static void fullscreen(void* ps) {
    VS(vs_full);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(ctx, vs_full, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, (ID3D11PixelShader*)ps, NULL, 0);
    ID3D11DeviceContext_Draw(ctx, 3, 0);
    ID3D11VertexShader_Release(vs_full);
}

static void t_texture(void) {
    ID3D11ShaderResourceView* srv;
    ID3D11Texture2D* t = checker(4, 1, &srv);
    PS(ps_tex);
    begin(0, 0, 0);
    ID3D11SamplerState* sp = sampler(D3D11_FILTER_MIN_MAG_MIP_POINT);
    ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &srv);
    ID3D11DeviceContext_PSSetSamplers(ctx, 0, 1, &sp);
    fullscreen(ps_tex);
    dump_tex("texture_point", rt);
    ID3D11SamplerState* sl = sampler(D3D11_FILTER_MIN_MAG_MIP_LINEAR);
    ID3D11DeviceContext_PSSetSamplers(ctx, 0, 1, &sl);
    fullscreen(ps_tex);
    dump_tex("texture_linear", rt);
    ID3D11SamplerState_Release(sp); ID3D11SamplerState_Release(sl); ID3D11PixelShader_Release(ps_tex);
    ID3D11ShaderResourceView_Release(srv); ID3D11Texture2D_Release(t);
}

static void t_mips(void) {
    ID3D11ShaderResourceView* srv;
    ID3D11Texture2D* t = checker(64, 0, &srv);
    ID3D11DeviceContext_GenerateMips(ctx, srv);
    PS(ps_lod);
    float cbd[4] = { 3, 0, 0, 0 };
    ID3D11Buffer* cb;
    D3D11_BUFFER_DESC bd = { 16, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
    D3D11_SUBRESOURCE_DATA s = { cbd, 0, 0 };
    ID3D11Device_CreateBuffer(dev, &bd, &s, &cb);
    begin(0, 0, 0);
    ID3D11SamplerState* sp = sampler(D3D11_FILTER_MIN_MAG_MIP_POINT);
    ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &srv);
    ID3D11DeviceContext_PSSetSamplers(ctx, 0, 1, &sp);
    ID3D11DeviceContext_PSSetConstantBuffers(ctx, 0, 1, &cb);
    fullscreen(ps_lod);
    dump_tex("mips", rt);
    ID3D11Buffer_Release(cb); ID3D11SamplerState_Release(sp); ID3D11PixelShader_Release(ps_lod);
    ID3D11ShaderResourceView_Release(srv); ID3D11Texture2D_Release(t);
}

static void t_cbuffer(void) {
    float cbd[8] = { 1, 0.5f, 0.25f, 1, 0.1f, 0.1f, 0, 0 };
    D3D11_BUFFER_DESC bd = { 32, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 };
    ID3D11Buffer* cb;
    ID3D11Device_CreateBuffer(dev, &bd, NULL, &cb);
    D3D11_MAPPED_SUBRESOURCE m;
    ID3D11DeviceContext_Map(ctx, (ID3D11Resource*)cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m);
    memcpy(m.pData, cbd, sizeof cbd);
    ID3D11DeviceContext_Unmap(ctx, (ID3D11Resource*)cb, 0);
    PS(ps_cb);
    begin(0, 0, 0);
    ID3D11DeviceContext_PSSetConstantBuffers(ctx, 0, 1, &cb);
    fullscreen(ps_cb);
    dump_tex("cbuffer", rt);
    ID3D11Buffer_Release(cb); ID3D11PixelShader_Release(ps_cb);
}

static void t_scissor(void) {
    D3D11_RASTERIZER_DESC rd = { D3D11_FILL_SOLID, D3D11_CULL_NONE, FALSE, 0, 0, 0, TRUE, TRUE, FALSE, FALSE };
    ID3D11RasterizerState* rs;
    ID3D11Device_CreateRasterizerState(dev, &rd, &rs);
    begin(0.1f, 0.1f, 0.1f);
    ID3D11DeviceContext_RSSetState(ctx, rs);
    D3D11_RECT r = { 10, 20, 50, 40 };
    ID3D11DeviceContext_RSSetScissorRects(ctx, 1, &r);
    D3D11_VIEWPORT vp = { 8, 8, 48, 48, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(ctx, 1, &vp);
    V2 v[3] = { { -1, 1, 1, 1, 1, 1 }, { 3, 1, 1, 1, 1, 1 }, { -1, -3, 1, 1, 1, 1 } };
    draw_color(v, 3, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    dump_tex("scissor", rt);
    ID3D11RasterizerState_Release(rs);
}

static void t_instanced(void) {
    static const D3D11_INPUT_ELEMENT_DESC el[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "INSTOFS", 0, DXGI_FORMAT_R32G32_FLOAT, 1, 0, D3D11_INPUT_PER_INSTANCE_DATA, 1 },
    };
    V2 v[4] = { { -0.2f, 0.2f, 1, 0, 0, 1 }, { 0.2f, 0.2f, 0, 1, 0, 1 }, { -0.2f, -0.2f, 0, 0, 1, 1 }, { 0.2f, -0.2f, 1, 1, 1, 1 } };
    float ofs[8] = { -0.6f, -0.6f, 0.6f, -0.6f, -0.6f, 0.6f, 0.6f, 0.6f };
    unsigned short idx[6] = { 0, 1, 2, 2, 1, 3 };
    VS(vs_inst); PS(ps_color);
    ID3D11InputLayout* il;
    ID3D11Device_CreateInputLayout(dev, el, 3, vs_inst_dxbc, vs_inst_dxbc_len, &il);
    ID3D11Buffer* vb[2] = { make_buf(D3D11_BIND_VERTEX_BUFFER, v, sizeof v), make_buf(D3D11_BIND_VERTEX_BUFFER, ofs, sizeof ofs) };
    ID3D11Buffer* ib = make_buf(D3D11_BIND_INDEX_BUFFER, idx, sizeof idx);
    UINT strides[2] = { sizeof *v, 8 }, offs[2] = { 0, 0 };
    begin(0, 0, 0);
    ID3D11DeviceContext_IASetInputLayout(ctx, il);
    ID3D11DeviceContext_IASetVertexBuffers(ctx, 0, 2, vb, strides, offs);
    ID3D11DeviceContext_IASetIndexBuffer(ctx, ib, DXGI_FORMAT_R16_UINT, 0);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(ctx, vs_inst, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, ps_color, NULL, 0);
    ID3D11DeviceContext_DrawIndexedInstanced(ctx, 6, 3, 0, 0, 1);
    dump_tex("instanced", rt);
    ID3D11Buffer_Release(vb[0]); ID3D11Buffer_Release(vb[1]); ID3D11Buffer_Release(ib); ID3D11InputLayout_Release(il);
}

static void t_cs_tex(void) {
    D3D11_TEXTURE2D_DESC td = { W, H, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_UNORDERED_ACCESS, 0, 0 };
    ID3D11Texture2D* t = NULL;
    ID3D11UnorderedAccessView* uav = NULL;
    ID3D11ComputeShader* cs = NULL;
    ID3D11Device_CreateTexture2D(dev, &td, NULL, &t);
    ID3D11Device_CreateUnorderedAccessView(dev, (ID3D11Resource*)t, NULL, &uav);
    ID3D11Device_CreateComputeShader(dev, cs_tex_dxbc, cs_tex_dxbc_len, NULL, &cs);
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_CSSetShader(ctx, cs, NULL, 0);
    ID3D11DeviceContext_CSSetUnorderedAccessViews(ctx, 0, 1, &uav, NULL);
    ID3D11DeviceContext_Dispatch(ctx, W / 8, H / 8, 1);
    dump_tex("cs_texture", t);
    ID3D11ComputeShader_Release(cs); ID3D11UnorderedAccessView_Release(uav); ID3D11Texture2D_Release(t);
}

static void t_cs_buf(void) {
    D3D11_BUFFER_DESC bd = { 256 * 4, D3D11_USAGE_DEFAULT, D3D11_BIND_UNORDERED_ACCESS, 0, D3D11_RESOURCE_MISC_BUFFER_STRUCTURED, 4 };
    ID3D11Buffer* b = NULL;
    ID3D11UnorderedAccessView* uav = NULL;
    ID3D11ComputeShader* cs = NULL;
    ID3D11Device_CreateBuffer(dev, &bd, NULL, &b);
    ID3D11Device_CreateUnorderedAccessView(dev, (ID3D11Resource*)b, NULL, &uav);
    ID3D11Device_CreateComputeShader(dev, cs_buf_dxbc, cs_buf_dxbc_len, NULL, &cs);
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_CSSetShader(ctx, cs, NULL, 0);
    ID3D11DeviceContext_CSSetUnorderedAccessViews(ctx, 0, 1, &uav, NULL);
    ID3D11DeviceContext_Dispatch(ctx, 4, 1, 1);
    dump_buf("cs_buffer", b, 256 * 4);
    ID3D11ComputeShader_Release(cs); ID3D11UnorderedAccessView_Release(uav); ID3D11Buffer_Release(b);
}

static void t_geometry(void) {
    V2 v[2] = { { -0.5f, 0.5f, 1, 0.5f, 0, 1 }, { 0.5f, -0.5f, 0, 0.5f, 1, 1 } };
    VS(vs_point); PS(ps_color);
    ID3D11GeometryShader* gs = NULL;
    ID3D11Device_CreateGeometryShader(dev, gs_quad_dxbc, gs_quad_dxbc_len, NULL, &gs);
    ID3D11InputLayout* il;
    ID3D11Device_CreateInputLayout(dev, el_color, 2, vs_point_dxbc, vs_point_dxbc_len, &il);
    ID3D11Buffer* vb = make_buf(D3D11_BIND_VERTEX_BUFFER, v, sizeof v);
    UINT stride = sizeof *v, off = 0;
    begin(0, 0, 0);
    ID3D11DeviceContext_IASetInputLayout(ctx, il);
    ID3D11DeviceContext_IASetVertexBuffers(ctx, 0, 1, &vb, &stride, &off);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_POINTLIST);
    ID3D11DeviceContext_VSSetShader(ctx, vs_point, NULL, 0);
    ID3D11DeviceContext_GSSetShader(ctx, gs, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, ps_color, NULL, 0);
    ID3D11DeviceContext_Draw(ctx, 2, 0);
    dump_tex("geometry", rt);
    ID3D11GeometryShader_Release(gs); ID3D11Buffer_Release(vb); ID3D11InputLayout_Release(il);
}

static void t_msaa(void) {
    D3D11_TEXTURE2D_DESC td = { W, H, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 4, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0 };
    ID3D11Texture2D* ms = NULL;
    ID3D11RenderTargetView* msrtv = NULL;
    ID3D11Device_CreateTexture2D(dev, &td, NULL, &ms);
    ID3D11Device_CreateRenderTargetView(dev, (ID3D11Resource*)ms, NULL, &msrtv);
    float c[4] = { 0, 0, 0, 1 };
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_ClearRenderTargetView(ctx, msrtv, c);
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 1, &msrtv, NULL);
    D3D11_VIEWPORT vp = { 0, 0, W, H, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(ctx, 1, &vp);
    V2 v[3] = { { -0.9f, 0.9f, 1, 1, 1, 1 }, { 0.9f, 0.3f, 1, 1, 1, 1 }, { -0.3f, -0.9f, 1, 1, 1, 1 } };
    draw_color(v, 3, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_ResolveSubresource(ctx, (ID3D11Resource*)rt, 0, (ID3D11Resource*)ms, 0, DXGI_FORMAT_R8G8B8A8_UNORM);
    dump_tex("msaa_resolve", rt);
    ID3D11RenderTargetView_Release(msrtv); ID3D11Texture2D_Release(ms);
}

static ID3D11Texture2D* make_rt(DXGI_FORMAT f, UINT bind, UINT array, ID3D11RenderTargetView** v) {
    D3D11_TEXTURE2D_DESC td = { W, H, 1, array, f, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET | bind, 0, 0 };
    ID3D11Texture2D* t = NULL;
    ID3D11Device_CreateTexture2D(dev, &td, NULL, &t);
    if (v) ID3D11Device_CreateRenderTargetView(dev, (ID3D11Resource*)t, NULL, v);
    return t;
}

static void bind_target(ID3D11RenderTargetView* v) {
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 1, &v, NULL);
    D3D11_VIEWPORT vp = { 0, 0, W, H, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(ctx, 1, &vp);
}

static ID3D11ShaderResourceView* buf_srv(const void* data, UINT size, UINT stride, DXGI_FORMAT f, UINT n) {
    D3D11_BUFFER_DESC bd = { size, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, stride ? D3D11_RESOURCE_MISC_BUFFER_STRUCTURED : 0, stride };
    D3D11_SUBRESOURCE_DATA s = { data, 0, 0 };
    ID3D11Buffer* b = NULL;
    ID3D11Device_CreateBuffer(dev, &bd, &s, &b);
    D3D11_SHADER_RESOURCE_VIEW_DESC sd = { 0 };
    sd.Format = f; sd.ViewDimension = D3D11_SRV_DIMENSION_BUFFER; sd.Buffer.FirstElement = 0; sd.Buffer.NumElements = n;
    ID3D11ShaderResourceView* v = NULL;
    ID3D11Device_CreateShaderResourceView(dev, (ID3D11Resource*)b, &sd, &v);
    ID3D11Buffer_Release(b);
    return v;
}

static void t_sbuf(void) {
    float c[8][4] = { { 1, 0, 0, 1 }, { 0, 1, 0, 1 }, { 0, 0, 1, 1 }, { 1, 1, 0, 1 }, { 0, 1, 1, 1 }, { 1, 0, 1, 1 }, { 1, 1, 1, 1 }, { 0.5f, 0.5f, 0.5f, 1 } };
    ID3D11ShaderResourceView* v = buf_srv(c, sizeof c, 16, DXGI_FORMAT_UNKNOWN, 8);
    PS(ps_sbuf);
    begin(0, 0, 0);
    ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &v);
    fullscreen(ps_sbuf);
    dump_tex("structured_srv", rt);
    ID3D11PixelShader_Release(ps_sbuf); ID3D11ShaderResourceView_Release(v);
}

static void t_pull(void) {
    float p[3][4] = { { 0, 0.8f, 1, 0 }, { 0.8f, -0.8f, 0, 1 }, { -0.8f, -0.8f, 0.5f, 0.5f } };
    ID3D11ShaderResourceView* v = buf_srv(p, sizeof p, 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 3);
    VS(vs_pull); PS(ps_color);
    begin(0, 0, 0);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShaderResources(ctx, 0, 1, &v);
    ID3D11DeviceContext_VSSetShader(ctx, vs_pull, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, ps_color, NULL, 0);
    ID3D11DeviceContext_Draw(ctx, 3, 0);
    dump_tex("vertex_pull", rt);
    ID3D11VertexShader_Release(vs_pull); ID3D11PixelShader_Release(ps_color); ID3D11ShaderResourceView_Release(v);
}

static void t_ps_uav(void) {
    D3D11_TEXTURE2D_DESC td = { W, H, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_UNORDERED_ACCESS, 0, 0 };
    ID3D11Texture2D* t = NULL;
    ID3D11UnorderedAccessView* u = NULL;
    ID3D11Device_CreateTexture2D(dev, &td, NULL, &t);
    ID3D11Device_CreateUnorderedAccessView(dev, (ID3D11Resource*)t, NULL, &u);
    PS(ps_uav);
    begin(0, 0, 0);
    ID3D11DeviceContext_OMSetRenderTargetsAndUnorderedAccessViews(ctx, 1, &rtv, NULL, 1, 1, &u, NULL);
    fullscreen(ps_uav);
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 0, NULL, NULL);
    dump_tex("ps_uav_target", rt);
    dump_tex("ps_uav_written", t);
    ID3D11PixelShader_Release(ps_uav); ID3D11UnorderedAccessView_Release(u); ID3D11Texture2D_Release(t);
}

static ID3D11Buffer* raw_uav_buf(UINT size, ID3D11UnorderedAccessView** u, UINT misc) {
    static unsigned int zero[64];
    D3D11_BUFFER_DESC bd = { size, D3D11_USAGE_DEFAULT, D3D11_BIND_UNORDERED_ACCESS, 0, D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS | misc, 0 };
    D3D11_SUBRESOURCE_DATA s = { zero, 0, 0 };
    ID3D11Buffer* b = NULL;
    ID3D11Device_CreateBuffer(dev, &bd, &s, &b);
    D3D11_UNORDERED_ACCESS_VIEW_DESC ud = { 0 };
    ud.Format = DXGI_FORMAT_R32_TYPELESS; ud.ViewDimension = D3D11_UAV_DIMENSION_BUFFER; ud.Buffer.NumElements = size / 4; ud.Buffer.Flags = D3D11_BUFFER_UAV_FLAG_RAW;
    ID3D11Device_CreateUnorderedAccessView(dev, (ID3D11Resource*)b, &ud, u);
    return b;
}

static void t_atomic(void) {
    ID3D11UnorderedAccessView* u = NULL;
    ID3D11Buffer* b = raw_uav_buf(64, &u, 0);
    ID3D11ComputeShader* cs = NULL;
    ID3D11Device_CreateComputeShader(dev, cs_atomic_dxbc, cs_atomic_dxbc_len, NULL, &cs);
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_CSSetShader(ctx, cs, NULL, 0);
    ID3D11DeviceContext_CSSetUnorderedAccessViews(ctx, 0, 1, &u, NULL);
    ID3D11DeviceContext_Dispatch(ctx, 4, 1, 1);
    dump_buf("atomics", b, 64);
    ID3D11ComputeShader_Release(cs); ID3D11UnorderedAccessView_Release(u); ID3D11Buffer_Release(b);
}

static void t_indirect(void) {
    unsigned int args[8] = { 3, 1, 0, 0, 2, 1, 1, 0 };
    D3D11_BUFFER_DESC bd = { sizeof args, D3D11_USAGE_DEFAULT, 0, 0, D3D11_RESOURCE_MISC_DRAWINDIRECT_ARGS, 0 };
    D3D11_SUBRESOURCE_DATA s = { args, 0, 0 };
    ID3D11Buffer* ab = NULL;
    ID3D11Device_CreateBuffer(dev, &bd, &s, &ab);
    V2 v[3] = { { 0, 0.9f, 1, 1, 0, 1 }, { 0.9f, -0.9f, 0, 1, 1, 1 }, { -0.9f, -0.9f, 1, 0, 1, 1 } };
    VS(vs_color); PS(ps_color);
    ID3D11InputLayout* il;
    ID3D11Device_CreateInputLayout(dev, el_color, 2, vs_color_dxbc, vs_color_dxbc_len, &il);
    ID3D11Buffer* vb = make_buf(D3D11_BIND_VERTEX_BUFFER, v, sizeof v);
    UINT stride = sizeof *v, off = 0;
    begin(0, 0, 0);
    ID3D11DeviceContext_IASetInputLayout(ctx, il);
    ID3D11DeviceContext_IASetVertexBuffers(ctx, 0, 1, &vb, &stride, &off);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(ctx, vs_color, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, ps_color, NULL, 0);
    ID3D11DeviceContext_DrawInstancedIndirect(ctx, ab, 0);
    dump_tex("draw_indirect", rt);
    ID3D11UnorderedAccessView* u = NULL;
    ID3D11Buffer* b = raw_uav_buf(256 * 4, &u, 0);
    ID3D11ComputeShader* cs = NULL;
    ID3D11Device_CreateComputeShader(dev, cs_buf_dxbc, cs_buf_dxbc_len, NULL, &cs);
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_CSSetShader(ctx, cs, NULL, 0);
    ID3D11DeviceContext_CSSetUnorderedAccessViews(ctx, 0, 1, &u, NULL);
    ID3D11DeviceContext_DispatchIndirect(ctx, ab, 16);
    dump_buf("dispatch_indirect", b, 256 * 4);
    ID3D11ComputeShader_Release(cs); ID3D11UnorderedAccessView_Release(u); ID3D11Buffer_Release(b);
    ID3D11Buffer_Release(ab); ID3D11Buffer_Release(vb); ID3D11InputLayout_Release(il);
}

static void t_array(void) {
    static unsigned int px[4][16];
    unsigned int cols[4] = { 0xff0000ffu, 0xff00ff00u, 0xffff0000u, 0xff00ffffu };
    D3D11_SUBRESOURCE_DATA s[4];
    for (int k = 0; k < 4; k++) { for (int i = 0; i < 16; i++) px[k][i] = cols[k]; s[k].pSysMem = px[k]; s[k].SysMemPitch = 16; s[k].SysMemSlicePitch = 0; }
    D3D11_TEXTURE2D_DESC td = { 4, 4, 1, 4, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    ID3D11Texture2D* t = NULL;
    ID3D11ShaderResourceView* v = NULL;
    ID3D11Device_CreateTexture2D(dev, &td, s, &t);
    ID3D11Device_CreateShaderResourceView(dev, (ID3D11Resource*)t, NULL, &v);
    PS(ps_array);
    ID3D11SamplerState* sp = sampler(D3D11_FILTER_MIN_MAG_MIP_POINT);
    begin(0, 0, 0);
    ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &v);
    ID3D11DeviceContext_PSSetSamplers(ctx, 0, 1, &sp);
    fullscreen(ps_array);
    dump_tex("texture_array", rt);
    ID3D11SamplerState_Release(sp); ID3D11PixelShader_Release(ps_array); ID3D11ShaderResourceView_Release(v); ID3D11Texture2D_Release(t);
}

static void t_layer(void) {
    ID3D11RenderTargetView* v = NULL;
    ID3D11Texture2D* t = make_rt(DXGI_FORMAT_R8G8B8A8_UNORM, 0, 4, &v);
    float c[4] = { 0.1f, 0.1f, 0.1f, 1 };
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_ClearRenderTargetView(ctx, v, c);
    bind_target(v);
    V2 tri[3] = { { 0, 0.9f, 1, 0, 0, 1 }, { 0.9f, -0.9f, 0, 1, 0, 1 }, { -0.9f, -0.9f, 0, 0, 1, 1 } };
    VS(vs_layer); PS(ps_layer);
    ID3D11InputLayout* il;
    ID3D11Device_CreateInputLayout(dev, el_color, 2, vs_layer_dxbc, vs_layer_dxbc_len, &il);
    ID3D11Buffer* vb = make_buf(D3D11_BIND_VERTEX_BUFFER, tri, sizeof tri);
    UINT stride = sizeof *tri, off = 0;
    ID3D11DeviceContext_IASetInputLayout(ctx, il);
    ID3D11DeviceContext_IASetVertexBuffers(ctx, 0, 1, &vb, &stride, &off);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(ctx, vs_layer, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, ps_layer, NULL, 0);
    ID3D11DeviceContext_Draw(ctx, 3, 0);
    dump_sub("rt_layer0", t, 0, 4);
    dump_sub("rt_layer2", t, 2, 4);
    ID3D11Buffer_Release(vb); ID3D11InputLayout_Release(il); ID3D11RenderTargetView_Release(v); ID3D11Texture2D_Release(t);
}

static void t_cube(void) {
    static unsigned int px[6][16];
    unsigned int cols[6] = { 0xff0000ffu, 0xff00ff00u, 0xffff0000u, 0xff00ffffu, 0xffff00ffu, 0xffffff00u };
    D3D11_SUBRESOURCE_DATA s[6];
    for (int k = 0; k < 6; k++) { for (int i = 0; i < 16; i++) px[k][i] = cols[k]; s[k].pSysMem = px[k]; s[k].SysMemPitch = 16; s[k].SysMemSlicePitch = 0; }
    D3D11_TEXTURE2D_DESC td = { 4, 4, 1, 6, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, D3D11_RESOURCE_MISC_TEXTURECUBE };
    ID3D11Texture2D* t = NULL;
    ID3D11ShaderResourceView* v = NULL;
    ID3D11Device_CreateTexture2D(dev, &td, s, &t);
    ID3D11Device_CreateShaderResourceView(dev, (ID3D11Resource*)t, NULL, &v);
    PS(ps_cube);
    ID3D11SamplerState* sp = sampler(D3D11_FILTER_MIN_MAG_MIP_POINT);
    begin(0, 0, 0);
    ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &v);
    ID3D11DeviceContext_PSSetSamplers(ctx, 0, 1, &sp);
    fullscreen(ps_cube);
    dump_tex("cubemap", rt);
    ID3D11SamplerState_Release(sp); ID3D11PixelShader_Release(ps_cube); ID3D11ShaderResourceView_Release(v); ID3D11Texture2D_Release(t);
}

static void t_stencil(void) {
    D3D11_DEPTH_STENCIL_DESC mark = { FALSE, D3D11_DEPTH_WRITE_MASK_ZERO, D3D11_COMPARISON_ALWAYS, TRUE, 0xff, 0xff,
        { D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_REPLACE, D3D11_COMPARISON_ALWAYS },
        { D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_REPLACE, D3D11_COMPARISON_ALWAYS } };
    D3D11_DEPTH_STENCIL_DESC test = mark;
    test.FrontFace.StencilPassOp = test.BackFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
    test.FrontFace.StencilFunc = test.BackFace.StencilFunc = D3D11_COMPARISON_EQUAL;
    ID3D11DepthStencilState *a, *b;
    ID3D11Device_CreateDepthStencilState(dev, &mark, &a);
    ID3D11Device_CreateDepthStencilState(dev, &test, &b);
    D3D11_BLEND_DESC bd = { 0 };
    bd.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE; bd.RenderTarget[0].DestBlend = D3D11_BLEND_ZERO; bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE; bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO; bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    ID3D11BlendState* nowrite;
    ID3D11Device_CreateBlendState(dev, &bd, &nowrite);
    begin(0, 0, 0.3f);
    float f[4] = { 0 };
    ID3D11DeviceContext_OMSetBlendState(ctx, nowrite, f, 0xffffffff);
    ID3D11DeviceContext_OMSetDepthStencilState(ctx, a, 1);
    V2 q[3] = { { -0.5f, 0.7f, 1, 1, 1, 1 }, { 0.7f, -0.5f, 1, 1, 1, 1 }, { -0.5f, -0.5f, 1, 1, 1, 1 } };
    draw_color(q, 3, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_OMSetBlendState(ctx, NULL, f, 0xffffffff);
    ID3D11DeviceContext_OMSetDepthStencilState(ctx, b, 1);
    V2 full[3] = { { -1, 1, 1, 0.5f, 0, 1 }, { 3, 1, 1, 0.5f, 0, 1 }, { -1, -3, 1, 0.5f, 0, 1 } };
    draw_color(full, 3, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    dump_tex("stencil", rt);
    ID3D11DepthStencilState_Release(a); ID3D11DepthStencilState_Release(b); ID3D11BlendState_Release(nowrite);
}

static void t_mrt(void) {
    ID3D11RenderTargetView* v2 = NULL;
    ID3D11Texture2D* t2 = make_rt(DXGI_FORMAT_R8G8B8A8_UNORM, 0, 1, &v2);
    PS(ps_mrt);
    begin(0, 0, 0);
    ID3D11RenderTargetView* both[2] = { rtv, v2 };
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 2, both, NULL);
    fullscreen(ps_mrt);
    dump_tex("mrt0", rt);
    dump_tex("mrt1", t2);
    ID3D11PixelShader_Release(ps_mrt); ID3D11RenderTargetView_Release(v2); ID3D11Texture2D_Release(t2);
}

static void t_shadow(void) {
    D3D11_TEXTURE2D_DESC td = { W, H, 1, 1, DXGI_FORMAT_R24G8_TYPELESS, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    ID3D11Texture2D* t = NULL;
    ID3D11DepthStencilView* d = NULL;
    ID3D11ShaderResourceView* v = NULL;
    ID3D11Device_CreateTexture2D(dev, &td, NULL, &t);
    D3D11_DEPTH_STENCIL_VIEW_DESC dd = { DXGI_FORMAT_D24_UNORM_S8_UINT, D3D11_DSV_DIMENSION_TEXTURE2D, 0 };
    ID3D11Device_CreateDepthStencilView(dev, (ID3D11Resource*)t, &dd, &d);
    D3D11_SHADER_RESOURCE_VIEW_DESC sd = { 0 };
    sd.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS; sd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D; sd.Texture2D.MipLevels = 1;
    ID3D11Device_CreateShaderResourceView(dev, (ID3D11Resource*)t, &sd, &v);
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_ClearDepthStencilView(ctx, d, D3D11_CLEAR_DEPTH, 1.0f, 0);
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 0, NULL, d);
    D3D11_VIEWPORT vp = { 0, 0, W, H, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(ctx, 1, &vp);
    D3D11_DEPTH_STENCIL_DESC dsd = { TRUE, D3D11_DEPTH_WRITE_MASK_ALL, D3D11_COMPARISON_LESS };
    ID3D11DepthStencilState* dss;
    ID3D11Device_CreateDepthStencilState(dev, &dsd, &dss);
    ID3D11DeviceContext_OMSetDepthStencilState(ctx, dss, 0);
    typedef struct { float x, y, z, r, g, b, a; } V3;
    static const D3D11_INPUT_ELEMENT_DESC el[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    V3 tri[3] = { { -1, 1, 0.2f, 0, 0, 0, 1 }, { 0.6f, 1, 0.8f, 0, 0, 0, 1 }, { -1, -1, 0.2f, 0, 0, 0, 1 } };
    VS(vs_depth);
    ID3D11InputLayout* il;
    ID3D11Device_CreateInputLayout(dev, el, 2, vs_depth_dxbc, vs_depth_dxbc_len, &il);
    ID3D11Buffer* vb = make_buf(D3D11_BIND_VERTEX_BUFFER, tri, sizeof tri);
    UINT stride = sizeof *tri, off = 0;
    ID3D11DeviceContext_IASetInputLayout(ctx, il);
    ID3D11DeviceContext_IASetVertexBuffers(ctx, 0, 1, &vb, &stride, &off);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(ctx, vs_depth, NULL, 0);
    ID3D11DeviceContext_Draw(ctx, 3, 0);
    D3D11_SAMPLER_DESC smd = { D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT, D3D11_TEXTURE_ADDRESS_CLAMP, D3D11_TEXTURE_ADDRESS_CLAMP, D3D11_TEXTURE_ADDRESS_CLAMP, 0, 1, D3D11_COMPARISON_LESS_EQUAL, { 0 }, 0, D3D11_FLOAT32_MAX };
    ID3D11SamplerState* cs = NULL;
    ID3D11Device_CreateSamplerState(dev, &smd, &cs);
    PS(ps_shadow);
    begin(0, 0, 0);
    ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &v);
    ID3D11DeviceContext_PSSetSamplers(ctx, 0, 1, &cs);
    fullscreen(ps_shadow);
    dump_tex("shadow_compare", rt);
    ID3D11PixelShader_Release(ps_shadow); ID3D11SamplerState_Release(cs); ID3D11Buffer_Release(vb); ID3D11InputLayout_Release(il);
    ID3D11DepthStencilState_Release(dss); ID3D11ShaderResourceView_Release(v); ID3D11DepthStencilView_Release(d); ID3D11Texture2D_Release(t);
}

static void t_clear_uav(void) {
    D3D11_TEXTURE2D_DESC td = { W, H, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_UNORDERED_ACCESS, 0, 0 };
    ID3D11Texture2D* t = NULL;
    ID3D11UnorderedAccessView* u = NULL;
    ID3D11Device_CreateTexture2D(dev, &td, NULL, &t);
    ID3D11Device_CreateUnorderedAccessView(dev, (ID3D11Resource*)t, NULL, &u);
    float cf[4] = { 0.25f, 0.5f, 0.75f, 1 };
    ID3D11DeviceContext_ClearUnorderedAccessViewFloat(ctx, u, cf);
    dump_tex("clear_uav_float", t);
    ID3D11UnorderedAccessView* bu = NULL;
    ID3D11Buffer* b = raw_uav_buf(64, &bu, 0);
    UINT cu[4] = { 0xdeadbeefu, 1, 2, 3 };
    ID3D11DeviceContext_ClearUnorderedAccessViewUint(ctx, bu, cu);
    dump_buf("clear_uav_uint", b, 64);
    ID3D11UnorderedAccessView_Release(bu); ID3D11Buffer_Release(b); ID3D11UnorderedAccessView_Release(u); ID3D11Texture2D_Release(t);
}

static void t_update_box(void) {
    static unsigned int red[16 * 16], green[64 * 64];
    for (int i = 0; i < 16 * 16; i++) red[i] = 0xff0000ffu;
    for (int i = 0; i < 64 * 64; i++) green[i] = 0xff00ff00u;
    begin(0, 0, 0);
    D3D11_BOX b = { 8, 8, 0, 24, 24, 1 };
    ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource*)rt, 0, &b, red, 16 * 4, 0);
    D3D11_TEXTURE2D_DESC td = { W, H, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    D3D11_SUBRESOURCE_DATA s = { green, W * 4, 0 };
    ID3D11Texture2D* g = NULL;
    ID3D11Device_CreateTexture2D(dev, &td, &s, &g);
    D3D11_BOX sb = { 0, 0, 0, 20, 10, 1 };
    ID3D11DeviceContext_CopySubresourceRegion(ctx, (ID3D11Resource*)rt, 0, 36, 40, 0, (ID3D11Resource*)g, 0, &sb);
    dump_tex("update_copy_box", rt);
    ID3D11Texture2D_Release(g);
}

static void t_formats(void) {
    static const struct { const char* name; DXGI_FORMAT f; UINT bpp; } fmts[] = {
        { "fmt_rgba16f", DXGI_FORMAT_R16G16B16A16_FLOAT, 8 }, { "fmt_r11g11b10", DXGI_FORMAT_R11G11B10_FLOAT, 4 },
        { "fmt_rgb10a2", DXGI_FORMAT_R10G10B10A2_UNORM, 4 }, { "fmt_bgra8", DXGI_FORMAT_B8G8R8A8_UNORM, 4 },
        { "fmt_rgba8_srgb", DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, 4 }, { "fmt_r32f", DXGI_FORMAT_R32_FLOAT, 4 },
        { "fmt_r8", DXGI_FORMAT_R8_UNORM, 1 }, { "fmt_rg16f", DXGI_FORMAT_R16G16_FLOAT, 4 },
    };
    PS(ps_grad);
    for (int k = 0; k < 8; k++) {
        ID3D11RenderTargetView* v = NULL;
        ID3D11Texture2D* t = make_rt(fmts[k].f, 0, 1, &v);
        float c[4] = { 0, 0, 0, 0 };
        ID3D11DeviceContext_ClearState(ctx);
        ID3D11DeviceContext_ClearRenderTargetView(ctx, v, c);
        bind_target(v);
        fullscreen(ps_grad);
        dump_sub(fmts[k].name, t, 0, fmts[k].bpp);
        ID3D11RenderTargetView_Release(v); ID3D11Texture2D_Release(t);
    }
    ID3D11PixelShader_Release(ps_grad);
}

static void t_bc1(void) {
    static const unsigned short blocks[4][4] = {
        { 0xF800, 0x001F, 0x1B1B, 0x1B1B }, { 0x07E0, 0xF81F, 0xE4E4, 0xE4E4 },
        { 0xFFE0, 0x0000, 0x5555, 0xAAAA }, { 0x001F, 0x07FF, 0x0F0F, 0xF0F0 } };
    D3D11_TEXTURE2D_DESC td = { 8, 8, 1, 1, DXGI_FORMAT_BC1_UNORM, { 1, 0 }, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    D3D11_SUBRESOURCE_DATA s = { blocks, 16, 0 };
    ID3D11Texture2D* t = NULL;
    ID3D11ShaderResourceView* v = NULL;
    ID3D11Device_CreateTexture2D(dev, &td, &s, &t);
    ID3D11Device_CreateShaderResourceView(dev, (ID3D11Resource*)t, NULL, &v);
    PS(ps_tex);
    ID3D11SamplerState* sp = sampler(D3D11_FILTER_MIN_MAG_MIP_POINT);
    begin(0, 0, 0);
    ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &v);
    ID3D11DeviceContext_PSSetSamplers(ctx, 0, 1, &sp);
    fullscreen(ps_tex);
    dump_tex("bc1", rt);
    ID3D11SamplerState_Release(sp); ID3D11PixelShader_Release(ps_tex); ID3D11ShaderResourceView_Release(v); ID3D11Texture2D_Release(t);
}

static void t_gather(void) {
    ID3D11ShaderResourceView* srv;
    ID3D11Texture2D* t = checker(4, 1, &srv);
    PS(ps_gather);
    ID3D11SamplerState* sp = sampler(D3D11_FILTER_MIN_MAG_MIP_POINT);
    begin(0, 0, 0);
    ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &srv);
    ID3D11DeviceContext_PSSetSamplers(ctx, 0, 1, &sp);
    fullscreen(ps_gather);
    dump_tex("gather", rt);
    ID3D11SamplerState_Release(sp); ID3D11PixelShader_Release(ps_gather); ID3D11ShaderResourceView_Release(srv); ID3D11Texture2D_Release(t);
}

static void t_query(void) {
    D3D11_QUERY_DESC qd = { D3D11_QUERY_OCCLUSION, 0 };
    ID3D11Query* q = NULL;
    ID3D11Device_CreateQuery(dev, &qd, &q);
    begin(0, 0, 0);
    ID3D11DeviceContext_Begin(ctx, (ID3D11Asynchronous*)q);
    V2 v[3] = { { 0, 0.9f, 1, 0, 0, 1 }, { 0.9f, -0.9f, 0, 1, 0, 1 }, { -0.9f, -0.9f, 0, 0, 1, 1 } };
    draw_color(v, 3, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_End(ctx, (ID3D11Asynchronous*)q);
    UINT64 n = 0;
    int tries = 0;
    while (ID3D11DeviceContext_GetData(ctx, (ID3D11Asynchronous*)q, &n, sizeof n, 0) != S_OK && tries++ < 100000) Sleep(0);
    save("occlusion_query", &n, sizeof n);
    ID3D11Query_Release(q);
}

static void t_ids(void) {
    V2 v[6] = { { -0.5f, 0.5f, 0, 0, 0, 1 }, { 0.5f, 0.5f, 0, 0, 0, 1 }, { -0.5f, -0.5f, 0, 0, 0, 1 },
                { 0.5f, 0.5f, 0, 0, 0, 1 }, { 0.5f, -0.5f, 0, 0, 0, 1 }, { -0.5f, -0.5f, 0, 0, 0, 1 } };
    VS(vs_iid); PS(ps_iid);
    ID3D11InputLayout* il;
    ID3D11Device_CreateInputLayout(dev, el_color, 2, vs_iid_dxbc, vs_iid_dxbc_len, &il);
    ID3D11Buffer* vb = make_buf(D3D11_BIND_VERTEX_BUFFER, v, sizeof v);
    UINT stride = sizeof *v, off = 0;
    begin(0, 0, 0);
    ID3D11DeviceContext_IASetInputLayout(ctx, il);
    ID3D11DeviceContext_IASetVertexBuffers(ctx, 0, 1, &vb, &stride, &off);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(ctx, vs_iid, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, ps_iid, NULL, 0);
    ID3D11DeviceContext_DrawInstanced(ctx, 6, 2, 0, 0);
    dump_tex("instance_primitive_id", rt);
    ID3D11Buffer_Release(vb); ID3D11InputLayout_Release(il);
}

static void t_discard(void) {
    PS(ps_discard);
    begin(0, 0, 0.5f);
    fullscreen(ps_discard);
    dump_tex("discard", rt);
    ID3D11PixelShader_Release(ps_discard);
}

static void t_3d(void) {
    static unsigned int px[4 * 4 * 4];
    for (int z = 0; z < 4; z++) for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) px[(z * 4 + y) * 4 + x] = 0xff000000u | ((z * 80) << 16) | ((y * 80) << 8) | (x * 80);
    D3D11_TEXTURE3D_DESC td = { 4, 4, 4, 1, DXGI_FORMAT_R8G8B8A8_UNORM, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    D3D11_SUBRESOURCE_DATA s = { px, 16, 64 };
    ID3D11Texture3D* t = NULL;
    ID3D11ShaderResourceView* v = NULL;
    ID3D11Device_CreateTexture3D(dev, &td, &s, &t);
    ID3D11Device_CreateShaderResourceView(dev, (ID3D11Resource*)t, NULL, &v);
    PS(ps_3d);
    ID3D11SamplerState* sp = sampler(D3D11_FILTER_MIN_MAG_MIP_POINT);
    begin(0, 0, 0);
    ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &v);
    ID3D11DeviceContext_PSSetSamplers(ctx, 0, 1, &sp);
    fullscreen(ps_3d);
    dump_tex("texture_3d", rt);
    ID3D11SamplerState_Release(sp); ID3D11PixelShader_Release(ps_3d); ID3D11ShaderResourceView_Release(v); ID3D11Texture3D_Release(t);
}

static void t_msload(void) {
    D3D11_TEXTURE2D_DESC td = { W, H, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 4, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    ID3D11Texture2D* ms = NULL;
    ID3D11RenderTargetView* mrtv = NULL;
    ID3D11ShaderResourceView* msrv = NULL;
    ID3D11Device_CreateTexture2D(dev, &td, NULL, &ms);
    ID3D11Device_CreateRenderTargetView(dev, (ID3D11Resource*)ms, NULL, &mrtv);
    ID3D11Device_CreateShaderResourceView(dev, (ID3D11Resource*)ms, NULL, &msrv);
    float c[4] = { 0, 0, 0, 1 };
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_ClearRenderTargetView(ctx, mrtv, c);
    bind_target(mrtv);
    V2 v[3] = { { -0.9f, 0.9f, 1, 1, 1, 1 }, { 0.9f, 0.3f, 1, 1, 1, 1 }, { -0.3f, -0.9f, 1, 1, 1, 1 } };
    draw_color(v, 3, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    PS(ps_msload);
    begin(0, 0, 0);
    ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &msrv);
    fullscreen(ps_msload);
    dump_tex("msaa_load_sample2", rt);
    ID3D11PixelShader_Release(ps_msload); ID3D11ShaderResourceView_Release(msrv); ID3D11RenderTargetView_Release(mrtv); ID3D11Texture2D_Release(ms);
}

static void t_addr(void) {
    ID3D11ShaderResourceView* srv;
    ID3D11Texture2D* t = checker(4, 1, &srv);
    PS(ps_addr);
    static const struct { const char* name; D3D11_TEXTURE_ADDRESS_MODE m; float b; } modes[] = {
        { "addr_border_black", D3D11_TEXTURE_ADDRESS_BORDER, 0 }, { "addr_border_white", D3D11_TEXTURE_ADDRESS_BORDER, 1 },
        { "addr_mirror", D3D11_TEXTURE_ADDRESS_MIRROR, 0 }, { "addr_clamp", D3D11_TEXTURE_ADDRESS_CLAMP, 0 }, { "addr_mirror_once", D3D11_TEXTURE_ADDRESS_MIRROR_ONCE, 0 } };
    for (int k = 0; k < 5; k++) {
        D3D11_SAMPLER_DESC sd = { D3D11_FILTER_MIN_MAG_MIP_POINT, modes[k].m, modes[k].m, modes[k].m, 0, 1, D3D11_COMPARISON_NEVER, { modes[k].b, modes[k].b, modes[k].b, modes[k].b }, 0, D3D11_FLOAT32_MAX };
        ID3D11SamplerState* sp = NULL;
        ID3D11Device_CreateSamplerState(dev, &sd, &sp);
        begin(0.2f, 0.2f, 0.2f);
        ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &srv);
        ID3D11DeviceContext_PSSetSamplers(ctx, 0, 1, &sp);
        fullscreen(ps_addr);
        dump_tex(modes[k].name, rt);
        ID3D11SamplerState_Release(sp);
    }
    ID3D11PixelShader_Release(ps_addr); ID3D11ShaderResourceView_Release(srv); ID3D11Texture2D_Release(t);
}

static void depth_scene(ID3D11DepthStencilView* d, ID3D11RasterizerState* rs) {
    typedef struct { float x, y, z, r, g, b, a; } V3;
    static const D3D11_INPUT_ELEMENT_DESC el[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    V3 v[9] = {
        { -0.9f, 0.9f, 0.25f, 0, 1, 0, 1 }, { 0.6f, 0.9f, 0.25f, 0, 1, 0, 1 }, { -0.9f, -0.6f, 0.75f, 0, 1, 0, 1 },
        { -0.6f, 0.6f, 0.9f, 1, 0, 0, 1 }, { 0.9f, 0.6f, 0.1f, 1, 0, 0, 1 }, { 0.9f, -0.9f, 0.5f, 1, 0, 0, 1 },
        { -0.8f, -0.2f, 1.5f, 0, 0, 1, 1 }, { 0.2f, -0.2f, 1.5f, 0, 0, 1, 1 }, { -0.3f, -0.9f, 1.5f, 0, 0, 1, 1 },
    };
    VS(vs_depth); PS(ps_color);
    ID3D11InputLayout* il;
    ID3D11Device_CreateInputLayout(dev, el, 2, vs_depth_dxbc, vs_depth_dxbc_len, &il);
    ID3D11Buffer* vb = make_buf(D3D11_BIND_VERTEX_BUFFER, v, sizeof v);
    D3D11_DEPTH_STENCIL_DESC dd = { TRUE, D3D11_DEPTH_WRITE_MASK_ALL, D3D11_COMPARISON_LESS };
    ID3D11DepthStencilState* dss;
    ID3D11Device_CreateDepthStencilState(dev, &dd, &dss);
    float c[4] = { 0, 0, 0, 1 };
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_ClearRenderTargetView(ctx, rtv, c);
    ID3D11DeviceContext_ClearDepthStencilView(ctx, d, D3D11_CLEAR_DEPTH, 1.0f, 0);
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 1, &rtv, d);
    D3D11_VIEWPORT vp = { 0, 0, W, H, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(ctx, 1, &vp);
    ID3D11DeviceContext_RSSetState(ctx, rs);
    UINT stride = sizeof *v, off = 0;
    ID3D11DeviceContext_OMSetDepthStencilState(ctx, dss, 0);
    ID3D11DeviceContext_IASetInputLayout(ctx, il);
    ID3D11DeviceContext_IASetVertexBuffers(ctx, 0, 1, &vb, &stride, &off);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(ctx, vs_depth, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, ps_color, NULL, 0);
    ID3D11DeviceContext_Draw(ctx, 9, 0);
    ID3D11DepthStencilState_Release(dss); ID3D11Buffer_Release(vb); ID3D11InputLayout_Release(il);
    ID3D11VertexShader_Release(vs_depth); ID3D11PixelShader_Release(ps_color);
}

static void t_depth_formats(void) {
    static const struct { const char* name; const char* dname; DXGI_FORMAT f; UINT bpp; } fm[] = {
        { "depth_d32", "depth_d32_values", DXGI_FORMAT_D32_FLOAT, 4 }, { "depth_d16", "depth_d16_values", DXGI_FORMAT_D16_UNORM, 2 } };
    for (int k = 0; k < 2; k++) {
        D3D11_TEXTURE2D_DESC td = { W, H, 1, 1, fm[k].f, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_DEPTH_STENCIL, 0, 0 };
        ID3D11Texture2D* t = NULL;
        ID3D11DepthStencilView* d = NULL;
        ID3D11Device_CreateTexture2D(dev, &td, NULL, &t);
        ID3D11Device_CreateDepthStencilView(dev, (ID3D11Resource*)t, NULL, &d);
        depth_scene(d, NULL);
        dump_tex(fm[k].name, rt);
        dump_sub(fm[k].dname, t, 0, fm[k].bpp);
        ID3D11DepthStencilView_Release(d); ID3D11Texture2D_Release(t);
    }
}

static void t_raster(void) {
    static const struct { const char* name; D3D11_FILL_MODE fill; D3D11_CULL_MODE cull; BOOL ccw; BOOL clip; } rs[] = {
        { "raster_cull_back", D3D11_FILL_SOLID, D3D11_CULL_BACK, FALSE, TRUE }, { "raster_cull_front_ccw", D3D11_FILL_SOLID, D3D11_CULL_FRONT, TRUE, TRUE },
        { "raster_noclip", D3D11_FILL_SOLID, D3D11_CULL_NONE, FALSE, FALSE }, { "raster_wireframe", D3D11_FILL_WIREFRAME, D3D11_CULL_NONE, FALSE, TRUE } };
    for (int k = 0; k < 4; k++) {
        D3D11_RASTERIZER_DESC rd = { rs[k].fill, rs[k].cull, rs[k].ccw, 0, 0, 0, rs[k].clip, FALSE, FALSE, FALSE };
        ID3D11RasterizerState* r = NULL;
        ID3D11Device_CreateRasterizerState(dev, &rd, &r);
        depth_scene(dsv, r);
        dump_tex(rs[k].name, rt);
        ID3D11RasterizerState_Release(r);
    }
}

static ID3D11BlendState* blend_state(BOOL indep, D3D11_BLEND s0, D3D11_BLEND d0, D3D11_BLEND_OP op0, D3D11_BLEND s1, D3D11_BLEND d1, D3D11_BLEND_OP op1, UINT8 mask0) {
    D3D11_BLEND_DESC bd = { 0 };
    bd.IndependentBlendEnable = indep;
    for (int i = 0; i < 2; i++) {
        D3D11_RENDER_TARGET_BLEND_DESC* r = &bd.RenderTarget[i];
        r->BlendEnable = TRUE;
        r->SrcBlend = i ? s1 : s0; r->DestBlend = i ? d1 : d0; r->BlendOp = i ? op1 : op0;
        r->SrcBlendAlpha = D3D11_BLEND_ONE; r->DestBlendAlpha = D3D11_BLEND_ZERO; r->BlendOpAlpha = D3D11_BLEND_OP_ADD;
        r->RenderTargetWriteMask = i ? 0xf : mask0;
    }
    ID3D11BlendState* b = NULL;
    ID3D11Device_CreateBlendState(dev, &bd, &b);
    return b;
}

static void t_blend2(void) {
    ID3D11RenderTargetView* v2 = NULL;
    ID3D11Texture2D* t2 = make_rt(DXGI_FORMAT_R8G8B8A8_UNORM, 0, 1, &v2);
    PS(ps_mrt); PS(ps_dual); PS(ps_cb);
    float cb[8] = { 0.75f, 0.5f, 0.25f, 1, 0, 0, 0, 0 };
    ID3D11Buffer* cbuf = NULL;
    D3D11_BUFFER_DESC bdesc = { 32, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
    D3D11_SUBRESOURCE_DATA sd = { cb, 0, 0 };
    ID3D11Device_CreateBuffer(dev, &bdesc, &sd, &cbuf);
    ID3D11BlendState* ind = blend_state(TRUE, D3D11_BLEND_ONE, D3D11_BLEND_ONE, D3D11_BLEND_OP_ADD, D3D11_BLEND_DEST_COLOR, D3D11_BLEND_ZERO, D3D11_BLEND_OP_ADD, 0x5);
    float f[4] = { 0.5f, 0.25f, 0.75f, 1 }, c[4] = { 0.25f, 0.25f, 0.5f, 1 };
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_ClearRenderTargetView(ctx, rtv, c);
    ID3D11DeviceContext_ClearRenderTargetView(ctx, v2, c);
    ID3D11RenderTargetView* both[2] = { rtv, v2 };
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 2, both, NULL);
    D3D11_VIEWPORT vp = { 0, 0, W, H, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(ctx, 1, &vp);
    ID3D11DeviceContext_OMSetBlendState(ctx, ind, f, 0xffffffff);
    fullscreen(ps_mrt);
    dump_tex("blend_independent0", rt);
    dump_tex("blend_independent1", t2);
    ID3D11BlendState* dual = blend_state(FALSE, D3D11_BLEND_SRC1_COLOR, D3D11_BLEND_INV_SRC1_COLOR, D3D11_BLEND_OP_ADD, D3D11_BLEND_ONE, D3D11_BLEND_ZERO, D3D11_BLEND_OP_ADD, 0xf);
    begin(0.1f, 0.6f, 0.9f);
    ID3D11DeviceContext_OMSetBlendState(ctx, dual, f, 0xffffffff);
    fullscreen(ps_dual);
    dump_tex("blend_dual_source", rt);
    ID3D11BlendState* mx = blend_state(FALSE, D3D11_BLEND_ONE, D3D11_BLEND_ONE, D3D11_BLEND_OP_MAX, D3D11_BLEND_ONE, D3D11_BLEND_ZERO, D3D11_BLEND_OP_ADD, 0xf);
    begin(0.5f, 0.5f, 0.5f);
    ID3D11DeviceContext_OMSetBlendState(ctx, mx, f, 0xffffffff);
    ID3D11DeviceContext_PSSetConstantBuffers(ctx, 0, 1, &cbuf);
    fullscreen(ps_cb);
    dump_tex("blend_max", rt);
    ID3D11BlendState* fac = blend_state(FALSE, D3D11_BLEND_BLEND_FACTOR, D3D11_BLEND_INV_BLEND_FACTOR, D3D11_BLEND_OP_ADD, D3D11_BLEND_ONE, D3D11_BLEND_ZERO, D3D11_BLEND_OP_ADD, 0xf);
    begin(0.0f, 0.0f, 1.0f);
    ID3D11DeviceContext_OMSetBlendState(ctx, fac, f, 0xffffffff);
    ID3D11DeviceContext_PSSetConstantBuffers(ctx, 0, 1, &cbuf);
    fullscreen(ps_cb);
    dump_tex("blend_factor", rt);
    ID3D11BlendState_Release(ind); ID3D11BlendState_Release(dual); ID3D11BlendState_Release(mx); ID3D11BlendState_Release(fac);
    ID3D11Buffer_Release(cbuf); ID3D11PixelShader_Release(ps_mrt); ID3D11PixelShader_Release(ps_dual); ID3D11PixelShader_Release(ps_cb);
    ID3D11RenderTargetView_Release(v2); ID3D11Texture2D_Release(t2);
}

static void t_nooverwrite(void) {
    D3D11_BUFFER_DESC bd = { 9 * sizeof(V2), D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 };
    ID3D11Buffer* vb = NULL;
    ID3D11Device_CreateBuffer(dev, &bd, NULL, &vb);
    VS(vs_color); PS(ps_color);
    ID3D11InputLayout* il;
    ID3D11Device_CreateInputLayout(dev, el_color, 2, vs_color_dxbc, vs_color_dxbc_len, &il);
    begin(0, 0, 0);
    UINT stride = sizeof(V2), off = 0;
    ID3D11DeviceContext_IASetInputLayout(ctx, il);
    ID3D11DeviceContext_IASetVertexBuffers(ctx, 0, 1, &vb, &stride, &off);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(ctx, vs_color, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, ps_color, NULL, 0);
    for (int k = 0; k < 3; k++) {
        D3D11_MAPPED_SUBRESOURCE m;
        ID3D11DeviceContext_Map(ctx, (ID3D11Resource*)vb, 0, k ? D3D11_MAP_WRITE_NO_OVERWRITE : D3D11_MAP_WRITE_DISCARD, 0, &m);
        V2* v = (V2*)m.pData + 3 * k;
        float x = -0.9f + 0.6f * k;
        V2 tri[3] = { { x, 0.8f, 1, k == 1, k == 2, 1 }, { x + 0.5f, -0.8f, k == 0, 1, k == 1, 1 }, { x, -0.8f, k == 2, 0, 1, 1 } };
        memcpy(v, tri, sizeof tri);
        ID3D11DeviceContext_Unmap(ctx, (ID3D11Resource*)vb, 0);
        ID3D11DeviceContext_Draw(ctx, 3, 3 * k);
    }
    dump_tex("map_no_overwrite", rt);
    ID3D11Buffer_Release(vb); ID3D11InputLayout_Release(il); ID3D11VertexShader_Release(vs_color); ID3D11PixelShader_Release(ps_color);
}

static void t_viewports(void) {
    VS(vs_vp); PS(ps_vp);
    ID3D11InputLayout* il;
    ID3D11Device_CreateInputLayout(dev, el_color, 2, vs_vp_dxbc, vs_vp_dxbc_len, &il);
    V2 v[3] = { { 0, 0.9f, 1, 0, 0, 1 }, { 0.9f, -0.9f, 0, 1, 0, 1 }, { -0.9f, -0.9f, 0, 0, 1, 1 } };
    ID3D11Buffer* vb = make_buf(D3D11_BIND_VERTEX_BUFFER, v, sizeof v);
    begin(0, 0, 0);
    D3D11_VIEWPORT vps[2] = { { 0, 0, 32, 64, 0, 1 }, { 32, 16, 32, 32, 0, 1 } };
    ID3D11DeviceContext_RSSetViewports(ctx, 2, vps);
    UINT stride = sizeof *v, off = 0;
    ID3D11DeviceContext_IASetInputLayout(ctx, il);
    ID3D11DeviceContext_IASetVertexBuffers(ctx, 0, 1, &vb, &stride, &off);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(ctx, vs_vp, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, ps_vp, NULL, 0);
    ID3D11DeviceContext_DrawInstanced(ctx, 3, 2, 0, 0);
    dump_tex("viewport_array", rt);
    ID3D11Buffer_Release(vb); ID3D11InputLayout_Release(il); ID3D11VertexShader_Release(vs_vp); ID3D11PixelShader_Release(ps_vp);
}

static void t_append(void) {
    D3D11_BUFFER_DESC bd = { 64 * 4, D3D11_USAGE_DEFAULT, D3D11_BIND_UNORDERED_ACCESS, 0, D3D11_RESOURCE_MISC_BUFFER_STRUCTURED, 4 };
    ID3D11Buffer* b = NULL;
    ID3D11Device_CreateBuffer(dev, &bd, NULL, &b);
    D3D11_UNORDERED_ACCESS_VIEW_DESC ud = { 0 };
    ud.Format = DXGI_FORMAT_UNKNOWN; ud.ViewDimension = D3D11_UAV_DIMENSION_BUFFER; ud.Buffer.NumElements = 64; ud.Buffer.Flags = D3D11_BUFFER_UAV_FLAG_APPEND;
    ID3D11UnorderedAccessView* u = NULL;
    ID3D11Device_CreateUnorderedAccessView(dev, (ID3D11Resource*)b, &ud, &u);
    ID3D11ComputeShader* cs = NULL;
    ID3D11Device_CreateComputeShader(dev, cs_append_dxbc, cs_append_dxbc_len, NULL, &cs);
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_CSSetShader(ctx, cs, NULL, 0);
    UINT zero = 0;
    ID3D11DeviceContext_CSSetUnorderedAccessViews(ctx, 0, 1, &u, &zero);
    ID3D11DeviceContext_Dispatch(ctx, 2, 1, 1);
    static const UINT zeros[4] = { 0 };
    D3D11_BUFFER_DESC cd = { 16, D3D11_USAGE_DEFAULT, 0, 0, 0, 0 };
    D3D11_SUBRESOURCE_DATA cz = { zeros, 0, 0 };
    ID3D11Buffer* cnt = NULL;
    ID3D11Device_CreateBuffer(dev, &cd, &cz, &cnt);
    ID3D11DeviceContext_CopyStructureCount(ctx, cnt, 4, u);
    dump_buf("append_count", cnt, 16);
    ID3D11Buffer_Release(cnt); ID3D11ComputeShader_Release(cs); ID3D11UnorderedAccessView_Release(u); ID3D11Buffer_Release(b);
}

static void t_rmw(void) {
    static float init[W * H];
    for (int i = 0; i < W * H; i++) init[i] = (i % 7) * 0.125f;
    D3D11_TEXTURE2D_DESC td = { W, H, 1, 1, DXGI_FORMAT_R32_FLOAT, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_UNORDERED_ACCESS, 0, 0 };
    D3D11_SUBRESOURCE_DATA s = { init, W * 4, 0 };
    ID3D11Texture2D* t = NULL;
    ID3D11UnorderedAccessView* u = NULL;
    ID3D11Device_CreateTexture2D(dev, &td, &s, &t);
    ID3D11Device_CreateUnorderedAccessView(dev, (ID3D11Resource*)t, NULL, &u);
    ID3D11ComputeShader* cs = NULL;
    ID3D11Device_CreateComputeShader(dev, cs_rmw_dxbc, cs_rmw_dxbc_len, NULL, &cs);
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_CSSetShader(ctx, cs, NULL, 0);
    ID3D11DeviceContext_CSSetUnorderedAccessViews(ctx, 0, 1, &u, NULL);
    ID3D11DeviceContext_Dispatch(ctx, W / 8, H / 8, 1);
    dump_sub("uav_typed_rmw", t, 0, 4);
    ID3D11ComputeShader_Release(cs); ID3D11UnorderedAccessView_Release(u); ID3D11Texture2D_Release(t);
}

static void t_deferred(void) {
    ID3D11DeviceContext* dc = NULL;
    if (FAILED(ID3D11Device_CreateDeferredContext(dev, 0, &dc))) { log_line("no deferred"); return; }
    VS(vs_color); PS(ps_color);
    ID3D11InputLayout* il;
    ID3D11Device_CreateInputLayout(dev, el_color, 2, vs_color_dxbc, vs_color_dxbc_len, &il);
    V2 v[3] = { { 0, 0.9f, 1, 1, 0, 1 }, { 0.9f, -0.9f, 1, 0, 0, 1 }, { -0.9f, -0.9f, 0, 1, 1, 1 } };
    ID3D11Buffer* vb = make_buf(D3D11_BIND_VERTEX_BUFFER, v, sizeof v);
    float c[4] = { 0.3f, 0.1f, 0.2f, 1 };
    UINT stride = sizeof *v, off = 0;
    D3D11_VIEWPORT vp = { 0, 0, W, H, 0, 1 };
    ID3D11DeviceContext_ClearRenderTargetView(dc, rtv, c);
    ID3D11DeviceContext_OMSetRenderTargets(dc, 1, &rtv, NULL);
    ID3D11DeviceContext_RSSetViewports(dc, 1, &vp);
    ID3D11DeviceContext_IASetInputLayout(dc, il);
    ID3D11DeviceContext_IASetVertexBuffers(dc, 0, 1, &vb, &stride, &off);
    ID3D11DeviceContext_IASetPrimitiveTopology(dc, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(dc, vs_color, NULL, 0);
    ID3D11DeviceContext_PSSetShader(dc, ps_color, NULL, 0);
    ID3D11DeviceContext_Draw(dc, 3, 0);
    ID3D11CommandList* cl = NULL;
    ID3D11DeviceContext_FinishCommandList(dc, FALSE, &cl);
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_ExecuteCommandList(ctx, cl, FALSE);
    dump_tex("deferred_context", rt);
    ID3D11CommandList_Release(cl); ID3D11DeviceContext_Release(dc);
    ID3D11Buffer_Release(vb); ID3D11InputLayout_Release(il); ID3D11VertexShader_Release(vs_color); ID3D11PixelShader_Release(ps_color);
}

static void bits_put(unsigned char* b, int* pos, unsigned v, int n) {
    for (int i = 0; i < n; i++, (*pos)++) if (v >> i & 1) b[*pos >> 3] |= (unsigned char)(1 << (*pos & 7));
}

static void sample_blocks(const char* name, DXGI_FORMAT f, const void* data, UINT pitch) {
    D3D11_TEXTURE2D_DESC td = { 8, 8, 1, 1, f, { 1, 0 }, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    D3D11_SUBRESOURCE_DATA s = { data, pitch, 0 };
    ID3D11Texture2D* t = NULL;
    ID3D11ShaderResourceView* v = NULL;
    if (FAILED(ID3D11Device_CreateTexture2D(dev, &td, &s, &t))) { log_line("bc create failed"); return; }
    ID3D11Device_CreateShaderResourceView(dev, (ID3D11Resource*)t, NULL, &v);
    PS(ps_tex);
    ID3D11SamplerState* sp = sampler(D3D11_FILTER_MIN_MAG_MIP_POINT);
    begin(0, 0, 0);
    ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &v);
    ID3D11DeviceContext_PSSetSamplers(ctx, 0, 1, &sp);
    fullscreen(ps_tex);
    dump_tex(name, rt);
    ID3D11SamplerState_Release(sp); ID3D11PixelShader_Release(ps_tex); ID3D11ShaderResourceView_Release(v); ID3D11Texture2D_Release(t);
}

static void t_bcn(void) {
    static unsigned char bc3[4][16], bc5[4][16], bc7[4][16];
    for (int k = 0; k < 4; k++) {
        unsigned char* a = bc3[k];
        a[0] = (unsigned char)(255 - k * 60); a[1] = (unsigned char)(k * 40);
        for (int i = 2; i < 8; i++) a[i] = (unsigned char)(0x49 * (k + 1) + i * 17);
        unsigned short c0 = (unsigned short)(0xF800 >> (k * 2)), c1 = (unsigned short)(0x07E0 | k);
        a[8] = (unsigned char)c0; a[9] = (unsigned char)(c0 >> 8); a[10] = (unsigned char)c1; a[11] = (unsigned char)(c1 >> 8);
        for (int i = 12; i < 16; i++) a[i] = (unsigned char)(0x1B * (k + 1) + i);
        unsigned char* b = bc5[k];
        b[0] = (unsigned char)(200 - k * 30); b[1] = (unsigned char)(20 + k * 10);
        for (int i = 2; i < 8; i++) b[i] = (unsigned char)(0x5A + k * 13 + i * 7);
        b[8] = (unsigned char)(30 + k * 50); b[9] = (unsigned char)(220 - k * 40);
        for (int i = 10; i < 16; i++) b[i] = (unsigned char)(0xC3 ^ (k * 29 + i * 5));
        unsigned char* c = bc7[k];
        int pos = 0;
        bits_put(c, &pos, 1u << 6, 7);
        unsigned e[8] = { 127u - k * 20, k * 15u, 20u + k * 25, 120u - k * 10, 64, 100u - k * 20, 127, 90u + k * 9 };
        for (int ch = 0; ch < 4; ch++) { bits_put(c, &pos, e[ch * 2], 7); bits_put(c, &pos, e[ch * 2 + 1], 7); }
        bits_put(c, &pos, k & 1, 1); bits_put(c, &pos, (k >> 1) & 1, 1);
        for (int i = 0; i < 16; i++) bits_put(c, &pos, (unsigned)((i * 5 + k * 3) & 15), i ? 4 : 3);
    }
    static unsigned char rows[3][2][32];
    for (int r = 0; r < 2; r++) for (int col = 0; col < 2; col++) {
        memcpy(rows[0][r] + col * 16, bc3[r * 2 + col], 16);
        memcpy(rows[1][r] + col * 16, bc5[r * 2 + col], 16);
        memcpy(rows[2][r] + col * 16, bc7[r * 2 + col], 16);
    }
    sample_blocks("bc3", DXGI_FORMAT_BC3_UNORM, rows[0], 32);
    sample_blocks("bc5", DXGI_FORMAT_BC5_UNORM, rows[1], 32);
    sample_blocks("bc7", DXGI_FORMAT_BC7_UNORM, rows[2], 32);
}

static void t_mip_views(void) {
    D3D11_TEXTURE2D_DESC td = { W, H, 2, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    ID3D11Texture2D* t = NULL;
    ID3D11Device_CreateTexture2D(dev, &td, NULL, &t);
    D3D11_RENDER_TARGET_VIEW_DESC rd = { DXGI_FORMAT_R8G8B8A8_UNORM, D3D11_RTV_DIMENSION_TEXTURE2D };
    rd.Texture2D.MipSlice = 1;
    ID3D11RenderTargetView* mv = NULL;
    ID3D11Device_CreateRenderTargetView(dev, (ID3D11Resource*)t, &rd, &mv);
    float c[4] = { 0, 0.5f, 0, 1 };
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_ClearRenderTargetView(ctx, mv, c);
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 1, &mv, NULL);
    D3D11_VIEWPORT vp = { 0, 0, W / 2, H / 2, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(ctx, 1, &vp);
    V2 v[3] = { { 0, 0.9f, 1, 0, 0, 1 }, { 0.9f, -0.9f, 0, 1, 0, 1 }, { -0.9f, -0.9f, 0, 0, 1, 1 } };
    draw_color(v, 3, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    D3D11_SHADER_RESOURCE_VIEW_DESC sd = { 0 };
    sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM; sd.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D; sd.Texture2D.MostDetailedMip = 1; sd.Texture2D.MipLevels = 1;
    ID3D11ShaderResourceView* sv = NULL;
    ID3D11Device_CreateShaderResourceView(dev, (ID3D11Resource*)t, &sd, &sv);
    PS(ps_tex);
    ID3D11SamplerState* sp = sampler(D3D11_FILTER_MIN_MAG_MIP_POINT);
    begin(0, 0, 0);
    ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &sv);
    ID3D11DeviceContext_PSSetSamplers(ctx, 0, 1, &sp);
    fullscreen(ps_tex);
    dump_tex("mip_rtv_srv", rt);
    ID3D11SamplerState_Release(sp); ID3D11PixelShader_Release(ps_tex); ID3D11ShaderResourceView_Release(sv);
    ID3D11RenderTargetView_Release(mv); ID3D11Texture2D_Release(t);
}

static void t_sample_ops(void) {
    ID3D11ShaderResourceView* srv;
    ID3D11Texture2D* t = checker(4, 1, &srv);
    PS(ps_sample_ops);
    ID3D11SamplerState* sp = sampler(D3D11_FILTER_MIN_MAG_MIP_POINT);
    begin(0, 0, 0);
    ID3D11DeviceContext_PSSetShaderResources(ctx, 0, 1, &srv);
    ID3D11DeviceContext_PSSetSamplers(ctx, 0, 1, &sp);
    fullscreen(ps_sample_ops);
    dump_tex("sample_offset_grad_load", rt);
    ID3D11SamplerState_Release(sp); ID3D11PixelShader_Release(ps_sample_ops); ID3D11ShaderResourceView_Release(srv); ID3D11Texture2D_Release(t);
}

static void t_uint_rt(void) {
    ID3D11RenderTargetView* v = NULL;
    ID3D11Texture2D* t = make_rt(DXGI_FORMAT_R32G32B32A32_UINT, 0, 1, &v);
    UINT zero[4] = { 0 };
    ID3D11DeviceContext_ClearState(ctx);
    ID3D11DeviceContext_ClearRenderTargetView(ctx, v, (float*)zero);
    bind_target(v);
    PS(ps_uint);
    fullscreen(ps_uint);
    dump_sub("rt_uint32x4", t, 0, 16);
    ID3D11PixelShader_Release(ps_uint); ID3D11RenderTargetView_Release(v); ID3D11Texture2D_Release(t);
}

static void t_vertex_formats(void) {
    typedef struct { unsigned short x, y; unsigned char r, g, b, a; } VH;
    static const D3D11_INPUT_ELEMENT_DESC el[] = {
        { "POSITION", 0, DXGI_FORMAT_R16G16_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_B8G8R8A8_UNORM, 0, 4, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    VH v[3] = { { 0x0000, 0x3B33, 255, 0, 0, 255 }, { 0x3B33, 0xBB33, 0, 255, 0, 255 }, { 0xBB33, 0xBB33, 0, 0, 255, 128 } };
    VS(vs_vfmt); PS(ps_color);
    ID3D11InputLayout* il = NULL;
    ID3D11Device_CreateInputLayout(dev, el, 2, vs_vfmt_dxbc, vs_vfmt_dxbc_len, &il);
    ID3D11Buffer* vb = make_buf(D3D11_BIND_VERTEX_BUFFER, v, sizeof v);
    UINT stride = sizeof *v, off = 0;
    begin(0, 0, 0);
    ID3D11DeviceContext_IASetInputLayout(ctx, il);
    ID3D11DeviceContext_IASetVertexBuffers(ctx, 0, 1, &vb, &stride, &off);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(ctx, vs_vfmt, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, ps_color, NULL, 0);
    ID3D11DeviceContext_Draw(ctx, 3, 0);
    dump_tex("vertex_half_bgra", rt);
    ID3D11Buffer_Release(vb); ID3D11InputLayout_Release(il); ID3D11VertexShader_Release(vs_vfmt); ID3D11PixelShader_Release(ps_color);
}

static void t_stencil_wrap(void) {
    D3D11_DEPTH_STENCIL_DESC inc = { FALSE, D3D11_DEPTH_WRITE_MASK_ZERO, D3D11_COMPARISON_ALWAYS, TRUE, 0xff, 0xff,
        { D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_INCR, D3D11_COMPARISON_ALWAYS },
        { D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_DECR, D3D11_COMPARISON_ALWAYS } };
    D3D11_DEPTH_STENCIL_DESC eq = inc;
    eq.FrontFace.StencilPassOp = eq.BackFace.StencilPassOp = D3D11_STENCIL_OP_KEEP;
    eq.FrontFace.StencilFunc = eq.BackFace.StencilFunc = D3D11_COMPARISON_EQUAL;
    ID3D11DepthStencilState *a, *b;
    ID3D11Device_CreateDepthStencilState(dev, &inc, &a);
    ID3D11Device_CreateDepthStencilState(dev, &eq, &b);
    ID3D11BlendState* nowrite = blend_state(FALSE, D3D11_BLEND_ONE, D3D11_BLEND_ZERO, D3D11_BLEND_OP_ADD, D3D11_BLEND_ONE, D3D11_BLEND_ZERO, D3D11_BLEND_OP_ADD, 0);
    D3D11_RASTERIZER_DESC rd = { D3D11_FILL_SOLID, D3D11_CULL_NONE, FALSE, 0, 0, 0, TRUE, FALSE, FALSE, FALSE };
    ID3D11RasterizerState* rs;
    ID3D11Device_CreateRasterizerState(dev, &rd, &rs);
    begin(0, 0, 0);
    ID3D11DeviceContext_RSSetState(ctx, rs);
    float f[4] = { 0 };
    ID3D11DeviceContext_OMSetBlendState(ctx, nowrite, f, 0xffffffff);
    ID3D11DeviceContext_OMSetDepthStencilState(ctx, a, 0);
    V2 cw[3] = { { -0.8f, 0.8f, 1, 1, 1, 1 }, { 0.6f, 0.8f, 1, 1, 1, 1 }, { -0.8f, -0.6f, 1, 1, 1, 1 } };
    V2 cw2[3] = { { -0.4f, 0.6f, 1, 1, 1, 1 }, { 0.8f, 0.6f, 1, 1, 1, 1 }, { -0.4f, -0.8f, 1, 1, 1, 1 } };
    V2 ccw[3] = { { -0.6f, 0.4f, 1, 1, 1, 1 }, { -0.6f, -0.9f, 1, 1, 1, 1 }, { 0.9f, 0.4f, 1, 1, 1, 1 } };
    draw_color(cw, 3, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    draw_color(cw2, 3, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    draw_color(ccw, 3, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_OMSetBlendState(ctx, NULL, f, 0xffffffff);
    static const UINT refs[3] = { 2, 1, 255 };
    static const float cols[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
    for (int k = 0; k < 3; k++) {
        ID3D11DeviceContext_OMSetDepthStencilState(ctx, b, refs[k]);
        V2 full[3] = { { -1, 1, cols[k][0], cols[k][1], cols[k][2], 1 }, { 3, 1, cols[k][0], cols[k][1], cols[k][2], 1 }, { -1, -3, cols[k][0], cols[k][1], cols[k][2], 1 } };
        draw_color(full, 3, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    }
    dump_tex("stencil_two_sided_wrap", rt);
    ID3D11DepthStencilState_Release(a); ID3D11DepthStencilState_Release(b); ID3D11BlendState_Release(nowrite); ID3D11RasterizerState_Release(rs);
}

static void t_tess(void) {
    ID3D11VertexShader* vs = NULL;
    ID3D11HullShader* hs = NULL;
    ID3D11DomainShader* ds_ = NULL;
    ID3D11Device_CreateVertexShader(dev, vs_tess_dxbc, vs_tess_dxbc_len, NULL, &vs);
    ID3D11Device_CreateHullShader(dev, hs_tess_dxbc, hs_tess_dxbc_len, NULL, &hs);
    ID3D11Device_CreateDomainShader(dev, ds_tess_dxbc, ds_tess_dxbc_len, NULL, &ds_);
    PS(ps_color);
    ID3D11InputLayout* il;
    ID3D11Device_CreateInputLayout(dev, el_color, 2, vs_tess_dxbc, vs_tess_dxbc_len, &il);
    V2 v[3] = { { 0, 0.9f, 1, 1, 1, 1 }, { 0.9f, -0.9f, 1, 1, 1, 1 }, { -0.9f, -0.9f, 1, 1, 1, 1 } };
    ID3D11Buffer* vb = make_buf(D3D11_BIND_VERTEX_BUFFER, v, sizeof v);
    UINT stride = sizeof *v, off = 0;
    begin(0, 0, 0);
    ID3D11DeviceContext_IASetInputLayout(ctx, il);
    ID3D11DeviceContext_IASetVertexBuffers(ctx, 0, 1, &vb, &stride, &off);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, D3D11_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST);
    ID3D11DeviceContext_VSSetShader(ctx, vs, NULL, 0);
    ID3D11DeviceContext_HSSetShader(ctx, hs, NULL, 0);
    ID3D11DeviceContext_DSSetShader(ctx, ds_, NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, ps_color, NULL, 0);
    ID3D11DeviceContext_Draw(ctx, 3, 0);
    dump_tex("tessellation", rt);
    ID3D11Buffer_Release(vb); ID3D11InputLayout_Release(il);
}

void start(void) {
    DeleteFileA("d3dt.log");
    D3D_FEATURE_LEVEL fl = D3D_FEATURE_LEVEL_11_0, got;
    if (FAILED(D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0, &fl, 1, D3D11_SDK_VERSION, &dev, &got, &ctx))) {
        log_line("device failed");
        ExitProcess(1);
    }
    D3D11_TEXTURE2D_DESC td = { W, H, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0 };
    ID3D11Device_CreateTexture2D(dev, &td, NULL, &rt);
    ID3D11Device_CreateRenderTargetView(dev, (ID3D11Resource*)rt, NULL, &rtv);
    D3D11_TEXTURE2D_DESC dd = { W, H, 1, 1, DXGI_FORMAT_D24_UNORM_S8_UINT, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_DEPTH_STENCIL, 0, 0 };
    ID3D11Device_CreateTexture2D(dev, &dd, NULL, &ds);
    ID3D11Device_CreateDepthStencilView(dev, (ID3D11Resource*)ds, NULL, &dsv);
    t_clear();
    t_triangle();
    t_blend();
    t_depth();
    t_texture();
    t_mips();
    t_cbuffer();
    t_scissor();
    t_instanced();
    t_cs_tex();
    t_cs_buf();
    t_geometry();
    t_msaa();
    t_sbuf();
    t_pull();
    t_ps_uav();
    t_atomic();
    t_indirect();
    t_array();
    t_layer();
    t_cube();
    t_stencil();
    t_mrt();
    t_shadow();
    t_clear_uav();
    t_update_box();
    t_formats();
    t_bc1();
    t_gather();
    t_query();
    t_ids();
    t_discard();
    t_3d();
    t_msload();
    t_addr();
    t_depth_formats();
    t_raster();
    t_blend2();
    t_nooverwrite();
    t_viewports();
    t_append();
    t_rmw();
    t_deferred();
    t_bcn();
    t_mip_views();
    t_sample_ops();
    t_uint_rt();
    t_vertex_formats();
    t_stencil_wrap();
    t_tess();
    log_line("done");
    ExitProcess(0);
}
