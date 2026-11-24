#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#include "com.h"
#include "shader12.h"
void y0_shot(id<MTLTexture> t, id<MTLCommandBuffer> cb);
#include <pthread.h>
#include <string.h>
#include <mach/mach_time.h>
#include <vkd3d_shader.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wignored-attributes"
#pragma clang diagnostic ignored "-Wunknown-attributes"
#pragma clang diagnostic ignored "-Wmacro-redefined"
#define BOOL W32BOOL
#include <vkd3d_windows.h>
#include <vkd3d_d3d12.h>
#undef BOOL
#undef interface
#pragma clang diagnostic pop

id<MTLDevice> y0_mtl_device(void);
MTLPixelFormat y0_mtl_format(uint32_t f, int depth);
MTLVertexFormat y0_vtx_format(uint32_t f);
uint32_t y0_block_bytes(uint32_t f);
uint32_t y0_pixel_bytes(uint32_t f);
MTLBlendFactor y0_blend_factor(uint32_t d);
com_obj* y0_dxgi_output(void);
void* y0_metal_layer(uint64_t hwnd);
void y0_window_fullscreen(uint64_t hwnd, int fs);
y0_hostfn y0_host_impl(const char* dll, const char* name);

#define M(n) static void n(y0_ctx* c)
#define DXGI_ERROR_UNSUPPORTED_ 0x887A0004u
#define S_FALSE_ 1u

static id<MTLDevice> dev;
static com_obj* the_dev;
static id<MTLTexture> dummy_tex[11];
static id<MTLSamplerState> dummy_samp;
static id<MTLBuffer> zero_buf;
static id<MTLLibrary> util_lib;
static NSMutableDictionary* samp_cache;
static NSMutableDictionary* fn_cache;
static NSMutableDictionary* util_pso;
static pthread_mutex_t cache_lk = PTHREAD_MUTEX_INITIALIZER;

static void addref(com_obj* o) { if (o) __atomic_add_fetch(&o->refs, 1, __ATOMIC_ACQ_REL); }
static uint32_t iid0(uint64_t p) { return p ? *(const uint32_t*)p : 0; }
static void win_set_event(uint64_t h) {
    if (!h) return;
    y0_ctx t = { 0 };
    t.rcx = h;
    y0_host_impl("kernel32", "SetEvent")(&t);
}

typedef struct r12 {
    D3D12_RESOURCE_DESC d;
    uint32_t heap;
    id<MTLBuffer> buf;
    id<MTLTexture> tex;
    uint64_t va, size;
    NSMutableDictionary* views;
    MTLPixelFormat pf;
    uint32_t mips, layers;
    void* mapped;
    com_obj* self;
} r12;

static r12** vat;
static int nva, cva;
static uint64_t va_next = 0x100000000ull;
static pthread_rwlock_t va_lk = PTHREAD_RWLOCK_INITIALIZER;
static void va_add(r12* r) {
    pthread_rwlock_wrlock(&va_lk);
    r->va = va_next;
    va_next += (r->size + 0xffff) & ~0xffffull;
    va_next += 0x10000;
    if (nva == cva) { cva = cva ? cva * 2 : 1024; vat = realloc(vat, sizeof *vat * (size_t)cva); }
    vat[nva++] = r;
    pthread_rwlock_unlock(&va_lk);
}
static void va_del(r12* r) {
    pthread_rwlock_wrlock(&va_lk);
    for (int i = 0; i < nva; i++)
        if (vat[i] == r) { memmove(vat + i, vat + i + 1, sizeof *vat * (size_t)(nva - i - 1)); nva--; break; }
    pthread_rwlock_unlock(&va_lk);
}
static r12* va_find(uint64_t va, uint64_t* off) {
    r12* hit = NULL;
    pthread_rwlock_rdlock(&va_lk);
    int lo = 0, hi = nva - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        r12* r = vat[mid];
        if (va < r->va) hi = mid - 1;
        else if (va >= r->va + r->size) lo = mid + 1;
        else { hit = r; break; }
    }
    pthread_rwlock_unlock(&va_lk);
    if (hit && off) *off = va - hit->va;
    return hit;
}

enum { DK_NONE, DK_CBV, DK_SRV, DK_UAV, DK_SAMP, DK_RTV, DK_DSV };
typedef struct desc12 {
    uint32_t kind, level, slice, nslices;
    void* tex;
    void* buf;
    void* samp;
    uint64_t off, size;
    r12* res;
    uint32_t fmt, plane;
    uint64_t gid, gaddr;
} desc12;

typedef struct dh12 { D3D12_DESCRIPTOR_HEAP_DESC d; desc12* mem; id<MTLBuffer> ids, addrs; } dh12;
static dh12** hmap;
static int nh, ch;
static pthread_rwlock_t hmap_lk = PTHREAD_RWLOCK_INITIALIZER;
static void hmap_add(dh12* h) {
    pthread_rwlock_wrlock(&hmap_lk);
    if (nh == ch) { ch = ch ? ch * 2 : 64; hmap = realloc(hmap, sizeof *hmap * (size_t)ch); }
    int i = nh;
    while (i > 0 && hmap[i - 1]->mem > h->mem) { hmap[i] = hmap[i - 1]; i--; }
    hmap[i] = h;
    nh++;
    pthread_rwlock_unlock(&hmap_lk);
}
static void hmap_del(dh12* h) {
    pthread_rwlock_wrlock(&hmap_lk);
    for (int i = 0; i < nh; i++)
        if (hmap[i] == h) { memmove(hmap + i, hmap + i + 1, sizeof *hmap * (size_t)(nh - i - 1)); nh--; break; }
    pthread_rwlock_unlock(&hmap_lk);
}
static dh12* hmap_find(uint64_t a) {
    dh12* hit = NULL;
    pthread_rwlock_rdlock(&hmap_lk);
    int lo = 0, hi = nh - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        dh12* h = hmap[mid];
        uint64_t b = (uint64_t)h->mem, e = b + (uint64_t)(h->d.NumDescriptors ? h->d.NumDescriptors : 1) * sizeof(desc12);
        if (a < b) hi = mid - 1;
        else if (a >= e) lo = mid + 1;
        else { hit = h; break; }
    }
    pthread_rwlock_unlock(&hmap_lk);
    return hit;
}
static void mirror_put(const desc12* d, uint32_t n) {
    if (!n) return;
    dh12* h = hmap_find((uint64_t)d);
    if (!h || !h->ids) return;
    uint64_t i0 = (uint64_t)(d - h->mem);
    uint64_t* ids = h->ids.contents;
    uint64_t* addrs = h->addrs.contents;
    for (uint32_t k = 0; k < n && i0 + k < h->d.NumDescriptors; k++) { ids[i0 + k] = d[k].gid; addrs[i0 + k] = d[k].gaddr; }
}
static id<MTLResidencySet> resid;
static int resid_dirty;
static pthread_mutex_t resid_lk = PTHREAD_MUTEX_INITIALIZER;
static void resid_add(id<MTLAllocation> a) {
    if (!a || !resid) return;
    pthread_mutex_lock(&resid_lk);
    [resid addAllocation:a];
    resid_dirty = 1;
    pthread_mutex_unlock(&resid_lk);
}
static void resid_del(id<MTLAllocation> a) {
    if (!a || !resid) return;
    pthread_mutex_lock(&resid_lk);
    [resid removeAllocation:a];
    resid_dirty = 1;
    pthread_mutex_unlock(&resid_lk);
}
static void resid_commit(void) {
    pthread_mutex_lock(&resid_lk);
    if (resid_dirty) { [resid commit]; resid_dirty = 0; }
    pthread_mutex_unlock(&resid_lk);
}
static uint64_t res_id(id o) { return o ? ((id<MTLTexture>)o).gpuResourceID._impl : 0; }

typedef struct { uint32_t type, num, reg, space, off; } range12;
typedef struct { uint32_t type, vis, reg, space, nconst, koff, nranges; range12* ranges; } param12;
typedef struct { uint32_t reg, space, vis; void* samp; } static12;
typedef struct rsig12 {
    int n, nstatic;
    param12 p[64];
    static12 st[64];
    NSMutableArray* keep;
} rsig12;

enum { SRC_K, SRC_ROOT, SRC_TABLE, SRC_STATIC, SRC_UTABLE, SRC_HEAP };
typedef struct { uint8_t stage, kind, src, rtype, uav; uint16_t param; uint32_t slot, count, idx, koff, nconst, desc_type, abuf; void* samp; } bop;
typedef struct pso12 {
    int compute;
    id<MTLRenderPipelineState> rps;
    id<MTLComputePipelineState> cps;
    id<MTLDepthStencilState> dss;
    com_obj* rs_obj;
    bop ops[192];
    int nops;
    MTLSize tg;
    MTLCullMode cull;
    MTLTriangleFillMode fill;
    MTLWinding wind;
    MTLDepthClipMode clip;
    float bias, slope, clamp;
    uint32_t vb_mask, has_depth, has_stencil;
    id<MTLRenderPipelineState> cap_rps;
    id<MTLComputePipelineState> gs_cps, hs_cps;
    y0_spvx_info vxi, gxi, hxi;
    uint64_t sh;
} pso12;

typedef struct rp12 {
    id<MTLCommandBuffer> cb;
    id<MTLRenderCommandEncoder> re;
    id<MTLComputeCommandEncoder> ce;
    id<MTLBlitCommandEncoder> be;
    pso12* pso;
    rsig12* rs[2];
    uint64_t p[2][64];
    uint32_t k[2][64];
    desc12 rt[8], ds;
    dh12* heaps[2];
    id<MTLFence> fence;
    int fsync;
    int nrt, has_ds, re_pso_dirty, re_vp_dirty;
    pso12* re_pso;
    pso12* ce_pso;
    id<MTLBuffer> vis, re_vis;
    struct { uint64_t va; uint32_t size, stride; } vb[16];
    struct { uint64_t va; uint32_t size, fmt; } ib;
    uint32_t topo, stencil;
    D3D12_VIEWPORT vp[16];
    D3D12_RECT sc[16];
    int nvp, nsc;
    float bf[4];
    uint32_t tw, th;
    uint64_t prof_sh;
    uint32_t prof_n;
    char prof_k;
} rp12;

typedef void (^op12)(rp12* p);
typedef struct cl12 {
    NSMutableArray* ops;
    int type, open;
    com_obj* self;
} cl12;

static int bindless_on;
#define FSYNC(p) ((bindless_on || (p)->fsync) && (p)->fence)
static id<MTLRenderCommandEncoder> new_render(rp12* p, MTLRenderPassDescriptor* rd) {
    id<MTLRenderCommandEncoder> e = [p->cb renderCommandEncoderWithDescriptor:rd];
    if (FSYNC(p)) [e waitForFence:p->fence beforeStages:MTLRenderStageVertex];
    return e;
}
static void end_render(rp12* p, id<MTLRenderCommandEncoder> e) {
    if (FSYNC(p)) [e updateFence:p->fence afterStages:MTLRenderStageFragment];
    [e endEncoding];
}
static int prof12 = -1;
static const char* prof_op;
static NSMutableDictionary* prof_tab;
static pthread_mutex_t prof_lk = PTHREAD_MUTEX_INITIALIZER;
static double prof_t0;
static void prof_cut(rp12* p) {
    if (!p->prof_k) return;
    NSString* lab = [NSString stringWithFormat:@"%c %4ux%-4u %016llx %s", p->prof_k, p->prof_k == 'R' ? p->tw : 0, p->prof_k == 'R' ? p->th : 0, (unsigned long long)p->prof_sh, prof_op ? prof_op : "-"];
    uint32_t nd = p->prof_n;
    p->prof_k = 0; p->prof_sh = 0; p->prof_n = 0;
    id<MTLCommandQueue> q = p->cb.commandQueue;
    [p->cb addCompletedHandler:^(id<MTLCommandBuffer> b) {
        double ms = (b.GPUEndTime - b.GPUStartTime) * 1000;
        pthread_mutex_lock(&prof_lk);
        if (!prof_tab) { prof_tab = [NSMutableDictionary new]; prof_t0 = CACurrentMediaTime(); }
        NSMutableArray* a = prof_tab[lab];
        if (!a) prof_tab[lab] = a = [@[ @0.0, @0, @0 ] mutableCopy];
        a[0] = @([a[0] doubleValue] + ms);
        a[1] = @([a[1] intValue] + 1);
        a[2] = @([a[2] intValue] + nd);
        double now = CACurrentMediaTime();
        if (now - prof_t0 >= 5) {
            double el = now - prof_t0, tot = 0;
            for (NSString* k in prof_tab) tot += [prof_tab[k][0] doubleValue];
            NSArray* ks = [prof_tab keysSortedByValueUsingComparator:^NSComparisonResult(NSArray* x, NSArray* y) { return [y[0] compare:x[0]]; }];
            fprintf(stderr, "[y0 pass12] %.0f gpu ms/s over %.1fs\n", tot / el, el);
            for (NSUInteger i = 0; i < ks.count && i < 40; i++) { NSArray* v = prof_tab[ks[i]]; fprintf(stderr, "[y0 pass12] %7.1f ms/s %6.0f enc/s %7.0f draws/s  %s\n", [v[0] doubleValue] / el, [v[1] intValue] / el, [v[2] intValue] / el, [ks[i] UTF8String]); }
            [prof_tab removeAllObjects];
            prof_t0 = now;
        }
        pthread_mutex_unlock(&prof_lk);
    }];
    [p->cb commit];
    p->cb = [q commandBuffer];
}
static void end_enc(rp12* p) {
    if (p->re) { end_render(p, p->re); p->re = nil; }
    if (p->ce) { if (FSYNC(p)) [p->ce updateFence:p->fence]; [p->ce endEncoding]; p->ce = nil; }
    if (p->be) { if (FSYNC(p)) [p->be updateFence:p->fence]; [p->be endEncoding]; p->be = nil; }
    p->re_pso = NULL;
    p->ce_pso = NULL;
    if (prof12 < 0) prof12 = getenv("Y0_PASSPROF") != NULL;
    if (prof12) prof_cut(p);
}
static id<MTLBlitCommandEncoder> blit_enc(rp12* p) {
    if (p->be) return p->be;
    end_enc(p);
    p->be = [p->cb blitCommandEncoder];
    p->prof_k = 'B';
    if (FSYNC(p)) [p->be waitForFence:p->fence];
    return p->be;
}
static id<MTLComputeCommandEncoder> comp_enc(rp12* p) {
    if (p->ce) return p->ce;
    end_enc(p);
    p->ce = [p->cb computeCommandEncoder];
    p->prof_k = 'C';
    if (FSYNC(p)) [p->ce waitForFence:p->fence];
    return p->ce;
}
static int is_depth(MTLPixelFormat f) { return f == MTLPixelFormatDepth32Float || f == MTLPixelFormatDepth16Unorm || f == MTLPixelFormatDepth32Float_Stencil8 || f == MTLPixelFormatX32_Stencil8; }
static int has_stencil(MTLPixelFormat f) { return f == MTLPixelFormatDepth32Float_Stencil8; }
static void attach_color(MTLRenderPassColorAttachmentDescriptor* a, const desc12* d) {
    id<MTLTexture> t = (__bridge id<MTLTexture>)d->tex;
    a.texture = t;
    a.level = d->level;
    if (t.textureType == MTLTextureType3D) a.depthPlane = d->slice; else a.slice = d->slice;
}
static void target_size(rp12* p, const desc12* d) {
    id<MTLTexture> t = (__bridge id<MTLTexture>)d->tex;
    uint32_t w = (uint32_t)t.width >> d->level, h = (uint32_t)t.height >> d->level;
    p->tw = w ? w : 1;
    p->th = h ? h : 1;
}
static id<MTLRenderCommandEncoder> render_enc(rp12* p) {
    if (p->re) return p->re;
    end_enc(p);
    MTLRenderPassDescriptor* rd = [MTLRenderPassDescriptor renderPassDescriptor];
    p->tw = p->th = 0;
    uint32_t layers = 0;
    for (int i = 0; i < p->nrt; i++) if (p->rt[i].tex) layers = layers ? MIN(layers, p->rt[i].nslices) : p->rt[i].nslices;
    if (p->has_ds && p->ds.tex) layers = layers ? MIN(layers, p->ds.nslices) : p->ds.nslices;
    if (layers > 1) rd.renderTargetArrayLength = layers;
    for (int i = 0; i < p->nrt; i++) {
        if (!p->rt[i].tex) continue;
        attach_color(rd.colorAttachments[i], &p->rt[i]);
        rd.colorAttachments[i].loadAction = MTLLoadActionLoad;
        rd.colorAttachments[i].storeAction = MTLStoreActionStore;
        if (!p->tw) target_size(p, &p->rt[i]);
    }
    if (p->has_ds && p->ds.tex) {
        id<MTLTexture> t = (__bridge id<MTLTexture>)p->ds.tex;
        rd.depthAttachment.texture = t;
        rd.depthAttachment.level = p->ds.level;
        rd.depthAttachment.slice = p->ds.slice;
        rd.depthAttachment.loadAction = MTLLoadActionLoad;
        rd.depthAttachment.storeAction = MTLStoreActionStore;
        if (has_stencil(t.pixelFormat)) {
            rd.stencilAttachment.texture = t;
            rd.stencilAttachment.level = p->ds.level;
            rd.stencilAttachment.slice = p->ds.slice;
            rd.stencilAttachment.loadAction = MTLLoadActionLoad;
            rd.stencilAttachment.storeAction = MTLStoreActionStore;
        }
        if (!p->tw) target_size(p, &p->ds);
    }
    if (p->vis) rd.visibilityResultBuffer = p->vis;
    p->re_vis = p->vis;
    if (!p->tw) {
        p->tw = p->nvp ? (uint32_t)(p->vp[0].TopLeftX + p->vp[0].Width) : 1;
        p->th = p->nvp ? (uint32_t)(p->vp[0].TopLeftY + p->vp[0].Height) : 1;
        rd.renderTargetWidth = p->tw;
        rd.renderTargetHeight = p->th;
        rd.defaultRasterSampleCount = 1;
    }
    p->re = new_render(p, rd);
    p->prof_k = 'R';
    p->re_vp_dirty = 1;
    return p->re;
}

static id<MTLTexture> buffer_tex(r12* r, uint64_t off, MTLPixelFormat pf, uint32_t bpp, uint64_t n, int uav) {
    if (!r || !r->buf) return nil;
    uint64_t max_n = (r->size - (off < r->size ? off : r->size)) / bpp;
    if (n > max_n) n = max_n;
    if (n > (uint64_t)dev.maxBufferLength / bpp) n = dev.maxBufferLength / bpp;
    if (!n) return nil;
    NSString* key = [NSString stringWithFormat:@"b%llu/%lu/%llu", off, (unsigned long)pf, n];
    @synchronized(r->views) {
        id<MTLTexture> t = r->views[key];
        if (t) return t;
        NSUInteger align = [dev minimumTextureBufferAlignmentForPixelFormat:pf];
        if (off % align) { static int warned; if (!warned++) fprintf(stderr, "[y0 d3d12] buffer view offset %llu not aligned to %lu\n", off, (unsigned long)align); return nil; }
        MTLTextureDescriptor* td = [MTLTextureDescriptor textureBufferDescriptorWithPixelFormat:pf width:n resourceOptions:r->buf.resourceOptions usage:MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite | (pf == MTLPixelFormatR32Uint || pf == MTLPixelFormatR32Sint ? MTLTextureUsageShaderAtomic : 0)];
        t = [r->buf newTextureWithDescriptor:td offset:off bytesPerRow:n * bpp];
        if (t) r->views[key] = t;
        return t;
    }
}

static void bind_one(rp12* p, int stage, int kind, uint32_t slot, id obj, uint64_t off, const void* bytes, uint32_t len) {
    if (stage == 2) {
        id<MTLComputeCommandEncoder> e = p->ce;
        if (kind == 0) { if (bytes) [e setBytes:bytes length:len atIndex:slot]; else [e setBuffer:obj offset:off atIndex:slot]; }
        else if (kind == 1) [e setTexture:obj atIndex:slot];
        else [e setSamplerState:obj atIndex:slot];
    } else if (stage == 0) {
        id<MTLRenderCommandEncoder> e = p->re;
        if (kind == 0) { if (bytes) [e setVertexBytes:bytes length:len atIndex:slot]; else [e setVertexBuffer:obj offset:off atIndex:slot]; }
        else if (kind == 1) [e setVertexTexture:obj atIndex:slot];
        else [e setVertexSamplerState:obj atIndex:slot];
    } else {
        id<MTLRenderCommandEncoder> e = p->re;
        if (kind == 0) { if (bytes) [e setFragmentBytes:bytes length:len atIndex:slot]; else [e setFragmentBuffer:obj offset:off atIndex:slot]; }
        else if (kind == 1) [e setFragmentTexture:obj atIndex:slot];
        else [e setFragmentSamplerState:obj atIndex:slot];
    }
}
static id<MTLTexture> dummy_for(uint8_t rtype) { id<MTLTexture> t = rtype < 11 ? dummy_tex[rtype] : nil; return t ? t : dummy_tex[3]; }
static void bind_ops(rp12* p, pso12* s, int want) {
    int gi = want == 1 ? 1 : 0;
    for (int i = 0; i < s->nops; i++) {
        bop* o = &s->ops[i];
        if ((want == 0 && o->stage > 1) || (want == 2 && o->stage != 3) || (want == 3 && o->stage != 1) || (want == 4 && o->stage != 0) ||
            (want == 5 && o->stage != 5 && o->stage != 1) || (want == 6 && o->stage != 4)) continue;
        int stage = want == 1 || want == 2 || want == 6 ? 2 : o->stage == 5 ? 0 : o->stage;
        switch (o->src) {
        case SRC_K: {
            uint32_t tmp[64] = { 0 };
            memcpy(tmp, p->k[gi] + o->koff, o->nconst * 4);
            bind_one(p, stage, 0, o->slot, nil, 0, tmp, (o->nconst * 4 + 15) & ~15u);
            break;
        }
        case SRC_ROOT: {
            uint64_t off = 0;
            r12* r = va_find(p->p[gi][o->param], &off);
            if (o->kind == 0) {
                if (r && r->buf) bind_one(p, stage, 0, o->slot, r->buf, off, NULL, 0);
                else bind_one(p, stage, 0, o->slot, zero_buf, 0, NULL, 0);
            } else {
                id<MTLTexture> t = buffer_tex(r, off, MTLPixelFormatR32Uint, 4, ~0ull, o->uav);
                bind_one(p, stage, 1, o->slot, t ? t : dummy_tex[1], 0, NULL, 0);
                if (o->abuf != ~0u) bind_one(p, stage, 0, o->abuf, r && r->buf ? r->buf : zero_buf, r && r->buf ? off : 0, NULL, 0);
            }
            break;
        }
        case SRC_TABLE: {
            uint64_t base = p->p[gi][o->param];
            for (uint32_t k = 0; k < o->count; k++) {
                const desc12* d = base ? (const desc12*)(base + (uint64_t)(o->idx + k) * sizeof(desc12)) : NULL;
                if (o->kind == 0) {
                    if (d && d->kind == DK_CBV && d->buf) bind_one(p, stage, 0, o->slot + k, (__bridge id)d->buf, d->off, NULL, 0);
                    else bind_one(p, stage, 0, o->slot + k, zero_buf, 0, NULL, 0);
                } else if (o->kind == 1) {
                    id t = d && d->tex && (d->kind == DK_SRV || d->kind == DK_UAV) ? (__bridge id)d->tex : dummy_for(o->rtype);
                    bind_one(p, stage, 1, o->slot + k, t, 0, NULL, 0);
                    if (o->abuf != ~0u) bind_one(p, stage, 0, o->abuf + k, d && d->buf ? (__bridge id)d->buf : zero_buf, d && d->buf ? d->off : 0, NULL, 0);
                } else {
                    id sm = d && d->kind == DK_SAMP && d->samp ? (__bridge id)d->samp : dummy_samp;
                    bind_one(p, stage, 2, o->slot + k, sm, 0, NULL, 0);
                }
            }
            break;
        }
        case SRC_STATIC: bind_one(p, stage, 2, o->slot, o->samp ? (__bridge id)o->samp : dummy_samp, 0, NULL, 0); break;
        case SRC_UTABLE: case SRC_HEAP: {
            dh12* h = NULL;
            uint64_t idx = 0;
            if (o->src == SRC_HEAP) h = p->heaps[o->kind == 2 ? 1 : 0];
            else {
                uint64_t base = p->p[gi][o->param];
                h = base ? hmap_find(base) : NULL;
                if (h) idx = (base - (uint64_t)h->mem) / sizeof(desc12) + o->idx;
            }
            if (h && h->ids && idx < h->d.NumDescriptors) bind_one(p, stage, 0, o->slot, o->kind == 0 ? h->addrs : h->ids, idx * 8, NULL, 0);
            else bind_one(p, stage, 0, o->slot, zero_buf, 0, NULL, 0);
            break;
        }
        default:
            if (o->kind == 0) bind_one(p, stage, 0, o->slot, zero_buf, 0, NULL, 0);
            else if (o->kind == 1) bind_one(p, stage, 1, o->slot, dummy_for(o->rtype), 0, NULL, 0);
            else bind_one(p, stage, 2, o->slot, dummy_samp, 0, NULL, 0);
        }
    }
}

static void bind_vbs(rp12* p, pso12* s, id<MTLRenderCommandEncoder> e) {
    for (int i = 0; i < 16; i++) {
        if (!(s->vb_mask & (1u << i))) continue;
        uint64_t off = 0;
        r12* r = va_find(p->vb[i].va, &off);
        if (r && r->buf) [e setVertexBuffer:r->buf offset:off attributeStride:p->vb[i].stride atIndex:Y0_VB12_FIRST + i];
        else [e setVertexBuffer:zero_buf offset:0 attributeStride:p->vb[i].stride atIndex:Y0_VB12_FIRST + i];
    }
    [e setVertexBuffer:zero_buf offset:0 atIndex:30];
}
static int prepare_draw(rp12* p) {
    pso12* s = p->pso;
    if (!s || s->compute || !s->rps) return 0;
    id<MTLRenderCommandEncoder> e = render_enc(p);
    if (!p->prof_sh) p->prof_sh = s->sh;
    p->prof_n++;
    if (p->re_pso != s) {
        [e setRenderPipelineState:s->rps];
        if (s->dss) [e setDepthStencilState:s->dss];
        [e setCullMode:s->cull];
        [e setFrontFacingWinding:s->wind];
        [e setTriangleFillMode:s->fill];
        [e setDepthClipMode:s->clip];
        [e setDepthBias:s->bias slopeScale:s->slope clamp:s->clamp];
        [e setStencilReferenceValue:p->stencil];
        [e setBlendColorRed:p->bf[0] green:p->bf[1] blue:p->bf[2] alpha:p->bf[3]];
        p->re_pso = s;
    }
    if (p->re_vp_dirty) {
        MTLViewport v[16];
        int n = p->nvp ? p->nvp : 1;
        for (int i = 0; i < n; i++) {
            if (p->nvp) v[i] = (MTLViewport){ p->vp[i].TopLeftX, p->vp[i].TopLeftY, p->vp[i].Width, p->vp[i].Height, p->vp[i].MinDepth, p->vp[i].MaxDepth };
            else v[i] = (MTLViewport){ 0, 0, p->tw, p->th, 0, 1 };
        }
        [e setViewports:v count:(NSUInteger)n];
        MTLScissorRect sc[16];
        int ns = p->nsc ? p->nsc : 1;
        for (int i = 0; i < ns; i++) {
            int32_t l = p->nsc ? p->sc[i].left : 0, t = p->nsc ? p->sc[i].top : 0, r = p->nsc ? p->sc[i].right : (int32_t)p->tw, b = p->nsc ? p->sc[i].bottom : (int32_t)p->th;
            if (l < 0) l = 0;
            if (t < 0) t = 0;
            if (r > (int32_t)p->tw) r = (int32_t)p->tw;
            if (b > (int32_t)p->th) b = (int32_t)p->th;
            if (r < l) r = l;
            if (b < t) b = t;
            sc[i] = (MTLScissorRect){ (NSUInteger)l, (NSUInteger)t, (NSUInteger)(r - l), (NSUInteger)(b - t) };
            if (!sc[i].width || !sc[i].height) return 0;
        }
        [e setScissorRects:sc count:(NSUInteger)ns];
        p->re_vp_dirty = 0;
    }
    bind_ops(p, s, s->gs_cps ? 3 : s->hs_cps ? 5 : 0);
    if (!s->gs_cps && !s->hs_cps) bind_vbs(p, s, e);
    return 1;
}
static int prim(uint32_t t, MTLPrimitiveType* out) {
    switch (t) {
    case 1: *out = MTLPrimitiveTypePoint; return 1;
    case 2: *out = MTLPrimitiveTypeLine; return 1;
    case 3: *out = MTLPrimitiveTypeLineStrip; return 1;
    case 4: *out = MTLPrimitiveTypeTriangle; return 1;
    case 5: *out = MTLPrimitiveTypeTriangleStrip; return 1;
    }
    return 0;
}
static int prepare_dispatch(rp12* p) {
    pso12* s = p->pso;
    if (!s || !s->compute || !s->cps) return 0;
    if (prof12 > 0 && p->ce && p->prof_n) end_enc(p);
    id<MTLComputeCommandEncoder> e = comp_enc(p);
    if (!p->prof_sh) p->prof_sh = s->sh;
    p->prof_n++;
    if (p->ce_pso != s) { [e setComputePipelineState:s->cps]; p->ce_pso = s; }
    bind_ops(p, s, 1);
    return 1;
}

static id util_pipeline(NSString* key, id (^make)(void)) {
    pthread_mutex_lock(&cache_lk);
    id v = util_pso[key];
    if (!v) { v = make(); if (v) util_pso[key] = v; }
    pthread_mutex_unlock(&cache_lk);
    return v;
}
static id<MTLRenderPipelineState> rect_pso(MTLPixelFormat pf, NSUInteger samples, int depth, int stencil) {
    NSString* key = [NSString stringWithFormat:@"rect/%lu/%lu/%d%d", (unsigned long)pf, (unsigned long)samples, depth, stencil];
    return util_pipeline(key, ^id {
        MTLRenderPipelineDescriptor* d = [MTLRenderPipelineDescriptor new];
        d.vertexFunction = [util_lib newFunctionWithName:@"y0_fs_tri"];
        if (!depth) { d.fragmentFunction = [util_lib newFunctionWithName:@"y0_const_color"]; d.colorAttachments[0].pixelFormat = pf; }
        else { d.fragmentFunction = [util_lib newFunctionWithName:@"y0_const_depth"]; d.depthAttachmentPixelFormat = pf; if (stencil) d.stencilAttachmentPixelFormat = pf; }
        d.rasterSampleCount = samples;
        return [dev newRenderPipelineStateWithDescriptor:d error:nil];
    });
}
static void clear_rtv(rp12* p, const desc12* d, const float* color, uint32_t n, const D3D12_RECT* rects) {
    if (!d || d->kind != DK_RTV || !d->tex) return;
    end_enc(p);
    MTLRenderPassDescriptor* rd = [MTLRenderPassDescriptor renderPassDescriptor];
    attach_color(rd.colorAttachments[0], d);
    rd.colorAttachments[0].loadAction = n ? MTLLoadActionLoad : MTLLoadActionClear;
    rd.colorAttachments[0].clearColor = MTLClearColorMake(color[0], color[1], color[2], color[3]);
    rd.colorAttachments[0].storeAction = MTLStoreActionStore;
    if (d->nslices > 1) rd.renderTargetArrayLength = d->nslices;
    id<MTLRenderCommandEncoder> e = new_render(p, rd);
    if (n) {
        id<MTLTexture> t = (__bridge id<MTLTexture>)d->tex;
        id<MTLRenderPipelineState> ps = rect_pso(t.pixelFormat, t.sampleCount, 0, 0);
        uint32_t tw = (uint32_t)t.width >> d->level, th = (uint32_t)t.height >> d->level;
        if (ps) {
            [e setRenderPipelineState:ps];
            [e setFragmentBytes:color length:16 atIndex:0];
            for (uint32_t i = 0; i < n; i++) {
                int32_t l = rects[i].left < 0 ? 0 : rects[i].left, tp = rects[i].top < 0 ? 0 : rects[i].top;
                int32_t r = rects[i].right > (int32_t)tw ? (int32_t)tw : rects[i].right, b = rects[i].bottom > (int32_t)th ? (int32_t)th : rects[i].bottom;
                if (r <= l || b <= tp) continue;
                [e setScissorRect:(MTLScissorRect){ (NSUInteger)l, (NSUInteger)tp, (NSUInteger)(r - l), (NSUInteger)(b - tp) }];
                [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            }
        }
    }
    end_render(p, e);
}
static void clear_dsv(rp12* p, const desc12* d, uint32_t flags, float depth, uint8_t stencil, uint32_t n, const D3D12_RECT* rects) {
    if (!d || d->kind != DK_DSV || !d->tex) return;
    end_enc(p);
    id<MTLTexture> t = (__bridge id<MTLTexture>)d->tex;
    int st = has_stencil(t.pixelFormat);
    MTLRenderPassDescriptor* rd = [MTLRenderPassDescriptor renderPassDescriptor];
    rd.depthAttachment.texture = t;
    rd.depthAttachment.level = d->level;
    rd.depthAttachment.slice = d->slice;
    rd.depthAttachment.loadAction = ((flags & 1) && !n) ? MTLLoadActionClear : MTLLoadActionLoad;
    rd.depthAttachment.clearDepth = depth;
    rd.depthAttachment.storeAction = MTLStoreActionStore;
    if (st) {
        rd.stencilAttachment.texture = t;
        rd.stencilAttachment.level = d->level;
        rd.stencilAttachment.slice = d->slice;
        rd.stencilAttachment.loadAction = ((flags & 2) && !n) ? MTLLoadActionClear : MTLLoadActionLoad;
        rd.stencilAttachment.clearStencil = stencil;
        rd.stencilAttachment.storeAction = MTLStoreActionStore;
    }
    if (d->nslices > 1) rd.renderTargetArrayLength = d->nslices;
    id<MTLRenderCommandEncoder> e = new_render(p, rd);
    id<MTLRenderPipelineState> ps = n ? rect_pso(t.pixelFormat, t.sampleCount, 1, st) : nil;
    if (ps) {
        static id<MTLDepthStencilState> dss[4];
        uint32_t k = flags & 3;
        @synchronized(util_lib) {
            if (!dss[k]) {
                MTLDepthStencilDescriptor* dd = [MTLDepthStencilDescriptor new];
                dd.depthCompareFunction = MTLCompareFunctionAlways;
                dd.depthWriteEnabled = (k & 1) != 0;
                MTLStencilDescriptor* sd = [MTLStencilDescriptor new];
                sd.stencilCompareFunction = MTLCompareFunctionAlways;
                sd.depthStencilPassOperation = MTLStencilOperationReplace;
                sd.writeMask = (k & 2) ? 0xff : 0;
                dd.frontFaceStencil = dd.backFaceStencil = sd;
                dss[k] = [dev newDepthStencilStateWithDescriptor:dd];
            }
        }
        float v[4] = { depth, 0, 0, 0 };
        uint32_t tw = (uint32_t)t.width >> d->level, th = (uint32_t)t.height >> d->level;
        [e setRenderPipelineState:ps];
        [e setDepthStencilState:dss[k]];
        [e setStencilReferenceValue:stencil];
        [e setFragmentBytes:v length:16 atIndex:0];
        for (uint32_t i = 0; i < n; i++) {
            int32_t l = rects[i].left < 0 ? 0 : rects[i].left, tp = rects[i].top < 0 ? 0 : rects[i].top;
            int32_t r = rects[i].right > (int32_t)tw ? (int32_t)tw : rects[i].right, b = rects[i].bottom > (int32_t)th ? (int32_t)th : rects[i].bottom;
            if (r <= l || b <= tp) continue;
            [e setScissorRect:(MTLScissorRect){ (NSUInteger)l, (NSUInteger)tp, (NSUInteger)(r - l), (NSUInteger)(b - tp) }];
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        }
    }
    end_render(p, e);
}

static NSString* const util_src = @"#include <metal_stdlib>\n"
    "using namespace metal;\n"
    "struct V { float4 p [[position]]; };\n"
    "vertex V y0_fs_tri(uint id [[vertex_id]]) { V o; float2 uv = float2((id << 1) & 2, id & 2); o.p = float4(uv * float2(2, -2) + float2(-1, 1), 0, 1); return o; }\n"
    "fragment float4 y0_const_color(constant float4& c [[buffer(0)]]) { return c; }\n"
    "struct D { float d [[depth(any)]]; };\n"
    "fragment D y0_const_depth(constant float4& c [[buffer(0)]]) { D o; o.d = c.x; return o; }\n"
    "fragment float4 y0_present(V i [[stage_in]], texture2d<float> t [[texture(0)]], constant float2& sz [[buffer(0)]]) { constexpr sampler s(filter::linear); return t.sample(s, i.p.xy / sz); }\n"
    "kernel void y0_icopy(device const uint* src [[buffer(0)]], device const uint* cnt [[buffer(1)]], device uint* dst [[buffer(2)]], constant uint4& prm [[buffer(3)]], uint i [[thread_position_in_grid]]) {\n"
    "  if (i >= prm.z) return; uint n = cnt ? min(cnt[0], prm.z) : prm.z;\n"
    "  for (uint k = 0; k < prm.y; k++) dst[i * prm.y + k] = i < n ? src[i * prm.x + k] : 0; }\n"
    "kernel void y0_gsprim(device const uchar* ib [[buffer(0)]], device uint* out [[buffer(1)]], constant uint4& a [[buffer(2)]], constant uint4& b [[buffer(3)]], uint i [[thread_position_in_grid]]) {\n"
    "  if (i >= a.x * a.y) return; uint p = i / a.y, j = i % a.y;\n"
    "  uint k = a.z == 0 ? i : a.z == 1 ? p + j : p + (((p & 1) != 0 && j < 2) ? 1 - j : j);\n"
    "  uint v = b.x == 2 ? uint(((device const ushort*)ib)[a.w + k]) : b.x == 4 ? ((device const uint*)ib)[a.w + k] : k;\n"
    "  out[i] = min(v, b.y - 1); }\n"
    "kernel void y0_qbin(device const ulong* s [[buffer(0)]], device ulong* d [[buffer(1)]], uint i [[thread_position_in_grid]]) { d[i] = s[i] != 0 ? 1 : 0; }\n"
    "kernel void y0_clear_f2(texture2d<float, access::write> t [[texture(0)]], constant float4& v [[buffer(0)]], constant uint4& r [[buffer(1)]], uint2 g [[thread_position_in_grid]]) { uint2 q = g + r.xy; if (q.x < r.z && q.y < r.w) t.write(v, q); }\n"
    "kernel void y0_clear_u2(texture2d<uint, access::write> t [[texture(0)]], constant uint4& v [[buffer(0)]], constant uint4& r [[buffer(1)]], uint2 g [[thread_position_in_grid]]) { uint2 q = g + r.xy; if (q.x < r.z && q.y < r.w) t.write(v, q); }\n"
    "kernel void y0_clear_fa(texture2d_array<float, access::write> t [[texture(0)]], constant float4& v [[buffer(0)]], constant uint4& r [[buffer(1)]], uint3 g [[thread_position_in_grid]]) { uint2 q = g.xy + r.xy; if (q.x < r.z && q.y < r.w && g.z < t.get_array_size()) t.write(v, q, g.z); }\n"
    "kernel void y0_clear_ua(texture2d_array<uint, access::write> t [[texture(0)]], constant uint4& v [[buffer(0)]], constant uint4& r [[buffer(1)]], uint3 g [[thread_position_in_grid]]) { uint2 q = g.xy + r.xy; if (q.x < r.z && q.y < r.w && g.z < t.get_array_size()) t.write(v, q, g.z); }\n"
    "kernel void y0_clear_f3(texture3d<float, access::write> t [[texture(0)]], constant float4& v [[buffer(0)]], constant uint4& r [[buffer(1)]], uint3 g [[thread_position_in_grid]]) { if (g.x < t.get_width() && g.y < t.get_height() && g.z < t.get_depth()) t.write(v, g); }\n"
    "kernel void y0_clear_u3(texture3d<uint, access::write> t [[texture(0)]], constant uint4& v [[buffer(0)]], constant uint4& r [[buffer(1)]], uint3 g [[thread_position_in_grid]]) { if (g.x < t.get_width() && g.y < t.get_height() && g.z < t.get_depth()) t.write(v, g); }\n"
    "kernel void y0_clear_fb(texture_buffer<float, access::write> t [[texture(0)]], constant float4& v [[buffer(0)]], constant uint4& r [[buffer(1)]], uint g [[thread_position_in_grid]]) { if (g < t.get_width()) t.write(v, g); }\n"
    "kernel void y0_clear_ub(texture_buffer<uint, access::write> t [[texture(0)]], constant uint4& v [[buffer(0)]], constant uint4& r [[buffer(1)]], uint g [[thread_position_in_grid]]) { if (g < t.get_width()) t.write(v, g); }\n";

static id<MTLComputePipelineState> util_kernel(NSString* name) {
    return util_pipeline(name, ^id { return [dev newComputePipelineStateWithFunction:[util_lib newFunctionWithName:name] error:nil]; });
}
static int pf_is_int(MTLPixelFormat f) {
    switch (f) {
    case MTLPixelFormatR8Uint: case MTLPixelFormatR8Sint: case MTLPixelFormatR16Uint: case MTLPixelFormatR16Sint: case MTLPixelFormatR32Uint: case MTLPixelFormatR32Sint:
    case MTLPixelFormatRG8Uint: case MTLPixelFormatRG8Sint: case MTLPixelFormatRG16Uint: case MTLPixelFormatRG16Sint: case MTLPixelFormatRG32Uint: case MTLPixelFormatRG32Sint:
    case MTLPixelFormatRGBA8Uint: case MTLPixelFormatRGBA8Sint: case MTLPixelFormatRGBA16Uint: case MTLPixelFormatRGBA16Sint: case MTLPixelFormatRGBA32Uint:
    case MTLPixelFormatRGBA32Sint: case MTLPixelFormatRGB10A2Uint: return 1;
    default: return 0;
    }
}
static void clear_uav(rp12* p, const desc12* d, const void* vals, int is_float, uint32_t n, const D3D12_RECT* rects) {
    if (!d || d->kind != DK_UAV || !d->tex) return;
    id<MTLTexture> t = (__bridge id<MTLTexture>)d->tex;
    int ints = pf_is_int(t.pixelFormat);
    char k = t.textureType == MTLTextureTypeTextureBuffer ? 'b' : t.textureType == MTLTextureType2DArray ? 'a' : t.textureType == MTLTextureType3D ? '3' : '2';
    id<MTLComputePipelineState> ps = util_kernel([NSString stringWithFormat:@"y0_clear_%c%c", ints ? 'u' : 'f', k]);
    if (!ps) return;
    uint32_t v[4];
    memcpy(v, vals, 16);
    if (ints && is_float) for (int i = 0; i < 4; i++) { float f; memcpy(&f, &v[i], 4); v[i] = (uint32_t)f; }
    id<MTLComputeCommandEncoder> e = comp_enc(p);
    p->ce_pso = NULL;
    [e setComputePipelineState:ps];
    [e setTexture:t atIndex:0];
    [e setBytes:v length:16 atIndex:0];
    uint32_t w = (uint32_t)t.width, h = (uint32_t)t.height, dd = (uint32_t)(k == 'a' ? t.arrayLength : k == '3' ? t.depth : 1);
    uint32_t nr = n ? n : 1;
    for (uint32_t i = 0; i < nr; i++) {
        uint32_t r[4] = { 0, 0, w, h };
        if (n) { r[0] = (uint32_t)(rects[i].left < 0 ? 0 : rects[i].left); r[1] = (uint32_t)(rects[i].top < 0 ? 0 : rects[i].top); r[2] = (uint32_t)rects[i].right < w ? (uint32_t)rects[i].right : w; r[3] = (uint32_t)rects[i].bottom < h ? (uint32_t)rects[i].bottom : h; }
        if (r[2] <= r[0] || r[3] <= r[1]) continue;
        [e setBytes:r length:16 atIndex:1];
        if (k == 'b') [e dispatchThreads:MTLSizeMake(w, 1, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
        else [e dispatchThreads:MTLSizeMake(r[2] - r[0], r[3] - r[1], dd) threadsPerThreadgroup:MTLSizeMake(8, 8, 1)];
    }
}

static void sub_split(const r12* r, uint32_t sub, uint32_t* mip, uint32_t* slice, uint32_t* plane) {
    uint32_t m = r->mips ? r->mips : 1, l = r->layers ? r->layers : 1;
    *mip = sub % m;
    *slice = (sub / m) % l;
    *plane = sub / (m * l);
}
static int fmt_block(uint32_t f, uint32_t* bw, uint32_t* bytes) {
    uint32_t b = y0_block_bytes(f);
    if (b) { *bw = 4; *bytes = b; return 1; }
    *bw = 1;
    *bytes = y0_pixel_bytes(f);
    return 0;
}
static void copy_texture_region(rp12* p, const D3D12_TEXTURE_COPY_LOCATION* dst, uint32_t dx, uint32_t dy, uint32_t dz, const D3D12_TEXTURE_COPY_LOCATION* src, const D3D12_BOX* box, int has_box, com_obj* dres, com_obj* sres) {
    r12* dr = dres ? dres->host : NULL;
    r12* sr = sres ? sres->host : NULL;
    if (!dr || !sr) return;
    id<MTLBlitCommandEncoder> e = blit_enc(p);
    if (src->Type == D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT && dst->Type == D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX) {
        if (!sr->buf || !dr->tex) return;
        const D3D12_SUBRESOURCE_FOOTPRINT* f = &src->PlacedFootprint.Footprint;
        uint32_t mip, slice, plane;
        sub_split(dr, dst->SubresourceIndex, &mip, &slice, &plane);
        uint32_t bw, bb;
        fmt_block(f->Format ? f->Format : dr->d.Format, &bw, &bb);
        uint32_t x0 = has_box ? box->left : 0, y0 = has_box ? box->top : 0, z0 = has_box ? box->front : 0;
        uint32_t w = has_box ? box->right - box->left : f->Width, h = has_box ? box->bottom - box->top : f->Height, d = has_box ? box->back - box->front : f->Depth;
        uint32_t mw = (uint32_t)(dr->tex.width >> mip), mh = (uint32_t)(dr->tex.height >> mip), md = dr->tex.textureType == MTLTextureType3D ? (uint32_t)(dr->tex.depth >> mip) : 1;
        if (!mw) mw = 1;
        if (!mh) mh = 1;
        if (!md) md = 1;
        if (dx + w > mw) w = mw > dx ? mw - dx : 0;
        if (dy + h > mh) h = mh > dy ? mh - dy : 0;
        if (dz + d > md) d = md > dz ? md - dz : 0;
        if (!w || !h || !d) return;
        uint32_t rows = (f->Height + bw - 1) / bw;
        uint64_t off = src->PlacedFootprint.Offset + (uint64_t)z0 * f->RowPitch * rows + (uint64_t)(y0 / bw) * f->RowPitch + (uint64_t)(x0 / bw) * bb;
        MTLBlitOption opt = MTLBlitOptionNone;
        if (has_stencil(dr->tex.pixelFormat)) opt = plane ? MTLBlitOptionStencilFromDepthStencil : MTLBlitOptionDepthFromDepthStencil;
        [e copyFromBuffer:sr->buf sourceOffset:off sourceBytesPerRow:f->RowPitch sourceBytesPerImage:(uint64_t)f->RowPitch * rows sourceSize:MTLSizeMake(w, h, d)
                toTexture:dr->tex destinationSlice:dr->tex.textureType == MTLTextureType3D ? 0 : slice destinationLevel:mip destinationOrigin:MTLOriginMake(dx, dy, dz) options:opt];
        return;
    }
    if (src->Type == D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX && dst->Type == D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT) {
        if (!sr->tex || !dr->buf) return;
        const D3D12_SUBRESOURCE_FOOTPRINT* f = &dst->PlacedFootprint.Footprint;
        uint32_t mip, slice, plane;
        sub_split(sr, src->SubresourceIndex, &mip, &slice, &plane);
        uint32_t bw, bb;
        fmt_block(f->Format ? f->Format : sr->d.Format, &bw, &bb);
        uint32_t mw = (uint32_t)(sr->tex.width >> mip), mh = (uint32_t)(sr->tex.height >> mip), md = sr->tex.textureType == MTLTextureType3D ? (uint32_t)(sr->tex.depth >> mip) : 1;
        if (!mw) mw = 1;
        if (!mh) mh = 1;
        if (!md) md = 1;
        uint32_t x0 = has_box ? box->left : 0, y0 = has_box ? box->top : 0, z0 = has_box ? box->front : 0;
        uint32_t w = has_box ? box->right - box->left : mw, h = has_box ? box->bottom - box->top : mh, d = has_box ? box->back - box->front : md;
        if (w > f->Width) w = f->Width;
        if (h > f->Height) h = f->Height;
        if (x0 + w > mw) w = mw > x0 ? mw - x0 : 0;
        if (y0 + h > mh) h = mh > y0 ? mh - y0 : 0;
        if (z0 + d > md) d = md > z0 ? md - z0 : 0;
        if (!w || !h || !d) return;
        uint32_t rows = (f->Height + bw - 1) / bw;
        uint64_t off = dst->PlacedFootprint.Offset + (uint64_t)dz * f->RowPitch * rows + (uint64_t)(dy / bw) * f->RowPitch + (uint64_t)(dx / bw) * bb;
        MTLBlitOption opt = MTLBlitOptionNone;
        if (has_stencil(sr->tex.pixelFormat)) opt = plane ? MTLBlitOptionStencilFromDepthStencil : MTLBlitOptionDepthFromDepthStencil;
        [e copyFromTexture:sr->tex sourceSlice:sr->tex.textureType == MTLTextureType3D ? 0 : slice sourceLevel:mip sourceOrigin:MTLOriginMake(x0, y0, z0) sourceSize:MTLSizeMake(w, h, d)
                  toBuffer:dr->buf destinationOffset:off destinationBytesPerRow:f->RowPitch destinationBytesPerImage:(uint64_t)f->RowPitch * rows options:opt];
        return;
    }
    if (src->Type == D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX && dst->Type == D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX) {
        if (!sr->tex || !dr->tex) return;
        uint32_t sm, ss, sp, dm, ds, dp;
        sub_split(sr, src->SubresourceIndex, &sm, &ss, &sp);
        sub_split(dr, dst->SubresourceIndex, &dm, &ds, &dp);
        uint32_t mw = (uint32_t)(sr->tex.width >> sm), mh = (uint32_t)(sr->tex.height >> sm), md = sr->tex.textureType == MTLTextureType3D ? (uint32_t)(sr->tex.depth >> sm) : 1;
        if (!mw) mw = 1;
        if (!mh) mh = 1;
        if (!md) md = 1;
        uint32_t x0 = has_box ? box->left : 0, y0 = has_box ? box->top : 0, z0 = has_box ? box->front : 0;
        uint32_t w = has_box ? box->right - box->left : mw, h = has_box ? box->bottom - box->top : mh, d = has_box ? box->back - box->front : md;
        uint32_t dw = (uint32_t)(dr->tex.width >> dm), dh = (uint32_t)(dr->tex.height >> dm);
        if (!dw) dw = 1;
        if (!dh) dh = 1;
        if (dx + w > dw) w = dw > dx ? dw - dx : 0;
        if (dy + h > dh) h = dh > dy ? dh - dy : 0;
        if (!w || !h || !d) return;
        if (sr->tex.sampleCount != dr->tex.sampleCount) return;
        [e copyFromTexture:sr->tex sourceSlice:sr->tex.textureType == MTLTextureType3D ? 0 : ss sourceLevel:sm sourceOrigin:MTLOriginMake(x0, y0, z0) sourceSize:MTLSizeMake(w, h, d)
                 toTexture:dr->tex destinationSlice:dr->tex.textureType == MTLTextureType3D ? 0 : ds destinationLevel:dm destinationOrigin:MTLOriginMake(dx, dy, dz)];
    }
}

typedef struct q12 {
    id<MTLCommandQueue> q;
    id<MTLFence> fence;
    D3D12_COMMAND_QUEUE_DESC d;
    pthread_mutex_t lk;
} q12;
typedef struct f12 { id<MTLSharedEvent> ev; } f12;
static uint64_t fence_value(f12* f) { return f->ev.signaledValue; }

typedef struct qh12 { uint32_t type, count; uint64_t* vals; id<MTLBuffer> vis; } qh12;
typedef struct sig12 { uint32_t stride, nargs; D3D12_INDIRECT_ARGUMENT_DESC args[16]; } sig12;
typedef struct heap12 { D3D12_HEAP_DESC d; id<MTLHeap> mh; } heap12;
typedef struct blob12 { void* p; size_t n; } blob12;
typedef struct rsd12 { struct vkd3d_shader_versioned_root_signature_desc d; } rsd12;

static const com_class cls_res, cls_queue, cls_alloc, cls_list, cls_fence, cls_dheap, cls_rsig, cls_pso, cls_qheap, cls_csig, cls_heap, cls_blob, cls_rsd, cls_rsd0, cls_swap;

static void replay(cl12* l, rp12* p) {
    for (op12 op in l->ops) op(p);
}
static void rp_init(rp12* p) {
    memset(p->p, 0, sizeof p->p);
    p->pso = NULL;
    p->rs[0] = p->rs[1] = NULL;
    p->nrt = 0;
    p->has_ds = 0;
    p->nvp = p->nsc = 0;
    p->topo = 0;
    p->stencil = 0;
    for (int i = 0; i < 4; i++) p->bf[i] = 1;
    memset(p->vb, 0, sizeof p->vb);
    memset(&p->ib, 0, sizeof p->ib);
    p->vis = nil;
    p->heaps[0] = p->heaps[1] = NULL;
}

#define REC(l, ...) do { const char* _fn = __func__; [(l)->ops addObject:[(op12)^(rp12* p) { prof_op = _fn; __VA_ARGS__ } copy]]; } while (0)
static cl12* LST(y0_ctx* c) { return (cl12*)com_this(c)->host; }
static com_obj* O(uint64_t p) { return (com_obj*)p; }
static r12* RS(uint64_t p) { return p ? (r12*)((com_obj*)p)->host : NULL; }

M(cl_Close) { LST(c)->open = 0; RET(c, HR_OK); }
M(cl_Reset) {
    cl12* l = LST(c);
    [l->ops removeAllObjects];
    l->open = 1;
    com_obj* ps = O(c->r8);
    if (ps) { pso12* s = ps->host; REC(l, { p->pso = s; }); }
    RET(c, HR_OK);
}
M(cl_ClearState) {
    cl12* l = LST(c);
    com_obj* ps = O(c->rdx);
    pso12* s = ps ? ps->host : NULL;
    REC(l, { end_enc(p); rp_init(p); p->pso = s; });
    RET(c, 0);
}
M(cl_GetType) { RET(c, LST(c)->type); }
static void gs_draw(rp12* p, int indexed, uint32_t count, uint32_t first, int32_t base, uint32_t ninst, uint32_t first_inst) {
    pso12* s = p->pso;
    int tess = s->hs_cps != nil;
    const y0_spvx_info* gi = tess ? &s->hxi : &s->gxi;
    uint32_t nin = (uint32_t)gi->nin, t = p->topo;
    uint32_t mode = !tess && (t == 3 || t == 5) ? (t == 3 ? 1 : 2) : 0;
    uint32_t want = tess ? (t > 32 && t <= 64 ? t - 32 : 0) : t == 1 ? 1 : t == 2 || t == 3 ? 2 : t == 4 || t == 5 ? 3 : t == 10 ? 4 : t == 12 ? 6 : 0;
    if (!nin || want != nin || !s->cap_rps || (tess && gi->domain == 3)) return;
    uint32_t np = mode ? (count >= nin ? count - nin + 1 : 0) : count / nin;
    if (!np) return;
    uint32_t isz = 0, ncap = count, capbase = first;
    uint64_t ioff = 0;
    r12* ib = NULL;
    if (indexed) {
        ib = va_find(p->ib.va, &ioff);
        if (!ib || !ib->buf) return;
        isz = p->ib.fmt == 57 ? 2 : 4;
        ncap = 65536;
        if (isz == 4)
            for (int i = 0; i < 16; i++)
                if ((s->vb_mask & (1u << i)) && p->vb[i].stride && p->vb[i].size / p->vb[i].stride > ncap) ncap = p->vb[i].size / p->vb[i].stride;
        capbase = (uint32_t)base;
    }
    uint32_t vstride = (uint32_t)(s->vxi.stride ? s->vxi.stride : 1), ostride = (uint32_t)(gi->stride ? gi->stride : 1), gin = (uint32_t)(gi->ninst ? gi->ninst : 1);
    uint32_t nout = np * gin * (uint32_t)gi->maxout, nidx = tess ? 1 : np * gin * (uint32_t)gi->idx_per_prim, nv = np * nin;
    id<MTLComputePipelineState> kp = util_kernel(@"y0_gsprim");
    id<MTLBuffer> verts = [dev newBufferWithLength:(NSUInteger)nv * 4 options:MTLResourceStorageModePrivate];
    if (!kp || !verts) return;
    id<MTLComputeCommandEncoder> ce = comp_enc(p);
    p->ce_pso = NULL;
    [ce setComputePipelineState:kp];
    if (ib) [ce setBuffer:ib->buf offset:ioff atIndex:0]; else [ce setBuffer:zero_buf offset:0 atIndex:0];
    [ce setBuffer:verts offset:0 atIndex:1];
    uint32_t a[4] = { np, nin, mode, indexed ? first : 0 }, b[4] = { isz, ncap, 0, 0 };
    [ce setBytes:a length:16 atIndex:2];
    [ce setBytes:b length:16 atIndex:3];
    [ce dispatchThreads:MTLSizeMake(nv, 1, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
    MTLPrimitiveType ptype = gi->out_topo == 1 ? MTLPrimitiveTypePoint : gi->out_topo == 2 ? MTLPrimitiveTypeLine : MTLPrimitiveTypeTriangle;
    for (uint32_t ii = 0; ii < ninst; ii++) {
        id<MTLBuffer> cap = [dev newBufferWithLength:(NSUInteger)ncap * vstride * 16 options:MTLResourceStorageModePrivate];
        id<MTLBuffer> outb = [dev newBufferWithLength:(NSUInteger)(nout + 1) * ostride * 16 options:MTLResourceStorageModeShared];
        id<MTLBuffer> idxb = [dev newBufferWithLength:(NSUInteger)(nidx ? nidx : 1) * 4 options:MTLResourceStorageModeShared];
        if (!cap || !outb || !idxb) return;
        float dead[4] = { 2, 2, 2, 1 };
        memcpy((uint8_t*)outb.contents + (NSUInteger)nout * ostride * 16, dead, 16);
        uint32_t* ip = idxb.contents;
        for (uint32_t k = 0; k < nidx && !tess; k++) ip[k] = nout;
        end_enc(p);
        MTLRenderPassDescriptor* rd = [MTLRenderPassDescriptor renderPassDescriptor];
        rd.renderTargetWidth = 1;
        rd.renderTargetHeight = 1;
        rd.defaultRasterSampleCount = 1;
        p->re = new_render(p, rd);
        [p->re setRenderPipelineState:s->cap_rps];
        bind_ops(p, s, 4);
        bind_vbs(p, s, p->re);
        uint32_t cp[3] = { capbase, vstride, first_inst };
        [p->re setVertexBuffer:cap offset:0 atIndex:13];
        [p->re setVertexBuffer:[dev newBufferWithBytes:cp length:sizeof cp options:MTLResourceStorageModeShared] offset:0 atIndex:12];
        [p->re drawIndexedPrimitives:MTLPrimitiveTypePoint indexCount:nv indexType:MTLIndexTypeUInt32 indexBuffer:verts indexBufferOffset:0 instanceCount:1 baseVertex:(NSInteger)(int32_t)capbase baseInstance:first_inst + ii];
        end_enc(p);
        ce = comp_enc(p);
        p->ce_pso = NULL;
        if (tess) {
            uint32_t pstride = (uint32_t)(gi->pstride ? gi->pstride : 1), nw = gi->domain == 2 ? 3 : 2, ncp = (uint32_t)gi->maxout;
            id<MTLBuffer> patchb = [dev newBufferWithLength:(NSUInteger)np * pstride * 16 options:MTLResourceStorageModePrivate];
            id<MTLBuffer> facb = [dev newBufferWithLength:(NSUInteger)np * nw * 4 options:MTLResourceStorageModePrivate];
            if (!patchb || !facb) return;
            [ce setComputePipelineState:s->hs_cps];
            bind_ops(p, s, 6);
            uint32_t hp[3] = { vstride, ostride, pstride };
            [ce setBuffer:cap offset:0 atIndex:16];
            [ce setBuffer:outb offset:0 atIndex:17];
            [ce setBuffer:patchb offset:0 atIndex:18];
            [ce setBuffer:facb offset:0 atIndex:19];
            [ce setBuffer:verts offset:0 atIndex:20];
            [ce setBuffer:[dev newBufferWithBytes:hp length:sizeof hp options:MTLResourceStorageModeShared] offset:0 atIndex:21];
            [ce dispatchThreadgroups:MTLSizeMake(np, 1, 1) threadsPerThreadgroup:MTLSizeMake(ncp, 1, 1)];
            if (!prepare_draw(p)) continue;
            [p->re setVertexBuffer:outb offset:0 atIndex:29];
            [p->re setTessellationFactorBuffer:facb offset:0 instanceStride:0];
            [p->re drawPatches:ncp patchStart:0 patchCount:np patchIndexBuffer:nil patchIndexBufferOffset:0 instanceCount:1 baseInstance:0];
            continue;
        }
        [ce setComputePipelineState:s->gs_cps];
        bind_ops(p, s, 2);
        uint32_t gp[4] = { np, vstride, ostride, gin };
        [ce setBuffer:cap offset:0 atIndex:16];
        [ce setBuffer:outb offset:0 atIndex:17];
        [ce setBuffer:idxb offset:0 atIndex:18];
        [ce setBuffer:verts offset:0 atIndex:19];
        [ce setBuffer:[dev newBufferWithBytes:gp length:16 options:MTLResourceStorageModeShared] offset:0 atIndex:20];
        [ce dispatchThreadgroups:MTLSizeMake((np + 63) / 64, gin, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
        if (!nidx || !prepare_draw(p)) continue;
        [p->re setVertexBuffer:outb offset:0 atIndex:29];
        [p->re setVertexBytes:&ostride length:4 atIndex:28];
        [p->re drawIndexedPrimitives:ptype indexCount:nidx indexType:MTLIndexTypeUInt32 indexBuffer:idxb indexBufferOffset:0];
    }
}
static void do_draw(rp12* p, uint32_t vc, uint32_t ic, uint32_t sv, uint32_t si) {
    MTLPrimitiveType pt;
    if (vc && ic && p->pso && (p->pso->gs_cps || p->pso->hs_cps)) { gs_draw(p, 0, vc, sv, 0, ic, si); return; }
    if (!vc || !ic || !prim(p->topo, &pt) || !prepare_draw(p)) return;
    [p->re drawPrimitives:pt vertexStart:sv vertexCount:vc instanceCount:ic baseInstance:si];
}
static void do_draw_indexed(rp12* p, uint32_t n, uint32_t ic, uint32_t si, int32_t bv, uint32_t sinst) {
    MTLPrimitiveType pt;
    if (n && ic && p->pso && (p->pso->gs_cps || p->pso->hs_cps)) { gs_draw(p, 1, n, si, bv, ic, sinst); return; }
    if (!n || !ic || !prim(p->topo, &pt)) return;
    uint64_t off = 0;
    r12* ib = va_find(p->ib.va, &off);
    if (!ib || !ib->buf || !prepare_draw(p)) return;
    int i16 = p->ib.fmt == 57;
    [p->re drawIndexedPrimitives:pt indexCount:n indexType:i16 ? MTLIndexTypeUInt16 : MTLIndexTypeUInt32 indexBuffer:ib->buf indexBufferOffset:off + (uint64_t)si * (i16 ? 2 : 4) instanceCount:ic baseVertex:bv baseInstance:sinst];
}
static void do_dispatch(rp12* p, uint32_t x, uint32_t y, uint32_t z) {
    if (!x || !y || !z || !prepare_dispatch(p)) return;
    [p->ce dispatchThreadgroups:MTLSizeMake(x, y, z) threadsPerThreadgroup:p->pso->tg];
}
M(cl_DrawInstanced) {
    uint32_t vc = (uint32_t)c->rdx, ic = (uint32_t)c->r8, sv = (uint32_t)c->r9, si = (uint32_t)ARG(c, 4);
    REC(LST(c), { do_draw(p, vc, ic, sv, si); });
}
M(cl_DrawIndexedInstanced) {
    uint32_t n = (uint32_t)c->rdx, ic = (uint32_t)c->r8, si = (uint32_t)c->r9, sinst = (uint32_t)ARG(c, 5);
    int32_t bv = (int32_t)ARG(c, 4);
    REC(LST(c), { do_draw_indexed(p, n, ic, si, bv, sinst); });
}
M(cl_Dispatch) {
    uint32_t x = (uint32_t)c->rdx, y = (uint32_t)c->r8, z = (uint32_t)c->r9;
    REC(LST(c), { do_dispatch(p, x, y, z); });
}
M(cl_CopyBufferRegion) {
    r12* d = RS(c->rdx);
    r12* s = RS(c->r9);
    uint64_t doff = c->r8, soff = ARG(c, 4), n = ARG(c, 5);
    REC(LST(c), {
        if (!d || !s || !d->buf || !s->buf || !n) return;
        [blit_enc(p) copyFromBuffer:s->buf sourceOffset:soff toBuffer:d->buf destinationOffset:doff size:n];
    });
}
M(cl_CopyResource) {
    r12* d = RS(c->rdx);
    r12* s = RS(c->r8);
    REC(LST(c), {
        if (!d || !s) return;
        id<MTLBlitCommandEncoder> e = blit_enc(p);
        if (d->buf && s->buf) [e copyFromBuffer:s->buf sourceOffset:0 toBuffer:d->buf destinationOffset:0 size:d->size < s->size ? d->size : s->size];
        else if (d->tex && s->tex && d->tex.sampleCount == s->tex.sampleCount) {
            if (d->tex.width == s->tex.width && d->tex.height == s->tex.height && d->tex.depth == s->tex.depth && d->tex.mipmapLevelCount == s->tex.mipmapLevelCount && d->tex.arrayLength == s->tex.arrayLength && d->tex.pixelFormat == s->tex.pixelFormat)
                [e copyFromTexture:s->tex toTexture:d->tex];
            else for (uint32_t sl = 0; sl < d->layers && sl < s->layers; sl++)
                for (uint32_t m = 0; m < d->mips && m < s->mips; m++) {
                    NSUInteger w = MAX(1, s->tex.width >> m), h = MAX(1, s->tex.height >> m), dd = s->tex.textureType == MTLTextureType3D ? MAX(1, s->tex.depth >> m) : 1;
                    [e copyFromTexture:s->tex sourceSlice:sl sourceLevel:m sourceOrigin:MTLOriginMake(0, 0, 0) sourceSize:MTLSizeMake(w, h, dd) toTexture:d->tex destinationSlice:sl destinationLevel:m destinationOrigin:MTLOriginMake(0, 0, 0)];
                }
        }
    });
}
M(cl_CopyTextureRegion) {
    const D3D12_TEXTURE_COPY_LOCATION* dl = (const D3D12_TEXTURE_COPY_LOCATION*)c->rdx;
    const D3D12_TEXTURE_COPY_LOCATION* sl = (const D3D12_TEXTURE_COPY_LOCATION*)ARG(c, 5);
    const D3D12_BOX* bx = (const D3D12_BOX*)ARG(c, 6);
    if (!dl || !sl) return;
    D3D12_TEXTURE_COPY_LOCATION d = *dl, s = *sl;
    D3D12_BOX b = { 0 };
    int hb = bx != NULL;
    if (hb) b = *bx;
    uint32_t x = (uint32_t)c->r8, y = (uint32_t)c->r9, z = (uint32_t)ARG(c, 4);
    com_obj* dres = (com_obj*)d.pResource;
    com_obj* sres = (com_obj*)s.pResource;
    REC(LST(c), { copy_texture_region(p, &d, x, y, z, &s, &b, hb, dres, sres); });
}
M(cl_ResolveSubresource) {
    r12* d = RS(c->rdx);
    r12* s = RS(c->r9);
    uint32_t dsub = (uint32_t)c->r8, ssub = (uint32_t)ARG(c, 4);
    REC(LST(c), {
        if (!d || !s || !d->tex || !s->tex) return;
        end_enc(p);
        uint32_t sm, ss, sp, dm, dsl, dp;
        sub_split(s, ssub, &sm, &ss, &sp);
        sub_split(d, dsub, &dm, &dsl, &dp);
        MTLRenderPassDescriptor* rd = [MTLRenderPassDescriptor renderPassDescriptor];
        if (is_depth(s->tex.pixelFormat)) {
            rd.depthAttachment.texture = s->tex;
            rd.depthAttachment.slice = ss;
            rd.depthAttachment.loadAction = MTLLoadActionLoad;
            rd.depthAttachment.storeAction = MTLStoreActionMultisampleResolve;
            rd.depthAttachment.resolveTexture = d->tex;
            rd.depthAttachment.resolveLevel = dm;
            rd.depthAttachment.resolveSlice = dsl;
        } else {
            rd.colorAttachments[0].texture = s->tex;
            rd.colorAttachments[0].slice = ss;
            rd.colorAttachments[0].loadAction = MTLLoadActionLoad;
            rd.colorAttachments[0].storeAction = MTLStoreActionMultisampleResolve;
            rd.colorAttachments[0].resolveTexture = d->tex;
            rd.colorAttachments[0].resolveLevel = dm;
            rd.colorAttachments[0].resolveSlice = dsl;
        }
        end_render(p, new_render(p, rd));
    });
}
M(cl_IASetPrimitiveTopology) { uint32_t t = (uint32_t)c->rdx; REC(LST(c), { p->topo = t; }); }
M(cl_RSSetViewports) {
    struct { D3D12_VIEWPORT v[16]; } vv;
    uint32_t n = (uint32_t)c->rdx;
    if (n > 16) n = 16;
    memcpy(vv.v, (const void*)c->r8, n * sizeof(D3D12_VIEWPORT));
    REC(LST(c), { memcpy(p->vp, vv.v, sizeof vv.v); p->nvp = (int)n; p->re_vp_dirty = 1; });
}
M(cl_RSSetScissorRects) {
    struct { D3D12_RECT v[16]; } vv;
    uint32_t n = (uint32_t)c->rdx;
    if (n > 16) n = 16;
    memcpy(vv.v, (const void*)c->r8, n * sizeof(D3D12_RECT));
    REC(LST(c), { memcpy(p->sc, vv.v, sizeof vv.v); p->nsc = (int)n; p->re_vp_dirty = 1; });
}
M(cl_OMSetBlendFactor) {
    float f[4] = { 1, 1, 1, 1 };
    if (c->rdx) memcpy(f, (const void*)c->rdx, 16);
    float a = f[0], b = f[1], cc = f[2], d = f[3];
    REC(LST(c), { p->bf[0] = a; p->bf[1] = b; p->bf[2] = cc; p->bf[3] = d; if (p->re) [p->re setBlendColorRed:a green:b blue:cc alpha:d]; });
}
M(cl_OMSetStencilRef) { uint32_t v = (uint32_t)c->rdx; REC(LST(c), { p->stencil = v; if (p->re) [p->re setStencilReferenceValue:v]; }); }
M(cl_SetPipelineState) { com_obj* o = O(c->rdx); pso12* s = o ? o->host : NULL; REC(LST(c), { p->pso = s; }); }
M(cl_ResourceBarrier) {
    uint32_t n = (uint32_t)c->rdx;
    const D3D12_RESOURCE_BARRIER* b = (const D3D12_RESOURCE_BARRIER*)c->r8;
    int alias = 0;
    for (uint32_t i = 0; i < n && b; i++) if (b[i].Type == D3D12_RESOURCE_BARRIER_TYPE_ALIASING) alias = 1;
    if (alias) REC(LST(c), { p->fsync = 1; end_enc(p); });
}
M(cl_ExecuteBundle) {
    com_obj* o = O(c->rdx);
    if (!o) return;
    cl12* b = o->host;
    REC(LST(c), { replay(b, p); });
}
M(cl_SetDescriptorHeaps) {
    uint32_t n = (uint32_t)c->rdx;
    const uint64_t* hs = (const uint64_t*)c->r8;
    dh12* v[2] = { NULL, NULL };
    for (uint32_t i = 0; i < n && hs; i++) {
        com_obj* o = O(hs[i]);
        dh12* h = o ? o->host : NULL;
        if (h && h->d.Type <= D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER) v[h->d.Type] = h;
    }
    dh12* a = v[0];
    dh12* b = v[1];
    REC(LST(c), { if (a) p->heaps[0] = a; if (b) p->heaps[1] = b; });
}
static void set_rs(y0_ctx* c, int gi) {
    com_obj* o = O(c->rdx);
    rsig12* rs = o ? o->host : NULL;
    REC(LST(c), { p->rs[gi] = rs; memset(p->p[gi], 0, sizeof p->p[gi]); });
}
M(cl_SetComputeRootSignature) { set_rs(c, 1); }
M(cl_SetGraphicsRootSignature) { set_rs(c, 0); }
static void set_root(y0_ctx* c, int gi) {
    uint32_t i = (uint32_t)c->rdx;
    uint64_t v = c->r8;
    if (i >= 64) return;
    REC(LST(c), { p->p[gi][i] = v; });
}
M(cl_SetComputeRootDescriptorTable) { set_root(c, 1); }
M(cl_SetGraphicsRootDescriptorTable) { set_root(c, 0); }
M(cl_SetComputeRootConstantBufferView) { set_root(c, 1); }
M(cl_SetGraphicsRootConstantBufferView) { set_root(c, 0); }
M(cl_SetComputeRootShaderResourceView) { set_root(c, 1); }
M(cl_SetGraphicsRootShaderResourceView) { set_root(c, 0); }
M(cl_SetComputeRootUnorderedAccessView) { set_root(c, 1); }
M(cl_SetGraphicsRootUnorderedAccessView) { set_root(c, 0); }
static void set_k(y0_ctx* c, int gi, uint32_t n, const uint32_t* data, uint32_t off) {
    uint32_t i = (uint32_t)c->rdx;
    struct { uint32_t v[64]; } vv;
    if (off >= 64) return;
    if (off + n > 64) n = 64 - off;
    memcpy(vv.v, data, n * 4);
    REC(LST(c), {
        rsig12* rs = p->rs[gi];
        if (!rs || i >= (uint32_t)rs->n) return;
        uint32_t base = rs->p[i].koff;
        for (uint32_t k = 0; k < n && base + off + k < 64; k++) p->k[gi][base + off + k] = vv.v[k];
    });
}
M(cl_SetComputeRoot32BitConstant) { uint32_t v = (uint32_t)c->r8; set_k(c, 1, 1, &v, (uint32_t)c->r9); }
M(cl_SetGraphicsRoot32BitConstant) { uint32_t v = (uint32_t)c->r8; set_k(c, 0, 1, &v, (uint32_t)c->r9); }
M(cl_SetComputeRoot32BitConstants) { set_k(c, 1, (uint32_t)c->r8, (const uint32_t*)c->r9, (uint32_t)ARG(c, 4)); }
M(cl_SetGraphicsRoot32BitConstants) { set_k(c, 0, (uint32_t)c->r8, (const uint32_t*)c->r9, (uint32_t)ARG(c, 4)); }
M(cl_IASetIndexBuffer) {
    const D3D12_INDEX_BUFFER_VIEW* v = (const D3D12_INDEX_BUFFER_VIEW*)c->rdx;
    uint64_t va = v ? v->BufferLocation : 0;
    uint32_t size = v ? v->SizeInBytes : 0, fmt = v ? v->Format : 0;
    REC(LST(c), { p->ib.va = va; p->ib.size = size; p->ib.fmt = fmt; });
}
M(cl_IASetVertexBuffers) {
    uint32_t start = (uint32_t)c->rdx, n = (uint32_t)c->r8;
    struct { D3D12_VERTEX_BUFFER_VIEW v[16]; } vv;
    memset(&vv, 0, sizeof vv);
    if (start >= 16) return;
    if (start + n > 16) n = 16 - start;
    if (c->r9) memcpy(vv.v, (const void*)c->r9, n * sizeof(D3D12_VERTEX_BUFFER_VIEW));
    REC(LST(c), {
        for (uint32_t i = 0; i < n; i++) { p->vb[start + i].va = vv.v[i].BufferLocation; p->vb[start + i].size = vv.v[i].SizeInBytes; p->vb[start + i].stride = vv.v[i].StrideInBytes; }
    });
}
M(cl_SOSetTargets) {}
static desc12 desc_at(uint64_t h) { desc12 d = { 0 }; if (h) d = *(const desc12*)h; return d; }
M(cl_OMSetRenderTargets) {
    uint32_t n = (uint32_t)c->rdx;
    const uint64_t* hs = (const uint64_t*)c->r8;
    int single = (int)(uint32_t)c->r9;
    const uint64_t* dh = (const uint64_t*)ARG(c, 4);
    struct { desc12 rt[8]; } vv;
    memset(&vv, 0, sizeof vv);
    if (n > 8) n = 8;
    for (uint32_t i = 0; i < n && hs; i++) vv.rt[i] = desc_at(single ? hs[0] + i * sizeof(desc12) : hs[i]);
    desc12 ds = desc_at(dh ? *dh : 0);
    int hd = dh && ds.kind == DK_DSV;
    REC(LST(c), {
        int same = p->nrt == (int)n && p->has_ds == hd && (!hd || (p->ds.tex == ds.tex && p->ds.level == ds.level && p->ds.slice == ds.slice && p->ds.nslices == ds.nslices));
        for (uint32_t i = 0; same && i < n; i++) same = p->rt[i].tex == vv.rt[i].tex && p->rt[i].level == vv.rt[i].level && p->rt[i].slice == vv.rt[i].slice && p->rt[i].nslices == vv.rt[i].nslices;
        if (same && p->re) return;
        if (p->re) end_enc(p);
        memcpy(p->rt, vv.rt, sizeof vv.rt);
        p->nrt = (int)n;
        p->ds = ds;
        p->has_ds = hd;
    });
}
M(cl_ClearDepthStencilView) {
    desc12 d = desc_at(c->rdx);
    uint32_t flags = (uint32_t)c->r8;
    float depth;
    memcpy(&depth, &c->xmm[3].f[0], 4);
    uint8_t st = (uint8_t)ARG(c, 4);
    struct { D3D12_RECT r[16]; } vv;
    memset(&vv, 0, sizeof vv);
    uint32_t n = (uint32_t)ARG(c, 5);
    if (n > 16) n = 16;
    if (n && ARG(c, 6)) memcpy(vv.r, (const void*)ARG(c, 6), n * sizeof(D3D12_RECT));
    else n = 0;
    REC(LST(c), { clear_dsv(p, &d, flags, depth, st, n, vv.r); });
}
M(cl_ClearRenderTargetView) {
    desc12 d = desc_at(c->rdx);
    struct { float c[4]; D3D12_RECT r[16]; } vv;
    memset(&vv, 0, sizeof vv);
    memcpy(vv.c, (const void*)c->r8, 16);
    uint32_t n = (uint32_t)c->r9;
    if (n > 16) n = 16;
    if (n && ARG(c, 4)) memcpy(vv.r, (const void*)ARG(c, 4), n * sizeof(D3D12_RECT));
    else n = 0;
    REC(LST(c), { clear_rtv(p, &d, vv.c, n, vv.r); });
}
static void clear_uav_rec(y0_ctx* c, int is_float) {
    desc12 d = desc_at(c->r8);
    struct { uint32_t v[4]; D3D12_RECT r[16]; } vv;
    memset(&vv, 0, sizeof vv);
    memcpy(vv.v, (const void*)ARG(c, 4), 16);
    uint32_t n = (uint32_t)ARG(c, 5);
    if (n > 16) n = 16;
    if (n && ARG(c, 6)) memcpy(vv.r, (const void*)ARG(c, 6), n * sizeof(D3D12_RECT));
    else n = 0;
    REC(LST(c), { clear_uav(p, &d, vv.v, is_float, n, vv.r); });
}
M(cl_ClearUnorderedAccessViewUint) { clear_uav_rec(c, 0); }
M(cl_ClearUnorderedAccessViewFloat) { clear_uav_rec(c, 1); }
M(cl_DiscardResource) {}
M(cl_BeginQuery) {
    com_obj* o = O(c->rdx);
    if (!o) return;
    qh12* q = o->host;
    uint32_t idx = (uint32_t)c->r9;
    if (!q->vis) return;
    REC(LST(c), {
        if (idx >= q->count) return;
        if (p->re && p->re_vis != q->vis) end_enc(p);
        p->vis = q->vis;
        [blit_enc(p) fillBuffer:q->vis range:NSMakeRange(idx * 8, 8) value:0];
        id<MTLRenderCommandEncoder> e = render_enc(p);
        [e setVisibilityResultMode:MTLVisibilityResultModeCounting offset:idx * 8];
    });
}
static uint64_t now_ns(void) {
    static mach_timebase_info_data_t tb;
    if (!tb.denom) mach_timebase_info(&tb);
    return mach_absolute_time() * tb.numer / tb.denom;
}
M(cl_EndQuery) {
    com_obj* o = O(c->rdx);
    if (!o) return;
    qh12* q = o->host;
    uint32_t idx = (uint32_t)c->r9;
    REC(LST(c), {
        if (idx >= q->count) return;
        if (q->vis) { if (p->re && p->re_vis == q->vis) [p->re setVisibilityResultMode:MTLVisibilityResultModeDisabled offset:idx * 8]; return; }
        q->vals[idx] = q->type == 1 ? now_ns() : 0;
    });
}
M(cl_ResolveQueryData) {
    com_obj* o = O(c->rdx);
    r12* dst = RS(ARG(c, 5));
    uint32_t start = (uint32_t)c->r9, n = (uint32_t)ARG(c, 4);
    uint64_t off = ARG(c, 6);
    if (!o || !dst) return;
    qh12* q = o->host;
    int binary = (uint32_t)c->r8 == D3D12_QUERY_TYPE_BINARY_OCCLUSION;
    REC(LST(c), {
        if (start >= q->count || !dst->buf) return;
        if (q->vis) {
            uint32_t k = n < q->count - start ? n : q->count - start;
            if (!binary) { [blit_enc(p) copyFromBuffer:q->vis sourceOffset:start * 8 toBuffer:dst->buf destinationOffset:off size:k * 8]; return; }
            id<MTLComputePipelineState> kq = util_kernel(@"y0_qbin");
            if (!kq) return;
            id<MTLComputeCommandEncoder> e = comp_enc(p);
            p->ce_pso = NULL;
            [e setComputePipelineState:kq];
            [e setBuffer:q->vis offset:start * 8 atIndex:0];
            [e setBuffer:dst->buf offset:off atIndex:1];
            [e dispatchThreads:MTLSizeMake(k, 1, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
            return;
        }
        uint32_t k = n < q->count - start ? n : q->count - start;
        uint32_t stride = q->type == 3 ? 88 : q->type == 4 || q->type == 5 ? 16 : 8;
        size_t bytes = (size_t)k * stride;
        uint8_t* tmp = calloc(1, bytes ? bytes : 8);
        for (uint32_t i = 0; i < k; i++) memcpy(tmp + (size_t)i * stride, &q->vals[start + i], 8);
        id<MTLBuffer> b = [dev newBufferWithBytes:tmp length:bytes ? bytes : 8 options:MTLResourceStorageModeShared];
        free(tmp);
        if (bytes) [blit_enc(p) copyFromBuffer:b sourceOffset:0 toBuffer:dst->buf destinationOffset:off size:bytes];
    });
}
M(cl_SetPredication) {}
M(cl_SetMarker) {}
M(cl_BeginEvent) {}
M(cl_EndEvent) {}
static void ind_multi(rp12* p, sig12* s, uint32_t maxc, r12* ab, uint64_t aoff, r12* cnt, uint64_t coff) {
    if (!ab || !ab->buf || !maxc || aoff >= ab->buf.length) return;
    uint64_t len = (uint64_t)maxc * s->stride;
    if (len > ab->buf.length - aoff) len = ab->buf.length - aoff;
    id<MTLBuffer> st = [dev newBufferWithLength:(NSUInteger)len + 4 options:MTLResourceStorageModeShared];
    id<MTLBlitCommandEncoder> e = blit_enc(p);
    [e copyFromBuffer:ab->buf sourceOffset:aoff toBuffer:st destinationOffset:0 size:(NSUInteger)len];
    if (cnt && cnt->buf) [e copyFromBuffer:cnt->buf sourceOffset:coff toBuffer:st destinationOffset:(NSUInteger)len size:4];
    end_enc(p);
    id<MTLCommandQueue> q = p->cb.commandQueue;
    [p->cb commit];
    [p->cb waitUntilCompleted];
    p->cb = [q commandBuffer];
    const uint8_t* a = st.contents;
    uint32_t n = (uint32_t)(len / s->stride);
    if (cnt && cnt->buf && *(const uint32_t*)(a + len) < n) n = *(const uint32_t*)(a + len);
    int gi = s->args[s->nargs - 1].Type == D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH ? 1 : 0;
    uint64_t saved_p[64];
    uint32_t saved_k[64];
    memcpy(saved_p, p->p[gi], sizeof saved_p);
    memcpy(saved_k, p->k[gi], sizeof saved_k);
    __typeof__(p->vb) saved_vb;
    memcpy(saved_vb, p->vb, sizeof saved_vb);
    __typeof__(p->ib) saved_ib = p->ib;
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t* r = a + (uint64_t)i * s->stride;
        uint32_t off = 0;
        for (uint32_t j = 0; j < s->nargs; j++) {
            const D3D12_INDIRECT_ARGUMENT_DESC* d = &s->args[j];
            const uint32_t* w = (const uint32_t*)(r + off);
            switch (d->Type) {
            case D3D12_INDIRECT_ARGUMENT_TYPE_DRAW: do_draw(p, w[0], w[1], w[2], w[3]); off += 16; break;
            case D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED: do_draw_indexed(p, w[0], w[1], w[2], (int32_t)w[3], w[4]); off += 20; break;
            case D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH: do_dispatch(p, w[0], w[1], w[2]); off += 12; break;
            case D3D12_INDIRECT_ARGUMENT_TYPE_VERTEX_BUFFER_VIEW: {
                uint32_t sl = d->VertexBuffer.Slot;
                if (sl < 16) { memcpy(&p->vb[sl].va, w, 8); p->vb[sl].size = w[2]; p->vb[sl].stride = w[3]; }
                off += 16;
                break;
            }
            case D3D12_INDIRECT_ARGUMENT_TYPE_INDEX_BUFFER_VIEW: memcpy(&p->ib.va, w, 8); p->ib.size = w[2]; p->ib.fmt = w[3]; off += 16; break;
            case D3D12_INDIRECT_ARGUMENT_TYPE_CONSTANT: {
                rsig12* rs = p->rs[gi];
                uint32_t pi = d->Constant.RootParameterIndex, dst = d->Constant.DestOffsetIn32BitValues, nk = d->Constant.Num32BitValuesToSet;
                if (rs && pi < (uint32_t)rs->n)
                    for (uint32_t k = 0; k < nk && rs->p[pi].koff + dst + k < 64; k++) p->k[gi][rs->p[pi].koff + dst + k] = w[k];
                off += nk * 4;
                break;
            }
            case D3D12_INDIRECT_ARGUMENT_TYPE_CONSTANT_BUFFER_VIEW: case D3D12_INDIRECT_ARGUMENT_TYPE_SHADER_RESOURCE_VIEW: case D3D12_INDIRECT_ARGUMENT_TYPE_UNORDERED_ACCESS_VIEW: {
                uint32_t pi = d->ConstantBufferView.RootParameterIndex;
                if (pi < 64) memcpy(&p->p[gi][pi], w, 8);
                off += 8;
                break;
            }
            default: {
                static int warned;
                if (!warned++) fprintf(stderr, "[y0 d3d12] ExecuteIndirect argument type %u not supported\n", d->Type);
                j = s->nargs;
                break;
            }
            }
        }
    }
    memcpy(p->p[gi], saved_p, sizeof saved_p);
    memcpy(p->k[gi], saved_k, sizeof saved_k);
    memcpy(p->vb, saved_vb, sizeof saved_vb);
    p->ib = saved_ib;
}
M(cl_ExecuteIndirect) {
    com_obj* so = O(c->rdx);
    if (!so) return;
    sig12* s = so->host;
    uint32_t maxc = (uint32_t)c->r8;
    r12* ab = RS(c->r9);
    uint64_t aoff = ARG(c, 4);
    r12* cb = RS(ARG(c, 5));
    uint64_t coff = ARG(c, 6);
    if (!s->nargs || !s->stride) return;
    if (s->nargs != 1 || s->args[0].Type > 2) {
        REC(LST(c), { ind_multi(p, s, maxc, ab, aoff, cb, coff); });
        return;
    }
    uint32_t type = s->args[0].Type, stride = s->stride;
    REC(LST(c), {
        if (!ab || !ab->buf || !maxc) return;
        uint32_t words = type == 0 ? 4 : type == 1 ? 5 : 3;
        id<MTLBuffer> args = ab->buf;
        uint64_t base = aoff, step = stride;
        if (cb && cb->buf) {
            id<MTLComputePipelineState> k = util_kernel(@"y0_icopy");
            id<MTLBuffer> scratch = [dev newBufferWithLength:(NSUInteger)maxc * words * 4 options:MTLResourceStorageModePrivate];
            if (!k || !scratch) return;
            id<MTLComputeCommandEncoder> e = comp_enc(p);
            p->ce_pso = NULL;
            [e setComputePipelineState:k];
            [e setBuffer:ab->buf offset:aoff atIndex:0];
            [e setBuffer:cb->buf offset:coff atIndex:1];
            [e setBuffer:scratch offset:0 atIndex:2];
            uint32_t prm[4] = { stride / 4, words, maxc, 0 };
            [e setBytes:prm length:16 atIndex:3];
            [e dispatchThreads:MTLSizeMake(maxc, 1, 1) threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
            args = scratch;
            base = 0;
            step = words * 4;
        }
        for (uint32_t i = 0; i < maxc; i++) {
            uint64_t o = base + (uint64_t)i * step;
            if (type == 2) {
                if (!prepare_dispatch(p)) return;
                [p->ce dispatchThreadgroupsWithIndirectBuffer:args indirectBufferOffset:o threadsPerThreadgroup:p->pso->tg];
                continue;
            }
            MTLPrimitiveType pt;
            if (!prim(p->topo, &pt)) return;
            if (type == 0) {
                if (!prepare_draw(p)) return;
                [p->re drawPrimitives:pt indirectBuffer:args indirectBufferOffset:o];
            } else {
                uint64_t ioff = 0;
                r12* ib = va_find(p->ib.va, &ioff);
                if (!ib || !ib->buf || !prepare_draw(p)) return;
                [p->re drawIndexedPrimitives:pt indexType:p->ib.fmt == 57 ? MTLIndexTypeUInt16 : MTLIndexTypeUInt32 indexBuffer:ib->buf indexBufferOffset:ioff indirectBuffer:args indirectBufferOffset:o];
            }
        }
    });
}
M(cl_OMSetDepthBounds) {}
M(cl_SetSamplePositions) {}
M(cl_SetViewInstanceMask) {}
M(cl_WriteBufferImmediate) {
    uint32_t n = (uint32_t)c->rdx;
    const D3D12_WRITEBUFFERIMMEDIATE_PARAMETER* ps = (const D3D12_WRITEBUFFERIMMEDIATE_PARAMETER*)c->r8;
    if (!n || !ps) return;
    NSData* data = [NSData dataWithBytes:ps length:n * sizeof *ps];
    REC(LST(c), {
        const D3D12_WRITEBUFFERIMMEDIATE_PARAMETER* q = data.bytes;
        uint32_t vals[64];
        uint32_t k = n < 64 ? n : 64;
        for (uint32_t i = 0; i < k; i++) vals[i] = q[i].Value;
        id<MTLBuffer> b = [dev newBufferWithBytes:vals length:k * 4 options:MTLResourceStorageModeShared];
        for (uint32_t i = 0; i < k; i++) {
            uint64_t off = 0;
            r12* r = va_find(q[i].Dest, &off);
            if (r && r->buf) [blit_enc(p) copyFromBuffer:b sourceOffset:i * 4 toBuffer:r->buf destinationOffset:off size:4];
        }
    });
}
M(cl_BeginRenderPass) {
    uint32_t n = (uint32_t)c->rdx;
    const D3D12_RENDER_PASS_RENDER_TARGET_DESC* rts = (const D3D12_RENDER_PASS_RENDER_TARGET_DESC*)c->r8;
    const D3D12_RENDER_PASS_DEPTH_STENCIL_DESC* ds = (const D3D12_RENDER_PASS_DEPTH_STENCIL_DESC*)c->r9;
    struct { desc12 rt[8]; uint32_t clear[8]; float col[8][4]; } vv;
    memset(&vv, 0, sizeof vv);
    if (n > 8) n = 8;
    for (uint32_t i = 0; i < n; i++) {
        vv.rt[i] = desc_at(rts[i].cpuDescriptor.ptr);
        vv.clear[i] = rts[i].BeginningAccess.Type == D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR;
        memcpy(vv.col[i], rts[i].BeginningAccess.Clear.ClearValue.Color, 16);
    }
    desc12 dd = desc_at(ds ? ds->cpuDescriptor.ptr : 0);
    int hd = ds && dd.kind == DK_DSV;
    uint32_t dflags = ds ? ((ds->DepthBeginningAccess.Type == D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR ? 1 : 0) | (ds->StencilBeginningAccess.Type == D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR ? 2 : 0)) : 0;
    float dv = ds ? ds->DepthBeginningAccess.Clear.ClearValue.DepthStencil.Depth : 0;
    uint8_t sv = ds ? ds->StencilBeginningAccess.Clear.ClearValue.DepthStencil.Stencil : 0;
    REC(LST(c), {
        end_enc(p);
        for (uint32_t i = 0; i < n; i++) if (vv.clear[i]) clear_rtv(p, &vv.rt[i], vv.col[i], 0, NULL);
        if (hd && dflags) clear_dsv(p, &dd, dflags, dv, sv, 0, NULL);
        memcpy(p->rt, vv.rt, sizeof vv.rt);
        p->nrt = (int)n;
        p->ds = dd;
        p->has_ds = hd;
    });
}
M(cl_EndRenderPass) { REC(LST(c), { end_enc(p); }); }
M(cl_RSSetShadingRate) {}
M(cl_RSSetShadingRateImage) {}
M(cl_SetProtectedResourceSession) {}
M(cl_AtomicCopyBufferUINT) {}
M(cl_AtomicCopyBufferUINT64) {}
M(cl_ResolveSubresourceRegion) {}
M(cl_GetDevice) { addref(the_dev); com_out(c->r8, the_dev); RET(c, HR_OK); }
M(child_GetDevice) { addref(the_dev); com_out(c->r8, the_dev); RET(c, HR_OK); }
M(obj_SetName) { RET(c, HR_OK); }
static const uint32_t list_iids[] = { 0x5b160d0f, 0x553103fb, 0x38c3e585, 0x6fda83a7, 0x8754318e, 0x55050859, 0xc3827890, 0x7116d91c, 0x905db94b, 0xc4fec28f, 0x00000000 };
static void qi_list(y0_ctx* c, const uint32_t* ok, int n) {
    uint32_t g = iid0(c->rdx);
    for (int i = 0; i < n; i++) if (g == ok[i]) { addref(com_this(c)); com_out(c->r8, com_this(c)); RET(c, HR_OK); return; }
    com_out(c->r8, NULL);
    RET(c, E_NOINTERFACE_);
}
M(cl_QueryInterface) { qi_list(c, list_iids, sizeof list_iids / 4); }
static const com_method list_methods[] = {
    { "QueryInterface", cl_QueryInterface }, { "Close", cl_Close }, { "Reset", cl_Reset }, { "ClearState", cl_ClearState }, { "GetType", cl_GetType },
    { "DrawInstanced", cl_DrawInstanced }, { "DrawIndexedInstanced", cl_DrawIndexedInstanced }, { "Dispatch", cl_Dispatch },
    { "CopyBufferRegion", cl_CopyBufferRegion }, { "CopyTextureRegion", cl_CopyTextureRegion }, { "CopyResource", cl_CopyResource },
    { "ResolveSubresource", cl_ResolveSubresource }, { "IASetPrimitiveTopology", cl_IASetPrimitiveTopology }, { "RSSetViewports", cl_RSSetViewports },
    { "RSSetScissorRects", cl_RSSetScissorRects }, { "OMSetBlendFactor", cl_OMSetBlendFactor }, { "OMSetStencilRef", cl_OMSetStencilRef },
    { "SetPipelineState", cl_SetPipelineState }, { "ResourceBarrier", cl_ResourceBarrier }, { "ExecuteBundle", cl_ExecuteBundle },
    { "SetDescriptorHeaps", cl_SetDescriptorHeaps }, { "SetComputeRootSignature", cl_SetComputeRootSignature }, { "SetGraphicsRootSignature", cl_SetGraphicsRootSignature },
    { "SetComputeRootDescriptorTable", cl_SetComputeRootDescriptorTable }, { "SetGraphicsRootDescriptorTable", cl_SetGraphicsRootDescriptorTable },
    { "SetComputeRoot32BitConstant", cl_SetComputeRoot32BitConstant }, { "SetGraphicsRoot32BitConstant", cl_SetGraphicsRoot32BitConstant },
    { "SetComputeRoot32BitConstants", cl_SetComputeRoot32BitConstants }, { "SetGraphicsRoot32BitConstants", cl_SetGraphicsRoot32BitConstants },
    { "SetComputeRootConstantBufferView", cl_SetComputeRootConstantBufferView }, { "SetGraphicsRootConstantBufferView", cl_SetGraphicsRootConstantBufferView },
    { "SetComputeRootShaderResourceView", cl_SetComputeRootShaderResourceView }, { "SetGraphicsRootShaderResourceView", cl_SetGraphicsRootShaderResourceView },
    { "SetComputeRootUnorderedAccessView", cl_SetComputeRootUnorderedAccessView }, { "SetGraphicsRootUnorderedAccessView", cl_SetGraphicsRootUnorderedAccessView },
    { "IASetIndexBuffer", cl_IASetIndexBuffer }, { "IASetVertexBuffers", cl_IASetVertexBuffers }, { "SOSetTargets", cl_SOSetTargets },
    { "OMSetRenderTargets", cl_OMSetRenderTargets }, { "ClearDepthStencilView", cl_ClearDepthStencilView }, { "ClearRenderTargetView", cl_ClearRenderTargetView },
    { "ClearUnorderedAccessViewUint", cl_ClearUnorderedAccessViewUint }, { "ClearUnorderedAccessViewFloat", cl_ClearUnorderedAccessViewFloat },
    { "DiscardResource", cl_DiscardResource }, { "BeginQuery", cl_BeginQuery }, { "EndQuery", cl_EndQuery }, { "ResolveQueryData", cl_ResolveQueryData },
    { "SetPredication", cl_SetPredication }, { "SetMarker", cl_SetMarker }, { "BeginEvent", cl_BeginEvent }, { "EndEvent", cl_EndEvent },
    { "ExecuteIndirect", cl_ExecuteIndirect }, { "OMSetDepthBounds", cl_OMSetDepthBounds }, { "SetSamplePositions", cl_SetSamplePositions },
    { "SetViewInstanceMask", cl_SetViewInstanceMask }, { "WriteBufferImmediate", cl_WriteBufferImmediate }, { "BeginRenderPass", cl_BeginRenderPass },
    { "EndRenderPass", cl_EndRenderPass }, { "RSSetShadingRate", cl_RSSetShadingRate }, { "RSSetShadingRateImage", cl_RSSetShadingRateImage },
    { "SetProtectedResourceSession", cl_SetProtectedResourceSession }, { "AtomicCopyBufferUINT", cl_AtomicCopyBufferUINT },
    { "AtomicCopyBufferUINT64", cl_AtomicCopyBufferUINT64 }, { "ResolveSubresourceRegion", cl_ResolveSubresourceRegion },
    { "GetDevice", cl_GetDevice }, { "SetName", obj_SetName }, { NULL, NULL } };
static void destroy_list(void* h) { cl12* l = h; l->ops = nil; free(l); }
static const com_class cls_list = { "CommandList", "ID3D12GraphicsCommandList6", list_methods, destroy_list };

static void q_exec(q12* q, uint32_t n, const uint64_t* lists) {
    pthread_mutex_lock(&q->lk);
    @autoreleasepool {
        rp12 p = { 0 };
        p.cb = [q->q commandBuffer];
        p.fence = q->fence;
        resid_commit();
        for (uint32_t i = 0; i < n; i++) {
            com_obj* o = (com_obj*)lists[i];
            if (!o) continue;
            rp_init(&p);
            replay(o->host, &p);
            prof_op = "list_end";
            end_enc(&p);
        }
        [p.cb commit];
        p.cb = nil;
    }
    pthread_mutex_unlock(&q->lk);
}
M(q_ExecuteCommandLists) { q12* q = com_this(c)->host; q_exec(q, (uint32_t)c->rdx, (const uint64_t*)c->r8); }
M(q_Signal) {
    q12* q = com_this(c)->host;
    com_obj* f = O(c->rdx);
    if (!f) { RET(c, E_INVALIDARG_); return; }
    pthread_mutex_lock(&q->lk);
    id<MTLCommandBuffer> cb = [q->q commandBuffer];
    [cb encodeSignalEvent:((f12*)f->host)->ev value:c->r8];
    [cb commit];
    pthread_mutex_unlock(&q->lk);
    RET(c, HR_OK);
}
M(q_Wait) {
    q12* q = com_this(c)->host;
    com_obj* f = O(c->rdx);
    if (!f) { RET(c, E_INVALIDARG_); return; }
    f12* fe = f->host;
    if (fence_value(fe) >= c->r8) { RET(c, HR_OK); return; }
    pthread_mutex_lock(&q->lk);
    id<MTLCommandBuffer> cb = [q->q commandBuffer];
    [cb encodeWaitForEvent:fe->ev value:c->r8];
    [cb commit];
    pthread_mutex_unlock(&q->lk);
    RET(c, HR_OK);
}
M(q_GetTimestampFrequency) { if (c->rdx) *(uint64_t*)c->rdx = 1000000000ull; RET(c, HR_OK); }
M(q_GetClockCalibration) {
    if (c->rdx) *(uint64_t*)c->rdx = now_ns();
    if (c->r8) { y0_ctx t = { 0 }; t.rcx = c->r8; y0_host_impl("kernel32", "QueryPerformanceCounter")(&t); }
    RET(c, HR_OK);
}
M(q_GetDesc) { q12* q = com_this(c)->host; memcpy((void*)c->rdx, &q->d, sizeof q->d); RET(c, c->rdx); }
M(q_UpdateTileMappings) {}
M(q_CopyTileMappings) {}
M(q_SetMarker) {}
M(q_BeginEvent) {}
M(q_EndEvent) {}
static const com_method queue_methods[] = {
    { "ExecuteCommandLists", q_ExecuteCommandLists }, { "Signal", q_Signal }, { "Wait", q_Wait }, { "GetTimestampFrequency", q_GetTimestampFrequency },
    { "GetClockCalibration", q_GetClockCalibration }, { "GetDesc", q_GetDesc }, { "UpdateTileMappings", q_UpdateTileMappings },
    { "CopyTileMappings", q_CopyTileMappings }, { "SetMarker", q_SetMarker }, { "BeginEvent", q_BeginEvent }, { "EndEvent", q_EndEvent },
    { "GetDevice", child_GetDevice }, { "SetName", obj_SetName }, { NULL, NULL } };
static void destroy_queue(void* h) { q12* q = h; q->q = nil; q->fence = nil; free(q); }
static const com_class cls_queue = { "CommandQueue", "ID3D12CommandQueue", queue_methods, destroy_queue };
int y0_d3d12_is_queue(uint64_t obj) { return obj && ((com_obj*)obj)->cls == &cls_queue; }

M(f_GetCompletedValue) { RET(c, fence_value(com_this(c)->host)); }
M(f_Signal) { f12* f = com_this(c)->host; f->ev.signaledValue = c->rdx; RET(c, HR_OK); }
static MTLSharedEventListener* listener;
M(f_SetEventOnCompletion) {
    f12* f = com_this(c)->host;
    uint64_t v = c->rdx, h = c->r8;
    if (fence_value(f) >= v) { win_set_event(h); RET(c, HR_OK); return; }
    if (h) {
        [f->ev notifyListener:listener atValue:v block:^(id<MTLSharedEvent> e, uint64_t x) { win_set_event(h); }];
        RET(c, HR_OK);
        return;
    }
    dispatch_semaphore_t s = dispatch_semaphore_create(0);
    [f->ev notifyListener:listener atValue:v block:^(id<MTLSharedEvent> e, uint64_t x) { dispatch_semaphore_signal(s); }];
    dispatch_semaphore_wait(s, DISPATCH_TIME_FOREVER);
    RET(c, HR_OK);
}
M(f_GetCreationFlags) { RET(c, 0); }
static const com_method fence_methods[] = {
    { "GetCompletedValue", f_GetCompletedValue }, { "Signal", f_Signal }, { "SetEventOnCompletion", f_SetEventOnCompletion },
    { "GetCreationFlags", f_GetCreationFlags }, { "GetDevice", child_GetDevice }, { "SetName", obj_SetName }, { NULL, NULL } };
static void destroy_fence(void* h) { f12* f = h; f->ev = nil; free(f); }
static const com_class cls_fence = { "Fence", "ID3D12Fence1", fence_methods, destroy_fence };

M(a_Reset) { RET(c, HR_OK); }
static const com_method alloc_methods[] = { { "Reset", a_Reset }, { "GetDevice", child_GetDevice }, { "SetName", obj_SetName }, { NULL, NULL } };
static const com_class cls_alloc = { "CommandAllocator", "ID3D12CommandAllocator", alloc_methods, NULL };

static void* res_map(r12* r) {
    if (!r->buf) return NULL;
    if (r->buf.storageMode == MTLStorageModePrivate) {
        static int warned;
        if (!warned++) fprintf(stderr, "[y0 d3d12] Map on a default-heap buffer\n");
        return NULL;
    }
    return r->buf.contents;
}
M(res_Map) {
    r12* r = com_this(c)->host;
    void* p = res_map(r);
    if (!p) { if (c->r9) *(uint64_t*)c->r9 = 0; RET(c, r->buf ? E_INVALIDARG_ : HR_OK); return; }
    if (c->r9) *(uint64_t*)c->r9 = (uint64_t)p;
    RET(c, HR_OK);
}
M(res_Unmap) {}
M(res_GetDesc) { r12* r = com_this(c)->host; memcpy((void*)c->rdx, &r->d, sizeof r->d); RET(c, c->rdx); }
M(res_GetDesc1) { r12* r = com_this(c)->host; memset((void*)c->rdx, 0, sizeof(D3D12_RESOURCE_DESC1)); memcpy((void*)c->rdx, &r->d, sizeof r->d); RET(c, c->rdx); }
M(res_GetGPUVirtualAddress) { r12* r = com_this(c)->host; RET(c, r->buf ? r->va : 0); }
M(res_WriteToSubresource) {
    r12* r = com_this(c)->host;
    if (!r->tex) { RET(c, E_INVALIDARG_); return; }
    uint32_t mip, slice, plane;
    sub_split(r, (uint32_t)c->rdx, &mip, &slice, &plane);
    const D3D12_BOX* b = (const D3D12_BOX*)c->r8;
    NSUInteger w = MAX(1, r->tex.width >> mip), h = MAX(1, r->tex.height >> mip), d = r->tex.textureType == MTLTextureType3D ? MAX(1, r->tex.depth >> mip) : 1;
    MTLRegion rg = b ? MTLRegionMake3D(b->left, b->top, b->front, b->right - b->left, b->bottom - b->top, b->back - b->front) : MTLRegionMake3D(0, 0, 0, w, h, d);
    [r->tex replaceRegion:rg mipmapLevel:mip slice:slice withBytes:(const void*)c->r9 bytesPerRow:(uint32_t)ARG(c, 4) bytesPerImage:(uint32_t)ARG(c, 5)];
    RET(c, HR_OK);
}
M(res_ReadFromSubresource) {
    r12* r = com_this(c)->host;
    if (!r->tex) { RET(c, E_INVALIDARG_); return; }
    uint32_t mip, slice, plane;
    sub_split(r, (uint32_t)ARG(c, 4), &mip, &slice, &plane);
    const D3D12_BOX* b = (const D3D12_BOX*)ARG(c, 5);
    NSUInteger w = MAX(1, r->tex.width >> mip), h = MAX(1, r->tex.height >> mip), d = r->tex.textureType == MTLTextureType3D ? MAX(1, r->tex.depth >> mip) : 1;
    MTLRegion rg = b ? MTLRegionMake3D(b->left, b->top, b->front, b->right - b->left, b->bottom - b->top, b->back - b->front) : MTLRegionMake3D(0, 0, 0, w, h, d);
    [r->tex getBytes:(void*)c->rdx bytesPerRow:(uint32_t)c->r8 bytesPerImage:(uint32_t)c->r9 fromRegion:rg mipmapLevel:mip slice:slice];
    RET(c, HR_OK);
}
M(res_GetHeapProperties) {
    r12* r = com_this(c)->host;
    D3D12_HEAP_PROPERTIES* hp = (D3D12_HEAP_PROPERTIES*)c->rdx;
    if (hp) { memset(hp, 0, sizeof *hp); hp->Type = r->heap; hp->CreationNodeMask = hp->VisibleNodeMask = 1; }
    if (c->r8) *(uint32_t*)c->r8 = 0;
    RET(c, HR_OK);
}
M(res_GetProtectedResourceSession) { com_out(c->r8, NULL); RET(c, E_NOINTERFACE_); }
static const com_method res_methods[] = {
    { "Map", res_Map }, { "Unmap", res_Unmap }, { "GetDesc", res_GetDesc }, { "GetDesc1", res_GetDesc1 }, { "GetGPUVirtualAddress", res_GetGPUVirtualAddress },
    { "WriteToSubresource", res_WriteToSubresource }, { "ReadFromSubresource", res_ReadFromSubresource }, { "GetHeapProperties", res_GetHeapProperties },
    { "GetProtectedResourceSession", res_GetProtectedResourceSession }, { "GetDevice", child_GetDevice }, { "SetName", obj_SetName }, { NULL, NULL } };
static void destroy_res(void* h) {
    r12* r = h;
    if (!r->buf.heap) resid_del(r->buf);
    if (!r->tex.heap) resid_del(r->tex);
    if (r->buf) va_del(r);
    r->buf = nil;
    r->tex = nil;
    r->views = nil;
    free(r);
}
static const com_class cls_res = { "Resource", "ID3D12Resource2", res_methods, destroy_res };

static MTLPixelFormat res_format(uint32_t f, uint32_t flags) {
    int ds = (flags & D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL) != 0;
    if (ds && (f == 53 || f == 54 || f == 55 || f == 56)) return MTLPixelFormatDepth16Unorm;
    if (ds && (f == 39 || f == 40 || f == 41)) return MTLPixelFormatDepth32Float;
    return y0_mtl_format(f, ds);
}
static MTLTextureDescriptor* tex_desc(const D3D12_RESOURCE_DESC* d, MTLPixelFormat pf, uint32_t* mips) {
    MTLTextureDescriptor* td = [MTLTextureDescriptor new];
    td.pixelFormat = pf;
    td.width = (NSUInteger)d->Width;
    td.height = d->Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE1D ? 1 : d->Height;
    uint32_t maxdim = (uint32_t)MAX(td.width, td.height);
    uint32_t full = 1;
    while (maxdim > 1) { maxdim >>= 1; full++; }
    if (d->Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D) {
        td.textureType = MTLTextureType3D;
        td.depth = d->DepthOrArraySize;
        uint32_t m = (uint32_t)MAX(td.width, MAX(td.height, td.depth)), f = 1;
        while (m > 1) { m >>= 1; f++; }
        full = f;
    } else if (d->SampleDesc.Count > 1) {
        td.textureType = d->DepthOrArraySize > 1 ? MTLTextureType2DMultisampleArray : MTLTextureType2DMultisample;
        td.sampleCount = d->SampleDesc.Count;
        if (d->DepthOrArraySize > 1) td.arrayLength = d->DepthOrArraySize;
    } else if (d->Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE1D) {
        td.textureType = d->DepthOrArraySize > 1 ? MTLTextureType2DArray : MTLTextureType2D;
        if (d->DepthOrArraySize > 1) td.arrayLength = d->DepthOrArraySize;
    } else {
        td.textureType = d->DepthOrArraySize > 1 ? MTLTextureType2DArray : MTLTextureType2D;
        if (d->DepthOrArraySize > 1) td.arrayLength = d->DepthOrArraySize;
    }
    uint32_t mp = d->MipLevels ? d->MipLevels : full;
    if (mp > full) mp = full;
    *mips = mp;
    td.mipmapLevelCount = td.sampleCount > 1 ? 1 : mp;
    td.storageMode = MTLStorageModePrivate;
    td.usage = MTLTextureUsageShaderRead | MTLTextureUsagePixelFormatView;
    if (d->Flags & (D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET | D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL)) td.usage |= MTLTextureUsageRenderTarget;
    if (d->Flags & D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS) td.usage |= MTLTextureUsageShaderWrite | (pf == MTLPixelFormatR32Uint || pf == MTLPixelFormatR32Sint ? MTLTextureUsageShaderAtomic : 0);
    if (pf == MTLPixelFormatDepth32Float_Stencil8 || pf == MTLPixelFormatDepth32Float || pf == MTLPixelFormatDepth16Unorm) td.usage |= MTLTextureUsageRenderTarget;
    return td;
}
static com_obj* make_resource_in(const D3D12_RESOURCE_DESC* d, uint32_t heap, HRESULT* hr, id<MTLHeap> mh, uint64_t hoff) {
    r12* r = calloc(1, sizeof *r);
    r->d = *d;
    r->heap = heap ? heap : 1;
    r->views = [NSMutableDictionary dictionary];
    *hr = HR_OK;
    if (d->Dimension == D3D12_RESOURCE_DIMENSION_BUFFER) {
        r->size = d->Width ? d->Width : 1;
        MTLResourceOptions opt = r->heap == D3D12_HEAP_TYPE_DEFAULT ? MTLResourceStorageModePrivate : MTLResourceStorageModeShared;
        if (r->heap == D3D12_HEAP_TYPE_UPLOAD) opt |= MTLResourceCPUCacheModeWriteCombined;
        if (r->heap == D3D12_HEAP_TYPE_CUSTOM) opt = MTLResourceStorageModeShared;
        if (mh) r->buf = [mh newBufferWithLength:(NSUInteger)r->size options:mh.resourceOptions offset:(NSUInteger)hoff];
        if (mh && !r->buf) fprintf(stderr, "[y0 d3d12] placed buffer of %llu bytes at %llu does not fit its heap\n", r->size, hoff);
        if (!r->buf) r->buf = [dev newBufferWithLength:(NSUInteger)r->size options:opt];
        if (!r->buf) { free(r); *hr = E_OUTOFMEMORY; return NULL; }
        va_add(r);
        r->mips = r->layers = 1;
    } else {
        MTLPixelFormat pf = res_format(d->Format, d->Flags);
        if (pf == MTLPixelFormatInvalid) { fprintf(stderr, "[y0 d3d12] unsupported texture format %u\n", d->Format); r->views = nil; free(r); *hr = E_INVALIDARG_; return NULL; }
        MTLTextureDescriptor* td = tex_desc(d, pf, &r->mips);
        r->d.MipLevels = (uint16_t)r->mips;
        r->layers = d->Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D ? 1 : d->DepthOrArraySize;
        if (mh) {
            td.storageMode = mh.storageMode;
            td.cpuCacheMode = mh.cpuCacheMode;
            td.hazardTrackingMode = mh.hazardTrackingMode;
            r->tex = [mh newTextureWithDescriptor:td offset:(NSUInteger)hoff];
            if (!r->tex) fprintf(stderr, "[y0 d3d12] placed texture %llux%u at %llu does not fit its heap\n", d->Width, d->Height, hoff);
            td.storageMode = MTLStorageModePrivate;
            td.cpuCacheMode = MTLCPUCacheModeDefaultCache;
            td.hazardTrackingMode = MTLHazardTrackingModeDefault;
        }
        if (!r->tex) r->tex = [dev newTextureWithDescriptor:td];
        if (!r->tex) { fprintf(stderr, "[y0 d3d12] texture %llux%u fmt %u failed\n", d->Width, d->Height, d->Format); r->views = nil; free(r); *hr = E_OUTOFMEMORY; return NULL; }
        r->pf = pf;
    }
    if (!r->buf.heap) resid_add(r->buf);
    if (!r->tex.heap) resid_add(r->tex);
    com_obj* o = com_new(&cls_res, r);
    r->self = o;
    return o;
}
static com_obj* make_resource(const D3D12_RESOURCE_DESC* d, uint32_t heap, HRESULT* hr) { return make_resource_in(d, heap, hr, nil, 0); }

M(dh_GetDesc) { dh12* h = com_this(c)->host; memcpy((void*)c->rdx, &h->d, sizeof h->d); RET(c, c->rdx); }
M(dh_GetCPUDescriptorHandleForHeapStart) { dh12* h = com_this(c)->host; *(uint64_t*)c->rdx = (uint64_t)h->mem; RET(c, c->rdx); }
M(dh_GetGPUDescriptorHandleForHeapStart) { dh12* h = com_this(c)->host; *(uint64_t*)c->rdx = (h->d.Flags & 1) ? (uint64_t)h->mem : 0; RET(c, c->rdx); }
static const com_method dheap_methods[] = {
    { "GetDesc", dh_GetDesc }, { "GetCPUDescriptorHandleForHeapStart", dh_GetCPUDescriptorHandleForHeapStart },
    { "GetGPUDescriptorHandleForHeapStart", dh_GetGPUDescriptorHandleForHeapStart }, { "GetDevice", child_GetDevice }, { "SetName", obj_SetName }, { NULL, NULL } };
static void destroy_dheap(void* p) { dh12* h = p; hmap_del(h); h->ids = nil; h->addrs = nil; free(h->mem); free(h); }
static const com_class cls_dheap = { "DescriptorHeap", "ID3D12DescriptorHeap", dheap_methods, destroy_dheap };

static const com_method rsig_methods[] = { { "GetDevice", child_GetDevice }, { "SetName", obj_SetName }, { NULL, NULL } };
static void destroy_rsig(void* p) {
    rsig12* r = p;
    for (int i = 0; i < r->n; i++) free(r->p[i].ranges);
    r->keep = nil;
    free(r);
}
static const com_class cls_rsig = { "RootSignature", "ID3D12RootSignature", rsig_methods, destroy_rsig };

M(pso_GetCachedBlob) { com_out(c->rdx, NULL); RET(c, E_NOTIMPL_); }
static const com_method pso_methods[] = { { "GetCachedBlob", pso_GetCachedBlob }, { "GetDevice", child_GetDevice }, { "SetName", obj_SetName }, { NULL, NULL } };
static void destroy_pso(void* p) {
    pso12* s = p;
    s->rps = nil;
    s->cps = nil;
    s->dss = nil;
    s->cap_rps = nil;
    s->gs_cps = nil;
    s->hs_cps = nil;
    free(s);
}
static const com_class cls_pso = { "PipelineState", "ID3D12PipelineState", pso_methods, destroy_pso };

static const com_method simple_methods[] = { { "GetDevice", child_GetDevice }, { "SetName", obj_SetName }, { NULL, NULL } };
static void destroy_qheap(void* p) { qh12* q = p; q->vis = nil; free(q->vals); free(q); }
static const com_class cls_qheap = { "QueryHeap", "ID3D12QueryHeap", simple_methods, destroy_qheap };
static void destroy_free(void* p) { free(p); }
static const com_class cls_csig = { "CommandSignature", "ID3D12CommandSignature", simple_methods, destroy_free };
M(heap_GetDesc) { heap12* h = com_this(c)->host; memcpy((void*)c->rdx, &h->d, sizeof h->d); RET(c, c->rdx); }
static const com_method heap_methods[] = { { "GetDesc", heap_GetDesc }, { "GetDevice", child_GetDevice }, { "SetName", obj_SetName }, { NULL, NULL } };
static void destroy_heap(void* p) { heap12* h = p; resid_del(h->mh); h->mh = nil; free(h); }
static const com_class cls_heap = { "Heap", "ID3D12Heap1", heap_methods, destroy_heap };

M(blob_GetBufferPointer) { blob12* b = com_this(c)->host; RET(c, b->p); }
M(blob_GetBufferSize) { blob12* b = com_this(c)->host; RET(c, b->n); }
static const com_method blob_methods[] = { { "GetBufferPointer", blob_GetBufferPointer }, { "GetBufferSize", blob_GetBufferSize }, { NULL, NULL } };
static void destroy_blob(void* p) { blob12* b = p; free(b->p); free(b); }
static const com_class cls_blob = { "Blob", "ID3D10Blob", blob_methods, destroy_blob };
static com_obj* make_blob(const void* data, size_t n) {
    blob12* b = calloc(1, sizeof *b);
    b->p = malloc(n ? n : 1);
    memcpy(b->p, data, n);
    b->n = n;
    return com_new(&cls_blob, b);
}
com_obj* y0_make_blob(const void* data, size_t n) { return make_blob(data, n); }

static id<MTLSamplerState> make_sampler(uint32_t filter, uint32_t au, uint32_t av, uint32_t aw, uint32_t aniso, uint32_t cmp, const float* border, float minlod, float maxlod) {
    uint32_t key_bits[12] = { filter, au, av, aw, aniso, cmp };
    memcpy(&key_bits[6], border, 16);
    memcpy(&key_bits[10], &minlod, 4);
    memcpy(&key_bits[11], &maxlod, 4);
    NSData* key = [NSData dataWithBytes:key_bits length:sizeof key_bits];
    pthread_mutex_lock(&cache_lk);
    id<MTLSamplerState> s = samp_cache[key];
    if (!s) {
        MTLSamplerDescriptor* d = [MTLSamplerDescriptor new];
        static const MTLSamplerAddressMode am[] = { MTLSamplerAddressModeRepeat, MTLSamplerAddressModeRepeat, MTLSamplerAddressModeMirrorRepeat, MTLSamplerAddressModeClampToEdge, MTLSamplerAddressModeClampToBorderColor, MTLSamplerAddressModeMirrorClampToEdge };
        d.sAddressMode = am[au < 6 ? au : 0];
        d.tAddressMode = am[av < 6 ? av : 0];
        d.rAddressMode = am[aw < 6 ? aw : 0];
        int anis = (filter & 0x40) != 0;
        d.minFilter = anis || (filter & 0x10) ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
        d.magFilter = anis || (filter & 0x04) ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
        d.mipFilter = anis || (filter & 0x01) ? MTLSamplerMipFilterLinear : MTLSamplerMipFilterNearest;
        if (anis) d.maxAnisotropy = aniso < 1 ? 1 : aniso > 16 ? 16 : aniso;
        if (((filter >> 7) & 3) == 1) d.compareFunction = cmp >= 1 && cmp <= 8 ? (MTLCompareFunction)(cmp - 1) : MTLCompareFunctionNever;
        d.lodMinClamp = minlod;
        d.lodMaxClamp = maxlod;
        d.borderColor = border[3] < 0.5f ? MTLSamplerBorderColorTransparentBlack : border[0] > 0.5f ? MTLSamplerBorderColorOpaqueWhite : MTLSamplerBorderColorOpaqueBlack;
        d.supportArgumentBuffers = YES;
        s = [dev newSamplerStateWithDescriptor:d];
        if (s) samp_cache[key] = s;
    }
    pthread_mutex_unlock(&cache_lk);
    return s;
}

static int parse_rsig(const void* blob, size_t len, rsig12* out) {
    struct vkd3d_shader_code code = { blob, len };
    struct vkd3d_shader_versioned_root_signature_desc v, v0;
    char* log = NULL;
    memset(&v, 0, sizeof v);
    if (vkd3d_shader_parse_root_signature(&code, &v, &log) < 0) { fprintf(stderr, "[y0 d3d12] root signature parse failed: %s\n", log ? log : ""); vkd3d_shader_free_messages(log); return 0; }
    vkd3d_shader_free_messages(log);
    memset(&v0, 0, sizeof v0);
    if (v.version != VKD3D_SHADER_ROOT_SIGNATURE_VERSION_1_0) {
        if (vkd3d_shader_convert_root_signature(&v0, VKD3D_SHADER_ROOT_SIGNATURE_VERSION_1_0, &v) < 0) { vkd3d_shader_free_root_signature(&v); return 0; }
        vkd3d_shader_free_root_signature(&v);
        v = v0;
    }
    const struct vkd3d_shader_root_signature_desc* d = &v.u.v_1_0;
    out->keep = [NSMutableArray array];
    out->n = (int)(d->parameter_count < 64 ? d->parameter_count : 64);
    uint32_t koff = 0;
    for (int i = 0; i < out->n; i++) {
        const struct vkd3d_shader_root_parameter* rp = &d->parameters[i];
        param12* p = &out->p[i];
        p->type = rp->parameter_type;
        p->vis = rp->shader_visibility;
        if (p->type == VKD3D_SHADER_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE) {
            p->nranges = rp->u.descriptor_table.descriptor_range_count;
            p->ranges = calloc(p->nranges + 1, sizeof *p->ranges);
            uint32_t run = 0;
            for (uint32_t k = 0; k < p->nranges; k++) {
                const struct vkd3d_shader_descriptor_range* r = &rp->u.descriptor_table.descriptor_ranges[k];
                range12* o = &p->ranges[k];
                o->type = r->range_type;
                o->num = r->descriptor_count;
                o->reg = r->base_shader_register;
                o->space = r->register_space;
                o->off = r->descriptor_table_offset == 0xffffffffu ? run : r->descriptor_table_offset;
                run = o->off + (o->num == 0xffffffffu ? 0 : o->num);
            }
        } else if (p->type == VKD3D_SHADER_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS) {
            p->reg = rp->u.constants.shader_register;
            p->space = rp->u.constants.register_space;
            p->nconst = rp->u.constants.value_count;
            p->koff = koff;
            koff += p->nconst;
        } else {
            p->reg = rp->u.descriptor.shader_register;
            p->space = rp->u.descriptor.register_space;
        }
    }
    out->nstatic = (int)(d->static_sampler_count < 64 ? d->static_sampler_count : 64);
    for (int i = 0; i < out->nstatic; i++) {
        const struct vkd3d_shader_static_sampler_desc* s = &d->static_samplers[i];
        float border[4] = { 0, 0, 0, 0 };
        if (s->border_colour == VKD3D_SHADER_STATIC_BORDER_COLOUR_OPAQUE_BLACK) border[3] = 1;
        if (s->border_colour == VKD3D_SHADER_STATIC_BORDER_COLOUR_OPAQUE_WHITE) border[0] = border[1] = border[2] = border[3] = 1;
        id<MTLSamplerState> sm = make_sampler(s->filter, s->address_u, s->address_v, s->address_w, s->max_anisotropy, s->comparison_func, border, s->min_lod, s->max_lod);
        if (sm) [out->keep addObject:sm];
        out->st[i].reg = s->shader_register;
        out->st[i].space = s->register_space;
        out->st[i].vis = s->shader_visibility;
        out->st[i].samp = (__bridge void*)sm;
    }
    vkd3d_shader_free_root_signature(&v);
    return 1;
}
static com_obj* make_rsig(const void* blob, size_t len) {
    rsig12* r = calloc(1, sizeof *r);
    if (!parse_rsig(blob, len, r)) { free(r); return NULL; }
    return com_new(&cls_rsig, r);
}

static int vis_ok(uint32_t vis, int stage) { return vis == 0 || (stage == 0 && vis == 1) || (stage == 1 && vis == 5) || (stage == 3 && vis == 4) || (stage == 4 && vis == 2) || (stage == 5 && vis == 3) || stage == 2; }
static void build_ops(pso12* s, const rsig12* rs, const y0_shader12* sh, int stage) {
    for (int i = 0; i < sh->nb && s->nops < 192; i++) {
        const y0_bind12* b = &sh->b[i];
        bop o;
        memset(&o, 0, sizeof o);
        o.stage = (uint8_t)stage;
        o.kind = b->type == VKD3D_SHADER_DESCRIPTOR_TYPE_CBV ? 0 : b->type == VKD3D_SHADER_DESCRIPTOR_TYPE_SAMPLER ? 2 : 1;
        o.slot = b->slot;
        o.count = b->count;
        o.rtype = b->rtype;
        o.uav = b->type == VKD3D_SHADER_DESCRIPTOR_TYPE_UAV;
        o.abuf = b->abuf;
        o.src = 255;
        for (int k = 0; rs && k < rs->n && o.src == 255; k++) {
            const param12* p = &rs->p[k];
            if (!vis_ok(p->vis, stage)) continue;
            if (p->type == VKD3D_SHADER_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS && b->type == VKD3D_SHADER_DESCRIPTOR_TYPE_CBV && p->reg == b->reg && p->space == b->space) {
                o.src = SRC_K; o.koff = p->koff; o.nconst = p->nconst; o.param = (uint16_t)k;
            } else if ((p->type == VKD3D_SHADER_ROOT_PARAMETER_TYPE_CBV && b->type == VKD3D_SHADER_DESCRIPTOR_TYPE_CBV) ||
                       (p->type == VKD3D_SHADER_ROOT_PARAMETER_TYPE_SRV && b->type == VKD3D_SHADER_DESCRIPTOR_TYPE_SRV) ||
                       (p->type == VKD3D_SHADER_ROOT_PARAMETER_TYPE_UAV && b->type == VKD3D_SHADER_DESCRIPTOR_TYPE_UAV)) {
                if (p->reg == b->reg && p->space == b->space) { o.src = SRC_ROOT; o.param = (uint16_t)k; }
            } else if (p->type == VKD3D_SHADER_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE) {
                for (uint32_t r = 0; r < p->nranges; r++) {
                    const range12* g = &p->ranges[r];
                    if (g->type != b->type || g->space != b->space || b->reg < g->reg) continue;
                    if (g->num != 0xffffffffu && b->reg + b->count > g->reg + g->num) continue;
                    o.src = SRC_TABLE;
                    o.param = (uint16_t)k;
                    o.idx = g->off + (b->reg - g->reg);
                    break;
                }
            }
        }
        if (b->count == ~0u) {
            o.src = 255;
            if (b->space >= 0x40000000u) o.src = SRC_HEAP;
            for (int k = 0; rs && k < rs->n && o.src == 255; k++) {
                const param12* p = &rs->p[k];
                if (!vis_ok(p->vis, stage) || p->type != VKD3D_SHADER_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE) continue;
                for (uint32_t r = 0; r < p->nranges; r++) {
                    const range12* g = &p->ranges[r];
                    if (g->type != b->type || g->space != b->space || b->reg < g->reg || (g->num != 0xffffffffu && b->reg >= g->reg + g->num)) continue;
                    o.src = SRC_UTABLE;
                    o.param = (uint16_t)k;
                    o.idx = g->off + (b->reg - g->reg);
                    break;
                }
            }
        }
        if (o.src == SRC_HEAP || o.src == SRC_UTABLE) bindless_on = 1;
        if (o.src == 255 && b->type == VKD3D_SHADER_DESCRIPTOR_TYPE_SAMPLER && rs)
            for (int k = 0; k < rs->nstatic; k++)
                if (vis_ok(rs->st[k].vis, stage) && rs->st[k].reg == b->reg && rs->st[k].space == b->space) { o.src = SRC_STATIC; o.samp = rs->st[k].samp; break; }
        if (o.src == 255) fprintf(stderr, "[y0 d3d12] stage %d register type %u space %u reg %u not in root signature\n", stage, b->type, b->space, b->reg);
        s->ops[s->nops++] = o;
    }
}

static uint64_t hash64(const void* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    const uint8_t* b = p;
    for (size_t i = 0; i < n; i++) { h ^= b[i]; h *= 1099511628211ull; }
    return h;
}
typedef struct { y0_shader12 info; int ok; } shc;
static NSMutableDictionary* sh_cache;
static const y0_shader12* translate_ex(const void* code, size_t len, int mode) {
    if (!code || !len) return NULL;
    NSNumber* key = @(hash64(code, len) ^ len ^ ((uint64_t)mode << 56));
    pthread_mutex_lock(&cache_lk);
    NSValue* hit = sh_cache[key];
    pthread_mutex_unlock(&cache_lk);
    if (hit) { shc* s = hit.pointerValue; return s->ok ? &s->info : NULL; }
    shc* s = calloc(1, sizeof *s);
    s->ok = y0_translate_shader12_ex(code, len, &s->info, mode) == 0;
    if (!s->ok) fprintf(stderr, "[y0 d3d12] shader translation failed (%zu bytes)\n", len);
    else if (getenv("Y0_D3D12_MSL")) fprintf(stderr, "[y0 d3d12] shader %016llx:\n%s\n", key.unsignedLongLongValue, s->info.msl);
    pthread_mutex_lock(&cache_lk);
    sh_cache[key] = [NSValue valueWithPointer:s];
    pthread_mutex_unlock(&cache_lk);
    return s->ok ? &s->info : NULL;
}
static const y0_shader12* translate(const void* code, size_t len) { return translate_ex(code, len, 0); }
static id<MTLFunction> compile(NSString* src, const char* entry) {
    pthread_mutex_lock(&cache_lk);
    id<MTLFunction> f = fn_cache[src];
    pthread_mutex_unlock(&cache_lk);
    if (f) return f;
    MTLCompileOptions* o = [MTLCompileOptions new];
    o.languageVersion = [src containsString:@"spvDescriptor"] || [src containsString:@".atomic_"] ? MTLLanguageVersion3_1 : MTLLanguageVersion2_3;
    NSError* err = nil;
    id<MTLLibrary> lib = [dev newLibraryWithSource:src options:o error:&err];
    if (!lib) { fprintf(stderr, "[y0 d3d12] MSL compile error: %s\n", err.localizedDescription.UTF8String); if (getenv("Y0_D3D12_DUMP")) fprintf(stderr, "%s\n", src.UTF8String); return nil; }
    f = [lib newFunctionWithName:@(entry) constantValues:[MTLFunctionConstantValues new] error:nil];
    if (!f) f = [lib newFunctionWithName:@(entry)];
    pthread_mutex_lock(&cache_lk);
    if (f) fn_cache[src] = f;
    pthread_mutex_unlock(&cache_lk);
    return f;
}
static NSRange struct_range(NSString* src, NSString* name) {
    NSRange r = [src rangeOfString:name];
    if (r.location == NSNotFound) return r;
    NSRange e = [src rangeOfString:@"};" options:0 range:NSMakeRange(r.location, src.length - r.location)];
    return NSMakeRange(r.location, e.location - r.location);
}
static int comps(NSString* type) { unichar ch = [type characterAtIndex:type.length - 1]; return ch >= '2' && ch <= '4' ? ch - '0' : 1; }
static NSString* base_type(NSString* type) { return comps(type) > 1 ? [type substringToIndex:type.length - 1] : type; }
static void link_msl(NSMutableString* vsrc, NSMutableString* psrc, const y0_shader12* vs, const y0_shader12* ps) {
    NSMutableDictionary* remap = [NSMutableDictionary dictionary];
    for (int i = 0; i < ps->nin; i++) {
        const y0_sig12* pi = &ps->in[i];
        if (pi->sysval) continue;
        for (int k = 0; k < vs->nout; k++) {
            const y0_sig12* vo = &vs->out[k];
            if (vo->index == pi->index && !strcasecmp(vo->name, pi->name)) {
                if (vo->reg != pi->reg && !remap[@(pi->reg)]) remap[@(pi->reg)] = @(vo->reg);
                break;
            }
        }
    }
    NSRange pr = struct_range(psrc, @"struct main0_in");
    if (remap.count && pr.location != NSNotFound) {
        NSString* body = [psrc substringWithRange:pr];
        NSMutableString* nb = [body mutableCopy];
        for (NSNumber* from in remap)
            [nb replaceOccurrencesOfString:[NSString stringWithFormat:@"[[user(locn%@)", from] withString:[NSString stringWithFormat:@"[[user(y0tmp%@)", remap[from]] options:0 range:NSMakeRange(0, nb.length)];
        [nb replaceOccurrencesOfString:@"[[user(y0tmp" withString:@"[[user(locn" options:0 range:NSMakeRange(0, nb.length)];
        [psrc replaceCharactersInRange:pr withString:nb];
    }
    NSRegularExpression* field = [NSRegularExpression regularExpressionWithPattern:@"^\\s*([A-Za-z0-9_]+) ([A-Za-z0-9_]+) \\[\\[user\\(locn([0-9]+)\\)" options:NSRegularExpressionAnchorsMatchLines error:nil];
    NSRange vr = struct_range(vsrc, @"struct main0_out");
    pr = struct_range(psrc, @"struct main0_in");
    if (vr.location == NSNotFound || pr.location == NSNotFound) return;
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
        if ([base_type(vt) isEqualToString:base_type(type)] && comps(vt) > comps(type)) [widen addObject:@[ [NSValue valueWithRange:[m rangeAtIndex:1]], vt, name, @(comps(type)) ]];
    }
    if (add.length) [vsrc insertString:add atIndex:vr.location + vr.length];
    for (NSArray* w in [widen reverseObjectEnumerator]) [psrc replaceCharactersInRange:[w[0] rangeValue] withString:w[1]];
    for (NSArray* w in widen) {
        static const char* sw[] = { "", ".x", ".xy", ".xyz" };
        NSString* pat = [NSString stringWithFormat:@"\\bin\\.%@\\b(?!\\s*\\[\\[)", w[2]];
        NSRegularExpression* use = [NSRegularExpression regularExpressionWithPattern:pat options:0 error:nil];
        [use replaceMatchesInString:psrc options:0 range:NSMakeRange(0, psrc.length) withTemplate:[NSString stringWithFormat:@"in.%@%s", w[2], sw[[w[3] intValue]]]];
    }
}

static NSMutableString* gs_pass_src(const y0_spvx_info* xi) {
    NSMutableString* m = [NSMutableString stringWithString:@"#include <metal_stdlib>\nusing namespace metal;\nstruct main0_out {\n"];
    NSMutableString* body = [NSMutableString string];
    static const char* const kn[] = { "", "float", "int", "uint", "uint" };
    static const char* const sw[] = { "", ".x", ".xy", ".xyz", "" };
    for (int i = 0; i < xi->nslots; i++) {
        const y0_spvx_slot* sl = &xi->slots[i];
        const char* k = kn[sl->kind < 5 ? sl->kind : 1];
        int comps = sl->comps < 1 ? 1 : sl->comps > 4 ? 4 : (int)sl->comps;
        if (sl->builtin == 0) { [m appendFormat:@"    float4 m%d [[position]];\n", i]; [body appendFormat:@"    out.m%d = as_type<float4>(b[at + %d]);\n", i, sl->slot]; continue; }
        if (sl->builtin == 9 || sl->builtin == 10) {
            [m appendFormat:@"    uint m%d [[%s]];\n", i, sl->builtin == 9 ? "render_target_array_index" : "viewport_array_index"];
            [body appendFormat:@"    out.m%d = b[at + %d].x;\n", i, sl->slot];
            continue;
        }
        if (sl->builtin >= 0 || sl->loc < 0) continue;
        if (comps > 1) [m appendFormat:@"    %s%d m%d [[user(locn%d)]];\n", k, comps, i, sl->loc];
        else [m appendFormat:@"    %s m%d [[user(locn%d)]];\n", k, i, sl->loc];
        [body appendFormat:@"    out.m%d = as_type<%s4>(b[at + %d])%s;\n", i, k, sl->slot, sw[comps < 4 ? comps : 4]];
    }
    [m appendString:@"};\nvertex main0_out main0(uint vid [[vertex_id]], const device uint4* b [[buffer(29)]], constant uint& stride [[buffer(28)]]) {\n    main0_out out;\n    uint at = vid * stride;\n"];
    [m appendString:body];
    [m appendString:@"    return out;\n}\n"];
    return m;
}

static int gs_passthru(const y0_shader12* gs, const y0_spvx_info* vxi) {
    NSString* src = @(gs->msl);
    NSRange km = [src rangeOfString:@"kernel void main0("];
    if (km.location == NSNotFound) return -1;
    NSString* pre = [src substringToIndex:km.location];
    NSString* body = [src substringFromIndex:km.location];
    int oslot[64], islot[64];
    for (int i = 0; i < 64; i++) oslot[i] = islot[i] = -1;
    NSRegularExpression* st = [NSRegularExpression regularExpressionWithPattern:@"_m0\\[_\\d+ \\+ (\\d+)u\\] = [^;]*\\bo(\\d+)\\b" options:0 error:nil];
    for (NSTextCheckingResult* m in [st matchesInString:pre options:0 range:NSMakeRange(0, pre.length)]) {
        int r = [[pre substringWithRange:[m rangeAtIndex:2]] intValue];
        if (r < 64) oslot[r] = [[pre substringWithRange:[m rangeAtIndex:1]] intValue];
    }
    NSRegularExpression* ld = [NSRegularExpression regularExpressionWithPattern:@"^v(\\d+)\\[\\du\\] = .*\\+ (\\d+)u\\][^\\]]*;$" options:0 error:nil];
    NSRegularExpression* as = [NSRegularExpression regularExpressionWithPattern:@"^o(\\d+)(\\.[xyzw])? = (?:int\\(|uint\\(|as_type<[a-z0-9]+>\\()?v(\\d+)\\[(\\d)u\\](\\.[xyzw])?\\)?;$" options:0 error:nil];
    NSRegularExpression* em = [NSRegularExpression regularExpressionWithPattern:@"^_\\d+\\(o\\d+, " options:0 error:nil];
    int emits = 0, started = 0, nifs = 0;
    NSMutableSet* cur = [NSMutableSet set];
    NSSet* first = nil;
    for (NSString* raw in [body componentsSeparatedByString:@"\n"]) {
        NSString* l = [raw stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceCharacterSet];
        NSRange all = NSMakeRange(0, l.length);
        NSTextCheckingResult* m;
        if ((m = [as firstMatchInString:l options:0 range:all])) {
            int o = [[l substringWithRange:[m rangeAtIndex:1]] intValue], v = [[l substringWithRange:[m rangeAtIndex:3]] intValue], k = [[l substringWithRange:[m rangeAtIndex:4]] intValue];
            NSRange c1 = [m rangeAtIndex:2], c2 = [m rangeAtIndex:5];
            NSString* a = c1.location == NSNotFound ? @"" : [l substringWithRange:c1];
            NSString* b = c2.location == NSNotFound ? @"" : [l substringWithRange:c2];
            if (o != v || k != emits || ![a isEqualToString:b]) return -1;
            [cur addObject:[NSString stringWithFormat:@"%d%@", o, a]];
            started = 1;
            continue;
        }
        if ([em firstMatchInString:l options:0 range:all]) {
            if (first && ![first isEqualToSet:cur]) return -1;
            if (!first) first = [cur copy];
            [cur removeAllObjects];
            emits++;
            continue;
        }
        if (started) { if (l.length && ![l isEqualToString:@"}"]) return -1; continue; }
        if ([l hasPrefix:@"if"]) { if (![l hasPrefix:@"if (gl_GlobalInvocationID.x >= "] || ++nifs > 1) return -1; continue; }
        if ((m = [ld firstMatchInString:l options:0 range:all])) {
            int v = [[l substringWithRange:[m rangeAtIndex:1]] intValue], t = [[l substringWithRange:[m rangeAtIndex:2]] intValue];
            if (v >= 64 || (islot[v] >= 0 && islot[v] != t)) return -1;
            islot[v] = t;
        } else if ([l hasPrefix:@"v"] || [l hasPrefix:@"o"]) return -1;
    }
    if (emits != 3 || !first.count) return -1;
    int layer = -2, covered = 0;
    for (int r = 0; r < 64; r++) {
        int used = 0;
        for (NSString* k in first) if ([k intValue] == r) used = 1;
        if (!used) continue;
        if (oslot[r] < 0 || islot[r] < 0) return -1;
        const y0_spvx_slot *go = NULL, *vi = NULL;
        for (int i = 0; i < gs->xi.nslots; i++) if (gs->xi.slots[i].slot == oslot[r]) go = &gs->xi.slots[i];
        for (int i = 0; i < vxi->nslots; i++) if (vxi->slots[i].slot == islot[r]) vi = &vxi->slots[i];
        if (!go || !vi) return -1;
        if (go->builtin == 0) { if (vi->builtin != 0) return -1; }
        else if (go->builtin == 9) { if (vi->builtin >= 0 || vi->loc < 0) return -1; layer = vi->loc; }
        else if (go->builtin >= 0 || go->loc < 0 || vi->builtin >= 0 || vi->loc != go->loc) return -1;
        covered++;
    }
    int outs = 0;
    for (int i = 0; i < gs->xi.nslots; i++) if (gs->xi.slots[i].builtin == 0 || gs->xi.slots[i].builtin == 9 || (gs->xi.slots[i].builtin < 0 && gs->xi.slots[i].loc >= 0)) outs++;
    return covered == outs ? layer : -1;
}
static int vs_write_layer(NSMutableString* v, int loc) {
    NSRange r = struct_range(v, @"struct main0_out");
    if (r.location == NSNotFound) return 0;
    NSRegularExpression* f = [NSRegularExpression regularExpressionWithPattern:[NSString stringWithFormat:@"^\\s*([A-Za-z0-9_]+) ([A-Za-z0-9_]+) \\[\\[user\\(locn%d\\)\\]\\];", loc] options:NSRegularExpressionAnchorsMatchLines error:nil];
    NSTextCheckingResult* m = [f firstMatchInString:v options:0 range:r];
    if (!m) return 0;
    NSString* type = [v substringWithRange:[m rangeAtIndex:1]];
    NSString* name = [v substringWithRange:[m rangeAtIndex:2]];
    unichar last = [type characterAtIndex:type.length - 1];
    NSString* expr = [NSString stringWithFormat:@"out.y0_layer = uint(out.%@%@); return out;", name, last >= '2' && last <= '4' ? @".x" : @""];
    if (![v containsString:@"return out;"]) return 0;
    [v insertString:@"    uint y0_layer [[render_target_array_index]];\n" atIndex:m.range.location + m.range.length + 1];
    [v replaceOccurrencesOfString:@"return out;" withString:expr options:0 range:NSMakeRange(0, v.length)];
    return 1;
}
typedef struct {
    com_obj* rs;
    D3D12_SHADER_BYTECODE vs, ps, ds, hs, gs, cs;
    D3D12_BLEND_DESC blend;
    uint32_t sample_mask;
    D3D12_RASTERIZER_DESC rast;
    D3D12_DEPTH_STENCIL_DESC1 dsd;
    D3D12_INPUT_LAYOUT_DESC il;
    uint32_t topo;
    struct D3D12_RT_FORMAT_ARRAY rtv;
    uint32_t dsv;
    DXGI_SAMPLE_DESC sd;
    int compute;
} gdesc;
static void gdesc_defaults(gdesc* g) {
    memset(g, 0, sizeof *g);
    g->sample_mask = 0xffffffffu;
    g->rast.FillMode = D3D12_FILL_MODE_SOLID;
    g->rast.CullMode = D3D12_CULL_MODE_BACK;
    g->rast.DepthClipEnable = 1;
    g->dsd.DepthEnable = 1;
    g->dsd.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
    g->dsd.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
    g->dsd.StencilReadMask = g->dsd.StencilWriteMask = 0xff;
    g->dsd.FrontFace.StencilFailOp = g->dsd.FrontFace.StencilDepthFailOp = g->dsd.FrontFace.StencilPassOp = D3D12_STENCIL_OP_KEEP;
    g->dsd.FrontFace.StencilFunc = D3D12_COMPARISON_FUNC_ALWAYS;
    g->dsd.BackFace = g->dsd.FrontFace;
    for (int i = 0; i < 8; i++) {
        g->blend.RenderTarget[i].SrcBlend = g->blend.RenderTarget[i].SrcBlendAlpha = D3D12_BLEND_ONE;
        g->blend.RenderTarget[i].DestBlend = g->blend.RenderTarget[i].DestBlendAlpha = D3D12_BLEND_ZERO;
        g->blend.RenderTarget[i].BlendOp = g->blend.RenderTarget[i].BlendOpAlpha = D3D12_BLEND_OP_ADD;
        g->blend.RenderTarget[i].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    }
    g->sd.Count = 1;
}
static void gdesc_from_graphics(gdesc* g, const D3D12_GRAPHICS_PIPELINE_STATE_DESC* d) {
    gdesc_defaults(g);
    g->rs = (com_obj*)d->pRootSignature;
    g->vs = d->VS; g->ps = d->PS; g->ds = d->DS; g->hs = d->HS; g->gs = d->GS;
    g->blend = d->BlendState;
    g->sample_mask = d->SampleMask;
    g->rast = d->RasterizerState;
    memcpy(&g->dsd, &d->DepthStencilState, sizeof d->DepthStencilState);
    g->dsd.DepthBoundsTestEnable = 0;
    g->il = d->InputLayout;
    g->topo = d->PrimitiveTopologyType;
    g->rtv.NumRenderTargets = d->NumRenderTargets;
    memcpy(g->rtv.RTFormats, d->RTVFormats, sizeof g->rtv.RTFormats);
    g->dsv = d->DSVFormat;
    g->sd = d->SampleDesc;
}
static int gdesc_from_stream(gdesc* g, const uint8_t* s, size_t n) {
    gdesc_defaults(g);
    size_t i = 0;
    while (i + 4 <= n) {
        uint32_t type = *(const uint32_t*)(s + i);
        size_t inner_align = 4, size = 0;
        switch (type) {
        case 0: inner_align = 8; size = 8; break;
        case 1: case 2: case 3: case 4: case 5: case 6: inner_align = 8; size = sizeof(D3D12_SHADER_BYTECODE); break;
        case 7: inner_align = 8; size = sizeof(D3D12_STREAM_OUTPUT_DESC); break;
        case 8: size = sizeof(D3D12_BLEND_DESC); break;
        case 9: size = 4; break;
        case 10: size = sizeof(D3D12_RASTERIZER_DESC); break;
        case 11: size = sizeof(D3D12_DEPTH_STENCIL_DESC); break;
        case 12: inner_align = 8; size = sizeof(D3D12_INPUT_LAYOUT_DESC); break;
        case 13: size = 4; break;
        case 14: size = 4; break;
        case 15: size = sizeof(struct D3D12_RT_FORMAT_ARRAY); break;
        case 16: size = 4; break;
        case 17: size = sizeof(DXGI_SAMPLE_DESC); break;
        case 18: size = 4; break;
        case 19: inner_align = 8; size = sizeof(D3D12_CACHED_PIPELINE_STATE); break;
        case 20: size = 4; break;
        case 21: size = sizeof(D3D12_DEPTH_STENCIL_DESC1); break;
        case 22: inner_align = 8; size = sizeof(D3D12_VIEW_INSTANCING_DESC); break;
        case 24: case 25: inner_align = 8; size = sizeof(D3D12_SHADER_BYTECODE); break;
        default: fprintf(stderr, "[y0 d3d12] unknown pipeline subobject %u\n", type); return 0;
        }
        const uint8_t* in = s + i + ((4 + inner_align - 1) & ~(inner_align - 1));
        switch (type) {
        case 0: g->rs = *(com_obj* const*)in; break;
        case 1: g->vs = *(const D3D12_SHADER_BYTECODE*)in; break;
        case 2: g->ps = *(const D3D12_SHADER_BYTECODE*)in; break;
        case 3: g->ds = *(const D3D12_SHADER_BYTECODE*)in; break;
        case 4: g->hs = *(const D3D12_SHADER_BYTECODE*)in; break;
        case 5: g->gs = *(const D3D12_SHADER_BYTECODE*)in; break;
        case 6: g->cs = *(const D3D12_SHADER_BYTECODE*)in; g->compute = 1; break;
        case 8: g->blend = *(const D3D12_BLEND_DESC*)in; break;
        case 9: g->sample_mask = *(const uint32_t*)in; break;
        case 10: g->rast = *(const D3D12_RASTERIZER_DESC*)in; break;
        case 11: memcpy(&g->dsd, in, sizeof(D3D12_DEPTH_STENCIL_DESC)); g->dsd.DepthBoundsTestEnable = 0; break;
        case 12: g->il = *(const D3D12_INPUT_LAYOUT_DESC*)in; break;
        case 14: g->topo = *(const uint32_t*)in; break;
        case 15: g->rtv = *(const struct D3D12_RT_FORMAT_ARRAY*)in; break;
        case 16: g->dsv = *(const uint32_t*)in; break;
        case 17: g->sd = *(const DXGI_SAMPLE_DESC*)in; break;
        case 21: g->dsd = *(const D3D12_DEPTH_STENCIL_DESC1*)in; break;
        case 24: case 25: if (((const D3D12_SHADER_BYTECODE*)in)->BytecodeLength) { fprintf(stderr, "[y0 d3d12] mesh shaders not supported\n"); return 0; } break;
        }
        size_t end = (size_t)(in - s) + size;
        i = (end + 7) & ~(size_t)7;
    }
    return 1;
}
static com_obj* embedded_rsig(const D3D12_SHADER_BYTECODE* b) {
    if (!b->pShaderBytecode || b->BytecodeLength < 32) return NULL;
    const uint8_t* p = b->pShaderBytecode;
    if (memcmp(p, "DXBC", 4)) return NULL;
    uint32_t n = *(const uint32_t*)(p + 28);
    for (uint32_t k = 0; k < n; k++) {
        uint32_t off = *(const uint32_t*)(p + 32 + 4 * k);
        if (off + 8 <= b->BytecodeLength && !memcmp(p + off, "RTS0", 4)) return make_rsig(p, b->BytecodeLength);
    }
    return NULL;
}
static MTLCompareFunction cmpf(uint32_t f) { return f >= 1 && f <= 8 ? (MTLCompareFunction)(f - 1) : MTLCompareFunctionAlways; }
static MTLStencilOperation stop(uint32_t o) { return o >= 1 && o <= 8 ? (MTLStencilOperation)(o - 1) : MTLStencilOperationKeep; }
static MTLBlendOperation bop_of(uint32_t o) {
    switch (o) { case 2: return MTLBlendOperationSubtract; case 3: return MTLBlendOperationReverseSubtract; case 4: return MTLBlendOperationMin; case 5: return MTLBlendOperationMax; default: return MTLBlendOperationAdd; }
}
static com_obj* make_pso(const gdesc* g, HRESULT* hr) {
    *hr = E_INVALIDARG_;
    pso12* s = calloc(1, sizeof *s);
    com_obj* rso = g->rs;
    if (!rso) rso = embedded_rsig(g->compute ? &g->cs : &g->vs);
    else addref(rso);
    rsig12* rs = rso ? rso->host : NULL;
    s->rs_obj = rso;
    const D3D12_SHADER_BYTECODE* hb = g->compute ? &g->cs : g->ps.BytecodeLength ? &g->ps : &g->vs;
    s->sh = hb->pShaderBytecode ? hash64(hb->pShaderBytecode, hb->BytecodeLength) ^ hb->BytecodeLength : 0;
    if (g->compute) {
        const y0_shader12* cs = translate(g->cs.pShaderBytecode, g->cs.BytecodeLength);
        id<MTLFunction> f = cs ? compile(@(cs->msl), cs->entry) : nil;
        NSError* err = nil;
        s->cps = f ? [dev newComputePipelineStateWithFunction:f error:&err] : nil;
        s->compute = 1;
        s->tg = MTLSizeMake(1, 1, 1);
        if (!s->cps) fprintf(stderr, "[y0 d3d12] compute pipeline failed, dispatches skipped: %s\n", f ? err.localizedDescription.UTF8String : "no function");
        else {
            s->tg = MTLSizeMake(cs->tg[0] ? cs->tg[0] : 1, cs->tg[1] ? cs->tg[1] : 1, cs->tg[2] ? cs->tg[2] : 1);
            build_ops(s, rs, cs, 2);
        }
        *hr = HR_OK;
        return com_new(&cls_pso, s);
    }
    const y0_shader12* vs = translate(g->vs.pShaderBytecode, g->vs.BytecodeLength);
    const y0_shader12* ps = translate(g->ps.pShaderBytecode, g->ps.BytecodeLength);
    if (!vs || (g->ps.BytecodeLength && !ps)) { free(s); return NULL; }
    const y0_shader12* gsh = NULL;
    const y0_shader12* vcap = NULL;
    const y0_shader12* hsh = NULL;
    const y0_shader12* dsh = NULL;
    int pass_layer = -1;
    if (g->hs.BytecodeLength && g->ds.BytecodeLength) {
        if (g->gs.BytecodeLength) fprintf(stderr, "[y0 d3d12] geometry shaders after tessellation are not supported yet\n");
        hsh = translate_ex(g->hs.pShaderBytecode, g->hs.BytecodeLength, 4);
        dsh = translate_ex(g->ds.pShaderBytecode, g->ds.BytecodeLength, 5);
        vcap = translate_ex(g->vs.pShaderBytecode, g->vs.BytecodeLength, 2);
        if (!hsh || !dsh || !vcap) { free(s); return NULL; }
        s->hxi = hsh->xi;
        s->vxi = vcap->xi;
        id<MTLFunction> hf = compile(@(hsh->msl), hsh->entry);
        NSError* herr = nil;
        s->hs_cps = hf ? [dev newComputePipelineStateWithFunction:hf error:&herr] : nil;
        if (!s->hs_cps) { fprintf(stderr, "[y0 d3d12] hull shader pipeline failed: %s\n", herr.localizedDescription.UTF8String); free(s); return NULL; }
    } else if (g->gs.BytecodeLength) {
        gsh = translate_ex(g->gs.pShaderBytecode, g->gs.BytecodeLength, 3);
        vcap = translate_ex(g->vs.pShaderBytecode, g->vs.BytecodeLength, 2);
        if (!gsh || !vcap) { free(s); return NULL; }
        pass_layer = gs_passthru(gsh, &vcap->xi);
        if (getenv("Y0_GSDUMP")) fprintf(stderr, "[y0 gsdump] pso %016llx passthru %d\n%s\n", (unsigned long long)s->sh, pass_layer, gsh->msl);
        if (pass_layer != -1) gsh = NULL;
    }
    if (gsh) {
        s->gxi = gsh->xi;
        s->vxi = vcap->xi;
        id<MTLFunction> gf = compile(@(gsh->msl), gsh->entry);
        NSError* gerr = nil;
        s->gs_cps = gf ? [dev newComputePipelineStateWithFunction:gf error:&gerr] : nil;
        if (!s->gs_cps) { fprintf(stderr, "[y0 d3d12] geometry shader pipeline failed: %s\n", gerr.localizedDescription.UTF8String); free(s); return NULL; }
    }
    NSMutableString* vsrc = gsh ? gs_pass_src(&s->gxi) : [@(dsh ? dsh->msl : vs->msl) mutableCopy];
    if (pass_layer >= 0 && !vs_write_layer(vsrc, pass_layer)) { fprintf(stderr, "[y0 d3d12] pass-through GS layer patch failed\n"); free(s); return NULL; }
    if (dsh && dsh->xi.nin) {
        [vsrc replaceOccurrencesOfString:@"patch(triangle, 0)" withString:[NSString stringWithFormat:@"patch(triangle, %d)", dsh->xi.nin] options:0 range:NSMakeRange(0, vsrc.length)];
        [vsrc replaceOccurrencesOfString:@"patch(quad, 0)" withString:[NSString stringWithFormat:@"patch(quad, %d)", dsh->xi.nin] options:0 range:NSMakeRange(0, vsrc.length)];
    }
    NSMutableString* psrc = ps ? [@(ps->msl) mutableCopy] : nil;
    if (ps) link_msl(vsrc, psrc, gsh ? gsh : dsh ? dsh : vs, ps);
    MTLRenderPipelineDescriptor* rd = [MTLRenderPipelineDescriptor new];
    rd.vertexFunction = compile(vsrc, gsh ? "main0" : dsh ? dsh->entry : vs->entry);
    if (ps) rd.fragmentFunction = compile(psrc, ps->entry);
    if (!rd.vertexFunction || (ps && !rd.fragmentFunction)) { free(s); return NULL; }
    MTLVertexDescriptor* vd = [MTLVertexDescriptor vertexDescriptor];
    uint32_t next_off[16] = { 0 };
    uint32_t used_attr = 0;
    for (uint32_t i = 0; i < g->il.NumElements; i++) {
        const D3D12_INPUT_ELEMENT_DESC* e = &g->il.pInputElementDescs[i];
        uint32_t slot = e->InputSlot & 15;
        uint32_t off = e->AlignedByteOffset == 0xffffffffu ? next_off[slot] : e->AlignedByteOffset;
        uint32_t fb = y0_pixel_bytes(e->Format);
        if (e->Format >= 5 && e->Format <= 8) fb = 12;
        next_off[slot] = off + fb;
        for (int k = 0; k < vs->nin; k++) {
            const y0_sig12* in = &vs->in[k];
            if (in->sysval || in->index != e->SemanticIndex || strcasecmp(in->name, e->SemanticName)) continue;
            MTLVertexFormat vf = y0_vtx_format(e->Format);
            if (vf == MTLVertexFormatInvalid) { fprintf(stderr, "[y0 d3d12] vertex format %u unsupported\n", e->Format); break; }
            vd.attributes[in->reg].format = vf;
            vd.attributes[in->reg].offset = off;
            vd.attributes[in->reg].bufferIndex = Y0_VB12_FIRST + slot;
            used_attr |= 1u << in->reg;
            MTLVertexBufferLayoutDescriptor* l = vd.layouts[Y0_VB12_FIRST + slot];
            l.stride = MTLBufferLayoutStrideDynamic;
            if (e->InputSlotClass == D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA) {
                l.stepFunction = e->InstanceDataStepRate ? MTLVertexStepFunctionPerInstance : MTLVertexStepFunctionConstant;
                l.stepRate = e->InstanceDataStepRate ? e->InstanceDataStepRate : 0;
            }
            s->vb_mask |= 1u << slot;
            break;
        }
    }
    int need_dummy = 0;
    for (int k = 0; k < vs->nin; k++) {
        const y0_sig12* in = &vs->in[k];
        if (in->sysval || (used_attr & (1u << in->reg))) continue;
        vd.attributes[in->reg].format = MTLVertexFormatFloat4;
        vd.attributes[in->reg].offset = 0;
        vd.attributes[in->reg].bufferIndex = 30;
        used_attr |= 1u << in->reg;
        need_dummy = 1;
    }
    if (need_dummy) { vd.layouts[30].stride = 16; vd.layouts[30].stepFunction = MTLVertexStepFunctionConstant; vd.layouts[30].stepRate = 0; }
    if (dsh) {
        MTLVertexDescriptor* tvd = [MTLVertexDescriptor vertexDescriptor];
        for (int i = 0; i < dsh->xi.nslots; i++) {
            const y0_spvx_slot* sl = &dsh->xi.slots[i];
            if (sl->patch || sl->loc < 0) continue;
            static const MTLVertexFormat ff[3][4] = {
                { MTLVertexFormatFloat, MTLVertexFormatFloat2, MTLVertexFormatFloat3, MTLVertexFormatFloat4 },
                { MTLVertexFormatInt, MTLVertexFormatInt2, MTLVertexFormatInt3, MTLVertexFormatInt4 },
                { MTLVertexFormatUInt, MTLVertexFormatUInt2, MTLVertexFormatUInt3, MTLVertexFormatUInt4 } };
            uint32_t kk = sl->kind == 2 ? 1 : sl->kind == 3 ? 2 : 0, cc = sl->comps ? sl->comps - 1 : 0;
            tvd.attributes[sl->loc].format = ff[kk][cc > 3 ? 3 : cc];
            tvd.attributes[sl->loc].offset = (NSUInteger)(sl->loc + 1) * 16;
            tvd.attributes[sl->loc].bufferIndex = 29;
        }
        tvd.layouts[29].stride = (NSUInteger)(s->hxi.stride ? s->hxi.stride : 1) * 16;
        tvd.layouts[29].stepFunction = MTLVertexStepFunctionPerPatchControlPoint;
        rd.vertexDescriptor = tvd;
        rd.tessellationPartitionMode = s->hxi.spacing == 1 ? MTLTessellationPartitionModeFractionalEven : s->hxi.spacing == 2 ? MTLTessellationPartitionModeFractionalOdd : MTLTessellationPartitionModeInteger;
        rd.tessellationFactorStepFunction = MTLTessellationFactorStepFunctionPerPatch;
        rd.tessellationOutputWindingOrder = s->hxi.cw ? MTLWindingCounterClockwise : MTLWindingClockwise;
        rd.tessellationFactorFormat = MTLTessellationFactorFormatHalf;
        rd.tessellationControlPointIndexType = MTLTessellationControlPointIndexTypeNone;
        rd.maxTessellationFactor = 64;
    }
    if (gsh || dsh) {
        MTLRenderPipelineDescriptor* cd = [MTLRenderPipelineDescriptor new];
        cd.vertexFunction = compile(@(vcap->msl), vcap->entry);
        cd.vertexDescriptor = vd;
        cd.rasterizationEnabled = NO;
        cd.inputPrimitiveTopology = MTLPrimitiveTopologyClassPoint;
        NSError* cerr = nil;
        s->cap_rps = cd.vertexFunction ? [dev newRenderPipelineStateWithDescriptor:cd error:&cerr] : nil;
        if (!s->cap_rps) { fprintf(stderr, "[y0 d3d12] vertex capture pipeline failed: %s\n", cerr.localizedDescription.UTF8String); free(s); return NULL; }
    } else rd.vertexDescriptor = vd;
    for (uint32_t i = 0; i < 8 && i < g->rtv.NumRenderTargets; i++) {
        MTLPixelFormat pf = g->rtv.RTFormats[i] ? y0_mtl_format(g->rtv.RTFormats[i], 0) : MTLPixelFormatInvalid;
        rd.colorAttachments[i].pixelFormat = pf;
        const D3D12_RENDER_TARGET_BLEND_DESC* b = &g->blend.RenderTarget[g->blend.IndependentBlendEnable ? i : 0];
        if (pf == MTLPixelFormatInvalid) continue;
        rd.colorAttachments[i].blendingEnabled = b->BlendEnable && !pf_is_int(pf);
        rd.colorAttachments[i].sourceRGBBlendFactor = y0_blend_factor(b->SrcBlend);
        rd.colorAttachments[i].destinationRGBBlendFactor = y0_blend_factor(b->DestBlend);
        rd.colorAttachments[i].rgbBlendOperation = bop_of(b->BlendOp);
        rd.colorAttachments[i].sourceAlphaBlendFactor = y0_blend_factor(b->SrcBlendAlpha);
        rd.colorAttachments[i].destinationAlphaBlendFactor = y0_blend_factor(b->DestBlendAlpha);
        rd.colorAttachments[i].alphaBlendOperation = bop_of(b->BlendOpAlpha);
        uint32_t m = b->RenderTargetWriteMask;
        rd.colorAttachments[i].writeMask = ((m & 1) ? MTLColorWriteMaskRed : 0) | ((m & 2) ? MTLColorWriteMaskGreen : 0) | ((m & 4) ? MTLColorWriteMaskBlue : 0) | ((m & 8) ? MTLColorWriteMaskAlpha : 0);
    }
    rd.alphaToCoverageEnabled = g->blend.AlphaToCoverageEnable != 0;
    if (g->dsv) {
        MTLPixelFormat dpf = res_format(g->dsv, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);
        if (is_depth(dpf)) {
            rd.depthAttachmentPixelFormat = dpf;
            if (has_stencil(dpf)) rd.stencilAttachmentPixelFormat = dpf;
            s->has_depth = 1;
            s->has_stencil = has_stencil(dpf);
        }
    }
    rd.rasterSampleCount = g->sd.Count ? g->sd.Count : 1;
    rd.inputPrimitiveTopology = g->topo == 1 ? MTLPrimitiveTopologyClassPoint : g->topo == 2 ? MTLPrimitiveTopologyClassLine : MTLPrimitiveTopologyClassTriangle;
    if (gsh) rd.inputPrimitiveTopology = s->gxi.out_topo == 1 ? MTLPrimitiveTopologyClassPoint : s->gxi.out_topo == 2 ? MTLPrimitiveTopologyClassLine : MTLPrimitiveTopologyClassTriangle;
    NSError* err = nil;
    s->rps = [dev newRenderPipelineStateWithDescriptor:rd error:&err];
    if (!s->rps) {
        fprintf(stderr, "[y0 d3d12] render pipeline failed: %s\n", err.localizedDescription.UTF8String);
        if (getenv("Y0_D3D12_DUMP")) fprintf(stderr, "VS:\n%s\nPS:\n%s\n", vsrc.UTF8String, psrc.UTF8String);
        free(s);
        return NULL;
    }
    if (s->has_depth) {
        MTLDepthStencilDescriptor* dd = [MTLDepthStencilDescriptor new];
        dd.depthCompareFunction = g->dsd.DepthEnable ? cmpf(g->dsd.DepthFunc) : MTLCompareFunctionAlways;
        dd.depthWriteEnabled = g->dsd.DepthEnable && g->dsd.DepthWriteMask == D3D12_DEPTH_WRITE_MASK_ALL;
        if (g->dsd.StencilEnable && s->has_stencil) {
            MTLStencilDescriptor* f = [MTLStencilDescriptor new];
            f.stencilFailureOperation = stop(g->dsd.FrontFace.StencilFailOp);
            f.depthFailureOperation = stop(g->dsd.FrontFace.StencilDepthFailOp);
            f.depthStencilPassOperation = stop(g->dsd.FrontFace.StencilPassOp);
            f.stencilCompareFunction = cmpf(g->dsd.FrontFace.StencilFunc);
            f.readMask = g->dsd.StencilReadMask;
            f.writeMask = g->dsd.StencilWriteMask;
            MTLStencilDescriptor* b = [MTLStencilDescriptor new];
            b.stencilFailureOperation = stop(g->dsd.BackFace.StencilFailOp);
            b.depthFailureOperation = stop(g->dsd.BackFace.StencilDepthFailOp);
            b.depthStencilPassOperation = stop(g->dsd.BackFace.StencilPassOp);
            b.stencilCompareFunction = cmpf(g->dsd.BackFace.StencilFunc);
            b.readMask = g->dsd.StencilReadMask;
            b.writeMask = g->dsd.StencilWriteMask;
            dd.frontFaceStencil = f;
            dd.backFaceStencil = b;
        }
        s->dss = [dev newDepthStencilStateWithDescriptor:dd];
    }
    s->cull = g->rast.CullMode == D3D12_CULL_MODE_FRONT ? MTLCullModeFront : g->rast.CullMode == D3D12_CULL_MODE_BACK ? MTLCullModeBack : MTLCullModeNone;
    s->fill = g->rast.FillMode == D3D12_FILL_MODE_WIREFRAME ? MTLTriangleFillModeLines : MTLTriangleFillModeFill;
    s->wind = g->rast.FrontCounterClockwise ? MTLWindingCounterClockwise : MTLWindingClockwise;
    s->clip = g->rast.DepthClipEnable ? MTLDepthClipModeClip : MTLDepthClipModeClamp;
    s->bias = (float)g->rast.DepthBias;
    s->slope = g->rast.SlopeScaledDepthBias;
    s->clamp = g->rast.DepthBiasClamp;
    build_ops(s, rs, vs, 0);
    if (ps) build_ops(s, rs, ps, 1);
    if (gsh) build_ops(s, rs, gsh, 3);
    if (hsh) build_ops(s, rs, hsh, 4);
    if (dsh) build_ops(s, rs, dsh, 5);
    *hr = HR_OK;
    return com_new(&cls_pso, s);
}

static void footprint(const D3D12_RESOURCE_DESC* d, uint32_t sub, uint64_t* offset, D3D12_PLACED_SUBRESOURCE_FOOTPRINT* fp, uint32_t* rows_out, uint64_t* rowsize_out, uint64_t* size_out) {
    if (d->Dimension == D3D12_RESOURCE_DIMENSION_BUFFER) {
        if (fp) { memset(fp, 0, sizeof *fp); fp->Offset = *offset; fp->Footprint.Width = (uint32_t)d->Width; fp->Footprint.Height = 1; fp->Footprint.Depth = 1; fp->Footprint.RowPitch = (uint32_t)((d->Width + 255) & ~255ull); }
        if (rows_out) *rows_out = 1;
        if (rowsize_out) *rowsize_out = d->Width;
        *size_out = d->Width;
        return;
    }
    uint32_t w0 = (uint32_t)d->Width, h0 = d->Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE1D ? 1 : d->Height, d0 = d->Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D ? d->DepthOrArraySize : 1;
    uint32_t full = 1, m = MAX(w0, MAX(h0, d0));
    while (m > 1) { m >>= 1; full++; }
    uint32_t mips = d->MipLevels ? d->MipLevels : full;
    uint32_t mip = sub % mips;
    uint32_t w = MAX(1, w0 >> mip), h = MAX(1, h0 >> mip), dd = MAX(1, d0 >> mip);
    uint32_t bw, bb;
    int blk = fmt_block(d->Format, &bw, &bb);
    if (d->Format >= 5 && d->Format <= 8) bb = 12;
    uint32_t cw = blk ? (w + 3) & ~3u : w, ch = blk ? (h + 3) & ~3u : h;
    uint64_t rowsize = (uint64_t)(cw / bw) * bb;
    uint32_t rows = ch / bw;
    uint32_t pitch = (uint32_t)((rowsize + 255) & ~255ull);
    if (fp) {
        fp->Offset = *offset;
        fp->Footprint.Format = d->Format;
        fp->Footprint.Width = cw;
        fp->Footprint.Height = ch;
        fp->Footprint.Depth = dd;
        fp->Footprint.RowPitch = pitch;
    }
    if (rows_out) *rows_out = rows;
    if (rowsize_out) *rowsize_out = rowsize;
    *size_out = (uint64_t)pitch * (rows * dd - 1) + rowsize;
}
static void copyable_footprints(const D3D12_RESOURCE_DESC* d, uint32_t first, uint32_t n, uint64_t base, D3D12_PLACED_SUBRESOURCE_FOOTPRINT* fps, uint32_t* rows, uint64_t* rowsizes, uint64_t* total) {
    uint64_t off = base, end = base;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t size;
        off = (off + 511) & ~511ull;
        footprint(d, first + i, &off, fps ? &fps[i] : NULL, rows ? &rows[i] : NULL, rowsizes ? &rowsizes[i] : NULL, &size);
        end = off + size;
        off = end;
    }
    if (total) *total = n ? end - base : 0;
}
static uint32_t sub_count(const D3D12_RESOURCE_DESC* d) {
    if (d->Dimension == D3D12_RESOURCE_DIMENSION_BUFFER) return 1;
    uint32_t w0 = (uint32_t)d->Width, h0 = d->Height, d0 = d->Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D ? d->DepthOrArraySize : 1;
    uint32_t full = 1, m = MAX(w0, MAX(h0, d0));
    while (m > 1) { m >>= 1; full++; }
    uint32_t mips = d->MipLevels ? d->MipLevels : full;
    uint32_t layers = d->Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D ? 1 : d->DepthOrArraySize;
    uint32_t planes = (d->Format == 45 || d->Format == 20 || d->Format == 44 || d->Format == 19) ? 2 : 1;
    return mips * layers * planes;
}
static void alloc_info(const D3D12_RESOURCE_DESC* d, uint64_t* size, uint64_t* align) {
    if (d->Dimension == D3D12_RESOURCE_DIMENSION_BUFFER) {
        MTLSizeAndAlign sa = [dev heapBufferSizeAndAlignWithLength:(NSUInteger)(d->Width ? d->Width : 1) options:MTLResourceStorageModePrivate];
        uint64_t n = d->Width > sa.size ? d->Width : sa.size;
        *size = (n + 0xffff) & ~0xffffull;
        *align = 0x10000;
        return;
    }
    uint64_t total;
    copyable_footprints(d, 0, sub_count(d), 0, NULL, NULL, NULL, &total);
    total *= d->SampleDesc.Count ? d->SampleDesc.Count : 1;
    *align = d->SampleDesc.Count > 1 ? 0x400000 : 0x10000;
    MTLPixelFormat pf = res_format(d->Format, d->Flags);
    if (pf != MTLPixelFormatInvalid) {
        uint32_t mips;
        MTLSizeAndAlign sa = [dev heapTextureSizeAndAlignWithDescriptor:tex_desc(d, pf, &mips)];
        if (sa.size > total) total = sa.size;
        if (sa.align > *align) *align = sa.align;
    }
    *size = (total + *align - 1) & ~(*align - 1);
}

static MTLTextureSwizzleChannels swz(uint32_t m) {
    static const MTLTextureSwizzle map[] = { MTLTextureSwizzleRed, MTLTextureSwizzleGreen, MTLTextureSwizzleBlue, MTLTextureSwizzleAlpha, MTLTextureSwizzleZero, MTLTextureSwizzleOne, MTLTextureSwizzleZero, MTLTextureSwizzleZero };
    return MTLTextureSwizzleChannelsMake(map[m & 7], map[(m >> 3) & 7], map[(m >> 6) & 7], map[(m >> 9) & 7]);
}
static id<MTLTexture> tex_view(r12* r, MTLPixelFormat pf, MTLTextureType type, uint32_t mip0, uint32_t nmips, uint32_t slice0, uint32_t nslices, uint32_t mapping) {
    if (!r->tex) return nil;
    uint32_t tm = (uint32_t)r->tex.mipmapLevelCount, tl = (uint32_t)(r->tex.textureType == MTLTextureType3D ? 1 : r->tex.arrayLength);
    if (r->tex.textureType == MTLTextureTypeCube || r->tex.textureType == MTLTextureTypeCubeArray) tl *= 6;
    if (mip0 >= tm) mip0 = tm - 1;
    if (nmips == 0xffffffffu || mip0 + nmips > tm) nmips = tm - mip0;
    if (slice0 >= tl) slice0 = tl - 1;
    if (!nslices || slice0 + nslices > tl) nslices = tl - slice0;
    if (!nmips) nmips = 1;
    if (is_depth(r->tex.pixelFormat) && pf != MTLPixelFormatX32_Stencil8) pf = r->tex.pixelFormat;
    if (pf == MTLPixelFormatInvalid) pf = r->tex.pixelFormat;
    if (mapping == 0x1688 && pf == r->tex.pixelFormat && type == r->tex.textureType && mip0 == 0 && nmips == tm && slice0 == 0 && nslices == tl) return r->tex;
    NSString* key = [NSString stringWithFormat:@"t%lu/%lu/%u/%u/%u/%u/%x", (unsigned long)pf, (unsigned long)type, mip0, nmips, slice0, nslices, mapping];
    @synchronized(r->views) {
        id<MTLTexture> t = r->views[key];
        if (t) return t;
        if (mapping == 0x1688) t = [r->tex newTextureViewWithPixelFormat:pf textureType:type levels:NSMakeRange(mip0, nmips) slices:NSMakeRange(slice0, nslices)];
        else t = [r->tex newTextureViewWithPixelFormat:pf textureType:type levels:NSMakeRange(mip0, nmips) slices:NSMakeRange(slice0, nslices) swizzle:swz(mapping)];
        if (t) r->views[key] = t;
        else fprintf(stderr, "[y0 d3d12] texture view failed (format %lu type %lu)\n", (unsigned long)pf, (unsigned long)type);
        return t;
    }
}
static MTLPixelFormat view_format(r12* r, uint32_t f) {
    if (!f) return r->tex ? r->tex.pixelFormat : MTLPixelFormatInvalid;
    if (f == 47 || f == 22) return MTLPixelFormatX32_Stencil8;
    return y0_mtl_format(f, 0);
}
static uint8_t dim_rtype(uint32_t dim) {
    static const uint8_t m[] = { 3, 1, 2, 7, 3, 8, 4, 4, 5, 6, 10 };
    return dim < sizeof m ? m[dim] : 3;
}
static void desc_finish(desc12* out, uint32_t dim) {
    if (out->tex) out->gid = res_id((__bridge id)out->tex);
    else if (out->kind == DK_SRV || out->kind == DK_UAV) out->gid = res_id(dummy_for(dim_rtype(dim)));
    if (out->kind == DK_SAMP && out->samp) out->gid = ((__bridge id<MTLSamplerState>)out->samp).gpuResourceID._impl;
    if (out->kind == DK_CBV && out->buf) out->gaddr = ((__bridge id<MTLBuffer>)out->buf).gpuAddress + out->off;
    else if (out->res && out->res->buf) out->gaddr = out->res->buf.gpuAddress + out->off;
    mirror_put(out, 1);
}
static void srv_make(y0_ctx* c) {
    desc12* out = (desc12*)c->r9;
    r12* r = RS(c->rdx);
    const D3D12_SHADER_RESOURCE_VIEW_DESC* d = (const D3D12_SHADER_RESOURCE_VIEW_DESC*)c->r8;
    if (!out) return;
    memset(out, 0, sizeof *out);
    out->kind = DK_SRV;
    out->res = r;
    if (!r) return;
    if (r->buf) {
        if (!d || d->ViewDimension != D3D12_SRV_DIMENSION_BUFFER) return;
        uint32_t stride = d->Buffer.StructureByteStride;
        MTLPixelFormat pf;
        uint32_t bpp;
        uint64_t off, n;
        if (stride) { pf = MTLPixelFormatR32Uint; bpp = 4; off = d->Buffer.FirstElement * stride; n = (uint64_t)d->Buffer.NumElements * stride / 4; }
        else if (d->Buffer.Flags & D3D12_BUFFER_SRV_FLAG_RAW) { pf = MTLPixelFormatR32Uint; bpp = 4; off = d->Buffer.FirstElement * 4; n = d->Buffer.NumElements; }
        else { pf = y0_mtl_format(d->Format, 0); bpp = y0_pixel_bytes(d->Format); if (d->Format >= 5 && d->Format <= 8) bpp = 12; off = d->Buffer.FirstElement * bpp; n = d->Buffer.NumElements; }
        out->tex = (__bridge void*)buffer_tex(r, off, pf, bpp, n, 0);
        out->off = off;
        return;
    }
    MTLTextureType type = r->tex.textureType;
    uint32_t mip0 = 0, nm = 0xffffffffu, s0 = 0, ns = 0, map = 0x1688;
    MTLPixelFormat pf = r->tex.pixelFormat;
    if (d) {
        pf = view_format(r, d->Format);
        map = d->Shader4ComponentMapping;
        switch (d->ViewDimension) {
        case D3D12_SRV_DIMENSION_TEXTURE1D: type = MTLTextureType2D; mip0 = d->Texture1D.MostDetailedMip; nm = d->Texture1D.MipLevels; ns = 1; break;
        case D3D12_SRV_DIMENSION_TEXTURE1DARRAY: type = MTLTextureType2DArray; mip0 = d->Texture1DArray.MostDetailedMip; nm = d->Texture1DArray.MipLevels; s0 = d->Texture1DArray.FirstArraySlice; ns = d->Texture1DArray.ArraySize; break;
        case D3D12_SRV_DIMENSION_TEXTURE2D: type = MTLTextureType2D; mip0 = d->Texture2D.MostDetailedMip; nm = d->Texture2D.MipLevels; ns = 1; break;
        case D3D12_SRV_DIMENSION_TEXTURE2DARRAY: type = MTLTextureType2DArray; mip0 = d->Texture2DArray.MostDetailedMip; nm = d->Texture2DArray.MipLevels; s0 = d->Texture2DArray.FirstArraySlice; ns = d->Texture2DArray.ArraySize; break;
        case D3D12_SRV_DIMENSION_TEXTURE2DMS: type = MTLTextureType2DMultisample; ns = 1; break;
        case D3D12_SRV_DIMENSION_TEXTURE2DMSARRAY: type = MTLTextureType2DMultisampleArray; s0 = d->Texture2DMSArray.FirstArraySlice; ns = d->Texture2DMSArray.ArraySize; break;
        case D3D12_SRV_DIMENSION_TEXTURE3D: type = MTLTextureType3D; mip0 = d->Texture3D.MostDetailedMip; nm = d->Texture3D.MipLevels; break;
        case D3D12_SRV_DIMENSION_TEXTURECUBE: type = MTLTextureTypeCube; mip0 = d->TextureCube.MostDetailedMip; nm = d->TextureCube.MipLevels; ns = 6; break;
        case D3D12_SRV_DIMENSION_TEXTURECUBEARRAY: type = MTLTextureTypeCubeArray; mip0 = d->TextureCubeArray.MostDetailedMip; nm = d->TextureCubeArray.MipLevels; s0 = d->TextureCubeArray.First2DArrayFace; ns = d->TextureCubeArray.NumCubes * 6; break;
        default: break;
        }
    }
    if (type == MTLTextureType2DArray && r->tex.textureType == MTLTextureType2D) type = MTLTextureType2DArray;
    if (pf == MTLPixelFormatX32_Stencil8) {
        static const uint32_t plane[4] = { 4, 0, 4, 5 };
        uint32_t m = 0x1000;
        for (int i = 0; i < 4; i++) { uint32_t s = (map >> (3 * i)) & 7; m |= (s < 4 ? plane[s] : s) << (3 * i); }
        map = m;
    }
    out->tex = (__bridge void*)tex_view(r, pf, type, mip0, nm, s0, ns, map);
}
M(dev_CreateShaderResourceView) {
    srv_make(c);
    const D3D12_SHADER_RESOURCE_VIEW_DESC* d = (const D3D12_SHADER_RESOURCE_VIEW_DESC*)c->r8;
    if (c->r9) desc_finish((desc12*)c->r9, d ? d->ViewDimension : 4);
}
static void uav_make(y0_ctx* c) {
    desc12* out = (desc12*)ARG(c, 4);
    r12* r = RS(c->rdx);
    const D3D12_UNORDERED_ACCESS_VIEW_DESC* d = (const D3D12_UNORDERED_ACCESS_VIEW_DESC*)c->r9;
    if (!out) return;
    memset(out, 0, sizeof *out);
    out->kind = DK_UAV;
    out->res = r;
    if (!r) return;
    if (r->buf) {
        if (!d || d->ViewDimension != D3D12_UAV_DIMENSION_BUFFER) return;
        uint32_t stride = d->Buffer.StructureByteStride;
        MTLPixelFormat pf;
        uint32_t bpp;
        uint64_t off, n;
        if (stride) { pf = MTLPixelFormatR32Uint; bpp = 4; off = d->Buffer.FirstElement * stride; n = (uint64_t)d->Buffer.NumElements * stride / 4; }
        else if (d->Buffer.Flags & D3D12_BUFFER_UAV_FLAG_RAW) { pf = MTLPixelFormatR32Uint; bpp = 4; off = d->Buffer.FirstElement * 4; n = d->Buffer.NumElements; }
        else { pf = y0_mtl_format(d->Format, 0); bpp = y0_pixel_bytes(d->Format); off = d->Buffer.FirstElement * bpp; n = d->Buffer.NumElements; }
        out->tex = (__bridge void*)buffer_tex(r, off, pf, bpp, n, 1);
        out->buf = (__bridge void*)r->buf;
        out->off = off;
        return;
    }
    MTLTextureType type = r->tex.textureType;
    uint32_t mip0 = 0, s0 = 0, ns = 0;
    MTLPixelFormat pf = r->tex.pixelFormat;
    if (d) {
        pf = view_format(r, d->Format);
        switch (d->ViewDimension) {
        case D3D12_UAV_DIMENSION_TEXTURE1D: type = MTLTextureType2D; mip0 = d->Texture1D.MipSlice; ns = 1; break;
        case D3D12_UAV_DIMENSION_TEXTURE1DARRAY: type = MTLTextureType2DArray; mip0 = d->Texture1DArray.MipSlice; s0 = d->Texture1DArray.FirstArraySlice; ns = d->Texture1DArray.ArraySize; break;
        case D3D12_UAV_DIMENSION_TEXTURE2D: type = MTLTextureType2D; mip0 = d->Texture2D.MipSlice; ns = 1; break;
        case D3D12_UAV_DIMENSION_TEXTURE2DARRAY: type = MTLTextureType2DArray; mip0 = d->Texture2DArray.MipSlice; s0 = d->Texture2DArray.FirstArraySlice; ns = d->Texture2DArray.ArraySize; break;
        case D3D12_UAV_DIMENSION_TEXTURE3D: type = MTLTextureType3D; mip0 = d->Texture3D.MipSlice; break;
        default: break;
        }
    }
    out->tex = (__bridge void*)tex_view(r, pf, type, mip0, 1, s0, ns, 0x1688);
}
M(dev_CreateUnorderedAccessView) {
    uav_make(c);
    const D3D12_UNORDERED_ACCESS_VIEW_DESC* d = (const D3D12_UNORDERED_ACCESS_VIEW_DESC*)c->r9;
    if (ARG(c, 4)) desc_finish((desc12*)ARG(c, 4), d ? d->ViewDimension : 4);
}
static void cbv_make(y0_ctx* c) {
    const D3D12_CONSTANT_BUFFER_VIEW_DESC* d = (const D3D12_CONSTANT_BUFFER_VIEW_DESC*)c->rdx;
    desc12* out = (desc12*)c->r8;
    if (!out) return;
    memset(out, 0, sizeof *out);
    out->kind = DK_CBV;
    if (!d) return;
    uint64_t off = 0;
    r12* r = va_find(d->BufferLocation, &off);
    if (!r) return;
    out->res = r;
    out->buf = (__bridge void*)r->buf;
    out->off = off;
    out->size = d->SizeInBytes;
}
M(dev_CreateConstantBufferView) { cbv_make(c); if (c->r8) desc_finish((desc12*)c->r8, 0); }
static void rtv_like(desc12* out, r12* r, uint32_t kind, uint32_t fmt, uint32_t dim, const uint32_t* u, int is_dsv) {
    memset(out, 0, sizeof *out);
    out->kind = kind;
    out->res = r;
    if (!r || !r->tex) return;
    uint32_t mip = 0, slice = 0, n = 1;
    if (u) {
        if (!is_dsv) {
            switch (dim) {
            case 2: mip = u[0]; break;
            case 3: mip = u[0]; slice = u[1]; n = u[2]; break;
            case 4: mip = u[0]; break;
            case 5: mip = u[0]; slice = u[1]; n = u[2]; break;
            case 7: slice = u[0]; n = u[1]; break;
            case 8: mip = u[0]; slice = u[1]; n = u[2]; break;
            }
        } else {
            switch (dim) {
            case 1: mip = u[0]; break;
            case 2: mip = u[0]; slice = u[1]; n = u[2]; break;
            case 3: mip = u[0]; break;
            case 4: mip = u[0]; slice = u[1]; n = u[2]; break;
            case 6: slice = u[0]; n = u[1]; break;
            }
        }
    } else if (r->tex.textureType != MTLTextureType3D) n = r->layers;
    else n = ~0u;
    id<MTLTexture> t = r->tex;
    MTLPixelFormat pf = fmt ? (is_dsv ? res_format(fmt, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL) : y0_mtl_format(fmt, 0)) : r->tex.pixelFormat;
    uint32_t total = t.textureType == MTLTextureType3D ? (uint32_t)MAX(t.depth >> mip, 1) : t.textureType == MTLTextureTypeCube ? 6 : t.textureType == MTLTextureTypeCubeArray ? (uint32_t)t.arrayLength * 6 : (uint32_t)t.arrayLength;
    if (slice >= total) slice = 0;
    if (!n || n > total - slice) n = total - slice;
    if (n > 1 && t.textureType != MTLTextureType3D) {
        t = tex_view(r, pf != MTLPixelFormatInvalid && !is_depth(t.pixelFormat) ? pf : t.pixelFormat, MTLTextureType2DArray, mip, 1, slice, n, 0x1688);
        mip = slice = 0;
    } else if (!is_depth(t.pixelFormat) && pf != MTLPixelFormatInvalid && pf != t.pixelFormat) t = tex_view(r, pf, t.textureType, 0, 0xffffffffu, 0, 0, 0x1688);
    out->tex = (__bridge void*)t;
    out->level = mip;
    out->slice = slice;
    out->nslices = n;
    out->fmt = fmt;
}
M(dev_CreateRenderTargetView) {
    const D3D12_RENDER_TARGET_VIEW_DESC* d = (const D3D12_RENDER_TARGET_VIEW_DESC*)c->r8;
    if (!c->r9) return;
    rtv_like((desc12*)c->r9, RS(c->rdx), DK_RTV, d ? d->Format : 0, d ? d->ViewDimension : 0, d ? (const uint32_t*)((const uint8_t*)d + 8) : NULL, 0);
}
M(dev_CreateDepthStencilView) {
    const D3D12_DEPTH_STENCIL_VIEW_DESC* d = (const D3D12_DEPTH_STENCIL_VIEW_DESC*)c->r8;
    if (!c->r9) return;
    rtv_like((desc12*)c->r9, RS(c->rdx), DK_DSV, d ? d->Format : 0, d ? d->ViewDimension : 0, d ? (const uint32_t*)((const uint8_t*)d + 12) : NULL, 1);
}
M(dev_CreateSampler) {
    const D3D12_SAMPLER_DESC* d = (const D3D12_SAMPLER_DESC*)c->rdx;
    desc12* out = (desc12*)c->r8;
    if (!out || !d) return;
    memset(out, 0, sizeof *out);
    out->kind = DK_SAMP;
    out->samp = (__bridge void*)make_sampler(d->Filter, d->AddressU, d->AddressV, d->AddressW, d->MaxAnisotropy, d->ComparisonFunc, d->BorderColor, d->MinLOD, d->MaxLOD);
    desc_finish(out, 0);
}
M(dev_CopyDescriptors) {
    uint32_t nd = (uint32_t)c->rdx, ns = (uint32_t)ARG(c, 4);
    const uint64_t* ds = (const uint64_t*)c->r8;
    const uint32_t* dsz = (const uint32_t*)c->r9;
    const uint64_t* ss = (const uint64_t*)ARG(c, 5);
    const uint32_t* ssz = (const uint32_t*)ARG(c, 6);
    uint32_t di = 0, dk = 0, si = 0, sk = 0;
    while (di < nd && si < ns) {
        uint32_t dn = dsz ? dsz[di] : 1, sn = ssz ? ssz[si] : 1;
        if (dk >= dn) { di++; dk = 0; continue; }
        if (sk >= sn) { si++; sk = 0; continue; }
        uint32_t run = dn - dk < sn - sk ? dn - dk : sn - sk;
        memmove((desc12*)ds[di] + dk, (const desc12*)ss[si] + sk, run * sizeof(desc12));
        mirror_put((desc12*)ds[di] + dk, run);
        dk += run;
        sk += run;
    }
}
M(dev_CopyDescriptorsSimple) {
    uint32_t n = (uint32_t)c->rdx;
    if (n && c->r8 && c->r9) { memmove((void*)c->r8, (const void*)c->r9, n * sizeof(desc12)); mirror_put((const desc12*)c->r8, n); }
}
M(dev_GetDescriptorHandleIncrementSize) { RET(c, sizeof(desc12)); }
M(dev_CreateDescriptorHeap) {
    const D3D12_DESCRIPTOR_HEAP_DESC* d = (const D3D12_DESCRIPTOR_HEAP_DESC*)c->rdx;
    if (!d) { RET(c, E_INVALIDARG_); return; }
    dh12* h = calloc(1, sizeof *h);
    h->d = *d;
    h->mem = calloc(d->NumDescriptors ? d->NumDescriptors : 1, sizeof(desc12));
    if ((d->Flags & D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE) && d->Type <= D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER) {
        NSUInteger len = (NSUInteger)(d->NumDescriptors ? d->NumDescriptors : 1) * 8;
        h->ids = [dev newBufferWithLength:len options:MTLResourceStorageModeShared];
        h->addrs = [dev newBufferWithLength:len options:MTLResourceStorageModeShared];
    }
    hmap_add(h);
    com_out(c->r9, com_new(&cls_dheap, h));
    RET(c, HR_OK);
}
M(dev_CreateRootSignature) {
    com_obj* o = make_rsig((const void*)c->r8, (size_t)c->r9);
    if (!o) { com_out(ARG(c, 5), NULL); RET(c, E_INVALIDARG_); return; }
    com_out(ARG(c, 5), o);
    RET(c, HR_OK);
}
M(dev_CreateCommandQueue) {
    q12* q = calloc(1, sizeof *q);
    if (c->rdx) q->d = *(const D3D12_COMMAND_QUEUE_DESC*)c->rdx;
    q->q = [dev newCommandQueueWithMaxCommandBufferCount:256];
    if (resid) [q->q addResidencySet:resid];
    q->fence = [dev newFence];
    pthread_mutex_init(&q->lk, NULL);
    com_out(c->r9, com_new(&cls_queue, q));
    RET(c, HR_OK);
}
M(dev_CreateCommandAllocator) { com_out(c->r9, com_new(&cls_alloc, NULL)); RET(c, HR_OK); }
static com_obj* new_list(int type, com_obj* pso, int open) {
    cl12* l = calloc(1, sizeof *l);
    l->ops = [NSMutableArray array];
    l->type = type;
    l->open = open;
    com_obj* o = com_new(&cls_list, l);
    l->self = o;
    if (pso) { pso12* s = pso->host; [l->ops addObject:[(op12)^(rp12* p) { p->pso = s; } copy]]; }
    return o;
}
M(dev_CreateCommandList) { com_out(ARG(c, 6), new_list((int)c->r8, O(ARG(c, 4)), 1)); RET(c, HR_OK); }
M(dev_CreateCommandList1) { com_out(ARG(c, 5), new_list((int)c->r8, NULL, 0)); RET(c, HR_OK); }
M(dev_CreateGraphicsPipelineState) {
    gdesc g;
    gdesc_from_graphics(&g, (const D3D12_GRAPHICS_PIPELINE_STATE_DESC*)c->rdx);
    HRESULT hr;
    com_obj* o = make_pso(&g, &hr);
    com_out(c->r9, o);
    RET(c, o ? HR_OK : hr);
}
M(dev_CreateComputePipelineState) {
    const D3D12_COMPUTE_PIPELINE_STATE_DESC* d = (const D3D12_COMPUTE_PIPELINE_STATE_DESC*)c->rdx;
    gdesc g;
    gdesc_defaults(&g);
    g.rs = (com_obj*)d->pRootSignature;
    g.cs = d->CS;
    g.compute = 1;
    HRESULT hr;
    com_obj* o = make_pso(&g, &hr);
    com_out(c->r9, o);
    RET(c, o ? HR_OK : hr);
}
M(dev_CreatePipelineState) {
    const D3D12_PIPELINE_STATE_STREAM_DESC* d = (const D3D12_PIPELINE_STATE_STREAM_DESC*)c->rdx;
    gdesc g;
    if (!d || !gdesc_from_stream(&g, d->pPipelineStateSubobjectStream, d->SizeInBytes)) { com_out(c->r9, NULL); RET(c, E_INVALIDARG_); return; }
    HRESULT hr;
    com_obj* o = make_pso(&g, &hr);
    com_out(c->r9, o);
    RET(c, o ? HR_OK : hr);
}
static void committed(y0_ctx* c, const D3D12_HEAP_PROPERTIES* hp, const D3D12_RESOURCE_DESC* d, uint64_t out) {
    if (!d) { RET(c, E_INVALIDARG_); return; }
    if (!out) { RET(c, S_FALSE_); return; }
    uint32_t heap = hp ? hp->Type : 1;
    if (heap == D3D12_HEAP_TYPE_CUSTOM && hp->CPUPageProperty != D3D12_CPU_PAGE_PROPERTY_NOT_AVAILABLE) heap = D3D12_HEAP_TYPE_UPLOAD;
    HRESULT hr;
    com_obj* o = make_resource(d, heap, &hr);
    com_out(out, o);
    RET(c, hr);
}
M(dev_CreateCommittedResource) { committed(c, (const D3D12_HEAP_PROPERTIES*)c->rdx, (const D3D12_RESOURCE_DESC*)c->r9, ARG(c, 7)); }
M(dev_CreateCommittedResource1) { committed(c, (const D3D12_HEAP_PROPERTIES*)c->rdx, (const D3D12_RESOURCE_DESC*)c->r9, ARG(c, 8)); }
M(dev_CreateCommittedResource2) { committed(c, (const D3D12_HEAP_PROPERTIES*)c->rdx, (const D3D12_RESOURCE_DESC*)c->r9, ARG(c, 8)); }
static HRESULT make_heap(const D3D12_HEAP_DESC* d, uint64_t out) {
    if (!d || !d->SizeInBytes) { com_out(out, NULL); return E_INVALIDARG_; }
    heap12* h = calloc(1, sizeof *h);
    h->d = *d;
    if (!h->d.Alignment) h->d.Alignment = 0x10000;
    uint32_t type = d->Properties.Type;
    if (type == D3D12_HEAP_TYPE_CUSTOM) type = d->Properties.CPUPageProperty == D3D12_CPU_PAGE_PROPERTY_NOT_AVAILABLE ? D3D12_HEAP_TYPE_DEFAULT : D3D12_HEAP_TYPE_UPLOAD;
    MTLHeapDescriptor* hd = [MTLHeapDescriptor new];
    hd.type = MTLHeapTypePlacement;
    hd.size = (NSUInteger)((d->SizeInBytes + 0xffff) & ~0xffffull);
    hd.storageMode = type == D3D12_HEAP_TYPE_DEFAULT ? MTLStorageModePrivate : MTLStorageModeShared;
    hd.cpuCacheMode = type == D3D12_HEAP_TYPE_UPLOAD ? MTLCPUCacheModeWriteCombined : MTLCPUCacheModeDefaultCache;
    hd.hazardTrackingMode = MTLHazardTrackingModeTracked;
    h->mh = [dev newHeapWithDescriptor:hd];
    if (!h->mh) { free(h); com_out(out, NULL); return E_OUTOFMEMORY; }
    resid_add(h->mh);
    com_out(out, com_new(&cls_heap, h));
    return HR_OK;
}
M(dev_CreateHeap) { RET(c, make_heap((const D3D12_HEAP_DESC*)c->rdx, c->r9)); }
M(dev_CreateHeap1) { RET(c, make_heap((const D3D12_HEAP_DESC*)c->rdx, ARG(c, 4))); }
static void placed(y0_ctx* c, uint64_t out) {
    com_obj* ho = O(c->rdx);
    heap12* h = ho ? ho->host : NULL;
    const D3D12_RESOURCE_DESC* d = (const D3D12_RESOURCE_DESC*)c->r9;
    if (!h || !d) { RET(c, E_INVALIDARG_); return; }
    if (!out) { RET(c, S_FALSE_); return; }
    uint32_t heap = h->d.Properties.Type;
    if (heap == D3D12_HEAP_TYPE_CUSTOM) heap = h->d.Properties.CPUPageProperty == D3D12_CPU_PAGE_PROPERTY_NOT_AVAILABLE ? D3D12_HEAP_TYPE_DEFAULT : D3D12_HEAP_TYPE_UPLOAD;
    HRESULT hr;
    com_obj* o = make_resource_in(d, heap, &hr, h->mh, c->r8);
    com_out(out, o);
    RET(c, hr);
}
M(dev_CreatePlacedResource) { placed(c, ARG(c, 7)); }
M(dev_CreatePlacedResource1) { placed(c, ARG(c, 7)); }
M(dev_CreateReservedResource) { com_out(ARG(c, 5), NULL); RET(c, E_NOTIMPL_); }
M(dev_CreateFence) {
    f12* f = calloc(1, sizeof *f);
    f->ev = [dev newSharedEvent];
    f->ev.signaledValue = c->rdx;
    com_out(ARG(c, 4), com_new(&cls_fence, f));
    RET(c, HR_OK);
}
M(dev_GetDeviceRemovedReason) { RET(c, HR_OK); }
M(dev_GetCopyableFootprints) {
    copyable_footprints((const D3D12_RESOURCE_DESC*)c->rdx, (uint32_t)c->r8, (uint32_t)c->r9, ARG(c, 4), (D3D12_PLACED_SUBRESOURCE_FOOTPRINT*)ARG(c, 5), (uint32_t*)ARG(c, 6), (uint64_t*)ARG(c, 7), (uint64_t*)ARG(c, 8));
}
M(dev_GetResourceAllocationInfo) {
    D3D12_RESOURCE_ALLOCATION_INFO* out = (D3D12_RESOURCE_ALLOCATION_INFO*)c->rdx;
    uint32_t n = (uint32_t)c->r9;
    const D3D12_RESOURCE_DESC* d = (const D3D12_RESOURCE_DESC*)ARG(c, 4);
    uint64_t total = 0, align = 0x10000;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t s, a;
        alloc_info(&d[i], &s, &a);
        if (a > align) align = a;
        total = ((total + a - 1) & ~(a - 1)) + s;
    }
    out->SizeInBytes = total;
    out->Alignment = align;
    RET(c, c->rdx);
}
static void alloc_info_n(y0_ctx* c, size_t stride) {
    D3D12_RESOURCE_ALLOCATION_INFO* out = (D3D12_RESOURCE_ALLOCATION_INFO*)c->rdx;
    uint32_t n = (uint32_t)c->r9;
    const uint8_t* d = (const uint8_t*)ARG(c, 4);
    D3D12_RESOURCE_ALLOCATION_INFO1* info = (D3D12_RESOURCE_ALLOCATION_INFO1*)ARG(c, 5);
    uint64_t total = 0, align = 0x10000;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t s, a;
        alloc_info((const D3D12_RESOURCE_DESC*)(d + i * stride), &s, &a);
        if (a > align) align = a;
        total = (total + a - 1) & ~(a - 1);
        if (info) { info[i].Offset = total; info[i].Alignment = a; info[i].SizeInBytes = s; }
        total += s;
    }
    out->SizeInBytes = total;
    out->Alignment = align;
    RET(c, c->rdx);
}
M(dev_GetResourceAllocationInfo1) { alloc_info_n(c, sizeof(D3D12_RESOURCE_DESC)); }
M(dev_GetResourceAllocationInfo2) { alloc_info_n(c, sizeof(D3D12_RESOURCE_DESC1)); }
M(dev_CreateCommandQueue1) { y0_ctx t = *c; t.r8 = c->r9; t.r9 = ARG(c, 4); dev_CreateCommandQueue(&t); c->rax = t.rax; }
M(dev_SetBackgroundProcessingMode) {
    if (c->r9) { y0_ctx t = { 0 }; t.rcx = c->r9; y0_host_impl("kernel32", "SetEvent")(&t); }
    if (ARG(c, 4)) *(uint32_t*)ARG(c, 4) = 0;
    RET(c, HR_OK);
}
M(dev_CheckDriverMatchingIdentifier) { RET(c, D3D12_DRIVER_MATCHING_IDENTIFIER_UNSUPPORTED_TYPE); }
M(dev_GetCustomHeapProperties) {
    D3D12_HEAP_PROPERTIES* out = (D3D12_HEAP_PROPERTIES*)c->rdx;
    uint32_t type = (uint32_t)c->r9;
    memset(out, 0, sizeof *out);
    out->Type = D3D12_HEAP_TYPE_CUSTOM;
    out->CPUPageProperty = type == D3D12_HEAP_TYPE_DEFAULT ? D3D12_CPU_PAGE_PROPERTY_NOT_AVAILABLE : type == D3D12_HEAP_TYPE_UPLOAD ? D3D12_CPU_PAGE_PROPERTY_WRITE_COMBINE : D3D12_CPU_PAGE_PROPERTY_WRITE_BACK;
    out->MemoryPoolPreference = D3D12_MEMORY_POOL_L0;
    out->CreationNodeMask = out->VisibleNodeMask = 1;
    RET(c, c->rdx);
}
M(dev_CreateQueryHeap) {
    const D3D12_QUERY_HEAP_DESC* d = (const D3D12_QUERY_HEAP_DESC*)c->rdx;
    qh12* q = calloc(1, sizeof *q);
    q->type = d->Type == D3D12_QUERY_HEAP_TYPE_TIMESTAMP || d->Type == D3D12_QUERY_HEAP_TYPE_COPY_QUEUE_TIMESTAMP ? 1 : d->Type == D3D12_QUERY_HEAP_TYPE_OCCLUSION ? 0 : d->Type == D3D12_QUERY_HEAP_TYPE_PIPELINE_STATISTICS ? 3 : d->Type == D3D12_QUERY_HEAP_TYPE_SO_STATISTICS ? 4 : 0;
    if (d->Type == D3D12_QUERY_HEAP_TYPE_OCCLUSION) q->type = 0;
    q->count = d->Count;
    q->vals = calloc(d->Count ? d->Count : 1, 8);
    if (d->Type == D3D12_QUERY_HEAP_TYPE_OCCLUSION) q->vis = [dev newBufferWithLength:(d->Count ? d->Count : 1) * 8 options:MTLResourceStorageModePrivate];
    com_out(c->r9, com_new(&cls_qheap, q));
    RET(c, HR_OK);
}
M(dev_CreateCommandSignature) {
    const D3D12_COMMAND_SIGNATURE_DESC* d = (const D3D12_COMMAND_SIGNATURE_DESC*)c->rdx;
    sig12* s = calloc(1, sizeof *s);
    s->stride = d->ByteStride;
    s->nargs = d->NumArgumentDescs < 16 ? d->NumArgumentDescs : 16;
    memcpy(s->args, d->pArgumentDescs, s->nargs * sizeof *s->args);
    com_out(ARG(c, 4), com_new(&cls_csig, s));
    RET(c, HR_OK);
}
M(dev_GetAdapterLuid) { uint32_t* l = (uint32_t*)c->rdx; uint64_t id = dev.registryID; l[0] = (uint32_t)id ? (uint32_t)id : 1; l[1] = (uint32_t)(id >> 32); RET(c, c->rdx); }
M(dev_GetNodeCount) { RET(c, 1); }
M(dev_CreateSharedHandle) { RET(c, E_NOTIMPL_); }
M(dev_MakeResident) { RET(c, HR_OK); }
M(dev_Evict) { RET(c, HR_OK); }
M(dev_SetStablePowerState) { RET(c, HR_OK); }
M(dev_GetResourceTiling) {
    if (c->r8) *(uint32_t*)c->r8 = 0;
    if (ARG(c, 5)) *(uint32_t*)ARG(c, 5) = 0;
    if (c->r9) memset((void*)c->r9, 0, 16);
    if (ARG(c, 4)) memset((void*)ARG(c, 4), 0, 12);
}
M(dev_CreatePipelineLibrary) { com_out(ARG(c, 4), NULL); RET(c, DXGI_ERROR_UNSUPPORTED_); }
M(dev_SetEventOnMultipleFenceCompletion) {
    com_obj* const* fs = (com_obj* const*)c->rdx;
    const uint64_t* vals = (const uint64_t*)c->r8;
    uint32_t n = (uint32_t)c->r9, any = (uint32_t)ARG(c, 4);
    uint64_t h = ARG(c, 5);
    for (uint32_t i = 0; i < n; i++) {
        f12* f = fs[i]->host;
        int done = fence_value(f) >= vals[i];
        if (any && done) { win_set_event(h); RET(c, HR_OK); return; }
    }
    __block _Atomic int left = (int)n;
    for (uint32_t i = 0; i < n; i++) {
        f12* f = fs[i]->host;
        [f->ev notifyListener:listener atValue:vals[i] block:^(id<MTLSharedEvent> e, uint64_t x) { if (any || --left == 0) win_set_event(h); }];
    }
    RET(c, HR_OK);
}
M(dev_SetResidencyPriority) { RET(c, HR_OK); }
M(dev_EnqueueMakeResident) {
    com_obj* f = O(ARG(c, 4));
    if (f) ((f12*)f->host)->ev.signaledValue = ARG(c, 5);
    RET(c, HR_OK);
}
M(dev_OpenExistingHeapFromAddress) { com_out(c->r9, NULL); RET(c, E_NOTIMPL_); }
static const uint32_t dev_iids[] = { 0x189819f1, 0x77acce80, 0x30baa41e, 0x81dadc15, 0xe865df17, 0x8b4f173b, 0xc70b221b, 0x5c014b53, 0x9218e6bb, 0x4c80e962, 0xc4fec28f, 0x00000000 };
M(dev_QueryInterface) { qi_list(c, dev_iids, sizeof dev_iids / 4); }

static void fill_bits(void* p, size_t n) { memset(p, 0, n); }
M(dev_CheckFeatureSupport) {
    uint32_t f = (uint32_t)c->rdx;
    uint8_t* d = (uint8_t*)c->r8;
    uint32_t size = (uint32_t)c->r9;
    if (!d) { RET(c, E_INVALIDARG_); return; }
    switch (f) {
    case D3D12_FEATURE_D3D12_OPTIONS: {
        D3D12_FEATURE_DATA_D3D12_OPTIONS* o = (D3D12_FEATURE_DATA_D3D12_OPTIONS*)d;
        if (size < sizeof *o) break;
        fill_bits(o, sizeof *o);
        o->ResourceBindingTier = D3D12_RESOURCE_BINDING_TIER_3;
        o->TiledResourcesTier = D3D12_TILED_RESOURCES_TIER_NOT_SUPPORTED;
        o->ResourceHeapTier = D3D12_RESOURCE_HEAP_TIER_2;
        o->TypedUAVLoadAdditionalFormats = 1;
        o->VPAndRTArrayIndexFromAnyShaderFeedingRasterizerSupportedWithoutGSEmulation = 1;
        o->MaxGPUVirtualAddressBitsPerResource = 40;
        RET(c, HR_OK);
        return;
    }
    case D3D12_FEATURE_ARCHITECTURE: case D3D12_FEATURE_ARCHITECTURE1: {
        D3D12_FEATURE_DATA_ARCHITECTURE1* a = (D3D12_FEATURE_DATA_ARCHITECTURE1*)d;
        uint32_t node = a->NodeIndex;
        fill_bits(a, size < sizeof *a ? size : sizeof *a);
        a->NodeIndex = node;
        a->UMA = 1;
        a->CacheCoherentUMA = 1;
        RET(c, HR_OK);
        return;
    }
    case D3D12_FEATURE_FEATURE_LEVELS: {
        D3D12_FEATURE_DATA_FEATURE_LEVELS* l = (D3D12_FEATURE_DATA_FEATURE_LEVELS*)d;
        uint32_t best = 0;
        for (uint32_t i = 0; i < l->NumFeatureLevels; i++) if (l->pFeatureLevelsRequested[i] <= 0xc000 && l->pFeatureLevelsRequested[i] > best) best = l->pFeatureLevelsRequested[i];
        l->MaxSupportedFeatureLevel = best;
        RET(c, HR_OK);
        return;
    }
    case D3D12_FEATURE_FORMAT_SUPPORT: {
        D3D12_FEATURE_DATA_FORMAT_SUPPORT* s = (D3D12_FEATURE_DATA_FORMAT_SUPPORT*)d;
        MTLPixelFormat pf = y0_mtl_format(s->Format, 0);
        s->Support1 = s->Support2 = 0;
        if (!s->Format) { s->Support1 = D3D12_FORMAT_SUPPORT1_BUFFER; RET(c, HR_OK); return; }
        if (pf == MTLPixelFormatInvalid && y0_vtx_format(s->Format) == MTLVertexFormatInvalid) { RET(c, E_FAIL_); return; }
        uint32_t s1 = D3D12_FORMAT_SUPPORT1_BUFFER | D3D12_FORMAT_SUPPORT1_TEXTURE1D | D3D12_FORMAT_SUPPORT1_TEXTURE2D | D3D12_FORMAT_SUPPORT1_TEXTURE3D | D3D12_FORMAT_SUPPORT1_TEXTURECUBE |
                      D3D12_FORMAT_SUPPORT1_SHADER_LOAD | D3D12_FORMAT_SUPPORT1_SHADER_SAMPLE | D3D12_FORMAT_SUPPORT1_MIP | D3D12_FORMAT_SUPPORT1_SHADER_GATHER | D3D12_FORMAT_SUPPORT1_CAST_WITHIN_BIT_LAYOUT;
        if (y0_vtx_format(s->Format) != MTLVertexFormatInvalid) s1 |= D3D12_FORMAT_SUPPORT1_IA_VERTEX_BUFFER;
        if (s->Format == 42 || s->Format == 57) s1 |= D3D12_FORMAT_SUPPORT1_IA_INDEX_BUFFER;
        if (is_depth(res_format(s->Format, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL)) && (s->Format == 40 || s->Format == 45 || s->Format == 20 || s->Format == 55))
            s1 |= D3D12_FORMAT_SUPPORT1_DEPTH_STENCIL | D3D12_FORMAT_SUPPORT1_SHADER_SAMPLE_COMPARISON;
        else if (!y0_block_bytes(s->Format) && pf != MTLPixelFormatInvalid) {
            s1 |= D3D12_FORMAT_SUPPORT1_RENDER_TARGET | D3D12_FORMAT_SUPPORT1_MULTISAMPLE_RENDERTARGET | D3D12_FORMAT_SUPPORT1_MULTISAMPLE_RESOLVE | D3D12_FORMAT_SUPPORT1_TYPED_UNORDERED_ACCESS_VIEW | D3D12_FORMAT_SUPPORT1_MULTISAMPLE_LOAD;
            if (!pf_is_int(pf)) s1 |= D3D12_FORMAT_SUPPORT1_BLENDABLE;
        }
        if (s->Format == 28 || s->Format == 87 || s->Format == 10 || s->Format == 24) s1 |= D3D12_FORMAT_SUPPORT1_DISPLAY;
        s->Support1 = s1;
        s->Support2 = (D3D12_FORMAT_SUPPORT2)(D3D12_FORMAT_SUPPORT2_UAV_TYPED_LOAD | D3D12_FORMAT_SUPPORT2_UAV_TYPED_STORE);
        if (s->Format == 41 || s->Format == 42 || s->Format == 43) s->Support2 |= (uint32_t)D3D12_FORMAT_SUPPORT2_UAV_ATOMIC_ADD | D3D12_FORMAT_SUPPORT2_UAV_ATOMIC_BITWISE_OPS | D3D12_FORMAT_SUPPORT2_UAV_ATOMIC_COMPARE_STORE_OR_COMPARE_EXCHANGE | D3D12_FORMAT_SUPPORT2_UAV_ATOMIC_EXCHANGE | D3D12_FORMAT_SUPPORT2_UAV_ATOMIC_SIGNED_MIN_OR_MAX | D3D12_FORMAT_SUPPORT2_UAV_ATOMIC_UNSIGNED_MIN_OR_MAX;
        RET(c, HR_OK);
        return;
    }
    case D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS: {
        D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS* m = (D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS*)d;
        m->NumQualityLevels = [dev supportsTextureSampleCount:m->SampleCount] && m->SampleCount <= 8 ? 1 : 0;
        RET(c, HR_OK);
        return;
    }
    case D3D12_FEATURE_FORMAT_INFO: {
        D3D12_FEATURE_DATA_FORMAT_INFO* i = (D3D12_FEATURE_DATA_FORMAT_INFO*)d;
        i->PlaneCount = (i->Format == 45 || i->Format == 20 || i->Format == 44 || i->Format == 19) ? 2 : 1;
        RET(c, HR_OK);
        return;
    }
    case D3D12_FEATURE_GPU_VIRTUAL_ADDRESS_SUPPORT: {
        D3D12_FEATURE_DATA_GPU_VIRTUAL_ADDRESS_SUPPORT* g = (D3D12_FEATURE_DATA_GPU_VIRTUAL_ADDRESS_SUPPORT*)d;
        g->MaxGPUVirtualAddressBitsPerResource = 40;
        g->MaxGPUVirtualAddressBitsPerProcess = 40;
        RET(c, HR_OK);
        return;
    }
    case D3D12_FEATURE_SHADER_MODEL: {
        D3D12_FEATURE_DATA_SHADER_MODEL* s = (D3D12_FEATURE_DATA_SHADER_MODEL*)d;
        if (s->HighestShaderModel > D3D_SHADER_MODEL_6_6) s->HighestShaderModel = D3D_SHADER_MODEL_6_6;
        RET(c, HR_OK);
        return;
    }
    case D3D12_FEATURE_ROOT_SIGNATURE: {
        D3D12_FEATURE_DATA_ROOT_SIGNATURE* r = (D3D12_FEATURE_DATA_ROOT_SIGNATURE*)d;
        if (r->HighestVersion > D3D_ROOT_SIGNATURE_VERSION_1_1) r->HighestVersion = D3D_ROOT_SIGNATURE_VERSION_1_1;
        RET(c, HR_OK);
        return;
    }
    case D3D12_FEATURE_COMMAND_QUEUE_PRIORITY: {
        D3D12_FEATURE_DATA_COMMAND_QUEUE_PRIORITY* p = (D3D12_FEATURE_DATA_COMMAND_QUEUE_PRIORITY*)d;
        p->PriorityForTypeIsSupported = p->Priority <= D3D12_COMMAND_QUEUE_PRIORITY_HIGH;
        RET(c, HR_OK);
        return;
    }
    case D3D12_FEATURE_D3D12_OPTIONS1: {
        D3D12_FEATURE_DATA_D3D12_OPTIONS1* o = (D3D12_FEATURE_DATA_D3D12_OPTIONS1*)d;
        fill_bits(o, size < sizeof *o ? size : sizeof *o);
        o->WaveOps = 1;
        o->Int64ShaderOps = 1;
        o->WaveLaneCountMin = o->WaveLaneCountMax = 32;
        o->TotalLaneCount = 32 * 1024;
        o->ExpandedComputeResourceStates = 1;
        RET(c, HR_OK);
        return;
    }
    case D3D12_FEATURE_D3D12_OPTIONS9: {
        D3D12_FEATURE_DATA_D3D12_OPTIONS9* o = (D3D12_FEATURE_DATA_D3D12_OPTIONS9*)d;
        fill_bits(o, size < sizeof *o ? size : sizeof *o);
        if (size >= sizeof *o) o->AtomicInt64OnTypedResourceSupported = o->AtomicInt64OnGroupSharedSupported = 1;
        RET(c, HR_OK);
        return;
    }
    case D3D12_FEATURE_D3D12_OPTIONS11: {
        D3D12_FEATURE_DATA_D3D12_OPTIONS11* o = (D3D12_FEATURE_DATA_D3D12_OPTIONS11*)d;
        fill_bits(o, size < sizeof *o ? size : sizeof *o);
        if (size >= sizeof *o) o->AtomicInt64OnDescriptorHeapResourceSupported = 1;
        RET(c, HR_OK);
        return;
    }
    case D3D12_FEATURE_D3D12_OPTIONS3: {
        D3D12_FEATURE_DATA_D3D12_OPTIONS3* o = (D3D12_FEATURE_DATA_D3D12_OPTIONS3*)d;
        fill_bits(o, size < sizeof *o ? size : sizeof *o);
        o->CopyQueueTimestampQueriesSupported = 1;
        o->CastingFullyTypedFormatSupported = 1;
        o->WriteBufferImmediateSupportFlags = 7;
        RET(c, HR_OK);
        return;
    }
    }
    fill_bits(d, size);
    RET(c, HR_OK);
}
static const com_method dev_methods[] = {
    { "QueryInterface", dev_QueryInterface }, { "GetNodeCount", dev_GetNodeCount }, { "CreateCommandQueue", dev_CreateCommandQueue },
    { "CreateCommandAllocator", dev_CreateCommandAllocator }, { "CreateGraphicsPipelineState", dev_CreateGraphicsPipelineState },
    { "CreateComputePipelineState", dev_CreateComputePipelineState }, { "CreateCommandList", dev_CreateCommandList }, { "CreateCommandList1", dev_CreateCommandList1 },
    { "CheckFeatureSupport", dev_CheckFeatureSupport }, { "CreateDescriptorHeap", dev_CreateDescriptorHeap },
    { "GetDescriptorHandleIncrementSize", dev_GetDescriptorHandleIncrementSize }, { "CreateRootSignature", dev_CreateRootSignature },
    { "CreateConstantBufferView", dev_CreateConstantBufferView }, { "CreateShaderResourceView", dev_CreateShaderResourceView },
    { "CreateUnorderedAccessView", dev_CreateUnorderedAccessView }, { "CreateRenderTargetView", dev_CreateRenderTargetView },
    { "CreateDepthStencilView", dev_CreateDepthStencilView }, { "CreateSampler", dev_CreateSampler }, { "CopyDescriptors", dev_CopyDescriptors },
    { "CopyDescriptorsSimple", dev_CopyDescriptorsSimple }, { "GetResourceAllocationInfo", dev_GetResourceAllocationInfo },
    { "GetResourceAllocationInfo1", dev_GetResourceAllocationInfo1 },
    { "GetResourceAllocationInfo2", dev_GetResourceAllocationInfo2 }, { "CreateCommandQueue1", dev_CreateCommandQueue1 },
    { "SetBackgroundProcessingMode", dev_SetBackgroundProcessingMode }, { "CheckDriverMatchingIdentifier", dev_CheckDriverMatchingIdentifier }, { "GetCustomHeapProperties", dev_GetCustomHeapProperties },
    { "CreateCommittedResource", dev_CreateCommittedResource }, { "CreateCommittedResource1", dev_CreateCommittedResource1 },
    { "CreateCommittedResource2", dev_CreateCommittedResource2 }, { "CreateHeap", dev_CreateHeap }, { "CreateHeap1", dev_CreateHeap1 },
    { "CreatePlacedResource", dev_CreatePlacedResource }, { "CreatePlacedResource1", dev_CreatePlacedResource1 },
    { "CreateReservedResource", dev_CreateReservedResource }, { "CreateSharedHandle", dev_CreateSharedHandle }, { "MakeResident", dev_MakeResident },
    { "Evict", dev_Evict }, { "CreateFence", dev_CreateFence }, { "GetDeviceRemovedReason", dev_GetDeviceRemovedReason },
    { "GetCopyableFootprints", dev_GetCopyableFootprints }, { "GetCopyableFootprints1", dev_GetCopyableFootprints }, { "CreateQueryHeap", dev_CreateQueryHeap },
    { "SetStablePowerState", dev_SetStablePowerState }, { "CreateCommandSignature", dev_CreateCommandSignature }, { "GetResourceTiling", dev_GetResourceTiling },
    { "GetAdapterLuid", dev_GetAdapterLuid }, { "CreatePipelineLibrary", dev_CreatePipelineLibrary },
    { "SetEventOnMultipleFenceCompletion", dev_SetEventOnMultipleFenceCompletion }, { "SetResidencyPriority", dev_SetResidencyPriority },
    { "CreatePipelineState", dev_CreatePipelineState }, { "OpenExistingHeapFromAddress", dev_OpenExistingHeapFromAddress },
    { "EnqueueMakeResident", dev_EnqueueMakeResident }, { "SetName", obj_SetName }, { NULL, NULL } };
static const com_class cls_device = { "Device12", "ID3D12Device9", dev_methods, NULL };

typedef struct sc12 {
    CAMetalLayer* layer;
    uint64_t hwnd, waitable;
    uint32_t w, h, fmt, count, flags, idx, presents, sw, sh;
    com_obj* bufs[16];
    com_obj* queue;
    dispatch_semaphore_t inflight;
    int fs;
} sc12;
static void sc_make_buffers(sc12* s) {
    for (uint32_t i = 0; i < s->count; i++) {
        D3D12_RESOURCE_DESC d = { 0 };
        d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        d.Width = s->w;
        d.Height = s->h;
        d.DepthOrArraySize = 1;
        d.MipLevels = 1;
        d.Format = s->fmt;
        d.SampleDesc.Count = 1;
        d.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
        HRESULT hr;
        s->bufs[i] = make_resource(&d, D3D12_HEAP_TYPE_DEFAULT, &hr);
    }
    s->idx = 0;
}
static MTLPixelFormat layer_format(uint32_t f) {
    MTLPixelFormat pf = y0_mtl_format(f, 0);
    if (pf == MTLPixelFormatRGBA16Float || pf == MTLPixelFormatRGB10A2Unorm || pf == MTLPixelFormatBGRA8Unorm || pf == MTLPixelFormatBGRA8Unorm_sRGB) return pf;
    if (pf == MTLPixelFormatRGBA8Unorm_sRGB) return MTLPixelFormatBGRA8Unorm_sRGB;
    return MTLPixelFormatBGRA8Unorm;
}
M(sc_GetBuffer) {
    sc12* s = com_this(c)->host;
    uint32_t i = (uint32_t)c->rdx;
    if (i >= s->count || !s->bufs[i]) { com_out(c->r9, NULL); RET(c, E_INVALIDARG_); return; }
    addref(s->bufs[i]);
    com_out(c->r9, s->bufs[i]);
    RET(c, HR_OK);
}
M(sc_GetCurrentBackBufferIndex) { sc12* s = com_this(c)->host; RET(c, s->idx); }
static void client_size(uint64_t hwnd, uint32_t* w, uint32_t* h) {
    int32_t r[4] = { 0, 0, 0, 0 };
    y0_ctx t = { 0 };
    t.rcx = hwnd;
    t.rdx = (uint64_t)r;
    y0_host_impl("user32", "GetClientRect")(&t);
    if (r[2] > r[0]) *w = (uint32_t)(r[2] - r[0]);
    if (r[3] > r[1]) *h = (uint32_t)(r[3] - r[1]);
}
M(sc_Present) {
    sc12* s = com_this(c)->host;
    q12* q = s->queue->host;
    uint32_t sync = (uint32_t)c->rdx;
    if ((uint32_t)c->r8 & 1) { RET(c, HR_OK); return; }
    if (s->layer.displaySyncEnabled != (sync != 0)) s->layer.displaySyncEnabled = sync != 0;
    dispatch_semaphore_wait(s->inflight, DISPATCH_TIME_FOREVER);
    pthread_mutex_lock(&q->lk);
    @autoreleasepool {
        id<MTLCommandBuffer> cb = [q->q commandBuffer];
        static int headless = -1;
        if (headless < 0) headless = getenv("Y0_HEADLESS") != NULL;
        id<CAMetalDrawable> d = headless ? nil : [s->layer nextDrawable];
        r12* b = s->bufs[s->idx] ? s->bufs[s->idx]->host : NULL;
        if (d && b && b->tex) {
            if (d.texture.width == b->tex.width && d.texture.height == b->tex.height && d.texture.pixelFormat == b->tex.pixelFormat) {
                id<MTLBlitCommandEncoder> e = [cb blitCommandEncoder];
                [e copyFromTexture:b->tex toTexture:d.texture];
                [e endEncoding];
            } else {
                MTLPixelFormat lpf = d.texture.pixelFormat;
                id<MTLRenderPipelineState> ps = util_pipeline([NSString stringWithFormat:@"present/%lu", (unsigned long)lpf], ^id {
                    MTLRenderPipelineDescriptor* pd = [MTLRenderPipelineDescriptor new];
                    pd.vertexFunction = [util_lib newFunctionWithName:@"y0_fs_tri"];
                    pd.fragmentFunction = [util_lib newFunctionWithName:@"y0_present"];
                    pd.colorAttachments[0].pixelFormat = lpf;
                    return [dev newRenderPipelineStateWithDescriptor:pd error:nil];
                });
                MTLRenderPassDescriptor* rd = [MTLRenderPassDescriptor renderPassDescriptor];
                rd.colorAttachments[0].texture = d.texture;
                rd.colorAttachments[0].loadAction = MTLLoadActionDontCare;
                rd.colorAttachments[0].storeAction = MTLStoreActionStore;
                id<MTLRenderCommandEncoder> e = [cb renderCommandEncoderWithDescriptor:rd];
                if (ps) {
                    float sz[2] = { (float)d.texture.width, (float)d.texture.height };
                    [e setRenderPipelineState:ps];
                    [e setFragmentTexture:b->tex atIndex:0];
                    [e setFragmentBytes:sz length:8 atIndex:0];
                    [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
                }
                [e endEncoding];
            }
            [cb presentDrawable:d];
        }
        y0_shot(b ? b->tex : nil, cb);
        dispatch_semaphore_t sem = s->inflight;
        uint64_t wt = s->waitable;
        [cb addCompletedHandler:^(id<MTLCommandBuffer> x) {
            dispatch_semaphore_signal(sem);
            if (wt) { y0_ctx t = { 0 }; t.rcx = wt; t.rdx = 1; y0_host_impl("kernel32", "ReleaseSemaphore")(&t); }
        }];
        [cb commit];
    }
    pthread_mutex_unlock(&q->lk);
    s->idx = (s->idx + 1) % s->count;
    s->presents++;
    RET(c, HR_OK);
}
M(sc_GetDesc) {
    sc12* s = com_this(c)->host;
    uint8_t* d = (uint8_t*)c->rdx;
    memset(d, 0, 72);
    uint32_t v[] = { s->w, s->h, 60, 1, s->fmt };
    memcpy(d, v, 20);
    uint32_t one = 1, usage = 0x20, eff = 4;
    memcpy(d + 28, &one, 4);
    memcpy(d + 36, &usage, 4);
    memcpy(d + 40, &s->count, 4);
    memcpy(d + 48, &s->hwnd, 8);
    uint32_t win = !s->fs;
    memcpy(d + 56, &win, 4);
    memcpy(d + 60, &eff, 4);
    memcpy(d + 64, &s->flags, 4);
    RET(c, HR_OK);
}
M(sc_GetDesc1) {
    sc12* s = com_this(c)->host;
    uint32_t d[12] = { s->w, s->h, s->fmt, 0, 1, 0, 0x20, s->count, 0, 4, 0, s->flags };
    memcpy((void*)c->rdx, d, 48);
    RET(c, HR_OK);
}
static void sc_resize(sc12* s, uint32_t count, uint32_t w, uint32_t h, uint32_t f) {
    for (uint32_t i = 0; i < s->count; i++) {
        if (!s->bufs[i]) continue;
        y0_ctx t = { 0 };
        t.rcx = (uint64_t)s->bufs[i];
        com_call(&t, "IUnknown", "Release", COM_VAL);
        s->bufs[i] = NULL;
    }
    if (count) s->count = count > 16 ? 16 : count;
    if (!w || !h) client_size(s->hwnd, &s->w, &s->h);
    if (w) s->w = w;
    if (h) s->h = h;
    if (f) s->fmt = f;
    s->idx = 0;
    s->sw = s->sh = 0;
    s->layer.drawableSize = CGSizeMake(s->w, s->h);
    s->layer.pixelFormat = layer_format(s->fmt);
    sc_make_buffers(s);
}
M(sc_ResizeBuffers) { sc12* s = com_this(c)->host; sc_resize(s, (uint32_t)c->rdx, (uint32_t)c->r8, (uint32_t)c->r9, (uint32_t)ARG(c, 4)); RET(c, HR_OK); }
M(sc_ResizeBuffers1) { sc12* s = com_this(c)->host; sc_resize(s, (uint32_t)c->rdx, (uint32_t)c->r8, (uint32_t)c->r9, (uint32_t)ARG(c, 4)); RET(c, HR_OK); }
M(sc_SetFullscreenState) {
    sc12* s = com_this(c)->host;
    s->fs = (uint32_t)c->rdx != 0;
    y0_window_fullscreen(s->hwnd, s->fs);
    RET(c, HR_OK);
}
M(sc_GetFullscreenState) {
    sc12* s = com_this(c)->host;
    if (c->rdx) *(uint32_t*)c->rdx = (uint32_t)s->fs;
    if (c->r8) *(uint64_t*)c->r8 = 0;
    RET(c, HR_OK);
}
M(sc_GetFullscreenDesc) { uint32_t d[5] = { 60, 1, 0, 0, 1 }; memcpy((void*)c->rdx, d, 20); RET(c, HR_OK); }
M(sc_GetHwnd) { sc12* s = com_this(c)->host; *(uint64_t*)c->rdx = s->hwnd; RET(c, HR_OK); }
M(sc_ResizeTarget) { RET(c, HR_OK); }
M(sc_GetContainingOutput) { com_out(c->rdx, y0_dxgi_output()); RET(c, HR_OK); }
M(sc_SetMaximumFrameLatency) { RET(c, HR_OK); }
M(sc_GetMaximumFrameLatency) { if (c->rdx) *(uint32_t*)c->rdx = 3; RET(c, HR_OK); }
M(sc_GetFrameLatencyWaitableObject) {
    sc12* s = com_this(c)->host;
    if (!s->waitable) {
        y0_ctx t = { 0 };
        t.rdx = 3;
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
M(sc_CheckColorSpaceSupport) { if (c->r8) *(uint32_t*)c->r8 = (uint32_t)c->rdx == 0 ? 1 : 0; RET(c, HR_OK); }
M(sc_SetColorSpace1) { RET(c, (uint32_t)c->rdx == 0 ? HR_OK : E_INVALIDARG_); }
M(sc_SetHDRMetaData) { RET(c, HR_OK); }
M(sc_GetDevice) { addref(the_dev); com_out(c->r8, the_dev); RET(c, HR_OK); }
M(sc_GetFrameStatistics) { RET(c, 0x887A000Bu); }
M(sc_GetParent) { y0_ctx t = { 0 }; t.rcx = c->rdx; t.rdx = c->r8; y0_host_impl("dxgi", "CreateDXGIFactory1")(&t); RET(c, t.rax); }
M(sc_SetSourceSize) {
    sc12* s = com_this(c)->host;
    uint32_t w = (uint32_t)c->rdx, h = (uint32_t)c->r8;
    if (!w || !h || w > s->w || h > s->h) { RET(c, E_INVALIDARG_); return; }
    s->sw = w;
    s->sh = h;
    RET(c, HR_OK);
}
M(sc_GetSourceSize) {
    sc12* s = com_this(c)->host;
    if (c->rdx) *(uint32_t*)c->rdx = s->sw ? s->sw : s->w;
    if (c->r8) *(uint32_t*)c->r8 = s->sh ? s->sh : s->h;
    RET(c, HR_OK);
}
M(sc_SetBackgroundColor) { RET(c, HR_OK); }
M(sc_GetBackgroundColor) { if (c->rdx) memset((void*)c->rdx, 0, 16); RET(c, HR_OK); }
M(sc_SetRotation) { RET(c, (uint32_t)c->rdx <= 1 ? HR_OK : 0x887A0004u); }
M(sc_GetRotation) { if (c->rdx) *(uint32_t*)c->rdx = 1; RET(c, HR_OK); }
M(sc_IsTemporaryMonoSupported) { RET(c, 0); }
M(sc_GetRestrictToOutput) { com_out(c->rdx, NULL); RET(c, HR_OK); }
M(sc_GetLastPresentCount) { sc12* s = com_this(c)->host; if (c->rdx) *(uint32_t*)c->rdx = s->presents; RET(c, HR_OK); }
static const com_method sc_methods[] = {
    { "GetBuffer", sc_GetBuffer }, { "Present", sc_Present }, { "Present1", sc_Present }, { "GetDesc", sc_GetDesc }, { "GetDesc1", sc_GetDesc1 },
    { "ResizeBuffers", sc_ResizeBuffers }, { "ResizeBuffers1", sc_ResizeBuffers1 }, { "SetFullscreenState", sc_SetFullscreenState },
    { "GetFullscreenState", sc_GetFullscreenState }, { "GetFullscreenDesc", sc_GetFullscreenDesc }, { "GetHwnd", sc_GetHwnd },
    { "ResizeTarget", sc_ResizeTarget }, { "GetContainingOutput", sc_GetContainingOutput }, { "GetCurrentBackBufferIndex", sc_GetCurrentBackBufferIndex },
    { "SetMaximumFrameLatency", sc_SetMaximumFrameLatency }, { "GetMaximumFrameLatency", sc_GetMaximumFrameLatency },
    { "GetFrameLatencyWaitableObject", sc_GetFrameLatencyWaitableObject }, { "CheckColorSpaceSupport", sc_CheckColorSpaceSupport },
    { "SetColorSpace1", sc_SetColorSpace1 }, { "SetHDRMetaData", sc_SetHDRMetaData }, { "GetDevice", sc_GetDevice },
    { "GetFrameStatistics", sc_GetFrameStatistics }, { "GetLastPresentCount", sc_GetLastPresentCount }, { "GetParent", sc_GetParent },
    { "SetSourceSize", sc_SetSourceSize }, { "GetSourceSize", sc_GetSourceSize }, { "SetBackgroundColor", sc_SetBackgroundColor },
    { "GetBackgroundColor", sc_GetBackgroundColor }, { "SetRotation", sc_SetRotation }, { "GetRotation", sc_GetRotation },
    { "IsTemporaryMonoSupported", sc_IsTemporaryMonoSupported }, { "GetRestrictToOutput", sc_GetRestrictToOutput }, { NULL, NULL } };
static const com_class cls_swap = { "SwapChain12", "IDXGISwapChain4", sc_methods, NULL, NULL, 2 };

void y0_d3d12_swapchain(y0_ctx* c, uint64_t queue, uint64_t hwnd, uint32_t w, uint32_t h, uint32_t fmt, uint32_t count, uint32_t flags, int fs, uint64_t out) {
    sc12* s = calloc(1, sizeof *s);
    s->queue = (com_obj*)queue;
    addref(s->queue);
    s->hwnd = hwnd;
    s->w = w ? w : 1280;
    s->h = h ? h : 720;
    if (!w || !h) client_size(hwnd, &s->w, &s->h);
    s->fmt = fmt ? fmt : 28;
    s->count = count < 2 ? 2 : count > 16 ? 16 : count;
    s->flags = flags;
    s->fs = fs;
    s->layer = (__bridge CAMetalLayer*)y0_metal_layer(hwnd);
    if (!s->layer) { fprintf(stderr, "[y0 d3d12] CreateSwapChain: no window for hwnd %llx\n", (unsigned long long)hwnd); free(s); RET(c, E_INVALIDARG_); return; }
    s->layer.device = dev;
    s->layer.pixelFormat = layer_format(s->fmt);
    s->layer.framebufferOnly = NO;
    s->layer.drawableSize = CGSizeMake(s->w, s->h);
    s->layer.maximumDrawableCount = 3;
    s->inflight = dispatch_semaphore_create(3);
    sc_make_buffers(s);
    fprintf(stderr, "[y0 d3d12] swapchain %ux%u format %u, %u buffers\n", s->w, s->h, s->fmt, s->count);
    if (fs) y0_window_fullscreen(hwnd, 1);
    com_out(out, com_new(&cls_swap, s));
    RET(c, HR_OK);
}

M(rsd_GetRootSignatureDesc) { rsd12* r = com_this(c)->host; RET(c, &r->d.u.v_1_0); }
M(rsd_GetRootSignatureDescAtVersion) {
    rsd12* r = com_this(c)->host;
    uint32_t v = (uint32_t)c->rdx;
    if (v == D3D_ROOT_SIGNATURE_VERSION_1_0) { *(uint64_t*)c->r8 = (uint64_t)&r->d; RET(c, HR_OK); return; }
    RET(c, E_INVALIDARG_);
}
M(rsd_GetUnconvertedRootSignatureDesc) { rsd12* r = com_this(c)->host; RET(c, &r->d); }
static const com_method rsd_methods[] = {
    { "GetRootSignatureDesc", rsd_GetRootSignatureDesc }, { "GetRootSignatureDescAtVersion", rsd_GetRootSignatureDescAtVersion },
    { "GetUnconvertedRootSignatureDesc", rsd_GetUnconvertedRootSignatureDesc }, { NULL, NULL } };
static void destroy_rsd(void* p) { rsd12* r = p; vkd3d_shader_free_root_signature(&r->d); free(r); }
static const com_class cls_rsd = { "VersionedRootSignatureDeserializer", "ID3D12VersionedRootSignatureDeserializer", rsd_methods, destroy_rsd };
static const com_class cls_rsd0 = { "RootSignatureDeserializer", "ID3D12RootSignatureDeserializer", rsd_methods, destroy_rsd };

static void init12(void) {
    if (dev) return;
    dev = y0_mtl_device();
    samp_cache = [NSMutableDictionary dictionary];
    fn_cache = [NSMutableDictionary dictionary];
    util_pso = [NSMutableDictionary dictionary];
    sh_cache = [NSMutableDictionary dictionary];
    listener = [[MTLSharedEventListener alloc] initWithDispatchQueue:dispatch_queue_create("y0.d3d12.fence", DISPATCH_QUEUE_SERIAL)];
    zero_buf = [dev newBufferWithLength:65536 options:MTLResourceStorageModePrivate];
    static const struct { int i; MTLTextureType t; } types[] = { { 2, MTLTextureType2D }, { 3, MTLTextureType2D }, { 4, MTLTextureType2DMultisample }, { 5, MTLTextureType3D },
                                                                  { 6, MTLTextureTypeCube }, { 7, MTLTextureType2DArray }, { 8, MTLTextureType2DArray }, { 10, MTLTextureTypeCubeArray } };
    for (size_t k = 0; k < sizeof types / sizeof types[0]; k++) {
        MTLTextureDescriptor* td = [MTLTextureDescriptor new];
        td.textureType = types[k].t;
        td.pixelFormat = MTLPixelFormatRGBA8Unorm;
        td.width = td.height = 1;
        if (types[k].t == MTLTextureType2DMultisample) td.sampleCount = 4;
        if (types[k].t == MTLTextureTypeCubeArray) td.arrayLength = 1;
        td.storageMode = MTLStorageModePrivate;
        td.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
        if (types[k].t == MTLTextureType2DMultisample) td.usage = MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget;
        dummy_tex[types[k].i] = [dev newTextureWithDescriptor:td];
    }
    id<MTLBuffer> db = [dev newBufferWithLength:256 options:MTLResourceStorageModePrivate];
    dummy_tex[1] = [db newTextureWithDescriptor:[MTLTextureDescriptor textureBufferDescriptorWithPixelFormat:MTLPixelFormatR32Uint width:64 resourceOptions:MTLResourceStorageModePrivate usage:MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite] offset:0 bytesPerRow:256];
    MTLSamplerDescriptor* dsd = [MTLSamplerDescriptor new];
    dsd.supportArgumentBuffers = YES;
    dummy_samp = [dev newSamplerStateWithDescriptor:dsd];
    MTLResidencySetDescriptor* rsd = [MTLResidencySetDescriptor new];
    rsd.initialCapacity = 4096;
    resid = [dev newResidencySetWithDescriptor:rsd error:nil];
    for (int k = 0; k < 11; k++) resid_add(dummy_tex[k]);
    resid_add(zero_buf);
    resid_add(db);
    NSError* err = nil;
    util_lib = [dev newLibraryWithSource:util_src options:nil error:&err];
    if (!util_lib) fprintf(stderr, "[y0 d3d12] utility shaders failed: %s\n", err.localizedDescription.UTF8String);
    the_dev = com_new(&cls_device, NULL);
}

static void h_D3D12CreateDevice(y0_ctx* c) {
    uint32_t fl = (uint32_t)c->rdx;
    if (fl > 0xc000) { RET(c, E_INVALIDARG_); return; }
    init12();
    if (!c->r9) { RET(c, S_FALSE_); return; }
    addref(the_dev);
    com_out(c->r9, the_dev);
    fprintf(stderr, "[y0 d3d12] D3D12CreateDevice ok (feature level 12_0 on Metal)\n");
    RET(c, HR_OK);
}
static void h_D3D12GetDebugInterface(y0_ctx* c) { com_out(c->rdx, NULL); RET(c, E_NOINTERFACE_); }
static void h_D3D12EnableExperimentalFeatures(y0_ctx* c) { RET(c, E_NOINTERFACE_); }
static void h_D3D12GetInterface(y0_ctx* c) { com_out(c->r8, NULL); RET(c, E_NOINTERFACE_); }
static void serialize(y0_ctx* c, const struct vkd3d_shader_versioned_root_signature_desc* v, uint64_t blob_out, uint64_t err_out) {
    struct vkd3d_shader_code code = { 0 };
    char* log = NULL;
    if (err_out) *(uint64_t*)err_out = 0;
    int rc = vkd3d_shader_serialize_root_signature(v, &code, &log);
    if (rc < 0) {
        if (err_out && log) *(uint64_t*)err_out = (uint64_t)make_blob(log, strlen(log) + 1);
        vkd3d_shader_free_messages(log);
        com_out(blob_out, NULL);
        RET(c, E_INVALIDARG_);
        return;
    }
    vkd3d_shader_free_messages(log);
    com_out(blob_out, make_blob(code.code, code.size));
    vkd3d_shader_free_shader_code(&code);
    RET(c, HR_OK);
}
static void h_D3D12SerializeRootSignature(y0_ctx* c) {
    struct vkd3d_shader_versioned_root_signature_desc v;
    memset(&v, 0, sizeof v);
    v.version = VKD3D_SHADER_ROOT_SIGNATURE_VERSION_1_0;
    memcpy(&v.u.v_1_0, (const void*)c->rcx, sizeof v.u.v_1_0);
    serialize(c, &v, c->r8, c->r9);
}
static void h_D3D12SerializeVersionedRootSignature(y0_ctx* c) { serialize(c, (const struct vkd3d_shader_versioned_root_signature_desc*)c->rcx, c->rdx, c->r8); }
static void rsd_create(y0_ctx* c, uint64_t out, int to_v10) {
    rsd12* r = calloc(1, sizeof *r);
    struct vkd3d_shader_code code = { (const void*)c->rcx, (size_t)c->rdx };
    char* log = NULL;
    if (vkd3d_shader_parse_root_signature(&code, &r->d, &log) < 0) { vkd3d_shader_free_messages(log); free(r); com_out(out, NULL); RET(c, E_INVALIDARG_); return; }
    vkd3d_shader_free_messages(log);
    if (to_v10 && r->d.version != VKD3D_SHADER_ROOT_SIGNATURE_VERSION_1_0) {
        struct vkd3d_shader_versioned_root_signature_desc v0;
        memset(&v0, 0, sizeof v0);
        vkd3d_shader_convert_root_signature(&v0, VKD3D_SHADER_ROOT_SIGNATURE_VERSION_1_0, &r->d);
        vkd3d_shader_free_root_signature(&r->d);
        r->d = v0;
    }
    com_out(out, com_new(to_v10 ? &cls_rsd0 : &cls_rsd, r));
    RET(c, HR_OK);
}
static void h_D3D12CreateRootSignatureDeserializer(y0_ctx* c) { rsd_create(c, c->r9, 1); }
static void h_D3D12CreateVersionedRootSignatureDeserializer(y0_ctx* c) { rsd_create(c, c->r9, 0); }

const y0_export y0_d3d12_exports[] = {
    { "d3d12", "D3D12CreateDevice", h_D3D12CreateDevice },
    { "d3d12", "D3D12GetDebugInterface", h_D3D12GetDebugInterface },
    { "d3d12", "#101", h_D3D12CreateDevice }, { "d3d12", "#102", h_D3D12GetDebugInterface },
    { "d3d12", "#107", h_D3D12CreateRootSignatureDeserializer }, { "d3d12", "#108", h_D3D12CreateVersionedRootSignatureDeserializer },
    { "d3d12", "#110", h_D3D12EnableExperimentalFeatures }, { "d3d12", "#111", h_D3D12GetInterface },
    { "d3d12", "#116", h_D3D12SerializeRootSignature }, { "d3d12", "#117", h_D3D12SerializeVersionedRootSignature },
    { "d3d12", "D3D12EnableExperimentalFeatures", h_D3D12EnableExperimentalFeatures },
    { "d3d12", "D3D12GetInterface", h_D3D12GetInterface },
    { "d3d12", "D3D12SerializeRootSignature", h_D3D12SerializeRootSignature },
    { "d3d12", "D3D12SerializeVersionedRootSignature", h_D3D12SerializeVersionedRootSignature },
    { "d3d12", "D3D12CreateRootSignatureDeserializer", h_D3D12CreateRootSignatureDeserializer },
    { "d3d12", "D3D12CreateVersionedRootSignatureDeserializer", h_D3D12CreateVersionedRootSignatureDeserializer },
};
const size_t y0_d3d12_nexports = sizeof y0_d3d12_exports / sizeof y0_d3d12_exports[0];
