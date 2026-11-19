#include "spvx.h"
#include <pthread.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <ImageIO/ImageIO.h>
#include "com.h"
#include <string.h>
#include <mach/mach_time.h>

void* y0_metal_layer(uint64_t hwnd);

typedef struct {
    char* msl;
    char entry[64];
    int stage;
    uint32_t cb_mask, srv_mask, sampler_mask, uav_mask, srv_buf_mask, uav_buf_mask, counter_mask;
    uint32_t tg[3];
    y0_spvx_info xi;
} y0_shader_out;
int y0_translate_shader(const void* dxbc, size_t len, y0_shader_out* out);
int y0_translate_shader_ex(const void* dxbc, size_t len, y0_shader_out* out, int dual);

static id<MTLDevice> dev;
static id<MTLCommandQueue> queue;
static id<MTLCommandBuffer> cmd;
static id<MTLRenderCommandEncoder> enc;
typedef struct { uint64_t h; uint32_t n; uint8_t* k; void* v; } kc_ent;
typedef struct { kc_ent* e; uint32_t cap, used; } kcache;
static kcache pso_cache, dss_cache;
static char pso_failed;
static uint64_t kc_hash(const void* p, size_t n) {
    const uint8_t* b = p;
    uint64_t h = 1469598103934665603ull ^ n;
    size_t i = 0;
    for (; i + 8 <= n; i += 8) { uint64_t w; memcpy(&w, b + i, 8); h = (h ^ w) * 0x9E3779B97F4A7C15ull; h ^= h >> 29; }
    for (; i < n; i++) h = (h ^ b[i]) * 1099511628211ull;
    return h | 1;
}
static void** kc_slot(kcache* c, const void* k, uint32_t n) {
    if (c->used * 2 >= c->cap) {
        kcache g = { calloc(c->cap ? c->cap * 2 : 1024, sizeof(kc_ent)), c->cap ? c->cap * 2 : 1024, c->used };
        for (uint32_t i = 0; i < c->cap; i++) if (c->e[i].h) {
            uint32_t j = (uint32_t)c->e[i].h & (g.cap - 1);
            while (g.e[j].h) j = (j + 1) & (g.cap - 1);
            g.e[j] = c->e[i];
        }
        free(c->e);
        *c = g;
    }
    uint64_t h = kc_hash(k, n);
    uint32_t j = (uint32_t)h & (c->cap - 1);
    while (c->e[j].h) {
        if (c->e[j].h == h && c->e[j].n == n && !memcmp(c->e[j].k, k, n)) return &c->e[j].v;
        j = (j + 1) & (c->cap - 1);
    }
    c->e[j] = (kc_ent){ h, n, malloc(n), NULL };
    memcpy(c->e[j].k, k, n);
    c->used++;
    return &c->e[j].v;
}
static id<MTLBuffer> zero_buf;
static id<MTLTexture> dummy_tex;
static id<MTLSamplerState> dummy_samp;

#define VB_BASE 16
#define ZERO_VB 30

enum { K_TEX, K_BUF, K_VIEW, K_STATE, K_SHADER };

typedef struct isgn { char name[32]; uint32_t index, reg, comp; } isgn;

typedef struct res {
    int kind;
    uint32_t sid;
    id<MTLTexture> tex;
    id<MTLTexture> view_tex;
    id<MTLBuffer> buf;
    id<MTLFunction> fn;
    dispatch_group_t compiling;
    id<MTLSamplerState> samp;
    uint32_t desc[80];
    uint32_t format;
    uint32_t width, height, mips, array;
    uint32_t bytes;
    uint8_t* staging;
    uint32_t staging_sub, staging_type;
    uint64_t wgen;
    void* fbuf;
    int fbuf_ok, fmap_mode;
    uint64_t front_wseq;
    int nocw;
    signed char wc;
    id<MTLBuffer> rb_buf;
    id<MTLCommandBuffer> rb_cmd;
    uint32_t rb_sub, rb_valid;
    struct res* target;
    uint8_t* blob;
    uint32_t blob_len;
    isgn sig[32];
    int nsig;
    uint32_t cb_mask, srv_mask, sampler_mask, uav_mask, srv_buf_mask, uav_buf_mask, counter_mask;
    uint32_t tg[3];
    id<MTLComputePipelineState> cpso;
    id<MTLFunction> fn_dual;
    id<MTLFunction> fn_cap;
    id<MTLFunction> fn_pass;
    y0_spvx_info* xinfo;
    int cap_tried;
    id<MTLBuffer> counter;
    id<MTLTexture> counter_tex;
    id<MTLTexture> buf_tex;
    __unsafe_unretained id<MTLBuffer> buf_tex_src;
    int gpu_written;
    uint32_t occ_slots[64];
    int occ_n;
    _Atomic uint64_t occ_end_gen;
    _Atomic uint32_t occ_front_ends, occ_ends;
    uint32_t buf_off;
    int writes_layer;
    uint64_t id;
    com_obj* self;
    char* msl;
    char entry[64];
} res;

static id<MTLTexture> buffer_view(res* v, int write);
struct res;
static void gpu_sync(struct res* r);
static id<MTLTexture> dummy_buf(void);
static uint64_t next_id = 1;
static res* R(com_obj* o) {
    if (!o) return NULL;
    res* r = (res*)o->host;
    r->self = o;
    return r;
}

static MTLPixelFormat mtl_format(uint32_t f, int depth) {
    switch (f) {
    case 1: case 2: return MTLPixelFormatRGBA32Float;
    case 3: return MTLPixelFormatRGBA32Uint;
    case 4: return MTLPixelFormatRGBA32Sint;
    case 9: case 10: return MTLPixelFormatRGBA16Float;
    case 11: return MTLPixelFormatRGBA16Unorm;
    case 12: return MTLPixelFormatRGBA16Uint;
    case 13: return MTLPixelFormatRGBA16Snorm;
    case 14: return MTLPixelFormatRGBA16Sint;
    case 15: case 16: return MTLPixelFormatRG32Float;
    case 17: return MTLPixelFormatRG32Uint;
    case 19: case 20: case 21: case 22: return MTLPixelFormatDepth32Float_Stencil8;
    case 23: case 24: return MTLPixelFormatRGB10A2Unorm;
    case 25: return MTLPixelFormatRGB10A2Uint;
    case 26: return MTLPixelFormatRG11B10Float;
    case 27: case 28: return MTLPixelFormatRGBA8Unorm;
    case 29: return MTLPixelFormatRGBA8Unorm_sRGB;
    case 30: return MTLPixelFormatRGBA8Uint;
    case 31: return MTLPixelFormatRGBA8Snorm;
    case 32: return MTLPixelFormatRGBA8Sint;
    case 33: case 34: return MTLPixelFormatRG16Float;
    case 35: return MTLPixelFormatRG16Unorm;
    case 36: return MTLPixelFormatRG16Uint;
    case 37: return MTLPixelFormatRG16Snorm;
    case 38: return MTLPixelFormatRG16Sint;
    case 39: return depth ? MTLPixelFormatDepth32Float : MTLPixelFormatR32Float;
    case 40: return MTLPixelFormatDepth32Float;
    case 41: return MTLPixelFormatR32Float;
    case 42: return MTLPixelFormatR32Uint;
    case 43: return MTLPixelFormatR32Sint;
    case 44: case 45: case 46: case 47: return MTLPixelFormatDepth32Float_Stencil8;
    case 48: case 49: return MTLPixelFormatRG8Unorm;
    case 50: return MTLPixelFormatRG8Uint;
    case 51: return MTLPixelFormatRG8Snorm;
    case 53: return depth ? MTLPixelFormatDepth16Unorm : MTLPixelFormatR16Float;
    case 54: return MTLPixelFormatR16Float;
    case 55: return MTLPixelFormatDepth16Unorm;
    case 56: return depth ? MTLPixelFormatDepth16Unorm : MTLPixelFormatR16Unorm;
    case 57: return MTLPixelFormatR16Uint;
    case 58: return MTLPixelFormatR16Snorm;
    case 59: return MTLPixelFormatR16Sint;
    case 60: case 61: return MTLPixelFormatR8Unorm;
    case 62: return MTLPixelFormatR8Uint;
    case 63: return MTLPixelFormatR8Snorm;
    case 65: return MTLPixelFormatA8Unorm;
    case 70: case 71: return MTLPixelFormatBC1_RGBA;
    case 72: return MTLPixelFormatBC1_RGBA_sRGB;
    case 73: case 74: return MTLPixelFormatBC2_RGBA;
    case 75: return MTLPixelFormatBC2_RGBA_sRGB;
    case 76: case 77: return MTLPixelFormatBC3_RGBA;
    case 78: return MTLPixelFormatBC3_RGBA_sRGB;
    case 79: case 80: return MTLPixelFormatBC4_RUnorm;
    case 81: return MTLPixelFormatBC4_RSnorm;
    case 82: case 83: return MTLPixelFormatBC5_RGUnorm;
    case 84: return MTLPixelFormatBC5_RGSnorm;
    case 85: return MTLPixelFormatB5G6R5Unorm;
    case 86: return MTLPixelFormatBGR5A1Unorm;
    case 87: case 88: case 90: return MTLPixelFormatBGRA8Unorm;
    case 91: case 93: return MTLPixelFormatBGRA8Unorm_sRGB;
    case 94: case 95: return MTLPixelFormatBC6H_RGBUfloat;
    case 96: return MTLPixelFormatBC6H_RGBFloat;
    case 97: case 98: return MTLPixelFormatBC7_RGBAUnorm;
    case 99: return MTLPixelFormatBC7_RGBAUnorm_sRGB;
    default: return MTLPixelFormatInvalid;
    }
}

static int is_depth_format(MTLPixelFormat p) {
    return p == MTLPixelFormatDepth32Float_Stencil8 || p == MTLPixelFormatDepth32Float || p == MTLPixelFormatDepth16Unorm;
}

static uint32_t block_bytes(uint32_t f) {
    if ((f >= 70 && f <= 72) || (f >= 79 && f <= 81)) return 8;
    if ((f >= 73 && f <= 78) || (f >= 82 && f <= 84) || (f >= 94 && f <= 99)) return 16;
    return 0;
}

static uint32_t pixel_bytes(uint32_t f) {
    if (f >= 1 && f <= 4) return 16;
    if (f >= 5 && f <= 8) return 12;
    if (f >= 9 && f <= 22) return 8;
    if (f >= 48 && f <= 59) return 2;
    if (f == 85 || f == 86) return 2;
    if (f >= 60 && f <= 65) return 1;
    return 4;
}

static MTLVertexFormat vtx_format(uint32_t f) {
    switch (f) {
    case 2: return MTLVertexFormatFloat4;
    case 3: return MTLVertexFormatUInt4;
    case 4: return MTLVertexFormatInt4;
    case 6: return MTLVertexFormatFloat3;
    case 7: return MTLVertexFormatUInt3;
    case 8: return MTLVertexFormatInt3;
    case 10: return MTLVertexFormatHalf4;
    case 11: return MTLVertexFormatUShort4Normalized;
    case 12: return MTLVertexFormatUShort4;
    case 13: return MTLVertexFormatShort4Normalized;
    case 14: return MTLVertexFormatShort4;
    case 16: return MTLVertexFormatFloat2;
    case 17: return MTLVertexFormatUInt2;
    case 18: return MTLVertexFormatInt2;
    case 24: return MTLVertexFormatUInt1010102Normalized;
    case 28: return MTLVertexFormatUChar4Normalized;
    case 30: return MTLVertexFormatUChar4;
    case 31: return MTLVertexFormatChar4Normalized;
    case 32: return MTLVertexFormatChar4;
    case 34: return MTLVertexFormatHalf2;
    case 35: return MTLVertexFormatUShort2Normalized;
    case 36: return MTLVertexFormatUShort2;
    case 37: return MTLVertexFormatShort2Normalized;
    case 38: return MTLVertexFormatShort2;
    case 41: return MTLVertexFormatFloat;
    case 42: return MTLVertexFormatUInt;
    case 43: return MTLVertexFormatInt;
    case 49: return MTLVertexFormatUChar2Normalized;
    case 54: return MTLVertexFormatHalf;
    case 87: return MTLVertexFormatUChar4Normalized_BGRA;
    default: return MTLVertexFormatInvalid;
    }
}

static uint32_t vtx_size(uint32_t f) {
    switch (vtx_format(f)) {
    case MTLVertexFormatFloat4: case MTLVertexFormatUInt4: case MTLVertexFormatInt4: return 16;
    case MTLVertexFormatFloat3: case MTLVertexFormatUInt3: case MTLVertexFormatInt3: return 12;
    case MTLVertexFormatFloat2: case MTLVertexFormatUInt2: case MTLVertexFormatInt2: case MTLVertexFormatHalf4:
    case MTLVertexFormatUShort4Normalized: case MTLVertexFormatUShort4: case MTLVertexFormatShort4Normalized: case MTLVertexFormatShort4: return 8;
    case MTLVertexFormatUChar2Normalized: case MTLVertexFormatHalf: return 2;
    default: return 4;
    }
}

static uint64_t cmd_gen, frame_no;
static int gs_mode;
static _Atomic long live_res[5];
static uint32_t max_latency = 3;
static pthread_mutex_t frame_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t frame_cv = PTHREAD_COND_INITIALIZER;
static double gpu_ms_sum;
static _Atomic uint64_t frame_done;
static _Atomic uint64_t done_gen;
static void begin_cmd(void) {
    if (cmd) return;
    cmd = [queue commandBuffer];
    cmd_gen++;
    uint64_t my_gen = cmd_gen;
    [cmd addCompletedHandler:^(id<MTLCommandBuffer> b) {
        uint64_t dg = done_gen;
        while (dg < my_gen && !__atomic_compare_exchange_n((uint64_t*)&done_gen, &dg, my_gen, 1, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {}
        double g = b.GPUEndTime - b.GPUStartTime;
        if (g > 0) gpu_ms_sum += g * 1000;
    }];
}
typedef struct { uint64_t frame; void* buf; } pool_ent;
typedef struct { uint32_t len, head, tail, cap; pool_ent* q; } pool_bucket;
static pool_bucket pool[512];
static pool_bucket* pool_for(uint32_t len) {
    uint32_t j = (len * 2654435761u) & 511;
    for (int k = 0; k < 512; k++, j = (j + 1) & 511) {
        if (pool[j].len == len) return &pool[j];
        if (!pool[j].len) { pool[j].len = len; return &pool[j]; }
    }
    return NULL;
}
static id<MTLBuffer> pool_get(pool_bucket* b, uint32_t len) {
    if (b && b->head != b->tail && b->q[b->tail].frame <= frame_done) {
        id<MTLBuffer> r = (__bridge_transfer id<MTLBuffer>)b->q[b->tail].buf;
        b->tail = (b->tail + 1) % b->cap;
        return r;
    }
    return [dev newBufferWithLength:len options:MTLResourceStorageModeShared];
}
static void pool_put(pool_bucket* b, id<MTLBuffer> buf) {
    if (!b) return;
    if (!b->cap || (b->head + 1) % b->cap == b->tail) {
        uint32_t nc = b->cap ? b->cap * 2 : 64, n = 0;
        pool_ent* q = malloc(nc * sizeof *q);
        for (uint32_t i = b->tail; i != b->head; i = (i + 1) % b->cap) q[n++] = b->q[i];
        free(b->q);
        b->q = q; b->cap = nc; b->tail = 0; b->head = n;
    }
    b->q[b->head] = (pool_ent){ frame_no + 1, (__bridge_retained void*)buf };
    b->head = (b->head + 1) % b->cap;
}
static void pass_close(void);
static void end_enc_raw(void) { if (enc) { pass_close(); [enc endEncoding]; enc = nil; } }
typedef struct { id<MTLTexture> t; int depth; float rgba[4], d; uint8_t s; uint32_t flags; } pclear;
static pclear pend[32];
static int npend;
static id<MTLTexture> clear_root(id<MTLTexture> t) { id<MTLTexture> r = t.parentTexture; return r ? r : t; }
static int clear_fits(pclear* p, pclear** g, int n) {
    id<MTLTexture> t = p->t, t0 = g[0]->t;
    if (t.width != t0.width || t.height != t0.height || t.sampleCount != t0.sampleCount) return 0;
    int colors = 0;
    for (int i = 0; i < n; i++) {
        if (clear_root(g[i]->t) == clear_root(t)) return 0;
        if (g[i]->depth && p->depth) return 0;
        colors += !g[i]->depth;
    }
    return p->depth || colors < 8;
}
static void clear_group(pclear** g, int n) {
    MTLRenderPassDescriptor* rp = [MTLRenderPassDescriptor renderPassDescriptor];
    int ci = 0;
    for (int i = 0; i < n; i++) {
        pclear* p = g[i];
        if (p->depth) {
            rp.depthAttachment.texture = p->t;
            rp.depthAttachment.loadAction = (p->flags & 1) ? MTLLoadActionClear : MTLLoadActionLoad;
            rp.depthAttachment.clearDepth = p->d;
            rp.depthAttachment.storeAction = MTLStoreActionStore;
            if (p->t.pixelFormat == MTLPixelFormatDepth32Float_Stencil8) {
                rp.stencilAttachment.texture = p->t;
                rp.stencilAttachment.loadAction = (p->flags & 2) ? MTLLoadActionClear : MTLLoadActionLoad;
                rp.stencilAttachment.clearStencil = p->s;
                rp.stencilAttachment.storeAction = MTLStoreActionStore;
            }
        } else {
            rp.colorAttachments[ci].texture = p->t;
            rp.colorAttachments[ci].loadAction = MTLLoadActionClear;
            rp.colorAttachments[ci].clearColor = MTLClearColorMake(p->rgba[0], p->rgba[1], p->rgba[2], p->rgba[3]);
            rp.colorAttachments[ci].storeAction = MTLStoreActionStore;
            ci++;
        }
    }
    [[cmd renderCommandEncoderWithDescriptor:rp] endEncoding];
}
static void clear_batch(pclear** list, int n) {
    int done[32] = { 0 };
    for (int i = 0; i < n; i++) {
        if (done[i]) continue;
        pclear* g[32];
        int ng = 0;
        g[ng++] = list[i];
        done[i] = 1;
        for (int j = i + 1; j < n; j++) if (!done[j] && clear_fits(list[j], g, ng)) { g[ng++] = list[j]; done[j] = 1; }
        clear_group(g, ng);
    }
}
static void flush_clears(void) {
    if (!npend) return;
    begin_cmd();
    pclear* l[32];
    for (int i = 0; i < npend; i++) l[i] = &pend[i];
    clear_batch(l, npend);
    for (int i = 0; i < npend; i++) pend[i].t = nil;
    npend = 0;
}
static void end_enc(void) { end_enc_raw(); flush_clears(); }

static void blit_upload_to(id<MTLCommandBuffer> cb, res* r, uint32_t sub, const uint8_t* data, uint32_t pitch, uint32_t slice, const uint32_t* box);
static void blit_upload(res* r, uint32_t sub, const uint8_t* data, uint32_t pitch, uint32_t slice, const uint32_t* box) {
    begin_cmd();
    end_enc();
    r->wgen = cmd_gen;
    r->rb_valid = 0;
    blit_upload_to(cmd, r, sub, data, pitch, slice, box);
}
static void blit_upload_to(id<MTLCommandBuffer> cb, res* r, uint32_t sub, const uint8_t* data, uint32_t pitch, uint32_t slice, const uint32_t* box) {
    if (!r->tex) return;
    uint32_t mip = sub % r->mips, layer = sub / r->mips;
    uint32_t w = r->width >> mip, h = r->height >> mip;
    if (!w) w = 1;
    if (!h) h = 1;
    uint32_t dp = 1;
    if (r->tex.textureType == MTLTextureType3D) { dp = (uint32_t)r->tex.depth >> mip; if (!dp) dp = 1; }
    MTLOrigin o = MTLOriginMake(0, 0, 0);
    MTLSize sz = MTLSizeMake(w, h, dp);
    if (box) { o = MTLOriginMake(box[0], box[1], dp > 1 ? box[2] : 0); sz = MTLSizeMake(box[3] - box[0], box[4] - box[1], dp > 1 ? box[5] - box[2] : 1); dp = (uint32_t)sz.depth; }
    uint32_t bb = block_bytes(r->format);
    uint32_t rows = bb ? (uint32_t)(sz.height + 3) / 4 : (uint32_t)sz.height;
    if (!pitch) pitch = bb ? (uint32_t)((sz.width + 3) / 4) * bb : (uint32_t)sz.width * pixel_bytes(r->format);
    if (is_depth_format(r->tex.pixelFormat)) return;
    size_t img = (dp > 1 && slice) ? slice : (size_t)pitch * rows;
    size_t n = img * (dp - 1) + (size_t)pitch * rows;
    id<MTLBuffer> st = [dev newBufferWithBytes:data length:n options:MTLResourceStorageModeShared];
    id<MTLBlitCommandEncoder> bl = [cb blitCommandEncoder];
    [bl copyFromBuffer:st sourceOffset:0 sourceBytesPerRow:pitch sourceBytesPerImage:img sourceSize:sz toTexture:r->tex
      destinationSlice:layer destinationLevel:mip destinationOrigin:o];
    [bl endEncoding];
}

static void unsync_res(res* r);
static pthread_mutex_t pool_lock = PTHREAD_MUTEX_INITIALIZER;
static void rename_buffer(res* r, int keep) {
    uint32_t len = r->bytes ? r->bytes : 16;
    pthread_mutex_lock(&pool_lock);
    pool_bucket* pb = pool_for(len);
    id<MTLBuffer> nb = pool_get(pb, len);
    if (keep && r->buf) memcpy([nb contents], [r->buf contents], r->bytes);
    if (r->buf) pool_put(pb, r->buf);
    pthread_mutex_unlock(&pool_lock);
    r->buf = nb;
    r->fbuf_ok = 0;
    unsync_res(r);
}

static int cs_on;
typedef struct { void (*fn)(void*); void* host; } grave;
static grave* graves;
static int ngraves, capgraves;
static pthread_mutex_t grave_lock = PTHREAD_MUTEX_INITIALIZER;
static void grave_push(void (*fn)(void*), void* host) {
    pthread_mutex_lock(&grave_lock);
    if (ngraves == capgraves) { capgraves = capgraves ? capgraves * 2 : 256; graves = realloc(graves, capgraves * sizeof *graves); }
    graves[ngraves++] = (grave){ fn, host };
    pthread_mutex_unlock(&grave_lock);
}
static void destroy_res_now(void* h);
static void destroy_res(void* h) { if (cs_on) grave_push(destroy_res_now, h); else destroy_res_now(h); }
static void com_defer_cs(void (*fn)(void*), void* arg) { if (cs_on) grave_push(fn, arg); else fn(arg); }
static void enc_forget(struct res* r);
static void destroy_res_now(void* h) {
    res* r = h;
    if (r->compiling) dispatch_group_wait(r->compiling, DISPATCH_TIME_FOREVER);
    enc_forget(r);
    live_res[r->kind]--;
    free(r->staging);
    free(r->blob);
    r->tex = nil; r->view_tex = nil; r->buf = nil; r->fn = nil; r->samp = nil; r->rb_buf = nil; r->rb_cmd = nil; r->cpso = nil; r->buf_tex = nil;
    r->fn_dual = nil; r->counter = nil; r->counter_tex = nil; r->fn_cap = nil; r->fn_pass = nil;
    free(r->xinfo);
    free(r);
}

static res* new_res(int kind) { res* r = calloc(1, sizeof *r); r->kind = kind; r->id = next_id++; live_res[kind]++; return r; }

#define M(n) static void n(y0_ctx* c)

static const com_class cls_buffer, cls_tex2d, cls_tex3d, cls_view_srv, cls_view_rtv, cls_view_dsv, cls_view_uav, cls_vs, cls_ps,
    cls_gs, cls_cs, cls_hs, cls_ds, cls_layout, cls_query, cls_ctx, cls_device, cls_dxgidev, cls_adapter, cls_output, cls_factory,
    cls_swap, cls_sampler, cls_blend, cls_depth, cls_raster;

static com_obj* the_device;
static com_obj* the_ctx;
static com_obj* the_dxgidev;
static com_obj* the_factory;
static com_obj* the_adapter;
static com_obj* the_output;

static uint32_t iid0(uint64_t p) { return p ? *(uint32_t*)p : 0; }
static void addref(com_obj* o) { if (o) __atomic_add_fetch(&o->refs, 1, __ATOMIC_ACQ_REL); }

M(res_GetType) { res* r = R(com_this(c)); *(uint32_t*)c->rdx = r->buf ? 1 : com_this(c)->cls == &cls_tex3d ? 4 : 3; }
M(res_GetDesc) { res* r = R(com_this(c)); memcpy((void*)c->rdx, r->desc, r->buf ? 24 : 44); }
M(child_GetDevice) { addref(the_device); com_out(c->rdx, the_device); }
M(res_SetEvictionPriority) { }
M(res_GetEvictionPriority) { RET(c, 0); }
M(tex_QueryInterface) {
    com_obj* o = com_this(c);
    uint32_t g = iid0(c->rdx);
    if (g == 0x6f15aaf2 || g == 0xdc8e63f3 || g == 0x1841e5c8 || g == 0xcafcb56c || g == 0x48570b85 || g == 0x00000000) {
        addref(o);
        com_out(c->r8, o);
        RET(c, HR_OK);
        return;
    }
    com_out(c->r8, NULL);
    RET(c, E_NOINTERFACE_);
}

static const com_method res_methods[] = {
    { "GetType", res_GetType }, { "GetDesc", res_GetDesc }, { "GetDevice", child_GetDevice },
    { "SetEvictionPriority", res_SetEvictionPriority },
    { "GetEvictionPriority", res_GetEvictionPriority }, { "QueryInterface", tex_QueryInterface }, { NULL, NULL } };
static const com_class cls_buffer = { "Buffer", "ID3D11Buffer", res_methods, destroy_res };
static const com_class cls_tex2d = { "Texture2D", "ID3D11Texture2D", res_methods, destroy_res };
static const com_class cls_tex3d = { "Texture3D", "ID3D11Texture3D", res_methods, destroy_res };

M(view_GetResource) {
    res* r = R(com_this(c));
    com_obj* t = r->desc[79] ? *(com_obj**)&r->desc[76] : NULL;
    addref(t);
    com_out(c->rdx, t);
}
M(view_GetDesc) { res* r = R(com_this(c)); memcpy((void*)c->rdx, r->desc, 40); }
static const com_method view_methods[] = {
    { "GetResource", view_GetResource }, { "GetDesc", view_GetDesc }, { "GetDevice", child_GetDevice },
    { NULL, NULL } };
static const com_class cls_view_srv = { "SRV", "ID3D11ShaderResourceView", view_methods, destroy_res };
static const com_class cls_view_rtv = { "RTV", "ID3D11RenderTargetView", view_methods, destroy_res };
static const com_class cls_view_dsv = { "DSV", "ID3D11DepthStencilView", view_methods, destroy_res };
static const com_class cls_view_uav = { "UAV", "ID3D11UnorderedAccessView", view_methods, destroy_res };

#define STATE_DESC(name, n) \
    M(name) { res* r = R(com_this(c)); memcpy((void*)c->rdx, r->desc, n); } \
    static const com_method name##_methods[] = { { "GetDesc", name }, { "GetDevice", child_GetDevice }, { NULL, NULL } }
STATE_DESC(sampler_GetDesc, 52);
STATE_DESC(blend_GetDesc, 264);
STATE_DESC(depth_GetDesc, 52);
STATE_DESC(raster_GetDesc, 40);
STATE_DESC(query_GetDesc, 8);
static uint32_t query_size(uint32_t t) {
    switch (t) {
    case 0: case 5: return 4;
    case 1: case 2: return 8;
    case 3: return 16;
    case 4: return 88;
    default: return t <= 15 ? (t & 1 ? 4 : 16) : 0;
    }
}
M(query_GetDataSize) { RET(c, query_size(R(com_this(c))->desc[0])); }
static const com_method query_methods[] = {
    { "GetDesc", query_GetDesc }, { "GetDataSize", query_GetDataSize }, { "GetDevice", child_GetDevice }, { NULL, NULL } };
static const com_method state_methods[] = {
    { "GetDevice", child_GetDevice }, { NULL, NULL } };
static const com_class cls_sampler = { "Sampler", "ID3D11SamplerState", sampler_GetDesc_methods, destroy_res };
static const com_class cls_blend = { "Blend", "ID3D11BlendState", blend_GetDesc_methods, destroy_res };
static const com_class cls_depth = { "DepthStencilState", "ID3D11DepthStencilState", depth_GetDesc_methods, destroy_res };
static const com_class cls_raster = { "Rasterizer", "ID3D11RasterizerState", raster_GetDesc_methods, destroy_res };
static const com_class cls_vs = { "VS", "ID3D11VertexShader", state_methods, destroy_res };
static const com_class cls_ps = { "PS", "ID3D11PixelShader", state_methods, destroy_res };
static const com_class cls_gs = { "GS", "ID3D11GeometryShader", state_methods, destroy_res };
static const com_class cls_cs = { "CS", "ID3D11ComputeShader", state_methods, destroy_res };
static const com_class cls_hs = { "HS", "ID3D11HullShader", state_methods, destroy_res };
static const com_class cls_ds = { "DS", "ID3D11DomainShader", state_methods, destroy_res };
static const com_class cls_layout = { "InputLayout", "ID3D11InputLayout", state_methods, destroy_res };
static const com_class cls_query = { "Query", "ID3D11Query", query_methods, destroy_res };

static com_obj* make_buffer(const uint32_t* desc, const uint8_t* init) {
    res* r = new_res(K_BUF);
    memcpy(r->desc, desc, 24);
    r->bytes = desc[0];
    r->buf = [dev newBufferWithLength:r->bytes ? (r->bytes + 15) & ~15u : 16 options:MTLResourceStorageModeShared];
    if (init && *(uint64_t*)init) memcpy([r->buf contents], *(void**)init, r->bytes);
    return com_new(&cls_buffer, r);
}

static com_obj* make_tex2d(const uint32_t* desc, const uint8_t* init) {
    res* r = new_res(K_TEX);
    memcpy(r->desc, desc, 44);
    r->width = desc[0];
    r->height = desc[1];
    r->mips = desc[2];
    r->array = desc[3] ? desc[3] : 1;
    r->format = desc[4];
    uint32_t bind = desc[8];
    int depth = (bind & 0x40) != 0 || r->format == 40 || r->format == 55 || r->format == 20;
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
    if (r->array > 1) {
        int cube = (desc[10] & 4) && r->array % 6 == 0;
        td.textureType = cube ? (r->array == 6 ? MTLTextureTypeCube : MTLTextureTypeCubeArray) : MTLTextureType2DArray;
        td.arrayLength = cube ? r->array / 6 : r->array;
    }
    if (desc[5] > 1) { td.textureType = MTLTextureType2DMultisample; td.sampleCount = desc[5]; td.mipmapLevelCount = 1; r->mips = 1; }
    td.usage = MTLTextureUsageShaderRead | MTLTextureUsagePixelFormatView | ((bind & 0xE0) ? MTLTextureUsageRenderTarget : 0) | ((bind & 0x80) ? MTLTextureUsageShaderWrite : 0);
    td.storageMode = MTLStorageModePrivate;
    r->tex = [dev newTextureWithDescriptor:td];
    if (init) {
        id<MTLCommandBuffer> cb = [queue commandBuffer];
        for (uint32_t s = 0; s < r->mips * r->array; s++) {
            const uint8_t* sd = init + 16 * s;
            if (*(uint64_t*)sd) blit_upload_to(cb, r, s, *(const uint8_t**)sd, *(uint32_t*)(sd + 8), *(uint32_t*)(sd + 12), NULL);
        }
        [cb commit];
    }
    return com_new(&cls_tex2d, r);
}

M(dev_CreateBuffer) {
    if (!c->r9) { RET(c, 1); return; }
    com_out(c->r9, make_buffer((const uint32_t*)c->rdx, (const uint8_t*)c->r8));
    RET(c, HR_OK);
}
M(dev_CreateTexture2D) {
    if (!c->r9) { RET(c, 1); return; }
    com_out(c->r9, make_tex2d((const uint32_t*)c->rdx, (const uint8_t*)c->r8));
    RET(c, HR_OK);
}
M(dev_CreateTexture3D) {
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
    td.usage = MTLTextureUsageShaderRead | MTLTextureUsagePixelFormatView | ((d[7] & 0x80) ? MTLTextureUsageShaderWrite : 0);
    r->tex = [dev newTextureWithDescriptor:td];
    const uint8_t* init = (const uint8_t*)c->r8;
    if (init && *(uint64_t*)init) {
        uint32_t pitch = *(uint32_t*)(init + 8), slice = *(uint32_t*)(init + 12);
        [r->tex replaceRegion:MTLRegionMake3D(0, 0, 0, d[0], d[1], d[2]) mipmapLevel:0 slice:0 withBytes:*(void**)init bytesPerRow:pitch bytesPerImage:slice];
    }
    com_out(c->r9, com_new(&cls_tex3d, r));
    RET(c, HR_OK);
}

static com_obj* make_view(const com_class* cls, com_obj* target, const uint32_t* desc) {
    res* v = new_res(K_VIEW);
    res* t = R(target);
    if (desc) memcpy(v->desc, desc, 40);
    else if (t) v->desc[0] = t->format;
    memcpy(&v->desc[76], &target, 8);
    v->desc[79] = 1;
    v->target = t;
    addref(target);
    if (t && t->tex) {
        uint32_t f = v->desc[0];
        MTLPixelFormat pf = mtl_format(f, cls == &cls_view_dsv);
        v->view_tex = t->tex;
        if ((cls == &cls_view_srv || cls == &cls_view_rtv || cls == &cls_view_uav) && pf != MTLPixelFormatInvalid && pf != t->tex.pixelFormat && !is_depth_format(t->tex.pixelFormat))
            v->view_tex = [t->tex newTextureViewWithPixelFormat:pf];
        if (cls == &cls_view_srv && desc && t->tex.textureType != MTLTextureType2DMultisample) {
            uint32_t dim = desc[1], most = 0, levels = ~0u, first = 0, count = ~0u;
            if (dim == 2 || dim == 4 || dim == 8 || dim == 9) { most = desc[2]; levels = desc[3]; }
            else if (dim == 3 || dim == 5) { most = desc[2]; levels = desc[3]; first = desc[4]; count = desc[5]; }
            else if (dim == 10) { most = desc[2]; levels = desc[3]; first = desc[4]; count = desc[5] * 6; }
            MTLTextureType type = t->tex.textureType;
            NSUInteger total = t->tex.mipmapLevelCount;
            NSUInteger slices = type == MTLTextureTypeCube ? 6 : type == MTLTextureTypeCubeArray ? t->tex.arrayLength * 6 : type == MTLTextureType2DArray ? t->tex.arrayLength : 1;
            if (most >= total) most = 0;
            if (levels == ~0u || most + levels > total || !levels) levels = (uint32_t)(total - most);
            if (count == ~0u || first + count > slices || !count) count = (uint32_t)(slices - first);
            if (dim == 4 && type == MTLTextureType2DArray) { type = MTLTextureType2D; count = 1; }
            else if (dim == 5 && type == MTLTextureType2D) type = MTLTextureType2DArray;
            else if (dim == 5 && (type == MTLTextureTypeCube || type == MTLTextureTypeCubeArray)) type = MTLTextureType2DArray;
            else if (dim == 9 && type == MTLTextureTypeCubeArray) { type = MTLTextureTypeCube; count = 6; }
            if (most || levels != total || type != t->tex.textureType || first || count != slices) {
                MTLPixelFormat vf = v->view_tex.pixelFormat;
                v->view_tex = [t->tex newTextureViewWithPixelFormat:vf textureType:type levels:NSMakeRange(most, levels) slices:NSMakeRange(first, count)];
            }
        }
        if (cls == &cls_view_uav && desc && (desc[1] == 4 || desc[1] == 5) && t->tex.textureType != MTLTextureType3D) {
            MTLTextureType type = desc[1] == 5 ? MTLTextureType2DArray : MTLTextureType2D;
            NSUInteger slices = t->tex.textureType == MTLTextureTypeCube ? 6 : t->tex.textureType == MTLTextureTypeCubeArray ? t->tex.arrayLength * 6 : t->tex.textureType == MTLTextureType2DArray ? t->tex.arrayLength : 1;
            uint32_t mip = desc[2], first = desc[1] == 5 ? desc[3] : 0, count = desc[1] == 5 ? desc[4] : 1;
            if (mip >= t->tex.mipmapLevelCount) mip = 0;
            if (first >= slices) first = 0;
            if (count == ~0u || !count || first + count > slices) count = (uint32_t)(slices - first);
            if (type != t->tex.textureType || mip || t->tex.mipmapLevelCount > 1 || first || count != slices)
                v->view_tex = [t->tex newTextureViewWithPixelFormat:v->view_tex.pixelFormat textureType:type levels:NSMakeRange(mip, 1) slices:NSMakeRange(first, count)];
        }
        if ((cls == &cls_view_rtv || cls == &cls_view_dsv) && desc) {
            int dsv = cls == &cls_view_dsv;
            uint32_t dim = desc[1], mip = desc[dsv ? 3 : 2], first = desc[dsv ? 4 : 3];
            int single = dsv ? dim == 3 : dim == 4;
            int arr = dsv ? dim == 4 : dim == 5;
            MTLPixelFormat vf = v->view_tex.pixelFormat;
            if (single && t->tex.mipmapLevelCount > 1 && t->tex.textureType == MTLTextureType2D)
                v->view_tex = [t->tex newTextureViewWithPixelFormat:vf textureType:MTLTextureType2D levels:NSMakeRange(mip, 1) slices:NSMakeRange(0, 1)];
            else if (arr && t->tex.textureType != MTLTextureType2D)
                v->view_tex = [t->tex newTextureViewWithPixelFormat:vf textureType:MTLTextureType2D levels:NSMakeRange(mip, 1) slices:NSMakeRange(first, 1)];
        }
    }
    if (cls == &cls_view_srv && t && t->tex && (v->desc[0] == 47 || v->desc[0] == 22) && t->tex.pixelFormat == MTLPixelFormatDepth32Float_Stencil8) {
        id<MTLTexture> b = v->view_tex;
        NSUInteger sl = b.textureType == MTLTextureTypeCube ? 6 : b.textureType == MTLTextureTypeCubeArray ? b.arrayLength * 6 : b.arrayLength;
        v->view_tex = [b newTextureViewWithPixelFormat:MTLPixelFormatX32_Stencil8 textureType:b.textureType levels:NSMakeRange(0, b.mipmapLevelCount) slices:NSMakeRange(0, sl) swizzle:MTLTextureSwizzleChannelsMake(MTLTextureSwizzleRed, MTLTextureSwizzleRed, MTLTextureSwizzleZero, MTLTextureSwizzleOne)];
    }
    if (cls == &cls_view_uav && desc && t && t->buf && desc[1] == 1 && (desc[4] & 6)) {
        v->counter = [dev newBufferWithLength:16 options:MTLResourceStorageModeShared];
        v->counter_tex = [v->counter newTextureWithDescriptor:[MTLTextureDescriptor textureBufferDescriptorWithPixelFormat:MTLPixelFormatR32Uint width:1 resourceOptions:MTLResourceStorageModeShared usage:MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite] offset:0 bytesPerRow:16];
    }
    return com_new(cls, v);
}
M(dev_CreateShaderResourceView) { com_out(c->r9, make_view(&cls_view_srv, (com_obj*)c->rdx, (const uint32_t*)c->r8)); RET(c, HR_OK); }
M(dev_CreateRenderTargetView) { com_out(c->r9, make_view(&cls_view_rtv, (com_obj*)c->rdx, (const uint32_t*)c->r8)); RET(c, HR_OK); }
M(dev_CreateDepthStencilView) { com_out(c->r9, make_view(&cls_view_dsv, (com_obj*)c->rdx, (const uint32_t*)c->r8)); RET(c, HR_OK); }
M(dev_CreateUnorderedAccessView) { com_out(c->r9, make_view(&cls_view_uav, (com_obj*)c->rdx, (const uint32_t*)c->r8)); RET(c, HR_OK); }

static void parse_isgn(res* r) {
    const uint8_t* b = r->blob;
    if (!b || r->blob_len < 32 || memcmp(b, "DXBC", 4)) return;
    uint32_t nch = *(const uint32_t*)(b + 28);
    for (uint32_t k = 0; k < nch; k++) {
        uint32_t off = *(const uint32_t*)(b + 32 + 4 * k);
        if (memcmp(b + off, "ISGN", 4)) continue;
        const uint8_t* ch = b + off + 8;
        uint32_t n = *(const uint32_t*)ch;
        for (uint32_t i = 0; i < n && r->nsig < 32; i++) {
            const uint32_t* e = (const uint32_t*)(ch + 8 + 24 * i);
            isgn* s = &r->sig[r->nsig++];
            snprintf(s->name, sizeof s->name, "%s", (const char*)(ch + e[0]));
            s->index = e[1];
            s->comp = e[3];
            s->reg = e[4];
            if (e[2] != 0) r->nsig--;
        }
    }
}

static id<MTLFunction> y0_mkfn(id<MTLLibrary> lib, NSString* name) {
    id<MTLFunction> f = [lib newFunctionWithName:name constantValues:[MTLFunctionConstantValues new] error:nil];
    return f ? f : [lib newFunctionWithName:name];
}
static id<MTLFunction> make_gs_pass(const y0_spvx_info* xi, int* writes_layer) {
    NSMutableString* m = [NSMutableString stringWithString:@"#include <metal_stdlib>\nusing namespace metal;\nstruct O {\n"];
    NSMutableString* body = [NSMutableString string];
    static const char* const kn[] = { "", "float", "int", "uint", "uint" };
    *writes_layer = 0;
    for (int i = 0; i < xi->nslots; i++) {
        const y0_spvx_slot* sl = &xi->slots[i];
        char ty[16], attr[48], cast[64];
        const char* k = kn[sl->kind < 5 ? sl->kind : 1];
        if (sl->comps > 1) snprintf(ty, sizeof ty, "%s%u", k, sl->comps); else snprintf(ty, sizeof ty, "%s", k);
        static const char* const sw[] = { "", ".x", ".xy", ".xyz", "" };
        if (sl->builtin == 0) { snprintf(attr, sizeof attr, "[[position]]"); snprintf(ty, sizeof ty, "float4"); }
        else if (sl->builtin == 9) { snprintf(attr, sizeof attr, "[[render_target_array_index]]"); snprintf(ty, sizeof ty, "uint"); *writes_layer = 1; }
        else if (sl->builtin == 10) { snprintf(attr, sizeof attr, "[[viewport_array_index]]"); snprintf(ty, sizeof ty, "uint"); *writes_layer = 1; }
        else snprintf(attr, sizeof attr, "[[user(locn%d)]]", sl->loc);
        int comps = sl->builtin == 0 ? 4 : (sl->builtin == 9 || sl->builtin == 10) ? 1 : (int)sl->comps;
        const char* vk = (sl->builtin == 0) ? "float" : (sl->builtin == 9 || sl->builtin == 10) ? "uint" : k;
        snprintf(cast, sizeof cast, "as_type<%s4>(b[at + %d])%s", vk, sl->slot, sw[comps < 4 ? comps : 4]);
        [m appendFormat:@"    %s m%d %s;\n", ty, i, attr];
        [body appendFormat:@"    o.m%d = %s;\n", i, cast];
    }
    [m appendString:@"};\nvertex O gs_pass(uint vid [[vertex_id]], const device uint4* b [[buffer(29)]], const device uint* p [[buffer(28)]]) {\n    O o;\n    uint at = vid * p[0];\n"];
    [m appendString:body];
    [m appendString:@"    return o;\n}\n"];
    NSError* err = nil;
    id<MTLLibrary> lib = [dev newLibraryWithSource:m options:nil error:&err];
    if (!lib) { fprintf(stderr, "[y0 d3d] GS passthrough compile error: %s\n%s\n", [[err localizedDescription] UTF8String], [m UTF8String]); return nil; }
    return [lib newFunctionWithName:@"gs_pass"];
}
static com_obj* make_shader(const com_class* cls, const void* code, uint64_t len) {
    res* r = new_res(K_SHADER);
    static uint32_t next_sid;
    r->sid = ++next_sid;
    if (code && len) { r->blob = malloc(len); memcpy(r->blob, code, len); r->blob_len = (uint32_t)len; }
    if (cls == &cls_hs || cls == &cls_ds) {
        y0_shader_out so;
        int hs = cls == &cls_hs;
        if (y0_translate_shader_ex(code, len, &so, hs ? 4 : 5) == 0) {
            NSString* src = @(so.msl);
            if (!hs && so.xi.nin) {
                src = [src stringByReplacingOccurrencesOfString:@"patch(triangle, 0)" withString:[NSString stringWithFormat:@"patch(triangle, %d)", so.xi.nin]];
                src = [src stringByReplacingOccurrencesOfString:@"patch(quad, 0)" withString:[NSString stringWithFormat:@"patch(quad, %d)", so.xi.nin]];
            }
            NSError* err = nil;
            MTLCompileOptions* o = [MTLCompileOptions new];
            o.languageVersion = MTLLanguageVersion2_3;
            id<MTLLibrary> lib = [dev newLibraryWithSource:src options:o error:&err];
            if (lib) r->fn = y0_mkfn(lib, @(so.entry));
            else fprintf(stderr, "[y0 d3d] %s compile error: %s\n", hs ? "HS" : "DS", [[err localizedDescription] UTF8String]);
            r->cb_mask = so.cb_mask; r->srv_mask = so.srv_mask; r->sampler_mask = so.sampler_mask; r->srv_buf_mask = so.srv_buf_mask;
            r->xinfo = malloc(sizeof *r->xinfo);
            *r->xinfo = so.xi;
            r->msl = so.msl;
        } else fprintf(stderr, "[y0 d3d] %s translation failed\n", hs ? "HS" : "DS");
        return com_new(cls, r);
    }
    if (cls == &cls_gs) {
        y0_shader_out so;
        if (y0_translate_shader_ex(code, len, &so, 3) == 0) {
            NSError* err = nil;
            MTLCompileOptions* o = [MTLCompileOptions new];
            o.languageVersion = MTLLanguageVersion2_3;
            id<MTLLibrary> lib = [dev newLibraryWithSource:@(so.msl) options:o error:&err];
            if (lib) r->fn = y0_mkfn(lib, @(so.entry));
            else fprintf(stderr, "[y0 d3d] GS kernel compile error: %s\n", [[err localizedDescription] UTF8String]);
            r->cb_mask = so.cb_mask; r->srv_mask = so.srv_mask; r->sampler_mask = so.sampler_mask; r->srv_buf_mask = so.srv_buf_mask;
            r->xinfo = malloc(sizeof *r->xinfo);
            *r->xinfo = so.xi;
            r->fn_pass = make_gs_pass(r->xinfo, &r->writes_layer);
            r->msl = so.msl;
        } else fprintf(stderr, "[y0 d3d] GS translation failed\n");
        return com_new(cls, r);
    }
    if (cls == &cls_vs || cls == &cls_ps || cls == &cls_cs) {
        y0_shader_out so;
        double t0 = CACurrentMediaTime();
        if (y0_translate_shader(code, len, &so) == 0) {
            const char* od = getenv("Y0_SHADER_OVERRIDE");
            if (od) {
                char path[512];
                snprintf(path, sizeof path, "%s/%s_%u.metal", od, cls == &cls_vs ? "vs" : "ps", r->sid);
                FILE* f = fopen(path, "r");
                if (f) {
                    fseek(f, 0, SEEK_END);
                    long n = ftell(f);
                    fseek(f, 0, SEEK_SET);
                    char* m = calloc(1, (size_t)n + 1);
                    fread(m, 1, (size_t)n, f);
                    fclose(f);
                    so.msl = m;
                    fprintf(stderr, "[y0 d3d] shader override %s\n", path);
                }
            }
            MTLCompileOptions* o = [MTLCompileOptions new];
            o.languageVersion = MTLLanguageVersion2_3;
            dispatch_group_t g = dispatch_group_create();
            r->compiling = g;
            dispatch_group_enter(g);
            NSString* entry = @(so.entry);
            [dev newLibraryWithSource:@(so.msl) options:o completionHandler:^(id<MTLLibrary> lib, NSError* err) {
                if (lib) r->fn = y0_mkfn(lib, entry);
                else fprintf(stderr, "[y0 d3d] MSL compile error: %s\n", [[err localizedDescription] UTF8String]);
                dispatch_group_leave(g);
            }];
            double dt = (CACurrentMediaTime() - t0) * 1000;
            if (dt > 2 && getenv("Y0_HITCH")) fprintf(stderr, "[y0 hitch] shader %u %.1f ms\n", r->sid, dt);
            r->cb_mask = so.cb_mask;
            r->srv_mask = so.srv_mask;
            r->sampler_mask = so.sampler_mask;
            r->uav_mask = so.uav_mask;
            r->srv_buf_mask = so.srv_buf_mask;
            r->uav_buf_mask = so.uav_buf_mask;
            r->counter_mask = so.counter_mask;
            memcpy(r->tg, so.tg, sizeof r->tg);
            r->msl = so.msl;
            r->writes_layer = so.msl && (strstr(so.msl, "[[render_target_array_index]]") || strstr(so.msl, "[[viewport_array_index]]"));
            snprintf(r->entry, sizeof r->entry, "%s", so.entry);
            if (getenv("Y0_DUMP_SHADERS")) {
                char path[128];
                snprintf(path, sizeof path, "/tmp/y0dump/%s_%u.metal", cls == &cls_vs ? "vs" : cls == &cls_cs ? "cs" : "ps", r->sid);
                FILE* f = fopen(path, "w");
                if (f) { fputs(so.msl, f); fclose(f); }
            }
        }
        if (cls == &cls_vs) parse_isgn(r);
    }
    return com_new(cls, r);
}
M(dev_CreateVertexShader) { com_out(ARG(c, 4), make_shader(&cls_vs, (void*)c->rdx, c->r8)); RET(c, HR_OK); }
M(dev_CreatePixelShader) { com_out(ARG(c, 4), make_shader(&cls_ps, (void*)c->rdx, c->r8)); RET(c, HR_OK); }
M(dev_CreateGeometryShader) { com_out(ARG(c, 4), make_shader(&cls_gs, (void*)c->rdx, c->r8)); RET(c, HR_OK); }
M(dev_CreateComputeShader) { com_out(ARG(c, 4), make_shader(&cls_cs, (void*)c->rdx, c->r8)); RET(c, HR_OK); }
M(dev_CreateHullShader) { com_out(ARG(c, 4), make_shader(&cls_hs, (void*)c->rdx, c->r8)); RET(c, HR_OK); }
M(dev_CreateDomainShader) { com_out(ARG(c, 4), make_shader(&cls_ds, (void*)c->rdx, c->r8)); RET(c, HR_OK); }

typedef struct { char name[32]; uint32_t index, format, slot, offset, inst; } layout_el;

M(dev_CreateInputLayout) {
    res* r = new_res(K_STATE);
    uint32_t n = (uint32_t)c->r8;
    const uint8_t* src = (const uint8_t*)c->rdx;
    layout_el* els = calloc(n ? n : 1, sizeof *els);
    uint32_t next_off[16] = { 0 };
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t* e = src + 32 * i;
        snprintf(els[i].name, sizeof els[i].name, "%s", *(const char**)e);
        els[i].index = *(const uint32_t*)(e + 8);
        els[i].format = *(const uint32_t*)(e + 12);
        els[i].slot = *(const uint32_t*)(e + 16) & 15;
        els[i].offset = *(const uint32_t*)(e + 20);
        els[i].inst = *(const uint32_t*)(e + 24);
        if (els[i].offset == 0xffffffffu) els[i].offset = next_off[els[i].slot];
        next_off[els[i].slot] = els[i].offset + vtx_size(els[i].format);
    }
    r->blob = (uint8_t*)els;
    r->blob_len = n;
    com_out(ARG(c, 5), com_new(&cls_layout, r));
    RET(c, HR_OK);
}

static com_obj* make_state(const com_class* cls, const void* desc, size_t n) {
    res* r = new_res(K_STATE);
    if (desc) memcpy(r->desc, desc, n);
    return com_new(cls, r);
}

static MTLSamplerAddressMode addr_mode(uint32_t a) {
    switch (a) {
    case 1: return MTLSamplerAddressModeRepeat;
    case 2: return MTLSamplerAddressModeMirrorRepeat;
    case 4: return MTLSamplerAddressModeClampToBorderColor;
    case 5: return MTLSamplerAddressModeMirrorClampToEdge;
    default: return MTLSamplerAddressModeClampToEdge;
    }
}

M(dev_CreateSamplerState) {
    const uint32_t* d = (const uint32_t*)c->rdx;
    com_obj* o = make_state(&cls_sampler, d, 52);
    res* r = R(o);
    MTLSamplerDescriptor* sd = [MTLSamplerDescriptor new];
    uint32_t f = d[0];
    sd.mipFilter = (f & 0x1) ? MTLSamplerMipFilterLinear : MTLSamplerMipFilterNearest;
    sd.magFilter = (f & 0x4) ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
    sd.minFilter = (f & 0x10) ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
    if ((f & 0x55) == 0x55 || (f & 0x40)) {
        sd.minFilter = sd.magFilter = MTLSamplerMinMagFilterLinear;
        sd.mipFilter = MTLSamplerMipFilterLinear;
        sd.maxAnisotropy = d[5] ? (d[5] > 16 ? 16 : d[5]) : 1;
    }
    sd.sAddressMode = addr_mode(d[1]);
    sd.tAddressMode = addr_mode(d[2]);
    sd.rAddressMode = addr_mode(d[3]);
    if (f & 0x80) sd.compareFunction = (MTLCompareFunction)(d[6] ? d[6] - 1 : 7);
    float lod[2];
    memcpy(lod, d + 11, 8);
    sd.lodMinClamp = lod[0] < 0 ? 0 : lod[0];
    sd.lodMaxClamp = lod[1];
    float border[4];
    memcpy(border, d + 7, 16);
    sd.borderColor = border[3] == 0 ? MTLSamplerBorderColorTransparentBlack : border[0] == 0 ? MTLSamplerBorderColorOpaqueBlack : MTLSamplerBorderColorOpaqueWhite;
    sd.supportArgumentBuffers = NO;
    r->samp = [dev newSamplerStateWithDescriptor:sd];
    com_out(c->r8, o);
    RET(c, HR_OK);
}
M(dev_CreateBlendState) { com_out(c->r8, make_state(&cls_blend, (void*)c->rdx, 264)); RET(c, HR_OK); }
M(dev_CreateDepthStencilState) { com_out(c->r8, make_state(&cls_depth, (void*)c->rdx, 52)); RET(c, HR_OK); }
M(dev_CreateRasterizerState) { com_out(c->r8, make_state(&cls_raster, (void*)c->rdx, 40)); RET(c, HR_OK); }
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
M(dev_CheckFeatureSupport) {
    uint32_t f = (uint32_t)c->rdx, n = (uint32_t)c->r9;
    uint32_t* d = (uint32_t*)c->r8;
    if (f == 2 || f == 3) { if (n >= 8) d[1] = f == 2 ? 0xffffffffu : 0x7fffu; RET(c, HR_OK); return; }
    memset(d, 0, n);
    if (f == 0 && n >= 8) { d[0] = 1; d[1] = 1; }
    if (f == 4 && n >= 4) d[0] = 1;
    if (f == 15 && n >= 4) d[0] = 1;
    RET(c, HR_OK);
}
M(dev_GetFeatureLevel) { RET(c, 0xb000); }
M(dev_GetCreationFlags) { RET(c, 0); }
M(dev_GetDeviceRemovedReason) { RET(c, HR_OK); }
M(dev_GetExceptionMode) { RET(c, 0); }
M(dev_SetExceptionMode) { RET(c, HR_OK); }
M(dev_GetImmediateContext) { addref(the_ctx); com_out(c->rdx, the_ctx); }
M(dev_QueryInterface) {
    uint32_t g = iid0(c->rdx);
    com_obj* r = g == 0x54ec77fa || g == 0x77db970f || g == 0x05008617 ? the_dxgidev : g == 0xdb6f6ddb || g == 0 ? the_device : NULL;
    if (!r) { y0_log("Device QI %08x unsupported", g); com_out(c->r8, NULL); RET(c, E_NOINTERFACE_); return; }
    addref(r);
    com_out(c->r8, r);
    RET(c, HR_OK);
}

static void dev_CreateDeferredContext(y0_ctx* c);
static const com_method dev_methods[] = {
    { "QueryInterface", dev_QueryInterface }, { "CreateBuffer", dev_CreateBuffer }, { "CreateTexture2D", dev_CreateTexture2D },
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
    { "CreateDeferredContext", dev_CreateDeferredContext },
    { NULL, NULL } };
static const com_class cls_device = { "Device", "ID3D11Device", dev_methods, NULL };

typedef struct { res* buf; uint32_t stride, offset; } vb_bind;

static struct {
    res* layout;
    vb_bind vb[16];
    res* ib;
    uint32_t ib_format, ib_offset;
    uint32_t topology;
    res* vs;
    res* ps;
    res* cb[6][16];
    uint32_t cb_first[6][16];
    res* srv[6][32];
    res* samp[6][16];
    res* cs;
    res* uav[8];
    res* ps_uav[8];
    res* rtv[8];
    res* dsv;
    res* blend;
    float blend_factor[4];
    res* depth;
    uint32_t stencil_ref;
    uint32_t sample_mask;
    res* raster;
    float viewport[6];
    float viewports[16][6];
    uint32_t nvp;
    int32_t scissor[4];
    int dirty_targets;
    res* gs;
    res* hs;
    res* ds;
    uint32_t ok, sy_cb[6], sy_srv[6], sy_samp[6], sy_vb;
} st;
static id<MTLTexture> enc_rt[8], enc_ds, enc_bound[8];
enum { OK_PSO = 1, OK_DSS = 2, OK_ENC = 4 };
static uint32_t slot_bits(uint32_t first, uint32_t n, uint32_t max) {
    if (first >= max) return 0;
    if (n > max - first) n = max - first;
    return (uint32_t)(((1ull << n) - 1) << first);
}
static void unsync_res(res* r) {
    for (int s = 0; s < 2; s++) for (int i = 0; i < 16; i++) if (st.cb[s][i] == r) st.sy_cb[s] &= ~(1u << i);
    for (int i = 0; i < 16; i++) if (st.vb[i].buf == r) st.sy_vb &= ~(1u << i);
}

static unsigned long long n_readback, n_readback_sync, skip_stage, draw_count, pso_count, skip_noenc, skip_pso, skip_scissor, bind_dummy_tex, bind_zero_cb, bind_dummy_samp, n_exec, n_replayed, n_copy_skip, n_dispatch, n_copy;

static struct ec_state {
    const void *enc, *pso, *dss, *vb[32], *fb[16], *vt[32], *ft[32], *vsm[16], *fsm[16];
    NSUInteger vbo[32], fbo[16];
    uint32_t sref, cull, wind, fill, clip, rs3, rs4, rs5, has_rs;
    float bc[4];
    MTLViewport vp;
    MTLScissorRect sc;
} ec;
static unsigned long long n_pass, n_clear, prof_draws;
static res* enc_rv[8];
static int enc_skipc;
static unsigned prof_psid;
static int prof_frame, prof_cw, prof_ps, prof_skipc, pass_cw, pass_draws, force_reopen;
static int getenv_cached_nocw(void) {
    static int v = -1;
    if (v < 0) v = getenv("Y0_NO_SKIPC") != NULL;
    return v;
}
static void enc_forget(res* r) { for (int i = 0; i < 8; i++) if (enc_rv[i] == r) enc_rv[i] = NULL; }
static int labels_on = -1;
static unsigned lbl_ps;
static void pass_close(void) {
    if (labels_on < 0) labels_on = getenv("Y0_LABELS") != NULL;
    if (labels_on && enc) {
        id<MTLTexture> t0 = enc_rt[0] ? enc_rt[0] : enc_ds;
        enc.label = [NSString stringWithFormat:@"ps%u %lux%lu rt%d ds%d draws%d cw%d", lbl_ps, (unsigned long)t0.width, (unsigned long)t0.height, enc_rt[0] != nil, enc_ds != nil, pass_draws, pass_cw];
    }
    for (int i = 0; i < 8; i++) {
        if (enc_rv[i] && pass_draws) enc_rv[i]->nocw = !pass_cw;
        enc_rv[i] = NULL;
    }
    pass_cw = pass_draws = 0;
    lbl_ps = 0;
}
static int draw_writes_color(void) {
    if (!st.ps) return 0;
    if (!st.ps->wc) st.ps->wc = !st.ps->msl || strstr(st.ps->msl, "[[color(") ? 2 : 1;
    if (st.ps->wc == 1) return 0;
    const uint32_t* b = st.blend ? st.blend->desc : NULL;
    if (!b) return 1;
    for (int i = 0; i < 8; i++) if (st.rtv[i] && (uint8_t)b[2 + 8 * (b[1] ? i : 0) + 7]) return 1;
    return 0;
}
static char prof_label[96];
static int ds_used(void) {
    if (!st.depth) return 1;
    return st.depth->desc[0] || st.depth->desc[3];
}
static id<MTLTexture> want_ds(void) {
    id<MTLTexture> ds = st.dsv ? st.dsv->view_tex : nil;
    if (!ds) return nil;
    int rts = 0;
    for (int i = 0; i < 8; i++) rts |= st.rtv[i] && st.rtv[i]->view_tex;
    return ds_used() || !rts ? ds : nil;
}
static id<MTLBuffer> occ_buf;
static uint32_t occ_next;
static res* occ_active;
static id<MTLBuffer> occ_buffer(void) {
    if (!occ_buf) occ_buf = [dev newBufferWithLength:65536 * 8 options:MTLResourceStorageModeShared];
    return occ_buf;
}
static void occ_attach(void) {
    res* q = occ_active;
    if (!enc || !q) return;
    uint32_t slot = occ_next++ & 65535;
    ((uint64_t*)[occ_buffer() contents])[slot] = 0;
    if (q->occ_n < 64) q->occ_slots[q->occ_n++] = slot;
    else slot = q->occ_slots[63];
    [enc setVisibilityResultMode:MTLVisibilityResultModeCounting offset:slot * 8];
}
static void open_pass(void) {
    if (enc && !st.dirty_targets) return;
    if (enc && !force_reopen) {
        id<MTLTexture> wd = want_ds();
        int same = wd == enc_ds || (!wd && enc_ds == (st.dsv ? st.dsv->view_tex : nil));
        for (int i = 0; i < 8 && same; i++) same = (st.rtv[i] ? st.rtv[i]->view_tex : nil) == enc_bound[i];
        if (same) { st.dirty_targets = 0; return; }
    }
    force_reopen = 0;
    end_enc_raw();
    n_pass++;
    if (npend) {
        int k = 0, ng = 0;
        char isb[32];
        pclear* g[32];
        for (int i = 0; i < npend; i++) {
            id<MTLTexture> t = pend[i].t;
            int bound = t == (st.dsv ? st.dsv->view_tex : nil);
            for (int j = 0; j < 8 && !bound; j++) bound = t == (st.rtv[j] ? st.rtv[j]->view_tex : nil);
            isb[i] = bound;
            if (!bound) g[ng++] = &pend[i];
        }
        if (ng) { begin_cmd(); clear_batch(g, ng); }
        for (int i = 0; i < npend; i++) if (isb[i]) pend[k++] = pend[i];
        for (int i = k; i < npend; i++) pend[i].t = nil;
        npend = k;
    }
    if (prof_frame && cmd) {
        [cmd commit];
        [cmd waitUntilCompleted];
        fprintf(stderr, "[y0 pass] %.3f ms %s draws %llu cw%d ps%d skipc%d psid%u\n", (cmd.GPUEndTime - cmd.GPUStartTime) * 1000, prof_label, draw_count - prof_draws, prof_cw, prof_ps, prof_skipc, prof_psid);
        cmd = nil;
    }
    prof_draws = draw_count;
    prof_cw = prof_ps = 0;
    begin_cmd();
    MTLRenderPassDescriptor* rp = [MTLRenderPassDescriptor renderPassDescriptor];
    int any = 0, skipc = want_ds() != nil && !getenv_cached_nocw();
    for (int i = 0; i < 8 && skipc; i++) {
        id<MTLTexture> t = st.rtv[i] ? st.rtv[i]->view_tex : nil;
        if (!t) continue;
        if (!st.rtv[i]->nocw) skipc = 0;
        for (int k = 0; k < npend && skipc; k++) if (pend[k].t == t && !pend[k].depth) skipc = 0;
    }
    enc_skipc = skipc;
    prof_skipc = skipc;
    for (int i = 0; i < 8; i++) {
        id<MTLTexture> t = st.rtv[i] ? st.rtv[i]->view_tex : nil;
        enc_bound[i] = t;
        enc_rv[i] = t ? st.rtv[i] : NULL;
        if (skipc) t = nil;
        enc_rt[i] = t;
        if (!t) continue;
        any = 1;
        rp.colorAttachments[i].texture = t;
        rp.colorAttachments[i].loadAction = MTLLoadActionLoad;
        rp.colorAttachments[i].storeAction = MTLStoreActionStore;
        for (int k = 0; k < npend; k++) if (pend[k].t == t && !pend[k].depth) {
            rp.colorAttachments[i].loadAction = MTLLoadActionClear;
            rp.colorAttachments[i].clearColor = MTLClearColorMake(pend[k].rgba[0], pend[k].rgba[1], pend[k].rgba[2], pend[k].rgba[3]);
        }
    }
    NSUInteger layers = 0;
    for (int i = 0; i < 8; i++) if (enc_rt[i] && (enc_rt[i].textureType == MTLTextureType2DArray || enc_rt[i].textureType == MTLTextureTypeCube)) {
        NSUInteger n = enc_rt[i].textureType == MTLTextureTypeCube ? 6 : enc_rt[i].arrayLength;
        layers = layers ? MIN(layers, n) : n;
    }
    if (layers > 1) rp.renderTargetArrayLength = layers;
    id<MTLTexture> ds = want_ds();
    enc_ds = ds;
    if (ds) {
        any = 1;
        rp.depthAttachment.texture = ds;
        rp.depthAttachment.loadAction = MTLLoadActionLoad;
        rp.depthAttachment.storeAction = MTLStoreActionStore;
        if (ds.pixelFormat == MTLPixelFormatDepth32Float_Stencil8) {
            rp.stencilAttachment.texture = ds;
            rp.stencilAttachment.loadAction = MTLLoadActionLoad;
            rp.stencilAttachment.storeAction = MTLStoreActionStore;
        }
        for (int k = 0; k < npend; k++) if (pend[k].t == ds && pend[k].depth) {
            if (pend[k].flags & 1) { rp.depthAttachment.loadAction = MTLLoadActionClear; rp.depthAttachment.clearDepth = pend[k].d; }
            if (pend[k].flags & 2) { rp.stencilAttachment.loadAction = MTLLoadActionClear; rp.stencilAttachment.clearStencil = pend[k].s; }
        }
    }
    int kept = 0;
    for (int k = 0; k < npend; k++) {
        int att = pend[k].t == ds;
        for (int i = 0; i < 8 && !att; i++) att = pend[k].t == enc_rt[i];
        if (att) pend[k].t = nil; else pend[kept++] = pend[k];
    }
    for (int k = kept; k < npend; k++) pend[k].t = nil;
    npend = kept;
    if (!any) return;
    if (prof_frame) {
        begin_cmd();
        id<MTLTexture> t0 = enc_rt[0] ? enc_rt[0] : enc_ds;
        snprintf(prof_label, sizeof prof_label, "%lux%lu fmt%lu rts%d ds%d rt%05lx ds%05lx ld%d%d", (unsigned long)t0.width, (unsigned long)t0.height, (unsigned long)t0.pixelFormat,
                 enc_rt[1] ? 2 : enc_rt[0] ? 1 : 0, enc_ds != nil, ((unsigned long)(__bridge void*)enc_rt[0] >> 4) & 0xfffff, ((unsigned long)(__bridge void*)enc_ds >> 4) & 0xfffff,
                 (int)rp.colorAttachments[0].loadAction, (int)rp.depthAttachment.loadAction);
    }
    rp.visibilityResultBuffer = occ_buffer();
    enc = [cmd renderCommandEncoderWithDescriptor:rp];
    if (occ_active) occ_attach();
    ec.enc = NULL;
    st.dirty_targets = 0;
}

static void clear_texture(id<MTLTexture> t, const float* rgba, int depth, float d, uint8_t s, uint32_t flags) {
    if (!t) return;
    n_clear++;
    end_enc_raw();
    st.dirty_targets = 1;
    pclear* p = NULL;
    for (int i = 0; i < npend; i++) if (pend[i].t == t) p = &pend[i];
    if (!p) {
        if (npend == 32) flush_clears();
        p = &pend[npend++];
        p->t = t;
        p->depth = depth;
        p->flags = 0;
    }
    if (depth) {
        if (flags & 1) p->d = d;
        if (flags & 2) p->s = s;
        p->flags |= flags;
    } else memcpy(p->rgba, rgba, sizeof p->rgba);
}

static NSMutableDictionary* linked_fns;
static id<MTLFunction> compile_fn(NSString* src, const char* entry) {
    MTLCompileOptions* o = [MTLCompileOptions new];
    o.languageVersion = MTLLanguageVersion2_3;
    NSError* err = nil;
    id<MTLLibrary> lib = [dev newLibraryWithSource:src options:o error:&err];
    if (!lib) { fprintf(stderr, "[y0 d3d] linked shader compile error: %s\n", [[err localizedDescription] UTF8String]); return nil; }
    return y0_mkfn(lib, @(entry));
}
static NSRange struct_range(NSString* src, NSString* name) {
    NSRange r = [src rangeOfString:name];
    if (r.location == NSNotFound) return r;
    NSRange e = [src rangeOfString:@"};" options:0 range:NSMakeRange(r.location, src.length - r.location)];
    return NSMakeRange(r.location, e.location - r.location);
}
static int comps(NSString* type) {
    unichar ch = [type characterAtIndex:type.length - 1];
    return ch >= '2' && ch <= '4' ? ch - '0' : 1;
}
static NSString* base_type(NSString* type) { return comps(type) > 1 ? [type substringToIndex:type.length - 1] : type; }

static int link_shaders(res* vs, res* ps, id<MTLFunction>* vfn, id<MTLFunction>* pfn) {
    *vfn = vs->fn;
    *pfn = ps->fn;
    if (!vs->msl || !ps->msl) return 0;
    if (!linked_fns) linked_fns = [NSMutableDictionary new];
    NSString* k = [NSString stringWithFormat:@"%llu/%llu", vs->id, ps->id];
    NSArray* hit = linked_fns[k];
    if (hit) { if (!hit.count) return 0; *vfn = hit[0]; *pfn = hit[1]; return 1; }
    NSMutableString* vsrc = [@(vs->msl) mutableCopy];
    NSMutableString* psrc = [@(ps->msl) mutableCopy];
    NSRegularExpression* field = [NSRegularExpression regularExpressionWithPattern:@"^\\s*([A-Za-z0-9_]+) ([A-Za-z0-9_]+) \\[\\[user\\(locn([0-9]+)\\)" options:NSRegularExpressionAnchorsMatchLines error:nil];
    NSRange vr = struct_range(vsrc, @"struct main0_out"), pr = struct_range(psrc, @"struct main0_in");
    if (vr.location == NSNotFound || pr.location == NSNotFound) { linked_fns[k] = @[]; return 0; }
    NSMutableDictionary* vtypes = [NSMutableDictionary dictionary];
    for (NSTextCheckingResult* m in [field matchesInString:vsrc options:0 range:vr])
        vtypes[[vsrc substringWithRange:[m rangeAtIndex:3]]] = [vsrc substringWithRange:[m rangeAtIndex:1]];
    NSMutableString* add = [NSMutableString string];
    NSMutableArray* widen = [NSMutableArray array];
    for (NSTextCheckingResult* m in [field matchesInString:psrc options:0 range:pr]) {
        NSString* type = [psrc substringWithRange:[m rangeAtIndex:1]];
        NSString* name = [psrc substringWithRange:[m rangeAtIndex:2]];
        NSString* loc = [psrc substringWithRange:[m rangeAtIndex:3]];
        NSString* vt = vtypes[loc];
        if (!vt) { [add appendFormat:@"    %@ y0_link_%@ [[user(locn%@)]];\n", type, loc, loc]; continue; }
        if ([vt isEqualToString:type]) continue;
        if ([base_type(vt) isEqualToString:base_type(type)] && comps(vt) > comps(type))
            [widen addObject:@[ [NSValue valueWithRange:[m rangeAtIndex:1]], vt, name, @(comps(type)) ]];
    }
    int changed = 0;
    if (add.length) { [vsrc insertString:add atIndex:vr.location + vr.length]; changed |= 1; }
    for (NSArray* w in [widen reverseObjectEnumerator]) [psrc replaceCharactersInRange:[w[0] rangeValue] withString:w[1]];
    for (NSArray* w in widen) {
        static const char* sw[] = { "", ".x", ".xy", ".xyz" };
        NSString* pat = [NSString stringWithFormat:@"\\bin\\.%@\\b(?!\\s*\\[\\[)", w[2]];
        NSRegularExpression* use = [NSRegularExpression regularExpressionWithPattern:pat options:0 error:nil];
        [use replaceMatchesInString:psrc options:0 range:NSMakeRange(0, psrc.length) withTemplate:[NSString stringWithFormat:@"in.%@%s", w[2], sw[[w[3] intValue]]]];
        changed |= 2;
    }
    if (!changed) { linked_fns[k] = @[]; return 0; }
    id<MTLFunction> v = changed & 1 ? compile_fn(vsrc, vs->entry) : vs->fn;
    id<MTLFunction> f = changed & 2 ? compile_fn(psrc, ps->entry) : ps->fn;
    if (!v || !f) { linked_fns[k] = @[]; return 0; }
    linked_fns[k] = @[ v, f ];
    *vfn = v;
    *pfn = f;
    return 1;
}

static MTLBlendFactor blend_factor(uint32_t d);
static int blend_uses_src1(const uint32_t* b) {
    const uint32_t* rt = b + 2;
    if (!rt[0]) return 0;
    for (int k = 1; k <= 5; k++) if (k != 3 && rt[k] >= 16 && rt[k] <= 19) return 1;
    return 0;
}
static void shader_ready(res* r) {
    if (r && r->compiling) { dispatch_group_wait(r->compiling, DISPATCH_TIME_FOREVER); r->compiling = nil; }
}
static id<MTLRenderPipelineState> get_pso(void) {
    shader_ready(st.vs);
    shader_ready(st.ps);
    if (!st.vs || !st.vs->fn) return nil;
    if (gs_mode == 1 && !st.vs->fn_cap) return nil;
    if (gs_mode == 2 && (!st.gs || !st.gs->fn_pass)) return nil;
    if (gs_mode == 3 && (!st.ds || !st.ds->fn || !st.hs || !st.hs->xinfo || !st.ds->xinfo)) return nil;
    struct { uint64_t vs, ps, lay; uint32_t stride[16], rt[8], ds, samples, has_blend, topo, blend[66]; } key;
    memset(&key, 0, sizeof key);
    key.vs = st.vs->id;
    key.ps = st.ps ? st.ps->id : 0;
    key.lay = st.layout ? st.layout->id : 0;
    for (int i = 0; i < 16; i++) if (st.vb[i].buf) key.stride[i] = st.vb[i].stride | 0x80000000u;
    for (int i = 0; i < 8; i++) key.rt[i] = enc_rt[i] ? (uint32_t)enc_rt[i].pixelFormat : 0;
    key.ds = enc_ds ? (uint32_t)enc_ds.pixelFormat : 0;
    uint32_t samples = enc_rt[0] ? (uint32_t)enc_rt[0].sampleCount : enc_ds ? (uint32_t)enc_ds.sampleCount : 1;
    key.samples = samples;
    if (st.vs->writes_layer) key.topo = st.topology <= 1 ? 1 : st.topology <= 3 ? 2 : 3;
    if (st.blend) { key.has_blend = 1; memcpy(key.blend, st.blend->desc, sizeof key.blend); }
    if (gs_mode == 1) {
        key.vs |= 1ull << 62; key.ps = 0; key.ds = 0; key.samples = 1; key.has_blend = 0; key.topo = 0;
        memset(key.rt, 0, sizeof key.rt); memset(key.blend, 0, sizeof key.blend);
        samples = 1;
    } else if (gs_mode == 2) {
        key.vs = st.gs->id | (2ull << 62); key.lay = 0;
        memset(key.stride, 0, sizeof key.stride);
        key.topo = st.gs->writes_layer ? (st.gs->xinfo->out_topo == 1 ? 1 : st.gs->xinfo->out_topo == 2 ? 2 : 3) : 0;
    } else if (gs_mode == 3) {
        key.vs = st.ds->id | (3ull << 62); key.lay = st.hs->id; key.topo = 0;
        memset(key.stride, 0, sizeof key.stride);
    }
    void** slot = kc_slot(&pso_cache, &key, sizeof key);
    if (*slot == &pso_failed) return nil;
    if (*slot) return (__bridge id<MTLRenderPipelineState>)*slot;
    id p;
    MTLRenderPipelineDescriptor* pd = [MTLRenderPipelineDescriptor new];
    pd.vertexFunction = gs_mode == 1 ? st.vs->fn_cap : gs_mode == 2 ? st.gs->fn_pass : gs_mode == 3 ? st.ds->fn : st.vs->fn;
    pd.fragmentFunction = st.ps && gs_mode != 1 ? st.ps->fn : nil;
    if (gs_mode == 1) pd.rasterizationEnabled = NO;
    if (st.ps && gs_mode != 1 && st.blend && blend_uses_src1(st.blend->desc)) {
        if (!st.ps->fn_dual && st.ps->blob) {
            y0_shader_out so;
            if (y0_translate_shader_ex(st.ps->blob, st.ps->blob_len, &so, 1) == 0) {
                MTLCompileOptions* o = [MTLCompileOptions new];
                o.languageVersion = MTLLanguageVersion2_3;
                NSError* err = nil;
                id<MTLLibrary> lib = [dev newLibraryWithSource:@(so.msl) options:o error:&err];
                if (lib) st.ps->fn_dual = y0_mkfn(lib, @(so.entry));
                free(so.msl);
            }
        }
        if (st.ps->fn_dual) pd.fragmentFunction = st.ps->fn_dual;
    }
    pd.rasterSampleCount = samples;
    if (key.topo) pd.inputPrimitiveTopology = key.topo == 1 ? MTLPrimitiveTopologyClassPoint : key.topo == 2 ? MTLPrimitiveTopologyClassLine : MTLPrimitiveTopologyClassTriangle;
    for (int i = 0; i < 31; i++) { pd.vertexBuffers[i].mutability = MTLMutabilityImmutable; pd.fragmentBuffers[i].mutability = MTLMutabilityImmutable; }
    if (gs_mode == 1) pd.vertexBuffers[14].mutability = MTLMutabilityMutable;
    MTLVertexDescriptor* vd = [MTLVertexDescriptor vertexDescriptor];
    layout_el* els = st.layout ? (layout_el*)st.layout->blob : NULL;
    uint32_t nels = st.layout ? st.layout->blob_len : 0;
    int need_zero = 0;
    for (int i = 0; i < st.vs->nsig; i++) {
        isgn* s = &st.vs->sig[i];
        layout_el* m = NULL;
        for (uint32_t k = 0; k < nels; k++) if (!strcasecmp(els[k].name, s->name) && els[k].index == s->index) { m = &els[k]; break; }
        MTLVertexAttributeDescriptor* a = vd.attributes[s->reg];
        if (m && vtx_format(m->format) != MTLVertexFormatInvalid) {
            a.format = vtx_format(m->format);
            a.offset = m->offset;
            a.bufferIndex = VB_BASE + m->slot;
            MTLVertexBufferLayoutDescriptor* l = vd.layouts[VB_BASE + m->slot];
            l.stride = st.vb[m->slot].stride ? st.vb[m->slot].stride : 16;
            l.stepFunction = m->inst ? MTLVertexStepFunctionPerInstance : MTLVertexStepFunctionPerVertex;
            l.stepRate = 1;
        } else {
            a.format = s->comp == 1 ? MTLVertexFormatUInt4 : s->comp == 2 ? MTLVertexFormatInt4 : MTLVertexFormatFloat4;
            a.offset = 0;
            a.bufferIndex = ZERO_VB;
            need_zero = 1;
        }
    }
    if (need_zero) { vd.layouts[ZERO_VB].stride = 16; vd.layouts[ZERO_VB].stepFunction = MTLVertexStepFunctionConstant; vd.layouts[ZERO_VB].stepRate = 0; }
    if (gs_mode == 3) {
        const y0_spvx_info* hi = st.hs->xinfo;
        const y0_spvx_info* di = st.ds->xinfo;
        MTLVertexDescriptor* tvd = [MTLVertexDescriptor vertexDescriptor];
        for (int i = 0; i < di->nslots; i++) {
            const y0_spvx_slot* sl = &di->slots[i];
            if (sl->patch || sl->loc < 0) continue;
            static const MTLVertexFormat ff[3][4] = {
                { MTLVertexFormatFloat, MTLVertexFormatFloat2, MTLVertexFormatFloat3, MTLVertexFormatFloat4 },
                { MTLVertexFormatInt, MTLVertexFormatInt2, MTLVertexFormatInt3, MTLVertexFormatInt4 },
                { MTLVertexFormatUInt, MTLVertexFormatUInt2, MTLVertexFormatUInt3, MTLVertexFormatUInt4 } };
            uint32_t kk = sl->kind == 2 ? 1 : sl->kind == 3 ? 2 : 0, cc = sl->comps ? sl->comps - 1 : 0;
            MTLVertexAttributeDescriptor* a = tvd.attributes[sl->loc];
            a.format = ff[kk][cc > 3 ? 3 : cc];
            a.offset = (NSUInteger)(sl->loc + 1) * 16;
            a.bufferIndex = 29;
        }
        tvd.layouts[29].stride = (NSUInteger)(hi->stride ? hi->stride : 1) * 16;
        tvd.layouts[29].stepFunction = MTLVertexStepFunctionPerPatchControlPoint;
        pd.vertexDescriptor = tvd;
        pd.tessellationPartitionMode = hi->spacing == 1 ? MTLTessellationPartitionModeFractionalEven : hi->spacing == 2 ? MTLTessellationPartitionModeFractionalOdd : MTLTessellationPartitionModeInteger;
        pd.tessellationFactorStepFunction = MTLTessellationFactorStepFunctionPerPatch;
        pd.tessellationOutputWindingOrder = hi->cw ? MTLWindingCounterClockwise : MTLWindingClockwise;
        pd.tessellationFactorFormat = MTLTessellationFactorFormatHalf;
        pd.tessellationControlPointIndexType = MTLTessellationControlPointIndexTypeNone;
        pd.maxTessellationFactor = 64;
    } else if (gs_mode != 2) pd.vertexDescriptor = vd;
    const uint32_t* b = st.blend ? st.blend->desc : NULL;
    for (int i = 0; i < 8; i++) {
        if (!enc_rt[i] || gs_mode == 1) continue;
        MTLRenderPipelineColorAttachmentDescriptor* ca = pd.colorAttachments[i];
        ca.pixelFormat = enc_rt[i].pixelFormat;
        if (!b) continue;
        const uint32_t* rt = b + 2 + 8 * (b[1] ? i : 0);
        ca.blendingEnabled = rt[0] != 0;
        ca.sourceRGBBlendFactor = blend_factor(rt[1]);
        ca.destinationRGBBlendFactor = blend_factor(rt[2]);
        ca.rgbBlendOperation = (MTLBlendOperation)(rt[3] - 1);
        ca.sourceAlphaBlendFactor = blend_factor(rt[4]);
        ca.destinationAlphaBlendFactor = blend_factor(rt[5]);
        ca.alphaBlendOperation = (MTLBlendOperation)(rt[6] - 1);
        uint8_t wm = (uint8_t)rt[7];
        ca.writeMask = ((wm & 1) ? MTLColorWriteMaskRed : 0) | ((wm & 2) ? MTLColorWriteMaskGreen : 0) | ((wm & 4) ? MTLColorWriteMaskBlue : 0) | ((wm & 8) ? MTLColorWriteMaskAlpha : 0);
    }
    if (b) pd.alphaToCoverageEnabled = b[0] != 0;
    if (enc_ds && gs_mode != 1) {
        pd.depthAttachmentPixelFormat = enc_ds.pixelFormat;
        if (enc_ds.pixelFormat == MTLPixelFormatDepth32Float_Stencil8) pd.stencilAttachmentPixelFormat = enc_ds.pixelFormat;
    }
    NSError* err = nil;
    double t0 = CACurrentMediaTime();
    p = [dev newRenderPipelineStateWithDescriptor:pd error:&err];
    double dt = (CACurrentMediaTime() - t0) * 1000;
    if (dt > 2 && getenv("Y0_HITCH")) fprintf(stderr, "[y0 hitch] pso #%d %.1f ms\n", pso_count, dt);
    if (!p && st.ps) {
        id<MTLFunction> lv, lf;
        if (link_shaders(st.vs, st.ps, &lv, &lf)) { pd.vertexFunction = lv; pd.fragmentFunction = lf; err = nil; p = [dev newRenderPipelineStateWithDescriptor:pd error:&err]; }
    }
    if (!p) {
        fprintf(stderr, "[y0 d3d] pipeline error: %s\n", [[err localizedDescription] UTF8String]);
        if (getenv("Y0_PSO_DUMP") && st.vs->msl && st.ps && st.ps->msl) fprintf(stderr, "=== VS\n%s\n=== PS\n%s\n", st.vs->msl, st.ps->msl);
        *slot = &pso_failed;
        return nil;
    }
    *slot = (__bridge_retained void*)p;
    pso_count++;
    return p;
}

static id<MTLDepthStencilState> get_dss(void) {
    uint32_t def[13] = { 1, 1, 2, 0, 0xffff, 1, 1, 1, 8, 1, 1, 1, 8 };
    const uint32_t* d = st.depth ? st.depth->desc : def;
    void** slot = kc_slot(&dss_cache, d, 13 * sizeof *d);
    if (*slot) return (__bridge id<MTLDepthStencilState>)*slot;
    id<MTLDepthStencilState> s;
    MTLDepthStencilDescriptor* dd = [MTLDepthStencilDescriptor new];
    dd.depthCompareFunction = d[0] ? (MTLCompareFunction)(d[2] - 1) : MTLCompareFunctionAlways;
    dd.depthWriteEnabled = d[0] && d[1];
    if (d[3]) {
        uint8_t rm = (uint8_t)d[4], wm = (uint8_t)(d[4] >> 8);
        MTLStencilDescriptor* f = [MTLStencilDescriptor new];
        f.stencilFailureOperation = (MTLStencilOperation)(d[5] - 1);
        f.depthFailureOperation = (MTLStencilOperation)(d[6] - 1);
        f.depthStencilPassOperation = (MTLStencilOperation)(d[7] - 1);
        f.stencilCompareFunction = (MTLCompareFunction)(d[8] - 1);
        f.readMask = rm;
        f.writeMask = wm;
        MTLStencilDescriptor* bk = [MTLStencilDescriptor new];
        bk.stencilFailureOperation = (MTLStencilOperation)(d[9] - 1);
        bk.depthFailureOperation = (MTLStencilOperation)(d[10] - 1);
        bk.depthStencilPassOperation = (MTLStencilOperation)(d[11] - 1);
        bk.stencilCompareFunction = (MTLCompareFunction)(d[12] - 1);
        bk.readMask = rm;
        bk.writeMask = wm;
        dd.frontFaceStencil = f;
        dd.backFaceStencil = bk;
    }
    s = [dev newDepthStencilStateWithDescriptor:dd];
    *slot = (__bridge_retained void*)s;
    return s;
}

static MTLBlendFactor blend_factor(uint32_t d) {
    static const MTLBlendFactor t[20] = {
        MTLBlendFactorZero, MTLBlendFactorZero, MTLBlendFactorOne, MTLBlendFactorSourceColor, MTLBlendFactorOneMinusSourceColor,
        MTLBlendFactorSourceAlpha, MTLBlendFactorOneMinusSourceAlpha, MTLBlendFactorDestinationAlpha, MTLBlendFactorOneMinusDestinationAlpha,
        MTLBlendFactorDestinationColor, MTLBlendFactorOneMinusDestinationColor, MTLBlendFactorSourceAlphaSaturated, MTLBlendFactorZero,
        MTLBlendFactorZero, MTLBlendFactorBlendColor, MTLBlendFactorOneMinusBlendColor, MTLBlendFactorSource1Color,
        MTLBlendFactorOneMinusSource1Color, MTLBlendFactorSource1Alpha, MTLBlendFactorOneMinusSource1Alpha };
    return d < 20 ? t[d] : MTLBlendFactorOne;
}
static int drawlog;
static void dump_after_draw(void);
static uint32_t cur_count;
static int ps_skipped(uint32_t sid) {
    static char* list = (char*)-1;
    if (list == (char*)-1) list = getenv("Y0_SKIP_PS");
    if (!list || !sid) return 0;
    static double t0, after = -1;
    if (after < 0) { const char* e = getenv("Y0_SKIP_AFTER"); after = e ? atof(e) : 0; t0 = CACurrentMediaTime(); }
    if (CACurrentMediaTime() - t0 < after) return 0;
    char key[16];
    snprintf(key, sizeof key, ",%u,", sid);
    char buf[512];
    snprintf(buf, sizeof buf, ",%s,", list);
    return strstr(buf, key) != NULL;
}
static __unsafe_unretained id<MTLRenderPipelineState> cur_pso;
static __unsafe_unretained id<MTLDepthStencilState> cur_dss;
static id<MTLTexture> sn_rt[8], sn_ds;
static void ec_vbuf(__unsafe_unretained id<MTLRenderCommandEncoder> e, __unsafe_unretained id<MTLBuffer> b, NSUInteger off, int i) {
    const void* k = (__bridge const void*)b;
    if (ec.vb[i] == k) { if (ec.vbo[i] != off) { [e setVertexBufferOffset:off atIndex:i]; ec.vbo[i] = off; } return; }
    [e setVertexBuffer:b offset:off atIndex:i];
    ec.vb[i] = k; ec.vbo[i] = off;
}
static void ec_fbuf(__unsafe_unretained id<MTLRenderCommandEncoder> e, __unsafe_unretained id<MTLBuffer> b, NSUInteger off, int i) {
    const void* k = (__bridge const void*)b;
    if (ec.fb[i] == k) { if (ec.fbo[i] != off) { [e setFragmentBufferOffset:off atIndex:i]; ec.fbo[i] = off; } return; }
    [e setFragmentBuffer:b offset:off atIndex:i];
    ec.fb[i] = k; ec.fbo[i] = off;
}
static void st_resync(void) {
    st.ok = 0;
    st.sy_cb[0] = st.sy_cb[1] = st.sy_srv[0] = st.sy_srv[1] = st.sy_samp[0] = st.sy_samp[1] = st.sy_vb = 0;
}
static int prepare_draw(void) {
    if (st.ps && ps_skipped(st.ps->sid)) return 0;
    if (enc && st.dsv && !enc_ds && ds_used()) st.dirty_targets = 1;
    open_pass();
    __unsafe_unretained id<MTLRenderCommandEncoder> e = enc;
    if (!e) { skip_noenc++; return 0; }
    if (ec.enc != (__bridge const void*)e) {
        memset(&ec, 0, sizeof ec);
        ec.enc = (__bridge const void*)e;
        ec.cull = ec.wind = ec.fill = ec.clip = ec.sref = ~0u;
        ec.bc[0] = -1;
        st_resync();
    }
    if (enc_skipc && draw_writes_color()) {
        pass_cw = 1;
        force_reopen = 1;
        st.dirty_targets = 1;
        open_pass();
        e = enc;
        if (!e) { skip_noenc++; return 0; }
        if (ec.enc != (__bridge const void*)e) {
            memset(&ec, 0, sizeof ec);
            ec.enc = (__bridge const void*)e;
            ec.cull = ec.wind = ec.fill = ec.clip = ec.sref = ~0u;
            ec.bc[0] = -1;
            st_resync();
        }
    }
    pass_draws++;
    if (!enc_skipc && !pass_cw) pass_cw = draw_writes_color();
    int rt_changed = enc_ds != sn_ds;
    for (int i = 0; i < 8 && !rt_changed; i++) rt_changed = enc_rt[i] != sn_rt[i];
    if (rt_changed) {
        for (int i = 0; i < 8; i++) sn_rt[i] = enc_rt[i];
        sn_ds = enc_ds;
        st.ok &= ~(OK_PSO | OK_ENC);
    }
    if (!(st.ok & OK_PSO)) { cur_pso = get_pso(); st.ok |= OK_PSO; }
    __unsafe_unretained id<MTLRenderPipelineState> p = cur_pso;
    if (!p) { skip_pso++; return 0; }
    if ((st.gs && gs_mode != 2) || (st.hs && gs_mode != 3)) { skip_stage++; return 0; }
    if (prof_frame) { prof_cw |= draw_writes_color(); prof_ps |= st.ps != NULL; if (st.ps) prof_psid = st.ps->sid; }
    if (labels_on > 0 && st.ps && !lbl_ps) lbl_ps = st.ps->sid;
    if (drawlog) {
        const uint32_t* rs0 = st.raster ? st.raster->desc : NULL;
        id<MTLTexture> t = enc_rt[0] ? enc_rt[0] : enc_ds;
        fprintf(stderr, "[y0 draw] vs=%u ps=%u n=%u topo=%u rt=%lux%lu fmt=%lu nrt=%d ds=%d blend=%p depth=%p cull=%u vp=%.0f,%.0f,%.0f,%.0f\n",
                st.vs ? st.vs->sid : 0, st.ps ? st.ps->sid : 0, cur_count, st.topology, (unsigned long)t.width, (unsigned long)t.height,
                (unsigned long)(enc_rt[0] ? enc_rt[0].pixelFormat : 0), enc_rt[1] != nil, enc_ds != nil, (void*)st.blend, (void*)st.depth,
                rs0 ? rs0[1] : 3, st.viewport[0], st.viewport[1], st.viewport[2], st.viewport[3]);
        if (st.ps) for (int i = 0; i < 32; i++) {
            if (!(st.ps->srv_mask & (1u << i))) continue;
            res* v = st.srv[1][i];
            id<MTLTexture> vt = v ? v->view_tex : nil;
            fprintf(stderr, "[y0 draw]   t%d %lux%lu mtlfmt=%lu type=%lu swz=%08x\n", i, (unsigned long)vt.width, (unsigned long)vt.height, (unsigned long)vt.pixelFormat, (unsigned long)vt.textureType, vt ? *(uint32_t*)&(MTLTextureSwizzleChannels){ vt.swizzle.red, vt.swizzle.green, vt.swizzle.blue, vt.swizzle.alpha } : 0);
        }
    }
    if (!(st.ok & OK_ENC)) {
        if (ec.pso != (__bridge const void*)p) { [e setRenderPipelineState:p]; ec.pso = (__bridge const void*)p; }
        if (!(st.ok & OK_DSS)) { cur_dss = get_dss(); st.ok |= OK_DSS; }
        static id<MTLDepthStencilState> dss_off;
        if (!dss_off) dss_off = [dev newDepthStencilStateWithDescriptor:[MTLDepthStencilDescriptor new]];
        __unsafe_unretained id<MTLDepthStencilState> dss = enc_ds ? cur_dss : dss_off;
        if (ec.dss != (__bridge const void*)dss) { [e setDepthStencilState:dss]; ec.dss = (__bridge const void*)dss; }
        if (ec.sref != st.stencil_ref) { [e setStencilReferenceValue:st.stencil_ref]; ec.sref = st.stencil_ref; }
        if (memcmp(ec.bc, st.blend_factor, sizeof ec.bc)) { [e setBlendColorRed:st.blend_factor[0] green:st.blend_factor[1] blue:st.blend_factor[2] alpha:st.blend_factor[3]]; memcpy(ec.bc, st.blend_factor, sizeof ec.bc); }
        const uint32_t* rs = st.raster ? st.raster->desc : NULL;
        uint32_t cull = rs ? rs[1] : 3;
        if (ec.cull != cull) { [e setCullMode:(MTLCullMode)(cull - 1)]; ec.cull = cull; }
        uint32_t wind = rs && rs[2];
        if (ec.wind != wind) { [e setFrontFacingWinding:wind ? MTLWindingCounterClockwise : MTLWindingClockwise]; ec.wind = wind; }
        uint32_t fill = rs && rs[0] == 2;
        if (ec.fill != fill) { [e setTriangleFillMode:fill ? MTLTriangleFillModeLines : MTLTriangleFillModeFill]; ec.fill = fill; }
        uint32_t b3 = rs ? rs[3] : 0, b4 = rs ? rs[4] : 0, b5 = rs ? rs[5] : 0, clip = rs ? rs[6] != 0 : 1;
        if (!ec.has_rs || ec.rs3 != b3 || ec.rs4 != b4 || ec.rs5 != b5) {
            float clamp, slope;
            memcpy(&clamp, &b4, 4);
            memcpy(&slope, &b5, 4);
            [e setDepthBias:(float)(int32_t)b3 slopeScale:slope clamp:clamp];
            ec.rs3 = b3; ec.rs4 = b4; ec.rs5 = b5; ec.has_rs = 1;
        }
        if (ec.clip != clip) { [e setDepthClipMode:clip ? MTLDepthClipModeClip : MTLDepthClipModeClamp]; ec.clip = clip; }
        id<MTLTexture> t0 = enc_rt[0] ? enc_rt[0] : enc_ds;
        double tw = t0.width, th = t0.height;
        MTLViewport vp = { st.viewport[0], st.viewport[1], st.viewport[2], st.viewport[3], st.viewport[4], st.viewport[5] };
        if (vp.width <= 0 || vp.height <= 0) vp = (MTLViewport){ 0, 0, tw, th, 0, 1 };
        if (st.nvp > 1) {
            MTLViewport vps[16];
            for (uint32_t i = 0; i < st.nvp; i++) vps[i] = (MTLViewport){ st.viewports[i][0], st.viewports[i][1], st.viewports[i][2], st.viewports[i][3], st.viewports[i][4], st.viewports[i][5] };
            [e setViewports:vps count:st.nvp];
            memset(&ec.vp, 0xff, sizeof ec.vp);
        } else if (memcmp(&ec.vp, &vp, sizeof vp)) { [e setViewport:vp]; ec.vp = vp; }
        MTLScissorRect sc = { 0, 0, (NSUInteger)tw, (NSUInteger)th };
        if (rs && rs[7]) {
            int32_t x0 = st.scissor[0] < 0 ? 0 : st.scissor[0], y0 = st.scissor[1] < 0 ? 0 : st.scissor[1];
            int32_t x1 = st.scissor[2] > tw ? (int32_t)tw : st.scissor[2], y1 = st.scissor[3] > th ? (int32_t)th : st.scissor[3];
            if (x1 <= x0 || y1 <= y0) { skip_scissor++; return 0; }
            sc = (MTLScissorRect){ (NSUInteger)x0, (NSUInteger)y0, (NSUInteger)(x1 - x0), (NSUInteger)(y1 - y0) };
        }
        if (memcmp(&ec.sc, &sc, sizeof sc)) { [e setScissorRect:sc]; ec.sc = sc; }
        st.ok |= OK_ENC;
    }
    uint32_t vm = ~st.sy_vb & 0xFFFF;
    while (vm) {
        int i = __builtin_ctz(vm);
        vm &= vm - 1;
        res* vr = st.vb[i].buf;
        if (vr && vr->buf) ec_vbuf(e, vr->buf, st.vb[i].offset, VB_BASE + i);
    }
    st.sy_vb = 0xFFFF;
    if (!ec.vb[ZERO_VB]) ec_vbuf(e, zero_buf, 0, ZERO_VB);
    for (int s = 0; s < 2; s++) {
        res* sh = s == 0 ? st.vs : st.ps;
        if (!sh) continue;
        uint32_t cm = sh->cb_mask & 0xFFFF;
        uint32_t m = cm & ~st.sy_cb[s];
        while (m) {
            int i = __builtin_ctz(m);
            m &= m - 1;
            res* cr = st.cb[s][i];
            __unsafe_unretained id<MTLBuffer> b = cr && cr->buf ? cr->buf : zero_buf;
            if (b == zero_buf) bind_zero_cb++;
            NSUInteger off = (NSUInteger)st.cb_first[s][i] * 16;
            if (s == 0) ec_vbuf(e, b, off, i); else ec_fbuf(e, b, off, i);
        }
        st.sy_cb[s] |= cm;
        m = sh->srv_mask & (~st.sy_srv[s] | sh->srv_buf_mask);
        while (m) {
            int i = __builtin_ctz(m);
            m &= m - 1;
            res* sr = st.srv[s][i];
            __unsafe_unretained id<MTLTexture> t = (sh->srv_buf_mask >> i) & 1 ? (buffer_view(sr, 0) ?: dummy_buf()) : sr && sr->view_tex ? sr->view_tex : dummy_tex;
            if (t == dummy_tex) bind_dummy_tex++;
            const void** slot = s == 0 ? &ec.vt[i] : &ec.ft[i];
            if (*slot != (__bridge const void*)t) { if (s == 0) [e setVertexTexture:t atIndex:i]; else [e setFragmentTexture:t atIndex:i]; *slot = (__bridge const void*)t; }
        }
        st.sy_srv[s] |= sh->srv_mask;
        uint32_t sm = sh->sampler_mask & 0xFFFF;
        m = sm & ~st.sy_samp[s];
        while (m) {
            int i = __builtin_ctz(m);
            m &= m - 1;
            res* sr = st.samp[s][i];
            __unsafe_unretained id<MTLSamplerState> sp = sr && sr->samp ? sr->samp : dummy_samp;
            if (sp == dummy_samp) bind_dummy_samp++;
            const void** slot = s == 0 ? &ec.vsm[i] : &ec.fsm[i];
            if (*slot != (__bridge const void*)sp) { if (s == 0) [e setVertexSamplerState:sp atIndex:i]; else [e setFragmentSamplerState:sp atIndex:i]; *slot = (__bridge const void*)sp; }
        }
        st.sy_samp[s] |= sm;
    }
    if (st.ps && st.ps->uav_mask) {
        for (uint32_t m = st.ps->uav_mask & 0xFF; m; m &= m - 1) {
            int i = __builtin_ctz(m);
            res* u = st.ps_uav[i];
            id<MTLTexture> t = (st.ps->uav_buf_mask >> i) & 1 ? buffer_view(u, 1) : (u ? u->view_tex : nil);
            if (!t) continue;
            if (u->target) { u->target->wgen = cmd_gen; u->target->gpu_written = 1; }
            [e setFragmentTexture:t atIndex:64 + i];
            if ((st.ps->uav_buf_mask >> i) & 1) [e setFragmentBuffer:u->target->buf offset:u->buf_off atIndex:16 + i];
            if (((st.ps->counter_mask >> i) & 1) && u->counter) { [e setFragmentTexture:u->counter_tex atIndex:72 + i]; [e setFragmentBuffer:u->counter offset:0 atIndex:24 + i]; }
        }
    }
    return 1;
}

static MTLPrimitiveType prim(void) {
    switch (st.topology) {
    case 1: return MTLPrimitiveTypePoint;
    case 2: return MTLPrimitiveTypeLine;
    case 3: return MTLPrimitiveTypeLineStrip;
    case 5: return MTLPrimitiveTypeTriangleStrip;
    default: return MTLPrimitiveTypeTriangle;
    }
}

static void bind_stage_res(id e, res* sh, int s, int compute) {
    for (uint32_t m = sh->cb_mask & 0xFFFF; m; m &= m - 1) {
        int i = __builtin_ctz(m);
        res* cr = st.cb[s][i];
        id<MTLBuffer> b = cr && cr->buf ? cr->buf : zero_buf;
        NSUInteger off = (NSUInteger)st.cb_first[s][i] * 16;
        if (compute) [(id<MTLComputeCommandEncoder>)e setBuffer:b offset:off atIndex:i]; else [(id<MTLRenderCommandEncoder>)e setVertexBuffer:b offset:off atIndex:i];
    }
    for (uint32_t m = sh->srv_mask; m; m &= m - 1) {
        int i = __builtin_ctz(m);
        res* sr = st.srv[s][i];
        id<MTLTexture> t = (sh->srv_buf_mask >> i) & 1 ? (buffer_view(sr, 0) ?: dummy_buf()) : (sr && sr->view_tex ? sr->view_tex : dummy_tex);
        if (compute) [(id<MTLComputeCommandEncoder>)e setTexture:t atIndex:i]; else [(id<MTLRenderCommandEncoder>)e setVertexTexture:t atIndex:i];
    }
    for (uint32_t m = sh->sampler_mask & 0xFFFF; m; m &= m - 1) {
        int i = __builtin_ctz(m);
        res* sr = st.samp[s][i];
        id<MTLSamplerState> sp = sr && sr->samp ? sr->samp : dummy_samp;
        if (compute) [(id<MTLComputeCommandEncoder>)e setSamplerState:sp atIndex:i]; else [(id<MTLRenderCommandEncoder>)e setVertexSamplerState:sp atIndex:i];
    }
}
static int vs_capture_ready(res* vs) {
    if (vs->fn_cap) return 1;
    if (vs->cap_tried || !vs->blob) return 0;
    vs->cap_tried = 1;
    y0_shader_out so;
    if (y0_translate_shader_ex(vs->blob, vs->blob_len, &so, 2)) { fprintf(stderr, "[y0 d3d] VS capture translation failed\n"); return 0; }
    MTLCompileOptions* o = [MTLCompileOptions new];
    o.languageVersion = MTLLanguageVersion2_3;
    NSError* err = nil;
    id<MTLLibrary> lib = [dev newLibraryWithSource:@(so.msl) options:o error:&err];
    if (!lib) { fprintf(stderr, "[y0 d3d] VS capture compile error: %s\n", [[err localizedDescription] UTF8String]); free(so.msl); return 0; }
    vs->fn_cap = y0_mkfn(lib, @(so.entry));
    vs->xinfo = malloc(sizeof *vs->xinfo);
    *vs->xinfo = so.xi;
    free(so.msl);
    return vs->fn_cap != nil;
}
static uint32_t* build_prims(int indexed, uint32_t count, uint32_t first, int32_t base, uint32_t nin, uint32_t* np_out) {
    uint32_t topo = st.topology;
    *np_out = 0;
    const uint8_t* ib = NULL;
    int wide = st.ib_format == 42;
    if (indexed) {
        if (!st.ib || !st.ib->buf) return NULL;
        gpu_sync(st.ib);
        ib = (const uint8_t*)[st.ib->buf contents] + st.ib_offset;
    }
    uint32_t* idx = malloc(sizeof(uint32_t) * (count + 1));
    for (uint32_t k = 0; k < count; k++) {
        if (!indexed) { idx[k] = first + k; continue; }
        uint32_t v = wide ? ((const uint32_t*)ib)[first + k] : ((const uint16_t*)ib)[first + k];
        idx[k] = (wide ? v == 0xffffffffu : v == 0xffffu) ? 0xffffffffu : (uint32_t)((int32_t)v + base);
    }
    uint32_t cap = count * 6 + 6, np = 0;
    uint32_t* prims = malloc(sizeof(uint32_t) * cap);
    uint32_t want = topo == 1 ? 1 : (topo == 2 || topo == 3) ? 2 : (topo == 4 || topo == 5) ? 3 : topo == 10 ? 4 : topo == 12 ? 6 : topo >= 33 && topo <= 64 ? topo - 32 : 0;
    if (want == nin) {
        if (topo == 1 || topo == 2 || topo == 4 || topo == 10 || topo == 12 || topo >= 33) {
            for (uint32_t k = 0; k + nin <= count; k += nin) {
                int bad = 0;
                for (uint32_t j = 0; j < nin; j++) bad |= idx[k + j] == 0xffffffffu;
                if (bad) continue;
                for (uint32_t j = 0; j < nin; j++) prims[np * nin + j] = idx[k + j];
                np++;
            }
        } else {
            uint32_t run = 0;
            for (uint32_t k = 0; k < count; k++) {
                if (idx[k] == 0xffffffffu) { run = 0; continue; }
                run++;
                if (run < nin) continue;
                if (nin == 2) { prims[np * 2] = idx[k - 1]; prims[np * 2 + 1] = idx[k]; }
                else if ((run - 3) & 1) { prims[np * 3] = idx[k - 1]; prims[np * 3 + 1] = idx[k - 2]; prims[np * 3 + 2] = idx[k]; }
                else { prims[np * 3] = idx[k - 2]; prims[np * 3 + 1] = idx[k - 1]; prims[np * 3 + 2] = idx[k]; }
                np++;
            }
        }
    }
    free(idx);
    if (!np) { free(prims); return NULL; }
    *np_out = np;
    return prims;
}
static void tess_draw(int indexed, uint32_t count, uint32_t first, int32_t base, uint32_t ninst, uint32_t first_inst);
static int vs_capture_pass(uint32_t minv, uint32_t nverts, id<MTLBuffer> capbuf, uint32_t inst) {
    uint32_t cparams[2] = { minv, (uint32_t)st.vs->xinfo->stride };
    end_enc();
    st.dirty_targets = 1;
    begin_cmd();
    MTLRenderPassDescriptor* rp = [MTLRenderPassDescriptor renderPassDescriptor];
    rp.renderTargetWidth = 1;
    rp.renderTargetHeight = 1;
    rp.defaultRasterSampleCount = 1;
    id<MTLRenderCommandEncoder> ce = [cmd renderCommandEncoderWithDescriptor:rp];
    gs_mode = 1;
    id<MTLRenderPipelineState> cp = get_pso();
    gs_mode = 0;
    if (!cp) { [ce endEncoding]; skip_pso++; return 0; }
    [ce setRenderPipelineState:cp];
    for (int i = 0; i < 16; i++) if (st.vb[i].buf && st.vb[i].buf->buf) [ce setVertexBuffer:st.vb[i].buf->buf offset:st.vb[i].offset atIndex:VB_BASE + i];
    [ce setVertexBuffer:zero_buf offset:0 atIndex:ZERO_VB];
    bind_stage_res(ce, st.vs, 0, 0);
    [ce setVertexBuffer:capbuf offset:0 atIndex:14];
    [ce setVertexBuffer:[dev newBufferWithBytes:cparams length:sizeof cparams options:MTLResourceStorageModeShared] offset:0 atIndex:15];
    [ce drawPrimitives:MTLPrimitiveTypePoint vertexStart:minv vertexCount:nverts instanceCount:1 baseInstance:inst];
    [ce endEncoding];
    return 1;
}
static void gs_draw(int indexed, uint32_t count, uint32_t first, int32_t base, uint32_t ninst, uint32_t first_inst) {
    res* g = st.gs;
    shader_ready(st.vs);
    shader_ready(g);
    if (!g->fn || !g->fn_pass || !g->xinfo || !st.vs || !vs_capture_ready(st.vs)) { skip_stage++; return; }
    if (!g->cpso) {
        NSError* err = nil;
        g->cpso = [dev newComputePipelineStateWithFunction:g->fn error:&err];
        if (!g->cpso) { fprintf(stderr, "[y0 d3d] GS pipeline error: %s\n", [[err localizedDescription] UTF8String]); return; }
    }
    const y0_spvx_info* gi = g->xinfo;
    uint32_t nin = (uint32_t)gi->nin, np = 0;
    uint32_t* prims = build_prims(indexed, count, first, base, nin, &np);
    if (!prims) return;
    uint32_t minv = 0xffffffffu, maxv = 0;
    for (uint32_t k = 0; k < np * nin; k++) { if (prims[k] < minv) minv = prims[k]; if (prims[k] > maxv) maxv = prims[k]; }
    for (uint32_t k = 0; k < np * nin; k++) prims[k] -= minv;
    uint32_t nverts = maxv - minv + 1, vstride = (uint32_t)st.vs->xinfo->stride, ostride = (uint32_t)gi->stride, gin = (uint32_t)gi->ninst, maxout = (uint32_t)gi->maxout;
    uint32_t nout = np * gin * maxout, nidx = np * gin * (uint32_t)gi->idx_per_prim;
    id<MTLBuffer> vbuf = [dev newBufferWithBytes:prims length:sizeof(uint32_t) * np * nin options:MTLResourceStorageModeShared];
    free(prims);
    MTLPrimitiveType ptype = gi->out_topo == 1 ? MTLPrimitiveTypePoint : gi->out_topo == 2 ? MTLPrimitiveTypeLine : MTLPrimitiveTypeTriangle;
    for (uint32_t ii = 0; ii < ninst; ii++) {
        id<MTLBuffer> capbuf = [dev newBufferWithLength:(NSUInteger)nverts * (vstride ? vstride : 1) * 16 options:MTLResourceStorageModePrivate];
        id<MTLBuffer> outbuf = [dev newBufferWithLength:(NSUInteger)(nout + 1) * (ostride ? ostride : 1) * 16 options:MTLResourceStorageModeShared];
        float dead[4] = { 2, 2, 2, 1 };
        memcpy((uint8_t*)[outbuf contents] + (NSUInteger)nout * ostride * 16, dead, 16);
        id<MTLBuffer> idxbuf = [dev newBufferWithLength:(NSUInteger)(nidx ? nidx : 1) * 4 options:MTLResourceStorageModeShared];
        uint32_t* ip = [idxbuf contents];
        for (uint32_t k = 0; k < nidx; k++) ip[k] = nout;
        uint32_t gparams[4] = { np, vstride, ostride, gin };
        if (!vs_capture_pass(minv, nverts, capbuf, first_inst + ii)) return;
        id<MTLComputeCommandEncoder> ge = [cmd computeCommandEncoder];
        [ge setComputePipelineState:g->cpso];
        bind_stage_res(ge, g, 3, 1);
        [ge setBuffer:capbuf offset:0 atIndex:16];
        [ge setBuffer:outbuf offset:0 atIndex:17];
        [ge setBuffer:idxbuf offset:0 atIndex:18];
        [ge setBuffer:vbuf offset:0 atIndex:19];
        [ge setBuffer:[dev newBufferWithBytes:gparams length:sizeof gparams options:MTLResourceStorageModeShared] offset:0 atIndex:20];
        [ge dispatchThreadgroups:MTLSizeMake((np + 63) / 64, gin, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
        [ge endEncoding];
        gs_mode = 2;
        st.ok &= ~(OK_PSO | OK_ENC);
        int ok = prepare_draw();
        if (ok) {
            id<MTLBuffer> pb = [dev newBufferWithBytes:&ostride length:4 options:MTLResourceStorageModeShared];
            ec_vbuf(enc, outbuf, 0, 29);
            ec_vbuf(enc, pb, 0, 28);
            [enc drawIndexedPrimitives:ptype indexCount:nidx indexType:MTLIndexTypeUInt32 indexBuffer:idxbuf indexBufferOffset:0];
        }
        gs_mode = 0;
        st.ok &= ~(OK_PSO | OK_ENC);
        st.sy_vb = 0;
        ec.vb[28] = ec.vb[29] = NULL;
    }
}
static void tess_draw(int indexed, uint32_t count, uint32_t first, int32_t base, uint32_t ninst, uint32_t first_inst) {
    res* h = st.hs;
    res* d = st.ds;
    shader_ready(st.vs);
    shader_ready(h);
    shader_ready(d);
    if (!d || !h->fn || !h->xinfo || !d->fn || !d->xinfo || !st.vs || !vs_capture_ready(st.vs)) { skip_stage++; return; }
    if (!h->cpso) {
        NSError* err = nil;
        h->cpso = [dev newComputePipelineStateWithFunction:h->fn error:&err];
        if (!h->cpso) { fprintf(stderr, "[y0 d3d] HS pipeline error: %s\n", [[err localizedDescription] UTF8String]); return; }
    }
    const y0_spvx_info* hi = h->xinfo;
    if (hi->domain == 3) { skip_stage++; return; }
    uint32_t nin = (uint32_t)hi->nin, np = 0;
    uint32_t* prims = build_prims(indexed, count, first, base, nin, &np);
    if (!prims) return;
    uint32_t minv = 0xffffffffu, maxv = 0;
    for (uint32_t k = 0; k < np * nin; k++) { if (prims[k] < minv) minv = prims[k]; if (prims[k] > maxv) maxv = prims[k]; }
    for (uint32_t k = 0; k < np * nin; k++) prims[k] -= minv;
    uint32_t nverts = maxv - minv + 1, vstride = (uint32_t)st.vs->xinfo->stride, nocp = (uint32_t)hi->maxout;
    uint32_t ostride = (uint32_t)(hi->stride ? hi->stride : 1), pstride = (uint32_t)hi->pstride, nw = hi->domain == 2 ? 3 : 2;
    id<MTLBuffer> vbuf = [dev newBufferWithBytes:prims length:sizeof(uint32_t) * np * nin options:MTLResourceStorageModeShared];
    free(prims);
    for (uint32_t ii = 0; ii < ninst; ii++) {
        id<MTLBuffer> capbuf = [dev newBufferWithLength:(NSUInteger)nverts * (vstride ? vstride : 1) * 16 options:MTLResourceStorageModePrivate];
        id<MTLBuffer> cpbuf = [dev newBufferWithLength:(NSUInteger)np * nocp * ostride * 16 options:MTLResourceStorageModePrivate];
        id<MTLBuffer> patchbuf = [dev newBufferWithLength:(NSUInteger)np * pstride * 16 options:MTLResourceStorageModePrivate];
        id<MTLBuffer> facbuf = [dev newBufferWithLength:(NSUInteger)np * nw * 4 options:MTLResourceStorageModePrivate];
        uint32_t hparams[3] = { vstride, ostride, pstride };
        if (!vs_capture_pass(minv, nverts, capbuf, first_inst + ii)) return;
        id<MTLComputeCommandEncoder> he = [cmd computeCommandEncoder];
        [he setComputePipelineState:h->cpso];
        bind_stage_res(he, h, 5, 1);
        [he setBuffer:capbuf offset:0 atIndex:16];
        [he setBuffer:cpbuf offset:0 atIndex:17];
        [he setBuffer:patchbuf offset:0 atIndex:18];
        [he setBuffer:facbuf offset:0 atIndex:19];
        [he setBuffer:vbuf offset:0 atIndex:20];
        [he setBuffer:[dev newBufferWithBytes:hparams length:sizeof hparams options:MTLResourceStorageModeShared] offset:0 atIndex:21];
        [he dispatchThreadgroups:MTLSizeMake(np, 1, 1) threadsPerThreadgroup:MTLSizeMake(nocp, 1, 1)];
        [he endEncoding];
        gs_mode = 3;
        st.ok &= ~(OK_PSO | OK_ENC);
            if (prepare_draw()) {
                    ec_vbuf(enc, cpbuf, 0, 29);
            bind_stage_res(enc, d, 4, 0);
            memset(ec.vb, 0, 16 * sizeof ec.vb[0]);
            memset(ec.vt, 0, sizeof ec.vt);
            memset(ec.vsm, 0, sizeof ec.vsm);
            [enc setTessellationFactorBuffer:facbuf offset:0 instanceStride:0];
            [enc drawPatches:nocp patchStart:0 patchCount:np patchIndexBuffer:nil patchIndexBufferOffset:0 instanceCount:1 baseInstance:0];
        }
        gs_mode = 0;
        st.ok &= ~(OK_PSO | OK_ENC);
        st.sy_vb = 0;
        st.sy_cb[0] = st.sy_srv[0] = st.sy_samp[0] = 0;
        ec.vb[29] = NULL;
    }
}
M(ctx_Draw) {
    if (st.hs && !st.gs) { draw_count++; tess_draw(0, (uint32_t)c->rdx, (uint32_t)c->r8, 0, 1, 0); return; }
    if (st.gs) { draw_count++; gs_draw(0, (uint32_t)c->rdx, (uint32_t)c->r8, 0, 1, 0); return; }
    draw_count++;
    cur_count = (uint32_t)c->rdx;
    if (!prepare_draw()) return;
    __unsafe_unretained id<MTLRenderCommandEncoder> e = enc;
    [e drawPrimitives:prim() vertexStart:(uint32_t)c->r8 vertexCount:(uint32_t)c->rdx];
    if (drawlog) dump_after_draw();
}
M(ctx_DrawInstanced) {
    if (st.hs && !st.gs) { draw_count++; tess_draw(0, (uint32_t)c->rdx, (uint32_t)c->r9, 0, (uint32_t)c->r8, (uint32_t)ARG(c, 4)); return; }
    if (st.gs) { draw_count++; gs_draw(0, (uint32_t)c->rdx, (uint32_t)c->r9, 0, (uint32_t)c->r8, (uint32_t)ARG(c, 4)); return; }
    draw_count++;
    cur_count = (uint32_t)c->rdx;
    if (!prepare_draw()) return;
    __unsafe_unretained id<MTLRenderCommandEncoder> e = enc;
    [e drawPrimitives:prim() vertexStart:(uint32_t)c->r9 vertexCount:(uint32_t)c->rdx instanceCount:(uint32_t)c->r8 baseInstance:(uint32_t)ARG(c, 4)];
    if (drawlog) dump_after_draw();
}
static void dump_after_draw(void) {
    static int every = -1, from, to, k;
    if (every < 0) { const char* e = getenv("Y0_DUMP_EVERY"); every = e ? atoi(e) : 0; e = getenv("Y0_DUMP_FROM"); from = e ? atoi(e) : 0; e = getenv("Y0_DUMP_TO"); to = e ? atoi(e) : 1 << 30; }
    if (!drawlog || !every) return;
    k++;
    if (k < from || k > to || k % every) return;
    for (int r = 0; r < 8; r++) {
        id<MTLTexture> t = enc_rt[r];
        if (!t || t.sampleCount != 1) continue;
        NSUInteger bpp = t.pixelFormat == MTLPixelFormatR8Unorm ? 1 : t.pixelFormat == MTLPixelFormatRGBA16Float ? 8 : 4;
        end_enc();
        st.dirty_targets = 1;
        if (cmd) { [cmd commit]; cmd = nil; }
        NSUInteger w = t.width, h = t.height;
        id<MTLBuffer> tmp = [dev newBufferWithLength:w * h * bpp options:MTLResourceStorageModeShared];
        id<MTLCommandBuffer> cb = [queue commandBuffer];
        id<MTLBlitCommandEncoder> bl = [cb blitCommandEncoder];
        [bl copyFromTexture:t sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake(w, h, 1) toBuffer:tmp destinationOffset:0 destinationBytesPerRow:w * bpp destinationBytesPerImage:w * h * bpp];
        [bl endEncoding];
        [cb commit];
        [cb waitUntilCompleted];
        char path[256];
        snprintf(path, sizeof path, "/tmp/y0dump/d%05d_rt%d_f%lu_%lux%lu.raw", k, r, (unsigned long)t.pixelFormat, (unsigned long)w, (unsigned long)h);
        FILE* f = fopen(path, "wb");
        if (f) { fwrite([tmp contents], 1, w * h * bpp, f); fclose(f); }
    }
}
static void draw_indexed(uint32_t count, uint32_t first, int32_t base, uint32_t inst, uint32_t first_inst) {
    if (st.hs && !st.gs) { draw_count++; tess_draw(1, count, first, base, inst, first_inst); return; }
    if (st.gs) { draw_count++; gs_draw(1, count, first, base, inst, first_inst); return; }
    draw_count++;
    cur_count = count;
    if (!st.ib || !st.ib->buf || !prepare_draw()) return;
    int wide = st.ib_format == 42;
    NSUInteger off = st.ib_offset + (NSUInteger)first * (wide ? 4 : 2);
    __unsafe_unretained id<MTLRenderCommandEncoder> e = enc;
    __unsafe_unretained id<MTLBuffer> ibuf = st.ib->buf;
    [e drawIndexedPrimitives:prim() indexCount:count indexType:wide ? MTLIndexTypeUInt32 : MTLIndexTypeUInt16 indexBuffer:ibuf
             indexBufferOffset:off instanceCount:inst baseVertex:base baseInstance:first_inst];
    if (drawlog) dump_after_draw();
}
M(ctx_DrawInstancedIndirect) {
    draw_count++;
    res* a = R((com_obj*)c->rdx);
    cur_count = 0;
    if (!a || !a->buf || !prepare_draw()) return;
    [enc drawPrimitives:prim() indirectBuffer:a->buf indirectBufferOffset:(uint32_t)c->r8];
}
M(ctx_DrawIndexedInstancedIndirect) {
    draw_count++;
    res* a = R((com_obj*)c->rdx);
    cur_count = 0;
    if (!a || !a->buf || !st.ib || !st.ib->buf || !prepare_draw()) return;
    int wide = st.ib_format == 42;
    [enc drawIndexedPrimitives:prim() indexType:wide ? MTLIndexTypeUInt32 : MTLIndexTypeUInt16 indexBuffer:st.ib->buf indexBufferOffset:st.ib_offset indirectBuffer:a->buf indirectBufferOffset:(uint32_t)c->r8];
}
M(ctx_DrawIndexed) { draw_indexed((uint32_t)c->rdx, (uint32_t)c->r8, (int32_t)c->r9, 1, 0); }
M(ctx_DrawIndexedInstanced) { draw_indexed((uint32_t)c->rdx, (uint32_t)c->r9, (int32_t)ARG(c, 4), (uint32_t)c->r8, (uint32_t)ARG(c, 5)); }

M(ctx_IASetInputLayout) { st.layout = R((com_obj*)c->rdx); st.ok &= ~(OK_PSO | OK_ENC); }
M(ctx_IASetVertexBuffers) {
    uint32_t first = (uint32_t)c->rdx, n = (uint32_t)c->r8;
    uint64_t* bufs = (uint64_t*)c->r9;
    uint32_t* strides = (uint32_t*)ARG(c, 4);
    uint32_t* offs = (uint32_t*)ARG(c, 5);
    for (uint32_t i = 0; i < n && first + i < 16; i++) {
        res* nb = bufs ? R((com_obj*)bufs[i]) : NULL;
        uint32_t ns = strides ? strides[i] : 0;
        vb_bind* v = &st.vb[first + i];
        if (!v->buf != !nb || v->stride != ns) st.ok &= ~(OK_PSO | OK_ENC);
        v->buf = nb;
        v->stride = ns;
        v->offset = offs ? offs[i] : 0;
    }
    st.sy_vb &= ~slot_bits(first, n, 16);
}
M(ctx_IASetIndexBuffer) { st.ib = R((com_obj*)c->rdx); st.ib_format = (uint32_t)c->r8; st.ib_offset = (uint32_t)c->r9; }
M(ctx_IASetPrimitiveTopology) { st.topology = (uint32_t)c->rdx; }
M(ctx_VSSetShader) { st.vs = R((com_obj*)c->rdx); st.ok &= ~(OK_PSO | OK_ENC); }
M(ctx_PSSetShader) { st.ps = R((com_obj*)c->rdx); st.ok &= ~(OK_PSO | OK_ENC); }
M(ctx_Ignore) { }
static void set_cbs(int s, y0_ctx* c) {
    uint32_t first = (uint32_t)c->rdx, n = (uint32_t)c->r8;
    uint64_t* b = (uint64_t*)c->r9;
    for (uint32_t i = 0; i < n && first + i < 16; i++) { st.cb[s][first + i] = b ? R((com_obj*)b[i]) : NULL; st.cb_first[s][first + i] = 0; }
    st.sy_cb[s] &= ~slot_bits(first, n, 16);
}
static void set_srvs(int s, y0_ctx* c) {
    uint32_t first = (uint32_t)c->rdx, n = (uint32_t)c->r8;
    uint64_t* b = (uint64_t*)c->r9;
    for (uint32_t i = 0; i < n && first + i < 32; i++) st.srv[s][first + i] = b ? R((com_obj*)b[i]) : NULL;
    st.sy_srv[s] &= ~slot_bits(first, n, 32);
}
static void set_samps(int s, y0_ctx* c) {
    uint32_t first = (uint32_t)c->rdx, n = (uint32_t)c->r8;
    uint64_t* b = (uint64_t*)c->r9;
    for (uint32_t i = 0; i < n && first + i < 16; i++) st.samp[s][first + i] = b ? R((com_obj*)b[i]) : NULL;
    st.sy_samp[s] &= ~slot_bits(first, n, 16);
}
M(ctx_VSSetConstantBuffers) { set_cbs(0, c); }
M(ctx_PSSetConstantBuffers) { set_cbs(1, c); }
M(ctx_VSSetShaderResources) { set_srvs(0, c); }
M(ctx_PSSetShaderResources) { set_srvs(1, c); }
M(ctx_VSSetSamplers) { set_samps(0, c); }
M(ctx_PSSetSamplers) { set_samps(1, c); }
M(ctx_CSSetShader) { st.cs = R((com_obj*)c->rdx); }
M(ctx_CSSetConstantBuffers) { set_cbs(2, c); }
M(ctx_CSSetShaderResources) { set_srvs(2, c); }
M(ctx_CSSetSamplers) { set_samps(2, c); }
static void set_counter(res* v, uint32_t value) {
    if (!v || !v->counter || value == 0xffffffffu) return;
    end_enc();
    st.dirty_targets = 1;
    begin_cmd();
    id<MTLBuffer> tmp = [dev newBufferWithBytes:&value length:4 options:MTLResourceStorageModeShared];
    id<MTLBlitCommandEncoder> bl = [cmd blitCommandEncoder];
    [bl copyFromBuffer:tmp sourceOffset:0 toBuffer:v->counter destinationOffset:0 size:4];
    [bl endEncoding];
}
M(ctx_CSSetUnorderedAccessViews) {
    uint32_t first = (uint32_t)c->rdx, n = (uint32_t)c->r8;
    uint64_t* b = (uint64_t*)c->r9;
    const uint32_t* init = (const uint32_t*)ARG(c, 4);
    for (uint32_t i = 0; i < n && first + i < 8; i++) {
        st.uav[first + i] = b ? R((com_obj*)b[i]) : NULL;
        if (init && st.uav[first + i]) set_counter(st.uav[first + i], init[i]);
    }
}
M(ctx_CopyStructureCount) {
    res* d = R((com_obj*)c->rdx);
    res* v = R((com_obj*)c->r9);
    if (!d || !d->buf || !v || !v->counter) return;
    end_enc();
    st.dirty_targets = 1;
    begin_cmd();
    id<MTLBlitCommandEncoder> bl = [cmd blitCommandEncoder];
    [bl copyFromBuffer:v->counter sourceOffset:0 toBuffer:d->buf destinationOffset:(uint32_t)c->r8 size:4];
    [bl endEncoding];
    d->wgen = cmd_gen;
    d->gpu_written = 1;
}
static uint32_t fmt_bytes(uint32_t f) {
    if (f >= 1 && f <= 4) return 16;
    if (f >= 5 && f <= 8) return 12;
    if (f >= 9 && f <= 22) return 8;
    if (f >= 23 && f <= 47) return 4;
    if (f >= 48 && f <= 59) return 2;
    if (f >= 60 && f <= 65) return 1;
    return 4;
}
static id<MTLTexture> buffer_view(res* v, int write) {
    res* t = v ? v->target : NULL;
    if (!t || !t->buf) return nil;
    if (v->buf_tex && v->buf_tex_src == t->buf) return v->buf_tex;
    uint32_t f = v->desc[0], first = v->desc[2], num = v->desc[3], stride = t->desc[5];
    MTLPixelFormat pf = f ? mtl_format(f, 0) : MTLPixelFormatR32Uint;
    uint32_t eb = f ? fmt_bytes(f) : 4, off, width;
    if (!f || f == 39 || f == 40 || f == 41 || f == 42) {
        pf = (f == 41) ? MTLPixelFormatR32Float : (f == 43 ? MTLPixelFormatR32Sint : MTLPixelFormatR32Uint);
        uint32_t es = (!f && stride) ? stride : 4;
        off = first * es;
        width = num * es / 4;
        eb = 4;
    } else {
        off = first * eb;
        width = num;
    }
    if (pf == MTLPixelFormatInvalid) pf = MTLPixelFormatR32Uint;
    if (!width || off + width * eb > t->buf.length) width = (uint32_t)((t->buf.length - off) / eb);
    MTLTextureDescriptor* td = [MTLTextureDescriptor textureBufferDescriptorWithPixelFormat:pf width:width resourceOptions:MTLResourceStorageModeShared usage:MTLTextureUsageShaderRead | (write ? MTLTextureUsageShaderWrite : 0)];
    v->buf_tex = [t->buf newTextureWithDescriptor:td offset:off bytesPerRow:(width * eb + 15) & ~15u];
    v->buf_off = off;
    v->buf_tex_src = t->buf;
    return v->buf_tex;
}
static void gpu_sync(res* r) {
    if (!r || !r->gpu_written) return;
    end_enc();
    st.dirty_targets = 1;
    if (cmd) { [cmd commit]; cmd = nil; }
    id<MTLCommandBuffer> cb = [queue commandBuffer];
    [cb commit];
    [cb waitUntilCompleted];
    r->gpu_written = 0;
    n_readback_sync++;
}
static id<MTLTexture> dummy_buf_tex;
static id<MTLTexture> dummy_buf(void) {
    if (!dummy_buf_tex) dummy_buf_tex = [zero_buf newTextureWithDescriptor:[MTLTextureDescriptor textureBufferDescriptorWithPixelFormat:MTLPixelFormatR32Uint width:4 resourceOptions:MTLResourceStorageModeShared usage:MTLTextureUsageShaderRead] offset:0 bytesPerRow:16];
    return dummy_buf_tex;
}
static void dispatch(MTLSize groups, id<MTLBuffer> ind, NSUInteger ind_off) {
    n_dispatch++;
    res* cs = st.cs;
    if (!cs) return;
    shader_ready(cs);
    if (!cs->fn) return;
    if (!cs->cpso) {
        NSError* err = nil;
        cs->cpso = [dev newComputePipelineStateWithFunction:cs->fn error:&err];
        if (!cs->cpso) { fprintf(stderr, "[y0 d3d] compute pipeline error: %s\n", [[err localizedDescription] UTF8String]); return; }
    }
    end_enc();
    st.dirty_targets = 1;
    begin_cmd();
    id<MTLComputeCommandEncoder> ce = [cmd computeCommandEncoder];
    [ce setComputePipelineState:cs->cpso];
    for (uint32_t m = cs->cb_mask & 0xFFFF; m; m &= m - 1) {
        int i = __builtin_ctz(m);
        res* cr = st.cb[2][i];
        [ce setBuffer:cr && cr->buf ? cr->buf : zero_buf offset:(NSUInteger)st.cb_first[2][i] * 16 atIndex:i];
    }
    for (uint32_t m = cs->srv_mask; m; m &= m - 1) {
        int i = __builtin_ctz(m);
        res* sr = st.srv[2][i];
        id<MTLTexture> t = (cs->srv_buf_mask >> i) & 1 ? (buffer_view(sr, 0) ?: dummy_buf()) : (sr && sr->view_tex ? sr->view_tex : dummy_tex);
        [ce setTexture:t atIndex:i];
    }
    for (uint32_t m = cs->sampler_mask & 0xFFFF; m; m &= m - 1) {
        int i = __builtin_ctz(m);
        res* sr = st.samp[2][i];
        [ce setSamplerState:sr && sr->samp ? sr->samp : dummy_samp atIndex:i];
    }
    for (uint32_t m = cs->uav_mask & 0xFF; m; m &= m - 1) {
        int i = __builtin_ctz(m);
        res* u = st.uav[i];
        id<MTLTexture> t = (cs->uav_buf_mask >> i) & 1 ? buffer_view(u, 1) : (u ? u->view_tex : nil);
        if (!t) { [ce endEncoding]; skip_noenc++; return; }
        if (u->target) { u->target->wgen = cmd_gen; u->target->gpu_written = 1; }
        [ce setTexture:t atIndex:64 + i];
        if ((cs->uav_buf_mask >> i) & 1) [ce setBuffer:u->target->buf offset:u->buf_off atIndex:16 + i];
        if (((cs->counter_mask >> i) & 1) && u->counter) { [ce setTexture:u->counter_tex atIndex:72 + i]; [ce setBuffer:u->counter offset:0 atIndex:24 + i]; }
    }
    MTLSize tg = MTLSizeMake(cs->tg[0] ? cs->tg[0] : 1, cs->tg[1] ? cs->tg[1] : 1, cs->tg[2] ? cs->tg[2] : 1);
    if (ind) [ce dispatchThreadgroupsWithIndirectBuffer:ind indirectBufferOffset:ind_off threadsPerThreadgroup:tg];
    else [ce dispatchThreadgroups:groups threadsPerThreadgroup:tg];
    [ce endEncoding];
}
M(ctx_Dispatch) { dispatch(MTLSizeMake((uint32_t)c->rdx, (uint32_t)c->r8, (uint32_t)c->r9), nil, 0); }
M(ctx_DispatchIndirect) {
    res* a = R((com_obj*)c->rdx);
    if (a && a->buf) dispatch(MTLSizeMake(0, 0, 0), a->buf, (uint32_t)c->r8);
}
static id<MTLComputePipelineState> fill_pso;
static void fill_uav_buffer(res* v, uint32_t value) {
    id<MTLTexture> bt = buffer_view(v, 1);
    if (!bt) return;
    if (!fill_pso) {
        NSError* err = nil;
        id<MTLLibrary> lib = [dev newLibraryWithSource:@"#include <metal_stdlib>\nusing namespace metal;\nkernel void y0_fill(texture_buffer<uint, access::write> b [[texture(0)]], constant uint& v [[buffer(0)]], uint i [[thread_position_in_grid]]) { if (i < b.get_width()) b.write(uint4(v), i); }" options:nil error:&err];
        fill_pso = [dev newComputePipelineStateWithFunction:[lib newFunctionWithName:@"y0_fill"] error:&err];
        if (!fill_pso) return;
    }
    end_enc();
    st.dirty_targets = 1;
    begin_cmd();
    id<MTLComputeCommandEncoder> ce = [cmd computeCommandEncoder];
    [ce setComputePipelineState:fill_pso];
    [ce setTexture:bt atIndex:0];
    [ce setBytes:&value length:4 atIndex:0];
    [ce dispatchThreads:MTLSizeMake(bt.width, 1, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
    [ce endEncoding];
    v->target->wgen = cmd_gen;
    v->target->gpu_written = 1;
}
static void clear_uav(y0_ctx* c, int is_float) {
    res* v = R((com_obj*)c->rdx);
    if (!v || !v->target) return;
    float f[4];
    if (is_float) memcpy(f, (const float*)c->r8, 16);
    else for (int i = 0; i < 4; i++) f[i] = (float)((const uint32_t*)c->r8)[i];
    if (v->target->buf) {
        uint32_t bits;
        if (is_float) memcpy(&bits, f, 4); else bits = ((const uint32_t*)c->r8)[0];
        fill_uav_buffer(v, bits);
    } else if (v->view_tex) {
        clear_texture(v->view_tex, f, 0, 0, 0, 0);
        v->target->wgen = cmd_gen;
    }
}
M(ctx_ClearUnorderedAccessViewFloat) { clear_uav(c, 1); }
M(ctx_ClearUnorderedAccessViewUint) { clear_uav(c, 0); }
static void put(uint64_t slot, res* r) {
    if (!slot) return;
    com_obj* o = r ? r->self : NULL;
    addref(o);
    *(com_obj**)slot = o;
}
static void get_list(uint64_t out, uint32_t first, uint32_t n, res** arr, uint32_t max) {
    if (!out) return;
    for (uint32_t i = 0; i < n; i++) put(out + 8 * i, first + i < max ? arr[first + i] : NULL);
}
M(ctx_PSGetShaderResources) { get_list(c->r9, (uint32_t)c->rdx, (uint32_t)c->r8, st.srv[1], 32); }
M(ctx_VSGetShaderResources) { get_list(c->r9, (uint32_t)c->rdx, (uint32_t)c->r8, st.srv[0], 32); }
M(ctx_VSGetConstantBuffers) { get_list(c->r9, (uint32_t)c->rdx, (uint32_t)c->r8, st.cb[0], 16); }
M(ctx_PSGetConstantBuffers) { get_list(c->r9, (uint32_t)c->rdx, (uint32_t)c->r8, st.cb[1], 16); }
M(ctx_VSGetSamplers) { get_list(c->r9, (uint32_t)c->rdx, (uint32_t)c->r8, st.samp[0], 16); }
M(ctx_PSGetSamplers) { get_list(c->r9, (uint32_t)c->rdx, (uint32_t)c->r8, st.samp[1], 16); }
static void get_shader(y0_ctx* c, res* sh) {
    put(c->rdx, sh);
    if (c->r9) *(uint32_t*)c->r9 = 0;
}
M(ctx_VSGetShader) { get_shader(c, st.vs); }
M(ctx_PSGetShader) { get_shader(c, st.ps); }
M(ctx_IAGetInputLayout) { put(c->rdx, st.layout); }
M(ctx_IAGetVertexBuffers) {
    uint32_t first = (uint32_t)c->rdx, n = (uint32_t)c->r8;
    uint64_t bufs = c->r9;
    uint32_t* strides = (uint32_t*)ARG(c, 4);
    uint32_t* offs = (uint32_t*)ARG(c, 5);
    for (uint32_t i = 0; i < n; i++) {
        int ok = first + i < 16;
        if (bufs) put(bufs + 8 * i, ok ? st.vb[first + i].buf : NULL);
        if (strides) strides[i] = ok ? st.vb[first + i].stride : 0;
        if (offs) offs[i] = ok ? st.vb[first + i].offset : 0;
    }
}
M(ctx_IAGetIndexBuffer) {
    put(c->rdx, st.ib);
    if (c->r8) *(uint32_t*)c->r8 = st.ib ? st.ib_format : 0;
    if (c->r9) *(uint32_t*)c->r9 = st.ib ? st.ib_offset : 0;
}
M(ctx_IAGetPrimitiveTopology) { if (c->rdx) *(uint32_t*)c->rdx = st.topology; }
M(ctx_OMGetRenderTargets) {
    uint32_t n = (uint32_t)c->rdx;
    for (uint32_t i = 0; i < n && c->r8; i++) put(c->r8 + 8 * i, i < 8 ? st.rtv[i] : NULL);
    put(c->r9, st.dsv);
}
M(ctx_OMGetBlendState) {
    put(c->rdx, st.blend);
    if (c->r8) memcpy((void*)c->r8, st.blend_factor, 16);
    if (c->r9) *(uint32_t*)c->r9 = st.sample_mask;
}
M(ctx_OMGetDepthStencilState) {
    put(c->rdx, st.depth);
    if (c->r8) *(uint32_t*)c->r8 = st.stencil_ref;
}
M(ctx_RSGetState) { put(c->rdx, st.raster); }
M(ctx_RSGetViewports) {
    uint32_t* n = (uint32_t*)c->rdx;
    if (!n) return;
    if (c->r8) {
        uint32_t k = *n < 1 ? *n : 1;
        memcpy((void*)c->r8, st.viewport, 24 * k);
        if (*n > 1) memset((uint8_t*)c->r8 + 24, 0, 24 * (*n - 1));
    }
    *n = 1;
}
M(ctx_RSGetScissorRects) {
    uint32_t* n = (uint32_t*)c->rdx;
    if (!n) return;
    if (c->r8) {
        uint32_t k = *n < 1 ? *n : 1;
        memcpy((void*)c->r8, st.scissor, 16 * k);
        if (*n > 1) memset((uint8_t*)c->r8 + 16, 0, 16 * (*n - 1));
    }
    *n = 1;
}
M(ctx_OMSetRenderTargets) {
    uint32_t n = (uint32_t)c->rdx;
    uint64_t* r = (uint64_t*)c->r8;
    for (int i = 0; i < 8; i++) st.rtv[i] = (r && (uint32_t)i < n) ? R((com_obj*)r[i]) : NULL;
    st.dsv = R((com_obj*)c->r9);
    st.dirty_targets = 1;
}
M(ctx_OMSetRenderTargetsAndUnorderedAccessViews) {
    if ((uint32_t)c->rdx != 0xffffffffu) {
        uint32_t n = (uint32_t)c->rdx;
        uint64_t* r = (uint64_t*)c->r8;
        for (int i = 0; i < 8; i++) st.rtv[i] = (r && (uint32_t)i < n) ? R((com_obj*)r[i]) : NULL;
        st.dsv = R((com_obj*)c->r9);
        st.dirty_targets = 1;
    }
    uint32_t start = (uint32_t)ARG(c, 4), nu = (uint32_t)ARG(c, 5);
    uint64_t* u = (uint64_t*)ARG(c, 6);
    const uint32_t* init = (const uint32_t*)ARG(c, 7);
    if (nu != 0xffffffffu)
        for (uint32_t i = 0; i < 8; i++) {
            st.ps_uav[i] = (u && i >= start && i < start + nu) ? R((com_obj*)u[i - start]) : NULL;
            if (init && st.ps_uav[i]) set_counter(st.ps_uav[i], init[i - start]);
        }
}
M(ctx_OMSetBlendState) {
    st.blend = R((com_obj*)c->rdx);
    st.ok &= ~(OK_PSO | OK_ENC);
    const float* f = (const float*)c->r8;
    for (int i = 0; i < 4; i++) st.blend_factor[i] = f ? f[i] : 1.0f;
    st.sample_mask = (uint32_t)c->r9;
}
M(ctx_OMSetDepthStencilState) { st.depth = R((com_obj*)c->rdx); st.stencil_ref = (uint32_t)c->r8; st.ok &= ~(OK_DSS | OK_ENC); }
M(ctx_RSSetState) { st.raster = R((com_obj*)c->rdx); st.ok &= ~OK_ENC; }
M(ctx_RSSetViewports) {
    uint32_t n = (uint32_t)c->rdx;
    if (!n || !c->r8) return;
    if (n > 16) n = 16;
    memcpy(st.viewport, (void*)c->r8, 24);
    memcpy(st.viewports, (void*)c->r8, 24 * n);
    st.nvp = n;
    st.ok &= ~OK_ENC;
}
M(ctx_RSSetScissorRects) { if ((uint32_t)c->rdx && c->r8) { memcpy(st.scissor, (void*)c->r8, 16); st.ok &= ~OK_ENC; } }
M(ctx_GSSetShader) { st.gs = R((com_obj*)c->rdx); }
M(ctx_GSSetConstantBuffers) { set_cbs(3, c); }
M(ctx_GSSetShaderResources) { set_srvs(3, c); }
M(ctx_GSSetSamplers) { set_samps(3, c); }
M(ctx_HSSetShader) { st.hs = R((com_obj*)c->rdx); }
M(ctx_DSSetShader) { st.ds = R((com_obj*)c->rdx); }
M(ctx_DSSetConstantBuffers) { set_cbs(4, c); }
M(ctx_DSSetShaderResources) { set_srvs(4, c); }
M(ctx_DSSetSamplers) { set_samps(4, c); }
M(ctx_HSSetConstantBuffers) { set_cbs(5, c); }
M(ctx_HSSetShaderResources) { set_srvs(5, c); }
M(ctx_HSSetSamplers) { set_samps(5, c); }
M(ctx_ClearState) { memset((void*)&st, 0, sizeof st); st.dirty_targets = 1; }

M(ctx_ClearRenderTargetView) {
    res* v = R((com_obj*)c->rdx);
    if (v && v->view_tex) clear_texture(v->view_tex, (const float*)c->r8, 0, 0, 0, 0);
}
M(ctx_ClearDepthStencilView) {
    res* v = R((com_obj*)c->rdx);
    float d;
    memcpy(&d, &c->xmm[3].f[0], 4);
    if (v && v->view_tex) clear_texture(v->view_tex, NULL, 1, d, (uint8_t)ARG(c, 4), (uint32_t)c->r8);
}
static int mtl_is_depth(MTLPixelFormat f) {
    return f == MTLPixelFormatDepth32Float || f == MTLPixelFormatDepth16Unorm || f == MTLPixelFormatDepth32Float_Stencil8 || f == MTLPixelFormatStencil8;
}
static void readback(res* r, uint32_t sub, uint32_t mip, uint32_t w, uint32_t h, uint32_t dp, uint32_t pitch, uint32_t rows) {
    if (r->rb_valid && r->rb_sub == sub && dp == 1 && r->rb_buf.length >= (NSUInteger)pitch * rows) {
        if (r->rb_cmd == cmd) { end_enc(); [cmd commit]; cmd = nil; n_readback_sync++; }
        [r->rb_cmd waitUntilCompleted];
        memcpy(r->staging, [r->rb_buf contents], (size_t)pitch * rows);
        n_readback++;
        return;
    }
    if (cmd && r->wgen == cmd_gen) { end_enc(); [cmd commit]; cmd = nil; n_readback_sync++; }
    id<MTLBuffer> tmp = [dev newBufferWithLength:(NSUInteger)pitch * rows * dp options:MTLResourceStorageModeShared];
    id<MTLCommandBuffer> cb = [queue commandBuffer];
    id<MTLBlitCommandEncoder> bl = [cb blitCommandEncoder];
    [bl copyFromTexture:r->tex sourceSlice:sub / r->mips sourceLevel:mip sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake(w, h, dp)
               toBuffer:tmp destinationOffset:0 destinationBytesPerRow:pitch destinationBytesPerImage:(NSUInteger)pitch * rows];
    [bl endEncoding];
    [cb commit];
    [cb waitUntilCompleted];
    memcpy(r->staging, [tmp contents], (size_t)pitch * rows * dp);
    n_readback++;
}
static void stage_capture(res* d, uint32_t sub) {
    d->rb_valid = 0;
    if (d->desc[7] != 3 || d->tex.textureType != MTLTextureType2D || d->tex.pixelFormat == MTLPixelFormatDepth32Float_Stencil8) return;
    uint32_t mip = sub % d->mips, w = d->width >> mip, h = d->height >> mip;
    if (!w) w = 1;
    if (!h) h = 1;
    uint32_t bb = block_bytes(d->format);
    uint32_t pitch = bb ? ((w + 3) / 4) * bb : w * pixel_bytes(d->format), rows = bb ? (h + 3) / 4 : h;
    NSUInteger need = (NSUInteger)pitch * rows;
    if (!d->rb_buf || d->rb_buf.length < need) d->rb_buf = [dev newBufferWithLength:need options:MTLResourceStorageModeShared];
    end_enc();
    begin_cmd();
    id<MTLBlitCommandEncoder> bl = [cmd blitCommandEncoder];
    [bl copyFromTexture:d->tex sourceSlice:sub / d->mips sourceLevel:mip sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake(w, h, 1)
               toBuffer:d->rb_buf destinationOffset:0 destinationBytesPerRow:pitch destinationBytesPerImage:need];
    [bl endEncoding];
    end_enc();
    d->rb_cmd = cmd;
    [cmd commit];
    cmd = nil;
    d->rb_sub = sub;
    d->rb_valid = 1;
}
M(ctx_Map) {
    res* r = R((com_obj*)c->rdx);
    uint32_t type = (uint32_t)c->r9;
    uint8_t* m = (uint8_t*)ARG(c, 5);
    if (!r || !m) { RET(c, E_INVALIDARG_); return; }
    memset(m, 0, 16);
    if (r->buf) {
        if (type == 4) rename_buffer(r, 0);
        void* p = [r->buf contents];
        memcpy(m, &p, 8);
        memcpy(m + 8, &r->bytes, 4);
        memcpy(m + 12, &r->bytes, 4);
    } else if (r->tex) {
        uint32_t sub = (uint32_t)c->r8, mip = sub % r->mips;
        uint32_t w = r->width >> mip, h = r->height >> mip;
        if (!w) w = 1;
        if (!h) h = 1;
        uint32_t bb = block_bytes(r->format);
        uint32_t pitch = bb ? ((w + 3) / 4) * bb : w * pixel_bytes(r->format);
        uint32_t rows = bb ? (h + 3) / 4 : h;
        uint32_t dp = 1;
        if (r->tex.textureType == MTLTextureType3D) { dp = (uint32_t)r->tex.depth >> mip; if (!dp) dp = 1; }
        free(r->staging);
        r->staging = calloc(1, (size_t)pitch * rows * dp + 64);
        r->staging_sub = sub;
        r->staging_type = type;
        if ((type == 1 || type == 3) && r->tex.pixelFormat != MTLPixelFormatDepth32Float_Stencil8) readback(r, sub, mip, w, h, dp, pitch, rows);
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
        if (r->staging_type != 1) blit_upload(r, r->staging_sub, r->staging, 0, 0, NULL);
        free(r->staging);
        r->staging = NULL;
    }
}
M(ctx_UpdateSubresource) {
    res* r = R((com_obj*)c->rdx);
    const uint32_t* box = (const uint32_t*)c->r9;
    const uint8_t* data = (const uint8_t*)ARG(c, 4);
    if (!r || !data) return;
    if (r->buf) {
        rename_buffer(r, 1);
        uint32_t off = box ? box[0] : 0, len = box ? box[3] - box[0] : r->bytes;
        memcpy((uint8_t*)[r->buf contents] + off, data, len);
    } else blit_upload(r, (uint32_t)c->r8, data, (uint32_t)ARG(c, 5), (uint32_t)ARG(c, 6), box);
}
static id<MTLTexture> copy_src(res* s, res* d) {
    if (s->tex.pixelFormat == d->tex.pixelFormat) return s->tex;
    if (s->tex.sampleCount != d->tex.sampleCount || (s->tex.pixelFormat >= MTLPixelFormatDepth16Unorm && s->tex.pixelFormat <= MTLPixelFormatX24_Stencil8) || (d->tex.pixelFormat >= MTLPixelFormatDepth16Unorm && d->tex.pixelFormat <= MTLPixelFormatX24_Stencil8)) return nil;
    if (block_bytes(s->format) != block_bytes(d->format) || (!block_bytes(s->format) && pixel_bytes(s->format) != pixel_bytes(d->format))) return nil;
    return [s->tex newTextureViewWithPixelFormat:d->tex.pixelFormat];
}
M(ctx_CopyResource) {
    res* d = R((com_obj*)c->rdx);
    res* s = R((com_obj*)c->r8);
    if (!d || !s) return;
    n_copy++;
    if (d->buf && s->buf) { gpu_sync(s); memcpy([d->buf contents], [s->buf contents], d->bytes < s->bytes ? d->bytes : s->bytes); return; }
    if (!d->tex || !s->tex) { n_copy_skip++; return; }
    id<MTLTexture> st_ = copy_src(s, d);
    int ok = st_ && d->tex.width == s->tex.width && d->tex.height == s->tex.height;
    if (!ok) n_copy_skip++;
    end_enc();
    begin_cmd();
    d->wgen = cmd_gen;
    id<MTLBlitCommandEncoder> bl = [cmd blitCommandEncoder];
    if (ok) [bl copyFromTexture:st_ toTexture:d->tex];
    [bl endEncoding];
    stage_capture(d, 0);
}
M(ctx_CopySubresourceRegion) {
    res* d = R((com_obj*)c->rdx);
    res* s = R((com_obj*)ARG(c, 6));
    n_copy++;
    if (d && s && d->buf && s->buf) {
        gpu_sync(s);
        const uint32_t* bx = (const uint32_t*)ARG(c, 8);
        uint32_t dx = (uint32_t)c->r9, so = bx ? bx[0] : 0, len = bx ? bx[3] - bx[0] : s->bytes;
        if (so > s->bytes || dx > d->bytes) return;
        if (len > s->bytes - so) len = s->bytes - so;
        if (len > d->bytes - dx) len = d->bytes - dx;
        memmove((uint8_t*)[d->buf contents] + dx, (uint8_t*)[s->buf contents] + so, len);
        return;
    }
    id<MTLTexture> st_ = d && s && d->tex && s->tex ? copy_src(s, d) : nil;
    if (!st_) { n_copy_skip++; return; }
    uint32_t dsub = (uint32_t)c->r8, ssub = (uint32_t)ARG(c, 7);
    const uint32_t* box = (const uint32_t*)ARG(c, 8);
    uint32_t smip = ssub % s->mips, sl = ssub / s->mips, dmip = dsub % d->mips, dl = dsub / d->mips;
    uint32_t w = (uint32_t)s->tex.width >> smip, h = (uint32_t)s->tex.height >> smip;
    MTLOrigin so = MTLOriginMake(0, 0, 0);
    MTLSize sz = MTLSizeMake(w ? w : 1, h ? h : 1, 1);
    if (box) { so = MTLOriginMake(box[0], box[1], 0); sz = MTLSizeMake(box[3] - box[0], box[4] - box[1], 1); }
    end_enc();
    begin_cmd();
    d->wgen = cmd_gen;
    id<MTLBlitCommandEncoder> bl = [cmd blitCommandEncoder];
    [bl copyFromTexture:st_ sourceSlice:sl sourceLevel:smip sourceOrigin:so sourceSize:sz toTexture:d->tex destinationSlice:dl
       destinationLevel:dmip destinationOrigin:MTLOriginMake((uint32_t)c->r9, (uint32_t)ARG(c, 4), 0)];
    [bl endEncoding];
    stage_capture(d, dsub);
}
M(ctx_ResolveSubresource) {
    res* d = R((com_obj*)c->rdx);
    res* s = R((com_obj*)c->r9);
    if (!d || !s || !d->tex || !s->tex) return;
    end_enc();
    begin_cmd();
    d->wgen = cmd_gen;
    MTLRenderPassDescriptor* rp = [MTLRenderPassDescriptor renderPassDescriptor];
    rp.colorAttachments[0].texture = s->tex;
    rp.colorAttachments[0].resolveTexture = d->tex;
    rp.colorAttachments[0].loadAction = MTLLoadActionLoad;
    rp.colorAttachments[0].storeAction = MTLStoreActionMultisampleResolve;
    [[cmd renderCommandEncoderWithDescriptor:rp] endEncoding];
}
M(ctx_GenerateMips) {
    res* v = R((com_obj*)c->rdx);
    if (!v || !v->target || !v->target->tex || v->target->tex.mipmapLevelCount < 2) return;
    end_enc();
    begin_cmd();
    id<MTLBlitCommandEncoder> bl = [cmd blitCommandEncoder];
    [bl generateMipmapsForTexture:v->target->tex];
    [bl endEncoding];
}
M(ctx_GetDevice) { child_GetDevice(c); }
static int is_occ(res* q) { return q && (q->desc[0] == 1 || q->desc[0] == 5); }
M(ctx_Begin) {
    res* q = R((com_obj*)c->rdx);
    if (!is_occ(q)) return;
    if (occ_active && enc) [enc setVisibilityResultMode:MTLVisibilityResultModeDisabled offset:0];
    q->occ_n = 0;
    q->occ_end_gen = 0;
    occ_active = q;
    occ_attach();
}
M(ctx_End) {
    res* q = R((com_obj*)c->rdx);
    if (!is_occ(q)) return;
    if (occ_active == q) {
        if (enc) [enc setVisibilityResultMode:MTLVisibilityResultModeDisabled offset:0];
        occ_active = NULL;
    }
    begin_cmd();
    q->occ_end_gen = cmd_gen;
    if (!cs_on) q->occ_front_ends++;
    q->occ_ends++;
}
static void ictx_flush(y0_ctx* c);
static void ctx_Flush(y0_ctx* c);
M(ctx_GetData) {
    res* q = R((com_obj*)c->rdx);
    if (is_occ(q)) {
        uint64_t eg = q->occ_end_gen;
        if (q->occ_ends != q->occ_front_ends || !eg || done_gen < eg) {
            if (!((uint32_t)ARG(c, 4) & 1)) { if (cs_on) ictx_flush(c); else ctx_Flush(c); }
            RET(c, 1);
            return;
        }
        uint64_t sum = 0;
        const uint64_t* vb = [occ_buffer() contents];
        for (int i = 0; i < q->occ_n; i++) sum += vb[q->occ_slots[i]];
        uint32_t n = (uint32_t)c->r9;
        if (c->r8 && n) {
            if (q->desc[0] == 1) { uint64_t v = sum; memcpy((void*)c->r8, &v, n < 8 ? n : 8); }
            else { uint32_t v = sum != 0; memcpy((void*)c->r8, &v, n < 4 ? n : 4); }
        }
        RET(c, HR_OK);
        return;
    }
    uint32_t sz = q ? query_size(q->desc[0]) : 0, n = (uint32_t)c->r9;
    if (c->r8 && n && sz) {
        uint8_t tmp[88] = { 0 };
        switch (q->desc[0]) {
        case 0: *(uint32_t*)tmp = 1; break;
        case 2: {
            static mach_timebase_info_data_t tb;
            if (!tb.denom) mach_timebase_info(&tb);
            *(uint64_t*)tmp = mach_absolute_time() * tb.numer / tb.denom;
            break;
        }
        case 3: *(uint64_t*)tmp = 1000000000ull; break;
        }
        memcpy((void*)c->r8, tmp, n < sz ? n : sz);
    }
    RET(c, HR_OK);
}
M(ctx_GetType) { RET(c, 0); }
M(ctx_GetContextFlags) { RET(c, 0); }
M(ctx_Flush) { end_enc(); if (cmd) { [cmd commit]; cmd = nil; } st.dirty_targets = 1; }

static void ctx_ExecuteCommandList(y0_ctx* c);
static const com_method ctx_methods[] = {
    { "ExecuteCommandList", ctx_ExecuteCommandList },
    { "ClearRenderTargetView", ctx_ClearRenderTargetView }, { "ClearDepthStencilView", ctx_ClearDepthStencilView },
    { "Map", ctx_Map }, { "Unmap", ctx_Unmap }, { "UpdateSubresource", ctx_UpdateSubresource }, { "GetDevice", ctx_GetDevice },
    { "GetData", ctx_GetData }, { "GetType", ctx_GetType }, { "GetContextFlags", ctx_GetContextFlags },
    { "Draw", ctx_Draw }, { "DrawIndexed", ctx_DrawIndexed }, { "DrawInstanced", ctx_DrawInstanced },
    { "DrawIndexedInstanced", ctx_DrawIndexedInstanced }, { "Begin", ctx_Begin }, { "End", ctx_End }, { "Flush", ctx_Flush },
    { "ClearState", ctx_ClearState }, { "IASetInputLayout", ctx_IASetInputLayout }, { "IASetVertexBuffers", ctx_IASetVertexBuffers },
    { "IASetIndexBuffer", ctx_IASetIndexBuffer }, { "IASetPrimitiveTopology", ctx_IASetPrimitiveTopology },
    { "VSSetShader", ctx_VSSetShader }, { "PSSetShader", ctx_PSSetShader }, { "GSSetShader", ctx_GSSetShader },
    { "HSSetShader", ctx_HSSetShader }, { "DSSetShader", ctx_DSSetShader }, { "CSSetShader", ctx_CSSetShader },
    { "HSSetConstantBuffers", ctx_HSSetConstantBuffers }, { "HSSetShaderResources", ctx_HSSetShaderResources }, { "HSSetSamplers", ctx_HSSetSamplers },
    { "DSSetConstantBuffers", ctx_DSSetConstantBuffers }, { "DSSetShaderResources", ctx_DSSetShaderResources }, { "DSSetSamplers", ctx_DSSetSamplers },
    { "VSSetConstantBuffers", ctx_VSSetConstantBuffers }, { "PSSetConstantBuffers", ctx_PSSetConstantBuffers },
    { "GSSetConstantBuffers", ctx_GSSetConstantBuffers }, { "CSSetConstantBuffers", ctx_CSSetConstantBuffers },
    { "VSSetShaderResources", ctx_VSSetShaderResources }, { "PSSetShaderResources", ctx_PSSetShaderResources },
    { "GSSetShaderResources", ctx_GSSetShaderResources }, { "CSSetShaderResources", ctx_CSSetShaderResources }, { "VSSetSamplers", ctx_VSSetSamplers },
    { "PSSetSamplers", ctx_PSSetSamplers }, { "GSSetSamplers", ctx_GSSetSamplers }, { "CSSetSamplers", ctx_CSSetSamplers },
    { "CSSetUnorderedAccessViews", ctx_CSSetUnorderedAccessViews }, { "OMSetRenderTargets", ctx_OMSetRenderTargets },
    { "OMSetRenderTargetsAndUnorderedAccessViews", ctx_OMSetRenderTargetsAndUnorderedAccessViews }, { "OMSetBlendState", ctx_OMSetBlendState },
    { "OMSetDepthStencilState", ctx_OMSetDepthStencilState }, { "RSSetState", ctx_RSSetState },
    { "RSSetViewports", ctx_RSSetViewports }, { "RSSetScissorRects", ctx_RSSetScissorRects }, { "SetPredication", ctx_Ignore },
    { "Dispatch", ctx_Dispatch }, { "CopyResource", ctx_CopyResource }, { "CopySubresourceRegion", ctx_CopySubresourceRegion },
    { "ResolveSubresource", ctx_ResolveSubresource }, { "GenerateMips", ctx_GenerateMips },
    { "PSGetShaderResources", ctx_PSGetShaderResources }, { "VSGetShaderResources", ctx_VSGetShaderResources },
    { "VSGetConstantBuffers", ctx_VSGetConstantBuffers }, { "PSGetConstantBuffers", ctx_PSGetConstantBuffers },
    { "VSGetSamplers", ctx_VSGetSamplers }, { "PSGetSamplers", ctx_PSGetSamplers },
    { "VSGetShader", ctx_VSGetShader }, { "PSGetShader", ctx_PSGetShader }, { "IAGetInputLayout", ctx_IAGetInputLayout },
    { "IAGetVertexBuffers", ctx_IAGetVertexBuffers }, { "IAGetIndexBuffer", ctx_IAGetIndexBuffer },
    { "IAGetPrimitiveTopology", ctx_IAGetPrimitiveTopology }, { "OMGetRenderTargets", ctx_OMGetRenderTargets },
    { "OMGetBlendState", ctx_OMGetBlendState }, { "OMGetDepthStencilState", ctx_OMGetDepthStencilState },
    { "RSGetState", ctx_RSGetState }, { "RSGetViewports", ctx_RSGetViewports }, { "RSGetScissorRects", ctx_RSGetScissorRects },
    { "ClearUnorderedAccessViewUint", ctx_ClearUnorderedAccessViewUint }, { "ClearUnorderedAccessViewFloat", ctx_ClearUnorderedAccessViewFloat },
    { "DrawInstancedIndirect", ctx_DrawInstancedIndirect }, { "DrawIndexedInstancedIndirect", ctx_DrawIndexedInstancedIndirect }, { "DispatchIndirect", ctx_DispatchIndirect }, { "CopyStructureCount", ctx_CopyStructureCount }, { NULL, NULL } };
static const com_class cls_ctx = { "Context", "ID3D11DeviceContext", ctx_methods, NULL, NULL, 1 };

typedef struct dcmd {
    struct dcmd* next;
    y0_hostfn fn;
    uint64_t a[12];
    int hasx;
    y0_xmm x[4];
} dcmd;
typedef struct dchunk { struct dchunk* next; size_t used, cap; } dchunk;
typedef struct { dcmd* head; dcmd* tail; dchunk* chunks; } dlist;
#define DCHUNK 65536
typedef struct { com_obj* res; uint8_t* data; uint32_t size, pitch, depth; } dmap;
typedef struct { dlist cur; dmap maps[64]; int nmaps; } dctx;

static y0_hostfn ctx_fn(const char* meth) {
    for (const com_method* m = ctx_methods; m->name; m++) if (!strcmp(m->name, meth)) return m->fn;
    return NULL;
}
static void dlist_push(dlist* l, dcmd* d) { if (l->tail) l->tail->next = d; else l->head = d; l->tail = d; }
static void dlist_free(dlist* l) {
    for (dchunk* k = l->chunks; k;) { dchunk* n = k->next; free(k); k = n; }
    l->head = l->tail = NULL;
    l->chunks = NULL;
}
static void* dalloc(dlist* l, size_t n) {
    n = (n + 15) & ~(size_t)15;
    dchunk* k = l->chunks;
    if (!k || k->cap - k->used < n) {
        size_t cap = n > DCHUNK / 4 ? n : DCHUNK;
        dchunk* nk = malloc(sizeof *nk + cap);
        nk->used = 0;
        nk->cap = cap;
        if (k && n > DCHUNK / 4) { nk->next = k->next; k->next = nk; }
        else { nk->next = k; l->chunks = nk; }
        k = nk;
    }
    void* p = (uint8_t*)(k + 1) + k->used;
    k->used += n;
    return p;
}
static dcmd* dcmd_new(dlist* l, y0_hostfn fn, int hasx) {
    dcmd* d = dalloc(l, hasx ? sizeof *d : offsetof(dcmd, x));
    d->next = NULL;
    d->fn = fn;
    d->hasx = hasx;
    return d;
}
static void dcmd_own(dlist* l, dcmd* d, int arg, size_t size) {
    if (!d->a[arg] || !size) return;
    void* p = dalloc(l, size);
    memcpy(p, (void*)d->a[arg], size);
    d->a[arg] = (uint64_t)p;
}
static uint32_t cnt(uint64_t v) { uint32_t n = (uint32_t)v; return n > 128 ? 0 : n; }

static void mapped_layout(res* r, uint32_t sub, uint32_t* pitch, uint32_t* rows) {
    if (r->buf) { *pitch = r->bytes; *rows = 1; return; }
    uint32_t mip = sub % (r->mips ? r->mips : 1), w = r->width >> mip, h = r->height >> mip;
    if (!w) w = 1;
    if (!h) h = 1;
    uint32_t bb = block_bytes(r->format);
    *pitch = bb ? ((w + 3) / 4) * bb : w * pixel_bytes(r->format);
    *rows = bb ? (h + 3) / 4 : h;
}

static void replay_upload(y0_ctx* c) {
    res* r = R((com_obj*)c->rdx);
    const uint8_t* data = (const uint8_t*)c->r9;
    if (!r || !data) return;
    if (r->buf) { rename_buffer(r, 0); memcpy([r->buf contents], data, r->bytes); }
    else blit_upload(r, (uint32_t)c->r8, data, 0, 0, NULL);
}

typedef struct { int sp, own, get; y0_hostfn fn; } dmeta;
enum { SP_NONE, SP_GETTYPE, SP_FLAGS, SP_DEVICE, SP_MAP, SP_UNMAP, SP_FINISH, SP_CLEARSTATE };
static const void* dmeta_compute(const void* key, const void* name) {
    const char* meth = name;
    dmeta* m = calloc(1, sizeof *m);
    const char* sp[] = { "", "GetType", "GetContextFlags", "GetDevice", "Map", "Unmap", "FinishCommandList", "ClearState" };
    for (int i = 1; i < 8; i++) if (!strcmp(meth, sp[i])) m->sp = i;
    m->fn = ctx_fn(meth);
    m->get = strstr(meth, "Get") != NULL;
    const char* stage = meth;
    int set = strlen(meth) > 5 && meth[2] == 'S' && meth[3] == 'e' && meth[4] == 't';
    if (set && (strstr(stage + 5, "ConstantBuffers") || strstr(stage + 5, "ShaderResources") || strstr(stage + 5, "Samplers"))) m->own = 1;
    else if (set && !strcmp(stage + 5, "Shader")) m->own = 2;
    else if (!strcmp(meth, "IASetVertexBuffers")) m->own = 3;
    else if (!strcmp(meth, "CSSetUnorderedAccessViews")) m->own = 4;
    else if (!strcmp(meth, "OMSetRenderTargets")) m->own = 5;
    else if (!strcmp(meth, "OMSetRenderTargetsAndUnorderedAccessViews")) m->own = 6;
    else if (!strcmp(meth, "OMSetBlendState") || !strcmp(meth, "ClearRenderTargetView") || !strncmp(meth, "ClearUnorderedAccessView", 24)) m->own = 7;
    else if (!strcmp(meth, "RSSetViewports")) m->own = 8;
    else if (!strcmp(meth, "RSSetScissorRects")) m->own = 9;
    else if (!strcmp(meth, "CopySubresourceRegion")) m->own = 10;
    else if (!strcmp(meth, "UpdateSubresource")) m->own = 11;
    return m;
}
static void dctx_fallback(y0_ctx* c, const char* meth, int kind) {
    dctx* dc = com_this(c)->host;
    const dmeta* dm = com_memo(dmeta_compute, meth, dmeta_compute);
    if (dm->sp == SP_GETTYPE) { RET(c, 1); return; }
    if (dm->sp == SP_FLAGS) { RET(c, 0); return; }
    if (dm->sp == SP_DEVICE) { child_GetDevice(c); return; }
    if (dm->sp == SP_MAP) {
        com_obj* o = (com_obj*)c->rdx;
        res* r = R(o);
        uint8_t* m = (uint8_t*)ARG(c, 5);
        uint32_t sub = (uint32_t)c->r8, type = (uint32_t)c->r9;
        if (!r || !m) { RET(c, E_INVALIDARG_); return; }
        dmap* e = NULL;
        for (int i = 0; i < dc->nmaps; i++) if (dc->maps[i].res == o) e = &dc->maps[i];
        if (!e) {
            if (dc->nmaps == 64) { free(dc->maps[0].data); memmove(dc->maps, dc->maps + 1, 63 * sizeof(dmap)); dc->nmaps--; }
            e = &dc->maps[dc->nmaps++];
            memset(e, 0, sizeof *e);
            e->res = o;
        }
        uint32_t pitch, rows;
        mapped_layout(r, sub, &pitch, &rows);
        uint32_t size = pitch * rows;
        if (!e->data || e->size != size || type == 4) {
            if (!e->data || e->size != size) { free(e->data); e->data = calloc(1, (size_t)size + 64); }
            e->size = size;
        }
        e->pitch = pitch;
        e->depth = size;
        memset(m, 0, 16);
        memcpy(m, &e->data, 8);
        memcpy(m + 8, &pitch, 4);
        memcpy(m + 12, &size, 4);
        RET(c, HR_OK);
        return;
    }
    if (dm->sp == SP_UNMAP) {
        com_obj* o = (com_obj*)c->rdx;
        for (int i = 0; i < dc->nmaps; i++) {
            dmap* e = &dc->maps[i];
            if (e->res != o) continue;
            dcmd* d = dcmd_new(&dc->cur, replay_upload, 0);
            memset(d->a, 0, sizeof d->a);
            d->a[1] = (uint64_t)o;
            d->a[2] = c->r8;
            d->a[3] = (uint64_t)e->data;
            dcmd_own(&dc->cur, d, 3, e->size);
            dlist_push(&dc->cur, d);
        }
        return;
    }
    if (dm->sp == SP_FINISH) {
        dlist* l = calloc(1, sizeof *l);
        *l = dc->cur;
        memset(&dc->cur, 0, sizeof dc->cur);
        static int warned;
        if ((uint32_t)c->rdx && !warned++) fprintf(stderr, "[y0 d3d] FinishCommandList with RestoreDeferredContextState=TRUE\n");
        extern const com_class cls_cmdlist;
        com_out(c->r8, com_new(&cls_cmdlist, l));
        RET(c, HR_OK);
        return;
    }
    if (dm->sp == SP_CLEARSTATE) {
        dcmd* d = dcmd_new(&dc->cur, ctx_ClearState, 0);
        memset(d->a, 0, sizeof d->a);
        dlist_push(&dc->cur, d);
        return;
    }
    y0_hostfn fn = dm->fn;
    if (!fn) {
        static int warned[512];
        unsigned h = 0;
        for (const char* p = meth; *p; p++) h = h * 31 + (unsigned char)*p;
        if (!warned[h % 512]++) fprintf(stderr, "[y0 d3d] deferred context: no immediate %s to record\n", meth);
        RET(c, kind == COM_HR ? E_NOTIMPL_ : 0);
        return;
    }
    dcmd* d = dcmd_new(&dc->cur, fn, fn == ctx_ClearDepthStencilView);
    for (int i = 0; i < 12; i++) d->a[i] = ARG(c, i);
    if (d->hasx) memcpy(d->x, c->xmm, sizeof d->x);
    if (dm->own == 1) dcmd_own(&dc->cur, d, 3, 8ull * cnt(d->a[2]));
    else if (dm->own == 2) dcmd_own(&dc->cur, d, 2, 8ull * cnt(d->a[3]));
    else if (dm->own == 3) { dcmd_own(&dc->cur, d, 3, 8ull * cnt(d->a[2])); dcmd_own(&dc->cur, d, 4, 4ull * cnt(d->a[2])); dcmd_own(&dc->cur, d, 5, 4ull * cnt(d->a[2])); }
    else if (dm->own == 4) { dcmd_own(&dc->cur, d, 3, 8ull * cnt(d->a[2])); dcmd_own(&dc->cur, d, 4, 4ull * cnt(d->a[2])); }
    else if (dm->own == 5) dcmd_own(&dc->cur, d, 2, 8ull * cnt(d->a[1]));
    else if (dm->own == 6) { dcmd_own(&dc->cur, d, 2, 8ull * cnt(d->a[1])); dcmd_own(&dc->cur, d, 6, 8ull * cnt(d->a[5])); dcmd_own(&dc->cur, d, 7, 4ull * cnt(d->a[5])); }
    else if (dm->own == 7) dcmd_own(&dc->cur, d, 2, 16);
    else if (dm->own == 8) dcmd_own(&dc->cur, d, 2, 24ull * cnt(d->a[1]));
    else if (dm->own == 9) dcmd_own(&dc->cur, d, 2, 16ull * cnt(d->a[1]));
    else if (dm->own == 10) dcmd_own(&dc->cur, d, 8, 24);
    else if (dm->own == 11) {
        res* r = R((com_obj*)d->a[1]);
        const uint32_t* box = (const uint32_t*)d->a[3];
        size_t size = 0;
        if (r && r->buf) size = box ? box[3] - box[0] : r->bytes;
        else if (r) {
            uint32_t pitch, rows;
            mapped_layout(r, (uint32_t)d->a[2], &pitch, &rows);
            uint32_t bb = block_bytes(r->format);
            if (box) rows = bb ? (box[4] - box[1] + 3) / 4 : box[4] - box[1];
            uint32_t slices = box ? box[5] - box[2] : 1;
            uint32_t rp = (uint32_t)d->a[5] ? (uint32_t)d->a[5] : pitch;
            size = slices > 1 && (uint32_t)d->a[6] ? (size_t)(uint32_t)d->a[6] * slices : (size_t)rp * rows;
        }
        dcmd_own(&dc->cur, d, 3, 24);
        dcmd_own(&dc->cur, d, 4, size);
    }
    dlist_push(&dc->cur, d);
    RET(c, kind == COM_HR ? HR_OK : 0);
}
static const com_class cls_dctx = { "DeferredContext", "ID3D11DeviceContext", NULL, NULL, dctx_fallback, 1 };

static void cmdlist_destroy_now(void* host) { dlist_free(host); free(host); }
static void cmdlist_destroy(void* host) { if (cs_on) grave_push(cmdlist_destroy_now, host); else cmdlist_destroy_now(host); }
M(cl_GetContextFlags) { RET(c, 0); }
M(cl_GetDevice) { child_GetDevice(c); }
static const com_method cl_methods[] = { { "GetContextFlags", cl_GetContextFlags }, { "GetDevice", cl_GetDevice }, { NULL, NULL } };
const com_class cls_cmdlist = { "CommandList", "ID3D11CommandList", cl_methods, cmdlist_destroy };

typedef struct csb { dlist l; struct csb* next; int present; uint64_t seq; } csb;
static uint64_t cs_submitted_seq, cs_completed_seq;
static csb *cs_head, *cs_tail;
static pthread_mutex_t cs_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cs_cv = PTHREAD_COND_INITIALIZER, cs_done = PTHREAD_COND_INITIALIZER;
static int cs_busy, cs_presents;
static unsigned long long n_cs_sync;
static dctx front_dc;
static void grave_exec(y0_ctx* c) { ((void (*)(void*))c->rdx)((void*)c->r8); }
static void cs_submit(int present) {
    pthread_mutex_lock(&grave_lock);
    for (int i = 0; i < ngraves; i++) {
        dcmd* d = dcmd_new(&front_dc.cur, grave_exec, 0);
        memset(d->a, 0, sizeof d->a);
        d->a[1] = (uint64_t)graves[i].fn;
        d->a[2] = (uint64_t)graves[i].host;
        dlist_push(&front_dc.cur, d);
    }
    ngraves = 0;
    pthread_mutex_unlock(&grave_lock);
    if (!front_dc.cur.head) return;
    csb* b = calloc(1, sizeof *b);
    b->l = front_dc.cur;
    b->present = present;
    memset(&front_dc.cur, 0, sizeof front_dc.cur);
    pthread_mutex_lock(&cs_lock);
    b->seq = ++cs_submitted_seq;
    if (cs_tail) cs_tail->next = b; else cs_head = b;
    cs_tail = b;
    if (present) cs_presents++;
    pthread_cond_signal(&cs_cv);
    pthread_mutex_unlock(&cs_lock);
}
static const char* sync_why[64];
static unsigned sync_cnt[64];
static void cs_sync_why(const char* why) {
    for (int i = 0; i < 64; i++) { if (sync_why[i] == why) { sync_cnt[i]++; break; } if (!sync_why[i]) { sync_why[i] = why; sync_cnt[i] = 1; break; } }
}
static void cs_sync(void) {
    cs_submit(0);
    n_cs_sync++;
    pthread_mutex_lock(&cs_lock);
    while (cs_head || cs_busy) pthread_cond_wait(&cs_done, &cs_lock);
    pthread_mutex_unlock(&cs_lock);
}
static void* cs_main(void* arg) {
    static y0_ctx r;
    uint64_t stk[16] = { 0 };
    for (;;) {
        pthread_mutex_lock(&cs_lock);
        while (!cs_head) pthread_cond_wait(&cs_cv, &cs_lock);
        csb* b = cs_head;
        cs_head = b->next;
        if (!cs_head) cs_tail = NULL;
        cs_busy = 1;
        pthread_mutex_unlock(&cs_lock);
        @autoreleasepool {
            for (dcmd* d = b->l.head; d; d = d->next) {
                r.rcx = d->a[0];
                r.rdx = d->a[1];
                r.r8 = d->a[2];
                r.r9 = d->a[3];
                for (int i = 4; i < 12; i++) stk[1 + i] = d->a[i];
                r.rsp = (uint64_t)stk;
                if (d->hasx) memcpy(r.xmm, d->x, sizeof d->x);
                d->fn(&r);
            }
        }
        dlist_free(&b->l);
        pthread_mutex_lock(&cs_lock);
        cs_busy = 0;
        cs_completed_seq = b->seq;
        if (b->present) cs_presents--;
        pthread_cond_broadcast(&cs_done);
        pthread_mutex_unlock(&cs_lock);
        free(b);
    }
    return NULL;
}
static void cs_setbuf(y0_ctx* c) {
    res* r = R((com_obj*)c->rdx);
    id<MTLBuffer> nb = (__bridge_transfer id<MTLBuffer>)(void*)c->r8;
    if (!r) return;
    uint32_t len = r->bytes ? r->bytes : 16;
    pthread_mutex_lock(&pool_lock);
    if (r->buf) pool_put(pool_for(len), r->buf);
    pthread_mutex_unlock(&pool_lock);
    r->buf = nb;
    unsync_res(r);
}
static void ctx_Map(y0_ctx* c);
static void ctx_Unmap(y0_ctx* c);
static void ctx_ExecuteCommandList(y0_ctx* c);
static void ictx_fallback(y0_ctx* c, const char* meth, int kind) {
    const dmeta* dm = com_memo(dmeta_compute, meth, dmeta_compute);
    if (dm->sp == SP_GETTYPE || dm->sp == SP_FLAGS) { RET(c, 0); return; }
    if (dm->sp == SP_DEVICE) { child_GetDevice(c); return; }
    if (dm->sp == SP_MAP) {
        com_obj* o = (com_obj*)c->rdx;
        res* r = R(o);
        uint32_t type = (uint32_t)c->r9;
        uint8_t* m = (uint8_t*)ARG(c, 5);
        if (r && m && r->buf && type == 4) {
            uint32_t len = r->bytes ? r->bytes : 16;
            pthread_mutex_lock(&pool_lock);
            id<MTLBuffer> nb = pool_get(pool_for(len), len);
            pthread_mutex_unlock(&pool_lock);
            dcmd* d = dcmd_new(&front_dc.cur, cs_setbuf, 0);
            memset(d->a, 0, sizeof d->a);
            d->a[1] = (uint64_t)o;
            r->fbuf = (__bridge void*)nb;
            d->a[2] = (uint64_t)(__bridge_retained void*)nb;
            dlist_push(&front_dc.cur, d);
            r->fbuf_ok = 1;
            r->fmap_mode = 1;
            void* p = [nb contents];
            memset(m, 0, 16);
            memcpy(m, &p, 8);
            memcpy(m + 8, &r->bytes, 4);
            memcpy(m + 12, &r->bytes, 4);
            RET(c, HR_OK);
            return;
        }
        if (r && m && r->buf && type == 5 && r->fbuf_ok) {
            void* p = [(__bridge id<MTLBuffer>)r->fbuf contents];
            r->fmap_mode = 1;
            memset(m, 0, 16);
            memcpy(m, &p, 8);
            memcpy(m + 8, &r->bytes, 4);
            memcpy(m + 12, &r->bytes, 4);
            RET(c, HR_OK);
            return;
        }
        if (r && m && r->tex && type == 4) { r->fmap_mode = 2; c->rcx = (uint64_t)the_ctx; dctx_fallback(c, meth, kind); return; }
        if (r && m && r->tex && type == 1 && r->front_wseq) {
            if (r->front_wseq > cs_submitted_seq) cs_submit(0);
            pthread_mutex_lock(&cs_lock);
            while (cs_completed_seq < r->front_wseq) pthread_cond_wait(&cs_done, &cs_lock);
            pthread_mutex_unlock(&cs_lock);
            if (r->rb_valid && r->rb_sub == (uint32_t)c->r8 && r->tex.textureType == MTLTextureType2D) {
                r->fmap_mode = 4;
                ctx_Map(c);
                return;
            }
        }
        cs_sync_why(r && r->buf ? (type == 5 ? "map buf nooverwrite" : type == 2 ? "map buf write" : "map buf read") : "map tex");
        cs_sync();
        if (r) r->fmap_mode = 3;
        ctx_Map(c);
        if (r && r->buf) { r->fbuf = (__bridge void*)r->buf; r->fbuf_ok = 1; }
        return;
    }
    if (dm->sp == SP_UNMAP) {
        res* r = R((com_obj*)c->rdx);
        int mode = r ? r->fmap_mode : 3;
        if (r) r->fmap_mode = 0;
        if (mode == 1) return;
        if (mode == 2) { dctx_fallback(c, meth, kind); return; }
        if (mode == 4) { ctx_Unmap(c); return; }
        cs_sync();
        ctx_Unmap(c);
        return;
    }
    if (dm->fn == ctx_GetData) { dm->fn(c); return; }
    if (dm->fn == ctx_End) { res* q = R((com_obj*)c->rdx); if (q) q->occ_front_ends++; }
    if (dm->get) {
        cs_sync_why(meth);
        cs_sync();
        if (dm->fn) dm->fn(c);
        else RET(c, kind == COM_HR ? E_NOTIMPL_ : 0);
        return;
    }
    dctx_fallback(c, meth, kind);
    if (dm->fn == ctx_CopyResource || dm->fn == ctx_CopySubresourceRegion) {
        res* d = R((com_obj*)c->rdx);
        if (d && d->tex) d->front_wseq = cs_submitted_seq + 1;
    }
    if (dm->fn == ctx_ExecuteCommandList || dm->fn == ctx_Flush) cs_submit(0);
}
static const com_class cls_ictx = { "Context", "ID3D11DeviceContext", NULL, NULL, ictx_fallback, 1 };
static void ictx_flush(y0_ctx* c) {
    uint64_t save = c->rax;
    dctx_fallback(c, "Flush", 0);
    cs_submit(0);
    c->rax = save;
}

M(ctx_ExecuteCommandList) {
    dlist* l = c->rdx ? ((com_obj*)c->rdx)->host : NULL;
    int restore = (int)(uint32_t)c->r8;
    __typeof__(st) saved;
    if (restore) saved = st;
    ctx_ClearState(c);
    uint64_t stk[16] = { 0 };
    n_exec++;
    static __thread y0_ctx r;
    r.gs_base = c->gs_base;
    for (dcmd* d = l ? l->head : NULL; d; d = d->next) {
        n_replayed++;
        r.rcx = c->rcx;
        r.rdx = d->a[1];
        r.r8 = d->a[2];
        r.r9 = d->a[3];
        for (int i = 4; i < 12; i++) stk[1 + i] = d->a[i];
        r.rsp = (uint64_t)stk;
        if (d->hasx) memcpy(r.xmm, d->x, sizeof d->x);
        d->fn(&r);
    }
    if (restore) { st = saved; st.dirty_targets = 1; st_resync(); }
    else ctx_ClearState(c);
}
M(dev_CreateDeferredContext) {
    dctx* d = calloc(1, sizeof *d);
    com_out(c->r8, com_new(&cls_dctx, d));
    RET(c, HR_OK);
}

void y0_window_fullscreen(uint64_t hwnd, int on);
y0_hostfn y0_host_impl(const char* dll, const char* name);
typedef struct swapc {
    CAMetalLayer* layer;
    com_obj* back;
    uint32_t w, h, format;
    uint64_t hwnd;
    uint32_t desc1[12];
    int fs;
    uint64_t waitable;
} swapc;

static com_obj* make_backbuffer(swapc* s) {
    uint32_t d[11] = { s->w, s->h, 1, 1, s->format, 1, 0, 0, 0x28, 0, 0 };
    return make_tex2d(d, NULL);
}

M(swap_GetBuffer) {
    swapc* s = com_this(c)->host;
    addref(s->back);
    com_out(ARG(c, 3), s->back);
    RET(c, HR_OK);
}
void y0_shot(id<MTLTexture> t, id<MTLCommandBuffer> cb) {
    static const char* path;
    static int init;
    static double last;
    static double t0;
    static int frames;
    double now = CACurrentMediaTime();
    if (!init) { init = 1; path = getenv("Y0_SHOT"); t0 = now; }
    frames++;
    if (now - t0 >= 5) {
        fprintf(stderr, "[y0 present] %.1f fps\n", frames / (now - t0));
        frames = 0;
        t0 = now;
    }
    if (!path || !t || !cb || t.textureType != MTLTextureType2D || t.sampleCount != 1) return;
    if (now - last < 2) return;
    MTLPixelFormat pf = t.pixelFormat;
    int bpp = pf == MTLPixelFormatRGBA16Float ? 8 : 4;
    if (bpp == 4 && pf != MTLPixelFormatBGRA8Unorm && pf != MTLPixelFormatBGRA8Unorm_sRGB && pf != MTLPixelFormatRGBA8Unorm &&
        pf != MTLPixelFormatRGBA8Unorm_sRGB && pf != MTLPixelFormatRGB10A2Unorm) return;
    last = now;
    NSUInteger w = t.width, h = t.height;
    id<MTLBuffer> buf = [t.device newBufferWithLength:w * h * bpp options:MTLResourceStorageModeShared];
    id<MTLBlitCommandEncoder> bl = [cb blitCommandEncoder];
    [bl copyFromTexture:t sourceSlice:0 sourceLevel:0 sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake(w, h, 1) toBuffer:buf destinationOffset:0 destinationBytesPerRow:w * bpp destinationBytesPerImage:w * h * bpp];
    [bl endEncoding];
    [cb addCompletedHandler:^(id<MTLCommandBuffer> b) {
        uint8_t* px = malloc(w * h * 4);
        const uint8_t* src = [buf contents];
        for (NSUInteger i = 0; i < w * h; i++) {
            uint8_t* o = px + i * 4;
            if (pf == MTLPixelFormatRGBA16Float) {
                const __fp16* f = (const __fp16*)(src + i * 8);
                for (int k = 0; k < 3; k++) { float v = f[k]; o[k] = v <= 0 ? 0 : v >= 1 ? 255 : (uint8_t)(v * 255 + 0.5f); }
            } else if (pf == MTLPixelFormatRGB10A2Unorm) {
                uint32_t v; memcpy(&v, src + i * 4, 4);
                o[0] = (v >> 2) & 255; o[1] = (v >> 12) & 255; o[2] = (v >> 22) & 255;
            } else if (pf == MTLPixelFormatBGRA8Unorm || pf == MTLPixelFormatBGRA8Unorm_sRGB) {
                o[0] = src[i * 4 + 2]; o[1] = src[i * 4 + 1]; o[2] = src[i * 4];
            } else memcpy(o, src + i * 4, 3);
            o[3] = 255;
        }
        CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGContextRef ctx = CGBitmapContextCreate(px, w, h, 8, w * 4, cs, kCGImageAlphaNoneSkipLast);
        CGImageRef img = CGBitmapContextCreateImage(ctx);
        NSString* tmp = [NSString stringWithFormat:@"%s.tmp.png", path];
        CGImageDestinationRef dst = CGImageDestinationCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:tmp], CFSTR("public.png"), 1, NULL);
        if (dst) {
            CGImageDestinationAddImage(dst, img, NULL);
            if (CGImageDestinationFinalize(dst)) rename(tmp.UTF8String, path);
            CFRelease(dst);
        }
        CGImageRelease(img);
        CGContextRelease(ctx);
        CGColorSpaceRelease(cs);
        free(px);
    }];
}
M(swap_Present) {
    swapc* s = com_this(c)->host;
    BOOL sync = (uint32_t)c->rdx != 0;
    static uint32_t sync_seen[2];
    sync_seen[sync]++;
    if (s->layer.displaySyncEnabled != sync) s->layer.displaySyncEnabled = sync;
    @autoreleasepool {
        end_enc();
        begin_cmd();
        static int headless = -1;
        if (headless < 0 || frame_no % 60 == 0) headless = getenv("Y0_HEADLESS") || !access("/tmp/y0headless", F_OK);
        static int lat_env = -1;
        if (lat_env < 0) lat_env = getenv("Y0_MAXLAT") ? atoi(getenv("Y0_MAXLAT")) : 0;
        uint32_t lat = headless ? 2 : lat_env ? (uint32_t)lat_env : max_latency;
        pthread_mutex_lock(&frame_lock);
        while (frame_no - frame_done >= lat) pthread_cond_wait(&frame_cv, &frame_lock);
        pthread_mutex_unlock(&frame_lock);
        static _Atomic int unshown;
        id<CAMetalDrawable> d = nil;
        if (!headless && (sync || unshown < 2)) {
            d = [s->layer nextDrawable];
            if (d) {
                unshown++;
                [d addPresentedHandler:^(id<MTLDrawable> x) { unshown--; }];
            }
        }
        res* b = R(s->back);
        if (d && b->tex) {
            id<MTLBlitCommandEncoder> bl = [cmd blitCommandEncoder];
            if (d.texture.width == b->tex.width && d.texture.height == b->tex.height && d.texture.pixelFormat == b->tex.pixelFormat)
                [bl copyFromTexture:b->tex toTexture:d.texture];
            [bl endEncoding];
            [cmd presentDrawable:d];
        }
        y0_shot(b->tex, cmd);
        uint64_t fn = ++frame_no, wt = s->waitable;
        [cmd addCompletedHandler:^(id<MTLCommandBuffer> b) {
            pthread_mutex_lock(&frame_lock); frame_done = fn; pthread_cond_broadcast(&frame_cv); pthread_mutex_unlock(&frame_lock);
            if (wt) { y0_ctx t = { 0 }; t.rcx = wt; t.rdx = 1; y0_host_impl("kernel32", "ReleaseSemaphore")(&t); }
        }];
        [cmd commit];
        if (getenv("Y0_PASSPROF")) [cmd waitUntilCompleted];
        cmd = nil;
        st.dirty_targets = 1;
    }
    static uint64_t frames;
    static double t0, logat = -1;
    if (logat < 0) { const char* e = getenv("Y0_DRAWLOG_AT"); logat = e ? atof(e) : 0; t0 = CACurrentMediaTime(); }
    if (drawlog) { drawlog = 0; fprintf(stderr, "[y0 draw] end of frame %llu\n", (unsigned long long)frames); logat = 0; }
    else if (logat > 0 && CACurrentMediaTime() - t0 >= logat) { drawlog = 1; fprintf(stderr, "[y0 draw] begin frame %llu\n", (unsigned long long)frames + 1); }
    static int prof_env = -1;
    if (prof_env < 0) prof_env = getenv("Y0_PASSPROF") != NULL;
    prof_frame = prof_env && frames % 600 == 599;
    if (prof_frame) { fprintf(stderr, "[y0 pass] frame %llu\n", (unsigned long long)frames + 1); drawlog = 1; }
    static double last_t;
    double now_t = CACurrentMediaTime();
    if (++frames % 120 == 1) {
        fprintf(stderr, "[y0 d3d] vsync presents %u, immediate %u, cs syncs %llu\n", sync_seen[1], sync_seen[0], n_cs_sync);
        for (int i = 0; i < 64 && sync_why[i]; i++) fprintf(stderr, "[y0 d3d]   sync %s %u\n", sync_why[i], sync_cnt[i]);
        fprintf(stderr, "[y0 d3d] %.1f fps, gpu %.1f ms/frame, sync readbacks %llu, passes %.1f clears %.1f per frame; live tex %ld buf %ld view %ld state %ld shader %ld; gpu alloc %lu MB\n", last_t ? 120 / (now_t - last_t) : 0, gpu_ms_sum / 120, n_readback_sync, n_pass / 120.0, n_clear / 120.0, (long)live_res[0], (long)live_res[1], (long)live_res[2], (long)live_res[3], (long)live_res[4], (unsigned long)(dev.currentAllocatedSize >> 20));
        n_pass = n_clear = 0;
        gpu_ms_sum = 0;
        last_t = now_t;
        fprintf(stderr, "[y0 d3d] present #%llu, %llu draws, %llu pipelines; skipped noenc %llu pso %llu scissor %llu; dummy tex %llu samp %llu zero cb %llu; exec %llu replayed %llu; copies %llu skipped %llu; dispatch %llu; gs/hs skipped %llu; readbacks %llu\n", (unsigned long long)frames, draw_count, pso_count, skip_noenc, skip_pso, skip_scissor, bind_dummy_tex, bind_dummy_samp, bind_zero_cb, n_exec, n_replayed, n_copy, n_copy_skip, n_dispatch, skip_stage, n_readback);
    }
    RET(c, HR_OK);
}
M(swap_GetDesc) {
    swapc* s = com_this(c)->host;
    uint8_t* d = (uint8_t*)c->rdx;
    memset(d, 0, 72);
    uint32_t v[] = { s->w, s->h, 60, 1, s->format };
    memcpy(d, v, 20);
    uint32_t one = 1, usage = 0x20, count = 2;
    memcpy(d + 28, &one, 4);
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
M(swap_GetDesc1) {
    swapc* s = com_this(c)->host;
    uint32_t d[12];
    memcpy(d, s->desc1, 48);
    d[0] = s->w; d[1] = s->h; d[2] = s->format;
    memcpy((void*)c->rdx, d, 48);
    RET(c, HR_OK);
}
M(swap_GetFullscreenDesc) {
    uint32_t d[5] = { 60, 1, 0, 0, 1 };
    memcpy((void*)c->rdx, d, 20);
    RET(c, HR_OK);
}
M(swap_GetHwnd) { swapc* s = com_this(c)->host; *(uint64_t*)c->rdx = s->hwnd; RET(c, HR_OK); }
M(swap_SetFullscreenState) {
    swapc* s = com_this(c)->host;
    s->fs = (uint32_t)c->rdx != 0;
    fprintf(stderr, "[y0 d3d] SetFullscreenState %d\n", s->fs);
    y0_window_fullscreen(s->hwnd, s->fs);
    RET(c, HR_OK);
}
M(swap_GetFullscreenState) {
    swapc* s = com_this(c)->host;
    if (c->rdx) *(uint32_t*)c->rdx = (uint32_t)s->fs;
    if (c->r8) *(uint64_t*)c->r8 = 0;
    RET(c, HR_OK);
}
M(swap_ResizeTarget) { RET(c, HR_OK); }
M(swap_GetContainingOutput) { addref(the_output); com_out(c->rdx, the_output); RET(c, HR_OK); }
void* objc_autoreleasePoolPush(void);
void objc_autoreleasePoolPop(void* pool);
static __thread void* frame_pool;
uint32_t k32_drain_pool(void);
M(front_Present) {
    if (!k32_drain_pool()) {
        if (frame_pool) objc_autoreleasePoolPop(frame_pool);
        frame_pool = objc_autoreleasePoolPush();
    }
    if (!cs_on) { swap_Present(c); return; }
    dcmd* d = dcmd_new(&front_dc.cur, swap_Present, 0);
    for (int i = 0; i < 12; i++) d->a[i] = ARG(c, i);
    dlist_push(&front_dc.cur, d);
    cs_submit(1);
    pthread_mutex_lock(&cs_lock);
    while (cs_presents > 1) pthread_cond_wait(&cs_done, &cs_lock);
    pthread_mutex_unlock(&cs_lock);
    RET(c, HR_OK);
}
M(front_ResizeBuffers) { if (cs_on) cs_sync(); swap_ResizeBuffers(c); }
M(swap_SetMaximumFrameLatency) { RET(c, HR_OK); }
M(swap_GetMaximumFrameLatency) { if (c->rdx) *(uint32_t*)c->rdx = 2; RET(c, HR_OK); }
M(swap_GetFrameLatencyWaitableObject) {
    swapc* s = com_this(c)->host;
    if (!s->waitable) {
        y0_ctx t = { 0 };
        t.rdx = 2;
        t.r8 = 64;
        y0_host_impl("kernel32", "CreateSemaphoreW")(&t);
        s->waitable = t.rax;
    }
    y0_ctx t = { 0 };
    uint64_t out = 0;
    t.rcx = (uint64_t)-1;
    t.rdx = s->waitable;
    t.r8 = (uint64_t)-1;
    t.r9 = (uint64_t)&out;
    uint64_t stack[8] = { 0, 0, 0, 0, 0, 0, 0, 0x2 };
    t.rsp = (uint64_t)stack;
    y0_host_impl("kernel32", "DuplicateHandle")(&t);
    RET(c, out ? out : s->waitable);
}
M(swap_GetCurrentBackBufferIndex) { RET(c, 0); }
M(swap_GetSourceSize) {
    swapc* s = com_this(c)->host;
    if (c->rdx) *(uint32_t*)c->rdx = s->w;
    if (c->r8) *(uint32_t*)c->r8 = s->h;
    RET(c, HR_OK);
}
M(swap_CheckColorSpaceSupport) { if (c->r8) *(uint32_t*)c->r8 = (uint32_t)c->rdx == 0 ? 1 : 0; RET(c, HR_OK); }
M(swap_SetColorSpace1) { RET(c, (uint32_t)c->rdx == 0 ? HR_OK : E_INVALIDARG_); }
M(swap_Ok) { RET(c, HR_OK); }
M(swap_GetFrameStatistics) { RET(c, 0x887A000Bu); }
static const com_method swap_methods[] = {
    { "GetBuffer", swap_GetBuffer }, { "Present", front_Present }, { "GetDesc", swap_GetDesc }, { "ResizeBuffers", front_ResizeBuffers },
    { "SetFullscreenState", swap_SetFullscreenState }, { "GetFullscreenState", swap_GetFullscreenState },
    { "ResizeTarget", swap_ResizeTarget }, { "GetContainingOutput", swap_GetContainingOutput },
    { "GetDesc1", swap_GetDesc1 }, { "GetFullscreenDesc", swap_GetFullscreenDesc }, { "GetHwnd", swap_GetHwnd },
    { "Present1", front_Present }, { "ResizeBuffers1", front_ResizeBuffers },
    { "SetMaximumFrameLatency", swap_SetMaximumFrameLatency }, { "GetMaximumFrameLatency", swap_GetMaximumFrameLatency },
    { "GetFrameLatencyWaitableObject", swap_GetFrameLatencyWaitableObject }, { "GetCurrentBackBufferIndex", swap_GetCurrentBackBufferIndex },
    { "GetFrameStatistics", swap_GetFrameStatistics }, { "SetSourceSize", swap_Ok }, { "GetSourceSize", swap_GetSourceSize }, { "CheckColorSpaceSupport", swap_CheckColorSpaceSupport },
    { "SetColorSpace1", swap_SetColorSpace1 }, { "SetHDRMetaData", swap_Ok }, { "SetBackgroundColor", swap_Ok }, { "SetRotation", swap_Ok },
    { NULL, NULL } };
static const com_class cls_swap = { "SwapChain", "IDXGISwapChain4", swap_methods, NULL, NULL, 2 };

static void swap_create(y0_ctx* c, swapc* s, uint64_t out);
int y0_d3d12_is_queue(uint64_t obj);
void y0_d3d12_swapchain(y0_ctx* c, uint64_t queue, uint64_t hwnd, uint32_t w, uint32_t h, uint32_t fmt, uint32_t count, uint32_t flags, int fs, uint64_t out);
M(fac_CreateSwapChain) {
    uint8_t* d = (uint8_t*)c->r8;
    if (y0_d3d12_is_queue(c->rdx)) {
        y0_d3d12_swapchain(c, c->rdx, *(uint64_t*)(d + 48), *(uint32_t*)d, *(uint32_t*)(d + 4), *(uint32_t*)(d + 16), *(uint32_t*)(d + 40), *(uint32_t*)(d + 64), !*(uint32_t*)(d + 56), c->r9);
        return;
    }
    swapc* s = calloc(1, sizeof *s);
    memcpy(&s->w, d, 4);
    memcpy(&s->h, d + 4, 4);
    memcpy(&s->format, d + 16, 4);
    memcpy(&s->hwnd, d + 48, 8);
    s->fs = !*(uint32_t*)(d + 56);
    swap_create(c, s, c->r9);
}
M(fac_CreateSwapChainForHwnd) {
    uint8_t* d = (uint8_t*)c->r9;
    if (y0_d3d12_is_queue(c->rdx)) {
        const uint8_t* f = (const uint8_t*)ARG(c, 4);
        y0_d3d12_swapchain(c, c->rdx, c->r8, *(uint32_t*)d, *(uint32_t*)(d + 4), *(uint32_t*)(d + 8), *(uint32_t*)(d + 28), *(uint32_t*)(d + 44), f && !*(const uint32_t*)(f + 16), ARG(c, 6));
        return;
    }
    swapc* s = calloc(1, sizeof *s);
    memcpy(&s->w, d, 4);
    memcpy(&s->h, d + 4, 4);
    memcpy(&s->format, d + 8, 4);
    memcpy(s->desc1, d, 48);
    s->hwnd = c->r8;
    const uint8_t* fsd = (const uint8_t*)ARG(c, 4);
    s->fs = fsd && !*(const uint32_t*)(fsd + 16);
    swap_create(c, s, ARG(c, 6));
}
static void swap_create(y0_ctx* c, swapc* s, uint64_t out) {
    if (!s->desc1[0] && !s->desc1[1]) {
        uint32_t d1[12] = { 0, 0, s->format, 0, 1, 0, 0x20, 2, 0, 0, 0, 0 };
        memcpy(s->desc1, d1, 48);
    }
    if (!s->w) s->w = 1280;
    if (!s->h) s->h = 720;
    s->layer = (__bridge CAMetalLayer*)y0_metal_layer(s->hwnd);
    if (!s->layer) { fprintf(stderr, "[y0 d3d] CreateSwapChain: no window for hwnd %llx\n", (unsigned long long)s->hwnd); RET(c, E_INVALIDARG_); return; }
    s->layer.device = dev;
    s->layer.pixelFormat = mtl_format(s->format, 0);
    s->layer.framebufferOnly = NO;
    s->layer.drawableSize = CGSizeMake(s->w, s->h);
    s->back = make_backbuffer(s);
    fprintf(stderr, "[y0 d3d] swapchain %ux%u format %u fullscreen %d\n", s->w, s->h, s->format, s->fs);
    if (s->fs) y0_window_fullscreen(s->hwnd, 1);
    com_out(out, com_new(&cls_swap, s));
    RET(c, HR_OK);
}
M(fac_EnumAdapters) {
    if ((uint32_t)c->rdx > 0) { com_out(c->r8, NULL); RET(c, DXGI_ERROR_NOT_FOUND_); return; }
    addref(the_adapter);
    com_out(c->r8, the_adapter);
    RET(c, HR_OK);
}
M(fac_MakeWindowAssociation) { RET(c, HR_OK); }
M(fac_IsCurrent) { RET(c, 1); }
M(fac_EnumAdapterByGpuPreference) {
    if ((uint32_t)c->rdx > 0) { com_out(ARG(c, 4), NULL); RET(c, DXGI_ERROR_NOT_FOUND_); return; }
    addref(the_adapter);
    com_out(ARG(c, 4), the_adapter);
    RET(c, HR_OK);
}
M(fac_EnumAdapterByLuid) { addref(the_adapter); com_out(c->r9, the_adapter); RET(c, HR_OK); }
M(fac_EnumWarpAdapter) { com_out(c->r8, NULL); RET(c, DXGI_ERROR_NOT_FOUND_); }
M(fac_CheckFeatureSupport) { if (c->r8) memset((void*)c->r8, 0, (uint32_t)c->r9); RET(c, HR_OK); }
M(fac_GetCreationFlags) { RET(c, 0); }
M(fac_IsWindowedStereoEnabled) { RET(c, 0); }
static const com_method fac_methods[] = {
    { "CreateSwapChain", fac_CreateSwapChain }, { "CreateSwapChainForHwnd", fac_CreateSwapChainForHwnd }, { "EnumAdapters", fac_EnumAdapters }, { "EnumAdapters1", fac_EnumAdapters },
    { "MakeWindowAssociation", fac_MakeWindowAssociation }, { "IsCurrent", fac_IsCurrent }, { "EnumAdapterByGpuPreference", fac_EnumAdapterByGpuPreference },
    { "EnumAdapterByLuid", fac_EnumAdapterByLuid }, { "EnumWarpAdapter", fac_EnumWarpAdapter }, { "CheckFeatureSupport", fac_CheckFeatureSupport },
    { "GetCreationFlags", fac_GetCreationFlags }, { "IsWindowedStereoEnabled", fac_IsWindowedStereoEnabled },
    { NULL, NULL } };
static const com_class cls_factory = { "Factory", "IDXGIFactory6", fac_methods, NULL };

static void adapter_desc(uint8_t* d, int v1) {
    memset(d, 0, v1 ? 312 : 304);
    const char* name = [dev name].UTF8String ?: "Apple GPU";
    for (int i = 0; name[i] && i < 127; i++) ((uint16_t*)d)[i] = (uint16_t)name[i];
    uint32_t vendor = 0x106b, device = 0x1;
    memcpy(d + 256, &vendor, 4);
    memcpy(d + 260, &device, 4);
    uint64_t vram = (uint64_t)[dev recommendedMaxWorkingSetSize], shared = 8ull << 30;
    memcpy(d + 272, &vram, 8);
    memcpy(d + 288, &shared, 8);
    uint64_t luid = dev.registryID ? dev.registryID : 0x10000;
    uint32_t lo = (uint32_t)luid, hi = (uint32_t)(luid >> 32);
    if (!lo) lo = 1;
    memcpy(d + 296, &lo, 4);
    memcpy(d + 300, &hi, 4);
}
M(ad_GetDesc) { adapter_desc((uint8_t*)c->rdx, 0); RET(c, HR_OK); }
M(ad_GetDesc1) { adapter_desc((uint8_t*)c->rdx, 1); RET(c, HR_OK); }
M(ad_EnumOutputs) {
    if ((uint32_t)c->rdx > 0) { com_out(c->r8, NULL); RET(c, DXGI_ERROR_NOT_FOUND_); return; }
    addref(the_output);
    com_out(c->r8, the_output);
    RET(c, HR_OK);
}
M(ad_GetParent) { addref(the_factory); com_out(c->r8, the_factory); RET(c, HR_OK); }
M(ad_CheckInterfaceSupport) { if (c->r8) *(uint64_t*)c->r8 = 0x000b000000000000ull; RET(c, HR_OK); }
M(ad_GetDesc2) { memset((void*)c->rdx, 0, 320); adapter_desc((uint8_t*)c->rdx, 1); RET(c, HR_OK); }
M(ad_QueryVideoMemoryInfo) {
    uint64_t* m = (uint64_t*)c->r9;
    if (!m) { RET(c, E_INVALIDARG_); return; }
    memset(m, 0, 32);
    if ((uint32_t)c->r8 == 0) { m[0] = (uint64_t)[dev recommendedMaxWorkingSetSize]; m[1] = (uint64_t)dev.currentAllocatedSize; m[2] = m[0] / 2; }
    RET(c, HR_OK);
}
M(ad_SetVideoMemoryReservation) { RET(c, HR_OK); }
M(ad_RegisterVideoMemoryBudgetChangeNotificationEvent) { if (c->r8) *(uint32_t*)c->r8 = 1; RET(c, HR_OK); }
M(ad_UnregisterVideoMemoryBudgetChangeNotification) { RET(c, HR_OK); }
static const com_method ad_methods[] = {
    { "GetDesc", ad_GetDesc }, { "GetDesc1", ad_GetDesc1 }, { "EnumOutputs", ad_EnumOutputs }, { "GetParent", ad_GetParent },
    { "CheckInterfaceSupport", ad_CheckInterfaceSupport }, { "GetDesc2", ad_GetDesc2 }, { "GetDesc3", ad_GetDesc2 },
    { "QueryVideoMemoryInfo", ad_QueryVideoMemoryInfo }, { "SetVideoMemoryReservation", ad_SetVideoMemoryReservation },
    { "RegisterVideoMemoryBudgetChangeNotificationEvent", ad_RegisterVideoMemoryBudgetChangeNotificationEvent },
    { "UnregisterVideoMemoryBudgetChangeNotification", ad_UnregisterVideoMemoryBudgetChangeNotification }, { NULL, NULL } };
static const com_class cls_adapter = { "Adapter", "IDXGIAdapter4", ad_methods, NULL };

int y0_display_modes(int32_t (*out)[2], int cap);
static void mode_list(y0_ctx* c, uint32_t stride) {
    uint32_t fmt = (uint32_t)c->rdx;
    uint32_t* n = (uint32_t*)c->r9;
    uint8_t* list = (uint8_t*)ARG(c, 4);
    int32_t modes[16][2];
    uint32_t total = (uint32_t)y0_display_modes(modes, 16);
    if (!list) { *n = total; RET(c, HR_OK); return; }
    uint32_t k = *n < total ? *n : total;
    for (uint32_t i = 0; i < k; i++) {
        uint32_t m[8] = { (uint32_t)modes[i][0], (uint32_t)modes[i][1], 60, 1, fmt, 0, 0, 0 };
        memcpy(list + stride * i, m, stride);
    }
    uint32_t asked = *n;
    *n = k;
    RET(c, asked < total ? 0x887A0003u : HR_OK);
}
M(out_GetDesc) {
    uint8_t* d = (uint8_t*)c->rdx;
    memset(d, 0, 96);
    const char* n = "\\\\.\\DISPLAY1";
    for (int i = 0; n[i]; i++) ((uint16_t*)d)[i] = (uint16_t)n[i];
    int32_t modes[16][2];
    int k = y0_display_modes(modes, 16);
    int32_t rect[4] = { 0, 0, modes[k - 1][0], modes[k - 1][1] };
    memcpy(d + 64, rect, 16);
    uint32_t att = 1;
    memcpy(d + 80, &att, 4);
    RET(c, HR_OK);
}
M(out_GetDisplayModeList) { mode_list(c, 28); }
M(out_GetDisplayModeList1) { mode_list(c, 32); }
M(out_FindClosestMatchingMode1) {
    int32_t modes[16][2];
    int k = y0_display_modes(modes, 16);
    uint32_t m[8] = { (uint32_t)modes[k - 1][0], (uint32_t)modes[k - 1][1], 60, 1, 28, 0, 0, 0 };
    const uint32_t* want = (const uint32_t*)c->rdx;
    if (want && want[0]) { m[0] = want[0]; m[1] = want[1]; }
    if (want && want[4]) m[4] = want[4];
    memcpy((void*)c->r8, m, 32);
    RET(c, HR_OK);
}
M(out_FindClosestMatchingMode) {
    int32_t modes[16][2];
    int k = y0_display_modes(modes, 16);
    uint32_t m[7] = { (uint32_t)modes[k - 1][0], (uint32_t)modes[k - 1][1], 60, 1, 28, 0, 0 };
    const uint32_t* want = (const uint32_t*)c->rdx;
    if (want && want[0]) { m[0] = want[0]; m[1] = want[1]; }
    if (want && want[4]) m[4] = want[4];
    memcpy((void*)c->r8, m, 28);
    RET(c, HR_OK);
}
M(out_WaitForVBlank) { RET(c, HR_OK); }
M(out_GetDesc1) {
    y0_ctx t = *c;
    out_GetDesc(&t);
    uint8_t* d = (uint8_t*)c->rdx;
    memset(d + 96, 0, 56);
    uint32_t bpc = 8;
    memcpy(d + 96, &bpc, 4);
    RET(c, HR_OK);
}
M(out_CheckHardwareCompositionSupport) { if (c->rdx) *(uint32_t*)c->rdx = 0; RET(c, HR_OK); }
static const com_method out_methods[] = {
    { "GetDesc1", out_GetDesc1 }, { "CheckHardwareCompositionSupport", out_CheckHardwareCompositionSupport },
    { "GetDesc", out_GetDesc }, { "GetDisplayModeList", out_GetDisplayModeList },
    { "FindClosestMatchingMode", out_FindClosestMatchingMode }, { "WaitForVBlank", out_WaitForVBlank },
    { "GetDisplayModeList1", out_GetDisplayModeList1 }, { "FindClosestMatchingMode1", out_FindClosestMatchingMode1 },
    { NULL, NULL } };
static const com_class cls_output = { "Output", "IDXGIOutput6", out_methods, NULL };

M(dxd_GetAdapter) { addref(the_adapter); com_out(c->rdx, the_adapter); RET(c, HR_OK); }
M(dxd_SetGPUThreadPriority) { RET(c, HR_OK); }
M(dxd_GetGPUThreadPriority) { *(int32_t*)c->rdx = 0; RET(c, HR_OK); }
M(dxd_QueryInterface) {
    com_obj* r = iid0(c->rdx) == 0xdb6f6ddb ? the_device : the_dxgidev;
    addref(r);
    com_out(c->r8, r);
    RET(c, HR_OK);
}
M(dxd_SetMaximumFrameLatency) { max_latency = (uint32_t)c->rdx ? (uint32_t)c->rdx : 3; RET(c, HR_OK); }
M(dxd_GetMaximumFrameLatency) { if (c->rdx) *(uint32_t*)c->rdx = max_latency; RET(c, HR_OK); }
M(dxd_GetParent) { addref(the_adapter); com_out(c->r8, the_adapter); RET(c, HR_OK); }
static const com_method dxd_methods[] = {
    { "QueryInterface", dxd_QueryInterface }, { "GetAdapter", dxd_GetAdapter }, { "GetParent", dxd_GetParent },
    { "SetMaximumFrameLatency", dxd_SetMaximumFrameLatency }, { "GetMaximumFrameLatency", dxd_GetMaximumFrameLatency },
    { "SetGPUThreadPriority", dxd_SetGPUThreadPriority }, { "GetGPUThreadPriority", dxd_GetGPUThreadPriority },
    { NULL, NULL } };
static const com_class cls_dxgidev = { "DXGIDevice", "IDXGIDevice1", dxd_methods, NULL };

static void init_gpu(void) {
    if (dev) return;
    dev = MTLCreateSystemDefaultDevice();
    queue = [dev newCommandQueue];
    zero_buf = [dev newBufferWithLength:65536 options:MTLResourceStorageModeShared];
    MTLTextureDescriptor* td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:1 height:1 mipmapped:NO];
    dummy_tex = [dev newTextureWithDescriptor:td];
    uint32_t black = 0;
    [dummy_tex replaceRegion:MTLRegionMake2D(0, 0, 1, 1) mipmapLevel:0 withBytes:&black bytesPerRow:4];
    dummy_samp = [dev newSamplerStateWithDescriptor:[MTLSamplerDescriptor new]];
    the_factory = com_new(&cls_factory, NULL);
    the_adapter = com_new(&cls_adapter, NULL);
    the_output = com_new(&cls_output, NULL);
    fprintf(stderr, "[y0 d3d] Metal device: %s\n", [[dev name] UTF8String]);
}

static void h_CreateDXGIFactory1(y0_ctx* c) {
    init_gpu();
    addref(the_factory);
    com_out(c->rdx, the_factory);
    RET(c, HR_OK);
}

static void h_CreateDXGIFactory2(y0_ctx* c) {
    init_gpu();
    addref(the_factory);
    com_out(c->r8, the_factory);
    RET(c, HR_OK);
}
static void h_DXGIGetDebugInterface1(y0_ctx* c) { com_out(c->r8, NULL); RET(c, E_NOINTERFACE_); }
id<MTLDevice> y0_mtl_device(void) { init_gpu(); return dev; }
MTLPixelFormat y0_mtl_format(uint32_t f, int depth) { return mtl_format(f, depth); }
MTLVertexFormat y0_vtx_format(uint32_t f) { return vtx_format(f); }
uint32_t y0_block_bytes(uint32_t f) { return block_bytes(f); }
uint32_t y0_pixel_bytes(uint32_t f) { return pixel_bytes(f); }
MTLBlendFactor y0_blend_factor(uint32_t d) { return blend_factor(d); }
com_obj* y0_dxgi_output(void) { init_gpu(); addref(the_output); return the_output; }

static void h_D3D11CreateDevice(y0_ctx* c) {
    init_gpu();
    if (!the_device) {
        the_device = com_new(&cls_device, NULL);
        cs_on = !getenv("Y0_CS") || atoi(getenv("Y0_CS")) != 0;
        com_defer = com_defer_cs;
        if (cs_on) {
            the_ctx = com_new(&cls_ictx, &front_dc);
            pthread_t t;
            pthread_attr_t at;
            pthread_attr_init(&at);
            pthread_attr_setstacksize(&at, 8 << 20);
            pthread_create(&t, &at, cs_main, NULL);
        } else the_ctx = com_new(&cls_ctx, NULL);
        the_dxgidev = com_new(&cls_dxgidev, NULL);
    }
    uint64_t ppdev = ARG(c, 7), pfl = ARG(c, 8), ppctx = ARG(c, 9);
    if (ppdev) { addref(the_device); com_out(ppdev, the_device); }
    if (pfl) *(uint32_t*)pfl = 0xb000;
    if (ppctx) { addref(the_ctx); com_out(ppctx, the_ctx); }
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
    { "dxgi", "CreateDXGIFactory", h_CreateDXGIFactory1 },
    { "dxgi", "CreateDXGIFactory2", h_CreateDXGIFactory2 },
    { "dxgi", "DXGIGetDebugInterface1", h_DXGIGetDebugInterface1 },
    { "d3d11", "D3D11CreateDevice", h_D3D11CreateDevice },
    { "d3dcompiler_43", "D3DReflect", h_D3DReflect },
};
const size_t y0_d3d_nexports = sizeof y0_d3d_exports / sizeof y0_d3d_exports[0];
