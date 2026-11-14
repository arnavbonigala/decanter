#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#include "com.h"
#include <string.h>

void* y0_metal_layer(uint64_t hwnd);

static id<MTLDevice> dev;
static id<MTLCommandQueue> queue;

enum { K_TEX, K_BUF, K_VIEW, K_STATE, K_SHADER, K_MISC };

typedef struct res {
    int kind;
    id<MTLTexture> tex;
    id<MTLBuffer> buf;
    uint32_t desc[16];
    uint32_t format;
    uint32_t width, height, mips, array;
    uint32_t bytes;
    uint8_t* staging;
    struct res* target;
    uint8_t* blob;
    uint32_t blob_len;
} res;

static res* R(com_obj* o) { return o ? (res*)o->host : NULL; }

static MTLPixelFormat mtl_format(uint32_t f, int depth) {
    switch (f) {
    case 2: return MTLPixelFormatRGBA32Float;
    case 10: return MTLPixelFormatRGBA16Float;
    case 11: return MTLPixelFormatRGBA16Unorm;
    case 9: case 13: return MTLPixelFormatRGBA16Uint;
    case 16: return MTLPixelFormatRG32Float;
    case 19: case 20: return MTLPixelFormatDepth32Float_Stencil8;
    case 23: case 24: return MTLPixelFormatRGB10A2Unorm;
    case 26: return MTLPixelFormatRG11B10Float;
    case 27: case 28: return MTLPixelFormatRGBA8Unorm;
    case 29: return MTLPixelFormatRGBA8Unorm_sRGB;
    case 30: return MTLPixelFormatRGBA8Uint;
    case 33: case 34: return MTLPixelFormatRG16Float;
    case 35: return MTLPixelFormatRG16Unorm;
    case 39: return depth ? MTLPixelFormatDepth32Float : MTLPixelFormatR32Float;
    case 40: return MTLPixelFormatDepth32Float;
    case 41: return MTLPixelFormatR32Float;
    case 42: return MTLPixelFormatR32Uint;
    case 44: case 45: return MTLPixelFormatDepth32Float_Stencil8;
    case 46: return MTLPixelFormatR32Float;
    case 48: case 49: return MTLPixelFormatRG8Unorm;
    case 53: case 54: return MTLPixelFormatR16Float;
    case 55: return MTLPixelFormatDepth16Unorm;
    case 56: return depth ? MTLPixelFormatDepth16Unorm : MTLPixelFormatR16Unorm;
    case 57: return MTLPixelFormatR16Uint;
    case 60: case 61: return MTLPixelFormatR8Unorm;
    case 62: return MTLPixelFormatR8Uint;
    case 65: return MTLPixelFormatA8Unorm;
    case 70: case 71: return MTLPixelFormatBC1_RGBA;
    case 72: return MTLPixelFormatBC1_RGBA_sRGB;
    case 73: case 74: return MTLPixelFormatBC2_RGBA;
    case 75: return MTLPixelFormatBC2_RGBA_sRGB;
    case 76: case 77: return MTLPixelFormatBC3_RGBA;
    case 78: return MTLPixelFormatBC3_RGBA_sRGB;
    case 79: case 80: return MTLPixelFormatBC4_RUnorm;
    case 82: case 83: return MTLPixelFormatBC5_RGUnorm;
    case 85: return MTLPixelFormatB5G6R5Unorm;
    case 87: case 88: case 90: return MTLPixelFormatBGRA8Unorm;
    case 91: case 93: return MTLPixelFormatBGRA8Unorm_sRGB;
    case 94: case 95: return MTLPixelFormatBC6H_RGBUfloat;
    case 96: return MTLPixelFormatBC6H_RGBFloat;
    case 97: case 98: return MTLPixelFormatBC7_RGBAUnorm;
    case 99: return MTLPixelFormatBC7_RGBAUnorm_sRGB;
    default: return MTLPixelFormatInvalid;
    }
}

static uint32_t block_bytes(uint32_t f) {
    if ((f >= 70 && f <= 72) || (f >= 79 && f <= 81)) return 8;
    if ((f >= 73 && f <= 78) || (f >= 82 && f <= 84) || (f >= 94 && f <= 99)) return 16;
    return 0;
}

static uint32_t pixel_bytes(uint32_t f) {
    switch (f) {
    case 2: return 16;
    case 9: case 10: case 11: case 13: case 16: case 19: case 20: return 8;
    case 53: case 54: case 55: case 56: case 57: case 48: case 49: case 85: return 2;
    case 60: case 61: case 62: case 65: return 1;
    default: return 4;
    }
}

static void upload(res* r, uint32_t sub, const uint8_t* data, uint32_t pitch, uint32_t slice, const uint32_t* box) {
    if (r->buf) {
        uint32_t off = box ? box[0] : 0, len = box ? box[3] - box[0] : r->bytes;
        memcpy((uint8_t*)[r->buf contents] + off, data, len);
        return;
    }
    if (!r->tex) return;
    uint32_t mip = sub % r->mips, layer = sub / r->mips;
    uint32_t w = r->width >> mip, h = r->height >> mip;
    if (!w) w = 1;
    if (!h) h = 1;
    MTLRegion reg = MTLRegionMake2D(0, 0, w, h);
    if (box) reg = MTLRegionMake2D(box[0], box[1], box[3] - box[0], box[4] - box[1]);
    uint32_t bb = block_bytes(r->format);
    if (bb) {
        if (reg.size.width < 4) reg.size.width = reg.origin.x == 0 && w < 4 ? w : reg.size.width;
        if (!pitch) pitch = ((reg.size.width + 3) / 4) * bb;
    } else if (!pitch) pitch = (uint32_t)reg.size.width * pixel_bytes(r->format);
    MTLPixelFormat pf = r->tex.pixelFormat;
    if (pf == MTLPixelFormatDepth32Float_Stencil8 || pf == MTLPixelFormatDepth32Float || pf == MTLPixelFormatDepth16Unorm) return;
    [r->tex replaceRegion:reg mipmapLevel:mip slice:layer withBytes:data bytesPerRow:pitch bytesPerImage:slice];
}

static void destroy_res(void* h) {
    res* r = h;
    free(r->staging);
    free(r->blob);
    r->tex = nil;
    r->buf = nil;
    free(r);
}

static res* new_res(int kind) { res* r = calloc(1, sizeof *r); r->kind = kind; return r; }

#define M(n) static void n(y0_ctx* c)

static const com_class cls_buffer, cls_tex2d, cls_view_srv, cls_view_rtv, cls_view_dsv, cls_view_uav, cls_vs, cls_ps,
    cls_gs, cls_cs, cls_hs, cls_ds, cls_layout, cls_query, cls_ctx, cls_device, cls_dxgidev, cls_adapter, cls_output, cls_factory,
    cls_swap, cls_sampler, cls_blend, cls_depth, cls_raster;

static com_obj* the_device;
static com_obj* the_ctx;
static com_obj* the_dxgidev;
static com_obj* the_factory;
static com_obj* the_adapter;
static com_obj* the_output;

static uint32_t iid0(uint64_t p) { return p ? *(uint32_t*)p : 0; }

M(res_GetType) { res* r = R(com_this(c)); *(uint32_t*)c->rdx = r->buf ? 1 : 3; }
M(res_GetDesc) {
    res* r = R(com_this(c));
    memcpy((void*)c->rdx, r->desc, r->buf ? 24 : 44);
}
M(child_GetDevice) { __atomic_add_fetch(&the_device->refs, 1, __ATOMIC_ACQ_REL); com_out(c->rdx, the_device); }
M(child_GetPrivateData) { if (c->r8) *(uint32_t*)c->r8 = 0; RET(c, DXGI_ERROR_NOT_FOUND_); }
M(child_SetPrivateData) { RET(c, HR_OK); }
M(res_SetEvictionPriority) { }
M(res_GetEvictionPriority) { RET(c, 0); }
M(tex_QueryInterface) {
    com_obj* o = com_this(c);
    uint32_t g = iid0(c->rdx);
    if (g == 0x6f15aaf2 || g == 0xdc8e63f3 || g == 0x00000000 || g == 0x1841e5c8 || g == 0xcafcb56c) {
        __atomic_add_fetch(&o->refs, 1, __ATOMIC_ACQ_REL);
        com_out(c->r8, o);
        RET(c, HR_OK);
        return;
    }
    com_out(c->r8, NULL);
    RET(c, E_NOINTERFACE_);
}

static const com_method res_methods[] = {
    { "GetType", res_GetType }, { "GetDesc", res_GetDesc }, { "GetDevice", child_GetDevice },
    { "GetPrivateData", child_GetPrivateData }, { "SetPrivateData", child_SetPrivateData },
    { "SetPrivateDataInterface", child_SetPrivateData }, { "SetEvictionPriority", res_SetEvictionPriority },
    { "GetEvictionPriority", res_GetEvictionPriority }, { "QueryInterface", tex_QueryInterface }, { NULL, NULL } };
static const com_class cls_buffer = { "Buffer", "ID3D11Buffer", res_methods, destroy_res };
static const com_class cls_tex2d = { "Texture2D", "ID3D11Texture2D", res_methods, destroy_res };
static const com_class cls_tex3d = { "Texture3D", "ID3D11Texture3D", res_methods, destroy_res };

M(view_GetResource) {
    res* r = R(com_this(c));
    com_obj* t = r->desc[15] ? *(com_obj**)&r->desc[12] : NULL;
    if (t) __atomic_add_fetch(&t->refs, 1, __ATOMIC_ACQ_REL);
    com_out(c->rdx, t);
}
M(view_GetDesc) { res* r = R(com_this(c)); memcpy((void*)c->rdx, r->desc, 24); }
static const com_method view_methods[] = {
    { "GetResource", view_GetResource }, { "GetDesc", view_GetDesc }, { "GetDevice", child_GetDevice },
    { "GetPrivateData", child_GetPrivateData }, { "SetPrivateData", child_SetPrivateData },
    { "SetPrivateDataInterface", child_SetPrivateData }, { NULL, NULL } };
static const com_class cls_view_srv = { "SRV", "ID3D11ShaderResourceView", view_methods, destroy_res };
static const com_class cls_view_rtv = { "RTV", "ID3D11RenderTargetView", view_methods, destroy_res };
static const com_class cls_view_dsv = { "DSV", "ID3D11DepthStencilView", view_methods, destroy_res };
static const com_class cls_view_uav = { "UAV", "ID3D11UnorderedAccessView", view_methods, destroy_res };

M(state_GetDesc) { res* r = R(com_this(c)); memcpy((void*)c->rdx, r->desc, 64); }
static const com_method state_methods[] = {
    { "GetDesc", state_GetDesc }, { "GetDevice", child_GetDevice }, { "GetPrivateData", child_GetPrivateData },
    { "SetPrivateData", child_SetPrivateData }, { "SetPrivateDataInterface", child_SetPrivateData }, { NULL, NULL } };
static const com_class cls_sampler = { "Sampler", "ID3D11SamplerState", state_methods, destroy_res };
static const com_class cls_blend = { "Blend", "ID3D11BlendState", state_methods, destroy_res };
static const com_class cls_depth = { "DepthStencilState", "ID3D11DepthStencilState", state_methods, destroy_res };
static const com_class cls_raster = { "Rasterizer", "ID3D11RasterizerState", state_methods, destroy_res };
static const com_class cls_vs = { "VS", "ID3D11VertexShader", state_methods, destroy_res };
static const com_class cls_ps = { "PS", "ID3D11PixelShader", state_methods, destroy_res };
static const com_class cls_gs = { "GS", "ID3D11GeometryShader", state_methods, destroy_res };
static const com_class cls_cs = { "CS", "ID3D11ComputeShader", state_methods, destroy_res };
static const com_class cls_hs = { "HS", "ID3D11HullShader", state_methods, destroy_res };
static const com_class cls_ds = { "DS", "ID3D11DomainShader", state_methods, destroy_res };
static const com_class cls_layout = { "InputLayout", "ID3D11InputLayout", state_methods, destroy_res };
static const com_class cls_query = { "Query", "ID3D11Query", state_methods, destroy_res };

static com_obj* make_buffer(const uint32_t* desc, const uint8_t* init) {
    res* r = new_res(K_BUF);
    memcpy(r->desc, desc, 24);
    r->bytes = desc[0];
    r->buf = [dev newBufferWithLength:r->bytes ? r->bytes : 16 options:MTLResourceStorageModeShared];
    if (init && *(uint64_t*)init) memcpy([r->buf contents], *(void**)init, r->bytes);
    return com_new(&cls_buffer, r);
}

static com_obj* make_tex2d(const uint32_t* desc, const uint8_t* init) {
    res* r = new_res(K_TEX);
    memcpy(r->desc, desc, 44);
    r->width = desc[0];
    r->height = desc[1];
    r->mips = desc[2];
    r->array = desc[3];
    r->format = desc[4];
    uint32_t bind = desc[8];
    int depth = (bind & 0x40) != 0;
    if (!r->mips) {
        uint32_t m = 1, s = r->width > r->height ? r->width : r->height;
        while (s > 1) { s >>= 1; m++; }
        r->mips = m;
        r->desc[2] = m;
    }
    MTLPixelFormat pf = mtl_format(r->format, depth);
    if (pf == MTLPixelFormatInvalid) { fprintf(stderr, "[y0 d3d] unsupported texture format %u\n", r->format); pf = MTLPixelFormatRGBA8Unorm; }
    MTLTextureDescriptor* td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:pf width:r->width height:r->height mipmapped:r->mips > 1];
    td.mipmapLevelCount = r->mips;
    if (r->array > 1) { td.textureType = (desc[10] & 4) && r->array == 6 ? MTLTextureTypeCube : MTLTextureType2DArray; td.arrayLength = td.textureType == MTLTextureTypeCube ? 1 : r->array; }
    if (desc[5] > 1) { td.textureType = MTLTextureType2DMultisample; td.sampleCount = desc[5]; td.mipmapLevelCount = 1; }
    td.usage = MTLTextureUsageShaderRead | ((bind & 0xa0) ? MTLTextureUsageRenderTarget : 0) | ((bind & 0x80) ? MTLTextureUsageShaderWrite : 0) | ((bind & 0x60) ? MTLTextureUsageRenderTarget : 0);
    td.storageMode = depth || (bind & 0x20) || desc[5] > 1 ? MTLStorageModePrivate : MTLStorageModeShared;
    r->tex = [dev newTextureWithDescriptor:td];
    if (init)
        for (uint32_t s = 0; s < r->mips * r->array; s++) {
            const uint8_t* sd = init + 16 * s;
            if (*(uint64_t*)sd) upload(r, s, *(const uint8_t**)sd, *(uint32_t*)(sd + 8), *(uint32_t*)(sd + 12), NULL);
        }
    return com_new(&cls_tex2d, r);
}

static void fix_create_buffer(y0_ctx* c) {
    const uint32_t* desc = (const uint32_t*)c->rdx;
    const uint8_t* init = (const uint8_t*)c->r8;
    if (!c->r9) { RET(c, 1); return; }
    com_out(c->r9, make_buffer(desc, init));
    RET(c, HR_OK);
}
static void dev_CreateTexture2D(y0_ctx* c) {
    if (!c->r9) { RET(c, 1); return; }
    com_out(c->r9, make_tex2d((const uint32_t*)c->rdx, (const uint8_t*)c->r8));
    RET(c, HR_OK);
}
static void dev_CreateTexture3D(y0_ctx* c) {
    if (!c->r9) { RET(c, 1); return; }
    const uint32_t* d = (const uint32_t*)c->rdx;
    res* r = new_res(K_TEX);
    memcpy(r->desc, d, 40);
    r->width = d[0]; r->height = d[1]; r->mips = d[3] ? d[3] : 1; r->array = 1; r->format = d[4];
    MTLTextureDescriptor* td = [MTLTextureDescriptor new];
    td.textureType = MTLTextureType3D;
    td.pixelFormat = mtl_format(r->format, 0);
    if (td.pixelFormat == MTLPixelFormatInvalid) td.pixelFormat = MTLPixelFormatRGBA8Unorm;
    td.width = d[0]; td.height = d[1]; td.depth = d[2]; td.mipmapLevelCount = r->mips;
    r->tex = [dev newTextureWithDescriptor:td];
    com_out(c->r9, com_new(&cls_tex3d, r));
    RET(c, HR_OK);
}

static com_obj* make_view(const com_class* cls, com_obj* target, const void* desc) {
    res* v = new_res(K_VIEW);
    if (desc) memcpy(v->desc, desc, 24);
    else if (target) { v->desc[0] = R(target)->format; v->desc[1] = 4; }
    memcpy(&v->desc[12], &target, 8);
    v->desc[15] = 1;
    v->target = R(target);
    if (target) __atomic_add_fetch(&target->refs, 1, __ATOMIC_ACQ_REL);
    return com_new(cls, v);
}
M(dev_CreateShaderResourceView) { com_out(c->r9, make_view(&cls_view_srv, (com_obj*)c->rdx, (void*)c->r8)); RET(c, HR_OK); }
M(dev_CreateRenderTargetView) { com_out(c->r9, make_view(&cls_view_rtv, (com_obj*)c->rdx, (void*)c->r8)); RET(c, HR_OK); }
M(dev_CreateDepthStencilView) { com_out(c->r9, make_view(&cls_view_dsv, (com_obj*)c->rdx, (void*)c->r8)); RET(c, HR_OK); }
M(dev_CreateUnorderedAccessView) { com_out(c->r9, make_view(&cls_view_uav, (com_obj*)c->rdx, (void*)c->r8)); RET(c, HR_OK); }

static com_obj* make_blob_obj(const com_class* cls, const void* code, uint64_t len) {
    res* r = new_res(K_SHADER);
    if (code && len) { r->blob = malloc(len); memcpy(r->blob, code, len); r->blob_len = (uint32_t)len; }
    return com_new(cls, r);
}
M(dev_CreateVertexShader) { com_out(ARG(c, 4), make_blob_obj(&cls_vs, (void*)c->rdx, c->r8)); RET(c, HR_OK); }
M(dev_CreatePixelShader) { com_out(ARG(c, 4), make_blob_obj(&cls_ps, (void*)c->rdx, c->r8)); RET(c, HR_OK); }
M(dev_CreateGeometryShader) { com_out(ARG(c, 4), make_blob_obj(&cls_gs, (void*)c->rdx, c->r8)); RET(c, HR_OK); }
M(dev_CreateComputeShader) { com_out(ARG(c, 4), make_blob_obj(&cls_cs, (void*)c->rdx, c->r8)); RET(c, HR_OK); }
M(dev_CreateHullShader) { com_out(ARG(c, 4), make_blob_obj(&cls_hs, (void*)c->rdx, c->r8)); RET(c, HR_OK); }
M(dev_CreateDomainShader) { com_out(ARG(c, 4), make_blob_obj(&cls_ds, (void*)c->rdx, c->r8)); RET(c, HR_OK); }
M(dev_CreateInputLayout) {
    com_obj* o = make_blob_obj(&cls_layout, (void*)c->rdx, (uint64_t)(uint32_t)c->r8 * 32);
    com_out(ARG(c, 5), o);
    RET(c, HR_OK);
}
static com_obj* make_state(const com_class* cls, const void* desc, size_t n) {
    res* r = new_res(K_STATE);
    if (desc) memcpy(r->desc, desc, n > 64 ? 64 : n);
    return com_new(cls, r);
}
M(dev_CreateBlendState) { com_out(c->r8, make_state(&cls_blend, (void*)c->rdx, 64)); RET(c, HR_OK); }
M(dev_CreateDepthStencilState) { com_out(c->r8, make_state(&cls_depth, (void*)c->rdx, 52)); RET(c, HR_OK); }
M(dev_CreateRasterizerState) { com_out(c->r8, make_state(&cls_raster, (void*)c->rdx, 40)); RET(c, HR_OK); }
M(dev_CreateSamplerState) { com_out(c->r8, make_state(&cls_sampler, (void*)c->rdx, 52)); RET(c, HR_OK); }
M(dev_CreateQuery) { com_out(c->r8, make_state(&cls_query, (void*)c->rdx, 8)); RET(c, HR_OK); }
M(dev_CheckFormatSupport) {
    MTLPixelFormat f = mtl_format((uint32_t)c->rdx, 0);
    *(uint32_t*)c->r8 = f == MTLPixelFormatInvalid ? 0 : 0x3fffffff;
    RET(c, f == MTLPixelFormatInvalid ? E_FAIL_ : HR_OK);
}
M(dev_CheckMultisampleQualityLevels) {
    uint32_t n = (uint32_t)c->r8;
    *(uint32_t*)c->r9 = (n == 1 || [dev supportsTextureSampleCount:n]) ? 1 : 0;
    RET(c, HR_OK);
}
M(dev_CheckFeatureSupport) { memset((void*)c->r8, 0, (uint32_t)c->r9); RET(c, HR_OK); }
M(dev_GetFeatureLevel) { RET(c, 0xb000); }
M(dev_GetCreationFlags) { RET(c, 0); }
M(dev_GetDeviceRemovedReason) { RET(c, HR_OK); }
M(dev_GetExceptionMode) { RET(c, 0); }
M(dev_SetExceptionMode) { RET(c, HR_OK); }
M(dev_GetImmediateContext) { __atomic_add_fetch(&the_ctx->refs, 1, __ATOMIC_ACQ_REL); com_out(c->rdx, the_ctx); }
M(dev_QueryInterface) {
    uint32_t g = iid0(c->rdx);
    com_obj* r = g == 0x54ec77fa || g == 0x77db970f || g == 0x05008617 ? the_dxgidev : g == 0xdb6f6ddb || g == 0 ? the_device : NULL;
    if (!r) { y0_log("Device QI %08x unsupported", g); com_out(c->r8, NULL); RET(c, E_NOINTERFACE_); return; }
    __atomic_add_fetch(&r->refs, 1, __ATOMIC_ACQ_REL);
    com_out(c->r8, r);
    RET(c, HR_OK);
}

static const com_method dev_methods[] = {
    { "QueryInterface", dev_QueryInterface }, { "CreateBuffer", fix_create_buffer }, { "CreateTexture2D", dev_CreateTexture2D },
    { "CreateTexture3D", dev_CreateTexture3D }, { "CreateShaderResourceView", dev_CreateShaderResourceView },
    { "CreateRenderTargetView", dev_CreateRenderTargetView }, { "CreateDepthStencilView", dev_CreateDepthStencilView },
    { "CreateUnorderedAccessView", dev_CreateUnorderedAccessView }, { "CreateVertexShader", dev_CreateVertexShader },
    { "CreatePixelShader", dev_CreatePixelShader }, { "CreateGeometryShader", dev_CreateGeometryShader },
    { "CreateComputeShader", dev_CreateComputeShader }, { "CreateHullShader", dev_CreateHullShader },
    { "CreateDomainShader", dev_CreateDomainShader }, { "CreateInputLayout", dev_CreateInputLayout },
    { "CreateBlendState", dev_CreateBlendState }, { "CreateDepthStencilState", dev_CreateDepthStencilState },
    { "CreateRasterizerState", dev_CreateRasterizerState }, { "CreateSamplerState", dev_CreateSamplerState },
    { "CreateQuery", dev_CreateQuery }, { "CheckFormatSupport", dev_CheckFormatSupport },
    { "CheckMultisampleQualityLevels", dev_CheckMultisampleQualityLevels }, { "CheckFeatureSupport", dev_CheckFeatureSupport },
    { "GetFeatureLevel", dev_GetFeatureLevel }, { "GetCreationFlags", dev_GetCreationFlags },
    { "GetDeviceRemovedReason", dev_GetDeviceRemovedReason }, { "GetExceptionMode", dev_GetExceptionMode },
    { "SetExceptionMode", dev_SetExceptionMode }, { "GetImmediateContext", dev_GetImmediateContext },
    { "GetPrivateData", child_GetPrivateData }, { "SetPrivateData", child_SetPrivateData },
    { "SetPrivateDataInterface", child_SetPrivateData }, { NULL, NULL } };
static const com_class cls_device = { "Device", "ID3D11Device", dev_methods, NULL };

static void clear_texture(id<MTLTexture> t, const float* rgba, int depth, float d, uint8_t s, uint32_t flags) {
    if (!t) return;
    MTLRenderPassDescriptor* rp = [MTLRenderPassDescriptor renderPassDescriptor];
    if (depth) {
        rp.depthAttachment.texture = t;
        rp.depthAttachment.loadAction = (flags & 1) ? MTLLoadActionClear : MTLLoadActionLoad;
        rp.depthAttachment.clearDepth = d;
        rp.depthAttachment.storeAction = MTLStoreActionStore;
        if (t.pixelFormat == MTLPixelFormatDepth32Float_Stencil8) {
            rp.stencilAttachment.texture = t;
            rp.stencilAttachment.loadAction = (flags & 2) ? MTLLoadActionClear : MTLLoadActionLoad;
            rp.stencilAttachment.clearStencil = s;
            rp.stencilAttachment.storeAction = MTLStoreActionStore;
        }
    } else {
        rp.colorAttachments[0].texture = t;
        rp.colorAttachments[0].loadAction = MTLLoadActionClear;
        rp.colorAttachments[0].clearColor = MTLClearColorMake(rgba[0], rgba[1], rgba[2], rgba[3]);
        rp.colorAttachments[0].storeAction = MTLStoreActionStore;
    }
    id<MTLCommandBuffer> cb = [queue commandBuffer];
    [[cb renderCommandEncoderWithDescriptor:rp] endEncoding];
    [cb commit];
}

M(ctx_ClearRenderTargetView) {
    res* v = R((com_obj*)c->rdx);
    if (v && v->target) clear_texture(v->target->tex, (const float*)c->r8, 0, 0, 0, 0);
}
M(ctx_ClearDepthStencilView) {
    res* v = R((com_obj*)c->rdx);
    float d;
    uint32_t bits = (uint32_t)c->r9;
    memcpy(&d, &c->xmm[3].f[0], 4);
    if (v && v->target) clear_texture(v->target->tex, NULL, 1, d, (uint8_t)ARG(c, 4), (uint32_t)c->r8);
    (void)bits;
}
M(ctx_Map) {
    com_obj* o = (com_obj*)c->rdx;
    res* r = R(o);
    uint8_t* m = (uint8_t*)ARG(c, 5);
    if (!r || !m) { RET(c, E_INVALIDARG_); return; }
    memset(m, 0, 16);
    if (r->buf) {
        void* p = [r->buf contents];
        memcpy(m, &p, 8);
        uint32_t len = r->bytes;
        memcpy(m + 8, &len, 4);
        memcpy(m + 12, &len, 4);
    } else if (r->tex) {
        uint32_t sub = (uint32_t)c->r8, mip = sub % r->mips;
        uint32_t w = r->width >> mip, h = r->height >> mip;
        if (!w) w = 1;
        if (!h) h = 1;
        uint32_t bb = block_bytes(r->format);
        uint32_t pitch = bb ? ((w + 3) / 4) * bb : w * pixel_bytes(r->format);
        uint32_t rows = bb ? (h + 3) / 4 : h;
        free(r->staging);
        r->staging = calloc(1, (size_t)pitch * rows + 64);
        r->desc[14] = sub;
        memcpy(m, &r->staging, 8);
        uint32_t depth = pitch * rows;
        memcpy(m + 8, &pitch, 4);
        memcpy(m + 12, &depth, 4);
    }
    RET(c, HR_OK);
}
M(ctx_Unmap) {
    res* r = R((com_obj*)c->rdx);
    if (r && r->tex && r->staging) {
        uint32_t sub = r->desc[14], mip = sub % r->mips;
        uint32_t w = r->width >> mip;
        if (!w) w = 1;
        uint32_t bb = block_bytes(r->format);
        upload(r, sub, r->staging, bb ? ((w + 3) / 4) * bb : w * pixel_bytes(r->format), 0, NULL);
        free(r->staging);
        r->staging = NULL;
    }
}
M(ctx_UpdateSubresource) {
    res* r = R((com_obj*)c->rdx);
    if (r) upload(r, (uint32_t)c->r8, (const uint8_t*)ARG(c, 4), (uint32_t)ARG(c, 5), (uint32_t)ARG(c, 6), (const uint32_t*)c->r9);
}
M(ctx_GetDevice) { child_GetDevice(c); }
M(ctx_Nop) { }
M(ctx_GetData) { if (ARG(c, 2) && (uint32_t)c->r9 >= 8) memset((void*)c->r8, 0, (uint32_t)c->r9); if (c->r8 && (uint32_t)c->r9 >= 4) *(uint32_t*)c->r8 = 1; RET(c, HR_OK); }
M(ctx_GetType) { RET(c, 0); }
M(ctx_GetContextFlags) { RET(c, 0); }

static unsigned long long draw_count;
M(ctx_Draw) { draw_count++; }

static const com_method ctx_methods[] = {
    { "ClearRenderTargetView", ctx_ClearRenderTargetView }, { "ClearDepthStencilView", ctx_ClearDepthStencilView },
    { "Map", ctx_Map }, { "Unmap", ctx_Unmap }, { "UpdateSubresource", ctx_UpdateSubresource }, { "GetDevice", ctx_GetDevice },
    { "GetData", ctx_GetData }, { "GetType", ctx_GetType }, { "GetContextFlags", ctx_GetContextFlags },
    { "Draw", ctx_Draw }, { "DrawIndexed", ctx_Draw }, { "DrawInstanced", ctx_Draw }, { "DrawIndexedInstanced", ctx_Draw },
    { "Begin", ctx_Nop }, { "End", ctx_Nop }, { "Flush", ctx_Nop }, { "ClearState", ctx_Nop },
    { "IASetInputLayout", ctx_Nop }, { "IASetVertexBuffers", ctx_Nop }, { "IASetIndexBuffer", ctx_Nop },
    { "IASetPrimitiveTopology", ctx_Nop }, { "VSSetShader", ctx_Nop }, { "PSSetShader", ctx_Nop }, { "GSSetShader", ctx_Nop },
    { "HSSetShader", ctx_Nop }, { "DSSetShader", ctx_Nop }, { "CSSetShader", ctx_Nop }, { "VSSetConstantBuffers", ctx_Nop },
    { "PSSetConstantBuffers", ctx_Nop }, { "GSSetConstantBuffers", ctx_Nop }, { "CSSetConstantBuffers", ctx_Nop },
    { "VSSetShaderResources", ctx_Nop }, { "PSSetShaderResources", ctx_Nop }, { "GSSetShaderResources", ctx_Nop },
    { "CSSetShaderResources", ctx_Nop }, { "VSSetSamplers", ctx_Nop }, { "PSSetSamplers", ctx_Nop }, { "GSSetSamplers", ctx_Nop },
    { "CSSetSamplers", ctx_Nop }, { "CSSetUnorderedAccessViews", ctx_Nop }, { "OMSetRenderTargets", ctx_Nop },
    { "OMSetRenderTargetsAndUnorderedAccessViews", ctx_Nop }, { "OMSetBlendState", ctx_Nop },
    { "OMSetDepthStencilState", ctx_Nop }, { "RSSetState", ctx_Nop }, { "RSSetViewports", ctx_Nop },
    { "RSSetScissorRects", ctx_Nop }, { "SetPredication", ctx_Nop }, { "Dispatch", ctx_Nop }, { "CopyResource", ctx_Nop },
    { "CopySubresourceRegion", ctx_Nop }, { "ResolveSubresource", ctx_Nop }, { "GenerateMips", ctx_Nop },
    { "PSGetShaderResources", ctx_Nop }, { NULL, NULL } };
static const com_class cls_ctx = { "Context", "ID3D11DeviceContext", ctx_methods, NULL };

typedef struct swapc {
    CAMetalLayer* layer;
    com_obj* back;
    uint32_t w, h, format;
    uint64_t hwnd;
} swapc;

static com_obj* make_backbuffer(swapc* s) {
    uint32_t d[11] = { s->w, s->h, 1, 1, s->format, 1, 0, 0, 0x28, 0, 0 };
    return make_tex2d(d, NULL);
}

M(swap_GetBuffer) {
    swapc* s = com_this(c)->host;
    __atomic_add_fetch(&s->back->refs, 1, __ATOMIC_ACQ_REL);
    com_out(ARG(c, 3), s->back);
    RET(c, HR_OK);
}
M(swap_Present) {
    swapc* s = com_this(c)->host;
    @autoreleasepool {
        id<CAMetalDrawable> d = [s->layer nextDrawable];
        res* b = R(s->back);
        if (d && b->tex) {
            id<MTLCommandBuffer> cb = [queue commandBuffer];
            id<MTLBlitCommandEncoder> bl = [cb blitCommandEncoder];
            if (d.texture.width == b->tex.width && d.texture.height == b->tex.height && d.texture.pixelFormat == b->tex.pixelFormat)
                [bl copyFromTexture:b->tex toTexture:d.texture];
            [bl endEncoding];
            [cb presentDrawable:d];
            [cb commit];
        }
    }
    static uint64_t frames;
    if (++frames % 120 == 1) fprintf(stderr, "[y0 d3d] present #%llu, %llu draws so far\n", (unsigned long long)frames, draw_count);
    RET(c, HR_OK);
}
M(swap_GetDesc) {
    swapc* s = com_this(c)->host;
    uint8_t* d = (uint8_t*)c->rdx;
    memset(d, 0, 72);
    uint32_t v[] = { s->w, s->h, 60, 1, s->format };
    memcpy(d, v, 20);
    uint32_t one = 1;
    memcpy(d + 28, &one, 4);
    uint32_t usage = 0x20, count = 2;
    memcpy(d + 36, &usage, 4);
    memcpy(d + 40, &count, 4);
    memcpy(d + 48, &s->hwnd, 8);
    memcpy(d + 56, &one, 4);
    RET(c, HR_OK);
}
M(swap_ResizeBuffers) {
    swapc* s = com_this(c)->host;
    uint32_t w = (uint32_t)c->r8, h = (uint32_t)c->r9, f = (uint32_t)ARG(c, 4);
    if (w) s->w = w;
    if (h) s->h = h;
    if (f) s->format = f;
    s->layer.drawableSize = CGSizeMake(s->w, s->h);
    s->layer.pixelFormat = mtl_format(s->format, 0);
    s->back = make_backbuffer(s);
    RET(c, HR_OK);
}
M(swap_SetFullscreenState) { RET(c, HR_OK); }
M(swap_GetFullscreenState) { if (c->rdx) *(uint32_t*)c->rdx = 0; if (c->r8) *(uint64_t*)c->r8 = 0; RET(c, HR_OK); }
M(swap_ResizeTarget) { RET(c, HR_OK); }
M(swap_GetContainingOutput) { __atomic_add_fetch(&the_output->refs, 1, __ATOMIC_ACQ_REL); com_out(c->rdx, the_output); RET(c, HR_OK); }
static const com_method swap_methods[] = {
    { "GetBuffer", swap_GetBuffer }, { "Present", swap_Present }, { "GetDesc", swap_GetDesc }, { "ResizeBuffers", swap_ResizeBuffers },
    { "SetFullscreenState", swap_SetFullscreenState }, { "GetFullscreenState", swap_GetFullscreenState },
    { "ResizeTarget", swap_ResizeTarget }, { "GetContainingOutput", swap_GetContainingOutput },
    { "GetPrivateData", child_GetPrivateData }, { "SetPrivateData", child_SetPrivateData }, { NULL, NULL } };
static const com_class cls_swap = { "SwapChain", "IDXGISwapChain", swap_methods, NULL };

M(fac_CreateSwapChain) {
    uint8_t* d = (uint8_t*)c->r8;
    swapc* s = calloc(1, sizeof *s);
    memcpy(&s->w, d, 4);
    memcpy(&s->h, d + 4, 4);
    memcpy(&s->format, d + 16, 4);
    memcpy(&s->hwnd, d + 48, 8);
    if (!s->w) s->w = 1280;
    if (!s->h) s->h = 720;
    s->layer = (__bridge CAMetalLayer*)y0_metal_layer(s->hwnd);
    if (!s->layer) { fprintf(stderr, "[y0 d3d] CreateSwapChain: no window for hwnd %llx\n", (unsigned long long)s->hwnd); RET(c, E_INVALIDARG_); return; }
    s->layer.device = dev;
    s->layer.pixelFormat = mtl_format(s->format, 0);
    s->layer.framebufferOnly = NO;
    s->layer.drawableSize = CGSizeMake(s->w, s->h);
    s->back = make_backbuffer(s);
    fprintf(stderr, "[y0 d3d] swapchain %ux%u format %u\n", s->w, s->h, s->format);
    com_out(c->r9, com_new(&cls_swap, s));
    RET(c, HR_OK);
}
M(fac_EnumAdapters) {
    if ((uint32_t)c->rdx > 0) { com_out(c->r8, NULL); RET(c, DXGI_ERROR_NOT_FOUND_); return; }
    __atomic_add_fetch(&the_adapter->refs, 1, __ATOMIC_ACQ_REL);
    com_out(c->r8, the_adapter);
    RET(c, HR_OK);
}
M(fac_MakeWindowAssociation) { RET(c, HR_OK); }
M(fac_IsCurrent) { RET(c, 1); }
static const com_method fac_methods[] = {
    { "CreateSwapChain", fac_CreateSwapChain }, { "EnumAdapters", fac_EnumAdapters }, { "EnumAdapters1", fac_EnumAdapters },
    { "MakeWindowAssociation", fac_MakeWindowAssociation }, { "IsCurrent", fac_IsCurrent },
    { "GetPrivateData", child_GetPrivateData }, { "SetPrivateData", child_SetPrivateData }, { NULL, NULL } };
static const com_class cls_factory = { "Factory", "IDXGIFactory1", fac_methods, NULL };

static void adapter_desc(uint8_t* d, int v1) {
    memset(d, 0, v1 ? 312 : 304);
    const char* name = "Apple M3 (y0host Metal)";
    for (int i = 0; name[i]; i++) ((uint16_t*)d)[i] = (uint16_t)name[i];
    uint32_t vendor = 0x106b, device = 0x1, sub = 0, rev = 0;
    memcpy(d + 256, &vendor, 4);
    memcpy(d + 260, &device, 4);
    memcpy(d + 264, &sub, 4);
    memcpy(d + 268, &rev, 4);
    uint64_t vram = (uint64_t)[dev recommendedMaxWorkingSetSize], sys = 0, shared = 8ull << 30;
    memcpy(d + 272, &vram, 8);
    memcpy(d + 280, &sys, 8);
    memcpy(d + 288, &shared, 8);
}
M(ad_GetDesc) { adapter_desc((uint8_t*)c->rdx, 0); RET(c, HR_OK); }
M(ad_GetDesc1) { adapter_desc((uint8_t*)c->rdx, 1); RET(c, HR_OK); }
M(ad_EnumOutputs) {
    if ((uint32_t)c->rdx > 0) { com_out(c->r8, NULL); RET(c, DXGI_ERROR_NOT_FOUND_); return; }
    __atomic_add_fetch(&the_output->refs, 1, __ATOMIC_ACQ_REL);
    com_out(c->r8, the_output);
    RET(c, HR_OK);
}
M(ad_GetParent) { __atomic_add_fetch(&the_factory->refs, 1, __ATOMIC_ACQ_REL); com_out(c->r8, the_factory); RET(c, HR_OK); }
M(ad_CheckInterfaceSupport) { if (c->r8) *(uint64_t*)c->r8 = 0x000b000000000000ull; RET(c, HR_OK); }
static const com_method ad_methods[] = {
    { "GetDesc", ad_GetDesc }, { "GetDesc1", ad_GetDesc1 }, { "EnumOutputs", ad_EnumOutputs }, { "GetParent", ad_GetParent },
    { "CheckInterfaceSupport", ad_CheckInterfaceSupport }, { "GetPrivateData", child_GetPrivateData },
    { "SetPrivateData", child_SetPrivateData }, { NULL, NULL } };
static const com_class cls_adapter = { "Adapter", "IDXGIAdapter1", ad_methods, NULL };

static const uint32_t out_modes[][2] = { { 1280, 720 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 } };
M(out_GetDesc) {
    uint8_t* d = (uint8_t*)c->rdx;
    memset(d, 0, 96);
    const char* n = "\\\\.\\DISPLAY1";
    for (int i = 0; n[i]; i++) ((uint16_t*)d)[i] = (uint16_t)n[i];
    int32_t rect[4] = { 0, 0, 1920, 1080 };
    memcpy(d + 64, rect, 16);
    uint32_t att = 1;
    memcpy(d + 80, &att, 4);
    RET(c, HR_OK);
}
M(out_GetDisplayModeList) {
    uint32_t fmt = (uint32_t)c->rdx;
    uint32_t* n = (uint32_t*)c->r9;
    uint8_t* list = (uint8_t*)ARG(c, 4);
    uint32_t total = 4;
    if (!list) { *n = total; RET(c, HR_OK); return; }
    uint32_t k = *n < total ? *n : total;
    for (uint32_t i = 0; i < k; i++) {
        uint32_t m[7] = { out_modes[i][0], out_modes[i][1], 60, 1, fmt, 0, 0 };
        memcpy(list + 28 * i, m, 28);
    }
    *n = k;
    RET(c, HR_OK);
}
M(out_FindClosestMatchingMode) {
    uint32_t m[7] = { 1920, 1080, 60, 1, 28, 0, 0 };
    const uint32_t* want = (const uint32_t*)c->rdx;
    if (want && want[0]) { m[0] = want[0]; m[1] = want[1]; }
    if (want && want[4]) m[4] = want[4];
    memcpy((void*)c->r8, m, 28);
    RET(c, HR_OK);
}
M(out_WaitForVBlank) { RET(c, HR_OK); }
static const com_method out_methods[] = {
    { "GetDesc", out_GetDesc }, { "GetDisplayModeList", out_GetDisplayModeList },
    { "FindClosestMatchingMode", out_FindClosestMatchingMode }, { "WaitForVBlank", out_WaitForVBlank },
    { "GetPrivateData", child_GetPrivateData }, { "SetPrivateData", child_SetPrivateData }, { NULL, NULL } };
static const com_class cls_output = { "Output", "IDXGIOutput", out_methods, NULL };

M(dxd_GetAdapter) { __atomic_add_fetch(&the_adapter->refs, 1, __ATOMIC_ACQ_REL); com_out(c->rdx, the_adapter); RET(c, HR_OK); }
M(dxd_SetGPUThreadPriority) { RET(c, HR_OK); }
M(dxd_GetGPUThreadPriority) { *(int32_t*)c->rdx = 0; RET(c, HR_OK); }
M(dxd_QueryInterface) {
    uint32_t g = iid0(c->rdx);
    com_obj* r = g == 0xdb6f6ddb ? the_device : the_dxgidev;
    __atomic_add_fetch(&r->refs, 1, __ATOMIC_ACQ_REL);
    com_out(c->r8, r);
    RET(c, HR_OK);
}
static const com_method dxd_methods[] = {
    { "QueryInterface", dxd_QueryInterface }, { "GetAdapter", dxd_GetAdapter }, { "GetParent", ad_GetParent },
    { "SetGPUThreadPriority", dxd_SetGPUThreadPriority }, { "GetGPUThreadPriority", dxd_GetGPUThreadPriority },
    { "GetPrivateData", child_GetPrivateData }, { "SetPrivateData", child_SetPrivateData }, { NULL, NULL } };
static const com_class cls_dxgidev = { "DXGIDevice", "IDXGIDevice", dxd_methods, NULL };

static void init_gpu(void) {
    if (dev) return;
    dev = MTLCreateSystemDefaultDevice();
    queue = [dev newCommandQueue];
    the_factory = com_new(&cls_factory, NULL);
    the_adapter = com_new(&cls_adapter, NULL);
    the_output = com_new(&cls_output, NULL);
    fprintf(stderr, "[y0 d3d] Metal device: %s\n", [[dev name] UTF8String]);
}

static void h_CreateDXGIFactory1(y0_ctx* c) {
    init_gpu();
    __atomic_add_fetch(&the_factory->refs, 1, __ATOMIC_ACQ_REL);
    com_out(c->rdx, the_factory);
    RET(c, HR_OK);
}

static void h_D3D11CreateDevice(y0_ctx* c) {
    init_gpu();
    if (!the_device) {
        the_device = com_new(&cls_device, NULL);
        the_ctx = com_new(&cls_ctx, NULL);
        the_dxgidev = com_new(&cls_dxgidev, NULL);
    }
    uint64_t ppdev = ARG(c, 7), pfl = ARG(c, 8), ppctx = ARG(c, 9);
    if (ppdev) { __atomic_add_fetch(&the_device->refs, 1, __ATOMIC_ACQ_REL); com_out(ppdev, the_device); }
    if (pfl) *(uint32_t*)pfl = 0xb000;
    if (ppctx) { __atomic_add_fetch(&the_ctx->refs, 1, __ATOMIC_ACQ_REL); com_out(ppctx, the_ctx); }
    fprintf(stderr, "[y0 d3d] D3D11CreateDevice ok (feature level 11_0 on Metal)\n");
    RET(c, HR_OK);
}

static void h_D3DReflect(y0_ctx* c) {
    fprintf(stderr, "[y0 d3d] D3DReflect called (shader reflection not implemented yet)\n");
    if (c->r9) *(uint64_t*)c->r9 = 0;
    RET(c, E_NOTIMPL_);
}

const y0_export y0_d3d_exports[] = {
    { "dxgi", "CreateDXGIFactory1", h_CreateDXGIFactory1 },
    { "d3d11", "D3D11CreateDevice", h_D3D11CreateDevice },
    { "d3dcompiler_43", "D3DReflect", h_D3DReflect },
};
const size_t y0_d3d_nexports = sizeof y0_d3d_exports / sizeof y0_d3d_exports[0];
