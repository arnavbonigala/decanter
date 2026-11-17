#include "k32.h"
#include <CoreText/CoreText.h>
#include <CoreGraphics/CoreGraphics.h>
#include <string.h>
#include <strings.h>
#include <math.h>
#include <limits.h>
#pragma clang diagnostic ignored "-Wdeprecated-declarations"

y0_hostfn y0_host_impl(const char* dll, const char* name);

enum { G_FREE, G_PEN = 1, G_BRUSH = 2, G_DC = 3, G_PAL = 5, G_FONT = 6, G_BITMAP = 7, G_REGION = 8, G_MEMDC = 10 };
#define CLR_INVALID 0xffffffffu

typedef struct font_real {
    CTFontRef ct;
    int ppem, ascent, descent, ext_lead, ave, maxw, weight, upem, fixed, family;
    const uint8_t* hdmx;
    CFDataRef hdmx_data;
    int hdmx_rec, hdmx_size, hdmx_ppem;
} font_real;

typedef struct gobj {
    int type, stock, deleted, refs;
    uint32_t color, style, hatch;
    int width;
    int w, h, bpp, stride, topdown, dib, mono;
    uint8_t* bits;
    uint32_t masks[3];
    uint32_t pal[256];
    int npal;
    uint16_t lf[46];
    font_real* fr;
    int32_t rgn[4];
    struct dcstate {
        uint32_t bitmap, brush, pen, font, pal;
        uint32_t text, bk, dc_brush, dc_pen;
        int bkmode, align, stretch, rop2, mapmode;
        int32_t px, py, vx, vy, wx, wy;
    } s, saved[16];
    int nsaved;
    uint64_t hwnd;
    int is_screen, released, memdc_deleted;
} gobj;

static gobj* objs[16384];
static pthread_mutex_t g_lk = PTHREAD_MUTEX_INITIALIZER;
static uint32_t stock_h[20];

static uint32_t handle_of(int idx, int type) { return (uint32_t)idx | ((uint32_t)(type & 0x1f) << 16) | 0x01000000u; }
static gobj* G(uint64_t h) {
    if (!h || (h >> 32)) return NULL;
    uint32_t i = (uint32_t)h & 0xffff;
    if (i >= 16384 || ((uint32_t)h & 0xff000000u) != 0x01000000u) return NULL;
    gobj* o = objs[i];
    if (!o || o->type == G_FREE || (((uint32_t)h >> 16) & 0x1f) != (uint32_t)(o->type == G_MEMDC ? G_MEMDC : o->type)) {
        if (o && o->memdc_deleted && (((uint32_t)h >> 16) & 0x1f) == G_MEMDC) return o;
        return NULL;
    }
    return o;
}
static uint32_t gnew(int type, gobj** out) {
    pthread_mutex_lock(&g_lk);
    for (int i = 1; i < 16384; i++) {
        if (!objs[i]) {
            gobj* o = calloc(1, sizeof *o);
            o->type = type;
            objs[i] = o;
            pthread_mutex_unlock(&g_lk);
            if (out) *out = o;
            return handle_of(i, type);
        }
    }
    pthread_mutex_unlock(&g_lk);
    return 0;
}
static void gfree(uint64_t h) {
    uint32_t i = (uint32_t)h & 0xffff;
    pthread_mutex_lock(&g_lk);
    gobj* o = objs[i];
    objs[i] = NULL;
    pthread_mutex_unlock(&g_lk);
    if (!o) return;
    if (o->type == G_BITMAP) free(o->bits);
    if (o->fr) { if (o->fr->ct) CFRelease(o->fr->ct); if (o->fr->hdmx_data) CFRelease(o->fr->hdmx_data); free(o->fr); }
    free(o);
}

static uint32_t rgb_to_word(uint32_t c) { return ((c & 0xff) << 16) | (c & 0xff00) | ((c >> 16) & 0xff); }
static uint32_t word_to_rgb(uint32_t w) { return ((w >> 16) & 0xff) | (w & 0xff00) | ((w & 0xff) << 16); }
static uint32_t sys_color(int i) {
    y0_ctx t = { 0 };
    t.rcx = (uint64_t)i;
    y0_host_impl("user32", "GetSysColor")(&t);
    return (uint32_t)t.rax;
}

static uint32_t mk_brush(uint32_t style, uint32_t color, uint32_t hatch) {
    gobj* o;
    uint32_t h = gnew(G_BRUSH, &o);
    o->style = style;
    o->color = color & 0xffffff;
    o->hatch = hatch;
    return h;
}
static uint32_t mk_pen(uint32_t style, int width, uint32_t color) {
    gobj* o;
    uint32_t h = gnew(G_PEN, &o);
    o->style = style;
    o->width = width;
    o->color = color & 0xffffff;
    return h;
}
static uint32_t mk_bitmap(int w, int h, int bpp, int dib, int topdown) {
    gobj* o;
    uint32_t hb = gnew(G_BITMAP, &o);
    o->w = w;
    o->h = h;
    o->bpp = bpp;
    o->dib = dib;
    o->topdown = dib ? topdown : 1;
    o->mono = bpp == 1;
    o->stride = dib ? ((w * bpp + 31) / 32) * 4 : ((w * bpp + 15) / 16) * 2;
    o->bits = calloc((size_t)o->stride * (size_t)(h ? h : 1), 1);
    if (o->mono) { o->pal[0] = 0; o->pal[1] = 0xffffff; o->npal = 2; }
    return hb;
}
static uint32_t mk_font(const uint16_t* lf) {
    gobj* o;
    uint32_t h = gnew(G_FONT, &o);
    memcpy(o->lf, lf, 92);
    return h;
}
static void set_face(uint16_t* lf, const char* face) {
    uint16_t* f = lf + 14;
    memset(f, 0, 64);
    for (int i = 0; face[i] && i < 31; i++) f[i] = (uint8_t)face[i];
}
static void init_stock(void) {
    static const uint32_t colors[5] = { 0xffffff, 0xc0c0c0, 0x808080, 0x404040, 0 };
    for (int i = 0; i < 5; i++) stock_h[i] = mk_brush(0, colors[i], 0);
    stock_h[5] = mk_brush(1, 0, 0);
    stock_h[6] = mk_pen(0, 0, 0xffffff);
    stock_h[7] = mk_pen(0, 0, 0);
    stock_h[8] = mk_pen(5, 0, 0);
    struct { int idx, height, weight, pitch; const char* face; } fonts[] = {
        { 10, 12, 400, 1, "Terminal" }, { 11, 12, 400, 1, "Courier" }, { 12, 12, 400, 2, "MS Sans Serif" }, { 13, 16, 700, 2, "System" },
        { 14, 16, 700, 2, "System" }, { 16, 16, 700, 1, "Fixedsys" }, { 17, -11, 400, 0, "MS Shell Dlg" },
    };
    for (size_t i = 0; i < sizeof fonts / sizeof fonts[0]; i++) {
        uint16_t lf[46] = { 0 };
        *(int32_t*)lf = fonts[i].height;
        *(int32_t*)(lf + 8) = fonts[i].weight;
        ((uint8_t*)lf)[27] = (uint8_t)fonts[i].pitch;
        set_face(lf, fonts[i].face);
        stock_h[fonts[i].idx] = mk_font(lf);
    }
    gobj* p;
    stock_h[15] = gnew(G_PAL, &p);
    stock_h[18] = mk_brush(0, 0xffffff, 0);
    stock_h[19] = mk_pen(0, 0, 0);
    stock_h[9] = mk_bitmap(1, 1, 1, 0, 1);
    for (int i = 0; i < 20; i++) { gobj* o = G(stock_h[i]); if (o) o->stock = 1; }
}
static pthread_once_t stock_once = PTHREAD_ONCE_INIT;
static void S(void) { pthread_once(&stock_once, init_stock); }

static void dc_defaults(gobj* d) {
    d->s.bitmap = stock_h[9];
    d->s.brush = stock_h[0];
    d->s.pen = stock_h[7];
    d->s.font = stock_h[13];
    d->s.pal = stock_h[15];
    d->s.text = 0;
    d->s.bk = 0xffffff;
    d->s.bkmode = 2;
    d->s.stretch = 1;
    d->s.rop2 = 13;
    d->s.mapmode = 1;
    d->s.dc_brush = 0xffffff;
    d->s.dc_pen = 0;
}
static gobj* DC(uint64_t h) { gobj* o = G(h); return o && (o->type == G_DC || o->type == G_MEMDC) && !o->memdc_deleted ? o : NULL; }
static gobj* sel_bitmap(gobj* d) { return d && d->type == G_MEMDC ? G(d->s.bitmap) : NULL; }

static uint8_t* row(gobj* b, int y) { return b->bits + (size_t)(b->topdown ? y : b->h - 1 - y) * (size_t)b->stride; }
static uint32_t get_word(gobj* b, int x, int y) {
    uint8_t* r = row(b, y);
    switch (b->bpp) {
    case 32: return ((uint32_t*)r)[x];
    case 24: return r[x * 3] | (uint32_t)r[x * 3 + 1] << 8 | (uint32_t)r[x * 3 + 2] << 16;
    case 16: {
        uint16_t v = ((uint16_t*)r)[x];
        uint32_t rr = (v >> 10) & 31, gg = (v >> 5) & 31, bb = v & 31;
        return ((rr << 3 | rr >> 2) << 16) | ((gg << 3 | gg >> 2) << 8) | (bb << 3 | bb >> 2);
    }
    case 8: return rgb_to_word(b->pal[r[x]]);
    case 4: return rgb_to_word(b->pal[(r[x / 2] >> ((x & 1) ? 0 : 4)) & 15]);
    case 1: return rgb_to_word(b->pal[(r[x / 8] >> (7 - (x & 7))) & 1]);
    }
    return 0;
}
static int nearest_index(gobj* b, uint32_t word) {
    uint32_t c = word_to_rgb(word);
    int best = 0;
    long bd = 1L << 30;
    for (int i = 0; i < b->npal; i++) {
        long dr = (long)(b->pal[i] & 0xff) - (long)(c & 0xff), dg = (long)((b->pal[i] >> 8) & 0xff) - (long)((c >> 8) & 0xff), db = (long)((b->pal[i] >> 16) & 0xff) - (long)((c >> 16) & 0xff);
        long dd = dr * dr + dg * dg + db * db;
        if (dd < bd) { bd = dd; best = i; }
    }
    return best;
}
static void put_word(gobj* b, int x, int y, uint32_t w) {
    uint8_t* r = row(b, y);
    switch (b->bpp) {
    case 32: ((uint32_t*)r)[x] = w; break;
    case 24: r[x * 3] = (uint8_t)w; r[x * 3 + 1] = (uint8_t)(w >> 8); r[x * 3 + 2] = (uint8_t)(w >> 16); break;
    case 16: ((uint16_t*)r)[x] = (uint16_t)((((w >> 19) & 31) << 10) | (((w >> 11) & 31) << 5) | ((w >> 3) & 31)); break;
    case 8: r[x] = (uint8_t)nearest_index(b, w); break;
    case 4: { int i = nearest_index(b, w); r[x / 2] = (uint8_t)((x & 1) ? (r[x / 2] & 0xf0) | i : (r[x / 2] & 0x0f) | i << 4); break; }
    case 1: {
        uint32_t c = word_to_rgb(w);
        int bit = b->mono ? (c == b->pal[1]) || ((c & 0xff) + ((c >> 8) & 0xff) + ((c >> 16) & 0xff) > 382 && c != b->pal[0]) : nearest_index(b, w);
        if (bit) r[x / 8] |= (uint8_t)(0x80 >> (x & 7)); else r[x / 8] &= (uint8_t)~(0x80 >> (x & 7));
        break;
    }
    }
}

static uint32_t rop3(uint32_t idx, uint32_t p, uint32_t s, uint32_t d) {
    uint32_t r = 0;
    for (int k = 0; k < 8; k++) {
        if (!((idx >> k) & 1)) continue;
        r |= ((k & 4) ? p : ~p) & ((k & 2) ? s : ~s) & ((k & 1) ? d : ~d);
    }
    return r;
}
static uint32_t brush_word(gobj* d) {
    gobj* br = G(d->s.brush);
    if (!br) return 0;
    if (d->s.brush == stock_h[18]) return rgb_to_word(d->s.dc_brush);
    return rgb_to_word(br->color);
}
static int brush_null(gobj* d) { gobj* br = G(d->s.brush); return !br || br->style == 1; }

static void fill_area(gobj* bm, int x0, int y0, int x1, int y1, uint32_t word) {
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > bm->w) x1 = bm->w;
    if (y1 > bm->h) y1 = bm->h;
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) put_word(bm, x, y, word);
}
static int32_t ox(gobj* d) { return d->s.vx - d->s.wx; }
static int32_t oy(gobj* d) { return d->s.vy - d->s.wy; }

static void h_GetStockObject(y0_ctx* c) { S(); uint32_t i = (uint32_t)c->rcx; RET(c, i < 20 ? stock_h[i] : 0); }
static void h_GetObjectType(y0_ctx* c) {
    S();
    gobj* o = G(c->rcx);
    if (!o) { SETERR(6); RET(c, 0); return; }
    RET(c, o->memdc_deleted ? G_DC : o->type);
}
static void h_CreateSolidBrush(y0_ctx* c) { S(); RET(c, mk_brush(0, (uint32_t)c->rcx, 0)); }
static void h_CreateHatchBrush(y0_ctx* c) { S(); RET(c, mk_brush(2, (uint32_t)c->rdx, (uint32_t)c->rcx)); }
static void h_CreateBrushIndirect(y0_ctx* c) {
    S();
    const uint32_t* lb = (const uint32_t*)c->rcx;
    if (!lb) { RET(c, 0); return; }
    RET(c, mk_brush(lb[0], lb[1], (uint32_t)*(const uint64_t*)(lb + 2)));
}
static void h_CreatePatternBrush(y0_ctx* c) { S(); RET(c, mk_brush(3, 0, (uint32_t)c->rcx)); }
static void h_CreatePen(y0_ctx* c) { S(); RET(c, mk_pen((uint32_t)c->rcx, (int)c->rdx, (uint32_t)c->r8)); }
static void h_CreatePenIndirect(y0_ctx* c) {
    S();
    const int32_t* lp = (const int32_t*)c->rcx;
    RET(c, lp ? mk_pen((uint32_t)lp[0], lp[1], (uint32_t)lp[3]) : 0);
}
static void h_ExtCreatePen(y0_ctx* c) {
    S();
    const uint32_t* lb = (const uint32_t*)c->r8;
    RET(c, mk_pen((uint32_t)c->rcx & 0xf, (int)c->rdx, lb ? lb[1] : 0));
}

static int is_selected(uint32_t h) {
    for (int i = 1; i < 16384; i++) {
        gobj* o = objs[i];
        if (o && (o->type == G_MEMDC || o->type == G_DC) && !o->memdc_deleted && (o->s.bitmap == h || o->s.brush == h || o->s.pen == h || o->s.font == h)) return 1;
    }
    return 0;
}
static void h_DeleteObject(y0_ctx* c) {
    S();
    gobj* o = G(c->rcx);
    if (!o || o->deleted || o->type == G_DC || o->type == G_MEMDC) { RET(c, 0); return; }
    if (o->stock) { RET(c, 1); return; }
    if (o->type == G_BRUSH) { o->deleted = 1; RET(c, 1); return; }
    pthread_mutex_lock(&g_lk);
    int sel = is_selected((uint32_t)c->rcx);
    pthread_mutex_unlock(&g_lk);
    if (sel) { o->deleted = 2; RET(c, 1); return; }
    gfree(c->rcx);
    RET(c, 1);
}
static void maybe_free_deselected(uint32_t h) {
    gobj* o = G(h);
    if (!o || o->deleted != 2) return;
    pthread_mutex_lock(&g_lk);
    int sel = is_selected(h);
    pthread_mutex_unlock(&g_lk);
    if (!sel) gfree(h);
}

static int fill_logfont_a(const uint16_t* w, uint8_t* a) {
    memcpy(a, w, 28);
    for (int i = 0; i < 32; i++) a[28 + i] = (uint8_t)w[14 + i];
    return 60;
}
static void h_GetObjectW(y0_ctx* c) {
    S();
    gobj* o = G(c->rcx);
    int cb = (int)c->rdx;
    uint8_t* out = (uint8_t*)c->r8;
    if (!o) { RET(c, 0); return; }
    uint8_t tmp[128] = { 0 };
    int n = 0;
    switch (o->type) {
    case G_BRUSH: n = 16; *(uint32_t*)tmp = o->style; *(uint32_t*)(tmp + 4) = o->color; *(uint64_t*)(tmp + 8) = o->hatch; break;
    case G_PEN: n = 16; *(uint32_t*)tmp = o->style; *(int32_t*)(tmp + 4) = o->width; *(uint32_t*)(tmp + 12) = o->color; break;
    case G_FONT: n = 92; memcpy(tmp, o->lf, 92); break;
    case G_PAL: n = 2; *(uint16_t*)tmp = 20; break;
    case G_BITMAP:
        *(int32_t*)(tmp + 4) = o->w; *(int32_t*)(tmp + 8) = o->h; *(int32_t*)(tmp + 12) = o->stride;
        *(uint16_t*)(tmp + 16) = 1; *(uint16_t*)(tmp + 18) = (uint16_t)o->bpp;
        *(uint64_t*)(tmp + 24) = o->dib ? (uint64_t)o->bits : 0;
        n = 32;
        if (o->dib && cb >= 104) {
            uint8_t* bi = tmp + 32;
            *(uint32_t*)bi = 40; *(int32_t*)(bi + 4) = o->w; *(int32_t*)(bi + 8) = o->h;
            *(uint16_t*)(bi + 12) = 1; *(uint16_t*)(bi + 14) = (uint16_t)o->bpp;
            *(uint32_t*)(bi + 16) = o->masks[0] ? 3 : 0;
            *(uint32_t*)(bi + 20) = (uint32_t)(o->stride * o->h);
            memcpy(tmp + 72, o->masks, 12);
            n = 104;
        }
        break;
    case G_REGION: n = 0; break;
    }
    if (!out) { RET(c, n); return; }
    if (o->type == G_BITMAP) { if (cb < 32) { RET(c, 0); return; } if (cb < n) n = 32; }
    memcpy(out, tmp, (size_t)(cb < n ? cb : n));
    RET(c, n);
}
static void h_GetObjectA(y0_ctx* c) {
    gobj* o = G(c->rcx);
    if (o && o->type == G_FONT) {
        uint8_t a[60];
        fill_logfont_a(o->lf, a);
        if (c->r8) memcpy((void*)c->r8, a, (size_t)((int)c->rdx < 60 ? (int)c->rdx : 60));
        RET(c, 60);
        return;
    }
    h_GetObjectW(c);
}

static uint32_t new_dc(int type, uint64_t hwnd, int screen) {
    S();
    gobj* d;
    uint32_t h = gnew(type, &d);
    dc_defaults(d);
    d->hwnd = hwnd;
    d->is_screen = screen;
    return h;
}
static void h_CreateCompatibleDC(y0_ctx* c) { RET(c, new_dc(G_MEMDC, 0, 0)); }
static void h_CreateDCW(y0_ctx* c) { RET(c, new_dc(G_DC, 0, 1)); }
static void h_CreateDCA(y0_ctx* c) { RET(c, new_dc(G_DC, 0, 1)); }
static void h_CreateICW(y0_ctx* c) { RET(c, new_dc(G_DC, 0, 1)); }
static void h_CreateICA(y0_ctx* c) { RET(c, new_dc(G_DC, 0, 1)); }
static void release_selection(gobj* d) {
    uint32_t sel[4] = { d->s.bitmap, d->s.brush, d->s.pen, d->s.font };
    d->s.bitmap = d->s.brush = d->s.pen = d->s.font = 0;
    for (int i = 0; i < 4; i++) maybe_free_deselected(sel[i]);
}
static void h_DeleteDC(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { SETERR(6); RET(c, 0); return; }
    release_selection(d);
    if (d->type == G_MEMDC) { d->memdc_deleted = 1; RET(c, 1); return; }
    gfree(c->rcx);
    RET(c, 1);
}
static void h_GetDC(y0_ctx* c) { RET(c, new_dc(G_DC, c->rcx, c->rcx == 0)); }
static void h_GetWindowDC(y0_ctx* c) { RET(c, new_dc(G_DC, c->rcx, c->rcx == 0)); }
static void h_GetDCEx(y0_ctx* c) { RET(c, new_dc(G_DC, c->rcx, c->rcx == 0)); }
static void h_ReleaseDC(y0_ctx* c) {
    gobj* d = DC(c->rdx);
    if (!d || d->type != G_DC) { RET(c, 0); return; }
    release_selection(d);
    gfree(c->rdx);
    RET(c, 1);
}
static void h_BeginPaint(y0_ctx* c) {
    uint8_t* ps = (uint8_t*)c->rdx;
    if (!ps) { RET(c, 0); return; }
    memset(ps, 0, 72);
    uint32_t dc = new_dc(G_DC, c->rcx, 0);
    *(uint64_t*)ps = dc;
    y0_ctx t = *c;
    t.rcx = c->rcx;
    t.rdx = (uint64_t)(ps + 12);
    y0_host_impl("user32", "GetClientRect")(&t);
    RET(c, dc);
}
static void h_EndPaint(y0_ctx* c) {
    const uint8_t* ps = (const uint8_t*)c->rdx;
    if (ps) { gobj* d = DC(*(const uint64_t*)ps); if (d) { release_selection(d); gfree(*(const uint64_t*)ps); } }
    RET(c, 1);
}

static void h_SelectObject(y0_ctx* c) {
    S();
    gobj* d = DC(c->rcx);
    gobj* o = G(c->rdx);
    if (!d || !o) { SETERR(87); RET(c, 0); return; }
    uint32_t* slot = o->type == G_BITMAP ? &d->s.bitmap : o->type == G_BRUSH ? &d->s.brush : o->type == G_PEN ? &d->s.pen : o->type == G_FONT ? &d->s.font : NULL;
    if (o->type == G_REGION) { RET(c, 2); return; }
    if (!slot || (o->type == G_BITMAP && d->type != G_MEMDC)) { RET(c, 0); return; }
    if (o->type == G_BITMAP && o->deleted) { RET(c, 0); return; }
    uint32_t old = *slot;
    *slot = (uint32_t)c->rdx;
    if (old != *slot) maybe_free_deselected(old);
    RET(c, old);
}
static void h_GetCurrentObject(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    uint32_t t = (uint32_t)c->rdx;
    RET(c, t == G_BITMAP ? d->s.bitmap : t == G_BRUSH ? d->s.brush : t == G_PEN ? d->s.pen : t == G_FONT ? d->s.font : t == G_PAL ? d->s.pal : 0);
}
static void h_SaveDC(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d || d->nsaved >= 16) { RET(c, 0); return; }
    d->saved[d->nsaved++] = d->s;
    RET(c, d->nsaved);
}
static void h_RestoreDC(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    int n = (int)c->rdx;
    if (!d) { RET(c, 0); return; }
    int target = n < 0 ? d->nsaved + n : n - 1;
    if (target < 0 || target >= d->nsaved) { RET(c, 0); return; }
    d->s = d->saved[target];
    d->nsaved = target;
    RET(c, 1);
}

#define DCGET(field) do { gobj* d = DC(c->rcx); RET(c, d ? (uint64_t)d->s.field : 0); } while (0)
#define DCSET(field, invalid) do { gobj* d = DC(c->rcx); if (!d) { RET(c, invalid); return; } uint64_t old = (uint64_t)(uint32_t)d->s.field; d->s.field = (__typeof__(d->s.field))c->rdx; RET(c, old); } while (0)
static void h_SetTextColor(y0_ctx* c) { DCSET(text, CLR_INVALID); }
static void h_GetTextColor(y0_ctx* c) { DCGET(text); }
static void h_SetBkColor(y0_ctx* c) { DCSET(bk, CLR_INVALID); }
static void h_GetBkColor(y0_ctx* c) { DCGET(bk); }
static void h_SetBkMode(y0_ctx* c) { if ((uint32_t)c->rdx < 1 || (uint32_t)c->rdx > 2) { RET(c, 0); return; } DCSET(bkmode, 0); }
static void h_GetBkMode(y0_ctx* c) { DCGET(bkmode); }
static void h_SetTextAlign(y0_ctx* c) { DCSET(align, 0xffffffffu); }
static void h_GetTextAlign(y0_ctx* c) { DCGET(align); }
static void h_SetStretchBltMode(y0_ctx* c) { DCSET(stretch, 0); }
static void h_GetStretchBltMode(y0_ctx* c) { DCGET(stretch); }
static void h_SetROP2(y0_ctx* c) { DCSET(rop2, 0); }
static void h_GetROP2(y0_ctx* c) { DCGET(rop2); }
static void h_SetMapMode(y0_ctx* c) { DCSET(mapmode, 0); }
static void h_GetMapMode(y0_ctx* c) { DCGET(mapmode); }
static void h_SetDCBrushColor(y0_ctx* c) { DCSET(dc_brush, CLR_INVALID); }
static void h_GetDCBrushColor(y0_ctx* c) { DCGET(dc_brush); }
static void h_SetDCPenColor(y0_ctx* c) { DCSET(dc_pen, CLR_INVALID); }
static void h_GetDCPenColor(y0_ctx* c) { DCGET(dc_pen); }
static void h_SetGraphicsMode(y0_ctx* c) { RET(c, DC(c->rcx) ? 1 : 0); }
static void h_GetGraphicsMode(y0_ctx* c) { RET(c, DC(c->rcx) ? 1 : 0); }
static void h_SetPolyFillMode(y0_ctx* c) { RET(c, DC(c->rcx) ? 1 : 0); }
static void h_SetBrushOrgEx(y0_ctx* c) { if (c->r9) memset((void*)c->r9, 0, 8); RET(c, DC(c->rcx) ? 1 : 0); }
static void h_GdiFlush(y0_ctx* c) { RET(c, 1); }
static void h_GetNearestColor(y0_ctx* c) { RET(c, (uint32_t)c->rdx & 0xffffff); }
static void org(y0_ctx* c, int view) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    int32_t* p = (int32_t*)c->r9;
    int32_t* fx = view ? &d->s.vx : &d->s.wx;
    int32_t* fy = view ? &d->s.vy : &d->s.wy;
    if (p) { p[0] = *fx; p[1] = *fy; }
    *fx = (int32_t)c->rdx;
    *fy = (int32_t)c->r8;
    RET(c, 1);
}
static void h_SetViewportOrgEx(y0_ctx* c) { org(c, 1); }
static void h_SetWindowOrgEx(y0_ctx* c) { org(c, 0); }
static void h_GetViewportOrgEx(y0_ctx* c) { gobj* d = DC(c->rcx); if (!d || !c->rdx) { RET(c, 0); return; } ((int32_t*)c->rdx)[0] = d->s.vx; ((int32_t*)c->rdx)[1] = d->s.vy; RET(c, 1); }
static void h_GetWindowOrgEx(y0_ctx* c) { gobj* d = DC(c->rcx); if (!d || !c->rdx) { RET(c, 0); return; } ((int32_t*)c->rdx)[0] = d->s.wx; ((int32_t*)c->rdx)[1] = d->s.wy; RET(c, 1); }

static void h_SetPixel(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    gobj* b = sel_bitmap(d);
    int x = (int)c->rdx + (d ? ox(d) : 0), y = (int)c->r8 + (d ? oy(d) : 0);
    if (!b || x < 0 || y < 0 || x >= b->w || y >= b->h) { RET(c, CLR_INVALID); return; }
    put_word(b, x, y, rgb_to_word((uint32_t)c->r9));
    RET(c, word_to_rgb(get_word(b, x, y)) & 0xffffff);
}
static void h_SetPixelV(y0_ctx* c) { h_SetPixel(c); RET(c, c->rax != CLR_INVALID); }
static void h_GetPixel(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    gobj* b = sel_bitmap(d);
    int x = (int)c->rdx + (d ? ox(d) : 0), y = (int)c->r8 + (d ? oy(d) : 0);
    if (!b || x < 0 || y < 0 || x >= b->w || y >= b->h) { RET(c, CLR_INVALID); return; }
    RET(c, word_to_rgb(get_word(b, x, y)) & 0xffffff);
}

static int fill_rect(gobj* d, const int32_t* r, uint32_t hbr) {
    gobj* b = sel_bitmap(d);
    uint32_t word;
    if (hbr >= 1 && hbr <= 31) word = rgb_to_word(sys_color((int)hbr - 1));
    else {
        gobj* br = G(hbr);
        if (!br || br->type != G_BRUSH) return 0;
        if (br->style == 1) return 1;
        word = hbr == stock_h[18] ? rgb_to_word(d->s.dc_brush) : rgb_to_word(br->color);
    }
    if (b) fill_area(b, r[0] + ox(d), r[1] + oy(d), r[2] + ox(d), r[3] + oy(d), word);
    return 1;
}
static void h_FillRect(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    const int32_t* r = (const int32_t*)c->rdx;
    if (!d || !r) { RET(c, 0); return; }
    RET(c, fill_rect(d, r, (uint32_t)c->r8));
}
static void h_FrameRect(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    const int32_t* r = (const int32_t*)c->rdx;
    if (!d || !r) { RET(c, 0); return; }
    if (r[2] <= r[0] || r[3] <= r[1]) { RET(c, 1); return; }
    int32_t s[4][4] = { { r[0], r[1], r[2], r[1] + 1 }, { r[0], r[3] - 1, r[2], r[3] }, { r[0], r[1], r[0] + 1, r[3] }, { r[2] - 1, r[1], r[2], r[3] } };
    for (int i = 0; i < 4; i++) fill_rect(d, s[i], (uint32_t)c->r8);
    RET(c, 1);
}
static uint32_t pen_word(gobj* d) {
    gobj* p = G(d->s.pen);
    if (d->s.pen == stock_h[19]) return rgb_to_word(d->s.dc_pen);
    return p ? rgb_to_word(p->color) : 0;
}
static int pen_null(gobj* d) { gobj* p = G(d->s.pen); return !p || p->style == 5; }
static void h_MoveToEx(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    if (c->r9) { ((int32_t*)c->r9)[0] = d->s.px; ((int32_t*)c->r9)[1] = d->s.py; }
    d->s.px = (int32_t)c->rdx;
    d->s.py = (int32_t)c->r8;
    RET(c, 1);
}
static void h_LineTo(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    int x0 = d->s.px + ox(d), y0 = d->s.py + oy(d), x1 = (int)c->rdx + ox(d), y1 = (int)c->r8 + oy(d);
    gobj* b = sel_bitmap(d);
    if (b && !pen_null(d)) {
        uint32_t w = pen_word(d);
        int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
        while (x0 != x1 || y0 != y1) {
            if (x0 >= 0 && y0 >= 0 && x0 < b->w && y0 < b->h) put_word(b, x0, y0, w);
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }
    d->s.px = (int32_t)c->rdx;
    d->s.py = (int32_t)c->r8;
    RET(c, 1);
}
static void h_Rectangle(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    int32_t r[4] = { (int32_t)c->rdx, (int32_t)c->r8, (int32_t)c->r9, (int32_t)ARG(c, 4) };
    gobj* b = sel_bitmap(d);
    if (b) {
        if (!brush_null(d)) fill_area(b, r[0] + ox(d) + 1, r[1] + oy(d) + 1, r[2] + ox(d) - 1, r[3] + oy(d) - 1, brush_word(d));
        if (!pen_null(d)) {
            uint32_t w = pen_word(d);
            fill_area(b, r[0] + ox(d), r[1] + oy(d), r[2] + ox(d), r[1] + oy(d) + 1, w);
            fill_area(b, r[0] + ox(d), r[3] + oy(d) - 1, r[2] + ox(d), r[3] + oy(d), w);
            fill_area(b, r[0] + ox(d), r[1] + oy(d), r[0] + ox(d) + 1, r[3] + oy(d), w);
            fill_area(b, r[2] + ox(d) - 1, r[1] + oy(d), r[2] + ox(d), r[3] + oy(d), w);
        } else if (!brush_null(d)) fill_area(b, r[0] + ox(d), r[1] + oy(d), r[2] + ox(d), r[3] + oy(d), brush_word(d));
    }
    RET(c, 1);
}
static void h_Ellipse(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    gobj* b = sel_bitmap(d);
    int l = (int)c->rdx + ox(d), t = (int)c->r8 + oy(d), r = (int)c->r9 + ox(d), bt = (int)ARG(c, 4) + oy(d);
    if (b && r > l && bt > t) {
        double cx = (l + r - 1) / 2.0, cy = (t + bt - 1) / 2.0, rx = (r - l) / 2.0, ry = (bt - t) / 2.0;
        uint32_t fw = brush_word(d), pw = pen_word(d);
        for (int y = t; y < bt; y++)
            for (int x = l; x < r; x++) {
                double nx = (x - cx) / rx, ny = (y - cy) / ry, q = nx * nx + ny * ny;
                if (q > 1.0 || x < 0 || y < 0 || x >= b->w || y >= b->h) continue;
                double nx2 = (x - cx) / (rx - 1), ny2 = (y - cy) / (ry - 1);
                int edge = rx <= 1 || ry <= 1 || nx2 * nx2 + ny2 * ny2 > 1.0;
                if (edge && !pen_null(d)) put_word(b, x, y, pw);
                else if (!brush_null(d)) put_word(b, x, y, fw);
            }
    }
    RET(c, 1);
}

static int blit(gobj* dd, int dx, int dy, int dw, int dh, gobj* sd, int sx, int sy, int sw, int sh, uint32_t rop) {
    gobj* db = sel_bitmap(dd);
    if (!db) return 1;
    uint32_t idx = (rop >> 16) & 0xff;
    int uses_src = ((idx >> 2) ^ idx) & 0x33;
    gobj* sb = NULL;
    if (uses_src) {
        if (!sd) return 0;
        sb = sel_bitmap(sd);
        if (!sb) return 1;
        sx += ox(sd);
        sy += oy(sd);
    }
    dx += ox(dd);
    dy += oy(dd);
    uint32_t p = brush_word(dd);
    int same = sb && sb->bpp == db->bpp;
    int flipx = (dw < 0) != (sw < 0), flipy = (dh < 0) != (sh < 0);
    int adw = abs(dw), adh = abs(dh), asw = abs(sw), ash = abs(sh);
    if (dw < 0) dx += dw;
    if (dh < 0) dy += dh;
    if (sw < 0) sx += sw;
    if (sh < 0) sy += sh;
    for (int y = 0; y < adh; y++) {
        int ty = dy + y;
        if (ty < 0 || ty >= db->h) continue;
        int ry = flipy ? adh - 1 - y : y;
        int syy = sy + (int)((int64_t)ry * ash / (adh ? adh : 1));
        for (int x = 0; x < adw; x++) {
            int tx = dx + x;
            if (tx < 0 || tx >= db->w) continue;
            uint32_t s = 0;
            if (sb) {
                int rx = flipx ? adw - 1 - x : x;
                int sxx = sx + (int)((int64_t)rx * asw / (adw ? adw : 1));
                if (sxx < 0 || syy < 0 || sxx >= sb->w || syy >= sb->h) continue;
                s = get_word(sb, sxx, syy);
                if (!same && db->bpp == 32) s &= 0xffffff;
            }
            uint32_t d = get_word(db, tx, ty);
            put_word(db, tx, ty, idx == 0xcc ? s : rop3(idx, p, s, d));
        }
    }
    return 1;
}
static void h_BitBlt(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    int w = (int)c->r9, h = (int)ARG(c, 4);
    RET(c, blit(d, (int)c->rdx, (int)c->r8, w, h, DC(ARG(c, 5)), (int)ARG(c, 6), (int)ARG(c, 7), w, h, (uint32_t)ARG(c, 8)));
}
static void h_StretchBlt(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    RET(c, blit(d, (int)c->rdx, (int)c->r8, (int)c->r9, (int)ARG(c, 4), DC(ARG(c, 5)), (int)ARG(c, 6), (int)ARG(c, 7), (int)ARG(c, 8), (int)ARG(c, 9), (uint32_t)ARG(c, 10)));
}
static void h_PatBlt(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    int w = (int)c->r9, h = (int)ARG(c, 4);
    RET(c, blit(d, (int)c->rdx, (int)c->r8, w, h, NULL, 0, 0, w, h, (uint32_t)ARG(c, 5)));
}
static void h_MaskBlt(y0_ctx* c) { h_BitBlt(c); }
static void h_GdiAlphaBlend(y0_ctx* c) {
    gobj* dd = DC(c->rcx);
    gobj* sd = DC(ARG(c, 5));
    gobj* db = sel_bitmap(dd);
    gobj* sb = sel_bitmap(sd);
    if (!dd || !sd) { RET(c, 0); return; }
    if (!db || !sb) { RET(c, 1); return; }
    int dx = (int)c->rdx + ox(dd), dy = (int)c->r8 + oy(dd), dw = (int)c->r9, dh = (int)ARG(c, 4);
    int sx = (int)ARG(c, 6) + ox(sd), sy = (int)ARG(c, 7) + oy(sd), sw = (int)ARG(c, 8), sh = (int)ARG(c, 9);
    uint32_t bf = (uint32_t)ARG(c, 10);
    uint32_t sca = (bf >> 16) & 0xff;
    int per_pixel = (bf >> 24) & 1;
    if (dw <= 0 || dh <= 0 || sw <= 0 || sh <= 0) { RET(c, 0); return; }
    for (int y = 0; y < dh; y++) {
        int ty = dy + y, syy = sy + (int)((int64_t)y * sh / dh);
        if (ty < 0 || ty >= db->h || syy < 0 || syy >= sb->h) continue;
        for (int x = 0; x < dw; x++) {
            int tx = dx + x, sxx = sx + (int)((int64_t)x * sw / dw);
            if (tx < 0 || tx >= db->w || sxx < 0 || sxx >= sb->w) continue;
            uint32_t s = get_word(sb, sxx, syy), d = get_word(db, tx, ty), o = 0;
            uint32_t sa = per_pixel && sb->bpp == 32 ? (s >> 24) * sca / 255 : sca;
            for (int k = 0; k < 32; k += 8) {
                uint32_t sc = ((s >> k) & 0xff) * sca / 255, dc = (d >> k) & 0xff;
                uint32_t v = per_pixel && sb->bpp == 32 ? sc + dc * (255 - sa) / 255 : (sc * 255 + dc * (255 - sa)) / 255;
                if (!per_pixel) v = (((s >> k) & 0xff) * sa + dc * (255 - sa)) / 255;
                o |= (v > 255 ? 255 : v) << k;
            }
            put_word(db, tx, ty, o);
        }
    }
    RET(c, 1);
}
static void h_TransparentBlt(y0_ctx* c) {
    gobj* dd = DC(c->rcx);
    gobj* sd = DC(ARG(c, 5));
    gobj* db = sel_bitmap(dd);
    gobj* sb = sel_bitmap(sd);
    if (!dd || !sd) { RET(c, 0); return; }
    if (!db || !sb) { RET(c, 1); return; }
    int dx = (int)c->rdx + ox(dd), dy = (int)c->r8 + oy(dd), dw = (int)c->r9, dh = (int)ARG(c, 4);
    int sx = (int)ARG(c, 6) + ox(sd), sy = (int)ARG(c, 7) + oy(sd), sw = (int)ARG(c, 8), sh = (int)ARG(c, 9);
    uint32_t key = rgb_to_word((uint32_t)ARG(c, 10)) & 0xffffff;
    for (int y = 0; y < dh; y++)
        for (int x = 0; x < dw; x++) {
            int tx = dx + x, ty = dy + y, sxx = sx + x * sw / (dw ? dw : 1), syy = sy + y * sh / (dh ? dh : 1);
            if (tx < 0 || ty < 0 || tx >= db->w || ty >= db->h || sxx < 0 || syy < 0 || sxx >= sb->w || syy >= sb->h) continue;
            uint32_t s = get_word(sb, sxx, syy);
            if ((s & 0xffffff) != key) put_word(db, tx, ty, s);
        }
    RET(c, 1);
}

typedef struct { int w, h, bpp, topdown, comp; uint32_t masks[3]; const uint32_t* colors; int ncolors; } dibinfo;
static int parse_bmi(const uint8_t* bmi, dibinfo* di) {
    if (!bmi) return 0;
    uint32_t size = *(const uint32_t*)bmi;
    if (size == 12) {
        di->w = *(const uint16_t*)(bmi + 4);
        di->h = *(const int16_t*)(bmi + 6);
        di->bpp = *(const uint16_t*)(bmi + 10);
        di->comp = 0;
    } else {
        di->w = *(const int32_t*)(bmi + 4);
        di->h = *(const int32_t*)(bmi + 8);
        di->bpp = *(const uint16_t*)(bmi + 14);
        di->comp = (int)*(const uint32_t*)(bmi + 16);
    }
    di->topdown = di->h < 0;
    if (di->h < 0) di->h = -di->h;
    memset(di->masks, 0, sizeof di->masks);
    di->colors = (const uint32_t*)(bmi + size);
    di->ncolors = 0;
    if (di->comp == 3 && size == 40) { memcpy(di->masks, bmi + 40, 12); di->colors = NULL; }
    else if (di->comp == 3 && size >= 52) memcpy(di->masks, bmi + 40, 12);
    if (di->bpp <= 8) {
        uint32_t used = size >= 40 ? *(const uint32_t*)(bmi + 32) : 0;
        di->ncolors = used ? (int)used : 1 << di->bpp;
    }
    return di->w > 0 && (di->bpp == 1 || di->bpp == 4 || di->bpp == 8 || di->bpp == 16 || di->bpp == 24 || di->bpp == 32);
}
static uint32_t mask_get(uint32_t v, uint32_t m) {
    if (!m) return 0;
    int sh = __builtin_ctz(m), bits = __builtin_popcount(m);
    uint32_t x = (v & m) >> sh;
    return bits >= 8 ? x >> (bits - 8) : (x << (8 - bits)) | (x >> (2 * bits - 8 > 0 ? 2 * bits - 8 : 0));
}
static uint32_t dib_word(const dibinfo* di, const uint8_t* bits, int x, int y) {
    int stride = ((di->w * di->bpp + 31) / 32) * 4;
    const uint8_t* r = bits + (size_t)(di->topdown ? y : di->h - 1 - y) * (size_t)stride;
    switch (di->bpp) {
    case 32: { uint32_t v = ((const uint32_t*)r)[x]; if (di->comp == 3 && di->masks[0]) return mask_get(v, di->masks[0]) << 16 | mask_get(v, di->masks[1]) << 8 | mask_get(v, di->masks[2]); return v; }
    case 24: return r[x * 3] | (uint32_t)r[x * 3 + 1] << 8 | (uint32_t)r[x * 3 + 2] << 16;
    case 16: {
        uint16_t v = ((const uint16_t*)r)[x];
        if (di->comp == 3 && di->masks[0]) return mask_get(v, di->masks[0]) << 16 | mask_get(v, di->masks[1]) << 8 | mask_get(v, di->masks[2]);
        uint32_t rr = (v >> 10) & 31, gg = (v >> 5) & 31, bb = v & 31;
        return ((rr << 3 | rr >> 2) << 16) | ((gg << 3 | gg >> 2) << 8) | (bb << 3 | bb >> 2);
    }
    case 8: return di->colors ? di->colors[r[x]] & 0xffffff : 0;
    case 4: return di->colors ? di->colors[(r[x / 2] >> ((x & 1) ? 0 : 4)) & 15] & 0xffffff : 0;
    case 1: return di->colors ? di->colors[(r[x / 8] >> (7 - (x & 7))) & 1] & 0xffffff : 0;
    }
    return 0;
}
static void dib_put(const dibinfo* di, uint8_t* bits, int x, int y, uint32_t w) {
    int stride = ((di->w * di->bpp + 31) / 32) * 4;
    uint8_t* r = bits + (size_t)(di->topdown ? y : di->h - 1 - y) * (size_t)stride;
    switch (di->bpp) {
    case 32: ((uint32_t*)r)[x] = w; break;
    case 24: r[x * 3] = (uint8_t)w; r[x * 3 + 1] = (uint8_t)(w >> 8); r[x * 3 + 2] = (uint8_t)(w >> 16); break;
    case 16: ((uint16_t*)r)[x] = (uint16_t)((((w >> 19) & 31) << 10) | (((w >> 11) & 31) << 5) | ((w >> 3) & 31)); break;
    case 8: r[x] = (uint8_t)((((w >> 16) & 0xff) * 30 + ((w >> 8) & 0xff) * 59 + (w & 0xff) * 11) / 100); break;
    case 1: if (((w >> 16) & 0xff) + ((w >> 8) & 0xff) + (w & 0xff) > 382) r[x / 8] |= (uint8_t)(0x80 >> (x & 7)); else r[x / 8] &= (uint8_t)~(0x80 >> (x & 7)); break;
    }
}
static void h_CreateDIBSection(y0_ctx* c) {
    S();
    dibinfo di;
    const uint8_t* bmi = (const uint8_t*)c->rdx;
    uint64_t* pbits = (uint64_t*)c->r9;
    if (pbits) *pbits = 0;
    if (!parse_bmi(bmi, &di) || !di.h) { SETERR(87); RET(c, 0); return; }
    uint32_t h = mk_bitmap(di.w, di.h, di.bpp, 1, di.topdown);
    gobj* o = G(h);
    if (di.comp == 3) memcpy(o->masks, di.masks, 12);
    else if (di.bpp == 32) { o->masks[0] = 0; }
    if (di.bpp <= 8) {
        o->npal = di.ncolors > 256 ? 256 : di.ncolors;
        for (int i = 0; i < o->npal; i++) o->pal[i] = word_to_rgb(di.colors[i] & 0xffffff);
        o->mono = 0;
    }
    if (pbits) *pbits = (uint64_t)o->bits;
    RET(c, h);
}
static void h_CreateBitmap(y0_ctx* c) {
    S();
    int w = (int)c->rcx, h = (int)c->rdx, bpp = (int)(c->r9 & 0xffff) * (int)(c->r8 & 0xffff);
    if (w <= 0 || h <= 0) { RET(c, stock_h[9]); return; }
    if (bpp != 1 && bpp != 4 && bpp != 8 && bpp != 16 && bpp != 24 && bpp != 32) bpp = 32;
    uint32_t hb = mk_bitmap(w, h, bpp, 0, 1);
    gobj* o = G(hb);
    if (ARG(c, 4)) memcpy(o->bits, (const void*)ARG(c, 4), (size_t)o->stride * (size_t)h);
    RET(c, hb);
}
static void h_CreateBitmapIndirect(y0_ctx* c) {
    const uint8_t* bm = (const uint8_t*)c->rcx;
    if (!bm) { RET(c, 0); return; }
    y0_ctx t = *c;
    t.rcx = (uint64_t)*(const int32_t*)(bm + 4);
    t.rdx = (uint64_t)*(const int32_t*)(bm + 8);
    t.r8 = *(const uint16_t*)(bm + 16);
    t.r9 = *(const uint16_t*)(bm + 18);
    uint64_t stack[8] = { 0 };
    stack[5] = *(const uint64_t*)(bm + 24);
    t.rsp = (uint64_t)stack;
    h_CreateBitmap(&t);
    RET(c, t.rax);
}
static void h_CreateCompatibleBitmap(y0_ctx* c) {
    S();
    gobj* d = DC(c->rcx);
    int w = (int)c->rdx, h = (int)c->r8;
    if (!d) { RET(c, 0); return; }
    if (w <= 0 || h <= 0) { RET(c, stock_h[9]); return; }
    gobj* sel = sel_bitmap(d);
    int bpp = d->type == G_MEMDC && sel ? (sel->bpp == 1 ? 1 : 32) : 32;
    RET(c, mk_bitmap(w, h, bpp, 0, 1));
}
static void h_CreateDiscardableBitmap(y0_ctx* c) { h_CreateCompatibleBitmap(c); }
static void h_CreateDIBitmap(y0_ctx* c) {
    S();
    const uint8_t* hdr = (const uint8_t*)c->rdx;
    dibinfo hi;
    if (!hdr || !parse_bmi(hdr, &hi)) { RET(c, 0); return; }
    uint32_t hb = mk_bitmap(hi.w, hi.h, 32, 0, 1);
    gobj* o = G(hb);
    dibinfo di;
    if (((uint32_t)c->r8 & 4) && c->r9 && parse_bmi((const uint8_t*)ARG(c, 4), &di))
        for (int y = 0; y < di.h && y < o->h; y++) for (int x = 0; x < di.w && x < o->w; x++) put_word(o, x, y, dib_word(&di, (const uint8_t*)c->r9, x, y));
    RET(c, hb);
}
static void h_GetBitmapBits(y0_ctx* c) {
    gobj* o = G(c->rcx);
    if (!o || o->type != G_BITMAP) { RET(c, 0); return; }
    size_t n = (size_t)o->stride * (size_t)o->h, want = (size_t)(int32_t)c->rdx;
    if (want > n) want = n;
    if (c->r8) memcpy((void*)c->r8, o->bits, want);
    RET(c, want);
}
static void h_SetBitmapBits(y0_ctx* c) {
    gobj* o = G(c->rcx);
    if (!o || o->type != G_BITMAP) { RET(c, 0); return; }
    size_t n = (size_t)o->stride * (size_t)o->h, want = (size_t)(uint32_t)c->rdx;
    if (want > n) want = n;
    if (c->r8) memcpy(o->bits, (const void*)c->r8, want);
    RET(c, want);
}
static void h_GetBitmapDimensionEx(y0_ctx* c) { if (c->rdx) memset((void*)c->rdx, 0, 8); RET(c, G(c->rcx) ? 1 : 0); }
static void h_SetBitmapDimensionEx(y0_ctx* c) { if (ARG(c, 3)) memset((void*)ARG(c, 3), 0, 8); RET(c, G(c->rcx) ? 1 : 0); }

static void h_GetDIBits(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    gobj* b = G(c->rdx);
    uint32_t start = (uint32_t)c->r8, lines = (uint32_t)c->r9;
    uint8_t* bits = (uint8_t*)ARG(c, 4);
    uint8_t* bmi = (uint8_t*)ARG(c, 5);
    if (!d || !b || b->type != G_BITMAP || !bmi) { RET(c, 0); return; }
    if (!bits) {
        uint32_t size = *(uint32_t*)bmi;
        if (size < 40 && size != 12) { RET(c, 0); return; }
        int bpp = *(uint16_t*)(bmi + 14);
        if (!bpp) {
            *(int32_t*)(bmi + 4) = b->w;
            *(int32_t*)(bmi + 8) = b->h;
            *(uint16_t*)(bmi + 12) = 1;
            *(uint16_t*)(bmi + 14) = (uint16_t)b->bpp;
            *(uint32_t*)(bmi + 16) = b->bpp == 32 || b->bpp == 16 ? 3 : 0;
            *(uint32_t*)(bmi + 20) = (uint32_t)(((b->w * b->bpp + 31) / 32) * 4 * b->h);
            if (b->bpp == 32) { uint32_t m[3] = { 0xff0000, 0xff00, 0xff }; memcpy(bmi + 40, m, 12); }
            if (b->bpp == 16) { uint32_t m[3] = { 0x7c00, 0x3e0, 0x1f }; memcpy(bmi + 40, m, 12); }
            RET(c, 1);
            return;
        }
        RET(c, b->h);
        return;
    }
    dibinfo di;
    if (!parse_bmi(bmi, &di)) { RET(c, 0); return; }
    if (di.bpp <= 8 && b->npal) {
        uint32_t* col = (uint32_t*)(bmi + *(uint32_t*)bmi);
        for (int i = 0; i < (1 << di.bpp) && i < 256; i++) col[i] = i < b->npal ? rgb_to_word(b->pal[i]) : 0;
        di.colors = col;
    }
    uint32_t n = 0;
    dibinfo buf = di;
    buf.h = (int)lines;
    for (uint32_t sc = start; sc < start + lines && sc < (uint32_t)b->h; sc++, n++) {
        int ly = di.topdown ? (int)sc : b->h - 1 - (int)sc;
        int yb = di.topdown ? (int)(sc - start) : (int)lines - 1 - (int)(sc - start);
        for (int x = 0; x < di.w && x < b->w; x++) dib_put(&buf, bits, x, yb, get_word(b, x, ly) & (di.bpp == 32 ? 0xffffffffu : 0xffffff));
    }
    RET(c, n);
}
static int set_dib(gobj* b, int dx0, int dy0, int w, int h, int sx0, int sy0, uint32_t start, uint32_t lines, const uint8_t* bits, const uint8_t* bmi) {
    dibinfo di;
    if (!b || !bits || !parse_bmi(bmi, &di)) return 0;
    int n = 0;
    for (uint32_t s = start; s < start + lines && s < (uint32_t)di.h; s++) {
        n++;
        int src_top = di.topdown ? (int)s : di.h - 1 - (int)s;
        int sy_from_origin = di.topdown ? src_top : di.h - 1 - src_top;
        int rel = sy_from_origin - sy0;
        if (rel < 0 || rel >= h) continue;
        int ty = di.topdown ? dy0 + rel : dy0 + (h - 1 - rel);
        if (ty < 0 || ty >= b->h) continue;
        for (int x = 0; x < w; x++) {
            int tx = dx0 + x, sx = sx0 + x;
            if (tx < 0 || tx >= b->w || sx < 0 || sx >= di.w) continue;
            put_word(b, tx, ty, dib_word(&di, bits, sx, src_top));
        }
    }
    return n;
}
static void h_SetDIBits(y0_ctx* c) {
    gobj* b = G(c->rdx);
    if (!b || b->type != G_BITMAP) { RET(c, 0); return; }
    const uint8_t* bmi = (const uint8_t*)ARG(c, 5);
    dibinfo di;
    if (!parse_bmi(bmi, &di)) { RET(c, 0); return; }
    uint32_t start = (uint32_t)c->r8, lines = (uint32_t)c->r9, n = 0;
    dibinfo buf = di;
    buf.h = (int)lines;
    for (uint32_t sc = start; sc < start + lines && sc < (uint32_t)di.h; sc++, n++) {
        int ly = di.topdown ? (int)sc : di.h - 1 - (int)sc;
        int yb = di.topdown ? (int)(sc - start) : (int)lines - 1 - (int)(sc - start);
        if (ly >= b->h) continue;
        for (int x = 0; x < di.w && x < b->w; x++) put_word(b, x, ly, dib_word(&buf, (const uint8_t*)ARG(c, 4), x, yb));
    }
    RET(c, n);
}
static void h_SetDIBitsToDevice(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    gobj* b = sel_bitmap(d);
    int w = (int)c->r9, h = (int)ARG(c, 4);
    if (!b) { RET(c, (uint32_t)ARG(c, 8)); return; }
    RET(c, set_dib(b, (int)c->rdx + ox(d), (int)c->r8 + oy(d), w, h, (int)ARG(c, 5), (int)ARG(c, 6), (uint32_t)ARG(c, 7), (uint32_t)ARG(c, 8), (const uint8_t*)ARG(c, 9), (const uint8_t*)ARG(c, 10)));
}
static void h_StretchDIBits(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    gobj* b = sel_bitmap(d);
    dibinfo di;
    const uint8_t* bits = (const uint8_t*)ARG(c, 9);
    const uint8_t* bmi = (const uint8_t*)ARG(c, 10);
    if (!parse_bmi(bmi, &di)) { RET(c, 0); return; }
    int dx = (int)c->rdx + ox(d), dy = (int)c->r8 + oy(d), dw = (int)c->r9, dh = (int)ARG(c, 4);
    int sx = (int)ARG(c, 5), sy = (int)ARG(c, 6), sw = (int)ARG(c, 7), sh = (int)ARG(c, 8);
    uint32_t idx = ((uint32_t)ARG(c, 12) >> 16) & 0xff;
    if (!b || !bits) { RET(c, di.h); return; }
    int flipx = (dw < 0) != (sw < 0), flipy = (dh < 0) != (sh < 0);
    int adw = abs(dw), adh = abs(dh), asw = abs(sw), ash = abs(sh);
    if (dw < 0) dx += dw;
    if (dh < 0) dy += dh;
    for (int y = 0; y < adh; y++) {
        int ty = dy + y;
        if (ty < 0 || ty >= b->h) continue;
        int ry = flipy ? adh - 1 - y : y;
        int step = (int)((int64_t)ry * ash / (adh ? adh : 1));
        int srow = di.topdown ? sy + step : di.h - ash - sy + step;
        if (srow < 0 || srow >= di.h) continue;
        for (int x = 0; x < adw; x++) {
            int tx = dx + x;
            if (tx < 0 || tx >= b->w) continue;
            int rx = flipx ? adw - 1 - x : x;
            int sxx = sx + (int)((int64_t)rx * asw / (adw ? adw : 1));
            if (sxx < 0 || sxx >= di.w) continue;
            uint32_t s = dib_word(&di, bits, sxx, srow);
            put_word(b, tx, ty, idx == 0xcc ? s : rop3(idx, brush_word(d), s, get_word(b, tx, ty)));
        }
    }
    RET(c, di.h);
}

static CFDataRef table(CTFontRef f, uint32_t tag) { return CTFontCopyTable(f, tag, kCTFontTableOptionNoOptions); }
static int be16(const uint8_t* p) { return (int16_t)(p[0] << 8 | p[1]); }
static unsigned ube16(const uint8_t* p) { return (unsigned)(p[0] << 8 | p[1]); }
static uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

typedef struct { int upem, win_asc, win_desc, hhea_asc, hhea_desc, hhea_gap, xavg, xmin, xmax, weight, panose_fixed, family_class, fixed; CFDataRef vdmx, hdmx; } fmetrics;
static void read_metrics(CTFontRef f, fmetrics* m) {
    memset(m, 0, sizeof *m);
    m->upem = (int)CTFontGetUnitsPerEm(f);
    CFDataRef os2 = table(f, 'OS/2'), hhea = table(f, 'hhea'), head = table(f, 'head'), post = table(f, 'post');
    if (os2 && CFDataGetLength(os2) >= 78) {
        const uint8_t* p = CFDataGetBytePtr(os2);
        m->xavg = be16(p + 2);
        m->weight = ube16(p + 4);
        m->family_class = p[30];
        m->win_asc = (int)ube16(p + 74);
        m->win_desc = (int)ube16(p + 76);
    }
    if (hhea && CFDataGetLength(hhea) >= 10) {
        const uint8_t* p = CFDataGetBytePtr(hhea);
        m->hhea_asc = be16(p + 4);
        m->hhea_desc = be16(p + 6);
        m->hhea_gap = be16(p + 8);
    }
    if (head && CFDataGetLength(head) >= 44) {
        const uint8_t* p = CFDataGetBytePtr(head);
        m->xmin = be16(p + 36);
        m->xmax = be16(p + 40);
    }
    if (post && CFDataGetLength(post) >= 16) m->fixed = be32(CFDataGetBytePtr(post) + 12) != 0;
    if (!m->win_asc) { m->win_asc = (int)lround(CTFontGetAscent(f) * m->upem / CTFontGetSize(f)); m->win_desc = (int)lround(CTFontGetDescent(f) * m->upem / CTFontGetSize(f)); }
    m->vdmx = table(f, 'VDMX');
    m->hdmx = table(f, 'hdmx');
    if (os2) CFRelease(os2);
    if (hhea) CFRelease(hhea);
    if (head) CFRelease(head);
    if (post) CFRelease(post);
}
static int vdmx_lookup(CFDataRef v, int ppem, int* asc, int* desc) {
    if (!v || CFDataGetLength(v) < 6) return 0;
    const uint8_t* p = CFDataGetBytePtr(v);
    size_t len = (size_t)CFDataGetLength(v);
    unsigned nrec = ube16(p + 2), nratio = ube16(p + 4);
    if (6 + nratio * 4 + nratio * 2 > len) return 0;
    for (unsigned i = 0; i < nratio; i++) {
        const uint8_t* r = p + 6 + i * 4;
        int match = r[0] == 0 || (r[1] * r[3] >= r[2] * r[3] && r[1] <= r[3] ? 1 : 0) || (r[1] == 1 && r[2] == 1 && r[3] == 1);
        if (!(r[0] == 0 || (r[2] <= 1 && 1 <= r[3]))) match = 0;
        if (!match) continue;
        unsigned off = ube16(p + 6 + nratio * 4 + i * 2);
        if (off + 4 > len || ube16(p + 6 + nratio * 4 + i * 2) == 0) continue;
        const uint8_t* g = p + off;
        unsigned recs = ube16(g);
        int start = g[2], end = g[3];
        if (ppem < start || ppem > end) return 0;
        for (unsigned k = 0; k < recs; k++) {
            const uint8_t* e = g + 4 + k * 6;
            if ((size_t)(e - p) + 6 > len) break;
            if ((int)ube16(e) == ppem) { *asc = be16(e + 2); *desc = -be16(e + 4); return 1; }
        }
        return 0;
    }
    (void)nrec;
    return 0;
}
static void asc_desc(const fmetrics* m, int ppem, int* a, int* d) {
    if (vdmx_lookup(m->vdmx, ppem, a, d)) return;
    *a = (int)floor((double)m->win_asc * ppem / m->upem + 0.5);
    *d = (int)floor((double)m->win_desc * ppem / m->upem + 0.5);
}

static const char* map_face(const char* f) {
    static const struct { const char* from; const char* to; } map[] = {
        { "MS Shell Dlg", "Microsoft Sans Serif" }, { "MS Shell Dlg 2", "Tahoma" }, { "MS Sans Serif", "Microsoft Sans Serif" },
        { "System", "Arial" }, { "Fixedsys", "Courier New" }, { "Terminal", "Courier New" }, { "Courier", "Courier New" },
        { "Segoe UI", "Helvetica Neue" }, { "Calibri", "Helvetica Neue" }, { "Consolas", "Menlo" }, { "MS Gothic", "Hiragino Sans" },
        { "MS UI Gothic", "Hiragino Sans" }, { "Meiryo", "Hiragino Sans" }, { "SimSun", "Songti SC" }, { "Malgun Gothic", "Apple SD Gothic Neo" },
    };
    if (!f[0]) return "Arial";
    for (size_t i = 0; i < sizeof map / sizeof map[0]; i++) if (!strcasecmp(f, map[i].from)) return map[i].to;
    return f;
}
static CTFontRef make_ct(const char* face, int bold, int italic, double size) {
    CFStringRef name = CFStringCreateWithCString(NULL, face, kCFStringEncodingUTF8);
    CFMutableDictionaryRef attrs = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(attrs, kCTFontFamilyNameAttribute, name);
    uint32_t traits = (bold ? kCTFontBoldTrait : 0) | (italic ? kCTFontItalicTrait : 0);
    CFNumberRef tn = CFNumberCreate(NULL, kCFNumberSInt32Type, &traits);
    const void* tk[1] = { kCTFontSymbolicTrait };
    const void* tv[1] = { tn };
    CFDictionaryRef td = CFDictionaryCreate(NULL, tk, tv, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    if (traits) CFDictionarySetValue(attrs, kCTFontTraitsAttribute, td);
    CTFontDescriptorRef desc = CTFontDescriptorCreateWithAttributes(attrs);
    CTFontRef f = CTFontCreateWithFontDescriptor(desc, size, NULL);
    CFStringRef fam = f ? CTFontCopyFamilyName(f) : NULL;
    int ok = fam && CFStringCompare(fam, name, kCFCompareCaseInsensitive) == kCFCompareEqualTo;
    if (fam) CFRelease(fam);
    CFRelease(desc); CFRelease(td); CFRelease(tn); CFRelease(attrs); CFRelease(name);
    if (!ok && f) { CFRelease(f); f = NULL; }
    if (f && traits) {
        CTFontSymbolicTraits got = CTFontGetSymbolicTraits(f);
        if ((traits & kCTFontBoldTrait) && !(got & kCTFontBoldTrait)) {
            CTFontRef b2 = CTFontCreateCopyWithSymbolicTraits(f, size, NULL, kCTFontBoldTrait, kCTFontBoldTrait);
            if (b2) { CFRelease(f); f = b2; }
        }
    }
    return f;
}
static font_real* realize(gobj* fo) {
    if (fo->fr) return fo->fr;
    char face[64];
    int i = 0;
    for (; i < 31 && fo->lf[14 + i]; i++) face[i] = (char)fo->lf[14 + i];
    face[i] = 0;
    int32_t height = *(int32_t*)fo->lf;
    int32_t weight = *(int32_t*)(fo->lf + 8);
    int italic = ((uint8_t*)fo->lf)[20] != 0;
    int bold = weight >= 600;
    const char* mapped = map_face(face);
    CTFontRef base = make_ct(mapped, bold, italic, 64);
    if (!base) base = make_ct("Arial", bold, italic, 64);
    if (!base) base = CTFontCreateWithName(CFSTR("Helvetica"), 64, NULL);
    fmetrics m;
    read_metrics(base, &m);
    int ppem;
    if (height < 0) ppem = -height;
    else {
        int cell = height ? height : 16;
        ppem = 1;
        for (int p = 1; p <= cell * 2; p++) {
            int a, d;
            asc_desc(&m, p, &a, &d);
            if (a + d <= cell) ppem = p; else break;
        }
    }
    font_real* fr = calloc(1, sizeof *fr);
    fr->ct = CTFontCreateCopyWithAttributes(base, ppem, NULL, NULL);
    fr->ppem = ppem;
    asc_desc(&m, ppem, &fr->ascent, &fr->descent);
    int gap = m.hhea_gap - ((m.win_asc + m.win_desc) - (m.hhea_asc - m.hhea_desc));
    fr->ext_lead = gap > 0 ? (int)floor((double)gap * ppem / m.upem + 0.5) : 0;
    fr->ave = (int)floor((double)m.xavg * ppem / m.upem + 0.5);
    fr->maxw = (int)floor((double)(m.xmax - m.xmin) * ppem / m.upem + 0.5);
    fr->weight = weight ? weight : 400;
    fr->upem = m.upem;
    fr->fixed = m.fixed;
    fr->family = m.fixed ? 0x30 : (m.family_class == 1 || m.family_class == 2 || m.family_class == 3 || m.family_class == 4 || m.family_class == 5 || m.family_class == 7) ? 0x10 : 0x20;
    if (m.hdmx && CFDataGetLength(m.hdmx) >= 8) {
        const uint8_t* p = CFDataGetBytePtr(m.hdmx);
        unsigned nrec = ube16(p + 2);
        uint32_t size = be32(p + 4);
        for (unsigned r = 0; r < nrec; r++) {
            const uint8_t* rec = p + 8 + (size_t)r * size;
            if ((CFIndex)(rec - p + size) > CFDataGetLength(m.hdmx)) break;
            if (rec[0] <= ppem && rec[0] > fr->hdmx_ppem) { fr->hdmx = rec + 2; fr->hdmx_size = (int)size - 2; fr->hdmx_ppem = rec[0]; }
        }
        if (fr->hdmx) fr->hdmx_data = (CFDataRef)CFRetain(m.hdmx);
    }
    if (m.vdmx) CFRelease(m.vdmx);
    if (m.hdmx) CFRelease(m.hdmx);
    CFRelease(base);
    fo->fr = fr;
    return fr;
}
static font_real* dc_font(gobj* d) { S(); gobj* f = G(d->s.font); if (!f) f = G(stock_h[13]); return realize(f); }
static int advance(font_real* fr, uint16_t ch) {
    CGGlyph g = 0;
    UniChar u = ch;
    CTFontGetGlyphsForCharacters(fr->ct, &u, &g, 1);
    if (fr->hdmx && g < fr->hdmx_size) return fr->hdmx_ppem == fr->ppem ? fr->hdmx[g] : (int)floor((double)fr->hdmx[g] * fr->ppem / fr->hdmx_ppem + 0.5);
    CGSize adv;
    CTFontGetAdvancesForGlyphs(fr->ct, kCTFontOrientationHorizontal, &g, &adv, 1);
    return (int)floor(adv.width + 0.5);
}
static int text_width(font_real* fr, const uint16_t* s, int n) {
    int w = 0;
    for (int i = 0; i < n; i++) w += advance(fr, s[i]);
    return w;
}

static void h_CreateFontIndirectW(y0_ctx* c) { S(); if (!c->rcx) { RET(c, 0); return; } RET(c, mk_font((const uint16_t*)c->rcx)); }
static void h_CreateFontIndirectA(y0_ctx* c) {
    S();
    const uint8_t* a = (const uint8_t*)c->rcx;
    if (!a) { RET(c, 0); return; }
    uint16_t lf[46] = { 0 };
    memcpy(lf, a, 28);
    for (int i = 0; i < 32; i++) lf[14 + i] = a[28 + i];
    RET(c, mk_font(lf));
}
static void h_CreateFontIndirectExW(y0_ctx* c) { h_CreateFontIndirectW(c); }
static void create_font(y0_ctx* c, int wide) {
    uint16_t lf[46] = { 0 };
    int32_t* li = (int32_t*)lf;
    li[0] = (int32_t)c->rcx; li[1] = (int32_t)c->rdx; li[2] = (int32_t)c->r8; li[3] = (int32_t)c->r9; li[4] = (int32_t)ARG(c, 4);
    uint8_t* b = (uint8_t*)lf + 20;
    for (int i = 0; i < 8; i++) b[i] = (uint8_t)ARG(c, 5 + i);
    const void* face = (const void*)ARG(c, 13);
    for (int i = 0; face && i < 31; i++) {
        uint16_t ch = wide ? ((const uint16_t*)face)[i] : ((const uint8_t*)face)[i];
        if (!ch) break;
        lf[14 + i] = ch;
    }
    S();
    RET(c, mk_font(lf));
}
static void h_CreateFontW(y0_ctx* c) { create_font(c, 1); }
static void h_CreateFontA(y0_ctx* c) { create_font(c, 0); }
static void metrics_out(gobj* d, uint8_t* tm, int wide) {
    font_real* fr = dc_font(d);
    gobj* fo = G(d->s.font);
    memset(tm, 0, wide ? 60 : 56);
    int32_t* l = (int32_t*)tm;
    l[0] = fr->ascent + fr->descent;
    l[1] = fr->ascent;
    l[2] = fr->descent;
    l[3] = l[0] - fr->ppem;
    l[4] = fr->ext_lead;
    l[5] = fr->ave;
    l[6] = fr->maxw;
    l[7] = fr->weight;
    l[8] = 0;
    l[9] = 96;
    l[10] = 96;
    uint8_t* tail;
    if (wide) {
        uint16_t* w = (uint16_t*)(tm + 44);
        w[0] = 0x20; w[1] = 0xfffc; w[2] = 0x1f; w[3] = 0x20;
        tail = tm + 52;
    } else {
        tm[44] = 0x20; tm[45] = 0xff; tm[46] = 0x1f; tm[47] = 0x20;
        tail = tm + 48;
    }
    tail[0] = fo ? ((uint8_t*)fo->lf)[20] : 0;
    tail[1] = fo ? ((uint8_t*)fo->lf)[21] : 0;
    tail[2] = fo ? ((uint8_t*)fo->lf)[22] : 0;
    tail[3] = (uint8_t)((fr->fixed ? 0 : 1) | 2 | 4 | fr->family);
    tail[4] = 0;
}
static void h_GetTextMetricsW(y0_ctx* c) { gobj* d = DC(c->rcx); if (!d || !c->rdx) { RET(c, 0); return; } metrics_out(d, (uint8_t*)c->rdx, 1); RET(c, 1); }
static void h_GetTextMetricsA(y0_ctx* c) { gobj* d = DC(c->rcx); if (!d || !c->rdx) { RET(c, 0); return; } metrics_out(d, (uint8_t*)c->rdx, 0); RET(c, 1); }
static int to_wide(const void* s, int n, int wide, uint16_t* out, int cap) {
    if (n < 0) { n = 0; if (wide) while (((const uint16_t*)s)[n]) n++; else while (((const uint8_t*)s)[n]) n++; }
    if (n > cap) n = cap;
    for (int i = 0; i < n; i++) out[i] = wide ? ((const uint16_t*)s)[i] : ((const uint8_t*)s)[i];
    return n;
}
static void extent(y0_ctx* c, int wide) {
    gobj* d = DC(c->rcx);
    int32_t* sz = (int32_t*)c->r9;
    if (!d || !sz) { RET(c, 0); return; }
    uint16_t buf[4096];
    int n = to_wide((const void*)c->rdx, (int)c->r8, wide, buf, 4096);
    font_real* fr = dc_font(d);
    sz[0] = text_width(fr, buf, n);
    sz[1] = fr->ascent + fr->descent;
    RET(c, 1);
}
static void h_GetTextExtentPoint32W(y0_ctx* c) { extent(c, 1); }
static void h_GetTextExtentPoint32A(y0_ctx* c) { extent(c, 0); }
static void h_GetTextExtentPointW(y0_ctx* c) { extent(c, 1); }
static void h_GetTextExtentPointA(y0_ctx* c) { extent(c, 0); }
static void h_GetTextExtentExPointW(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    const uint16_t* s = (const uint16_t*)c->rdx;
    int n = (int)c->r8, maxw = (int)c->r9;
    int32_t* fit = (int32_t*)ARG(c, 4);
    int32_t* dx = (int32_t*)ARG(c, 5);
    int32_t* sz = (int32_t*)ARG(c, 6);
    font_real* fr = dc_font(d);
    int w = 0, f = 0;
    for (int i = 0; i < n; i++) {
        w += advance(fr, s[i]);
        if (dx) dx[i] = w;
        if (w <= maxw) f = i + 1;
    }
    if (fit) *fit = f;
    if (sz) { sz[0] = w; sz[1] = fr->ascent + fr->descent; }
    RET(c, 1);
}
static void h_GetTextFaceW(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    gobj* fo = G(d->s.font);
    int n = 0;
    while (fo && n < 31 && fo->lf[14 + n]) n++;
    uint16_t* out = (uint16_t*)c->r8;
    int cap = (int)c->rdx;
    if (!out) { RET(c, n + 1); return; }
    int k = n < cap - 1 ? n : cap - 1;
    for (int i = 0; i < k; i++) out[i] = fo->lf[14 + i];
    if (cap > 0) out[k] = 0;
    RET(c, k + 1);
}
static void h_GetTextFaceA(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    gobj* fo = G(d->s.font);
    int n = 0;
    while (fo && n < 31 && fo->lf[14 + n]) n++;
    uint8_t* out = (uint8_t*)c->r8;
    int cap = (int)c->rdx;
    if (!out) { RET(c, n + 1); return; }
    int k = n < cap - 1 ? n : cap - 1;
    for (int i = 0; i < k; i++) out[i] = (uint8_t)fo->lf[14 + i];
    if (cap > 0) out[k] = 0;
    RET(c, k + 1);
}
static void h_GetCharABCWidthsW(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    int32_t* out = (int32_t*)c->r9;
    if (!d || !out) { RET(c, 0); return; }
    font_real* fr = dc_font(d);
    for (uint32_t ch = (uint32_t)c->rdx, i = 0; ch <= (uint32_t)c->r8; ch++, i++) {
        int a = advance(fr, (uint16_t)ch);
        CGGlyph g = 0;
        UniChar u = (UniChar)ch;
        CTFontGetGlyphsForCharacters(fr->ct, &u, &g, 1);
        CGRect bb = CTFontGetBoundingRectsForGlyphs(fr->ct, kCTFontOrientationHorizontal, &g, NULL, 1);
        int left = (int)floor(bb.origin.x), black = (int)ceil(bb.origin.x + bb.size.width) - left;
        if (black <= 0) { left = 0; black = 1; }
        out[i * 3] = left;
        out[i * 3 + 1] = black;
        out[i * 3 + 2] = a - left - black;
    }
    RET(c, 1);
}
static void char_widths(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    int32_t* out = (int32_t*)c->r9;
    if (!d || !out) { RET(c, 0); return; }
    font_real* fr = dc_font(d);
    for (uint32_t ch = (uint32_t)c->rdx, i = 0; ch <= (uint32_t)c->r8; ch++, i++) out[i] = advance(fr, (uint16_t)ch);
    RET(c, 1);
}
static void h_GetCharWidth32W(y0_ctx* c) { char_widths(c); }
static void h_GetCharWidthW(y0_ctx* c) { char_widths(c); }
static void h_GetCharWidth32A(y0_ctx* c) { char_widths(c); }
static void h_GetGlyphIndicesW(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0xffffffffu); return; }
    font_real* fr = dc_font(d);
    const uint16_t* s = (const uint16_t*)c->rdx;
    int n = (int)c->r8;
    uint16_t* out = (uint16_t*)c->r9;
    for (int i = 0; i < n; i++) {
        CGGlyph g = 0;
        UniChar u = s[i];
        if (!CTFontGetGlyphsForCharacters(fr->ct, &u, &g, 1)) g = (uint32_t)ARG(c, 4) & 1 ? 0xffff : 0;
        out[i] = g;
    }
    RET(c, n);
}

static void draw_text(gobj* d, int x, int y, const uint16_t* s, int n, const int32_t* dx, const int32_t* opaque_rect, const int32_t* clip) {
    gobj* b = sel_bitmap(d);
    font_real* fr = dc_font(d);
    int width = 0;
    for (int i = 0; i < n; i++) width += dx ? dx[i] : advance(fr, s[i]);
    int height = fr->ascent + fr->descent;
    int align = d->s.align;
    if ((align & 6) == 2) x -= width;
    else if ((align & 6) == 6) x -= width / 2;
    int top = (align & 24) == 8 ? y - height : (align & 24) == 24 ? y - fr->ascent : y;
    x += ox(d);
    top += oy(d);
    if (!b) return;
    uint32_t bkw = rgb_to_word(d->s.bk);
    if (opaque_rect) fill_area(b, opaque_rect[0] + ox(d), opaque_rect[1] + oy(d), opaque_rect[2] + ox(d), opaque_rect[3] + oy(d), bkw);
    if (d->s.bkmode == 2) fill_area(b, x, top, x + width, top + height, bkw);
    if (!n || width <= 0) return;
    int mw = width + fr->ppem, mh = height + 2;
    uint8_t* mask = calloc((size_t)mw * (size_t)mh, 1);
    CGColorSpaceRef gray = CGColorSpaceCreateDeviceGray();
    CGContextRef ctx = CGBitmapContextCreate(mask, (size_t)mw, (size_t)mh, 8, (size_t)mw, gray, kCGImageAlphaNone);
    CGContextSetGrayFillColor(ctx, 1.0, 1.0);
    CGContextSetShouldAntialias(ctx, true);
    CGGlyph glyphs[1024];
    CGPoint pos[1024];
    int pen = 0, m = n < 1024 ? n : 1024;
    for (int i = 0; i < m; i++) {
        UniChar u = s[i];
        glyphs[i] = 0;
        CTFontGetGlyphsForCharacters(fr->ct, &u, &glyphs[i], 1);
        pos[i] = CGPointMake(pen, mh - 1 - fr->ascent);
        pen += dx ? dx[i] : advance(fr, s[i]);
    }
    CTFontDrawGlyphs(fr->ct, glyphs, pos, (size_t)m, ctx);
    CGContextRelease(ctx);
    CGColorSpaceRelease(gray);
    uint32_t tw = rgb_to_word(d->s.text);
    int cx0 = clip ? clip[0] + ox(d) : INT_MIN, cy0 = clip ? clip[1] + oy(d) : INT_MIN;
    int cx1 = clip ? clip[2] + ox(d) : INT_MAX, cy1 = clip ? clip[3] + oy(d) : INT_MAX;
    for (int yy = 0; yy < mh; yy++) {
        int ty = top + yy - 1;
        if (ty < 0 || ty >= b->h || ty < cy0 || ty >= cy1) continue;
        for (int xx = 0; xx < mw; xx++) {
            int tx = x + xx;
            uint8_t a = mask[(size_t)yy * (size_t)mw + (size_t)xx];
            if (!a || tx < 0 || tx >= b->w || tx < cx0 || tx >= cx1) continue;
            uint32_t dw = get_word(b, tx, ty), o = 0;
            for (int k = 0; k < 24; k += 8) o |= (((tw >> k) & 0xff) * a + ((dw >> k) & 0xff) * (255u - a)) / 255u << k;
            put_word(b, tx, ty, o);
        }
    }
    free(mask);
}
static void textout(y0_ctx* c, int wide) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    uint16_t buf[4096];
    int n = to_wide((const void*)c->r9, (int)ARG(c, 4), wide, buf, 4096);
    draw_text(d, (int)c->rdx, (int)c->r8, buf, n, NULL, NULL, NULL);
    RET(c, 1);
}
static void h_TextOutW(y0_ctx* c) { textout(c, 1); }
static void h_TextOutA(y0_ctx* c) { textout(c, 0); }
static void ext_textout(y0_ctx* c, int wide) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    uint32_t opts = (uint32_t)c->r9;
    const int32_t* rect = (const int32_t*)ARG(c, 4);
    uint16_t buf[4096];
    int n = ARG(c, 5) ? to_wide((const void*)ARG(c, 5), (int)(uint32_t)ARG(c, 6), wide, buf, 4096) : 0;
    const int32_t* dx = (const int32_t*)ARG(c, 7);
    int saved = d->s.bkmode;
    if (opts & 2) d->s.bkmode = 1;
    draw_text(d, (int)c->rdx, (int)c->r8, buf, n, dx, (opts & 2) ? rect : NULL, (opts & 4) ? rect : NULL);
    d->s.bkmode = saved;
    RET(c, 1);
}
static void h_ExtTextOutW(y0_ctx* c) { ext_textout(c, 1); }
static void h_ExtTextOutA(y0_ctx* c) { ext_textout(c, 0); }
static void drawtext(y0_ctx* c, int wide) {
    gobj* d = DC(c->rcx);
    int32_t* r = (int32_t*)c->r9;
    uint32_t fmt = (uint32_t)ARG(c, 4);
    if (!d || !r) { RET(c, 0); return; }
    uint16_t buf[4096];
    int n = to_wide((const void*)c->rdx, (int)c->r8, wide, buf, 4096);
    font_real* fr = dc_font(d);
    int lh = fr->ascent + fr->descent;
    int starts[512], lens[512], widths[512], lines = 0, maxw = 0;
    int boxw = r[2] - r[0];
    for (int i = 0; i < n && lines < 512;) {
        int j = i, w = 0, last_space = -1, wlast = 0;
        while (j < n && buf[j] != '\n' && !(buf[j] == '\r' && !(fmt & 0x20))) {
            int a = advance(fr, buf[j]);
            if ((fmt & 0x10) && !(fmt & 0x20) && w + a > boxw && j > i) {
                if (last_space > i) { j = last_space; w = wlast; }
                break;
            }
            if (buf[j] == ' ') { last_space = j; wlast = w; }
            w += a;
            j++;
            if (fmt & 0x20) continue;
        }
        if (fmt & 0x20) { j = n; w = text_width(fr, buf + i, n - i); }
        starts[lines] = i;
        lens[lines] = j - i;
        widths[lines] = w;
        if (w > maxw) maxw = w;
        lines++;
        i = j;
        if (i < n && buf[i] == '\r') i++;
        if (i < n && buf[i] == '\n') i++;
        else if (i < n && buf[i] == ' ') i++;
    }
    int total = (lines ? lines : 1) * lh;
    if (fmt & 0x400) {
        r[2] = r[0] + maxw;
        r[3] = r[1] + total;
        RET(c, total);
        return;
    }
    int y = r[1];
    if ((fmt & 0x20) && (fmt & 4)) y = (r[1] + r[3] - lh) / 2;
    else if ((fmt & 0x20) && (fmt & 8)) y = r[3] - lh;
    int saved_align = d->s.align;
    d->s.align = 0;
    for (int l = 0; l < lines; l++) {
        int x = r[0];
        if (fmt & 1) x = (r[0] + r[2] - widths[l]) / 2;
        else if (fmt & 2) x = r[2] - widths[l];
        draw_text(d, x, y + l * lh, buf + starts[l], lens[l], NULL, NULL, (fmt & 0x100) ? NULL : r);
    }
    d->s.align = saved_align;
    RET(c, total);
}
static void h_DrawTextW(y0_ctx* c) { drawtext(c, 1); }
static void h_DrawTextA(y0_ctx* c) { drawtext(c, 0); }
static void h_DrawTextExW(y0_ctx* c) { drawtext(c, 1); }

static void h_GetDeviceCaps(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0); return; }
    y0_ctx t = { 0 };
    t.rcx = 0;
    y0_host_impl("user32", "GetSystemMetrics")(&t);
    int W = (int)t.rax;
    t.rcx = 1;
    y0_host_impl("user32", "GetSystemMetrics")(&t);
    int H = (int)t.rax;
    switch ((uint32_t)c->rdx) {
    case 0: RET(c, 0x4000); break;
    case 2: RET(c, 1); break;
    case 4: RET(c, (int)lround(W * 25.4 / 96)); break;
    case 6: RET(c, (int)lround(H * 25.4 / 96)); break;
    case 8: case 118: RET(c, W); break;
    case 10: case 117: RET(c, H); break;
    case 12: RET(c, 32); break;
    case 14: RET(c, 1); break;
    case 16: RET(c, -1); break;
    case 18: RET(c, -1); break;
    case 20: RET(c, -1); break;
    case 22: RET(c, -1); break;
    case 24: RET(c, -1); break;
    case 26: RET(c, 0); break;
    case 28: RET(c, 0xff); break;
    case 30: RET(c, 0); break;
    case 32: RET(c, 0); break;
    case 34: RET(c, 0x7fff); break;
    case 36: RET(c, 0xff); break;
    case 38: RET(c, 0x7e99); break;
    case 40: case 42: RET(c, 36); break;
    case 44: RET(c, 51); break;
    case 88: case 90: RET(c, 96); break;
    case 104: RET(c, 0); break;
    case 106: RET(c, 0); break;
    case 108: RET(c, 24); break;
    case 116: RET(c, 60); break;
    case 120: RET(c, 0xff); break;
    default: RET(c, 0); break;
    }
}
static uint16_t gamma_ramp[3][256];
static int gamma_set;
static void h_GetDeviceGammaRamp(y0_ctx* c) {
    if (!DC(c->rcx) || !c->rdx) { RET(c, 0); return; }
    if (!gamma_set) for (int k = 0; k < 3; k++) for (int i = 0; i < 256; i++) gamma_ramp[k][i] = (uint16_t)(i * 257);
    memcpy((void*)c->rdx, gamma_ramp, sizeof gamma_ramp);
    RET(c, 1);
}
static void h_SetDeviceGammaRamp(y0_ctx* c) {
    if (!DC(c->rcx) || !c->rdx) { RET(c, 0); return; }
    memcpy(gamma_ramp, (const void*)c->rdx, sizeof gamma_ramp);
    gamma_set = 1;
    RET(c, 1);
}

static struct { uint64_t hwnd; int pf; } pfs[256];
static pthread_mutex_t pf_lk = PTHREAD_MUTEX_INITIALIZER;
static void describe(uint8_t* p) {
    memset(p, 0, 40);
    *(uint16_t*)p = 40;
    *(uint16_t*)(p + 2) = 1;
    *(uint32_t*)(p + 4) = 0x4 | 0x20 | 0x1;
    p[8] = 0;
    p[9] = 32;
    p[10] = 8; p[11] = 16; p[12] = 8; p[13] = 8; p[14] = 8; p[15] = 0;
    p[16] = 8; p[17] = 24;
    p[23] = 24;
    p[24] = 8;
}
static void h_ChoosePixelFormat(y0_ctx* c) { RET(c, DC(c->rcx) && c->rdx ? 1 : 0); }
static void h_DescribePixelFormat(y0_ctx* c) {
    if (!DC(c->rcx)) { RET(c, 0); return; }
    int i = (int)c->rdx;
    if (c->r9 && (uint32_t)c->r8 >= 40) { if (i != 1) { SETERR(2000); RET(c, 0); return; } describe((uint8_t*)c->r9); }
    RET(c, 1);
}
static int pf_get(uint64_t hwnd) {
    int r = 0;
    pthread_mutex_lock(&pf_lk);
    for (int i = 0; i < 256; i++) if (pfs[i].hwnd == hwnd && hwnd) r = pfs[i].pf;
    pthread_mutex_unlock(&pf_lk);
    return r;
}
static void h_GetPixelFormat(y0_ctx* c) { gobj* d = DC(c->rcx); RET(c, d ? pf_get(d->hwnd) : 0); }
static void h_SetPixelFormat(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    int f = (int)c->rdx;
    if (!d || f != 1) { SETERR(2000); RET(c, 0); return; }
    int cur = pf_get(d->hwnd);
    if (cur) { RET(c, cur == f); return; }
    pthread_mutex_lock(&pf_lk);
    for (int i = 0; i < 256; i++) if (!pfs[i].hwnd) { pfs[i].hwnd = d->hwnd; pfs[i].pf = f; break; }
    pthread_mutex_unlock(&pf_lk);
    RET(c, 1);
}
static void h_SwapBuffers(y0_ctx* c) { RET(c, DC(c->rcx) ? 1 : 0); }

static void h_CreateRectRgn(y0_ctx* c) {
    S();
    gobj* o;
    uint32_t h = gnew(G_REGION, &o);
    o->rgn[0] = (int32_t)c->rcx; o->rgn[1] = (int32_t)c->rdx; o->rgn[2] = (int32_t)c->r8; o->rgn[3] = (int32_t)c->r9;
    RET(c, h);
}
static void h_CreateRectRgnIndirect(y0_ctx* c) {
    const int32_t* r = (const int32_t*)c->rcx;
    if (!r) { RET(c, 0); return; }
    y0_ctx t = *c;
    t.rcx = (uint64_t)r[0]; t.rdx = (uint64_t)r[1]; t.r8 = (uint64_t)r[2]; t.r9 = (uint64_t)r[3];
    h_CreateRectRgn(&t);
    RET(c, t.rax);
}
static int rgn_type(const int32_t* r) { return r[2] <= r[0] || r[3] <= r[1] ? 1 : 2; }
static void h_SetRectRgn(y0_ctx* c) {
    gobj* o = G(c->rcx);
    if (!o || o->type != G_REGION) { RET(c, 0); return; }
    o->rgn[0] = (int32_t)c->rdx; o->rgn[1] = (int32_t)c->r8; o->rgn[2] = (int32_t)c->r9; o->rgn[3] = (int32_t)ARG(c, 4);
    RET(c, 1);
}
static void h_GetRgnBox(y0_ctx* c) {
    gobj* o = G(c->rcx);
    if (!o || o->type != G_REGION || !c->rdx) { RET(c, 0); return; }
    memcpy((void*)c->rdx, o->rgn, 16);
    RET(c, rgn_type(o->rgn));
}
static void h_CombineRgn(y0_ctx* c) {
    gobj* d = G(c->rcx);
    gobj* a = G(c->rdx);
    gobj* b = G(c->r8);
    int mode = (int)c->r9;
    if (!d || !a || d->type != G_REGION || a->type != G_REGION) { RET(c, 0); return; }
    int32_t r[4];
    memcpy(r, a->rgn, 16);
    if (mode == 5 || !b) { memcpy(d->rgn, r, 16); RET(c, rgn_type(r)); return; }
    if (b->type != G_REGION) { RET(c, 0); return; }
    if (mode == 1) { r[0] = r[0] > b->rgn[0] ? r[0] : b->rgn[0]; r[1] = r[1] > b->rgn[1] ? r[1] : b->rgn[1]; r[2] = r[2] < b->rgn[2] ? r[2] : b->rgn[2]; r[3] = r[3] < b->rgn[3] ? r[3] : b->rgn[3]; }
    else if (mode == 2 || mode == 3) { r[0] = r[0] < b->rgn[0] ? r[0] : b->rgn[0]; r[1] = r[1] < b->rgn[1] ? r[1] : b->rgn[1]; r[2] = r[2] > b->rgn[2] ? r[2] : b->rgn[2]; r[3] = r[3] > b->rgn[3] ? r[3] : b->rgn[3]; }
    memcpy(d->rgn, r, 16);
    RET(c, rgn_type(r));
}
static void h_SelectClipRgn(y0_ctx* c) { RET(c, DC(c->rcx) ? 2 : 0); }
static void h_ExtSelectClipRgn(y0_ctx* c) { RET(c, DC(c->rcx) ? 2 : 0); }
static void h_IntersectClipRect(y0_ctx* c) { RET(c, DC(c->rcx) ? 2 : 0); }
static void h_GetClipBox(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    int32_t* r = (int32_t*)c->rdx;
    if (!d || !r) { RET(c, 0); return; }
    gobj* b = sel_bitmap(d);
    r[0] = -ox(d); r[1] = -oy(d);
    r[2] = (b ? b->w : 1) - ox(d); r[3] = (b ? b->h : 1) - oy(d);
    RET(c, 2);
}
static void h_GetClipRgn(y0_ctx* c) { RET(c, 0); }

static void h_StartDocW(y0_ctx* c) { SETERR(6); RET(c, (uint64_t)(int64_t)-1); }
static void h_StartDocA(y0_ctx* c) { SETERR(6); RET(c, (uint64_t)(int64_t)-1); }
static void h_StartPage(y0_ctx* c) { RET(c, (uint64_t)(int64_t)-1); }
static void h_EndPage(y0_ctx* c) { RET(c, (uint64_t)(int64_t)-1); }
static void h_EndDoc(y0_ctx* c) { RET(c, (uint64_t)(int64_t)-1); }
static void h_AbortDoc(y0_ctx* c) { RET(c, (uint64_t)(int64_t)-1); }

static void h_GetFontData(y0_ctx* c) {
    gobj* d = DC(c->rcx);
    if (!d) { RET(c, 0xffffffffu); return; }
    font_real* fr = dc_font(d);
    uint32_t tag = (uint32_t)c->rdx, off = (uint32_t)c->r8;
    uint8_t* out = (uint8_t*)c->r9;
    uint32_t cap = (uint32_t)ARG(c, 4);
    CFDataRef data = NULL;
    if (tag) {
        uint32_t t = __builtin_bswap32(tag);
        data = table(fr->ct, t);
    } else {
        CFURLRef url = CTFontCopyAttribute(fr->ct, kCTFontURLAttribute);
        if (url) {
            char path[1024];
            if (CFURLGetFileSystemRepresentation(url, true, (UInt8*)path, sizeof path)) {
                FILE* f = fopen(path, "rb");
                if (f) {
                    fseek(f, 0, SEEK_END);
                    long n = ftell(f);
                    fseek(f, 0, SEEK_SET);
                    uint8_t* buf = malloc((size_t)n);
                    if (fread(buf, 1, (size_t)n, f) == (size_t)n) data = CFDataCreate(NULL, buf, n);
                    free(buf);
                    fclose(f);
                }
            }
            CFRelease(url);
        }
    }
    if (!data) { RET(c, 0xffffffffu); return; }
    uint32_t n = (uint32_t)CFDataGetLength(data);
    if (off > n) { CFRelease(data); RET(c, 0xffffffffu); return; }
    uint32_t avail = n - off;
    if (!out) { CFRelease(data); RET(c, avail); return; }
    uint32_t k = cap < avail ? cap : avail;
    memcpy(out, CFDataGetBytePtr(data) + off, k);
    CFRelease(data);
    RET(c, k);
}
static const char* const families[] = { "Arial", "Courier New", "Times New Roman", "Verdana", "Tahoma", "Georgia", "Trebuchet MS", "Comic Sans MS", "Impact", "Microsoft Sans Serif" };
static void enum_one(y0_ctx* c, const char* fam, uint64_t cb, uint64_t lparam, int wide) {
    uint16_t lf[46] = { 0 };
    *(int32_t*)lf = -16;
    *(int32_t*)(lf + 8) = 400;
    set_face(lf, fam);
    gobj tmp = { 0 };
    tmp.type = G_FONT;
    memcpy(tmp.lf, lf, 92);
    font_real* fr = realize(&tmp);
    static uint8_t elf[512], ntm[256];
    memset(elf, 0, sizeof elf);
    memset(ntm, 0, sizeof ntm);
    if (wide) {
        memcpy(elf, lf, 92);
        for (int i = 0; fam[i] && i < 63; i++) ((uint16_t*)(elf + 92))[i] = (uint8_t)fam[i];
        const char* style = "Regular";
        for (int i = 0; style[i]; i++) ((uint16_t*)(elf + 92 + 128))[i] = (uint8_t)style[i];
    } else {
        fill_logfont_a(lf, elf);
        for (int i = 0; fam[i] && i < 63; i++) elf[60 + i] = (uint8_t)fam[i];
        memcpy(elf + 60 + 64, "Regular", 8);
    }
    int32_t* l = (int32_t*)ntm;
    l[0] = fr->ascent + fr->descent; l[1] = fr->ascent; l[2] = fr->descent; l[3] = l[0] - fr->ppem; l[5] = fr->ave; l[6] = fr->maxw; l[7] = 400;
    uint64_t a[4] = { (uint64_t)elf, (uint64_t)ntm, 4, lparam };
    y0_guest_call(c, cb, 4, a);
    if (fr->ct) CFRelease(fr->ct);
    if (fr->hdmx_data) CFRelease(fr->hdmx_data);
    free(fr);
}
static int family_exists(const char* f) {
    CTFontRef t = make_ct(map_face(f), 0, 0, 12);
    if (t) CFRelease(t);
    return t != NULL;
}
static void enum_fonts(y0_ctx* c, int wide) {
    const uint8_t* lf = (const uint8_t*)c->rdx;
    uint64_t cb = c->r8, lparam = c->r9;
    char face[64] = "";
    if (lf) for (int i = 0; i < 31; i++) { face[i] = wide ? (char)((const uint16_t*)(lf + 28))[i] : (char)lf[28 + i]; if (!face[i]) break; }
    if (face[0]) {
        if (family_exists(face)) enum_one(c, face, cb, lparam, wide);
    } else
        for (size_t i = 0; i < sizeof families / sizeof families[0]; i++) if (family_exists(families[i])) enum_one(c, families[i], cb, lparam, wide);
    RET(c, 1);
}
static void h_EnumFontFamiliesExW(y0_ctx* c) { enum_fonts(c, 1); }
static void h_EnumFontFamiliesExA(y0_ctx* c) { enum_fonts(c, 0); }
static void h_AddFontResourceExW(y0_ctx* c) {
    char path[1024], hp[1024];
    size_t n = 0;
    const uint16_t* w = (const uint16_t*)c->rcx;
    while (w && w[n] && n < 1023) { path[n] = (char)w[n]; n++; }
    path[n] = 0;
    int k32_to_host(const char* in, char* out);
    if (!k32_to_host(path, hp)) { RET(c, 0); return; }
    CFURLRef url = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8*)hp, (CFIndex)strlen(hp), false);
    bool ok = CTFontManagerRegisterFontsForURL(url, kCTFontManagerScopeProcess, NULL);
    CFRelease(url);
    RET(c, ok ? 1 : 0);
}
static void h_AddFontResourceExA(y0_ctx* c) {
    uint16_t w[1024];
    const char* a = (const char*)c->rcx;
    size_t n = 0;
    while (a && a[n] && n < 1023) { w[n] = (uint8_t)a[n]; n++; }
    w[n] = 0;
    y0_ctx t = *c;
    t.rcx = (uint64_t)w;
    h_AddFontResourceExW(&t);
    RET(c, t.rax);
}
static void h_AddFontResourceW(y0_ctx* c) { h_AddFontResourceExW(c); }
static void h_RemoveFontResourceExW(y0_ctx* c) { RET(c, 1); }
static void h_AddFontMemResourceEx(y0_ctx* c) {
    CFDataRef data = CFDataCreate(NULL, (const UInt8*)c->rcx, (CFIndex)(uint32_t)c->rdx);
    CGDataProviderRef prov = CGDataProviderCreateWithCFData(data);
    CGFontRef cg = CGFontCreateWithDataProvider(prov);
    bool ok = cg && CTFontManagerRegisterGraphicsFont(cg, NULL);
    if (ARG(c, 3)) *(uint32_t*)ARG(c, 3) = ok ? 1 : 0;
    CGDataProviderRelease(prov);
    CFRelease(data);
    RET(c, ok ? (uint64_t)cg : 0);
}
static void h_RemoveFontMemResourceEx(y0_ctx* c) {
    CGFontRef cg = (CGFontRef)c->rcx;
    if (!cg) { RET(c, 0); return; }
    CTFontManagerUnregisterGraphicsFont(cg, NULL);
    CGFontRelease(cg);
    RET(c, 1);
}

static void h_GetSysColorBrush(y0_ctx* c) {
    S();
    static uint32_t brushes[31];
    uint32_t i = (uint32_t)c->rcx;
    if (i >= 31) { RET(c, 0); return; }
    if (!brushes[i]) { brushes[i] = mk_brush(0, sys_color((int)i), 0); gobj* o = G(brushes[i]); if (o) o->stock = 1; }
    RET(c, brushes[i]);
}

#define GD(n) { "gdi32", #n, h_##n },
#define US(n) { "user32", #n, h_##n },
#define MS(n) { "msimg32", #n, h_##n },
const y0_export y0_gdi_exports[] = {
    GD(GetStockObject) GD(GetObjectType) GD(CreateSolidBrush) GD(CreateHatchBrush) GD(CreateBrushIndirect) GD(CreatePatternBrush) GD(CreatePen)
    GD(CreatePenIndirect) GD(ExtCreatePen) GD(DeleteObject) GD(GetObjectW) GD(GetObjectA) GD(CreateCompatibleDC) GD(CreateDCW) GD(CreateDCA)
    GD(CreateICW) GD(CreateICA) GD(DeleteDC) GD(SelectObject) GD(GetCurrentObject) GD(SaveDC) GD(RestoreDC) GD(SetTextColor) GD(GetTextColor)
    GD(SetBkColor) GD(GetBkColor) GD(SetBkMode) GD(GetBkMode) GD(SetTextAlign) GD(GetTextAlign) GD(SetStretchBltMode) GD(GetStretchBltMode)
    GD(SetROP2) GD(GetROP2) GD(SetMapMode) GD(GetMapMode) GD(SetDCBrushColor) GD(GetDCBrushColor) GD(SetDCPenColor) GD(GetDCPenColor)
    GD(SetGraphicsMode) GD(GetGraphicsMode) GD(SetPolyFillMode) GD(SetBrushOrgEx) GD(GdiFlush) GD(GetNearestColor) GD(SetViewportOrgEx)
    GD(SetWindowOrgEx) GD(GetViewportOrgEx) GD(GetWindowOrgEx) GD(SetPixel) GD(SetPixelV) GD(GetPixel) GD(MoveToEx) GD(LineTo) GD(Rectangle)
    GD(Ellipse) GD(BitBlt) GD(StretchBlt) GD(PatBlt) GD(MaskBlt) GD(GdiAlphaBlend) GD(CreateDIBSection) GD(CreateBitmap) GD(CreateBitmapIndirect)
    GD(CreateCompatibleBitmap) GD(CreateDiscardableBitmap) GD(CreateDIBitmap) GD(GetBitmapBits) GD(SetBitmapBits) GD(GetBitmapDimensionEx)
    GD(SetBitmapDimensionEx) GD(GetDIBits) GD(SetDIBits) GD(SetDIBitsToDevice) GD(StretchDIBits) GD(CreateFontIndirectW) GD(CreateFontIndirectA)
    GD(CreateFontIndirectExW) GD(CreateFontW) GD(CreateFontA) GD(GetTextMetricsW) GD(GetTextMetricsA) GD(GetTextExtentPoint32W) GD(GetTextExtentPoint32A)
    GD(GetTextExtentPointW) GD(GetTextExtentPointA) GD(GetTextExtentExPointW) GD(GetTextFaceW) GD(GetTextFaceA) GD(GetCharABCWidthsW)
    GD(GetCharWidth32W) GD(GetCharWidthW) GD(GetCharWidth32A) GD(GetGlyphIndicesW) GD(TextOutW) GD(TextOutA) GD(ExtTextOutW) GD(ExtTextOutA)
    GD(GetDeviceCaps) GD(GetDeviceGammaRamp) GD(SetDeviceGammaRamp) GD(ChoosePixelFormat) GD(DescribePixelFormat) GD(GetPixelFormat)
    GD(SetPixelFormat) GD(SwapBuffers) GD(CreateRectRgn) GD(CreateRectRgnIndirect) GD(SetRectRgn) GD(GetRgnBox) GD(CombineRgn) GD(SelectClipRgn)
    GD(ExtSelectClipRgn) GD(IntersectClipRect) GD(GetClipBox) GD(GetClipRgn) GD(StartDocW) GD(StartDocA) GD(StartPage) GD(EndPage) GD(EndDoc)
    GD(AbortDoc) GD(GetFontData) GD(EnumFontFamiliesExW) GD(EnumFontFamiliesExA) GD(AddFontResourceExW) GD(AddFontResourceExA) GD(AddFontResourceW)
    GD(RemoveFontResourceExW) GD(AddFontMemResourceEx) GD(RemoveFontMemResourceEx)
    US(GetDC) US(GetWindowDC) US(GetDCEx) US(ReleaseDC) US(BeginPaint) US(EndPaint) US(FillRect) US(FrameRect) US(DrawTextW) US(DrawTextA)
    US(DrawTextExW) US(GetSysColorBrush)
    MS(GdiAlphaBlend) MS(TransparentBlt) { "msimg32", "AlphaBlend", h_GdiAlphaBlend }, GD(TransparentBlt) { "gdi32", "GdiTransparentBlt", h_TransparentBlt },
};
const size_t y0_gdi_nexports = sizeof y0_gdi_exports / sizeof y0_gdi_exports[0];
