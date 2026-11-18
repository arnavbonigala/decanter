#define GL_SILENCE_DEPRECATION
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <IOSurface/IOSurface.h>
#include <OpenGL/OpenGL.h>
#include <OpenGL/CGLIOSurface.h>
#include <OpenGL/gl3.h>
#include "host.h"
#include "k32.h"
#include <dlfcn.h>
#include <string.h>
#include <pthread.h>

y0_hostfn y0_host_impl(const char* dll, const char* name);
void* y0_metal_layer(uint64_t hwnd);
id<MTLDevice> y0_mtl_device(void);
int y0_dc_window(uint64_t hdc, uint64_t* hwnd);
extern const char* const y0gl_aliases[][2];
__attribute__((weak)) void y0_shot(id<MTLTexture> tex, id<MTLCommandBuffer> cmd) {}

enum { NFMT = 32 };
static const int fmt_ds[4][2] = { { 24, 8 }, { 24, 0 }, { 16, 0 }, { 0, 0 } };
static const int fmt_ms[4] = { 0, 2, 4, 8 };
static int fmt_depth(int f) { return fmt_ds[(f - 1) / 4 % 4][0]; }
static int fmt_stencil(int f) { return fmt_ds[(f - 1) / 4 % 4][1]; }
static int fmt_alpha(int f) { return f > 16 ? 0 : 8; }
static int fmt_samples(int f) { return fmt_ms[(f - 1) % 4]; }

typedef struct drawable {
    uint64_t hwnd;
    int pf, w, h, interval;
    uint32_t gen;
    IOSurfaceRef surf;
    void* shot;
} drawable;

typedef struct glctx {
    CGLContextObj cgl;
    int core, inited;
    uint64_t handle;
    pthread_t thread;
    int busy;
    uint64_t hdc;
    drawable* dr;
    uint32_t gen;
    GLuint fbo, rfbo, tex, color, depth;
    int samples, srgb, resolve;
} glctx;

static pthread_mutex_t lk = PTHREAD_MUTEX_INITIALIZER;
static drawable* draws[256];
static glctx* ctxs[1024];
static __thread glctx* cur;

static void client_size(uint64_t hwnd, int* w, int* h) {
    int32_t r[4] = { 0 };
    y0_ctx t = { 0 };
    t.rcx = hwnd;
    t.rdx = (uint64_t)r;
    y0_host_impl("user32", "GetClientRect")(&t);
    *w = r[2] - r[0];
    *h = r[3] - r[1];
}

static drawable* draw_for(uint64_t hwnd, int create) {
    drawable* d = NULL;
    pthread_mutex_lock(&lk);
    for (int i = 0; i < 256 && !d; i++) if (draws[i] && draws[i]->hwnd == hwnd) d = draws[i];
    if (!d && create)
        for (int i = 0; i < 256; i++) if (!draws[i]) { d = draws[i] = calloc(1, sizeof *d); d->hwnd = hwnd; d->interval = 1; break; }
    pthread_mutex_unlock(&lk);
    return d;
}
static drawable* draw_of_dc(uint64_t hdc, int create) {
    uint64_t hwnd = 0;
    if (!y0_dc_window(hdc, &hwnd) || !hwnd) return NULL;
    return draw_for(hwnd, create);
}

static void surface_fit(drawable* d) {
    int w, h;
    client_size(d->hwnd, &w, &h);
    if (w <= 0 || h <= 0) { if (d->surf) return; w = w > 0 ? w : 1; h = h > 0 ? h : 1; }
    if (d->surf && w == d->w && h == d->h) return;
    NSDictionary* p = @{ (id)kIOSurfaceWidth: @(w), (id)kIOSurfaceHeight: @(h), (id)kIOSurfaceBytesPerElement: @4,
                         (id)kIOSurfacePixelFormat: @((uint32_t)'BGRA') };
    IOSurfaceRef s = IOSurfaceCreate((__bridge CFDictionaryRef)p);
    if (!s) return;
    if (d->surf) CFRelease(d->surf);
    d->surf = s;
    d->w = w;
    d->h = h;
    d->gen++;
}

static GLuint our_fbo(void) { return cur && cur->dr ? cur->fbo : 0; }

static void fbo_build(glctx* x) {
    drawable* d = x->dr;
    GLint otex, orb, odraw, oread;
    glGetIntegerv(GL_TEXTURE_BINDING_RECTANGLE, &otex);
    glGetIntegerv(GL_RENDERBUFFER_BINDING, &orb);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &odraw);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &oread);
    if (!x->fbo) {
        glGenFramebuffers(1, &x->fbo);
        glGenTextures(1, &x->tex);
        odraw = odraw ? odraw : (GLint)x->fbo;
        oread = oread ? oread : (GLint)x->fbo;
    }
    glBindTexture(GL_TEXTURE_RECTANGLE, x->tex);
    int al = fmt_alpha(d->pf);
    x->srgb = CGLTexImageIOSurface2D(x->cgl, GL_TEXTURE_RECTANGLE, GL_SRGB8_ALPHA8, d->w, d->h, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, d->surf, 0) == kCGLNoError;
    if (!x->srgb) CGLTexImageIOSurface2D(x->cgl, GL_TEXTURE_RECTANGLE, GL_RGBA, d->w, d->h, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, d->surf, 0);
    static int said;
    if (!said++) fprintf(stderr, "[y0 gl] %s context, default framebuffer %dx%d srgb %d samples %d alpha %d\n", x->core ? "4.1 core" : "2.1 legacy", d->w, d->h, x->srgb, fmt_samples(d->pf), al);
    glTexParameteri(GL_TEXTURE_RECTANGLE, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_RECTANGLE, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    int ms = fmt_samples(d->pf), dep = fmt_depth(d->pf), st = fmt_stencil(d->pf);
    x->samples = ms;
    x->resolve = ms || !al;
    glBindFramebuffer(GL_FRAMEBUFFER, x->fbo);
    if (x->resolve) {
        if (!x->rfbo) glGenFramebuffers(1, &x->rfbo);
        if (!x->color) glGenRenderbuffers(1, &x->color);
        glBindRenderbuffer(GL_RENDERBUFFER, x->color);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, ms, al ? (x->srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8) : (x->srgb ? GL_SRGB8 : GL_RGB8), d->w, d->h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, x->color);
    } else {
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_RECTANGLE, x->tex, 0);
    }
    if (dep) {
        if (!x->depth) glGenRenderbuffers(1, &x->depth);
        glBindRenderbuffer(GL_RENDERBUFFER, x->depth);
        GLenum f = st ? GL_DEPTH24_STENCIL8 : dep == 16 ? GL_DEPTH_COMPONENT16 : GL_DEPTH_COMPONENT24;
        if (ms) glRenderbufferStorageMultisample(GL_RENDERBUFFER, ms, f, d->w, d->h);
        else glRenderbufferStorage(GL_RENDERBUFFER, f, d->w, d->h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, x->depth);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, st ? x->depth : 0);
    }
    if (x->resolve) {
        glBindFramebuffer(GL_FRAMEBUFFER, x->rfbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_RECTANGLE, x->tex, 0);
    }
    glBindTexture(GL_TEXTURE_RECTANGLE, otex);
    glBindRenderbuffer(GL_RENDERBUFFER, orb);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, odraw);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, oread);
    x->gen = d->gen;
}

static void attach(glctx* x, drawable* d) {
    surface_fit(d);
    x->dr = d;
    if (x->gen != d->gen || !x->fbo) fbo_build(x);
    if (!x->inited) {
        x->inited = 1;
        glViewport(0, 0, d->w, d->h);
        glScissor(0, 0, d->w, d->h);
    }
}

static id<MTLCommandQueue> queue;
static id<MTLRenderPipelineState> flip_pso;
static void metal_init(void) {
    id<MTLDevice> dev = y0_mtl_device();
    queue = [dev newCommandQueue];
    NSString* src = @"#include <metal_stdlib>\nusing namespace metal;\nstruct V { float4 p [[position]]; };\n"
                     "vertex V vs(uint i [[vertex_id]]) { V v; float2 q = float2((i << 1) & 2, i & 2); v.p = float4(q * 2 - 1, 0, 1); return v; }\n"
                     "fragment float4 fs(V v [[stage_in]], texture2d<float> t [[texture(0)]]) {\n"
                     "  uint2 p = uint2(v.p.xy); uint w = t.get_width(), h = t.get_height();\n"
                     "  if (p.x >= w || p.y >= h) return float4(0, 0, 0, 1);\n"
                     "  return float4(t.read(uint2(p.x, h - 1 - p.y)).rgb, 1); }\n";
    NSError* err = nil;
    id<MTLLibrary> lib = [dev newLibraryWithSource:src options:nil error:&err];
    if (!lib) y0_fatal("opengl: present shader: %s", err.description.UTF8String);
    MTLRenderPipelineDescriptor* pd = [MTLRenderPipelineDescriptor new];
    pd.vertexFunction = [lib newFunctionWithName:@"vs"];
    pd.fragmentFunction = [lib newFunctionWithName:@"fs"];
    pd.colorAttachments[0].pixelFormat = MTLPixelFormatBGRA8Unorm;
    flip_pso = [dev newRenderPipelineStateWithDescriptor:pd error:&err];
    if (!flip_pso) y0_fatal("opengl: present pipeline: %s", err.description.UTF8String);
}

static void present(glctx* x) {
    drawable* d = x->dr;
    if (x->resolve) {
        GLint odraw, oread;
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &odraw);
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &oread);
        GLboolean sc = glIsEnabled(GL_SCISSOR_TEST), sr = glIsEnabled(GL_FRAMEBUFFER_SRGB);
        if (sc) glDisable(GL_SCISSOR_TEST);
        if (sr) glDisable(GL_FRAMEBUFFER_SRGB);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, x->fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, x->rfbo);
        glBlitFramebuffer(0, 0, d->w, d->h, 0, 0, d->w, d->h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, odraw);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, oread);
        if (sc) glEnable(GL_SCISSOR_TEST);
        if (sr) glEnable(GL_FRAMEBUFFER_SRGB);
    }
    glFinish();
    static const char* shot_path;
    static int shot_env = -1;
    static uint64_t frames;
    if (shot_env < 0) { shot_path = getenv("Y0_GL_SHOT"); shot_env = shot_path != NULL; }
    if (shot_env && ++frames % 60 == 0) {
        IOSurfaceLock(d->surf, kIOSurfaceLockReadOnly, NULL);
        const uint8_t* b = IOSurfaceGetBaseAddress(d->surf);
        size_t stride = IOSurfaceGetBytesPerRow(d->surf);
        char tmp[1100];
        snprintf(tmp, sizeof tmp, "%s.tmp", shot_path);
        FILE* f = fopen(tmp, "wb");
        if (f) {
            fprintf(f, "P6\n%d %d\n255\n", d->w, d->h);
            for (int y = d->h - 1; y >= 0; y--)
                for (int x = 0; x < d->w; x++) { const uint8_t* q = b + y * stride + x * 4; fputc(q[2], f); fputc(q[1], f); fputc(q[0], f); }
            fclose(f);
            rename(tmp, shot_path);
        }
        IOSurfaceUnlock(d->surf, kIOSurfaceLockReadOnly, NULL);
    }
    static pthread_once_t once = PTHREAD_ONCE_INIT;
    pthread_once(&once, metal_init);
    static int headless = -1;
    if (headless < 0) headless = getenv("Y0_HEADLESS") != NULL;
    @autoreleasepool {
        id<MTLDevice> dev = y0_mtl_device();
        MTLTextureDescriptor* td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:d->w height:d->h mipmapped:NO];
        td.usage = MTLTextureUsageShaderRead;
        id<MTLTexture> src = [dev newTextureWithDescriptor:td iosurface:d->surf plane:0];
        id<MTLTexture> dst = nil;
        id<CAMetalDrawable> drw = nil;
        CAMetalLayer* layer = headless ? nil : (__bridge CAMetalLayer*)y0_metal_layer(d->hwnd);
        if (layer) {
            if (layer.device != dev) layer.device = dev;
            if (layer.pixelFormat != MTLPixelFormatBGRA8Unorm) layer.pixelFormat = MTLPixelFormatBGRA8Unorm;
            if (layer.displaySyncEnabled != (d->interval != 0)) layer.displaySyncEnabled = d->interval != 0;
            if (layer.drawableSize.width != d->w || layer.drawableSize.height != d->h) {
                layer.contentsScale = 1.0;
                layer.drawableSize = CGSizeMake(d->w, d->h);
            }
            drw = [layer nextDrawable];
            dst = drw.texture;
        } else {
            id<MTLTexture> s = (__bridge id<MTLTexture>)d->shot;
            if (!s || s.width != (NSUInteger)d->w || s.height != (NSUInteger)d->h) {
                if (d->shot) CFRelease(d->shot);
                MTLTextureDescriptor* sd = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:d->w height:d->h mipmapped:NO];
                sd.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
                sd.storageMode = MTLStorageModePrivate;
                s = [dev newTextureWithDescriptor:sd];
                d->shot = (void*)CFBridgingRetain(s);
            }
            dst = s;
        }
        if (src && dst) {
            id<MTLCommandBuffer> cb = [queue commandBuffer];
            MTLRenderPassDescriptor* rp = [MTLRenderPassDescriptor renderPassDescriptor];
            rp.colorAttachments[0].texture = dst;
            rp.colorAttachments[0].loadAction = MTLLoadActionDontCare;
            rp.colorAttachments[0].storeAction = MTLStoreActionStore;
            id<MTLRenderCommandEncoder> e = [cb renderCommandEncoderWithDescriptor:rp];
            [e setRenderPipelineState:flip_pso];
            [e setFragmentTexture:src atIndex:0];
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            [e endEncoding];
            y0_shot(dst, cb);
            if (drw) [cb presentDrawable:drw];
            [cb commit];
            [cb waitUntilCompleted];
        }
    }
}

static glctx* ctx_of(uint64_t h) {
    if (h < 0x10000 || h >= 0x10000 + 1024) return NULL;
    pthread_mutex_lock(&lk);
    glctx* x = ctxs[h - 0x10000];
    pthread_mutex_unlock(&lk);
    return x;
}
static uint64_t ctx_new(int core, glctx* share) {
    CGLPixelFormatAttribute a[] = { kCGLPFAOpenGLProfile, (CGLPixelFormatAttribute)(core ? kCGLOGLPVersion_GL4_Core : kCGLOGLPVersion_Legacy),
                                    kCGLPFAAccelerated, kCGLPFAAllowOfflineRenderers, 0 };
    CGLPixelFormatObj pix = NULL;
    GLint npix = 0;
    if (CGLChoosePixelFormat(a, &pix, &npix) != kCGLNoError || !pix) return 0;
    CGLContextObj cgl = NULL;
    CGLError e = CGLCreateContext(pix, share ? share->cgl : NULL, &cgl);
    CGLReleasePixelFormat(pix);
    if (e != kCGLNoError) return 0;
    glctx* x = calloc(1, sizeof *x);
    x->cgl = cgl;
    x->core = core;
    pthread_mutex_lock(&lk);
    uint64_t h = 0;
    for (int i = 0; i < 1024; i++) if (!ctxs[i]) { ctxs[i] = x; h = x->handle = 0x10000 + i; break; }
    pthread_mutex_unlock(&lk);
    if (!h) { CGLDestroyContext(cgl); free(x); }
    return h;
}

static void h_wglCreateContext(y0_ctx* c) {
    drawable* d = draw_of_dc(c->rcx, 0);
    if (!d || !d->pf) { SETERR(2000); RET(c, 0); return; }
    RET(c, ctx_new(0, NULL));
}
static void h_wglCreateLayerContext(y0_ctx* c) { h_wglCreateContext(c); }
static void h_wglCreateContextAttribsARB(y0_ctx* c) {
    glctx* share = c->rdx ? ctx_of(c->rdx) : NULL;
    if (c->rdx && !share) { SETERR(6); RET(c, 0); return; }
    int major = 1, minor = 0, profile = 1;
    for (const int32_t* a = (const int32_t*)c->r8; a && a[0]; a += 2) {
        if (a[0] == 0x2091) major = a[1];
        else if (a[0] == 0x2092) minor = a[1];
        else if (a[0] == 0x9126) profile = a[1];
    }
    if (profile & 4) { SETERR(0xc0002096); RET(c, 0); return; }
    if (major > 4 || (major == 4 && minor > 1)) { SETERR(0xc0002095); RET(c, 0); return; }
    drawable* d = c->rcx ? draw_of_dc(c->rcx, 0) : NULL;
    if (c->rcx && (!d || !d->pf)) { SETERR(2000); RET(c, 0); return; }
    uint64_t h = ctx_new(major >= 3, share);
    if (!h) SETERR(0xc0002095);
    RET(c, h);
}
static void unbind(void) {
    if (!cur) return;
    glFlush();
    cur->busy = 0;
    cur = NULL;
    CGLSetCurrentContext(NULL);
}
static void h_wglMakeCurrent(y0_ctx* c) {
    glctx* x = c->rdx ? ctx_of(c->rdx) : NULL;
    if (!c->rdx) { unbind(); RET(c, 1); return; }
    if (!x) { SETERR(6); RET(c, 0); return; }
    drawable* d = draw_of_dc(c->rcx, 0);
    if (!d || !d->pf) { SETERR(2000); RET(c, 0); return; }
    if (x != cur) {
        pthread_mutex_lock(&lk);
        int busy = x->busy;
        if (!busy) x->busy = 1;
        pthread_mutex_unlock(&lk);
        if (busy) { SETERR(0xaa); RET(c, 0); return; }
        if (cur) { glFlush(); cur->busy = 0; }
        CGLSetCurrentContext(x->cgl);
        cur = x;
        x->thread = pthread_self();
    }
    x->hdc = c->rcx;
    attach(x, d);
    RET(c, 1);
}
static void h_wglMakeContextCurrentARB(y0_ctx* c) { c->rdx = c->r8; h_wglMakeCurrent(c); }
static void h_wglDeleteContext(y0_ctx* c) {
    glctx* x = ctx_of(c->rcx);
    if (!x) { SETERR(6); RET(c, 0); return; }
    if (x == cur) unbind();
    else if (x->busy) { SETERR(0xaa); RET(c, 0); return; }
    pthread_mutex_lock(&lk);
    ctxs[c->rcx - 0x10000] = NULL;
    pthread_mutex_unlock(&lk);
    CGLDestroyContext(x->cgl);
    free(x);
    RET(c, 1);
}
static void h_wglGetCurrentContext(y0_ctx* c) { RET(c, cur ? cur->handle : 0); }
static void h_wglGetCurrentDC(y0_ctx* c) { RET(c, cur ? cur->hdc : 0); }
static void h_wglShareLists(y0_ctx* c) {
    glctx* a = ctx_of(c->rcx), *b = ctx_of(c->rdx);
    if (!a || !b || b->busy || b->fbo) { SETERR(0xaa); RET(c, 0); return; }
    CGLPixelFormatObj pix = CGLGetPixelFormat(b->cgl);
    CGLContextObj n = NULL;
    if (CGLCreateContext(pix, a->cgl, &n) != kCGLNoError) { RET(c, 0); return; }
    CGLDestroyContext(b->cgl);
    b->cgl = n;
    RET(c, 1);
}
static void h_wglCopyContext(y0_ctx* c) { RET(c, 0); }

static void swap(uint64_t hdc) {
    drawable* d = draw_of_dc(hdc, 0);
    if (!d || !cur || cur->dr != d) return;
    present(cur);
    uint32_t g = d->gen;
    surface_fit(d);
    if (g != d->gen) fbo_build(cur);
}
static void h_SwapBuffers(y0_ctx* c) {
    if (!y0_dc_window(c->rcx, NULL)) { SETERR(6); RET(c, 0); return; }
    swap(c->rcx);
    RET(c, 1);
}
static void h_wglSwapBuffers(y0_ctx* c) { h_SwapBuffers(c); }
static void h_wglSwapLayerBuffers(y0_ctx* c) { h_SwapBuffers(c); }

static void describe(int f, uint8_t* p) {
    memset(p, 0, 40);
    *(uint16_t*)p = 40;
    *(uint16_t*)(p + 2) = 1;
    *(uint32_t*)(p + 4) = 0x1 | 0x4 | 0x20 | 0x8000;
    p[9] = 32;
    p[10] = 8; p[11] = 16; p[12] = 8; p[13] = 8; p[14] = 8; p[15] = 0;
    p[16] = (uint8_t)fmt_alpha(f); p[17] = fmt_alpha(f) ? 24 : 0;
    p[18] = 64; p[19] = 16; p[20] = 16; p[21] = 16; p[22] = 16;
    p[23] = (uint8_t)fmt_depth(f);
    p[24] = (uint8_t)fmt_stencil(f);
}
static void h_ChoosePixelFormat(y0_ctx* c) {
    if (!y0_dc_window(c->rcx, NULL) || !c->rdx) { SETERR(87); RET(c, 0); return; }
    const uint8_t* p = (const uint8_t*)c->rdx;
    int dep = p[23], st = p[24];
    RET(c, (st || dep > 16 || !(dep || st) ? 1 : 9) + (p[16] ? 0 : 16));
}
static void h_DescribePixelFormat(y0_ctx* c) {
    if (!y0_dc_window(c->rcx, NULL)) { SETERR(6); RET(c, 0); return; }
    int f = (int)c->rdx;
    if (c->r9) {
        if (f < 1 || f > NFMT) { SETERR(2000); RET(c, 0); return; }
        if ((uint32_t)c->r8 >= 40) describe(f, (uint8_t*)c->r9);
    }
    RET(c, NFMT);
}
static void h_GetPixelFormat(y0_ctx* c) {
    if (!y0_dc_window(c->rcx, NULL)) { SETERR(6); RET(c, 0); return; }
    drawable* d = draw_of_dc(c->rcx, 0);
    if (!d || !d->pf) { SETERR(2000); RET(c, 0); return; }
    RET(c, d->pf);
}
static void h_SetPixelFormat(y0_ctx* c) {
    int f = (int)c->rdx;
    drawable* d = f >= 1 && f <= NFMT ? draw_of_dc(c->rcx, 1) : NULL;
    if (!d) { SETERR(2000); RET(c, 0); return; }
    if (d->pf) { RET(c, d->pf == f); return; }
    d->pf = f;
    RET(c, 1);
}

static int pf_attr(int f, int a, int* v) {
    switch (a) {
    case 0x2000: *v = NFMT; return 1;
    case 0x2001: case 0x2010: case 0x2011: *v = 1; return 1;
    case 0x2002: case 0x200F: case 0x2012: case 0x2004: case 0x2005: case 0x2006: case 0x200A: *v = 0; return 1;
    case 0x2003: *v = 0x2027; return 1;
    case 0x2007: *v = 0x2028; return 1;
    case 0x2008: case 0x2009: case 0x2024: *v = 0; return 1;
    case 0x2013: *v = 0x202B; return 1;
    case 0x2014: *v = 32; return 1;
    case 0x2015: case 0x2017: case 0x2019: *v = 8; return 1;
    case 0x201B: *v = fmt_alpha(f); return 1;
    case 0x2016: *v = 16; return 1;
    case 0x2018: *v = 8; return 1;
    case 0x201A: *v = 0; return 1;
    case 0x201C: *v = fmt_alpha(f) ? 24 : 0; return 1;
    case 0x201D: *v = 64; return 1;
    case 0x201E: case 0x201F: case 0x2020: case 0x2021: *v = 16; return 1;
    case 0x2022: *v = fmt_depth(f); return 1;
    case 0x2023: *v = fmt_stencil(f); return 1;
    case 0x2041: *v = fmt_samples(f) > 0; return 1;
    case 0x2042: *v = fmt_samples(f); return 1;
    case 0x20A9: *v = 1; return 1;
    }
    return 0;
}
static void h_wglGetPixelFormatAttribivARB(y0_ctx* c) {
    int f = (int)c->rdx;
    uint32_t n = (uint32_t)ARG(c, 3);
    const int32_t* at = (const int32_t*)ARG(c, 4);
    int32_t* out = (int32_t*)ARG(c, 5);
    for (uint32_t i = 0; i < n; i++) {
        int v = 0;
        if (at[i] != 0x2000 && (f < 1 || f > NFMT)) { SETERR(2000); RET(c, 0); return; }
        if (!pf_attr(f, at[i], &v)) { SETERR(13); RET(c, 0); return; }
        out[i] = v;
    }
    RET(c, 1);
}
static void h_wglGetPixelFormatAttribfvARB(y0_ctx* c) {
    int f = (int)c->rdx;
    uint32_t n = (uint32_t)ARG(c, 3);
    const int32_t* at = (const int32_t*)ARG(c, 4);
    float* out = (float*)ARG(c, 5);
    for (uint32_t i = 0; i < n; i++) {
        int v = 0;
        if (at[i] != 0x2000 && (f < 1 || f > NFMT)) { SETERR(2000); RET(c, 0); return; }
        if (!pf_attr(f, at[i], &v)) { SETERR(13); RET(c, 0); return; }
        out[i] = (float)v;
    }
    RET(c, 1);
}
static int pf_matches(int f, int a, int want) {
    int v;
    switch (a) {
    case 0x2001: case 0x2010: case 0x2011: case 0x2041: case 0x20A9: case 0x2007: return 1;
    case 0x2002: case 0x200F: case 0x2012: return !want;
    case 0x2003: return want == 0x2027;
    case 0x2013: return want == 0x202B;
    }
    if (!pf_attr(f, a, &v)) return 1;
    return v >= want;
}
static void h_wglChoosePixelFormatARB(y0_ctx* c) {
    const int32_t* ia = (const int32_t*)c->rdx;
    uint32_t max = (uint32_t)c->r9;
    int32_t* out = (int32_t*)ARG(c, 4);
    uint32_t* num = (uint32_t*)ARG(c, 5);
    int dep = 0, st = 0, ms = 0, al = 0;
    int cand[NFMT], k = 0;
    for (const int32_t* a = ia; a && a[0]; a += 2) {
        if (a[0] == 0x2022) dep = a[1];
        else if (a[0] == 0x2023) st = a[1];
        else if (a[0] == 0x2042) ms = a[1];
        else if (a[0] == 0x201B) al = a[1];
    }
    for (int f = 1; f <= NFMT; f++) {
        int ok = 1;
        for (const int32_t* a = ia; ok && a && a[0]; a += 2) ok = pf_matches(f, a[0], a[1]);
        if (ok) cand[k++] = f;
    }
    for (int i = 1; i < k; i++)
        for (int j = i; j > 0; j--) {
            int a = cand[j - 1], b = cand[j];
            int ka = (fmt_samples(a) - ms) * 1000000 + (fmt_depth(a) - dep) * 10000 + (fmt_stencil(a) - st) * 100 + fmt_alpha(a) - al;
            int kb = (fmt_samples(b) - ms) * 1000000 + (fmt_depth(b) - dep) * 10000 + (fmt_stencil(b) - st) * 100 + fmt_alpha(b) - al;
            if (kb >= ka) break;
            cand[j - 1] = b; cand[j] = a;
        }
    uint32_t m = (uint32_t)k < max ? (uint32_t)k : max;
    for (uint32_t i = 0; i < m && out; i++) out[i] = cand[i];
    if (num) *num = m;
    RET(c, 1);
}

static const char wgl_ext[] = "WGL_ARB_extensions_string WGL_EXT_extensions_string WGL_ARB_pixel_format WGL_ARB_multisample WGL_ARB_framebuffer_sRGB "
                              "WGL_EXT_framebuffer_sRGB WGL_ARB_create_context WGL_ARB_create_context_profile WGL_ARB_make_current_read "
                              "WGL_EXT_swap_control";
static void h_wglGetExtensionsStringARB(y0_ctx* c) { RET(c, (uint64_t)wgl_ext); }
static void h_wglGetExtensionsStringEXT(y0_ctx* c) { RET(c, (uint64_t)wgl_ext); }
static void h_wglSwapIntervalEXT(y0_ctx* c) {
    if (!cur || !cur->dr) { SETERR(2000); RET(c, 0); return; }
    int v = (int)c->rcx;
    if (v < 0) { SETERR(13); RET(c, 0); return; }
    cur->dr->interval = v;
    RET(c, 1);
}
static void h_wglGetSwapIntervalEXT(y0_ctx* c) { RET(c, cur && cur->dr ? cur->dr->interval : 1); }
static void h_wglGetCurrentReadDCARB(y0_ctx* c) { RET(c, cur ? cur->hdc : 0); }
static void h_wglUseFontBitmapsA(y0_ctx* c) { RET(c, 0); }
static void h_wglUseFontBitmapsW(y0_ctx* c) { RET(c, 0); }
static void h_wglUseFontOutlinesA(y0_ctx* c) { RET(c, 0); }
static void h_wglUseFontOutlinesW(y0_ctx* c) { RET(c, 0); }
static void h_wglDescribeLayerPlane(y0_ctx* c) { RET(c, 0); }
static void h_wglGetLayerPaletteEntries(y0_ctx* c) { RET(c, 0); }
static void h_wglSetLayerPaletteEntries(y0_ctx* c) { RET(c, 0); }
static void h_wglRealizeLayerPalette(y0_ctx* c) { RET(c, 0); }

static const char* const wgl_procs[] = { "wglCreateContextAttribsARB", "wglChoosePixelFormatARB", "wglGetPixelFormatAttribivARB",
                                         "wglGetPixelFormatAttribfvARB", "wglGetExtensionsStringARB", "wglGetExtensionsStringEXT",
                                         "wglSwapIntervalEXT", "wglGetSwapIntervalEXT", "wglMakeContextCurrentARB", "wglGetCurrentReadDCARB", NULL };

void* y0gl_resolve(const char* name, const char* alias) {
    static void* lib;
    if (!lib) lib = dlopen("/System/Library/Frameworks/OpenGL.framework/OpenGL", RTLD_NOW | RTLD_LOCAL);
    void* p = lib ? dlsym(lib, name) : NULL;
    if (!p && alias && lib) p = dlsym(lib, alias);
    return p;
}
static const char* alias_of(const char* n) {
    for (int i = 0; y0gl_aliases[i][0]; i++) if (!strcmp(y0gl_aliases[i][0], n)) return y0gl_aliases[i][1];
    return NULL;
}
static void h_wglGetProcAddress(y0_ctx* c) {
    const char* n = (const char*)c->rcx;
    if (!cur || !n) { SETERR(2000); RET(c, 0); return; }
    if (!strncmp(n, "wgl", 3)) {
        for (int i = 0; wgl_procs[i]; i++) if (!strcmp(wgl_procs[i], n)) { RET(c, y0_thunk_for("opengl32", n)); return; }
        SETERR(127);
        RET(c, 0);
        return;
    }
    const char* dll = y0_host_impl("y0gl", n) ? "y0gl" : y0_host_impl("opengl32", n) ? "opengl32" : NULL;
    if (!dll || !y0gl_resolve(n, alias_of(n))) { SETERR(127); RET(c, 0); return; }
    RET(c, y0_thunk_for(dll, n));
}
static void h_wglGetDefaultProcAddress(y0_ctx* c) { h_wglGetProcAddress(c); }

static GLenum map_buf(GLenum b) {
    switch (b) {
    case GL_FRONT: case GL_BACK: case GL_FRONT_LEFT: case GL_BACK_LEFT: case GL_FRONT_AND_BACK: case GL_LEFT: return GL_COLOR_ATTACHMENT0;
    }
    return b;
}
static GLuint bound(GLenum pname) { GLint v = 0; glGetIntegerv(pname, &v); return (GLuint)v; }
void y0gl_glBindFramebuffer(y0_ctx* c) {
    GLuint f = (GLuint)c->rdx;
    glBindFramebuffer((GLenum)c->rcx, f ? f : our_fbo());
}
void y0gl_glBindFramebufferEXT(y0_ctx* c) { y0gl_glBindFramebuffer(c); }
void y0gl_glGetIntegerv(y0_ctx* c) {
    GLenum p = (GLenum)c->rcx;
    GLint* v = (GLint*)c->rdx;
    glGetIntegerv(p, v);
    GLuint f = our_fbo();
    if (!f) return;
    if ((p == GL_DRAW_FRAMEBUFFER_BINDING || p == GL_READ_FRAMEBUFFER_BINDING) && (GLuint)*v == f) *v = 0;
    else if ((p == GL_DRAW_BUFFER || p == GL_DRAW_BUFFER0) && bound(GL_DRAW_FRAMEBUFFER_BINDING) == f && *v == GL_COLOR_ATTACHMENT0) *v = GL_BACK;
    else if (p == GL_READ_BUFFER && bound(GL_READ_FRAMEBUFFER_BINDING) == f && *v == GL_COLOR_ATTACHMENT0) *v = GL_BACK;
    else if (p == 0x0C32) *v = 1;
}
void y0gl_glDrawBuffer(y0_ctx* c) {
    GLenum b = (GLenum)c->rcx;
    glDrawBuffer(our_fbo() && bound(GL_DRAW_FRAMEBUFFER_BINDING) == our_fbo() ? map_buf(b) : b);
}
void y0gl_glReadBuffer(y0_ctx* c) {
    GLenum b = (GLenum)c->rcx;
    glReadBuffer(our_fbo() && bound(GL_READ_FRAMEBUFFER_BINDING) == our_fbo() ? map_buf(b) : b);
}
void y0gl_glDrawBuffers(y0_ctx* c) {
    GLsizei n = (GLsizei)c->rcx;
    const GLenum* b = (const GLenum*)c->rdx;
    if (!our_fbo() || bound(GL_DRAW_FRAMEBUFFER_BINDING) != our_fbo() || n <= 0 || n > 16) { glDrawBuffers(n, b); return; }
    GLenum m[16];
    for (GLsizei i = 0; i < n; i++) m[i] = map_buf(b[i]);
    glDrawBuffers(n, m);
}
void y0gl_glDrawBuffersARB(y0_ctx* c) { y0gl_glDrawBuffers(c); }
void y0gl_glGetFramebufferAttachmentParameteriv(y0_ctx* c) {
    GLenum t = (GLenum)c->rcx, a = (GLenum)c->rdx, p = (GLenum)c->r8;
    GLint* v = (GLint*)c->r9;
    GLenum q = t == GL_READ_FRAMEBUFFER ? GL_READ_FRAMEBUFFER_BINDING : GL_DRAW_FRAMEBUFFER_BINDING;
    if (!our_fbo() || bound(q) != our_fbo()) { glGetFramebufferAttachmentParameteriv(t, a, p, v); return; }
    GLenum m = a == GL_DEPTH ? GL_DEPTH_ATTACHMENT : a == GL_STENCIL ? GL_STENCIL_ATTACHMENT : map_buf(a);
    if (p == GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME) { *v = 0; return; }
    glGetFramebufferAttachmentParameteriv(t, m, p, v);
    if (p == GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE && *v != GL_NONE) *v = GL_FRAMEBUFFER_DEFAULT;
}
void y0gl_glGetFramebufferAttachmentParameterivEXT(y0_ctx* c) { y0gl_glGetFramebufferAttachmentParameteriv(c); }

#define W(n) { "opengl32", #n, h_##n },
const y0_export y0_wgl_exports[] = {
    W(wglCreateContext) W(wglCreateLayerContext) W(wglCreateContextAttribsARB) W(wglMakeCurrent) W(wglMakeContextCurrentARB)
    W(wglDeleteContext) W(wglGetCurrentContext) W(wglGetCurrentDC) W(wglShareLists) W(wglCopyContext) W(wglGetProcAddress)
    W(wglGetDefaultProcAddress) W(wglSwapBuffers) W(wglSwapLayerBuffers) W(wglGetPixelFormatAttribivARB) W(wglGetPixelFormatAttribfvARB)
    W(wglChoosePixelFormatARB) W(wglGetExtensionsStringARB) W(wglGetExtensionsStringEXT) W(wglSwapIntervalEXT) W(wglGetSwapIntervalEXT)
    W(wglGetCurrentReadDCARB) W(wglUseFontBitmapsA) W(wglUseFontBitmapsW) W(wglUseFontOutlinesA) W(wglUseFontOutlinesW)
    W(wglDescribeLayerPlane) W(wglGetLayerPaletteEntries) W(wglSetLayerPaletteEntries) W(wglRealizeLayerPalette)
    { "opengl32", "wglChoosePixelFormat", h_ChoosePixelFormat }, { "opengl32", "wglDescribePixelFormat", h_DescribePixelFormat },
    { "opengl32", "wglGetPixelFormat", h_GetPixelFormat }, { "opengl32", "wglSetPixelFormat", h_SetPixelFormat },
    { "gdi32", "ChoosePixelFormat", h_ChoosePixelFormat }, { "gdi32", "DescribePixelFormat", h_DescribePixelFormat },
    { "gdi32", "GetPixelFormat", h_GetPixelFormat }, { "gdi32", "SetPixelFormat", h_SetPixelFormat }, { "gdi32", "SwapBuffers", h_SwapBuffers },
};
const size_t y0_wgl_nexports = sizeof y0_wgl_exports / sizeof *y0_wgl_exports;
