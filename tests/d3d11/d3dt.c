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

static void dump_tex(const char* name, ID3D11Texture2D* src) {
    D3D11_TEXTURE2D_DESC d;
    ID3D11Texture2D_GetDesc(src, &d);
    d.Usage = D3D11_USAGE_STAGING; d.BindFlags = 0; d.CPUAccessFlags = D3D11_CPU_ACCESS_READ; d.MiscFlags = 0; d.MipLevels = 1;
    ID3D11Texture2D* st;
    if (FAILED(ID3D11Device_CreateTexture2D(dev, &d, NULL, &st))) { log_line("staging failed"); return; }
    ID3D11DeviceContext_CopySubresourceRegion(ctx, (ID3D11Resource*)st, 0, 0, 0, 0, (ID3D11Resource*)src, 0, NULL);
    D3D11_MAPPED_SUBRESOURCE m;
    static unsigned char px[W * H * 4];
    if (SUCCEEDED(ID3D11DeviceContext_Map(ctx, (ID3D11Resource*)st, 0, D3D11_MAP_READ, 0, &m))) {
        for (UINT y = 0; y < d.Height; y++) memcpy(px + y * d.Width * 4, (char*)m.pData + y * m.RowPitch, d.Width * 4);
        ID3D11DeviceContext_Unmap(ctx, (ID3D11Resource*)st, 0);
        save(name, px, d.Width * d.Height * 4);
    }
    ID3D11Texture2D_Release(st);
}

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
    log_line("done");
    ExitProcess(0);
}
