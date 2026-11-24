#include <time.h>
#import <Cocoa/Cocoa.h>
#import <QuartzCore/CAMetalLayer.h>
#import <Metal/Metal.h>
#include "k32.h"
#include <pthread.h>

enum { WM_CREATE = 1, WM_DESTROY = 2, WM_MOVE = 3, WM_SIZE = 5, WM_ACTIVATE = 6, WM_SETFOCUS = 7, WM_KILLFOCUS = 8, WM_CLOSE = 0x10,
       WM_QUIT = 0x12, WM_SHOWWINDOW = 0x18, WM_ACTIVATEAPP = 0x1c, WM_WINDOWPOSCHANGING = 0x46, WM_WINDOWPOSCHANGED = 0x47,
       WM_NCACTIVATE = 0x86, WM_NCCREATE = 0x81, WM_KEYDOWN = 0x100, WM_KEYUP = 0x101, WM_CHAR = 0x102,
       WM_SYSKEYDOWN = 0x104, WM_SYSKEYUP = 0x105, WM_INPUT = 0xff, WM_MOUSEMOVE = 0x200, WM_LBUTTONDOWN = 0x201,
       WM_LBUTTONUP = 0x202, WM_RBUTTONDOWN = 0x204, WM_RBUTTONUP = 0x205, WM_MBUTTONDOWN = 0x207, WM_MBUTTONUP = 0x208,
       WM_MOUSEWHEEL = 0x20a };

typedef struct { uint64_t hwnd; uint32_t msg; uint32_t pad; uint64_t wparam, lparam; uint32_t time; int32_t x, y; uint32_t priv; } MSG;

typedef struct wclass {
    uint16_t name[256];
    uint64_t wndproc, hinst, icon, cursor, bg, menu, iconsm;
    uint32_t style;
    int32_t cls_extra, wnd_extra;
    int ansi, alive, nwin;
    uint8_t* extra;
} wclass;

typedef struct wnd {
    uint64_t id;
    NSWindow* ns;
    NSView* view;
    uint64_t wndproc;
    uint64_t userdata;
    int32_t style, exstyle;
    int32_t x, y, w, h;
    int alive, visible;
    uint16_t title[256];
    wclass* cls;
    uint8_t* extra;
    uint64_t parent, owner, menu_id, hinst;
    uint32_t tid;
    int ansi;
    struct wprop { uint16_t name[64]; uint64_t atom, val; } props[16];
    int nprops;
    int need_size;
} wnd;

#define WMAX 256
static wnd* wins[WMAX];
#define CMAX 256
static wclass classes[CMAX];

#define QMAX 4096
static MSG queue[QMAX];
static int qn;
static pthread_mutex_t qlk = PTHREAD_MUTEX_INITIALIZER;
static uint8_t keystate[256], keytoggle[256];
static int vcur, vcx, vcy;
static int raw_mouse, raw_kbd;
typedef struct { uint16_t kind, flags, data, make, kflags, vkey; int32_t dx, dy; uint32_t msg; } raw_ev;
static raw_ev raw_q[256];
static uint32_t raw_seq;
static void post(uint64_t h, uint32_t msg, uint64_t wp, uint64_t lp);
static void raw_post(uint64_t h, uint16_t flags, uint16_t data, int32_t dx, int32_t dy) {
    if (!raw_mouse) return;
    uint32_t i = raw_seq++;
    raw_q[i & 255] = (raw_ev){ 0, flags, data, 0, 0, 0, dx, dy, 0 };
    post(h, 0xff, 0, 0x7000000ull + i);
}
static void raw_kpost(uint64_t h, uint16_t sc, int down, uint8_t vk) {
    if (!raw_kbd) return;
    uint32_t i = raw_seq++;
    raw_q[i & 255] = (raw_ev){ 1, 0, 0, (uint16_t)(sc & 0xff), (uint16_t)((down ? 0 : 1) | (sc & 0x100 ? 2 : 0)), vk, 0, 0, down ? 0x100u : 0x101u };
    post(h, 0xff, 0, 0x7000000ull + i);
}
static int quit_posted;
static uint64_t quit_code;
static y0_ctx* pump_ctx;

static uint32_t now_ms(void) { return (uint32_t)(CACurrentMediaTime() * 1000); }
static void post(uint64_t hwnd, uint32_t msg, uint64_t wp, uint64_t lp) {
    pthread_mutex_lock(&qlk);
    if (qn < QMAX) {
        MSG* m = &queue[qn++];
        memset(m, 0, sizeof *m);
        m->hwnd = hwnd; m->msg = msg; m->wparam = wp; m->lparam = lp;
        m->time = now_ms();
    }
    pthread_mutex_unlock(&qlk);
}

static wnd* wget(uint64_t h) {
    if (h < 0x10000 || h >= 0x10000 + WMAX) return NULL;
    wnd* w = wins[h - 0x10000];
    return w && w->alive ? w : NULL;
}

static uint64_t wsend(y0_ctx* c, wnd* w, uint32_t msg, uint64_t wp, uint64_t lp) {
    if (!w || !w->wndproc) return 0;
    uint64_t a[4] = { w->id, msg, wp, lp };
    return y0_guest_call(c, w->wndproc, 4, a);
}

static void frame_insets(uint32_t style, uint32_t ex, int menu, int32_t* l, int32_t* t, int32_t* r, int32_t* b) {
    int32_t a = 0;
    if ((ex & 0x20000) && !(ex & 1)) a = 1;
    else if ((ex & 1) || (style & 0x440000)) a = 2;
    if (style & 0x40000) a += 5;
    if ((style & 0xc00000) || (ex & 1)) a++;
    *l = *t = *r = *b = a;
    if ((style & 0xc00000) == 0xc00000) *t += (ex & 0x80) ? 16 : 23;
    if (menu) *t += 20;
    if (ex & 0x200) { *l += 2; *t += 2; *r += 2; *b += 2; }
}
static void winsets(wnd* w, int32_t* l, int32_t* t, int32_t* r, int32_t* b) {
    if (w->style & 0x40000000) { *l = *t = *r = *b = 0; return; }
    frame_insets((uint32_t)w->style, (uint32_t)w->exstyle, 0, l, t, r, b);
}
static void client_origin(wnd* w, int32_t* x, int32_t* y) {
    int32_t l, t, r, b;
    winsets(w, &l, &t, &r, &b);
    *x = w->x + l;
    *y = w->y + t;
    wnd* p = (w->style & 0x40000000) ? wget(w->parent) : NULL;
    if (p) { int32_t px, py; client_origin(p, &px, &py); *x += px; *y += py; }
}

static uint8_t vk_from_mac(unsigned short k) {
    static const uint8_t map[128] = {
        'A', 'S', 'D', 'F', 'H', 'G', 'Z', 'X', 'C', 'V', 0, 'B', 'Q', 'W', 'E', 'R', 'Y', 'T', '1', '2', '3', '4', '6', '5', 0xbb, '9',
        '7', 0xbd, '8', '0', 0xdd, 'O', 'U', 0xdb, 'I', 'P', 0x0d, 'L', 'J', 0xde, 'K', 0xba, 0xdc, 0xbc, 0xbf, 'N', 'M', 0xbe, 0x09,
        0x20, 0xc0, 0x08, 0, 0x1b, 0, 0x5b, 0x10, 0x14, 0x12, 0x11, 0x10, 0x12, 0x11, 0, 0x87, 0x6e, 0, 0x6a, 0, 0x6b, 0, 0x90, 0, 0,
        0, 0x6f, 0x0d, 0, 0x6d, 0x88, 0x89, 0, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x86, 0x68, 0x69, 0, 0, 0, 0x74, 0x75,
        0x76, 0x72, 0x77, 0x78, 0, 0x7a, 0, 0x7c, 0, 0x7d, 0, 0x79, 0, 0x7b, 0, 0x7e, 0x2f, 0x24, 0x21, 0x2e, 0x73, 0x23, 0x71, 0x22,
        0x70, 0x25, 0x27, 0x28, 0x26, 0 };
    return k < 128 ? map[k] : 0;
}

static uint16_t vk_scan(uint8_t vk) {
    static uint16_t t[256];
    if (!t['A']) {
        const char* letters = "\x1e\x30\x2e\x20\x12\x21\x22\x23\x17\x24\x25\x26\x32\x31\x18\x19\x10\x13\x1f\x14\x16\x2f\x11\x2d\x15\x2c";
        for (int i = 0; i < 26; i++) t['A' + i] = (uint8_t)letters[i];
        t['0'] = 0x0b;
        for (int i = 1; i <= 9; i++) t['0' + i] = (uint16_t)(1 + i);
        static const uint16_t pairs[][2] = {
            { 0x08, 0x0e }, { 0x09, 0x0f }, { 0x0d, 0x1c }, { 0x10, 0x2a }, { 0x11, 0x1d }, { 0x12, 0x38 }, { 0x14, 0x3a },
            { 0x1b, 0x01 }, { 0x20, 0x39 }, { 0x21, 0x149 }, { 0x22, 0x151 }, { 0x23, 0x14f }, { 0x24, 0x147 }, { 0x25, 0x14b },
            { 0x26, 0x148 }, { 0x27, 0x14d }, { 0x28, 0x150 }, { 0x2d, 0x152 }, { 0x2e, 0x153 }, { 0x5b, 0x15b }, { 0x60, 0x52 },
            { 0x61, 0x4f }, { 0x62, 0x50 }, { 0x63, 0x51 }, { 0x64, 0x4b }, { 0x65, 0x4c }, { 0x66, 0x4d }, { 0x67, 0x47 },
            { 0x68, 0x48 }, { 0x69, 0x49 }, { 0x6a, 0x37 }, { 0x6b, 0x4e }, { 0x6d, 0x4a }, { 0x6e, 0x53 }, { 0x6f, 0x135 },
            { 0x70, 0x3b }, { 0x71, 0x3c }, { 0x72, 0x3d }, { 0x73, 0x3e }, { 0x74, 0x3f }, { 0x75, 0x40 }, { 0x76, 0x41 },
            { 0x77, 0x42 }, { 0x78, 0x43 }, { 0x79, 0x44 }, { 0x7a, 0x57 }, { 0x7b, 0x58 }, { 0x7c, 0x64 }, { 0x7d, 0x65 },
            { 0x7e, 0x66 }, { 0x90, 0x145 }, { 0xba, 0x27 }, { 0xbb, 0x0d }, { 0xbc, 0x33 }, { 0xbd, 0x0c }, { 0xbe, 0x34 },
            { 0xbf, 0x35 }, { 0xc0, 0x29 }, { 0xdb, 0x1a }, { 0xdc, 0x2b }, { 0xdd, 0x1b }, { 0xde, 0x28 } };
        for (size_t i = 0; i < sizeof pairs / sizeof *pairs; i++) t[pairs[i][0]] = pairs[i][1];
    }
    return t[vk];
}
static uint8_t dik_of(uint16_t sc) { return (uint8_t)((sc & 0x7f) | (sc & 0x100 ? 0x80 : 0)); }
static uint64_t key_lparam(uint16_t sc) { return 1 | (uint64_t)(sc & 0xff) << 16 | (sc & 0x100 ? 1ull << 24 : 0); }
void y0_di_mouse(uint32_t ofs, int32_t v);
void y0_di_key(uint8_t dik, int down);
void y0_di_reset_keys(void);

@interface Y0View : NSView
@end
@implementation Y0View
- (BOOL)wantsUpdateLayer { return YES; }
- (CALayer*)makeBackingLayer {
    CAMetalLayer* l = [CAMetalLayer layer];
    l.device = MTLCreateSystemDefaultDevice();
    l.contentsGravity = kCAGravityResizeAspect;
    l.backgroundColor = CGColorGetConstantColor(kCGColorBlack);
    return l;
}
- (BOOL)acceptsFirstResponder { return YES; }
@end


static uint64_t active_hwnd;
static int assume_active;

static void smsg(y0_ctx* c, wnd* w, uint32_t msg, uint64_t wp, uint64_t lp) {
    if (c) wsend(c, w, msg, wp, lp); else post(w->id, msg, wp, lp);
}

static void deactivate(y0_ctx* c, wnd* w) {
    if (active_hwnd != w->id) return;
    active_hwnd = 0;
    smsg(c, w, WM_NCACTIVATE, 0, 0);
    smsg(c, w, WM_ACTIVATE, 0, 0);
    smsg(c, w, WM_ACTIVATEAPP, 0, 0);
    smsg(c, w, WM_KILLFOCUS, 0, 0);
    memset(keystate, 0, sizeof keystate);
    y0_di_reset_keys();
}

static void activate(y0_ctx* c, wnd* w) {
    if (active_hwnd == w->id) return;
    wnd* old = wget(active_hwnd);
    uint64_t was = active_hwnd;
    if (old) {
        active_hwnd = 0;
        smsg(c, old, WM_NCACTIVATE, 0, w->id);
        smsg(c, old, WM_ACTIVATE, 0, w->id);
        smsg(c, old, WM_KILLFOCUS, 0, w->id);
    }
    active_hwnd = w->id;
    if (!was) smsg(c, w, WM_ACTIVATEAPP, 1, 0);
    smsg(c, w, WM_NCACTIVATE, 1, 0);
    smsg(c, w, WM_ACTIVATE, 1, was);
    smsg(c, w, WM_SETFOCUS, 0, was);
}

static void send_pos(y0_ctx* c, wnd* w, uint32_t msg, uint32_t flags) {
    uint64_t wp[5] = { w->id, 0, 0, 0, 0 };
    int32_t l, t, r, b;
    winsets(w, &l, &t, &r, &b);
    int32_t g[4] = { w->x, w->y, w->w + l + r, w->h + t + b };
    memcpy((uint8_t*)wp + 16, g, 16);
    memcpy((uint8_t*)wp + 32, &flags, 4);
    smsg(c, w, msg, 0, (uint64_t)wp);
}

static int ever_active;
static int user_away(void) { return ever_active && ![NSApp isActive]; }

static int headless;
static void update_rel(void* wp);
static void send_size_move(y0_ctx* c, wnd* w) {
    int32_t ox, oy;
    w->need_size = 0;
    client_origin(w, &ox, &oy);
    smsg(c, w, WM_SIZE, 0, (uint64_t)(uint16_t)w->w | (uint64_t)(uint16_t)w->h << 16);
    smsg(c, w, WM_MOVE, 0, (uint64_t)(uint16_t)ox | (uint64_t)(uint16_t)oy << 16);
}
static void show_window(y0_ctx* c, wnd* w, int cmd) {
    int was = w->visible;
    if (cmd == 0) {
        if (was) {
            smsg(c, w, WM_SHOWWINDOW, 0, 0);
            send_pos(c, w, WM_WINDOWPOSCHANGING, 0x80);
            w->visible = 0;
            deactivate(c, w);
            [w->ns orderOut:nil];
            send_pos(c, w, WM_WINDOWPOSCHANGED, 0x80);
        }
        return;
    }
    int noact = cmd == 4 || cmd == 7 || cmd == 8;
    if (!was) {
        smsg(c, w, WM_SHOWWINDOW, 1, 0);
        send_pos(c, w, WM_WINDOWPOSCHANGING, 0x40);
        w->visible = 1;
    }
    if (headless) {
        activate(c, w);
    } else if (noact) {
        [w->ns orderFront:nil];
    } else if (user_away()) {
        if (!was) [w->ns orderFront:nil];
    } else {
        [NSApp activateIgnoringOtherApps:YES];
        activate(c, w);
        [w->ns makeKeyAndOrderFront:nil];
    }
    if (!was) send_pos(c, w, WM_WINDOWPOSCHANGED, 0x40);
    if (w->need_size) send_size_move(c, w);
}

@interface Y0WinDelegate : NSObject <NSWindowDelegate>
@property uint64_t hwnd;
@end
@implementation Y0WinDelegate
- (BOOL)windowShouldClose:(NSWindow*)sender { post(self.hwnd, WM_CLOSE, 0, 0); return NO; }
- (void)windowDidBecomeKey:(NSNotification*)n { wnd* w = wget(self.hwnd); if (w && w->visible) activate(pump_ctx, w); }
- (void)windowDidResignKey:(NSNotification*)n { update_rel(NULL); if (assume_active) return; wnd* w = wget(self.hwnd); if (w) deactivate(pump_ctx, w); }
- (NSApplicationPresentationOptions)window:(NSWindow*)window willUseFullScreenPresentationOptions:(NSApplicationPresentationOptions)opts {
    return NSApplicationPresentationFullScreen | NSApplicationPresentationHideMenuBar | NSApplicationPresentationHideDock;
}
@end

static int fs_pending = -1;
static uint64_t fs_pending_hwnd;
void y0_window_fullscreen(uint64_t hwnd, int on);

static void app_init(void) {
    static int done;
    if (done) return;
    done = 1;
    [NSApplication sharedApplication];
    static id activity;
    activity = [[NSProcessInfo processInfo] beginActivityWithOptions:NSActivityUserInitiated | NSActivityLatencyCritical reason:@"game"];
    (void)activity;
    headless = getenv("Y0_HEADLESS") != NULL;
    [[NSNotificationCenter defaultCenter] addObserverForName:NSApplicationDidResignActiveNotification object:nil queue:nil usingBlock:^(NSNotification* n) { update_rel(NULL); }];
    [[NSNotificationCenter defaultCenter] addObserverForName:NSWindowWillExitFullScreenNotification object:nil queue:nil usingBlock:^(NSNotification* n) { update_rel(NULL); }];
    [NSApp setActivationPolicy:headless ? NSApplicationActivationPolicyProhibited : NSApplicationActivationPolicyRegular];
    [NSApp finishLaunching];
    assume_active = getenv("Y0_ASSUME_ACTIVE") != NULL;
    [[NSNotificationCenter defaultCenter] addObserverForName:NSApplicationDidBecomeActiveNotification object:nil queue:nil usingBlock:^(NSNotification* n) {
        ever_active = 1;
        if (fs_pending >= 0) { int on = fs_pending; fs_pending = -1; y0_window_fullscreen(fs_pending_hwnd, on); }
    }];
    CGSetLocalEventsSuppressionInterval(0.0);
    if (!headless) [NSApp activateIgnoringOtherApps:YES];
}

static wnd* front_window(void) {
    for (int i = 0; i < WMAX; i++) if (wins[i] && wins[i]->alive && wins[i]->ns && wins[i]->visible) return wins[i];
    for (int i = 0; i < WMAX; i++) if (wins[i] && wins[i]->alive && wins[i]->ns) return wins[i];
    return NULL;
}

static struct { NSRect img; int32_t cw, ch, wx, wy; int valid, fs; } cmap;
static int rel_on;
static NSPoint rel_loc;
static _Atomic int cursor_count;
static uint64_t cur_cursor = 0x30001;
static NSPoint mouse_loc(void) { return rel_on ? rel_loc : [NSEvent mouseLocation]; }
static int clip_on;
static int32_t clip_rect[4];

static NSRect image_rect_screen(wnd* w) {
    NSRect r = [w->view bounds];
    CGFloat k = fmin(r.size.width / w->w, r.size.height / w->h);
    if (!(k > 0)) k = 1;
    NSRect img = NSMakeRect((r.size.width - w->w * k) / 2, (r.size.height - w->h * k) / 2, w->w * k, w->h * k);
    return [w->ns convertRectToScreen:[w->view convertRect:img toView:nil]];
}
static void update_cmap(wnd* w) {
    if (!w || !w->ns || w->w <= 0 || w->h <= 0) { cmap.valid = 0; return; }
    cmap.img = image_rect_screen(w);
    cmap.cw = w->w;
    cmap.ch = w->h;
    client_origin(w, &cmap.wx, &cmap.wy);
    cmap.fs = (w->ns.styleMask & NSWindowStyleMaskFullScreen) != 0;
    cmap.valid = 1;
}
static void screen_to_client(NSPoint p, int32_t* x, int32_t* y) {
    NSRect m = cmap.img;
    *x = (int32_t)floor((p.x - m.origin.x) * cmap.cw / m.size.width);
    *y = (int32_t)floor((m.origin.y + m.size.height - p.y) * cmap.ch / m.size.height);
}
static NSPoint client_to_screen(double x, double y) {
    NSRect m = cmap.img;
    return NSMakePoint(m.origin.x + x * m.size.width / cmap.cw, m.origin.y + m.size.height - y * m.size.height / cmap.ch);
}
static uint64_t mouse_lparam(wnd* w, NSEvent* e) {
    (void)e;
    update_cmap(w);
    int32_t x, y;
    screen_to_client(mouse_loc(), &x, &y);
    return (uint32_t)(uint16_t)x | (uint64_t)(uint16_t)y << 16;
}
static void confine_cursor(wnd* w) {
    if (rel_on || !w || !cmap.valid || ![NSApp isActive] || !w->ns.isKeyWindow) return;
    int fullscreen = (w->ns.styleMask & NSWindowStyleMaskFullScreen) != 0;
    if (!fullscreen && !clip_on) return;
    NSRect b = cmap.img;
    if (clip_on) {
        NSPoint a = client_to_screen(clip_rect[0] - cmap.wx, clip_rect[3] - cmap.wy), z = client_to_screen(clip_rect[2] - cmap.wx, clip_rect[1] - cmap.wy);
        NSRect cr = NSMakeRect(a.x, a.y, z.x - a.x, z.y - a.y);
        b = fullscreen ? NSIntersectionRect(b, cr) : cr;
        if (NSIsEmptyRect(b)) b = cmap.img;
    }
    NSPoint p = [NSEvent mouseLocation];
    CGFloat minx = NSMinX(b) + 0.5, maxx = NSMaxX(b) - 1, miny = NSMinY(b) + 1, maxy = NSMaxY(b) - 0.5;
    NSPoint q = NSMakePoint(fmin(fmax(p.x, minx), maxx), fmin(fmax(p.y, miny), maxy));
    if (q.x == p.x && q.y == p.y) return;
    CGFloat top = NSMaxY([[NSScreen screens][0] frame]);
    CGWarpMouseCursorPosition(CGPointMake(q.x, top - q.y));
}

static void update_rel(void* wp) {
    wnd* w = wp;
    int want = !headless && w && w->ns && cmap.valid && [NSApp isActive] && w->ns.isKeyWindow &&
               (w->ns.styleMask & NSWindowStyleMaskFullScreen) && (cursor_count < 0 || !cur_cursor) && !getenv("Y0_NO_RELMOUSE");
    if (want == rel_on) return;
    if (want) {
        rel_loc = [NSEvent mouseLocation];
        NSRect b = cmap.img;
        rel_loc.x = fmin(fmax(rel_loc.x, NSMinX(b) + 0.5), NSMaxX(b) - 1);
        rel_loc.y = fmin(fmax(rel_loc.y, NSMinY(b) + 1), NSMaxY(b) - 0.5);
        rel_on = 1;
        CGAssociateMouseAndMouseCursorPosition(false);
    } else {
        rel_on = 0;
        CGAssociateMouseAndMouseCursorPosition(true);
        CGFloat top = NSMaxY([[NSScreen screens][0] frame]);
        CGWarpMouseCursorPosition(CGPointMake(rel_loc.x, top - rel_loc.y));
    }
}

static int raw_mouse_nolegacy, raw_kbd_nolegacy;
static void ipost(uint64_t h, uint32_t msg, uint64_t wp, uint64_t lp) {
    if (raw_kbd_nolegacy && msg >= 0x100 && msg <= 0x109) return;
    if (raw_mouse_nolegacy && msg >= 0x200 && msg <= 0x20e) return;
    post(h, msg, wp, lp);
}
typedef struct { int used, open, closed_logged; uint32_t conv, sent; uint32_t cstyle; int32_t cpt[2], crect[4]; uint32_t kstyle; int32_t kpt[2], krect[4]; int has_font; uint8_t font[92]; } imc;
static imc imcs[512];
static uint64_t himc_of[WMAX];
static int ime_disabled_all;
static pthread_mutex_t ime_m = PTHREAD_MUTEX_INITIALIZER;
static uint16_t ime_comp[512], ime_res[512];
static int ime_ncomp, ime_nres, ime_cursor, ime_sel0, ime_sel1, ime_active;
static uint64_t ime_hwnd;
typedef struct { uint32_t msg; uint64_t wp, lp; } ime_msg;
static ime_msg ime_pend[64];
static int ime_npend, ime_buffering;
static imc* imc_get(uint64_t h) { return h >= 0x40001 && h < 0x40001 + 512 && imcs[h - 0x40001].used ? &imcs[h - 0x40001] : NULL; }
static uint64_t imc_new(void) {
    for (int i = 0; i < 512; i++) if (!imcs[i].used) { imcs[i] = (imc){ 1, 1, 0, 0, 8 }; return 0x40001 + (uint64_t)i; }
    return 0;
}
static uint64_t win_imc(wnd* w) {
    uint64_t* s = &himc_of[w->id - 0x10000];
    if (!*s) *s = imc_new();
    return *s == 1 ? 0 : *s;
}
static void ime_post(uint32_t msg, uint64_t wp, uint64_t lp) {
    if (ime_buffering && ime_npend < 64) { ime_pend[ime_npend++] = (ime_msg){ msg, wp, lp }; return; }
    post(ime_hwnd, msg, wp, lp);
}
static int ime_enabled(wnd* w) {
    if (ime_disabled_all) return 0;
    pthread_mutex_lock(&ime_m);
    uint64_t h = win_imc(w);
    imc* x = imc_get(h);
    int on = x && x->open;
    pthread_mutex_unlock(&ime_m);
    return on;
}
static void ime_set_comp(NSString* s, NSRange sel) {
    pthread_mutex_lock(&ime_m);
    ime_ncomp = (int)(s.length < 511 ? s.length : 511);
    [s getCharacters:ime_comp range:NSMakeRange(0, (NSUInteger)ime_ncomp)];
    ime_cursor = (int)(sel.location + sel.length);
    if (ime_cursor > ime_ncomp) ime_cursor = ime_ncomp;
    ime_sel0 = (int)sel.location;
    ime_sel1 = (int)(sel.location + sel.length);
    pthread_mutex_unlock(&ime_m);
}
static void ime_commit(NSString* s) {
    pthread_mutex_lock(&ime_m);
    ime_nres = (int)(s.length < 511 ? s.length : 511);
    [s getCharacters:ime_res range:NSMakeRange(0, (NSUInteger)ime_nres)];
    ime_ncomp = 0;
    ime_cursor = 0;
    int last = ime_nres ? ime_res[ime_nres - 1] : 0;
    pthread_mutex_unlock(&ime_m);
    ime_post(0x10F, (uint64_t)last, 0x800 | 0x1000);
    ime_post(0x10E, 0, 0);
    ime_active = 0;
}
static NSString* ns_of(id s) { return [s isKindOfClass:[NSAttributedString class]] ? [(NSAttributedString*)s string] : (NSString*)s; }
@interface Y0View (IME) <NSTextInputClient>
@end
@implementation Y0View (IME)
- (BOOL)hasMarkedText { return ime_active; }
- (NSRange)markedRange { return ime_active ? NSMakeRange(0, (NSUInteger)ime_ncomp) : NSMakeRange(NSNotFound, 0); }
- (NSRange)selectedRange { return NSMakeRange((NSUInteger)ime_cursor, 0); }
- (void)setMarkedText:(id)string selectedRange:(NSRange)sel replacementRange:(NSRange)rep {
    NSString* s = ns_of(string);
    if (!ime_active && !s.length) return;
    if (!ime_active) { ime_active = 1; ime_post(0x10D, 0, 0); }
    ime_set_comp(s, sel);
    if (!s.length) { ime_post(0x10F, 0, 0x8 | 0x10 | 0x20 | 0x80 | 0x100); ime_post(0x10E, 0, 0); ime_active = 0; return; }
    ime_post(0x10F, [s characterAtIndex:s.length - 1], 0x8 | 0x10 | 0x20 | 0x80 | 0x100);
}
- (void)unmarkText {
    if (!ime_active) return;
    NSString* s = [NSString stringWithCharacters:ime_comp length:(NSUInteger)ime_ncomp];
    ime_commit(s);
}
- (NSArray<NSAttributedStringKey>*)validAttributesForMarkedText { return @[]; }
- (NSAttributedString*)attributedSubstringForProposedRange:(NSRange)r actualRange:(NSRangePointer)a { return nil; }
- (void)insertText:(id)string replacementRange:(NSRange)rep {
    NSString* s = ns_of(string);
    if (ime_active) { ime_commit(s); return; }
    for (NSUInteger i = 0; i < s.length; i++) ime_post(WM_CHAR, [s characterAtIndex:i], 1);
}
- (NSUInteger)characterIndexForPoint:(NSPoint)p { return NSNotFound; }
- (NSRect)firstRectForCharacterRange:(NSRange)r actualRange:(NSRangePointer)a {
    wnd* w = wget(ime_hwnd);
    if (!w) return NSZeroRect;
    int32_t x = 0, y = 0;
    pthread_mutex_lock(&ime_m);
    imc* m = imc_get(win_imc(w));
    if (m) { if (m->kstyle) { x = m->kpt[0]; y = m->kpt[1]; } else if (m->cstyle) { x = m->cpt[0]; y = m->cpt[1]; } }
    pthread_mutex_unlock(&ime_m);
    NSRect b = [w->view bounds];
    NSRect v = NSMakeRect(x, b.size.height - y - 20, 1, 20);
    return [w->ns convertRectToScreen:[w->view convertRect:v toView:nil]];
}
- (void)doCommandBySelector:(SEL)sel { }
@end
static void ime_key(wnd* w, NSEvent* e, uint8_t vk, uint64_t lp) {
    ime_hwnd = w->id;
    ime_buffering = 1;
    ime_npend = 0;
    int was = ime_active;
    [w->view interpretKeyEvents:@[ e ]];
    ime_buffering = 0;
    int composing = was || ime_active;
    if (!composing && !ime_npend) {
        ipost(w->id, WM_KEYDOWN, vk, lp);
        NSString* s = [e characters];
        for (NSUInteger i = 0; i < [s length]; i++) ipost(w->id, WM_CHAR, [s characterAtIndex:i], lp);
        return;
    }
    ipost(w->id, WM_KEYDOWN, composing ? 0xE5 : vk, lp);
    for (int i = 0; i < ime_npend; i++) {
        uint64_t l = ime_pend[i].msg == WM_CHAR ? lp : ime_pend[i].lp;
        ipost(w->id, ime_pend[i].msg, ime_pend[i].wp, l);
    }
    ime_npend = 0;
}
static uint32_t ime_get_str(uint64_t h, uint32_t idx, void* buf, uint32_t len, int ansi) {
    if (!h) return 0;
    if (!imc_get(h)) return (uint32_t)-2;
    pthread_mutex_lock(&ime_m);
    uint16_t tmp[512];
    int n = 0;
    uint8_t attr[512];
    uint32_t r = 0;
    switch (idx) {
    case 0x8: case 0x800:
        n = idx == 8 ? ime_ncomp : ime_nres;
        memcpy(tmp, idx == 8 ? ime_comp : ime_res, (size_t)n * 2);
        if (ansi) {
            char a[1100];
            int k = n ? k32_w2a(tmp, n, a, sizeof a) : 0;
            r = (uint32_t)(k > 0 ? k : 0);
            if (buf && len) memcpy(buf, a, r < len ? r : len);
        } else {
            r = (uint32_t)n * 2;
            if (buf && len) memcpy(buf, tmp, r < len ? r : len);
        }
        if (buf && len && r > len) r = len;
        break;
    case 0x10:
        for (int i = 0; i < ime_ncomp; i++) attr[i] = (uint8_t)(i >= ime_sel0 && i < ime_sel1 ? 1 : 0);
        r = (uint32_t)ime_ncomp;
        if (buf && len) memcpy(buf, attr, r < len ? r : len);
        break;
    case 0x20: case 0x1000: {
        int cn = idx == 0x20 ? ime_ncomp : ime_nres;
        uint32_t cl[2] = { 0, (uint32_t)cn };
        r = cn ? 8 : 0;
        if (buf && len && r) memcpy(buf, cl, r < len ? r : len);
        break;
    }
    case 0x80: r = (uint32_t)ime_cursor; break;
    case 0x100: r = 0; break;
    case 0x2: case 0x4: case 0x200: case 0x400: r = 0; break;
    default: r = (uint32_t)-2;
    }
    pthread_mutex_unlock(&ime_m);
    return r;
}
static void h_ImmGetCompositionStringW(y0_ctx* c) { RET(c, (uint64_t)(int64_t)(int32_t)ime_get_str(c->rcx, (uint32_t)c->rdx, (void*)c->r8, (uint32_t)c->r9, 0)); }
static void h_ImmGetCompositionStringA(y0_ctx* c) { RET(c, (uint64_t)(int64_t)(int32_t)ime_get_str(c->rcx, (uint32_t)c->rdx, (void*)c->r8, (uint32_t)c->r9, 1)); }
static void h_ImmGetContext(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (!w) { SETERR(1400); RET(c, 0); return; }
    pthread_mutex_lock(&ime_m);
    uint64_t h = ime_disabled_all ? 0 : win_imc(w);
    pthread_mutex_unlock(&ime_m);
    RET(c, h);
}
static void h_ImmReleaseContext(y0_ctx* c) { RET(c, 1); }
static void h_ImmCreateContext(y0_ctx* c) { pthread_mutex_lock(&ime_m); uint64_t h = imc_new(); pthread_mutex_unlock(&ime_m); RET(c, h); }
static void h_ImmDestroyContext(y0_ctx* c) {
    pthread_mutex_lock(&ime_m);
    imc* x = imc_get(c->rcx);
    if (x) x->used = 0;
    pthread_mutex_unlock(&ime_m);
    RET(c, x != NULL);
}
static void h_ImmAssociateContext(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (!w) { RET(c, 0); return; }
    pthread_mutex_lock(&ime_m);
    uint64_t old = win_imc(w);
    himc_of[w->id - 0x10000] = c->rdx ? c->rdx : 1;
    pthread_mutex_unlock(&ime_m);
    RET(c, old);
}
static void h_ImmAssociateContextEx(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    uint32_t f = (uint32_t)c->r8;
    if (!w) { RET(c, 0); return; }
    pthread_mutex_lock(&ime_m);
    uint64_t* s = &himc_of[w->id - 0x10000];
    if (f & 0x10) { if (*s <= 1 || !imc_get(*s)) *s = imc_new(); }
    else if (!(f & 0x20) || c->rdx) *s = c->rdx ? c->rdx : 1;
    pthread_mutex_unlock(&ime_m);
    RET(c, 1);
}
static void h_ImmGetOpenStatus(y0_ctx* c) { pthread_mutex_lock(&ime_m); imc* x = imc_get(c->rcx); int r = x ? x->open : 0; pthread_mutex_unlock(&ime_m); RET(c, r); }
static void h_ImmSetOpenStatus(y0_ctx* c) {
    pthread_mutex_lock(&ime_m);
    imc* x = imc_get(c->rcx);
    if (x) x->open = c->rdx != 0;
    pthread_mutex_unlock(&ime_m);
    if (x && !c->rdx && ime_active) dispatch_async(dispatch_get_main_queue(), ^{ wnd* w = wget(ime_hwnd); if (w) [[w->view inputContext] discardMarkedText]; });
    RET(c, x != NULL);
}
static int ime_native(void) {
    __block int r = 0;
    void (^q)(void) = ^{ NSString* s = [NSTextInputContext currentInputContext].selectedKeyboardInputSource; r = s && [s rangeOfString:@"inputmethod"].location != NSNotFound; };
    if (pthread_main_np()) q();
    return r;
}
static void h_ImmGetConversionStatus(y0_ctx* c) {
    pthread_mutex_lock(&ime_m);
    imc* x = imc_get(c->rcx);
    uint32_t cv = x ? x->conv : 0, sn = x ? x->sent : 0;
    pthread_mutex_unlock(&ime_m);
    if (!x) { RET(c, 0); return; }
    if (ime_native()) cv |= 1;
    if (c->rdx) *(uint32_t*)c->rdx = cv;
    if (c->r8) *(uint32_t*)c->r8 = sn;
    RET(c, 1);
}
static void h_ImmSetConversionStatus(y0_ctx* c) {
    pthread_mutex_lock(&ime_m);
    imc* x = imc_get(c->rcx);
    if (x && (x->conv != (uint32_t)c->rdx || x->sent != (uint32_t)c->r8)) {
        x->conv = (uint32_t)c->rdx;
        x->sent = (uint32_t)c->r8;
        fprintf(stderr, "[y0 imm] ImmSetConversionStatus %x/%x recorded; the macOS input source mode is chosen by the user\n", (unsigned)c->rdx, (unsigned)c->r8);
    }
    pthread_mutex_unlock(&ime_m);
    RET(c, x != NULL);
}
static void h_ImmSetCompositionWindow(y0_ctx* c) {
    const int32_t* f = (const int32_t*)c->rdx;
    pthread_mutex_lock(&ime_m);
    imc* x = imc_get(c->rcx);
    if (x && f) { x->cstyle = (uint32_t)f[0]; x->cpt[0] = f[1]; x->cpt[1] = f[2]; memcpy(x->crect, f + 3, 16); }
    pthread_mutex_unlock(&ime_m);
    RET(c, x && f);
}
static void ime_font(y0_ctx* c, int set, int wide) {
    uint8_t* f = (uint8_t*)c->rdx;
    pthread_mutex_lock(&ime_m);
    imc* x = imc_get(c->rcx);
    int ok = x && f && (set || x->has_font);
    if (ok && set) {
        memcpy(x->font, f, 28);
        if (wide) memcpy(x->font + 28, f + 28, 64);
        else { memset(x->font + 28, 0, 64); for (int i = 0; i < 31 && f[28 + i]; i++) ((uint16_t*)(x->font + 28))[i] = f[28 + i]; }
        x->has_font = 1;
    } else if (ok) {
        memcpy(f, x->font, 28);
        if (wide) memcpy(f + 28, x->font + 28, 64);
        else { memset(f + 28, 0, 32); for (int i = 0; i < 31; i++) { uint16_t ch = ((uint16_t*)(x->font + 28))[i]; if (!ch) break; f[28 + i] = ch < 128 ? (uint8_t)ch : '?'; } }
    }
    pthread_mutex_unlock(&ime_m);
    RET(c, ok);
}
static void ime_no_name(y0_ctx* c, int wide) {
    if (c->rdx && (uint32_t)c->r8) { if (wide) *(uint16_t*)c->rdx = 0; else *(uint8_t*)c->rdx = 0; }
    RET(c, 0);
}
static void h_ImmGetIMEFileNameW(y0_ctx* c) { ime_no_name(c, 1); }
static void h_ImmGetIMEFileNameA(y0_ctx* c) { ime_no_name(c, 0); }
static void h_ImmGetDescriptionW(y0_ctx* c) { ime_no_name(c, 1); }
static void h_ImmGetDescriptionA(y0_ctx* c) { ime_no_name(c, 0); }
static void h_ImmSetCompositionFontW(y0_ctx* c) { ime_font(c, 1, 1); }
static void h_ImmSetCompositionFontA(y0_ctx* c) { ime_font(c, 1, 0); }
static void h_ImmGetCompositionFontW(y0_ctx* c) { ime_font(c, 0, 1); }
static void h_ImmGetCompositionFontA(y0_ctx* c) { ime_font(c, 0, 0); }
static void h_ImmGetCompositionWindow(y0_ctx* c) {
    int32_t* f = (int32_t*)c->rdx;
    pthread_mutex_lock(&ime_m);
    imc* x = imc_get(c->rcx);
    int ok = x && f && x->cstyle;
    if (ok) { f[0] = (int32_t)x->cstyle; f[1] = x->cpt[0]; f[2] = x->cpt[1]; memcpy(f + 3, x->crect, 16); }
    pthread_mutex_unlock(&ime_m);
    RET(c, ok);
}
static void h_ImmSetCandidateWindow(y0_ctx* c) {
    const int32_t* f = (const int32_t*)c->rdx;
    pthread_mutex_lock(&ime_m);
    imc* x = imc_get(c->rcx);
    int ok = x && f && f[0] == 0;
    if (ok) { x->kstyle = (uint32_t)f[1]; x->kpt[0] = f[2]; x->kpt[1] = f[3]; memcpy(x->krect, f + 4, 16); }
    pthread_mutex_unlock(&ime_m);
    RET(c, ok);
}
static void h_ImmGetCandidateWindow(y0_ctx* c) {
    int32_t* f = (int32_t*)c->r8;
    pthread_mutex_lock(&ime_m);
    imc* x = imc_get(c->rcx);
    int ok = x && f && (uint32_t)c->rdx == 0 && x->kstyle;
    if (ok) { f[0] = 0; f[1] = (int32_t)x->kstyle; f[2] = x->kpt[0]; f[3] = x->kpt[1]; memcpy(f + 4, x->krect, 16); }
    pthread_mutex_unlock(&ime_m);
    RET(c, ok);
}
static void h_ImmGetCandidateListW(y0_ctx* c) {
    static int logged;
    if (ime_active && !logged++) fprintf(stderr, "[y0 imm] ImmGetCandidateList: macOS input methods draw their own candidate window and do not expose the list\n");
    RET(c, 0);
}
static void h_ImmGetCandidateListA(y0_ctx* c) { h_ImmGetCandidateListW(c); }
static void h_ImmNotifyIME(y0_ctx* c) {
    uint32_t act = (uint32_t)c->rdx, idx = (uint32_t)c->r8;
    if (!imc_get(c->rcx)) { RET(c, 0); return; }
    if (act == 0x15 && (idx == 1 || idx == 4)) {
        dispatch_async(dispatch_get_main_queue(), ^{
            wnd* w = wget(ime_hwnd);
            if (!w || !ime_active) return;
            if (idx == 1) [(Y0View*)w->view unmarkText];
            else { ime_set_comp(@"", NSMakeRange(0, 0)); ime_post(0x10F, 0, 0); ime_post(0x10E, 0, 0); ime_active = 0; }
            [[w->view inputContext] discardMarkedText];
        });
    }
    RET(c, 1);
}
static void h_ImmSetCompositionStringW(y0_ctx* c) {
    fprintf(stderr, "[y0 imm] ImmSetCompositionString: macOS input methods do not accept a composition from the application\n");
    RET(c, 0);
}
static void h_ImmSetCompositionStringA(y0_ctx* c) { h_ImmSetCompositionStringW(c); }
static void h_ImmDisableIME(y0_ctx* c) { ime_disabled_all = 1; RET(c, 1); }
static void h_ImmIsIME(y0_ctx* c) { RET(c, 1); }
static double tp_last = -1;
static void move_post(uint64_t h, double dx, double dy) {
    static double ax, ay;
    ax += dx; ay += dy;
    int32_t ix = (int32_t)ax, iy = (int32_t)ay;
    ax -= ix; ay -= iy;
    if (ix || iy) raw_post(h, 0, 0, ix, iy);
    if (ix) y0_di_mouse(0, ix);
    if (iy) y0_di_mouse(4, iy);
}
static int wheel_delta(NSEvent* e) {
    if (![e hasPreciseScrollingDeltas]) return (int)([e scrollingDeltaY] * 40);
    static double acc;
    if ([e momentumPhase] != NSEventPhaseNone) return 0;
    if ([e phase] == NSEventPhaseBegan) acc = 0;
    acc += [e scrollingDeltaY] * 3;
    int n = (int)(acc / 120);
    acc -= n * 120;
    return n * 120;
}
static void translate(NSEvent* e) {
    wnd* w = front_window();
    update_rel(w);
    if (!w) return;
    uint64_t h = w->id;
    switch ([e type]) {
    case NSEventTypeKeyDown: case NSEventTypeKeyUp: {
        uint8_t vk = vk_from_mac([e keyCode]);
        if (!vk) break;
        int down = [e type] == NSEventTypeKeyDown;
        uint16_t sc = vk_scan(vk);
        uint64_t lp = key_lparam(sc) | (down ? ([e isARepeat] ? 1ull << 30 : 0) : 3ull << 30);
        if (down && ![e isARepeat]) keytoggle[vk] ^= 1;
        keystate[vk] = (uint8_t)down;
        y0_di_key(dik_of(sc), down);
        raw_kpost(h, sc, down, vk);
        if (down && ime_enabled(w)) { ime_key(w, e, vk, lp); break; }
        ipost(h, down ? WM_KEYDOWN : WM_KEYUP, vk, lp);
        if (down) {
            NSString* s = [e characters];
            for (NSUInteger i = 0; i < [s length]; i++) ipost(h, WM_CHAR, [s characterAtIndex:i], lp);
        }
        break;
    }
    case NSEventTypeFlagsChanged: {
        NSEventModifierFlags f = [e modifierFlags];
        struct { NSEventModifierFlags m; uint8_t vk; } mods[] = { { NSEventModifierFlagShift, 0x10 }, { NSEventModifierFlagControl, 0x11 }, { NSEventModifierFlagOption, 0x12 } };
        for (int i = 0; i < 3; i++) {
            int down = (f & mods[i].m) != 0;
            if (down != keystate[mods[i].vk]) {
                uint16_t sc = vk_scan(mods[i].vk);
                keystate[mods[i].vk] = (uint8_t)down;
                y0_di_key(dik_of(sc), down);
                raw_kpost(h, sc, down, mods[i].vk);
                ipost(h, down ? WM_KEYDOWN : WM_KEYUP, mods[i].vk, key_lparam(sc) | (down ? 0 : 3ull << 30));
            }
        }
        break;
    }
    case NSEventTypeGesture: {
        NSSet* ts = [e touchesMatchingPhase:NSTouchPhaseTouching inView:nil];
        static NSMutableDictionary* prev;
        if (!prev) prev = [NSMutableDictionary new];
        NSMutableDictionary* cur = [NSMutableDictionary new];
        double bx = 0, by = 0;
        for (NSTouch* t in ts) {
            if (t.isResting) continue;
            NSPoint p = t.normalizedPosition;
            NSSize d = t.deviceSize;
            cur[t.identity] = [NSValue valueWithPoint:NSMakePoint(p.x * d.width, p.y * d.height)];
            NSValue* q = prev[t.identity];
            if (!q) continue;
            double dx = p.x * d.width - q.pointValue.x, dy = p.y * d.height - q.pointValue.y;
            if (dx * dx + dy * dy > bx * bx + by * by) { bx = dx; by = dy; }
        }
        prev = cur;
        if (!cur.count) break;
        tp_last = [e timestamp];
        double g = [[NSUserDefaults standardUserDefaults] doubleForKey:@"TrackpadSensitivity"];
        if (g <= 0) g = 2;
        move_post(h, bx * g, -by * g);
        break;
    }
    case NSEventTypeMouseMoved: case NSEventTypeLeftMouseDragged: case NSEventTypeRightMouseDragged: case NSEventTypeOtherMouseDragged:
        if (rel_on && cmap.valid) {
            NSRect b = cmap.img;
            rel_loc.x = fmin(fmax(rel_loc.x + [e deltaX], NSMinX(b) + 0.5), NSMaxX(b) - 1);
            rel_loc.y = fmin(fmax(rel_loc.y - [e deltaY], NSMinY(b) + 1), NSMaxY(b) - 0.5);
        }
        if ([e timestamp] - tp_last > 0.1) move_post(h, [e deltaX], [e deltaY]);
        ipost(h, WM_MOUSEMOVE, 0, mouse_lparam(w, e));
        confine_cursor(w);
        break;
    case NSEventTypeLeftMouseDown: raw_post(h, 0x1, 0, 0, 0); keystate[1] = 1; y0_di_mouse(12, 0x80); ipost(h, WM_LBUTTONDOWN, 1, mouse_lparam(w, e)); break;
    case NSEventTypeLeftMouseUp: raw_post(h, 0x2, 0, 0, 0); keystate[1] = 0; y0_di_mouse(12, 0); ipost(h, WM_LBUTTONUP, 0, mouse_lparam(w, e)); break;
    case NSEventTypeRightMouseDown: raw_post(h, 0x4, 0, 0, 0); keystate[2] = 1; y0_di_mouse(13, 0x80); ipost(h, WM_RBUTTONDOWN, 2, mouse_lparam(w, e)); break;
    case NSEventTypeRightMouseUp: raw_post(h, 0x8, 0, 0, 0); keystate[2] = 0; y0_di_mouse(13, 0); ipost(h, WM_RBUTTONUP, 0, mouse_lparam(w, e)); break;
    case NSEventTypeOtherMouseDown: case NSEventTypeOtherMouseUp: {
        int down = [e type] == NSEventTypeOtherMouseDown;
        NSInteger b = [e buttonNumber];
        if (b == 3 || b == 4) {
            int x = (int)b - 2;
            raw_post(h, (x == 1 ? 0x40 : 0x100) << (down ? 0 : 1), 0, 0, 0);
            keystate[4 + x] = down;
            y0_di_mouse(12 + (uint32_t)b, down ? 0x80 : 0);
            ipost(h, down ? 0x020B : 0x020C, (uint64_t)x << 16 | (down ? (x == 1 ? 0x20 : 0x40) : 0), mouse_lparam(w, e));
        } else if (b == 2) {
            raw_post(h, down ? 0x10 : 0x20, 0, 0, 0);
            keystate[4] = down;
            y0_di_mouse(14, down ? 0x80 : 0);
            ipost(h, down ? WM_MBUTTONDOWN : WM_MBUTTONUP, down ? 0x10 : 0, mouse_lparam(w, e));
        }
        break;
    }
    case NSEventTypeScrollWheel: {
        int d = wheel_delta(e);
        if (!d) break;
        raw_post(h, 0x400, (uint16_t)(int16_t)d, 0, 0);
        y0_di_mouse(8, d);
        ipost(h, WM_MOUSEWHEEL, (uint64_t)(uint16_t)(int16_t)d << 16, mouse_lparam(w, e));
        break;
    }
    default: break;
    }
}

static void autokeys(void) {
    static int n = -1;
    static double at[64], hold[64];
    static uint8_t vk[64], phase[64];
    static int32_t mdx[64], mdy[64];
    static uint8_t ispos[64];
    static double t0;
    if (n < 0) {
        n = 0;
        const char* e = getenv("Y0_AUTOKEYS");
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        t0 = ts.tv_sec + ts.tv_nsec / 1e9;
        while (e && *e && n < 64) {
            double t, h = 0.15;
            unsigned v;
            int d;
            char axis;
            int px, py;
            if (sscanf(e, "%lf:p%d:%d", &t, &px, &py) == 3) { at[n] = t; vk[n] = 0; ispos[n] = 1; mdx[n] = px; mdy[n] = py; n++; }
            else if (sscanf(e, "%lf:m%c:%d", &t, &axis, &d) == 3) { at[n] = t; vk[n] = 0; mdx[n] = axis == 'x' ? d : 0; mdy[n] = axis == 'y' ? d : 0; n++; }
            else if (sscanf(e, "%lf:%x:%lf", &t, &v, &h) >= 2) { at[n] = t; hold[n] = h; vk[n++] = (uint8_t)v; }
            else break;
            e = strchr(e, ',');
            if (e) e++;
        }
    }
    wnd* w = front_window();
    if (!w) return;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    double now = ts.tv_sec + ts.tv_nsec / 1e9 - t0;
    static const char* keyfile;
    static long keyofs;
    static double nextpoll;
    if (!keyfile) keyfile = getenv("Y0_KEYFILE") ? getenv("Y0_KEYFILE") : "";
    if (*keyfile && now >= nextpoll) {
        nextpoll = now + 0.1;
        FILE* f = fopen(keyfile, "r");
        if (f) {
            char line[64];
            fseek(f, keyofs, SEEK_SET);
            while (fgets(line, sizeof line, f) && strchr(line, '\n')) {
                keyofs = ftell(f);
                if (n == 64) { int k = 0; for (int i = 0; i < n; i++) if (phase[i] < (vk[i] ? 2 : 1)) { at[k] = at[i]; hold[k] = hold[i]; vk[k] = vk[i]; phase[k] = phase[i]; mdx[k] = mdx[i]; mdy[k] = mdy[i]; ispos[k] = ispos[i]; k++; } n = k; }
                if (n == 64) break;
                double h = 0.15;
                unsigned v;
                int d;
                char axis;
                int px, py;
                if (line[0] == 't' && line[1] == ' ') { for (char* q = line + 2; *q && *q != '\n'; q++) post(w->id, WM_CHAR, (uint8_t)*q, 1); fprintf(stderr, "[y0 autokeys] t=%.1f text %s", now, line + 2); }
                else if (sscanf(line, "p %d %d", &px, &py) == 2) { at[n] = now; vk[n] = 0; phase[n] = 0; ispos[n] = 1; mdx[n] = px; mdy[n] = py; n++; }
                else if (sscanf(line, "m%c %d", &axis, &d) == 2) { at[n] = now; vk[n] = 0; phase[n] = 0; ispos[n] = 0; mdx[n] = axis == 'x' ? d : 0; mdy[n] = axis == 'y' ? d : 0; n++; }
                else if (sscanf(line, "%x %lf", &v, &h) >= 1 && v) { at[n] = now; hold[n] = h; vk[n] = (uint8_t)v; phase[n] = 0; ispos[n] = 0; n++; }
            }
            fclose(f);
        }
    }
    if (!n) return;
    for (int i = 0; i < n; i++) {
        if (!vk[i]) {
            if (phase[i] || now < at[i]) continue;
            phase[i] = 2;
            if (ispos[i]) {
                vcur = 1; vcx = mdx[i]; vcy = mdy[i];
                post(w->id, WM_MOUSEMOVE, 0, ((uint64_t)(uint16_t)vcy << 16) | (uint16_t)vcx);
                fprintf(stderr, "[y0 autokeys] t=%.1f cursor %d,%d\n", now, vcx, vcy);
                continue;
            }
            raw_post(w->id, 0, 0, mdx[i], mdy[i]);
            if (mdx[i]) y0_di_mouse(0, mdx[i]);
            if (mdy[i]) y0_di_mouse(4, mdy[i]);
            fprintf(stderr, "[y0 autokeys] t=%.1f mouse %d,%d\n", now, mdx[i], mdy[i]);
            continue;
        }
        int down = phase[i] == 0 && now >= at[i];
        int up = phase[i] == 1 && now >= at[i] + hold[i];
        if (!down && !up) continue;
        phase[i]++;
        if (vk[i] == 1 || vk[i] == 2) {
            int r = vk[i] == 2;
            raw_post(w->id, (r ? 0x4 : 0x1) << (down ? 0 : 1), 0, 0, 0);
            keystate[vk[i]] = (uint8_t)down;
            y0_di_mouse(12 + r, down ? 0x80 : 0);
            post(w->id, r ? (down ? WM_RBUTTONDOWN : WM_RBUTTONUP) : (down ? WM_LBUTTONDOWN : WM_LBUTTONUP), down ? vk[i] : 0, vcur ? ((uint64_t)(uint16_t)vcy << 16) | (uint16_t)vcx : 0);
            fprintf(stderr, "[y0 autokeys] t=%.1f mouse %d %s\n", now, vk[i], down ? "down" : "up");
            continue;
        }
        uint16_t sc = vk_scan(vk[i]);
        keystate[vk[i]] = (uint8_t)down;
        y0_di_key(dik_of(sc), down);
        post(w->id, down ? WM_KEYDOWN : WM_KEYUP, vk[i], key_lparam(sc) | (down ? 0 : 3ull << 30));
        fprintf(stderr, "[y0 autokeys] t=%.1f vk=%02x %s\n", now, vk[i], down ? "down" : "up");
    }
}

static void pump(void) {
    if (!pthread_main_np()) return;
    autokeys();
    update_cmap(front_window());
    @autoreleasepool {
        NSEvent* e;
        while ((e = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate distantPast] inMode:NSDefaultRunLoopMode dequeue:YES])) {
            translate(e);
            int key = [e type] == NSEventTypeKeyDown || [e type] == NSEventTypeKeyUp;
            if (!key) [NSApp sendEvent:e];
        }
    }
}

static void put_rect(uint64_t p, int32_t l, int32_t t, int32_t r, int32_t b) { int32_t v[4] = { l, t, r, b }; memcpy((void*)p, v, 16); }
static NSRect main_screen(void) { app_init(); return [[NSScreen mainScreen] frame]; }
static size_t w16len(const uint16_t* s) { size_t n = 0; while (s && s[n]) n++; return n; }
static uint16_t wup(uint16_t c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
static int w16icmp(const uint16_t* a, const uint16_t* b) {
    for (;; a++, b++) {
        uint16_t x = wup(*a), y = wup(*b);
        if (x != y || !x) return (int)x - (int)y;
    }
}
static void a2w_buf(const char* s, uint16_t* out, int cap) {
    out[0] = 0;
    if (!s) return;
    int n = k32_a2w(s, -1, out, cap);
    if (n <= 0) out[0] = 0;
    out[cap - 1] = 0;
}
static int w2a_len(const uint16_t* s, int n) {
    if (n <= 0) return 0;
    int k = k32_w2a(s, n, NULL, 0);
    return k > 0 ? k : 0;
}
static int is_atom(uint64_t p) { return p && (p >> 16) == 0; }

static uint64_t defproc_thunk(void) {
    static uint64_t t;
    if (!t) t = y0_thunk_for("user32", "DefWindowProcW");
    return t;
}
static wclass* class_slot(void) {
    for (int i = 0; i < CMAX; i++) if (!classes[i].alive) return &classes[i];
    return NULL;
}
static uint16_t class_atom(wclass* k) { return (uint16_t)(0xc000 + (k - classes)); }
static wclass* class_find(uint64_t name, int ansi) {
    if (!name) return NULL;
    if (is_atom(name)) {
        uint32_t i = (uint32_t)name - 0xc000u;
        return i < CMAX && classes[i].alive ? &classes[i] : NULL;
    }
    uint16_t w[256];
    const uint16_t* n = (const uint16_t*)name;
    if (ansi) { a2w_buf((const char*)name, w, 256); n = w; }
    for (int i = 0; i < CMAX; i++) if (classes[i].alive && !w16icmp(classes[i].name, n)) return &classes[i];
    static const char* const sys[] = { "BUTTON", "STATIC", "EDIT", "LISTBOX", "COMBOBOX", "SCROLLBAR", "#32770", "MDICLIENT", "ComboLBox", "Message", "RichEdit20W", "RichEdit20A", "RICHEDIT50W" };
    for (size_t i = 0; i < sizeof sys / sizeof *sys; i++) {
        uint16_t sw[32];
        size_t j = 0;
        for (; sys[i][j]; j++) sw[j] = (uint8_t)sys[i][j];
        sw[j] = 0;
        if (w16icmp(sw, n)) continue;
        wclass* k = class_slot();
        if (!k) return NULL;
        memset(k, 0, sizeof *k);
        memcpy(k->name, sw, (j + 1) * 2);
        k->wndproc = defproc_thunk();
        k->wnd_extra = 32;
        k->alive = 1;
        return k;
    }
    return NULL;
}

static uint64_t register_class(const uint8_t* wc, int ex, int ansi) {
    if (!wc || (ex && *(const uint32_t*)wc != 80)) { SETERR(87); return 0; }
    uint64_t name = *(const uint64_t*)(wc + 64);
    if (!name) { SETERR(87); return 0; }
    uint16_t nw[256];
    if (is_atom(name)) { SETERR(87); return 0; }
    if (ansi) a2w_buf((const char*)name, nw, 256);
    else { size_t n = w16len((const uint16_t*)name); if (n > 255) n = 255; memcpy(nw, (const void*)name, n * 2); nw[n] = 0; }
    for (int i = 0; i < CMAX; i++) if (classes[i].alive && !w16icmp(classes[i].name, nw)) { SETERR(1410); return 0; }
    wclass* k = class_slot();
    if (!k) { SETERR(8); return 0; }
    memset(k, 0, sizeof *k);
    memcpy(k->name, nw, sizeof nw);
    k->style = *(const uint32_t*)(wc + (ex ? 4 : 0));
    k->wndproc = *(const uint64_t*)(wc + 8);
    k->cls_extra = *(const int32_t*)(wc + 16);
    k->wnd_extra = *(const int32_t*)(wc + 20);
    if (k->cls_extra < 0) k->cls_extra = 0;
    if (k->wnd_extra < 0) k->wnd_extra = 0;
    k->hinst = *(const uint64_t*)(wc + 24);
    k->icon = *(const uint64_t*)(wc + 32);
    k->cursor = *(const uint64_t*)(wc + 40);
    k->bg = *(const uint64_t*)(wc + 48);
    k->menu = *(const uint64_t*)(wc + 56);
    k->iconsm = ex ? *(const uint64_t*)(wc + 72) : 0;
    k->extra = calloc(1, (size_t)k->cls_extra + 8);
    k->ansi = ansi;
    k->alive = 1;
    return class_atom(k);
}
static void h_RegisterClassW(y0_ctx* c) { RET(c, register_class((const uint8_t*)c->rcx, 0, 0)); }
static void h_RegisterClassA(y0_ctx* c) { RET(c, register_class((const uint8_t*)c->rcx, 0, 1)); }
static void h_RegisterClassExW(y0_ctx* c) { RET(c, register_class((const uint8_t*)c->rcx, 1, 0)); }
static void h_RegisterClassExA(y0_ctx* c) { RET(c, register_class((const uint8_t*)c->rcx, 1, 1)); }
static void unregister_class(y0_ctx* c, int ansi) {
    wclass* k = class_find(c->rcx, ansi);
    if (!k) { SETERR(1411); RET(c, 0); return; }
    if (k->nwin > 0) { SETERR(1412); RET(c, 0); return; }
    k->alive = 0;
    free(k->extra);
    k->extra = NULL;
    RET(c, 1);
}
static void h_UnregisterClassW(y0_ctx* c) { unregister_class(c, 0); }
static void h_UnregisterClassA(y0_ctx* c) { unregister_class(c, 1); }
static void class_info(y0_ctx* c, int ex, int ansi) {
    wclass* k = class_find(c->rdx, ansi);
    uint8_t* o = (uint8_t*)c->r8;
    if (!k) { SETERR(1411); RET(c, 0); return; }
    if (!o) { SETERR(998); RET(c, 0); return; }
    *(uint32_t*)(o + (ex ? 4 : 0)) = k->style;
    *(uint64_t*)(o + 8) = k->wndproc;
    *(int32_t*)(o + 16) = k->cls_extra;
    *(int32_t*)(o + 20) = k->wnd_extra;
    *(uint64_t*)(o + 24) = c->rcx ? c->rcx : k->hinst;
    *(uint64_t*)(o + 32) = k->icon;
    *(uint64_t*)(o + 40) = k->cursor;
    *(uint64_t*)(o + 48) = k->bg;
    *(uint64_t*)(o + 56) = k->menu;
    *(uint64_t*)(o + 64) = c->rdx;
    if (ex) *(uint64_t*)(o + 72) = k->iconsm;
    RET(c, ex ? class_atom(k) : 1);
}
static void h_GetClassInfoW(y0_ctx* c) { class_info(c, 0, 0); }
static void h_GetClassInfoA(y0_ctx* c) { class_info(c, 0, 1); }
static void h_GetClassInfoExW(y0_ctx* c) { class_info(c, 1, 0); }
static void h_GetClassInfoExA(y0_ctx* c) { class_info(c, 1, 1); }

static int put_str(const uint16_t* s, void* out, int cap, int ansi) {
    if (!out || cap <= 0) return 0;
    int n = (int)w16len(s);
    if (ansi) {
        char* a = malloc((size_t)n * 2 + 2);
        int k = k32_w2a(s, n + 1, a, n * 2 + 2);
        int l = k > 0 ? k - 1 : 0;
        if (l > cap - 1) l = cap - 1;
        memcpy(out, a, (size_t)l);
        ((char*)out)[l] = 0;
        free(a);
        return l;
    }
    if (n > cap - 1) n = cap - 1;
    memcpy(out, s, (size_t)n * 2);
    ((uint16_t*)out)[n] = 0;
    return n;
}
static void class_name(y0_ctx* c, int ansi) {
    wnd* w = wget(c->rcx);
    if (!w) { SETERR(1400); RET(c, 0); return; }
    static const uint16_t none[1] = { 0 };
    RET(c, put_str(w->cls ? w->cls->name : none, (void*)c->rdx, (int)c->r8, ansi));
}
static void h_GetClassNameW(y0_ctx* c) { class_name(c, 0); }
static void h_GetClassNameA(y0_ctx* c) { class_name(c, 1); }
static uint64_t class_long(wclass* k, int32_t i, uint64_t set, int do_set, int sz) {
    uint64_t* f = NULL;
    uint64_t v = 0;
    switch (i) {
    case -24: f = &k->wndproc; break;
    case -12: f = &k->cursor; break;
    case -14: f = &k->icon; break;
    case -34: f = &k->iconsm; break;
    case -10: f = &k->bg; break;
    case -16: f = &k->hinst; break;
    case -8: f = &k->menu; break;
    case -26: v = k->style; if (do_set) k->style = (uint32_t)set; return v;
    case -32: return class_atom(k);
    case -18: return (uint64_t)k->wnd_extra;
    case -20: return (uint64_t)k->cls_extra;
    default:
        if (i < 0 || i + sz > k->cls_extra) { SETERR(1413); return 0; }
        memcpy(&v, k->extra + i, (size_t)sz);
        if (do_set) memcpy(k->extra + i, &set, (size_t)sz);
        return v;
    }
    v = *f;
    if (do_set) *f = set;
    return v;
}
static void h_GetClassLongPtrW(y0_ctx* c) { wnd* w = wget(c->rcx); if (!w || !w->cls) { SETERR(1400); RET(c, 0); return; } RET(c, class_long(w->cls, (int32_t)c->rdx, 0, 0, 8)); }
static void h_GetClassLongPtrA(y0_ctx* c) { h_GetClassLongPtrW(c); }
static void h_GetClassLongW(y0_ctx* c) { wnd* w = wget(c->rcx); if (!w || !w->cls) { SETERR(1400); RET(c, 0); return; } RET(c, (uint32_t)class_long(w->cls, (int32_t)c->rdx, 0, 0, 4)); }
static void h_GetClassLongA(y0_ctx* c) { h_GetClassLongW(c); }
static void h_SetClassLongPtrW(y0_ctx* c) { wnd* w = wget(c->rcx); if (!w || !w->cls) { SETERR(1400); RET(c, 0); return; } RET(c, class_long(w->cls, (int32_t)c->rdx, c->r8, 1, 8)); }
static void h_SetClassLongPtrA(y0_ctx* c) { h_SetClassLongPtrW(c); }
static void h_SetClassLongW(y0_ctx* c) { wnd* w = wget(c->rcx); if (!w || !w->cls) { SETERR(1400); RET(c, 0); return; } RET(c, (uint32_t)class_long(w->cls, (int32_t)c->rdx, (uint32_t)c->r8, 1, 4)); }
static void h_SetClassLongA(y0_ctx* c) { h_SetClassLongW(c); }

static void title_set(wnd* w, const void* s, int ansi) {
    if (!s) { w->title[0] = 0; }
    else if (ansi) a2w_buf((const char*)s, w->title, 256);
    else { size_t n = w16len((const uint16_t*)s); if (n > 255) n = 255; memcpy(w->title, s, n * 2); w->title[n] = 0; }
    if (!w->ns) return;
    NSWindow* ns = w->ns;
    NSString* t = [NSString stringWithCharacters:w->title length:w16len(w->title)];
    if (pthread_main_np()) [ns setTitle:t]; else dispatch_async(dispatch_get_main_queue(), ^{ [ns setTitle:t]; });
}
static int title_len(wnd* w, int ansi) {
    int n = (int)w16len(w->title);
    return ansi ? w2a_len(w->title, n) : n;
}

static uint64_t send_conv(y0_ctx* c, wnd* w, uint32_t msg, uint64_t wp, uint64_t lp, int ansi) {
    if (!w || !w->wndproc) return 0;
    if (w->ansi == ansi) return wsend(c, w, msg, wp, lp);
    if (msg == 0xc && lp) {
        if (ansi) {
            uint16_t* t = malloc(strlen((const char*)lp) * 2 + 2);
            k32_a2w((const char*)lp, -1, t, (int)strlen((const char*)lp) + 1);
            uint64_t r = wsend(c, w, msg, wp, (uint64_t)t);
            free(t);
            return r;
        }
        int n = (int)w16len((const uint16_t*)lp);
        char* t = malloc((size_t)n * 2 + 2);
        if (k32_w2a((const uint16_t*)lp, n + 1, t, n * 2 + 2) <= 0) t[0] = 0;
        uint64_t r = wsend(c, w, msg, wp, (uint64_t)t);
        free(t);
        return r;
    }
    if (msg == 0xd && lp && wp) {
        int cap = (int)wp;
        if (ansi) {
            uint16_t* t = calloc((size_t)cap + 1, 2);
            wsend(c, w, msg, (uint64_t)cap + 1, (uint64_t)t);
            int r = put_str(t, (void*)lp, cap, 1);
            free(t);
            return (uint64_t)r;
        }
        char* t = calloc((size_t)cap * 2 + 2, 1);
        wsend(c, w, msg, (uint64_t)cap * 2 + 1, (uint64_t)t);
        uint16_t* u = calloc((size_t)cap * 2 + 2, 2);
        a2w_buf(t, u, cap * 2 + 2);
        int r = put_str(u, (void*)lp, cap, 0);
        free(t);
        free(u);
        return (uint64_t)r;
    }
    return wsend(c, w, msg, wp, lp);
}

typedef struct { uint64_t hwnd, id, proc; double period, due; int alive; } utimer;
static utimer timers[128];
static uint64_t next_timer_id = 0x7fe0;
static pthread_mutex_t tlk = PTHREAD_MUTEX_INITIALIZER;

static void drop_window_msgs(uint64_t h) {
    pthread_mutex_lock(&qlk);
    int o = 0;
    for (int i = 0; i < qn; i++) if (queue[i].hwnd != h) queue[o++] = queue[i];
    qn = o;
    pthread_mutex_unlock(&qlk);
}
static void drop_timers(uint64_t h) {
    pthread_mutex_lock(&tlk);
    for (int i = 0; i < 128; i++) if (timers[i].alive && timers[i].hwnd == h) timers[i].alive = 0;
    pthread_mutex_unlock(&tlk);
}

static void destroy_rec(y0_ctx* c, wnd* w) {
    if (w->visible) { w->visible = 0; deactivate(c, w); if (w->ns) [w->ns orderOut:nil]; }
    if (active_hwnd == w->id) active_hwnd = 0;
    wsend(c, w, WM_DESTROY, 0, 0);
    for (int i = 0; i < WMAX; i++) {
        wnd* k = wins[i];
        if (k && k->alive && k != w && (k->parent == w->id || k->owner == w->id)) destroy_rec(c, k);
    }
    wsend(c, w, 0x82, 0, 0);
    drop_timers(w->id);
    drop_window_msgs(w->id);
    if (w->ns) [w->ns close];
    w->alive = 0;
    if (w->cls) w->cls->nwin--;
}
static int destroy_window(y0_ctx* c, uint64_t h) {
    wnd* w = wget(h);
    if (!w) { SETERR(1400); return 0; }
    destroy_rec(c, w);
    return 1;
}
static void h_DestroyWindow(y0_ctx* c) { RET(c, destroy_window(c, c->rcx)); }

static void create_window(y0_ctx* c, int ansi) {
    app_init();
    uint32_t ex = (uint32_t)c->rcx, style = (uint32_t)c->r9;
    uint64_t cls = c->rdx, title = c->r8;
    int32_t x = (int32_t)ARG(c, 4), y = (int32_t)ARG(c, 5), w = (int32_t)ARG(c, 6), h = (int32_t)ARG(c, 7);
    uint64_t parent = ARG(c, 8), menu = ARG(c, 9), hinst = ARG(c, 10), lpparam = ARG(c, 11);
    wclass* k = class_find(cls, ansi);
    if (!k) { SETERR(1407); RET(c, 0); return; }
    int child = (style & 0x40000000) != 0;
    if (child && !wget(parent)) { SETERR(1406); RET(c, 0); return; }
    if ((style & 0xc0000000) != 0x40000000) {
        style |= 0x04000000;
        if (!(style & 0x80000000)) style |= 0xc00000;
    }
    if ((ex & 1) || (style & 0x40000) || (style & 0x400000)) ex |= 0x100;
    else ex &= ~0x100u;
    int slot = -1;
    for (int i = 0; i < WMAX; i++) if (!wins[i]) { slot = i; break; }
    if (slot < 0) for (int i = 0; i < WMAX; i++) if (!wins[i]->alive) { slot = i; break; }
    if (slot < 0) { SETERR(1400); RET(c, 0); return; }
    wnd* o = calloc(1, sizeof *o);
    o->id = 0x10000 + (uint64_t)slot;
    o->cls = k;
    o->wndproc = k->wndproc;
    o->ansi = k->ansi;
    o->extra = calloc(1, (size_t)k->wnd_extra + 8);
    o->style = (int32_t)style;
    o->exstyle = (int32_t)ex;
    o->hinst = hinst;
    o->parent = child ? parent : 0;
    o->owner = !child && parent != (uint64_t)-3 ? parent : 0;
    o->menu_id = menu;
    k32_thread* self = k32_self();
    o->tid = self ? self->tid : 0;
    if (x == (int32_t)0x80000000) { x = 100; y = 100; }
    int32_t l, t, r, b;
    frame_insets(style, ex, 0, &l, &t, &r, &b);
    if (child) l = t = r = b = 0;
    if (w == (int32_t)0x80000000) { w = 1280 + l + r; h = 720 + t + b; }
    o->x = x; o->y = y;
    o->w = w - l - r; o->h = h - t - b;
    if (o->w < 0) o->w = 0;
    if (o->h < 0) o->h = 0;
    o->alive = 1;
    k->nwin++;
    wins[slot] = o;
    if (!child && parent != (uint64_t)-3) {
        int32_t cw = o->w > 0 ? o->w : 1, ch = o->h > 0 ? o->h : 1;
        NSRect vis = [[NSScreen mainScreen] visibleFrame];
        CGFloat fit = fmin(1.0, fmin((vis.size.width) / cw, (vis.size.height - 28) / ch));
        NSRect rr = NSMakeRect(vis.origin.x, vis.origin.y, floor(cw * fit), floor(ch * fit));
        o->ns = [[NSWindow alloc] initWithContentRect:rr styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable
                                              backing:NSBackingStoreBuffered defer:NO];
        o->ns.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary;
        o->ns.backgroundColor = [NSColor blackColor];
        o->view = [[Y0View alloc] initWithFrame:rr];
        o->view.wantsLayer = YES;
        o->view.allowedTouchTypes = NSTouchTypeMaskIndirect;
        [o->ns setContentView:o->view];
        o->ns.acceptsMouseMovedEvents = YES;
        Y0WinDelegate* d = [Y0WinDelegate new];
        d.hwnd = o->id;
        o->ns.delegate = d;
        o->ns.releasedWhenClosed = NO;
    }
    fprintf(stderr, "[y0 win] CreateWindowEx%c -> %llx %dx%d style %x ex %x\n", ansi ? 'A' : 'W', (unsigned long long)o->id, w, h, (unsigned)style, (unsigned)ex);
    uint16_t tw[256], cw16[256];
    char ta[512], ca[512];
    uint64_t tname = title, cname = cls;
    if (ansi != o->ansi) {
        if (ansi) {
            if (title) { a2w_buf((const char*)title, tw, 256); tname = (uint64_t)tw; }
            if (!is_atom(cls)) { a2w_buf((const char*)cls, cw16, 256); cname = (uint64_t)cw16; }
        } else {
            if (title) { put_str((const uint16_t*)title, ta, sizeof ta, 1); tname = (uint64_t)ta; }
            if (!is_atom(cls)) { put_str((const uint16_t*)cls, ca, sizeof ca, 1); cname = (uint64_t)ca; }
        }
    }
    uint8_t cs[80] = { 0 };
    memcpy(cs, &lpparam, 8);
    memcpy(cs + 8, &hinst, 8);
    memcpy(cs + 16, &menu, 8);
    memcpy(cs + 24, &parent, 8);
    int32_t geo[4] = { h, w, y, x };
    memcpy(cs + 32, geo, 16);
    memcpy(cs + 48, &style, 4);
    memcpy(cs + 56, &tname, 8);
    memcpy(cs + 64, &cname, 8);
    memcpy(cs + 72, &ex, 4);
    if (!child) {
        int32_t mm[10] = { 0, 0, 0, 0, 0, 0, 136, 39, 0x7fff, 0x7fff };
        NSRect s = [[NSScreen mainScreen] frame];
        mm[2] = (int32_t)s.size.width + 16; mm[3] = (int32_t)s.size.height + 16; mm[4] = -8; mm[5] = -8;
        wsend(c, o, 0x24, 0, (uint64_t)mm);
    }
    if (!wsend(c, o, WM_NCCREATE, 0, (uint64_t)cs)) {
        destroy_rec(c, o);
        RET(c, 0);
        return;
    }
    int32_t ncr[4] = { x, y, x + w, y + h };
    wsend(c, o, 0x83, 0, (uint64_t)ncr);
    if ((int64_t)wsend(c, o, WM_CREATE, 0, (uint64_t)cs) == -1) {
        destroy_rec(c, o);
        RET(c, 0);
        return;
    }
    if (!o->alive) { RET(c, 0); return; }
    send_pos(c, o, WM_WINDOWPOSCHANGING, 0x14);
    send_pos(c, o, WM_WINDOWPOSCHANGED, 0x14);
    if (style & 0xC0000000u) send_size_move(c, o);
    else o->need_size = 1;
    if (style & 0x10000000) show_window(c, o, 5);
    RET(c, o->id);
}
static void h_CreateWindowExW(y0_ctx* c) { create_window(c, 0); }
static void h_CreateWindowExA(y0_ctx* c) { create_window(c, 1); }

static void h_ShowWindow(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    int was = w && w->visible;
    if (w) show_window(c, w, (int)(uint32_t)c->rdx);
    RET(c, was);
}
static void h_ShowWindowAsync(y0_ctx* c) { h_ShowWindow(c); }
static void h_UpdateWindow(y0_ctx* c) { RET(c, wget(c->rcx) != NULL); }
static void h_IsWindow(y0_ctx* c) { RET(c, wget(c->rcx) != NULL); }
static void h_IsWindowVisible(y0_ctx* c) { wnd* w = wget(c->rcx); RET(c, w && w->visible); }
static void h_IsWindowUnicode(y0_ctx* c) { wnd* w = wget(c->rcx); RET(c, w && !w->ansi); }
static void h_IsWindowEnabled(y0_ctx* c) { wnd* w = wget(c->rcx); RET(c, w && !(w->style & 0x08000000)); }
static void h_EnableWindow(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (!w) { RET(c, 0); return; }
    int was = (w->style & 0x08000000) != 0;
    if (c->rdx) w->style &= ~0x08000000; else w->style |= 0x08000000;
    RET(c, was);
}
static void h_IsIconic(y0_ctx* c) { wnd* w = wget(c->rcx); RET(c, w && (w->style & 0x20000000)); }
static void h_IsZoomed(y0_ctx* c) { wnd* w = wget(c->rcx); RET(c, w && (w->style & 0x01000000)); }
static int is_descendant(uint64_t h, uint64_t of) {
    for (wnd* w = wget(h); w; w = wget(w->parent)) if (w->parent == of) return 1;
    return 0;
}
static void h_IsChild(y0_ctx* c) { RET(c, is_descendant(c->rdx, c->rcx)); }

static int msg_match(const MSG* m, uint64_t hwnd, uint32_t lo, uint32_t hi) {
    if (hwnd == (uint64_t)-1 || hwnd == 0xffffffffull) { if (m->hwnd) return 0; }
    else if (hwnd && m->hwnd != hwnd && !is_descendant(m->hwnd, hwnd)) return 0;
    if ((lo || hi) && (m->msg < lo || m->msg > hi)) return 0;
    return 1;
}
static int timer_msg(MSG* out, uint64_t hwnd, uint32_t lo, uint32_t hi, int remove) {
    if ((lo || hi) && (0x113 < lo || 0x113 > hi)) return 0;
    double now = CACurrentMediaTime();
    pthread_mutex_lock(&tlk);
    for (int i = 0; i < 128; i++) {
        utimer* t = &timers[i];
        if (!t->alive || t->due > now) continue;
        MSG m = { t->hwnd, 0x113, 0, t->id, t->proc, now_ms(), 0, 0, 0 };
        if (!msg_match(&m, hwnd, lo, hi)) continue;
        *out = m;
        if (remove) t->due = now + t->period;
        pthread_mutex_unlock(&tlk);
        return 1;
    }
    pthread_mutex_unlock(&tlk);
    return 0;
}
static double next_timer_due(void) {
    double d = 1e30;
    pthread_mutex_lock(&tlk);
    for (int i = 0; i < 128; i++) if (timers[i].alive && timers[i].due < d) d = timers[i].due;
    pthread_mutex_unlock(&tlk);
    return d;
}
static int take(MSG* out, uint64_t hwnd, uint32_t lo, uint32_t hi, int remove) {
    pthread_mutex_lock(&qlk);
    for (int i = 0; i < qn; i++) {
        if (!msg_match(&queue[i], hwnd, lo, hi)) continue;
        *out = queue[i];
        if (remove) { memmove(&queue[i], &queue[i + 1], (size_t)(qn - i - 1) * sizeof *queue); qn--; }
        pthread_mutex_unlock(&qlk);
        return 1;
    }
    pthread_mutex_unlock(&qlk);
    if (timer_msg(out, hwnd, lo, hi, remove)) return 1;
    if (quit_posted && (!hwnd) && (!(lo || hi) || (lo <= WM_QUIT && WM_QUIT <= hi))) {
        memset(out, 0, sizeof *out);
        out->msg = WM_QUIT;
        out->wparam = quit_code;
        out->time = now_ms();
        if (remove) quit_posted = 0;
        return 1;
    }
    return 0;
}
static void h_PeekMessageW(y0_ctx* c) {
    pump_ctx = c;
    pump();
    MSG* out = (MSG*)c->rcx;
    MSG m;
    if (!take(&m, c->rdx, (uint32_t)c->r8, (uint32_t)c->r9, (uint32_t)ARG(c, 4) & 1)) { RET(c, 0); return; }
    *out = m;
    RET(c, 1);
}
static void h_PeekMessageA(y0_ctx* c) { h_PeekMessageW(c); }
static void wait_for_input(double max_s) {
    double due = next_timer_due() - CACurrentMediaTime();
    if (due < max_s) max_s = due;
    if (max_s < 0.0005) return;
    if (pthread_main_np()) {
        @autoreleasepool {
            NSEvent* e = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:max_s] inMode:NSDefaultRunLoopMode dequeue:YES];
            if (e) {
                translate(e);
                int key = [e type] == NSEventTypeKeyDown || [e type] == NSEventTypeKeyUp;
                if (!key) [NSApp sendEvent:e];
            }
        }
    } else usleep((useconds_t)(max_s * 1e6 < 2000 ? max_s * 1e6 : 2000));
}
static void get_message(y0_ctx* c) {
    uint64_t hwnd = c->rdx;
    if (hwnd && hwnd != (uint64_t)-1 && !wget(hwnd)) { SETERR(1400); RET(c, (uint64_t)-1); return; }
    MSG* out = (MSG*)c->rcx;
    MSG m;
    for (;;) {
        pump_ctx = c;
        pump();
        if (take(&m, hwnd, (uint32_t)c->r8, (uint32_t)c->r9, 1)) break;
        wait_for_input(0.01);
    }
    *out = m;
    RET(c, m.msg != WM_QUIT);
}
static void h_GetMessageW(y0_ctx* c) { get_message(c); }
static void h_GetMessageA(y0_ctx* c) { get_message(c); }
static void h_WaitMessage(y0_ctx* c) {
    MSG m;
    for (;;) {
        pump_ctx = c;
        pump();
        if (take(&m, 0, 0, 0, 0)) break;
        wait_for_input(0.01);
    }
    RET(c, 1);
}
static void h_GetQueueStatus(y0_ctx* c) {
    pthread_mutex_lock(&qlk);
    int n = qn;
    pthread_mutex_unlock(&qlk);
    uint32_t f = n ? 8 : 0;
    MSG m;
    if (timer_msg(&m, 0, 0, 0, 0)) f |= 0x10;
    RET(c, (f << 16 | f) & ((uint32_t)c->rcx << 16 | 0xffff));
}
static void h_GetInputState(y0_ctx* c) { RET(c, 0); }
static void msg_wait(y0_ctx* c, uint32_t n, const uint64_t* hs, int all, uint32_t ms, int alertable) {
    double end = ms == 0xffffffffu ? 1e30 : CACurrentMediaTime() + ms / 1000.0;
    for (;;) {
        pump_ctx = c;
        pump();
        MSG m;
        if (take(&m, 0, 0, 0, 0)) { RET(c, n); return; }
        if (n) {
            uint32_t r = k32_wait((int)n, hs, all, 0, alertable);
            if (r != 0x102) { RET(c, r); return; }
        }
        double left = end - CACurrentMediaTime();
        if (left <= 0) { RET(c, 0x102); return; }
        if (n) {
            uint32_t slice = left < 0.005 ? (uint32_t)(left * 1000) + 1 : 5;
            uint32_t r = k32_wait((int)n, hs, all, slice, alertable);
            if (r != 0x102) { RET(c, r); return; }
        } else wait_for_input(left < 0.005 ? left : 0.005);
    }
}
static void h_MsgWaitForMultipleObjects(y0_ctx* c) { msg_wait(c, (uint32_t)c->rcx, (const uint64_t*)c->rdx, (int)(uint32_t)c->r8, (uint32_t)c->r9, 0); }
static void h_MsgWaitForMultipleObjectsEx(y0_ctx* c) { uint32_t fl = (uint32_t)ARG(c, 4); msg_wait(c, (uint32_t)c->rcx, (const uint64_t*)c->rdx, (fl & 1) != 0, (uint32_t)c->r8, (fl & 2) != 0); }
static void h_TranslateMessage(y0_ctx* c) { RET(c, 0); }
static void dispatch_msg(y0_ctx* c, int ansi) {
    MSG* m = (MSG*)c->rcx;
    if (m->msg == 0x113 && m->lparam) {
        uint64_t a[4] = { m->hwnd, 0x113, m->wparam, now_ms() };
        y0_guest_call(c, m->lparam, 4, a);
        RET(c, 0);
        return;
    }
    RET(c, send_conv(c, wget(m->hwnd), m->msg, m->wparam, m->lparam, ansi));
}
static void h_DispatchMessageW(y0_ctx* c) { dispatch_msg(c, 0); }
static void h_DispatchMessageA(y0_ctx* c) { dispatch_msg(c, 1); }
static void post_msg(y0_ctx* c) {
    uint64_t h = c->rcx;
    if (h && h != 0xffff && !wget(h)) { SETERR(1400); RET(c, 0); return; }
    if (h == 0xffff) { for (int i = 0; i < WMAX; i++) if (wins[i] && wins[i]->alive && !wins[i]->parent) post(wins[i]->id, (uint32_t)c->rdx, c->r8, c->r9); RET(c, 1); return; }
    post(h, (uint32_t)c->rdx, c->r8, c->r9);
    RET(c, 1);
}
static void h_PostMessageW(y0_ctx* c) { post_msg(c); }
static void h_PostMessageA(y0_ctx* c) { post_msg(c); }
static void h_PostThreadMessageW(y0_ctx* c) { post(0, (uint32_t)c->rdx, c->r8, c->r9); RET(c, 1); }
static void h_PostThreadMessageA(y0_ctx* c) { h_PostThreadMessageW(c); }
static void h_SendMessageW(y0_ctx* c) { RET(c, send_conv(c, wget(c->rcx), (uint32_t)c->rdx, c->r8, c->r9, 0)); }
static void h_SendMessageA(y0_ctx* c) { RET(c, send_conv(c, wget(c->rcx), (uint32_t)c->rdx, c->r8, c->r9, 1)); }
static void send_timeout(y0_ctx* c, int ansi) {
    wnd* w = wget(c->rcx);
    if (!w) { SETERR(1400); RET(c, 0); return; }
    uint64_t r = send_conv(c, w, (uint32_t)c->rdx, c->r8, c->r9, ansi);
    if (ARG(c, 6)) *(uint64_t*)ARG(c, 6) = r;
    RET(c, 1);
}
static void h_SendMessageTimeoutW(y0_ctx* c) { send_timeout(c, 0); }
static void h_SendMessageTimeoutA(y0_ctx* c) { send_timeout(c, 1); }
static void h_SendNotifyMessageW(y0_ctx* c) { send_conv(c, wget(c->rcx), (uint32_t)c->rdx, c->r8, c->r9, 0); RET(c, 1); }
static void h_SendNotifyMessageA(y0_ctx* c) { send_conv(c, wget(c->rcx), (uint32_t)c->rdx, c->r8, c->r9, 1); RET(c, 1); }
static void h_PostQuitMessage(y0_ctx* c) { quit_posted = 1; quit_code = (uint32_t)c->rcx; }
static void h_GetMessageTime(y0_ctx* c) { RET(c, now_ms()); }
static void h_GetMessagePos(y0_ctx* c) { RET(c, 0); }
static void h_GetMessageExtraInfo(y0_ctx* c) { RET(c, 0); }
static void h_InSendMessage(y0_ctx* c) { RET(c, 0); }
static void h_ReplyMessage(y0_ctx* c) { RET(c, 0); }
static void call_proc(y0_ctx* c) {
    if (!c->rcx) { RET(c, 0); return; }
    uint64_t a[4] = { c->rdx, c->r8, c->r9, ARG(c, 4) };
    RET(c, y0_guest_call(c, c->rcx, 4, a));
}
static void h_CallWindowProcW(y0_ctx* c) { call_proc(c); }
static void h_CallWindowProcA(y0_ctx* c) { call_proc(c); }

static void h_SetTimer(y0_ctx* c) {
    uint64_t h = c->rcx, id = c->rdx, proc = c->r9;
    uint32_t ms = (uint32_t)c->r8;
    if (h && !wget(h)) { SETERR(1400); RET(c, 0); return; }
    if (ms < 10) ms = 10;
    if (ms > 0x7fffffff) ms = 0x7fffffff;
    pthread_mutex_lock(&tlk);
    utimer* t = NULL;
    for (int i = 0; i < 128; i++) if (timers[i].alive && timers[i].hwnd == h && timers[i].id == id && (h || id)) { t = &timers[i]; break; }
    if (!t) for (int i = 0; i < 128; i++) if (!timers[i].alive) { t = &timers[i]; t->hwnd = h; t->id = h ? id : ++next_timer_id; break; }
    if (!t) { pthread_mutex_unlock(&tlk); SETERR(8); RET(c, 0); return; }
    t->proc = proc;
    t->period = ms / 1000.0;
    t->due = CACurrentMediaTime() + t->period;
    t->alive = 1;
    uint64_t r = h ? (t->id ? t->id : 1) : t->id;
    pthread_mutex_unlock(&tlk);
    RET(c, r);
}
static void h_KillTimer(y0_ctx* c) {
    int ok = 0;
    pthread_mutex_lock(&tlk);
    for (int i = 0; i < 128; i++) if (timers[i].alive && timers[i].hwnd == c->rcx && timers[i].id == c->rdx) { timers[i].alive = 0; ok = 1; }
    pthread_mutex_unlock(&tlk);
    if (!ok) SETERR(1402);
    RET(c, ok);
}

static uint64_t win_imc_h(uint64_t h) {
    wnd* w = wget(h);
    if (!w) return 0;
    pthread_mutex_lock(&ime_m);
    uint64_t r = win_imc(w);
    pthread_mutex_unlock(&ime_m);
    return r;
}
static uint64_t defproc(y0_ctx* c, uint64_t h, uint32_t msg, uint64_t wp, uint64_t lp, int ansi) {
    wnd* w = wget(h);
    switch (msg) {
    case WM_NCCREATE:
        if (w && lp) { uint64_t n = *(const uint64_t*)(lp + 56); if (n && !is_atom(n)) title_set(w, (const void*)n, ansi); }
        return 1;
    case 0xc: if (w) title_set(w, (const void*)lp, ansi); return 1;
    case 0xd: return w ? (uint64_t)put_str(w->title, (void*)lp, (int)wp, ansi) : 0;
    case 0xe: return w ? (uint64_t)title_len(w, ansi) : 0;
    case WM_CLOSE: destroy_window(c, h); return 0;
    case 0x112: if ((wp & 0xfff0) == 0xf060 && w) send_conv(c, w, WM_CLOSE, 0, 0, ansi); return 0;
    case WM_SYSKEYDOWN: if (wp == 0x73 && (lp & (1u << 29)) && w) send_conv(c, w, 0x112, 0xf060, 0, ansi); return 0;
    case 0x84: return 1;
    case 0x14: return 1;
    case 0x86: return 1;
    case 0x21: return 1;
    case 0x11: case 0x13: return 1;
    case 0x10F:
        if (lp & 0x800) {
            uint16_t r[512];
            int n = (int)ime_get_str(win_imc_h(h), 0x800, r, sizeof r, 0) / 2;
            for (int i = 0; i < n; i++) post(h, 0x286, r[i], 1);
        }
        return 0;
    case 0x286: post(h, WM_CHAR, wp, lp); return 0;
    }
    return 0;
}
static void h_DefWindowProcW(y0_ctx* c) { RET(c, defproc(c, c->rcx, (uint32_t)c->rdx, c->r8, c->r9, 0)); }
static void h_DefWindowProcA(y0_ctx* c) { RET(c, defproc(c, c->rcx, (uint32_t)c->rdx, c->r8, c->r9, 1)); }
static void h_DefDlgProcW(y0_ctx* c) { h_DefWindowProcW(c); }
static void h_DefDlgProcA(y0_ctx* c) { h_DefWindowProcA(c); }

static uint64_t wlong(y0_ctx* c, int sz, int set, int ansi) {
    wnd* w = wget(c->rcx);
    int32_t idx = (int32_t)c->rdx;
    uint64_t v = set ? (sz == 4 ? (uint64_t)(int64_t)(int32_t)c->r8 : c->r8) : 0;
    if (!w) { SETERR(1400); return 0; }
    uint64_t old = 0;
    if (idx >= 0) {
        if (idx + sz > (w->cls ? w->cls->wnd_extra : 0)) { SETERR(1413); return 0; }
        memcpy(&old, w->extra + idx, (size_t)sz);
        if (sz == 4) old = (uint64_t)(int64_t)(int32_t)old;
        if (set) memcpy(w->extra + idx, &v, (size_t)sz);
        return old;
    }
    switch (idx) {
    case -21: old = w->userdata; if (set) w->userdata = v; break;
    case -4: old = w->wndproc; if (set) { w->wndproc = v; w->ansi = ansi; } break;
    case -16: old = (uint32_t)w->style; if (set) w->style = (int32_t)v; break;
    case -20: old = (uint32_t)w->exstyle; if (set) w->exstyle = (int32_t)v; break;
    case -6: old = w->hinst; if (set) w->hinst = v; break;
    case -8: old = (w->style & 0x40000000) ? w->parent : w->owner; if (set) { if (w->style & 0x40000000) w->parent = v; else w->owner = v; } break;
    case -12: old = w->menu_id; if (set) w->menu_id = v; break;
    default: SETERR(1413); return 0;
    }
    return old;
}
static void h_GetWindowLongPtrW(y0_ctx* c) { RET(c, wlong(c, 8, 0, 0)); }
static void h_GetWindowLongPtrA(y0_ctx* c) { RET(c, wlong(c, 8, 0, 1)); }
static void h_SetWindowLongPtrW(y0_ctx* c) { RET(c, wlong(c, 8, 1, 0)); }
static void h_SetWindowLongPtrA(y0_ctx* c) { RET(c, wlong(c, 8, 1, 1)); }
static void h_GetWindowLongW(y0_ctx* c) { RET(c, (uint32_t)wlong(c, 4, 0, 0)); }
static void h_GetWindowLongA(y0_ctx* c) { RET(c, (uint32_t)wlong(c, 4, 0, 1)); }
static void h_SetWindowLongW(y0_ctx* c) { RET(c, (uint32_t)wlong(c, 4, 1, 0)); }
static void h_SetWindowLongA(y0_ctx* c) { RET(c, (uint32_t)wlong(c, 4, 1, 1)); }
static void h_GetWindowWord(y0_ctx* c) { RET(c, (uint16_t)wlong(c, 2, 0, 0)); }
static void h_SetWindowWord(y0_ctx* c) { RET(c, (uint16_t)wlong(c, 2, 1, 0)); }

static void set_text(y0_ctx* c, int ansi) {
    wnd* w = wget(c->rcx);
    if (!w) { SETERR(1400); RET(c, 0); return; }
    RET(c, send_conv(c, w, 0xc, 0, c->rdx, ansi) != 0);
}
static void h_SetWindowTextW(y0_ctx* c) { set_text(c, 0); }
static void h_SetWindowTextA(y0_ctx* c) { set_text(c, 1); }
static void get_text(y0_ctx* c, int ansi) {
    wnd* w = wget(c->rcx);
    if (!w) { SETERR(1400); RET(c, 0); return; }
    if ((int32_t)c->r8 <= 0 || !c->rdx) { RET(c, 0); return; }
    if (ansi) *(char*)c->rdx = 0; else *(uint16_t*)c->rdx = 0;
    RET(c, (uint32_t)send_conv(c, w, 0xd, (uint32_t)c->r8, c->rdx, ansi));
}
static void h_GetWindowTextW(y0_ctx* c) { get_text(c, 0); }
static void h_GetWindowTextA(y0_ctx* c) { get_text(c, 1); }
static void h_GetWindowTextLengthW(y0_ctx* c) { wnd* w = wget(c->rcx); if (!w) { SETERR(1400); RET(c, 0); return; } RET(c, (uint32_t)send_conv(c, w, 0xe, 0, 0, 0)); }
static void h_GetWindowTextLengthA(y0_ctx* c) { wnd* w = wget(c->rcx); if (!w) { SETERR(1400); RET(c, 0); return; } RET(c, (uint32_t)send_conv(c, w, 0xe, 0, 0, 1)); }
static void h_InternalGetWindowText(y0_ctx* c) { wnd* w = wget(c->rcx); RET(c, w ? put_str(w->title, (void*)c->rdx, (int)c->r8, 0) : 0); }

static int prop_find(wnd* w, uint64_t name, int ansi) {
    uint16_t nw[64];
    if (!is_atom(name)) {
        if (ansi) a2w_buf((const char*)name, nw, 64);
        else { size_t n = w16len((const uint16_t*)name); if (n > 63) n = 63; memcpy(nw, (const void*)name, n * 2); nw[n] = 0; }
    }
    for (int i = 0; i < w->nprops; i++) {
        if (is_atom(name) ? w->props[i].atom == name : (!w->props[i].atom && !w16icmp(w->props[i].name, nw))) return i;
    }
    return -1;
}
static void set_prop(y0_ctx* c, int ansi) {
    wnd* w = wget(c->rcx);
    if (!w || !c->rdx) { SETERR(1400); RET(c, 0); return; }
    int i = prop_find(w, c->rdx, ansi);
    if (i < 0) {
        if (w->nprops == 16) { SETERR(8); RET(c, 0); return; }
        i = w->nprops++;
        memset(&w->props[i], 0, sizeof w->props[i]);
        if (is_atom(c->rdx)) w->props[i].atom = c->rdx;
        else if (ansi) a2w_buf((const char*)c->rdx, w->props[i].name, 64);
        else { size_t n = w16len((const uint16_t*)c->rdx); if (n > 63) n = 63; memcpy(w->props[i].name, (const void*)c->rdx, n * 2); }
    }
    w->props[i].val = c->r8;
    RET(c, 1);
}
static void get_prop(y0_ctx* c, int ansi, int remove) {
    wnd* w = wget(c->rcx);
    if (!w || !c->rdx) { RET(c, 0); return; }
    int i = prop_find(w, c->rdx, ansi);
    if (i < 0) { RET(c, 0); return; }
    uint64_t v = w->props[i].val;
    if (remove) { w->props[i] = w->props[--w->nprops]; }
    RET(c, v);
}
static void h_SetPropW(y0_ctx* c) { set_prop(c, 0); }
static void h_SetPropA(y0_ctx* c) { set_prop(c, 1); }
static void h_GetPropW(y0_ctx* c) { get_prop(c, 0, 0); }
static void h_GetPropA(y0_ctx* c) { get_prop(c, 1, 0); }
static void h_RemovePropW(y0_ctx* c) { get_prop(c, 0, 1); }
static void h_RemovePropA(y0_ctx* c) { get_prop(c, 1, 1); }

static uint16_t wmsg_names[256][64];
static void reg_wmsg(y0_ctx* c, int ansi) {
    uint16_t n[64];
    if (!c->rcx) { SETERR(87); RET(c, 0); return; }
    if (ansi) a2w_buf((const char*)c->rcx, n, 64);
    else { size_t l = w16len((const uint16_t*)c->rcx); if (l > 63) l = 63; memcpy(n, (const void*)c->rcx, l * 2); n[l] = 0; }
    for (int i = 0; i < 256; i++) if (wmsg_names[i][0] && !w16icmp(wmsg_names[i], n)) { RET(c, 0xc100 + i); return; }
    for (int i = 0; i < 256; i++) if (!wmsg_names[i][0]) { memcpy(wmsg_names[i], n, sizeof n); RET(c, 0xc100 + i); return; }
    RET(c, 0);
}
static void h_RegisterWindowMessageW(y0_ctx* c) { reg_wmsg(c, 0); }
static void h_RegisterWindowMessageA(y0_ctx* c) { reg_wmsg(c, 1); }
int y0_display_modes(int32_t (*out)[2], int cap) {
    NSRect s;
    if (pthread_main_np()) s = main_screen();
    else { CGRect b = CGDisplayBounds(CGMainDisplayID()); s = NSMakeRect(0, 0, b.size.width, b.size.height); }
    int32_t W = (int32_t)s.size.width, H = (int32_t)s.size.height;
    static const int32_t std_modes[][2] = { { 800, 600 }, { 1024, 768 }, { 1280, 720 }, { 1280, 800 }, { 1366, 768 }, { 1440, 900 },
                                            { 1600, 900 }, { 1680, 1050 }, { 1920, 1080 }, { 2560, 1440 } };
    int n = 0;
    for (size_t i = 0; i < sizeof std_modes / sizeof *std_modes && n < cap - 1; i++)
        if (std_modes[i][0] <= W && std_modes[i][1] <= H && !(std_modes[i][0] == W && std_modes[i][1] == H)) { out[n][0] = std_modes[i][0]; out[n][1] = std_modes[i][1]; n++; }
    out[n][0] = W;
    out[n][1] = H;
    return n + 1;
}
static void h_EnumDisplayMonitors(y0_ctx* c) {
    NSRect s = main_screen();
    int32_t r[4] = { 0, 0, (int32_t)s.size.width, (int32_t)s.size.height };
    uint64_t a[4] = { 0x20000, 0, 0, c->r9 };
    uint8_t* tmp = malloc(16);
    memcpy(tmp, r, 16);
    a[2] = (uint64_t)tmp;
    y0_guest_call(c, c->r8, 4, a);
    free(tmp);
    RET(c, 1);
}
static void h_GetMonitorInfoW(y0_ctx* c) {
    uint8_t* mi = (uint8_t*)c->rdx;
    NSRect s = main_screen();
    put_rect((uint64_t)(mi + 4), 0, 0, (int32_t)s.size.width, (int32_t)s.size.height);
    put_rect((uint64_t)(mi + 20), 0, 0, (int32_t)s.size.width, (int32_t)s.size.height);
    uint32_t primary = 1;
    memcpy(mi + 36, &primary, 4);
    if (*(uint32_t*)mi >= 104) { const char* n = "\\\\.\\DISPLAY1"; for (int i = 0; n[i]; i++) ((uint16_t*)(mi + 40))[i] = (uint16_t)n[i]; }
    RET(c, 1);
}

static void pump_throttled(void) {
    static double last;
    double now = CACurrentMediaTime();
    if (now - last < 0.004) return;
    last = now;
    pump();
}
static void h_GetAsyncKeyState(y0_ctx* c) { pump_throttled(); uint32_t k = (uint32_t)c->rcx & 0xff; RET(c, keystate[k] ? 0x8000 : 0); }
static void h_GetKeyboardLayout(y0_ctx* c) { RET(c, 0x04090409); }
static void h_IsMouseInPointerEnabled(y0_ctx* c) { RET(c, 0); }
static void h_EnableMouseInPointer(y0_ctx* c) {
    if (!(uint32_t)c->rcx) { RET(c, 1); return; }
    fprintf(stderr, "[y0 win] EnableMouseInPointer(TRUE): WM_POINTER mouse messages not implemented, mouse stays on WM_MOUSE*\n");
    SETERR(50);
    RET(c, 0);
}
static void h_GetCursorPos(y0_ctx* c) {
    NSPoint p = mouse_loc();
    int32_t v[2];
    if (vcur) { v[0] = vcx + (cmap.valid ? cmap.wx : 0); v[1] = vcy + (cmap.valid ? cmap.wy : 0); memcpy((void*)c->rcx, v, 8); RET(c, 1); return; }
    if (cmap.valid) {
        screen_to_client(p, &v[0], &v[1]);
        if (cmap.fs || clip_on) {
            if (v[0] < 0) v[0] = 0;
            if (v[1] < 0) v[1] = 0;
            if (v[0] >= cmap.cw) v[0] = cmap.cw - 1;
            if (v[1] >= cmap.ch) v[1] = cmap.ch - 1;
        }
        v[0] += cmap.wx;
        v[1] += cmap.wy;
    } else {
        NSRect s = main_screen();
        v[0] = (int32_t)p.x;
        v[1] = (int32_t)(s.size.height - p.y);
    }
    memcpy((void*)c->rcx, v, 8);
    RET(c, 1);
}
static void h_SetCursorPos(y0_ctx* c) {
    if (!cmap.valid || user_away()) { RET(c, 1); return; }
    NSPoint q = client_to_screen((int32_t)c->rcx - cmap.wx + 0.5, (int32_t)c->rdx - cmap.wy + 0.5);
    if (rel_on) { rel_loc = q; RET(c, 1); return; }
    CGFloat top = NSMaxY([[NSScreen screens][0] frame]);
    CGPoint g = CGPointMake(q.x, top - q.y);
    if (pthread_main_np()) CGWarpMouseCursorPosition(g); else dispatch_async(dispatch_get_main_queue(), ^{ CGWarpMouseCursorPosition(g); });
    RET(c, 1);
}
static void h_GetCursorInfo(y0_ctx* c) {
    uint8_t* ci = (uint8_t*)c->rcx;
    if (!ci || *(uint32_t*)ci != 24) { SETERR(87); RET(c, 0); return; }
    uint32_t fl = cursor_count >= 0;
    memcpy(ci + 4, &fl, 4);
    memcpy(ci + 8, &cur_cursor, 8);
    c->rcx = (uint64_t)(ci + 16);
    h_GetCursorPos(c);
    RET(c, 1);
}
static void cursor_apply(void) {
    static int hidden;
    int want = cursor_count < 0;
    if (want == hidden) return;
    hidden = want;
    if (want) [NSCursor hide]; else [NSCursor unhide];
}
static void h_ShowCursor(y0_ctx* c) {
    int n = cursor_count += (uint32_t)c->rcx ? 1 : -1;
    if (pthread_main_np()) cursor_apply(); else dispatch_async(dispatch_get_main_queue(), ^{ cursor_apply(); });
    RET(c, n);
}
static void h_ClipCursor(y0_ctx* c) {
    if (c->rcx) { memcpy(clip_rect, (void*)c->rcx, 16); clip_on = 1; } else clip_on = 0;
    RET(c, 1);
}
static void h_GetClipCursor(y0_ctx* c) {
    if (clip_on) memcpy((void*)c->rcx, clip_rect, 16);
    else { NSRect s = main_screen(); put_rect(c->rcx, 0, 0, (int32_t)s.size.width, (int32_t)s.size.height); }
    RET(c, 1);
}
static uint8_t rid_tab[32][16];
static uint32_t rid_n;
static void rid_set(const uint8_t* d) {
    uint32_t k = 0;
    while (k < rid_n && memcmp(rid_tab[k], d, 4)) k++;
    if (*(const uint32_t*)(d + 4) & 1) {
        if (k < rid_n) { memmove(rid_tab[k], rid_tab[k + 1], 16 * (rid_n - k - 1)); rid_n--; }
        return;
    }
    if (k == rid_n) { if (rid_n == 32) return; rid_n++; }
    memcpy(rid_tab[k], d, 16);
}
static void h_GetRegisteredRawInputDevices(y0_ctx* c) {
    uint32_t* n = (uint32_t*)c->rdx;
    if (!n || (uint32_t)c->r8 != 16) { SETERR(87); RET(c, (uint32_t)-1); return; }
    if (!c->rcx) { *n = rid_n; RET(c, 0); return; }
    if (*n < rid_n) { *n = rid_n; SETERR(122); RET(c, (uint32_t)-1); return; }
    memcpy((void*)c->rcx, rid_tab, 16 * rid_n);
    RET(c, rid_n);
}
static void h_RegisterRawInputDevices(y0_ctx* c) {
    const uint8_t* d = (const uint8_t*)c->rcx;
    if ((uint32_t)c->r8 != 16 || !d || !(uint32_t)c->rdx) { SETERR(87); RET(c, 0); return; }
    for (uint32_t i = 0; i < (uint32_t)c->rdx; i++) {
        uint32_t fl = *(const uint32_t*)(d + 16 * i + 4);
        uint64_t tgt = *(const uint64_t*)(d + 16 * i + 8);
        if (((fl & 1) && tgt) || ((fl & 0x100) && !tgt) || (fl & ~0x3731u)) { SETERR(87); RET(c, 0); return; }
    }
    for (uint32_t i = 0; d && i < (uint32_t)c->rdx; i++, d += 16) {
        uint16_t page = *(const uint16_t*)d, usage = *(const uint16_t*)(d + 2);
        uint32_t flags = *(const uint32_t*)(d + 4);
        rid_set(d);
        int on = !(flags & 1);
        if (page == 1 && usage == 2) { raw_mouse = on; raw_mouse_nolegacy = on && (flags & 0x30) == 0x30; }
        if (page == 1 && usage == 6) { raw_kbd = on; raw_kbd_nolegacy = on && (flags & 0x30) == 0x30; }
        static int logged;
        if (!logged++) fprintf(stderr, "[y0 input] raw input page %u usage %u flags %x\n", page, usage, flags);
    }
    RET(c, 1);
}
static uint32_t raw_fill(uint32_t idx, uint8_t* r, int header_only) {
    raw_ev* e = &raw_q[idx & 255];
    uint32_t sz = e->kind ? 40 : 48;
    if (!r) return sz;
    memset(r, 0, header_only ? 24 : sz);
    uint32_t type = e->kind;
    memcpy(r, &type, 4);
    memcpy(r + 4, &sz, 4);
    uint64_t dev = e->kind ? 0x10003 : 0x10001;
    memcpy(r + 8, &dev, 8);
    if (header_only) return 24;
    if (e->kind) {
        memcpy(r + 24, &e->make, 2);
        memcpy(r + 26, &e->kflags, 2);
        memcpy(r + 30, &e->vkey, 2);
        memcpy(r + 32, &e->msg, 4);
    } else {
        memcpy(r + 28, &e->flags, 2);
        memcpy(r + 30, &e->data, 2);
        memcpy(r + 36, &e->dx, 4);
        memcpy(r + 40, &e->dy, 4);
    }
    return sz;
}
static int raw_valid(uint64_t h) { return h >= 0x7000000ull && h < 0x8000000ull && raw_seq - (uint32_t)(h - 0x7000000ull) - 1 < 256; }
static void h_GetRawInputData(y0_ctx* c) {
    uint32_t cmd = (uint32_t)c->rdx;
    uint32_t* size = (uint32_t*)c->r9;
    if ((uint32_t)ARG(c, 4) != 24 || !size || (cmd != 0x10000003 && cmd != 0x10000005)) { SETERR(87); RET(c, (uint32_t)-1); return; }
    if (!raw_valid(c->rcx)) { SETERR(6); RET(c, (uint32_t)-1); return; }
    uint32_t idx = (uint32_t)(c->rcx - 0x7000000ull);
    uint32_t need = cmd == 0x10000005 ? 24 : raw_fill(idx, NULL, 0);
    if (!c->r8) { *size = need; RET(c, 0); return; }
    if (*size < need) { SETERR(122); RET(c, (uint32_t)-1); return; }
    RET(c, raw_fill(idx, (uint8_t*)c->r8, cmd == 0x10000005));
}
static void h_GetRawInputBuffer(y0_ctx* c) {
    uint32_t* size = (uint32_t*)c->rdx;
    if ((uint32_t)c->r8 != 24 || !size) { SETERR(87); RET(c, (uint32_t)-1); return; }
    pthread_mutex_lock(&qlk);
    if (!c->rcx) {
        uint32_t need = 0;
        for (int i = 0; i < qn && !need; i++) if (queue[i].msg == 0xff && raw_valid(queue[i].lparam)) need = raw_fill((uint32_t)(queue[i].lparam - 0x7000000ull), NULL, 0);
        pthread_mutex_unlock(&qlk);
        *size = need;
        RET(c, 0);
        return;
    }
    uint8_t* out = (uint8_t*)c->rcx;
    uint32_t cap = *size, used = 0, n = 0;
    int k = 0;
    for (int i = 0; i < qn; i++) {
        MSG m = queue[i];
        if (m.msg == 0xff && raw_valid(m.lparam)) {
            uint32_t idx = (uint32_t)(m.lparam - 0x7000000ull), sz = raw_fill(idx, NULL, 0);
            if (used + sz <= cap) { raw_fill(idx, out + used, 0); used += (sz + 7) & ~7u; n++; continue; }
            if (!n) { pthread_mutex_unlock(&qlk); *size = sz; SETERR(122); RET(c, (uint32_t)-1); return; }
        }
        queue[k++] = m;
    }
    qn = k;
    pthread_mutex_unlock(&qlk);
    RET(c, n);
}
static void h_GetRawInputDeviceList(y0_ctx* c) {
    uint32_t* n = (uint32_t*)c->rdx;
    if ((uint32_t)c->r8 != 16 || !n) { SETERR(87); RET(c, (uint32_t)-1); return; }
    if (!c->rcx) { *n = 2; RET(c, 0); return; }
    if (*n < 2) { *n = 2; SETERR(122); RET(c, (uint32_t)-1); return; }
    uint8_t* l = (uint8_t*)c->rcx;
    memset(l, 0, 32);
    *(uint64_t*)l = 0x10001;
    *(uint32_t*)(l + 8) = 0;
    *(uint64_t*)(l + 16) = 0x10003;
    *(uint32_t*)(l + 24) = 1;
    RET(c, 2);
}
static void raw_device_info(y0_ctx* c, int wide) {
    uint64_t dev = c->rcx;
    uint32_t cmd = (uint32_t)c->rdx;
    uint32_t* size = (uint32_t*)c->r9;
    if (dev != 0x10001 && dev != 0x10003) { SETERR(6); RET(c, (uint32_t)-1); return; }
    if (!size) { SETERR(87); RET(c, (uint32_t)-1); return; }
    int kbd = dev == 0x10003;
    if (cmd == 0x20000007) {
        const char* name = kbd ? "\\\\?\\HID#VID_05AC&PID_0001&MI_00#7&0&0&0000#{884b96c3-56ef-11d1-bc8c-00a0c91405dd}" : "\\\\?\\HID#VID_05AC&PID_0002&MI_01#7&0&0&0000#{378de44c-56ef-11d1-bc8c-00a0c91405dd}";
        uint32_t need = (uint32_t)strlen(name) + 1;
        if (!c->r8) { *size = need; RET(c, 0); return; }
        if (*size < need) { *size = need; SETERR(122); RET(c, (uint32_t)-1); return; }
        for (uint32_t i = 0; i < need; i++) { if (wide) ((uint16_t*)c->r8)[i] = (uint8_t)name[i]; else ((char*)c->r8)[i] = name[i]; }
        RET(c, need);
        return;
    }
    if (cmd == 0x2000000b) {
        if (!c->r8) { *size = 32; RET(c, 0); return; }
        if (*size < 32) { *size = 32; SETERR(122); RET(c, (uint32_t)-1); return; }
        uint32_t* d = (uint32_t*)c->r8;
        d[0] = 32;
        memset(d + 1, 0, 28);
        d[1] = (uint32_t)kbd;
        if (kbd) { d[2] = 4; d[3] = 0; d[4] = 1; d[5] = 12; d[6] = 3; d[7] = 101; }
        else { d[2] = 0x100; d[3] = 5; d[4] = 0; d[5] = 1; }
        RET(c, 32);
        return;
    }
    if (cmd == 0x20000005) { if (!c->r8) { *size = 0; RET(c, 0); return; } RET(c, 0); return; }
    SETERR(87);
    RET(c, (uint32_t)-1);
}
static void h_GetRawInputDeviceInfoW(y0_ctx* c) { raw_device_info(c, 1); }
static void h_GetRawInputDeviceInfoA(y0_ctx* c) { raw_device_info(c, 0); }

static void h_GetActiveWindow(y0_ctx* c) { RET(c, active_hwnd); }
static void h_GetForegroundWindow(y0_ctx* c) { RET(c, active_hwnd); }
static void h_GetFocus(y0_ctx* c) { RET(c, active_hwnd); }
static void h_SetFocus(y0_ctx* c) { uint64_t old = active_hwnd; wnd* w = wget(c->rcx); if (w && w->visible && !user_away()) show_window(c, w, 5); RET(c, old); }
static void h_SetForegroundWindow(y0_ctx* c) { wnd* w = wget(c->rcx); if (!w || user_away()) { RET(c, 0); return; } if (w->visible) show_window(c, w, 5); RET(c, 1); }
static void h_GetDesktopWindow(y0_ctx* c) { RET(c, 0x1fffe); }
static void h_GetMenu(y0_ctx* c) { RET(c, 0); }
static void h_GetSystemMenu(y0_ctx* c) { RET(c, 0); }
static void h_EnableMenuItem(y0_ctx* c) { RET(c, 0); }
static void h_LockWindowUpdate(y0_ctx* c) { RET(c, 1); }
static void h_InvalidateRect(y0_ctx* c) { RET(c, 1); }
static void h_ShowScrollBar(y0_ctx* c) { RET(c, 1); }
static void h_GetDlgItem(y0_ctx* c) { RET(c, 0); }
static void h_GetDlgCtrlID(y0_ctx* c) { RET(c, 0); }
static void h_EndDialog(y0_ctx* c) { RET(c, 1); }
static void h_DialogBoxParamW(y0_ctx* c) { y0_log("DialogBoxParamW template %llx", (unsigned long long)c->rdx); RET(c, (uint64_t)-1); }
static CFStringRef cf_w(const uint16_t* w) { return w ? CFStringCreateWithCharacters(NULL, (const UniChar*)w, (CFIndex)w16len(w)) : NULL; }
static CFStringRef cf_a(const char* a) {
    if (!a) return NULL;
    int n = k32_a2w(a, -1, NULL, 0);
    uint16_t* w = malloc((size_t)(n > 0 ? n : 1) * 2);
    k32_a2w(a, -1, w, n);
    CFStringRef r = CFStringCreateWithCharacters(NULL, (const UniChar*)w, n > 0 ? n - 1 : 0);
    free(w);
    return r;
}
static uint32_t msgbox(CFStringRef text, CFStringRef caption, uint32_t type, uint32_t ms) {
    static const struct { int n; const char* label[3]; int id[3]; } sets[7] = {
        { 1, { "OK" }, { 1 } }, { 2, { "OK", "Cancel" }, { 1, 2 } }, { 3, { "Abort", "Retry", "Ignore" }, { 3, 4, 5 } },
        { 3, { "Yes", "No", "Cancel" }, { 6, 7, 2 } }, { 2, { "Yes", "No" }, { 6, 7 } }, { 2, { "Retry", "Cancel" }, { 4, 2 } },
        { 3, { "Cancel", "Try Again", "Continue" }, { 2, 10, 11 } },
    };
    {
        char t[1024] = "", cp[256] = "";
        if (text) CFStringGetCString(text, t, sizeof t, kCFStringEncodingUTF8);
        if (caption) CFStringGetCString(caption, cp, sizeof cp, kCFStringEncodingUTF8);
        fprintf(stderr, "[y0 msgbox] %s: %s\n", cp, t);
    }
    uint32_t kind = type & 0xf, icon = type & 0xf0, def = (type >> 8) & 0xf;
    if (kind > 6 || def > 3 || (icon && icon != 0x10 && icon != 0x20 && icon != 0x30 && icon != 0x40)) { if (text) CFRelease(text); if (caption) CFRelease(caption); SETERR(1438); return 0; }
    if (type & 0x4000) fprintf(stderr, "[y0 user32] MessageBox MB_HELP: macOS alerts have no Help button; WM_HELP is never sent\n");
    int n = sets[kind].n, order[3] = { 0, 1, 2 };
    if ((int)def >= n) def = 0;
    order[0] = (int)def;
    for (int i = 0, k = 1; i < n; i++) if (i != (int)def) order[k++] = i;
    CFStringRef b[3] = { NULL, NULL, NULL };
    for (int i = 0; i < n; i++) b[i] = CFStringCreateWithCString(NULL, sets[kind].label[order[i]], kCFStringEncodingUTF8);
    CFOptionFlags level = icon == 0x10 ? kCFUserNotificationStopAlertLevel : icon == 0x30 ? kCFUserNotificationCautionAlertLevel : icon ? kCFUserNotificationNoteAlertLevel : kCFUserNotificationPlainAlertLevel;
    CFOptionFlags resp = 0;
    CFStringRef head = caption ? caption : CFSTR("Error");
    SInt32 r = CFUserNotificationDisplayAlert(ms ? ms / 1000.0 : 0, level, NULL, NULL, NULL, head, text ? text : CFSTR(""), b[0], b[1], b[2], &resp);
    for (int i = 0; i < n; i++) CFRelease(b[i]);
    if (text) CFRelease(text);
    if (caption) CFRelease(caption);
    if (r) { fprintf(stderr, "[y0 user32] MessageBox could not be shown (CFUserNotification error %d)\n", (int)r); SETERR(1400); return 0; }
    int slot = (int)(resp & 3);
    if (slot == kCFUserNotificationCancelResponse) {
        if (ms) return 32000;
        for (int i = 0; i < n; i++) if (sets[kind].id[i] == 2) return 2;
        return kind == 0 ? 1 : (uint32_t)sets[kind].id[def];
    }
    return slot < n ? (uint32_t)sets[kind].id[order[slot]] : 0;
}
static void h_MessageBoxA(y0_ctx* c) { RET(c, msgbox(cf_a((const char*)c->rdx), cf_a((const char*)c->r8), (uint32_t)c->r9, 0)); }
static void h_MessageBoxTimeoutA(y0_ctx* c) { RET(c, msgbox(cf_a((const char*)c->rdx), cf_a((const char*)c->r8), (uint32_t)c->r9, (uint32_t)ARG(c, 5))); }
static void h_MessageBoxTimeoutW(y0_ctx* c) { RET(c, msgbox(cf_w((const uint16_t*)c->rdx), cf_w((const uint16_t*)c->r8), (uint32_t)c->r9, (uint32_t)ARG(c, 5))); }
static void msgbox_indirect(y0_ctx* c, int wide) {
    const uint8_t* p = (const uint8_t*)c->rcx;
    if (!p || *(const uint32_t*)p != 80) { SETERR(87); RET(c, 0); return; }
    uint64_t t = *(const uint64_t*)(p + 24), cap = *(const uint64_t*)(p + 32);
    uint32_t style = *(const uint32_t*)(p + 40);
    RET(c, msgbox(wide ? cf_w((const uint16_t*)t) : cf_a((const char*)t), wide ? cf_w((const uint16_t*)cap) : cf_a((const char*)cap), style & ~0x80u, 0));
}
static void h_MessageBoxIndirectW(y0_ctx* c) { msgbox_indirect(c, 1); }
static void h_MessageBoxIndirectA(y0_ctx* c) { msgbox_indirect(c, 0); }



static void h_GetClientRect(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (!w) { SETERR(1400); RET(c, 0); return; }
    put_rect(c->rdx, 0, 0, w->w, w->h);
    RET(c, 1);
}
static void window_rect(wnd* w, int32_t* r) {
    int32_t l, t, rr, b, x = w->x, y = w->y;
    winsets(w, &l, &t, &rr, &b);
    wnd* p = (w->style & 0x40000000) ? wget(w->parent) : NULL;
    if (p) { int32_t px, py; client_origin(p, &px, &py); x += px; y += py; }
    r[0] = x; r[1] = y; r[2] = x + l + w->w + rr; r[3] = y + t + w->h + b;
}
static void h_GetWindowRect(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (!w) { SETERR(1400); RET(c, 0); return; }
    window_rect(w, (int32_t*)c->rdx);
    RET(c, 1);
}
static void set_client(wnd* w, int32_t cw, int32_t ch) {
    if (cw < 0) cw = 0;
    if (ch < 0) ch = 0;
    w->w = cw; w->h = ch;
    if (!w->ns || cw <= 0 || ch <= 0) return;
    if (w->ns.styleMask & NSWindowStyleMaskFullScreen) return;
    NSWindow* ns = w->ns;
    void (^go)(void) = ^{
        if (ns.styleMask & NSWindowStyleMaskFullScreen) return;
        NSRect vis = [[NSScreen mainScreen] visibleFrame];
        CGFloat fit = fmin(1.0, fmin(vis.size.width / cw, (vis.size.height - 28) / ch));
        [ns setContentSize:NSMakeSize(floor(cw * fit), floor(ch * fit))];
    };
    if (pthread_main_np()) go(); else dispatch_async(dispatch_get_main_queue(), go);
}
static int set_pos(y0_ctx* c, uint64_t h, int32_t x, int32_t y, int32_t cx, int32_t cy, uint32_t flags) {
    wnd* w = wget(h);
    if (!w) { SETERR(1400); return 0; }
    int32_t l, t, r, b;
    int32_t ow = w->w, oh = w->h, ox, oy;
    client_origin(w, &ox, &oy);
    if (!(flags & 2)) { w->x = x; w->y = y; }
    if (!(flags & 1)) { winsets(w, &l, &t, &r, &b); set_client(w, cx - l - r, cy - t - b); }
    int32_t nx, ny;
    client_origin(w, &nx, &ny);
    int sized = w->w != ow || w->h != oh, moved = nx != ox || ny != oy;
    if (sized || moved) {
        send_pos(c, w, WM_WINDOWPOSCHANGING, flags);
        send_pos(c, w, WM_WINDOWPOSCHANGED, flags);
        if (sized) { w->need_size = 0; smsg(c, w, WM_SIZE, 0, (uint64_t)(uint16_t)w->w | (uint64_t)(uint16_t)w->h << 16); }
        if (moved) smsg(c, w, WM_MOVE, 0, (uint64_t)(uint16_t)nx | (uint64_t)(uint16_t)ny << 16);
    }
    if (flags & 0x40) show_window(c, w, (flags & 0x10) ? 8 : 5);
    if (flags & 0x80) show_window(c, w, 0);
    return 1;
}
static void h_SetWindowPos(y0_ctx* c) { RET(c, set_pos(c, c->rcx, (int32_t)c->r8, (int32_t)c->r9, (int32_t)ARG(c, 4), (int32_t)ARG(c, 5), (uint32_t)ARG(c, 6))); }
static void h_MoveWindow(y0_ctx* c) { RET(c, set_pos(c, c->rcx, (int32_t)c->rdx, (int32_t)c->r8, (int32_t)c->r9, (int32_t)ARG(c, 4), 0x14)); }
static void h_BringWindowToTop(y0_ctx* c) { RET(c, wget(c->rcx) != NULL); }
static void adjust(int32_t* r, uint32_t style, int menu, uint32_t ex) {
    int32_t l, t, rr, b;
    frame_insets(style, ex, menu, &l, &t, &rr, &b);
    r[0] -= l; r[1] -= t; r[2] += rr; r[3] += b;
}
static void h_AdjustWindowRect(y0_ctx* c) { if (!c->rcx) { RET(c, 0); return; } adjust((int32_t*)c->rcx, (uint32_t)c->rdx, (int)(uint32_t)c->r8, 0); RET(c, 1); }
static void h_AdjustWindowRectEx(y0_ctx* c) { if (!c->rcx) { RET(c, 0); return; } adjust((int32_t*)c->rcx, (uint32_t)c->rdx, (int)(uint32_t)c->r8, (uint32_t)c->r9); RET(c, 1); }
static void h_AdjustWindowRectExForDpi(y0_ctx* c) { h_AdjustWindowRectEx(c); }
static void h_ClientToScreen(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (!w) { RET(c, 0); return; }
    int32_t x, y, *p = (int32_t*)c->rdx;
    client_origin(w, &x, &y);
    p[0] += x; p[1] += y;
    RET(c, 1);
}
static void h_ScreenToClient(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (!w) { RET(c, 0); return; }
    int32_t x, y, *p = (int32_t*)c->rdx;
    client_origin(w, &x, &y);
    p[0] -= x; p[1] -= y;
    RET(c, 1);
}
static void h_MapWindowPoints(y0_ctx* c) {
    int32_t fx = 0, fy = 0, tx = 0, ty = 0;
    wnd* f = wget(c->rcx), *t = wget(c->rdx);
    if ((c->rcx && !f) || (c->rdx && !t)) { SETERR(1400); RET(c, 0); return; }
    if (f) client_origin(f, &fx, &fy);
    if (t) client_origin(t, &tx, &ty);
    int32_t dx = fx - tx, dy = fy - ty, *p = (int32_t*)c->r8;
    for (uint32_t i = 0; i < (uint32_t)c->r9; i++) { p[2 * i] += dx; p[2 * i + 1] += dy; }
    RET(c, (uint32_t)(uint16_t)dx | (uint32_t)(uint16_t)dy << 16);
}

static int rect_empty(const int32_t* r) { return r[2] <= r[0] || r[3] <= r[1]; }
static void h_SetRect(y0_ctx* c) { if (!c->rcx) { RET(c, 0); return; } put_rect(c->rcx, (int32_t)c->rdx, (int32_t)c->r8, (int32_t)c->r9, (int32_t)ARG(c, 4)); RET(c, 1); }
static void h_SetRectEmpty(y0_ctx* c) { if (!c->rcx) { RET(c, 0); return; } put_rect(c->rcx, 0, 0, 0, 0); RET(c, 1); }
static void h_CopyRect(y0_ctx* c) { if (!c->rcx || !c->rdx) { RET(c, 0); return; } memmove((void*)c->rcx, (void*)c->rdx, 16); RET(c, 1); }
static void h_IsRectEmpty(y0_ctx* c) { RET(c, !c->rcx || rect_empty((const int32_t*)c->rcx)); }
static void h_EqualRect(y0_ctx* c) { RET(c, c->rcx && c->rdx && !memcmp((void*)c->rcx, (void*)c->rdx, 16)); }
static void h_IntersectRect(y0_ctx* c) {
    const int32_t *a = (const int32_t*)c->rdx, *b = (const int32_t*)c->r8;
    int32_t r[4] = { 0, 0, 0, 0 };
    int ok = 0;
    if (a && b && !rect_empty(a) && !rect_empty(b)) {
        int32_t t[4] = { a[0] > b[0] ? a[0] : b[0], a[1] > b[1] ? a[1] : b[1], a[2] < b[2] ? a[2] : b[2], a[3] < b[3] ? a[3] : b[3] };
        if (!rect_empty(t)) { memcpy(r, t, 16); ok = 1; }
    }
    if (c->rcx) memcpy((void*)c->rcx, r, 16);
    RET(c, ok);
}
static void h_UnionRect(y0_ctx* c) {
    const int32_t *a = (const int32_t*)c->rdx, *b = (const int32_t*)c->r8;
    int32_t r[4] = { 0, 0, 0, 0 };
    int ea = !a || rect_empty(a), eb = !b || rect_empty(b);
    if (!ea && !eb) { r[0] = a[0] < b[0] ? a[0] : b[0]; r[1] = a[1] < b[1] ? a[1] : b[1]; r[2] = a[2] > b[2] ? a[2] : b[2]; r[3] = a[3] > b[3] ? a[3] : b[3]; }
    else if (!ea) memcpy(r, a, 16);
    else if (!eb) memcpy(r, b, 16);
    if (c->rcx) memcpy((void*)c->rcx, r, 16);
    RET(c, !rect_empty(r));
}
static void h_SubtractRect(y0_ctx* c) {
    const int32_t *a = (const int32_t*)c->rdx, *b = (const int32_t*)c->r8;
    if (!c->rcx || !a || !b) { RET(c, 0); return; }
    int32_t r[4];
    memcpy(r, a, 16);
    int32_t i[4] = { a[0] > b[0] ? a[0] : b[0], a[1] > b[1] ? a[1] : b[1], a[2] < b[2] ? a[2] : b[2], a[3] < b[3] ? a[3] : b[3] };
    if (!rect_empty(a) && !rect_empty(b) && !rect_empty(i)) {
        if (b[0] <= a[0] && b[2] >= a[2]) {
            if (b[1] <= a[1] && b[3] >= a[3]) memset(r, 0, 16);
            else if (b[1] <= a[1]) r[1] = b[3];
            else if (b[3] >= a[3]) r[3] = b[1];
        } else if (b[1] <= a[1] && b[3] >= a[3]) {
            if (b[0] <= a[0]) r[0] = b[2];
            else if (b[2] >= a[2]) r[2] = b[0];
        }
    }
    memcpy((void*)c->rcx, r, 16);
    RET(c, !rect_empty(r));
}
static void h_OffsetRect(y0_ctx* c) {
    int32_t* r = (int32_t*)c->rcx;
    if (!r) { RET(c, 0); return; }
    r[0] += (int32_t)c->rdx; r[2] += (int32_t)c->rdx; r[1] += (int32_t)c->r8; r[3] += (int32_t)c->r8;
    RET(c, 1);
}
static void h_InflateRect(y0_ctx* c) {
    int32_t* r = (int32_t*)c->rcx;
    if (!r) { RET(c, 0); return; }
    r[0] -= (int32_t)c->rdx; r[2] += (int32_t)c->rdx; r[1] -= (int32_t)c->r8; r[3] += (int32_t)c->r8;
    RET(c, 1);
}
static void h_PtInRect(y0_ctx* c) {
    int32_t* r = (int32_t*)c->rcx;
    int32_t x = (int32_t)c->rdx, y = (int32_t)(c->rdx >> 32);
    RET(c, r && x >= r[0] && x < r[2] && y >= r[1] && y < r[3]);
}
static int legacy_frame(void) {
    const uint8_t* b = (const uint8_t*)y0_main.image_base;
    if (!b) return 0;
    const uint8_t* nt = b + *(const uint32_t*)(b + 0x3c);
    return *(const uint16_t*)(nt + 24 + 48) < 6;
}

static int32_t metric(int32_t i) {
    NSRect s = main_screen();
    int32_t W = (int32_t)s.size.width, H = (int32_t)s.size.height;
    switch (i) {
    case 0: case 16: case 78: return W;
    case 1: case 79: return H;
    case 17: return H - 23 - 40;
    case 2: case 3: case 9: case 10: case 20: case 21: return 17;
    case 4: return 23;
    case 5: case 6: case 83: case 84: return 1;
    case 7: case 8: return 3;
    case 11: case 12: case 13: case 14: return 32;
    case 15: return 20;
    case 19: case 75: case 91: case 81: return 1;
    case 28: case 34: return 136;
    case 29: case 35: return 39;
    case 30: return 36;
    case 31: return 22;
    case 32: case 33: return legacy_frame() ? 8 : 4;
    case 36: case 37: case 68: case 69: return 4;
    case 38: case 39: return 75;
    case 43: return 3;
    case 45: case 46: return 2;
    case 49: case 50: return 16;
    case 51: return 23;
    case 52: case 53: return 22;
    case 54: case 55: return 19;
    case 56: return 8;
    case 57: return 160;
    case 58: return 28;
    case 59: return W + 12;
    case 60: return H + 12;
    case 61: return W + 16;
    case 62: return H - 40 + 16;
    case 63: return 3;
    case 71: case 72: return 15;
    case 80: return 1;
    case 92: return legacy_frame() ? 0 : 4;
    default: return 0;
    }
}
static void h_GetSystemMetrics(y0_ctx* c) { RET(c, (int64_t)metric((int32_t)c->rcx)); }
static void h_GetSystemMetricsForDpi(y0_ctx* c) { RET(c, (int64_t)metric((int32_t)c->rcx)); }
static void h_GetDoubleClickTime(y0_ctx* c) { RET(c, 500); }
static void h_SetDoubleClickTime(y0_ctx* c) { RET(c, 1); }
static void h_GetCaretBlinkTime(y0_ctx* c) { RET(c, 530); }

static void spi(y0_ctx* c, int ansi) {
    uint32_t a = (uint32_t)c->rcx, u = (uint32_t)c->rdx;
    uint8_t* p = (uint8_t*)c->r8;
    NSRect s = main_screen();
    switch (a) {
    case 0x30: if (p) put_rect((uint64_t)p, 0, 0, (int32_t)s.size.width, (int32_t)s.size.height - 40); break;
    case 0x70: if (p) *(int32_t*)p = 10; break;
    case 0x03: if (p) { int32_t m[3] = { 6, 10, 1 }; memcpy(p, m, 12); } break;
    case 0x68: case 0x6c: if (p) *(uint32_t*)p = 3; break;
    case 0x16: if (p) *(int32_t*)p = 1; break;
    case 0x0a: if (p) *(uint32_t*)p = 31; break;
    case 0x10: case 0x1a: case 0x20a: case 0x1002: case 0x1012: case 0x1016: if (p) *(uint32_t*)p = 0; break;
    case 0x26: if (p) *(uint32_t*)p = 1; break;
    case 0x3a: if (p && *(uint32_t*)p >= 8) *(uint32_t*)(p + 4) = 0x7e; break;
    case 0x34: if (p && *(uint32_t*)p >= 8) *(uint32_t*)(p + 4) = 0x7e; break;
    case 0x32: if (p && *(uint32_t*)p >= 24) memset(p + 4, 0, 20), *(uint32_t*)(p + 4) = 0x7e; break;
    case 0x3b: case 0x35: case 0x33: case 0x11: case 0x71: case 0x1003: case 0x2001: break;
    case 0x29: {
        uint32_t cb = p ? *(uint32_t*)p : 0;
        if (!p || cb < 340) { SETERR(87); RET(c, 0); return; }
        memset(p + 4, 0, cb - 4);
        int32_t m[] = { 1, 17, 17, 22, 22 };
        memcpy(p + 4, m, sizeof m);
        int32_t m2[2] = { 22, 22 }, m3[2] = { 19, 19 };
        memcpy(p + 4 + 20 + (ansi ? 60 : 92), m2, 8);
        memcpy(p + 4 + 20 + (ansi ? 60 : 92) + 8 + (ansi ? 60 : 92), m3, 8);
        if (cb >= 344) *(int32_t*)(p + cb - 4) = 4;
        break;
    }
    default: SETERR(1439); RET(c, 0); return;
    }
    (void)u;
    RET(c, 1);
}
static void h_SystemParametersInfoW(y0_ctx* c) { spi(c, 0); }
static void h_SystemParametersInfoA(y0_ctx* c) { spi(c, 1); }
static void h_SystemParametersInfoForDpi(y0_ctx* c) { spi(c, 0); }

static uint16_t vk_scan(uint8_t vk);
static uint8_t scan_vk(uint16_t sc, int ext) {
    for (int v = 1; v < 256; v++) {
        uint16_t s = vk_scan((uint8_t)v);
        if (s && (s & 0xff) == sc && ((s & 0x100) != 0) == ext && !(v >= 0xa0 && v <= 0xa5)) return (uint8_t)v;
    }
    if (!ext) for (int v = 1; v < 256; v++) { uint16_t s = vk_scan((uint8_t)v); if (s && (s & 0xff) == sc && !(v >= 0xa0 && v <= 0xa5)) return (uint8_t)v; }
    return 0;
}
static uint32_t vk_char(uint8_t vk, int shift) {
    if (vk >= 'A' && vk <= 'Z') return shift ? vk : vk + 32;
    static const char num[] = ")!@#$%^&*(";
    if (vk >= '0' && vk <= '9') return shift ? (uint8_t)num[vk - '0'] : vk;
    if (vk >= 0x60 && vk <= 0x69) return '0' + vk - 0x60;
    switch (vk) {
    case 0x20: return ' ';
    case 0x0d: return '\r';
    case 0x09: return '\t';
    case 0x08: return 8;
    case 0x1b: return 0x1b;
    case 0x6a: return '*';
    case 0x6b: return '+';
    case 0x6d: return '-';
    case 0x6e: return '.';
    case 0x6f: return '/';
    case 0xba: return shift ? ':' : ';';
    case 0xbb: return shift ? '+' : '=';
    case 0xbc: return shift ? '<' : ',';
    case 0xbd: return shift ? '_' : '-';
    case 0xbe: return shift ? '>' : '.';
    case 0xbf: return shift ? '?' : '/';
    case 0xc0: return shift ? '~' : '`';
    case 0xdb: return shift ? '{' : '[';
    case 0xdc: return shift ? '|' : '\\';
    case 0xdd: return shift ? '}' : ']';
    case 0xde: return shift ? '"' : '\'';
    }
    return 0;
}
static uint32_t map_vk(uint32_t code, uint32_t type) {
    switch (type) {
    case 0: {
        uint8_t v = (uint8_t)code;
        if (v == 0xa0 || v == 0x10) return 0x2a;
        if (v == 0xa1) return 0x36;
        if (v == 0xa2 || v == 0xa3) return 0x1d;
        if (v == 0xa4 || v == 0xa5) return 0x38;
        return vk_scan(v) & 0xff;
    }
    case 4: {
        uint8_t v = (uint8_t)code;
        if (v == 0xa1) return 0x36;
        if (v == 0xa3) return 0xe01d;
        if (v == 0xa5) return 0xe038;
        if (v == 0xa0 || v == 0x10) return 0x2a;
        if (v == 0xa2 || v == 0x11) return 0x1d;
        if (v == 0xa4 || v == 0x12) return 0x38;
        uint16_t s = vk_scan(v);
        return s & 0x100 ? 0xe000u | (s & 0xff) : s;
    }
    case 1: case 3: {
        int ext = (code & 0xff00) == 0xe000 || (code & 0xff00) == 0xe100;
        uint16_t sc = code & 0xff;
        if (type == 3) {
            if (sc == 0x2a) return 0xa0;
            if (sc == 0x36) return 0xa1;
            if (sc == 0x1d) return ext ? 0xa3 : 0xa2;
            if (sc == 0x38) return ext ? 0xa5 : 0xa4;
        } else {
            if (sc == 0x36) return 0x10;
            if (ext && type == 1) ext = 0;
        }
        return scan_vk(sc, ext);
    }
    case 2: {
        uint32_t ch = vk_char((uint8_t)code, 0);
        return ch >= 'a' && ch <= 'z' ? ch - 32 : ch;
    }
    }
    return 0;
}
static void h_MapVirtualKeyW(y0_ctx* c) { RET(c, map_vk((uint32_t)c->rcx, (uint32_t)c->rdx)); }
static void h_MapVirtualKeyA(y0_ctx* c) { h_MapVirtualKeyW(c); }
static void h_MapVirtualKeyExW(y0_ctx* c) { h_MapVirtualKeyW(c); }
static void h_MapVirtualKeyExA(y0_ctx* c) { h_MapVirtualKeyW(c); }
static void h_VkKeyScanW(y0_ctx* c) {
    uint32_t ch = (uint16_t)c->rcx;
    for (int s = 0; s < 2; s++)
        for (int v = 1; v < 256; v++) {
            if (v >= 0x60 && v <= 0x6f) continue;
            if (vk_char((uint8_t)v, s) == ch) { RET(c, (uint16_t)(s << 8 | v)); return; }
        }
    RET(c, 0xffff);
}
static void h_VkKeyScanA(y0_ctx* c) { c->rcx = (uint8_t)c->rcx; h_VkKeyScanW(c); }
static void h_VkKeyScanExW(y0_ctx* c) { h_VkKeyScanW(c); }
static void h_VkKeyScanExA(y0_ctx* c) { h_VkKeyScanA(c); }
static void key_name(y0_ctx* c, int ansi) {
    uint32_t lp = (uint32_t)c->rcx;
    uint16_t sc = (lp >> 16) & 0xff;
    int ext = (lp >> 24) & 1;
    char buf[32] = "";
    static const struct { uint16_t sc; const char *n, *e; } names[] = {
        { 0x01, "Esc", NULL }, { 0x0e, "Backspace", NULL }, { 0x0f, "Tab", NULL }, { 0x1c, "Enter", "Num Enter" }, { 0x1d, "Ctrl", "Right Ctrl" },
        { 0x2a, "Shift", NULL }, { 0x36, "Right Shift", NULL }, { 0x38, "Alt", "Right Alt" }, { 0x39, "Space", NULL }, { 0x3a, "Caps Lock", NULL },
        { 0x45, "Pause", "Num Lock" }, { 0x46, "Scroll Lock", "Break" }, { 0x47, "Num 7", "Home" }, { 0x48, "Num 8", "Up" }, { 0x49, "Num 9", "Page Up" },
        { 0x4a, "Num -", NULL }, { 0x4b, "Num 4", "Left" }, { 0x4c, "Num 5", NULL }, { 0x4d, "Num 6", "Right" }, { 0x4e, "Num +", NULL },
        { 0x4f, "Num 1", "End" }, { 0x50, "Num 2", "Down" }, { 0x51, "Num 3", "Page Down" }, { 0x52, "Num 0", "Insert" }, { 0x53, "Num Del", "Delete" },
        { 0x37, "Num *", "Prnt Scrn" }, { 0x35, "/", "Num /" }, { 0x5b, NULL, "Left Windows" }, { 0x5c, NULL, "Right Windows" }, { 0x5d, NULL, "Application" },
        { 0x57, "F11", NULL }, { 0x58, "F12", NULL } };
    for (size_t i = 0; i < sizeof names / sizeof *names; i++)
        if (names[i].sc == sc) { const char* n = ext && names[i].e ? names[i].e : names[i].n; if (n) snprintf(buf, sizeof buf, "%s", n); break; }
    if (!buf[0] && sc >= 0x3b && sc <= 0x44) snprintf(buf, sizeof buf, "F%d", sc - 0x3a);
    if (!buf[0]) {
        uint8_t v = scan_vk(sc, 0);
        uint32_t ch = v ? vk_char(v, 0) : 0;
        if (ch > ' ' && ch < 127) { buf[0] = (char)(ch >= 'a' && ch <= 'z' ? ch - 32 : ch); buf[1] = 0; }
    }
    int cap = (int)c->r8, n = (int)strlen(buf);
    if (cap <= 0 || !c->rdx) { RET(c, 0); return; }
    if (n > cap - 1) n = cap - 1;
    if (ansi) { memcpy((void*)c->rdx, buf, (size_t)n); ((char*)c->rdx)[n] = 0; }
    else { for (int i = 0; i < n; i++) ((uint16_t*)c->rdx)[i] = (uint8_t)buf[i]; ((uint16_t*)c->rdx)[n] = 0; }
    RET(c, n);
}
static void h_GetKeyNameTextW(y0_ctx* c) { key_name(c, 0); }
static void h_GetKeyNameTextA(y0_ctx* c) { key_name(c, 1); }
static int vk_down(uint32_t k) {
    if (k == 0x10) return keystate[0x10] || keystate[0xa0] || keystate[0xa1];
    if (k == 0x11) return keystate[0x11] || keystate[0xa2] || keystate[0xa3];
    if (k == 0x12) return keystate[0x12] || keystate[0xa4] || keystate[0xa5];
    if (k == 0xa0 || k == 0xa1) return keystate[k] || keystate[0x10];
    if (k == 0xa2 || k == 0xa3) return keystate[k] || keystate[0x11];
    if (k == 0xa4 || k == 0xa5) return keystate[k] || keystate[0x12];
    return keystate[k & 0xff];
}
static void h_GetKeyState(y0_ctx* c) { uint32_t k = (uint32_t)c->rcx & 0xff; RET(c, (uint16_t)((vk_down(k) ? 0xff80 : 0) | keytoggle[k])); }
static void h_GetKeyboardState(y0_ctx* c) {
    uint8_t* o = (uint8_t*)c->rcx;
    if (!o) { RET(c, 0); return; }
    for (int i = 0; i < 256; i++) o[i] = (uint8_t)((vk_down((uint32_t)i) ? 0x80 : 0) | keytoggle[i]);
    RET(c, 1);
}
static void h_SetKeyboardState(y0_ctx* c) { RET(c, 1); }
static void to_unicode(y0_ctx* c, int ansi) {
    uint8_t vk = (uint8_t)c->rcx;
    const uint8_t* ks = (const uint8_t*)c->r8;
    int shift = ks && ((ks[0x10] | ks[0xa0] | ks[0xa1]) & 0x80);
    int caps = ks && (ks[0x14] & 1);
    if (vk >= 'A' && vk <= 'Z' && caps) shift = !shift;
    if (ks && ((ks[0x11] | ks[0xa2] | ks[0xa3]) & 0x80) && !((ks[0x12] | ks[0xa4] | ks[0xa5]) & 0x80)) {
        if (vk >= 'A' && vk <= 'Z' && c->r9) { *(uint16_t*)c->r9 = (uint16_t)(vk - 'A' + 1); RET(c, 1); return; }
        RET(c, 0);
        return;
    }
    uint32_t ch = vk_char(vk, shift);
    if (!ch || !c->r9) { RET(c, 0); return; }
    if (ansi) *(uint16_t*)c->r9 = (uint16_t)(uint8_t)ch;
    else if ((int32_t)ARG(c, 4) > 0) ((uint16_t*)c->r9)[0] = (uint16_t)ch;
    RET(c, 1);
}
static void h_ToUnicode(y0_ctx* c) { to_unicode(c, 0); }
static void h_ToUnicodeEx(y0_ctx* c) { to_unicode(c, 0); }
static void h_ToAscii(y0_ctx* c) { to_unicode(c, 1); }
static void h_ToAsciiEx(y0_ctx* c) { to_unicode(c, 1); }
static void h_GetKeyboardLayoutList(y0_ctx* c) { if ((int32_t)c->rcx >= 1 && c->rdx) *(uint64_t*)c->rdx = 0x04090409; RET(c, 1); }
static void h_GetKeyboardLayoutNameW(y0_ctx* c) { const char* s = "00000409"; for (int i = 0; i < 9; i++) ((uint16_t*)c->rcx)[i] = (uint8_t)s[i]; RET(c, 1); }
static void h_GetKeyboardLayoutNameA(y0_ctx* c) { memcpy((void*)c->rcx, "00000409", 9); RET(c, 1); }
static void h_ActivateKeyboardLayout(y0_ctx* c) { RET(c, 0x04090409); }
static void h_LoadKeyboardLayoutW(y0_ctx* c) { RET(c, 0x04090409); }
static void h_LoadKeyboardLayoutA(y0_ctx* c) { RET(c, 0x04090409); }
static void h_GetKeyboardType(y0_ctx* c) { int t = (int)c->rcx; RET(c, t == 0 ? 4 : t == 2 ? 12 : 0); }
static void h_GetLastInputInfo(y0_ctx* c) { if (c->rcx) ((uint32_t*)c->rcx)[1] = now_ms(); RET(c, 1); }

static void h_GetParent(y0_ctx* c) { wnd* w = wget(c->rcx); RET(c, !w ? 0 : (w->style & 0x40000000) ? w->parent : w->owner); }
static void h_GetAncestor(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (!w) { RET(c, 0); return; }
    uint32_t f = (uint32_t)c->rdx;
    if (f == 1) { RET(c, (w->style & 0x40000000) ? w->parent : 0x1fffe); return; }
    while ((w->style & 0x40000000) && wget(w->parent)) w = wget(w->parent);
    if (f == 3) while (wget(w->owner)) w = wget(w->owner);
    RET(c, w->id);
}
static void h_GetWindow(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (!w) { SETERR(1400); RET(c, 0); return; }
    uint32_t cmd = (uint32_t)c->rdx;
    if (cmd == 4) { RET(c, w->owner); return; }
    if (cmd == 5) { for (int i = 0; i < WMAX; i++) if (wins[i] && wins[i]->alive && wins[i]->parent == w->id && (wins[i]->style & 0x40000000)) { RET(c, wins[i]->id); return; } }
    RET(c, 0);
}
static void enum_windows(y0_ctx* c, uint64_t proc, uint64_t lp, uint64_t parent, uint32_t tid) {
    uint64_t ids[WMAX];
    int n = 0;
    for (int i = 0; i < WMAX; i++) {
        wnd* w = wins[i];
        if (!w || !w->alive) continue;
        if (parent ? !is_descendant(w->id, parent) : (w->style & 0x40000000) != 0) continue;
        if (tid && w->tid != tid) continue;
        ids[n++] = w->id;
    }
    for (int i = 0; i < n; i++) {
        uint64_t a[2] = { ids[i], lp };
        if (!(uint32_t)y0_guest_call(c, proc, 2, a)) break;
    }
}
static void h_EnumWindows(y0_ctx* c) { enum_windows(c, c->rcx, c->rdx, 0, 0); RET(c, 1); }
static void h_EnumChildWindows(y0_ctx* c) { if (c->rcx) enum_windows(c, c->rdx, c->r8, c->rcx, 0); else enum_windows(c, c->rdx, c->r8, 0, 0); RET(c, 1); }
static void h_EnumThreadWindows(y0_ctx* c) { enum_windows(c, c->rdx, c->r8, 0, (uint32_t)c->rcx); RET(c, 1); }
static void find_window(y0_ctx* c, int ansi) {
    uint16_t cn[256], tn[256];
    uint64_t cls = c->rcx, title = c->rdx;
    if (cls && !is_atom(cls)) { if (ansi) a2w_buf((const char*)cls, cn, 256); else { size_t l = w16len((const uint16_t*)cls); if (l > 255) l = 255; memcpy(cn, (void*)cls, l * 2); cn[l] = 0; } }
    if (title) { if (ansi) a2w_buf((const char*)title, tn, 256); else { size_t l = w16len((const uint16_t*)title); if (l > 255) l = 255; memcpy(tn, (void*)title, l * 2); tn[l] = 0; } }
    for (int i = 0; i < WMAX; i++) {
        wnd* w = wins[i];
        if (!w || !w->alive || (w->style & 0x40000000)) continue;
        if (cls && (!w->cls || (is_atom(cls) ? class_atom(w->cls) != cls : w16icmp(w->cls->name, cn) != 0))) continue;
        if (title && w16icmp(w->title, tn)) continue;
        RET(c, w->id);
        return;
    }
    SETERR(2);
    RET(c, 0);
}
static void h_FindWindowW(y0_ctx* c) { find_window(c, 0); }
static void h_FindWindowA(y0_ctx* c) { find_window(c, 1); }
static void h_GetWindowThreadProcessId(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (!w) { SETERR(1400); RET(c, 0); return; }
    if (c->rdx) *(uint32_t*)c->rdx = (uint32_t)getpid();
    RET(c, w->tid);
}
static void h_GetWindowPlacement(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    uint8_t* p = (uint8_t*)c->rdx;
    if (!w || !p) { SETERR(1400); RET(c, 0); return; }
    memset(p + 4, 0, 40);
    *(uint32_t*)(p + 8) = w->visible ? 1 : 0;
    int32_t r[4];
    window_rect(w, r);
    memcpy(p + 28, r, 16);
    RET(c, 1);
}
static void h_SetWindowPlacement(y0_ctx* c) {
    const uint8_t* p = (const uint8_t*)c->rdx;
    if (!p || !wget(c->rcx)) { RET(c, 0); return; }
    const int32_t* r = (const int32_t*)(p + 28);
    set_pos(c, c->rcx, r[0], r[1], r[2] - r[0], r[3] - r[1], 0x14);
    RET(c, 1);
}
static void h_GetWindowInfo(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    uint8_t* p = (uint8_t*)c->rdx;
    if (!w || !p) { SETERR(1400); RET(c, 0); return; }
    int32_t r[4], cr[4], ox, oy, l, t, rr, b;
    window_rect(w, r);
    client_origin(w, &ox, &oy);
    cr[0] = ox; cr[1] = oy; cr[2] = ox + w->w; cr[3] = oy + w->h;
    winsets(w, &l, &t, &rr, &b);
    memcpy(p + 4, r, 16);
    memcpy(p + 20, cr, 16);
    *(uint32_t*)(p + 36) = (uint32_t)w->style;
    *(uint32_t*)(p + 40) = (uint32_t)w->exstyle;
    *(uint32_t*)(p + 44) = active_hwnd == w->id;
    *(uint32_t*)(p + 48) = (uint32_t)l;
    *(uint32_t*)(p + 52) = (uint32_t)b;
    *(uint16_t*)(p + 56) = w->cls ? class_atom(w->cls) : 0;
    *(uint16_t*)(p + 58) = 0x0500;
    RET(c, 1);
}
static void h_WindowFromPoint(y0_ctx* c) { wnd* w = front_window(); RET(c, w ? w->id : 0); }
static void h_ChildWindowFromPoint(y0_ctx* c) { RET(c, wget(c->rcx) ? c->rcx : 0); }
static void h_GetTopWindow(y0_ctx* c) { if (c->rcx) { c->rdx = 5; h_GetWindow(c); return; } wnd* w = front_window(); RET(c, w ? w->id : 0); }
static void h_GetShellWindow(y0_ctx* c) { RET(c, 0x1fffd); }
static uint64_t capture_hwnd;
static void h_SetCapture(y0_ctx* c) { uint64_t o = capture_hwnd; capture_hwnd = c->rcx; RET(c, o); }
static void h_ReleaseCapture(y0_ctx* c) { capture_hwnd = 0; RET(c, 1); }
static void h_GetCapture(y0_ctx* c) { RET(c, capture_hwnd); }
static void h_TrackMouseEvent(y0_ctx* c) { RET(c, 1); }
static void h_SetActiveWindow(y0_ctx* c) { uint64_t o = active_hwnd; wnd* w = wget(c->rcx); if (w && w->visible && !user_away()) show_window(c, w, 5); RET(c, o); }
static void h_SetParent(y0_ctx* c) { wnd* w = wget(c->rcx); if (!w) { RET(c, 0); return; } uint64_t o = w->parent; w->parent = c->rdx; RET(c, o); }
static void h_GetLastActivePopup(y0_ctx* c) { RET(c, c->rcx); }
static void h_AllowSetForegroundWindow(y0_ctx* c) { RET(c, 1); }
static void h_LockSetForegroundWindow(y0_ctx* c) { RET(c, 1); }
static void h_AttachThreadInput(y0_ctx* c) { RET(c, 1); }
static void h_FlashWindow(y0_ctx* c) { RET(c, 0); }
static void h_FlashWindowEx(y0_ctx* c) { RET(c, 0); }
static void h_SetLayeredWindowAttributes(y0_ctx* c) { RET(c, 1); }
static void h_UpdateLayeredWindow(y0_ctx* c) { RET(c, 1); }
static void h_SetWindowRgn(y0_ctx* c) { RET(c, 1); }
static void h_ValidateRect(y0_ctx* c) { RET(c, 1); }
static void h_RedrawWindow(y0_ctx* c) { RET(c, 1); }
static void h_GetUpdateRect(y0_ctx* c) { if (c->rdx) put_rect(c->rdx, 0, 0, 0, 0); RET(c, 0); }
static void h_GetSysColor(y0_ctx* c) { static const uint32_t col[31] = { 0xc8c8c8, 0, 0xd1b499, 0xdbcdbf, 0xf0f0f0, 0xffffff, 0x646464, 0, 0, 0, 0xb4b4b4, 0xfcf7f4, 0xababab, 0xd77800, 0xffffff, 0xf0f0f0, 0xa0a0a0, 0x6d6d6d, 0, 0, 0xffffff, 0x696969, 0xe3e3e3, 0, 0xe1ffff, 0, 0xcc6600, 0xead1b9, 0xf2e4d7, 0xd77800, 0xf0f0f0 }; uint32_t i = (uint32_t)c->rcx; RET(c, i < 31 ? col[i] : 0); }
static void h_SetProcessDPIAware(y0_ctx* c) { RET(c, 1); }
static void h_IsProcessDPIAware(y0_ctx* c) { RET(c, 1); }
static void h_SetProcessDpiAwarenessContext(y0_ctx* c) { RET(c, 1); }
static void h_SetThreadDpiAwarenessContext(y0_ctx* c) { RET(c, (uint64_t)-1); }
static void h_GetThreadDpiAwarenessContext(y0_ctx* c) { RET(c, (uint64_t)-4); }
static void h_GetWindowDpiAwarenessContext(y0_ctx* c) { RET(c, (uint64_t)-4); }
static void h_GetAwarenessFromDpiAwarenessContext(y0_ctx* c) { RET(c, 2); }
static void h_AreDpiAwarenessContextsEqual(y0_ctx* c) { RET(c, c->rcx == c->rdx); }
static void h_IsValidDpiAwarenessContext(y0_ctx* c) { RET(c, 1); }
static void h_GetDpiForWindow(y0_ctx* c) { RET(c, 96); }
static void h_GetDpiForSystem(y0_ctx* c) { RET(c, 96); }
static void h_EnableNonClientDpiScaling(y0_ctx* c) { RET(c, 1); }
static int dpi_awareness;
static void h_GetDpiForMonitor(y0_ctx* c) {
    uint32_t *x = (uint32_t*)c->r8, *y = (uint32_t*)c->r9;
    if (!x || !y || (uint32_t)c->rdx > 2) { RET(c, 0x80070057u); return; }
    *x = *y = 96;
    RET(c, 0);
}
static void h_GetScaleFactorForMonitor(y0_ctx* c) {
    if (!c->rdx) { RET(c, 0x80070057u); return; }
    *(uint32_t*)c->rdx = 100;
    RET(c, 0);
}
static void h_SetProcessDpiAwareness(y0_ctx* c) {
    if ((uint32_t)c->rcx > 2) { RET(c, 0x80070057u); return; }
    if (dpi_awareness) { RET(c, 0x80070005u); return; }
    dpi_awareness = (int)(uint32_t)c->rcx + 1;
    RET(c, 0);
}
static void h_GetProcessDpiAwareness(y0_ctx* c) {
    if (!c->rdx) { RET(c, 0x80070057u); return; }
    *(uint32_t*)c->rdx = dpi_awareness ? (uint32_t)(dpi_awareness - 1) : 0;
    RET(c, 0);
}
static void h_SetWindowsHookExW(y0_ctx* c) { static uint64_t n = 0x60000; RET(c, ++n); }
static void h_SetWindowsHookExA(y0_ctx* c) { h_SetWindowsHookExW(c); }
static void h_UnhookWindowsHookEx(y0_ctx* c) { RET(c, 1); }
static void h_CallNextHookEx(y0_ctx* c) { RET(c, 0); }
static void h_RegisterDeviceNotificationW(y0_ctx* c) { RET(c, 0x61001); }
static void h_RegisterDeviceNotificationA(y0_ctx* c) { RET(c, 0x61001); }
static void h_UnregisterDeviceNotification(y0_ctx* c) { RET(c, 1); }
static void h_RegisterPowerSettingNotification(y0_ctx* c) { RET(c, 0x61002); }
static void h_UnregisterPowerSettingNotification(y0_ctx* c) { RET(c, 1); }
static void h_ChangeDisplaySettingsW(y0_ctx* c) { RET(c, 0); }
static void h_ChangeDisplaySettingsA(y0_ctx* c) { RET(c, 0); }
static void h_ChangeDisplaySettingsExW(y0_ctx* c) { RET(c, 0); }
static void h_ChangeDisplaySettingsExA(y0_ctx* c) { RET(c, 0); }
static void h_MonitorFromWindow(y0_ctx* c) { RET(c, 0x20000); }
static void h_MonitorFromPoint(y0_ctx* c) { RET(c, 0x20000); }
static void h_MonitorFromRect(y0_ctx* c) { RET(c, 0x20000); }
static void h_MessageBeep(y0_ctx* c) { RET(c, 1); }
static void load_string(y0_ctx* c, int ansi) {
    uint32_t id = (uint32_t)c->rdx;
    uint32_t sz;
    const uint16_t* p = (const uint16_t*)k32_resource(c->rcx, id / 16 + 1, 6, &sz);
    int32_t cap = (int32_t)c->r9;
    if (!p) { if (c->r8 && cap > 0) { if (ansi) *(char*)c->r8 = 0; else *(uint16_t*)c->r8 = 0; } RET(c, 0); return; }
    for (uint32_t i = 0; i < id % 16; i++) p += 1 + p[0];
    uint32_t n = p[0];
    if (!ansi && cap == 0) { if (c->r8) *(uint64_t*)c->r8 = (uint64_t)(p + 1); RET(c, n); return; }
    if (!c->r8 || cap <= 0) { RET(c, 0); return; }
    uint16_t* t = malloc(((size_t)n + 1) * 2);
    memcpy(t, p + 1, (size_t)n * 2);
    t[n] = 0;
    RET(c, put_str(t, (void*)c->r8, cap, ansi));
    free(t);
}
static void h_LoadStringW(y0_ctx* c) { load_string(c, 0); }
static void h_LoadStringA(y0_ctx* c) { load_string(c, 1); }
static void h_LoadAcceleratorsW(y0_ctx* c) { RET(c, 0x62001); }
static void h_LoadAcceleratorsA(y0_ctx* c) { RET(c, 0x62001); }
static void h_TranslateAcceleratorW(y0_ctx* c) { RET(c, 0); }
static void h_TranslateAcceleratorA(y0_ctx* c) { RET(c, 0); }
static void h_DestroyAcceleratorTable(y0_ctx* c) { RET(c, 1); }
static void h_CreateMenu(y0_ctx* c) { RET(c, 0x63001); }
static void h_CreatePopupMenu(y0_ctx* c) { RET(c, 0x63002); }
static void h_DestroyMenu(y0_ctx* c) { RET(c, 1); }
static void h_AppendMenuW(y0_ctx* c) { RET(c, 1); }
static void h_AppendMenuA(y0_ctx* c) { RET(c, 1); }
static void h_SetMenu(y0_ctx* c) { RET(c, 1); }
static void h_DrawMenuBar(y0_ctx* c) { RET(c, 1); }
static void h_GetMenuItemCount(y0_ctx* c) { RET(c, 0); }
static void h_DeleteMenu(y0_ctx* c) { RET(c, 1); }
static void h_RemoveMenu(y0_ctx* c) { RET(c, 1); }
static void h_MessageBoxW(y0_ctx* c) { RET(c, msgbox(cf_w((const uint16_t*)c->rdx), cf_w((const uint16_t*)c->r8), (uint32_t)c->r9, 0)); }
static void h_MessageBoxExW(y0_ctx* c) { h_MessageBoxW(c); }
static void h_MessageBoxExA(y0_ctx* c) { h_MessageBoxA(c); }
static void h_GetMonitorInfoA(y0_ctx* c) {
    uint8_t* mi = (uint8_t*)c->rdx;
    if (!mi) { RET(c, 0); return; }
    NSRect s = main_screen();
    put_rect((uint64_t)(mi + 4), 0, 0, (int32_t)s.size.width, (int32_t)s.size.height);
    put_rect((uint64_t)(mi + 20), 0, 0, (int32_t)s.size.width, (int32_t)s.size.height - 40);
    *(uint32_t*)(mi + 36) = 1;
    if (*(uint32_t*)mi >= 72) memcpy(mi + 40, "\\\\.\\DISPLAY1", 13);
    RET(c, 1);
}
static void fill_devmode(uint8_t* dm, int ansi, int32_t w, int32_t h) {
    int o = ansi ? 32 : 64, f = ansi ? 32 : 64;
    const char* nm = "\\\\.\\DISPLAY1";
    if (ansi) memcpy(dm, nm, 13); else for (int i = 0; i < 13; i++) ((uint16_t*)dm)[i] = (uint8_t)nm[i];
    *(uint16_t*)(dm + o) = 0x401;
    *(uint16_t*)(dm + o + 4) = ansi ? 156 : 220;
    *(uint32_t*)(dm + o + 8) = 0x5c00a0;
    int32_t pos[2] = { 0, 0 };
    memcpy(dm + o + 12, pos, 8);
    int b = o + 12 + 16 + 10 + f + 2;
    uint32_t bpp = 32, hz = 60, flags = 0;
    memcpy(dm + b, &bpp, 4);
    memcpy(dm + b + 4, &w, 4);
    memcpy(dm + b + 8, &h, 4);
    memcpy(dm + b + 12, &flags, 4);
    memcpy(dm + b + 16, &hz, 4);
}
static void enum_settings(y0_ctx* c, int ansi) {
    uint8_t* dm = (uint8_t*)c->r8;
    uint32_t mode = (uint32_t)c->rdx;
    int32_t modes[16][2];
    int n = y0_display_modes(modes, 16);
    int32_t w, h;
    if (mode == 0xffffffffu || mode == 0xfffffffeu) { w = modes[n - 1][0]; h = modes[n - 1][1]; }
    else if (mode < (uint32_t)n) { w = modes[mode][0]; h = modes[mode][1]; }
    else { RET(c, 0); return; }
    if (!dm) { RET(c, 0); return; }
    fill_devmode(dm, ansi, w, h);
    RET(c, 1);
}
static void h_EnumDisplaySettingsW(y0_ctx* c) { enum_settings(c, 0); }
static void h_EnumDisplaySettingsA(y0_ctx* c) { enum_settings(c, 1); }
static void h_EnumDisplaySettingsExW(y0_ctx* c) { enum_settings(c, 0); }
static void h_EnumDisplaySettingsExA(y0_ctx* c) { enum_settings(c, 1); }
static void display_device(y0_ctx* c, int ansi) {
    if ((uint32_t)c->rdx > 0) { RET(c, 0); return; }
    uint8_t* dd = (uint8_t*)c->r8;
    if (!dd) { RET(c, 0); return; }
    int mon = c->rcx != 0;
    const char* n = mon ? "\\\\.\\DISPLAY1\\Monitor0" : "\\\\.\\DISPLAY1";
    const char* d = mon ? "Generic PnP Monitor" : "Apple GPU";
    uint32_t fl = mon ? 3 : 5;
    if (ansi) {
        memset(dd + 4, 0, 160);
        snprintf((char*)dd + 4, 32, "%s", n);
        snprintf((char*)dd + 36, 128, "%s", d);
        memcpy(dd + 164, &fl, 4);
    } else {
        memset(dd + 4, 0, 320);
        for (int i = 0; n[i]; i++) ((uint16_t*)(dd + 4))[i] = (uint16_t)n[i];
        for (int i = 0; d[i]; i++) ((uint16_t*)(dd + 68))[i] = (uint16_t)d[i];
        memcpy(dd + 324, &fl, 4);
    }
    RET(c, 1);
}
static void h_EnumDisplayDevicesW(y0_ctx* c) { display_device(c, 0); }
static void h_EnumDisplayDevicesA(y0_ctx* c) { display_device(c, 1); }

void y0_post_message(uint64_t hwnd, uint32_t msg, uint64_t wp, uint64_t lp) { post(hwnd, msg, wp, lp); }

void y0_window_fullscreen(uint64_t hwnd, int on) {
    wnd* w = wget(hwnd);
    if (!w || !w->ns || getenv("Y0_WINDOWED")) return;
    NSWindow* ns = w->ns;
    void (^go)(void) = ^{
        if (user_away()) { if (on) { fs_pending = on; fs_pending_hwnd = hwnd; } return; }
        if (!!(ns.styleMask & NSWindowStyleMaskFullScreen) != !!on) [ns toggleFullScreen:nil];
    };
    if (pthread_main_np()) go(); else dispatch_async(dispatch_get_main_queue(), go);
}
int y0_client_size(uint64_t hwnd, int* cw, int* ch) {
    wnd* w = wget(hwnd);
    if (!w) return 0;
    *cw = w->w; *ch = w->h;
    return 1;
}
void* y0_metal_layer(uint64_t hwnd) {
    wnd* w = wget(hwnd);
    return w ? (__bridge void*)w->view.layer : NULL;
}

#define U(n) { "user32", #n, h_##n },
y0_hostfn y0_host_impl(const char* dll, const char* name);
typedef struct icon_obj { int used, icon, sys, w, h, hx, hy; uint32_t* px; void* ns; uint8_t* mono; } icon_obj;
static icon_obj icons[1024];
static pthread_mutex_t icon_m = PTHREAD_MUTEX_INITIALIZER;
static uint64_t gdi_call(const char* name, int n, const uint64_t* a) {
    uint64_t stk[16] = { 0 };
    y0_ctx t = { 0 };
    t.rcx = n > 0 ? a[0] : 0;
    t.rdx = n > 1 ? a[1] : 0;
    t.r8 = n > 2 ? a[2] : 0;
    t.r9 = n > 3 ? a[3] : 0;
    for (int i = 4; i < n; i++) stk[1 + i] = a[i];
    t.rsp = (uint64_t)stk;
    y0_host_impl("gdi32", name)(&t);
    return t.rax;
}
static uint64_t icon_handle(int i) { return 0x10000u + (uint64_t)i * 4 + 3; }
static icon_obj* icon_get(uint64_t h) {
    if (h < 0x10003 || (h - 0x10003) % 4) return NULL;
    uint64_t i = (h - 0x10003) / 4;
    return i < 1024 && icons[i].used ? &icons[i] : NULL;
}
static uint64_t icon_new(int icon, int w, int h, int hx, int hy, uint32_t* px, int sys) {
    pthread_mutex_lock(&icon_m);
    int i = 1;
    while (i < 1024 && icons[i].used) i++;
    if (i == 1024) { pthread_mutex_unlock(&icon_m); free(px); SETERR(8); return 0; }
    icons[i] = (icon_obj){ 1, icon, sys, w, h, hx, hy, px, NULL, NULL };
    pthread_mutex_unlock(&icon_m);
    return icon_handle(i);
}
static NSCursor* sys_cursor(int id) {
    switch (id) {
    case 32513: return [NSCursor IBeamCursor];
    case 32515: return [NSCursor crosshairCursor];
    case 32516: return [NSCursor resizeUpCursor];
    case 32642: case 32643: case 32646: return [NSCursor closedHandCursor];
    case 32644: return [NSCursor resizeLeftRightCursor];
    case 32645: return [NSCursor resizeUpDownCursor];
    case 32648: return [NSCursor operationNotAllowedCursor];
    case 32649: return [NSCursor pointingHandCursor];
    case 32651: return [NSCursor contextualMenuCursor];
    default: return [NSCursor arrowCursor];
    }
}
static NSCursor* icon_cursor(icon_obj* o) {
    if (o->ns) return (__bridge NSCursor*)o->ns;
    NSCursor* r;
    if (o->sys) r = sys_cursor(o->sys);
    else {
        NSBitmapImageRep* rep = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:o->w pixelsHigh:o->h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bitmapFormat:NSBitmapFormatAlphaNonpremultiplied bytesPerRow:o->w * 4 bitsPerPixel:32];
        uint8_t* d = rep.bitmapData;
        for (int i = 0; i < o->w * o->h; i++) {
            uint32_t p = o->px[i];
            d[i * 4] = (uint8_t)(p >> 16);
            d[i * 4 + 1] = (uint8_t)(p >> 8);
            d[i * 4 + 2] = (uint8_t)p;
            d[i * 4 + 3] = (uint8_t)(p >> 24);
        }
        NSImage* im = [[NSImage alloc] initWithSize:NSMakeSize(o->w, o->h)];
        [im addRepresentation:rep];
        r = [[NSCursor alloc] initWithImage:im hotSpot:NSMakePoint(o->hx, o->hy)];
    }
    o->ns = (__bridge_retained void*)r;
    return r;
}
static void cursor_show_current(void) {
    pthread_mutex_lock(&icon_m);
    icon_obj* o = icon_get(cur_cursor);
    NSCursor* n = nil;
    if (o) n = icon_cursor(o);
    pthread_mutex_unlock(&icon_m);
    static int hidden_null;
    if (!o && !hidden_null) { [NSCursor hide]; hidden_null = 1; }
    if (o && hidden_null) { [NSCursor unhide]; hidden_null = 0; }
    if (n) [n set];
}
static uint32_t* decode_image(const void* data, size_t n, int* w, int* h) {
    NSData* d = [NSData dataWithBytes:data length:n];
    NSBitmapImageRep* src = nil;
    for (NSImageRep* r in [NSBitmapImageRep imageRepsWithData:d]) if ([r isKindOfClass:[NSBitmapImageRep class]]) { src = (NSBitmapImageRep*)r; break; }
    if (!src) return NULL;
    int W = (int)src.pixelsWide, H = (int)src.pixelsHigh;
    CGImageRef img = src.CGImage;
    if (!img || W <= 0 || H <= 0) return NULL;
    uint32_t* px = calloc((size_t)W * H, 4);
    CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef cg = CGBitmapContextCreate(px, (size_t)W, (size_t)H, 8, (size_t)W * 4, cs, kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little);
    CGColorSpaceRelease(cs);
    if (!cg) { free(px); return NULL; }
    CGContextSetBlendMode(cg, kCGBlendModeCopy);
    CGContextDrawImage(cg, CGRectMake(0, 0, W, H), img);
    CGContextRelease(cg);
    for (size_t i = 0; i < (size_t)W * H; i++) {
        uint32_t v = px[i], a = v >> 24;
        if (a && a != 255) {
            uint32_t r = ((v >> 16) & 255) * 255 / a, g = ((v >> 8) & 255) * 255 / a, bl = (v & 255) * 255 / a;
            px[i] = a << 24 | (r > 255 ? 255 : r) << 16 | (g > 255 ? 255 : g) << 8 | (bl > 255 ? 255 : bl);
        }
    }
    *w = W;
    *h = H;
    return px;
}
static uint64_t icon_from_entry(const uint8_t* res, uint32_t sz, int cursor) {
    if (!res || sz < 8) return 0;
    int hx = 0, hy = 0;
    if (cursor) { hx = *(const uint16_t*)res; hy = *(const uint16_t*)(res + 2); res += 4; sz -= 4; }
    int w = 0, h = 0;
    uint32_t* px = NULL;
    @autoreleasepool {
        if (sz > 8 && !memcmp(res, "\x89PNG", 4)) px = decode_image(res, sz, &w, &h);
        else {
            uint8_t* f = calloc(1, 22 + sz);
            const int32_t* bih = (const int32_t*)res;
            int bw = bih[1], bh = bih[2] / 2, bpp = *(const uint16_t*)(res + 14);
            f[2] = cursor ? 2 : 1;
            f[4] = 1;
            f[6] = (uint8_t)bw;
            f[7] = (uint8_t)bh;
            *(uint16_t*)(f + 10) = cursor ? (uint16_t)hx : 1;
            *(uint16_t*)(f + 12) = cursor ? (uint16_t)hy : (uint16_t)bpp;
            *(uint32_t*)(f + 14) = sz;
            *(uint32_t*)(f + 18) = 22;
            memcpy(f + 22, res, sz);
            px = decode_image(f, 22 + sz, &w, &h);
            free(f);
        }
    }
    if (!px) { fprintf(stderr, "[y0 user32] icon resource could not be decoded\n"); SETERR(1813); return 0; }
    return icon_new(!cursor, w, h, hx, hy, px, 0);
}
static uint64_t load_group(uint64_t mod, uint64_t name, int cursor, int want) {
    uint32_t gsz = 0;
    const uint8_t* g = k32_resource(mod, name, cursor ? 12 : 14, &gsz);
    if (!g || gsz < 6) { SETERR(1813); return 0; }
    int n = *(const uint16_t*)(g + 4), best = -1, bestd = 1 << 30;
    for (int i = 0; i < n && 6 + 14 * (i + 1) <= (int)gsz; i++) {
        const uint8_t* e = g + 6 + 14 * i;
        int w = cursor ? *(const uint16_t*)e : (e[0] ? e[0] : 256);
        int d = abs(w - want) * 2 + (w < want);
        if (d < bestd) { bestd = d; best = i; }
    }
    if (best < 0) { SETERR(1813); return 0; }
    uint16_t id = *(const uint16_t*)(g + 6 + 14 * best + 12);
    uint32_t sz = 0;
    const uint8_t* r = k32_resource(mod, id, cursor ? 1 : 3, &sz);
    if (!r) { SETERR(1813); return 0; }
    return icon_from_entry(r, sz, cursor);
}
static uint64_t sys_icons[64];
static uint64_t load_cursor_icon(uint64_t mod, uint64_t name, int cursor, int want) {
    if (!mod) {
        if (name >> 16) { SETERR(1814); return 0; }
        int id = (int)name;
        int ok = cursor ? (id >= 32512 && id <= 32516) || (id >= 32640 && id <= 32651 && id != 32647) : (id >= 32512 && id <= 32518);
        if (!ok) { SETERR(1814); return 0; }
        int slot = (cursor ? id - 32512 : id - 32512 + 40) & 63;
        pthread_mutex_lock(&icon_m);
        uint64_t h = sys_icons[slot];
        pthread_mutex_unlock(&icon_m);
        if (h) return h;
        uint32_t* px = calloc(32 * 32, 4);
        h = icon_new(!cursor, 32, 32, 0, 0, px, cursor ? id : 0);
        pthread_mutex_lock(&icon_m);
        if (sys_icons[slot]) { uint64_t o = h; h = sys_icons[slot]; icon_obj* x = icon_get(o); if (x) { free(x->px); x->used = 0; } }
        else sys_icons[slot] = h;
        pthread_mutex_unlock(&icon_m);
        return h;
    }
    return load_group(mod, name, cursor, want);
}
static uint64_t name_a2w(uint64_t p, uint16_t* buf) {
    if (!(p >> 16)) return p;
    const char* s = (const char*)p;
    if (s[0] == '#') return (uint64_t)strtoul(s + 1, NULL, 10);
    k32_a2w(s, -1, buf, 256);
    return (uint64_t)buf;
}
static void h_LoadCursorW(y0_ctx* c) { RET(c, load_cursor_icon(c->rcx, c->rdx, 1, 32)); }
static void h_LoadIconW(y0_ctx* c) { RET(c, load_cursor_icon(c->rcx, c->rdx, 0, 32)); }
static void h_LoadCursorA(y0_ctx* c) { uint16_t b[256]; RET(c, load_cursor_icon(c->rcx, name_a2w(c->rdx, b), 1, 32)); }
static void h_LoadIconA(y0_ctx* c) { uint16_t b[256]; RET(c, load_cursor_icon(c->rcx, name_a2w(c->rdx, b), 0, 32)); }
static uint64_t load_file_image(const char* hp, uint32_t type) {
    FILE* f = fopen(hp, "rb");
    if (!f) { SETERR(2); return 0; }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t* d = malloc((size_t)(n > 0 ? n : 1));
    size_t got = fread(d, 1, (size_t)(n > 0 ? n : 0), f);
    fclose(f);
    uint64_t r = 0;
    if (type == 0) {
        if (got > 54 && d[0] == 'B' && d[1] == 'M') {
            const uint8_t* bmi = d + 14;
            void* bits = NULL;
            uint64_t a[6] = { 0, (uint64_t)bmi, 0, (uint64_t)&bits, 0, 0 };
            r = gdi_call("CreateDIBSection", 6, a);
            uint32_t off = *(const uint32_t*)(d + 10);
            int32_t bw = *(const int32_t*)(bmi + 4), bh = *(const int32_t*)(bmi + 8);
            int bpp = *(const uint16_t*)(bmi + 14);
            size_t stride = (size_t)((bw * bpp + 31) / 32) * 4, need = stride * (size_t)(bh < 0 ? -bh : bh);
            if (r && bits && off + need <= got) memcpy(bits, d + off, need);
        }
        if (!r) SETERR(1812);
    } else {
        int hx = 0, hy = 0;
        if (got > 22 && type == 2) { hx = *(const uint16_t*)(d + 10); hy = *(const uint16_t*)(d + 12); }
        int w = 0, h = 0;
        uint32_t* px = NULL;
        @autoreleasepool { px = got > 6 ? decode_image(d, got, &w, &h) : NULL; }
        if (px) r = icon_new(type == 1, w, h, hx, hy, px, 0);
        else SETERR(1812);
    }
    free(d);
    return r;
}
static uint64_t load_bitmap_res(uint64_t mod, uint64_t name) {
    uint32_t sz = 0;
    const uint8_t* bmi = k32_resource(mod, name, 2, &sz);
    if (!bmi) { SETERR(1814); return 0; }
    void* bits = NULL;
    uint64_t a[6] = { 0, (uint64_t)bmi, 0, (uint64_t)&bits, 0, 0 };
    uint64_t r = gdi_call("CreateDIBSection", 6, a);
    uint32_t hs = *(const uint32_t*)bmi;
    int32_t bw = *(const int32_t*)(bmi + 4), bh = *(const int32_t*)(bmi + 8);
    int bpp = *(const uint16_t*)(bmi + 14);
    uint32_t used = *(const uint32_t*)(bmi + 32), comp = *(const uint32_t*)(bmi + 16);
    uint32_t pal = bpp <= 8 ? (used ? used : 1u << bpp) * 4 : comp == 3 && hs == 40 ? 12 : 0;
    size_t stride = (size_t)((bw * bpp + 31) / 32) * 4, need = stride * (size_t)(bh < 0 ? -bh : bh);
    if (r && bits && hs + pal + need <= sz) memcpy(bits, bmi + hs + pal, need);
    return r;
}
static uint64_t load_image(uint64_t mod, uint64_t name, uint32_t type, int cx, uint32_t fl) {
    if (type > 2) { SETERR(87); return 0; }
    if (fl & 0x10) {
        char hp[1024], u[1024] = "";
        if (name >> 16) k32_w2u((const uint16_t*)name, u, sizeof u);
        if (!u[0] || !k32_to_host(u, hp)) { SETERR(2); return 0; }
        return load_file_image(hp, type);
    }
    if (type == 0) {
        if (!mod && !(name >> 16) && name >= 32734) { fprintf(stderr, "[y0 user32] LoadImage OEM bitmap %u has no macOS equivalent\n", (unsigned)name); SETERR(1814); return 0; }
        return load_bitmap_res(mod, name);
    }
    return load_cursor_icon(mod, name, type == 2, cx ? cx : 32);
}
static void h_SendInput(y0_ctx* c) {
    uint32_t n = (uint32_t)c->rcx, sz = (uint32_t)c->r8;
    const uint8_t* in = (const uint8_t*)c->rdx;
    if (sz != 40 || !in) { SETERR(87); RET(c, 0); return; }
    wnd* w = front_window();
    uint64_t h = w ? w->id : 0;
    for (uint32_t i = 0; i < n; i++, in += 40) {
        uint32_t type = *(const uint32_t*)in;
        if (type == 1) {
            uint16_t vk = *(const uint16_t*)(in + 8), sc = *(const uint16_t*)(in + 10);
            uint32_t fl = *(const uint32_t*)(in + 12);
            int down = !(fl & 2);
            if (fl & 4) { if (down && h) ipost(h, WM_CHAR, sc, 1); continue; }
            if (fl & 1) sc |= 0x100;
            if (!(fl & 8)) sc = vk_scan((uint8_t)vk);
            if (vk < 256) { if (down && !keystate[vk]) keytoggle[vk] ^= 1; keystate[vk] = (uint8_t)down; }
            y0_di_key(dik_of(sc), down);
            if (h) { raw_kpost(h, sc, down, (uint8_t)vk); ipost(h, down ? WM_KEYDOWN : WM_KEYUP, vk, key_lparam(sc) | (down ? 0 : 3ull << 30)); }
        } else if (type == 0) {
            int32_t dx = *(const int32_t*)(in + 8), dy = *(const int32_t*)(in + 12);
            uint32_t fl = *(const uint32_t*)(in + 20);
            if ((fl & 1) && !(fl & 0x8000) && h) move_post(h, dx, dy);
            static const uint32_t bits[] = { 2, 4, 8, 0x10, 0x20, 0x40 }, msgs[] = { WM_LBUTTONDOWN, WM_LBUTTONUP, WM_RBUTTONDOWN, WM_RBUTTONUP, 0x207, 0x208 };
            static const uint8_t vks[] = { 1, 1, 2, 2, 4, 4 }, mk[] = { 1, 1, 2, 2, 0x10, 0x10 };
            for (int k = 0; k < 6; k++) if (fl & bits[k]) { keystate[vks[k]] = !(k & 1); if (h) ipost(h, msgs[k], !(k & 1) ? mk[k] : 0, 0); }
        } else { SETERR(87); RET(c, i); return; }
    }
    RET(c, n);
}
static void h_LoadCursorFromFileW(y0_ctx* c) { RET(c, load_image(0, c->rcx, 2, 0, 0x10)); }
static void h_LoadImageW(y0_ctx* c) { RET(c, load_image(c->rcx, c->rdx, (uint32_t)c->r8, (int)c->r9, (uint32_t)ARG(c, 5))); }
static void h_LoadImageA(y0_ctx* c) {
    uint16_t b[1024];
    uint64_t n = c->rdx;
    if ((uint32_t)ARG(c, 5) & 0x10) { if (n) k32_a2w((const char*)n, -1, b, 1024); n = n ? (uint64_t)b : 0; }
    else n = name_a2w(n, b);
    RET(c, load_image(c->rcx, n, (uint32_t)c->r8, (int)c->r9, (uint32_t)ARG(c, 5)));
}
static void h_SetCursor(y0_ctx* c) {
    uint64_t h = c->rcx;
    if (h && !icon_get(h)) { SETERR(1402); RET(c, 0); return; }
    uint64_t o = cur_cursor;
    cur_cursor = h;
    if (o != h) { if (pthread_main_np()) cursor_show_current(); else dispatch_async(dispatch_get_main_queue(), ^{ cursor_show_current(); }); }
    RET(c, o);
}
static void h_GetCursor(y0_ctx* c) { RET(c, cur_cursor); }
static void destroy_icon(y0_ctx* c) {
    pthread_mutex_lock(&icon_m);
    icon_obj* o = icon_get(c->rcx);
    int shared = 0;
    for (int i = 0; o && i < 64; i++) shared |= sys_icons[i] == c->rcx;
    if (!o) { pthread_mutex_unlock(&icon_m); SETERR(1402); RET(c, 0); return; }
    if (!shared && c->rcx != cur_cursor) {
        free(o->px);
        free(o->mono);
        if (o->ns) { void* n = o->ns; dispatch_async(dispatch_get_main_queue(), ^{ CFBridgingRelease(n); }); }
        memset(o, 0, sizeof *o);
    }
    pthread_mutex_unlock(&icon_m);
    RET(c, 1);
}
static void h_DestroyCursor(y0_ctx* c) { destroy_icon(c); }
static void h_DestroyIcon(y0_ctx* c) { destroy_icon(c); }
static uint32_t* bitmap_pixels(uint64_t hbm, int* w, int* h) {
    uint8_t bm[32] = { 0 };
    uint64_t a[7] = { hbm, 32, (uint64_t)bm };
    if (!hbm || !gdi_call("GetObjectW", 3, a)) return NULL;
    int W = *(int32_t*)(bm + 4), H = *(int32_t*)(bm + 8);
    if (W <= 0 || H <= 0) return NULL;
    uint32_t* px = calloc((size_t)W * H, 4);
    uint8_t bi[44] = { 0 };
    *(uint32_t*)bi = 40;
    *(int32_t*)(bi + 4) = W;
    *(int32_t*)(bi + 8) = -H;
    *(uint16_t*)(bi + 12) = 1;
    *(uint16_t*)(bi + 14) = 32;
    uint64_t dc = gdi_call("CreateCompatibleDC", 1, (uint64_t[1]){ 0 });
    uint64_t g[7] = { dc, hbm, 0, (uint64_t)H, (uint64_t)px, (uint64_t)bi, 0 };
    uint64_t lines = gdi_call("GetDIBits", 7, g);
    gdi_call("DeleteDC", 1, (uint64_t[1]){ dc });
    if (!lines) { free(px); return NULL; }
    *w = W;
    *h = H;
    return px;
}
static void h_CreateIconIndirect(y0_ctx* c) {
    const uint8_t* ii = (const uint8_t*)c->rcx;
    if (!ii) { SETERR(87); RET(c, 0); return; }
    int icon = *(const int32_t*)ii;
    int hx = icon ? 0 : (int)*(const uint32_t*)(ii + 4), hy = icon ? 0 : (int)*(const uint32_t*)(ii + 8);
    uint64_t hmask = *(const uint64_t*)(ii + 16), hcol = *(const uint64_t*)(ii + 24);
    int mw = 0, mh = 0, cw = 0, ch = 0;
    uint32_t* mask = bitmap_pixels(hmask, &mw, &mh);
    if (!mask) { SETERR(87); RET(c, 0); return; }
    uint32_t* col = hcol ? bitmap_pixels(hcol, &cw, &ch) : NULL;
    int w = mw, h = col ? ch : mh / 2;
    if (icon) { hx = w / 2; hy = h / 2; }
    uint32_t* px = calloc((size_t)w * h, 4);
    int alpha = 0;
    for (int i = 0; col && i < w * h; i++) alpha |= (col[i] >> 24) != 0;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int and1 = (mask[y * mw + x] & 0xffffff) != 0;
        uint32_t p;
        if (col) {
            uint32_t v = col[y * cw + x];
            p = alpha ? v : and1 ? 0 : (v | 0xff000000u);
        } else {
            int xor1 = (mask[(y + h) * mw + x] & 0xffffff) != 0;
            p = and1 ? (xor1 ? 0xff000000u : 0) : (xor1 ? 0xffffffffu : 0xff000000u);
        }
        px[y * w + x] = p;
    }
    free(mask);
    free(col);
    RET(c, icon_new(icon, w, h, hx, hy, px, 0));
}
static void h_CreateCursor(y0_ctx* c) {
    int hx = (int)c->rdx, hy = (int)c->r8, w = (int)c->r9, h = (int)ARG(c, 4);
    const uint8_t* andp = (const uint8_t*)ARG(c, 5), *xorp = (const uint8_t*)ARG(c, 6);
    if (w <= 0 || h <= 0 || !andp || !xorp) { SETERR(87); RET(c, 0); return; }
    int stride = ((w + 15) / 16) * 2;
    uint32_t* px = calloc((size_t)w * h, 4);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int a = (andp[y * stride + x / 8] >> (7 - x % 8)) & 1, b = (xorp[y * stride + x / 8] >> (7 - x % 8)) & 1;
        px[y * w + x] = a ? (b ? 0xff000000u : 0) : (b ? 0xffffffffu : 0xff000000u);
    }
    uint8_t* mono = malloc((size_t)stride * h * 2);
    memcpy(mono, andp, (size_t)stride * h);
    memcpy(mono + (size_t)stride * h, xorp, (size_t)stride * h);
    uint64_t r = icon_new(0, w, h, hx, hy, px, 0);
    icon_obj* o = icon_get(r);
    if (o) o->mono = mono; else free(mono);
    RET(c, r);
}
static void h_CopyIcon(y0_ctx* c) {
    pthread_mutex_lock(&icon_m);
    icon_obj* o = icon_get(c->rcx);
    if (!o) { pthread_mutex_unlock(&icon_m); SETERR(1402); RET(c, 0); return; }
    icon_obj t = *o;
    pthread_mutex_unlock(&icon_m);
    uint32_t* px = malloc((size_t)t.w * t.h * 4);
    memcpy(px, t.px, (size_t)t.w * t.h * 4);
    uint8_t* mono = NULL;
    size_t ml = (size_t)((t.w + 15) / 16) * 2 * t.h * 2;
    if (t.mono) { mono = malloc(ml); memcpy(mono, t.mono, ml); }
    uint64_t r = icon_new(t.icon, t.w, t.h, t.hx, t.hy, px, t.sys);
    icon_obj* n = icon_get(r);
    if (n) n->mono = mono; else free(mono);
    RET(c, r);
}
static void h_CopyImage(y0_ctx* c) {
    uint32_t type = (uint32_t)c->rdx, flags = (uint32_t)ARG(c, 4);
    int cx = (int)(int32_t)c->r8, cy = (int)(int32_t)c->r9;
    if (type == 0) y0_fatal("user32!CopyImage: IMAGE_BITMAP copies are not implemented");
    if (type != 1 && type != 2) { SETERR(87); RET(c, 0); return; }
    pthread_mutex_lock(&icon_m);
    icon_obj* o = icon_get(c->rcx);
    if (!o) { pthread_mutex_unlock(&icon_m); SETERR(1402); RET(c, 0); return; }
    icon_obj t = *o;
    int W = cx > 0 ? cx : t.w, H = cy > 0 ? cy : t.h;
    if ((flags & 4) && W == t.w && H == t.h) { pthread_mutex_unlock(&icon_m); RET(c, c->rcx); return; }
    uint32_t* px = malloc((size_t)W * H * 4);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) px[y * W + x] = t.px[(y * t.h / H) * t.w + x * t.w / W];
    uint8_t* mono = NULL;
    if (t.mono) {
        size_t sr = (size_t)((t.w + 15) / 16) * 2, dr = (size_t)((W + 15) / 16) * 2;
        mono = calloc(dr * H * 2, 1);
        for (int y = 0; y < H * 2; y++) {
            int sy = (y % H) * t.h / H + (y >= H ? t.h : 0);
            for (int x = 0; x < W; x++) {
                int sx = x * t.w / W;
                if (t.mono[sy * sr + sx / 8] & (0x80 >> (sx & 7))) mono[y * dr + x / 8] |= (uint8_t)(0x80 >> (x & 7));
            }
        }
    }
    pthread_mutex_unlock(&icon_m);
    uint64_t r = icon_new(t.icon, W, H, t.hx * W / (t.w ? t.w : 1), t.hy * H / (t.h ? t.h : 1), px, 0);
    icon_obj* n = icon_get(r);
    if (n) n->mono = mono; else free(mono);
    if (r && (flags & 8)) { y0_ctx d = *c; destroy_icon(&d); }
    RET(c, r);
}
static void h_GetIconInfo(y0_ctx* c) {
    pthread_mutex_lock(&icon_m);
    icon_obj* o = icon_get(c->rcx);
    if (!o || !c->rdx) { pthread_mutex_unlock(&icon_m); SETERR(o ? 998 : 1402); RET(c, 0); return; }
    icon_obj t = *o;
    uint32_t* px = malloc((size_t)t.w * t.h * 4);
    memcpy(px, t.px, (size_t)t.w * t.h * 4);
    int ms = ((t.w + 15) / 16) * 2;
    if (t.mono) {
        uint64_t a[5] = { (uint64_t)t.w, (uint64_t)t.h * 2, 1, 1, (uint64_t)t.mono };
        uint64_t hm = gdi_call("CreateBitmap", 5, a);
        pthread_mutex_unlock(&icon_m);
        free(px);
        uint8_t* ii = (uint8_t*)c->rdx;
        *(int32_t*)ii = 0;
        *(uint32_t*)(ii + 4) = (uint32_t)t.hx;
        *(uint32_t*)(ii + 8) = (uint32_t)t.hy;
        *(uint64_t*)(ii + 16) = hm;
        *(uint64_t*)(ii + 24) = 0;
        RET(c, 1);
        return;
    }
    pthread_mutex_unlock(&icon_m);
    uint8_t* m = calloc((size_t)ms, (size_t)t.h);
    for (int y = 0; y < t.h; y++) for (int x = 0; x < t.w; x++) if (!(px[y * t.w + x] >> 24)) m[y * ms + x / 8] |= (uint8_t)(0x80 >> (x % 8));
    uint64_t a[5] = { (uint64_t)t.w, (uint64_t)t.h, 1, 1, (uint64_t)m };
    uint64_t hm = gdi_call("CreateBitmap", 5, a);
    uint64_t b[5] = { (uint64_t)t.w, (uint64_t)t.h, 1, 32, (uint64_t)px };
    uint64_t hc = gdi_call("CreateBitmap", 5, b);
    free(m);
    free(px);
    uint8_t* ii = (uint8_t*)c->rdx;
    *(int32_t*)ii = t.icon;
    *(uint32_t*)(ii + 4) = (uint32_t)(t.icon ? t.w / 2 : t.hx);
    *(uint32_t*)(ii + 8) = (uint32_t)(t.icon ? t.h / 2 : t.hy);
    *(uint64_t*)(ii + 16) = hm;
    *(uint64_t*)(ii + 24) = hc;
    RET(c, 1);
}
static void h_DrawIconEx(y0_ctx* c) {
    uint64_t dc = c->rcx;
    int x = (int)c->rdx, y = (int)c->r8, cx = (int)ARG(c, 4), cy = (int)ARG(c, 5);
    pthread_mutex_lock(&icon_m);
    icon_obj* o = icon_get(c->r9);
    if (!o) { pthread_mutex_unlock(&icon_m); SETERR(1402); RET(c, 0); return; }
    icon_obj t = *o;
    uint32_t* px = malloc((size_t)t.w * t.h * 4);
    for (int i = 0; i < t.w * t.h; i++) {
        uint32_t p = t.px[i], a = p >> 24;
        px[i] = a << 24 | ((p >> 16 & 255) * a / 255) << 16 | ((p >> 8 & 255) * a / 255) << 8 | (p & 255) * a / 255;
    }
    pthread_mutex_unlock(&icon_m);
    if (!cx) cx = t.w;
    if (!cy) cy = t.h;
    uint8_t bi[40] = { 0 };
    *(uint32_t*)bi = 40;
    *(int32_t*)(bi + 4) = t.w;
    *(int32_t*)(bi + 8) = -t.h;
    *(uint16_t*)(bi + 12) = 1;
    *(uint16_t*)(bi + 14) = 32;
    void* bits = NULL;
    uint64_t a[6] = { 0, (uint64_t)bi, 0, (uint64_t)&bits, 0, 0 };
    uint64_t hb = gdi_call("CreateDIBSection", 6, a);
    if (!hb || !bits) { free(px); SETERR(8); RET(c, 0); return; }
    memcpy(bits, px, (size_t)t.w * t.h * 4);
    free(px);
    uint64_t mdc = gdi_call("CreateCompatibleDC", 1, (uint64_t[1]){ dc });
    uint64_t old = gdi_call("SelectObject", 2, (uint64_t[2]){ mdc, hb });
    uint64_t ab[11] = { dc, (uint64_t)x, (uint64_t)y, (uint64_t)cx, (uint64_t)cy, mdc, 0, 0, (uint64_t)t.w, (uint64_t)t.h, 0x01ff0000u };
    uint64_t r = gdi_call("GdiAlphaBlend", 11, ab);
    gdi_call("SelectObject", 2, (uint64_t[2]){ mdc, old });
    gdi_call("DeleteDC", 1, (uint64_t[1]){ mdc });
    gdi_call("DeleteObject", 1, (uint64_t[1]){ hb });
    RET(c, r ? 1 : 0);
}
static void h_DrawIcon(y0_ctx* c) {
    uint64_t stk[12] = { 0 };
    y0_ctx t = *c;
    t.rsp = (uint64_t)stk;
    stk[9] = 3;
    h_DrawIconEx(&t);
    RET(c, t.rax);
}
static uint64_t kcall(const char* name, uint64_t a, uint64_t b) {
    static y0_hostfn fn[8];
    static const char* names[8] = { "GlobalAlloc", "GlobalLock", "GlobalUnlock", "GlobalSize", "GlobalFree" };
    int i = 0;
    while (i < 5 && strcmp(names[i], name)) i++;
    if (!fn[i]) fn[i] = y0_host_impl("kernel32", name);
    y0_ctx t = { 0 };
    t.rcx = a;
    t.rdx = b;
    fn[i](&t);
    return t.rax;
}
typedef struct { uint32_t fmt; uint64_t h; } clipent;
static pthread_mutex_t clip_m = PTHREAD_MUTEX_INITIALIZER;
static uint32_t clip_tid;
static int clip_is_open;
static uint64_t clip_hwnd, clip_owner;
static clipent clips[64], synth[16];
static int nclips, nsynth;
static long clip_change = -1;
static char clip_names[256][128];
static int nclipnames;

static uint32_t my_tid(void) { return k32_self()->tid; }
static long pb_count(void) { @autoreleasepool { return (long)[NSPasteboard generalPasteboard].changeCount; } }
static int ours(void) { return clip_change >= 0 && pb_count() == clip_change; }
static NSString* pb_text(void) {
    @autoreleasepool {
        NSString* s = [[NSPasteboard generalPasteboard] stringForType:NSPasteboardTypeString];
        return s ? [s copy] : nil;
    }
}
static int text_fmt(uint32_t f) { return f == 1 || f == 7 || f == 13 || f == 16; }
static int fmt_present(uint32_t f) {
    if (ours()) {
        for (int i = 0; i < nclips; i++) if (clips[i].fmt == f) return 1;
        if (text_fmt(f)) for (int i = 0; i < nclips; i++) if (text_fmt(clips[i].fmt)) return 1;
        return 0;
    }
    return text_fmt(f) && pb_text() != nil;
}
static void free_synth(void) {
    for (int i = 0; i < nsynth; i++) kcall("GlobalFree", synth[i].h, 0);
    nsynth = 0;
}
static int clip_mine(void) { return clip_is_open; }
static void h_OpenClipboard(y0_ctx* c) {
    pthread_mutex_lock(&clip_m);
    if (clip_is_open && clip_hwnd && clip_hwnd != c->rcx) { pthread_mutex_unlock(&clip_m); SETERR(5); RET(c, 0); return; }
    clip_is_open = 1;
    clip_tid = my_tid();
    clip_hwnd = c->rcx;
    pthread_mutex_unlock(&clip_m);
    RET(c, 1);
}
static void h_CloseClipboard(y0_ctx* c) {
    pthread_mutex_lock(&clip_m);
    if (!clip_mine()) { pthread_mutex_unlock(&clip_m); SETERR(1418); RET(c, 0); return; }
    clip_is_open = 0;
    clip_hwnd = 0;
    pthread_mutex_unlock(&clip_m);
    RET(c, 1);
}
static void h_EmptyClipboard(y0_ctx* c) {
    pthread_mutex_lock(&clip_m);
    if (!clip_mine()) { pthread_mutex_unlock(&clip_m); SETERR(1418); RET(c, 0); return; }
    for (int i = 0; i < nclips; i++) if (clips[i].h) kcall("GlobalFree", clips[i].h, 0);
    nclips = 0;
    free_synth();
    @autoreleasepool { clip_change = (long)[[NSPasteboard generalPasteboard] clearContents]; }
    clip_owner = clip_hwnd;
    pthread_mutex_unlock(&clip_m);
    RET(c, 1);
}
static NSString* handle_text(uint32_t fmt, uint64_t h) {
    if (!h) return nil;
    void* p = (void*)kcall("GlobalLock", h, 0);
    if (!p) return nil;
    uint64_t sz = kcall("GlobalSize", h, 0);
    NSString* s = nil;
    if (fmt == 13) {
        const uint16_t* w = p;
        size_t n = 0;
        while (n * 2 + 1 < sz && w[n]) n++;
        s = [[NSString alloc] initWithCharacters:w length:n];
    } else {
        const char* a = p;
        size_t n = strnlen(a, (size_t)sz);
        uint16_t* w = malloc((n + 1) * 2);
        int k = k32_a2w(a, (int)n, w, (int)n + 1);
        s = [[NSString alloc] initWithCharacters:w length:(NSUInteger)(k > 0 ? k : 0)];
        free(w);
    }
    kcall("GlobalUnlock", h, 0);
    return s;
}
static void h_SetClipboardData(y0_ctx* c) {
    uint32_t fmt = (uint32_t)c->rcx;
    uint64_t h = c->rdx;
    pthread_mutex_lock(&clip_m);
    if (!clip_mine()) { pthread_mutex_unlock(&clip_m); SETERR(1418); RET(c, 0); return; }
    if (!ours()) {
        @autoreleasepool { clip_change = (long)[[NSPasteboard generalPasteboard] clearContents]; }
        nclips = 0;
    }
    int k = 0;
    while (k < nclips && clips[k].fmt != fmt) k++;
    if (k == nclips && nclips < 64) nclips++;
    if (k < nclips) {
        if (clips[k].h && clips[k].h != h && clips[k].fmt == fmt) kcall("GlobalFree", clips[k].h, 0);
        clips[k] = (clipent){ fmt, h };
    }
    free_synth();
    if (text_fmt(fmt) && fmt != 16 && h) {
        NSString* s = handle_text(fmt, h);
        if (s) @autoreleasepool {
            NSPasteboard* pb = [NSPasteboard generalPasteboard];
            [pb setString:s forType:NSPasteboardTypeString];
            clip_change = (long)pb.changeCount;
        }
    }
    pthread_mutex_unlock(&clip_m);
    RET(c, h);
}
static uint64_t text_handle(uint32_t fmt, NSString* s) {
    NSUInteger n = s.length;
    uint16_t* w = malloc((n + 1) * 2);
    [s getCharacters:w range:NSMakeRange(0, n)];
    w[n] = 0;
    uint64_t h;
    if (fmt == 13) {
        h = kcall("GlobalAlloc", 0x42, (n + 1) * 2);
        void* p = (void*)kcall("GlobalLock", h, 0);
        memcpy(p, w, (n + 1) * 2);
    } else if (fmt == 16) {
        h = kcall("GlobalAlloc", 0x42, 4);
        uint32_t* p = (uint32_t*)kcall("GlobalLock", h, 0);
        static y0_hostfn lc;
        if (!lc) lc = y0_host_impl("kernel32", "GetUserDefaultLCID");
        y0_ctx t = { 0 };
        lc(&t);
        *p = (uint32_t)t.rax;
    } else {
        int need = k32_w2a(w, (int)n + 1, NULL, 0);
        h = kcall("GlobalAlloc", 0x42, (uint64_t)(need > 0 ? need : 1));
        char* p = (char*)kcall("GlobalLock", h, 0);
        k32_w2a(w, (int)n + 1, p, need);
    }
    kcall("GlobalUnlock", h, 0);
    free(w);
    return h;
}
static void h_GetClipboardData(y0_ctx* c) {
    uint32_t fmt = (uint32_t)c->rcx;
    pthread_mutex_lock(&clip_m);
    if (!clip_mine()) { pthread_mutex_unlock(&clip_m); SETERR(1418); RET(c, 0); return; }
    uint64_t r = 0;
    NSString* s = nil;
    if (ours()) {
        for (int i = 0; i < nclips; i++) if (clips[i].fmt == fmt) r = clips[i].h;
        if (!r && text_fmt(fmt)) for (int i = 0; i < nclips && !s; i++) if (text_fmt(clips[i].fmt) && clips[i].fmt != 16) s = handle_text(clips[i].fmt, clips[i].h);
    } else if (text_fmt(fmt)) s = pb_text();
    if (!r && s) {
        for (int i = 0; i < nsynth; i++) if (synth[i].fmt == fmt) { kcall("GlobalFree", synth[i].h, 0); synth[i] = synth[--nsynth]; break; }
        r = text_handle(fmt, s);
        if (nsynth < 16) synth[nsynth++] = (clipent){ fmt, r };
    }
    pthread_mutex_unlock(&clip_m);
    if (!r) SETERR(0);
    RET(c, r);
}
static void h_IsClipboardFormatAvailable(y0_ctx* c) {
    pthread_mutex_lock(&clip_m);
    int r = fmt_present((uint32_t)c->rcx);
    pthread_mutex_unlock(&clip_m);
    SETERR(r ? 0 : 1168);
    RET(c, r);
}
static int list_formats(uint32_t* out) {
    int n = 0;
    if (ours()) {
        for (int i = 0; i < nclips; i++) out[n++] = clips[i].fmt;
        int t = 0;
        for (int i = 0; i < nclips; i++) t |= text_fmt(clips[i].fmt);
        if (t) {
            static const uint32_t tf[4] = { 13, 16, 1, 7 };
            for (int k = 0; k < 4; k++) {
                int have = 0;
                for (int i = 0; i < n; i++) have |= out[i] == tf[k];
                if (!have) out[n++] = tf[k];
            }
        }
    } else if (pb_text()) { out[n++] = 13; out[n++] = 16; out[n++] = 1; out[n++] = 7; }
    return n;
}
static void h_CountClipboardFormats(y0_ctx* c) {
    uint32_t f[80];
    pthread_mutex_lock(&clip_m);
    int n = list_formats(f);
    pthread_mutex_unlock(&clip_m);
    SETERR(0);
    RET(c, n);
}
static void h_EnumClipboardFormats(y0_ctx* c) {
    uint32_t f[80], cur = (uint32_t)c->rcx;
    pthread_mutex_lock(&clip_m);
    if (!clip_mine()) { pthread_mutex_unlock(&clip_m); SETERR(1418); RET(c, 0); return; }
    int n = list_formats(f);
    pthread_mutex_unlock(&clip_m);
    uint32_t r = 0;
    if (!cur) r = n ? f[0] : 0;
    else for (int i = 0; i + 1 < n; i++) if (f[i] == cur) { r = f[i + 1]; break; }
    SETERR(0);
    RET(c, r);
}
static void h_GetClipboardSequenceNumber(y0_ctx* c) { RET(c, (uint32_t)pb_count()); }
static void h_GetClipboardOwner(y0_ctx* c) { pthread_mutex_lock(&clip_m); uint64_t o = ours() ? clip_owner : 0; pthread_mutex_unlock(&clip_m); RET(c, o); }
static void h_GetOpenClipboardWindow(y0_ctx* c) { pthread_mutex_lock(&clip_m); uint64_t o = clip_is_open ? clip_hwnd : 0; pthread_mutex_unlock(&clip_m); RET(c, o); }
static uint32_t reg_format(const char* name) {
    if (!name || !*name) { SETERR(87); return 0; }
    pthread_mutex_lock(&clip_m);
    for (int i = 0; i < nclipnames; i++) if (!strcasecmp(clip_names[i], name)) { pthread_mutex_unlock(&clip_m); return 0xc000u + (uint32_t)i; }
    if (nclipnames >= 256) { pthread_mutex_unlock(&clip_m); SETERR(8); return 0; }
    snprintf(clip_names[nclipnames], sizeof clip_names[0], "%s", name);
    uint32_t r = 0xc000u + (uint32_t)nclipnames++;
    pthread_mutex_unlock(&clip_m);
    return r;
}
static void h_RegisterClipboardFormatA(y0_ctx* c) { RET(c, reg_format((const char*)c->rcx)); }
static void h_RegisterClipboardFormatW(y0_ctx* c) { char b[128] = ""; if (c->rcx) k32_w2u((const uint16_t*)c->rcx, b, sizeof b); RET(c, reg_format(c->rcx ? b : NULL)); }
static void clip_name(y0_ctx* c, int wide) {
    uint32_t f = (uint32_t)c->rcx;
    int cap = (int)c->r8;
    if (f < 0xc000u || f - 0xc000u >= (uint32_t)nclipnames || cap <= 0 || !c->rdx) { SETERR(f < 0xc000u ? 87 : 1418); RET(c, 0); return; }
    const char* n = clip_names[f - 0xc000u];
    int l = (int)strlen(n);
    if (l > cap - 1) l = cap - 1;
    if (wide) { for (int i = 0; i < l; i++) ((uint16_t*)c->rdx)[i] = (uint8_t)n[i]; ((uint16_t*)c->rdx)[l] = 0; }
    else { memcpy((void*)c->rdx, n, (size_t)l); ((char*)c->rdx)[l] = 0; }
    RET(c, l);
}
static void h_GetClipboardFormatNameA(y0_ctx* c) { clip_name(c, 0); }
static void h_GetClipboardFormatNameW(y0_ctx* c) { clip_name(c, 1); }
static void h_GetPriorityClipboardFormat(y0_ctx* c) {
    const uint32_t* list = (const uint32_t*)c->rcx;
    int n = (int)c->rdx;
    uint32_t f[80];
    pthread_mutex_lock(&clip_m);
    int cnt = list_formats(f);
    int r = cnt ? -1 : 0;
    for (int i = 0; list && i < n && r <= 0; i++) if (fmt_present(list[i])) r = (int)list[i];
    pthread_mutex_unlock(&clip_m);
    RET(c, (uint32_t)r);
}

const y0_export y0_user32_exports[] = {
    U(RegisterClassW) U(RegisterClassA) U(RegisterClassExW) U(RegisterClassExA) U(UnregisterClassW) U(UnregisterClassA) U(GetClassInfoW)
    U(GetClassInfoA) U(GetClassInfoExW) U(GetClassInfoExA) U(GetClassNameW) U(GetClassNameA) U(GetClassLongPtrW) U(GetClassLongPtrA)
    U(GetClassLongW) U(GetClassLongA) U(SetClassLongPtrW) U(SetClassLongPtrA) U(SetClassLongW) U(SetClassLongA) U(DestroyWindow)
    U(CreateWindowExW) U(CreateWindowExA) U(ShowWindow) U(ShowWindowAsync) U(UpdateWindow) U(IsWindow) U(IsWindowVisible) U(IsWindowUnicode)
    U(IsWindowEnabled) U(EnableWindow) U(IsIconic) U(IsZoomed) U(IsChild) U(PeekMessageW) U(PeekMessageA) U(GetMessageW) U(GetMessageA)
    U(WaitMessage) U(GetQueueStatus) U(GetInputState) U(MsgWaitForMultipleObjects) U(MsgWaitForMultipleObjectsEx) U(TranslateMessage)
    U(DispatchMessageW) U(DispatchMessageA) U(PostMessageW) U(PostMessageA) U(PostThreadMessageW) U(PostThreadMessageA) U(SendMessageW)
    U(SendMessageA) U(SendMessageTimeoutW) U(SendMessageTimeoutA) U(SendNotifyMessageW) U(SendNotifyMessageA) U(PostQuitMessage)
    U(GetMessageTime) U(GetMessagePos) U(GetMessageExtraInfo) U(InSendMessage) U(ReplyMessage) U(CallWindowProcW) U(CallWindowProcA)
    U(SetTimer) U(KillTimer) U(DefWindowProcW) U(DefWindowProcA) U(DefDlgProcW) U(DefDlgProcA) U(GetWindowLongPtrW) U(GetWindowLongPtrA)
    U(SetWindowLongPtrW) U(SetWindowLongPtrA) U(GetWindowLongW) U(GetWindowLongA) U(SetWindowLongW) U(SetWindowLongA) U(GetWindowWord)
    U(SetWindowWord) U(SetWindowTextW) U(SetWindowTextA) U(GetWindowTextW) U(GetWindowTextA) U(GetWindowTextLengthW) U(GetWindowTextLengthA)
    U(InternalGetWindowText) U(SetPropW) U(SetPropA) U(GetPropW) U(GetPropA) U(RemovePropW) U(RemovePropA) U(RegisterWindowMessageW)
    U(RegisterWindowMessageA) U(EnumDisplayMonitors) U(GetMonitorInfoW) U(GetAsyncKeyState) U(GetKeyboardLayout) U(GetCursorPos) U(IsMouseInPointerEnabled) U(EnableMouseInPointer)
    U(SetCursorPos) U(GetCursorInfo) U(ShowCursor) U(ClipCursor) U(GetClipCursor) U(LoadCursorW) U(LoadIconW) U(RegisterRawInputDevices) U(GetRegisteredRawInputDevices)
    U(GetRawInputData) U(GetRawInputBuffer) U(GetRawInputDeviceList) U(GetRawInputDeviceInfoW) U(GetRawInputDeviceInfoA) U(GetActiveWindow) U(GetForegroundWindow) U(GetFocus) U(SetFocus) U(SetForegroundWindow) U(GetDesktopWindow)
    U(GetMenu) U(GetSystemMenu) U(EnableMenuItem) U(LockWindowUpdate) U(InvalidateRect) U(ShowScrollBar)
    U(GetDlgItem) U(GetDlgCtrlID) U(EndDialog) U(DialogBoxParamW) U(MessageBoxA) U(GetClientRect) U(GetWindowRect)
    U(SetWindowPos) U(MoveWindow) U(BringWindowToTop) U(AdjustWindowRect) U(AdjustWindowRectEx) U(AdjustWindowRectExForDpi)
    U(ClientToScreen) U(ScreenToClient) U(MapWindowPoints) U(SetRect) U(SetRectEmpty) U(CopyRect) U(IsRectEmpty) U(EqualRect)
    U(IntersectRect) U(UnionRect) U(SubtractRect) U(OffsetRect) U(InflateRect) U(PtInRect) U(GetSystemMetrics) U(GetSystemMetricsForDpi)
    U(GetDoubleClickTime) U(SetDoubleClickTime) U(GetCaretBlinkTime) U(SystemParametersInfoW) U(SystemParametersInfoA)
    U(SystemParametersInfoForDpi) U(MapVirtualKeyW) U(MapVirtualKeyA) U(MapVirtualKeyExW) U(MapVirtualKeyExA) U(VkKeyScanW) U(VkKeyScanA)
    U(VkKeyScanExW) U(VkKeyScanExA) U(GetKeyNameTextW) U(GetKeyNameTextA) U(GetKeyState) U(GetKeyboardState) U(SetKeyboardState)
    U(ToUnicode) U(ToUnicodeEx) U(ToAscii) U(ToAsciiEx) U(GetKeyboardLayoutList) U(GetKeyboardLayoutNameW) U(GetKeyboardLayoutNameA)
    U(ActivateKeyboardLayout) U(LoadKeyboardLayoutW) U(LoadKeyboardLayoutA) U(GetKeyboardType) U(GetLastInputInfo) U(GetParent)
    U(GetAncestor) U(GetWindow) U(EnumWindows) U(EnumChildWindows) U(EnumThreadWindows) U(FindWindowW) U(FindWindowA)
    U(GetWindowThreadProcessId) U(GetWindowPlacement) U(SetWindowPlacement) U(GetWindowInfo) U(WindowFromPoint) U(ChildWindowFromPoint)
    U(GetTopWindow) U(GetShellWindow) U(SetCapture) U(ReleaseCapture) U(GetCapture) U(TrackMouseEvent) U(SetActiveWindow) U(SetParent)
    U(GetLastActivePopup) U(AllowSetForegroundWindow) U(LockSetForegroundWindow) U(AttachThreadInput) U(FlashWindow) U(FlashWindowEx)
    U(SetLayeredWindowAttributes) U(UpdateLayeredWindow) U(SetWindowRgn) U(ValidateRect) U(RedrawWindow) U(GetUpdateRect)
    U(GetSysColor) U(SetProcessDPIAware) U(IsProcessDPIAware)
    U(SetProcessDpiAwarenessContext) U(SetThreadDpiAwarenessContext) U(GetThreadDpiAwarenessContext) U(GetWindowDpiAwarenessContext)
    U(GetAwarenessFromDpiAwarenessContext) U(AreDpiAwarenessContextsEqual) U(IsValidDpiAwarenessContext) U(GetDpiForWindow)
    U(GetDpiForSystem) U(EnableNonClientDpiScaling) U(SetWindowsHookExW) U(SetWindowsHookExA) U(UnhookWindowsHookEx) U(CallNextHookEx)
    U(RegisterDeviceNotificationW) U(RegisterDeviceNotificationA) U(UnregisterDeviceNotification) U(RegisterPowerSettingNotification)
    U(UnregisterPowerSettingNotification) U(ChangeDisplaySettingsW) U(ChangeDisplaySettingsA) U(ChangeDisplaySettingsExW)
    U(ChangeDisplaySettingsExA) U(MonitorFromWindow) U(MonitorFromPoint) U(MonitorFromRect) U(LoadCursorA) U(LoadIconA) U(LoadImageW) U(LoadCursorFromFileW) U(SendInput)
    U(LoadImageA) U(SetCursor) U(GetCursor) U(DestroyCursor) U(DestroyIcon) U(CreateIconIndirect) U(CopyIcon) U(GetIconInfo) U(DrawIconEx) U(DrawIcon) U(CreateCursor)
    U(MessageBeep) U(LoadStringW) U(LoadStringA) U(LoadAcceleratorsW) U(LoadAcceleratorsA) U(TranslateAcceleratorW) U(TranslateAcceleratorA)
    U(DestroyAcceleratorTable) U(CreateMenu) U(CreatePopupMenu) U(DestroyMenu) U(AppendMenuW) U(AppendMenuA) U(SetMenu) U(DrawMenuBar)
    U(CopyImage) { "shcore", "GetDpiForMonitor", h_GetDpiForMonitor }, { "shcore", "GetScaleFactorForMonitor", h_GetScaleFactorForMonitor }, { "shcore", "SetProcessDpiAwareness", h_SetProcessDpiAwareness }, { "shcore", "GetProcessDpiAwareness", h_GetProcessDpiAwareness }, U(GetMenuItemCount) U(DeleteMenu) U(RemoveMenu) U(MessageBoxW) U(MessageBoxExW) U(MessageBoxExA) U(MessageBoxTimeoutA) U(MessageBoxTimeoutW) U(MessageBoxIndirectA) U(MessageBoxIndirectW) { "imm32", "ImmGetContext", h_ImmGetContext }, { "imm32", "ImmReleaseContext", h_ImmReleaseContext }, { "imm32", "ImmCreateContext", h_ImmCreateContext }, { "imm32", "ImmDestroyContext", h_ImmDestroyContext }, { "imm32", "ImmAssociateContext", h_ImmAssociateContext }, { "imm32", "ImmAssociateContextEx", h_ImmAssociateContextEx }, { "imm32", "ImmGetCompositionStringW", h_ImmGetCompositionStringW }, { "imm32", "ImmGetCompositionStringA", h_ImmGetCompositionStringA }, { "imm32", "ImmSetCompositionStringW", h_ImmSetCompositionStringW }, { "imm32", "ImmSetCompositionStringA", h_ImmSetCompositionStringA }, { "imm32", "ImmNotifyIME", h_ImmNotifyIME }, { "imm32", "ImmGetConversionStatus", h_ImmGetConversionStatus }, { "imm32", "ImmSetConversionStatus", h_ImmSetConversionStatus }, { "imm32", "ImmGetOpenStatus", h_ImmGetOpenStatus }, { "imm32", "ImmSetOpenStatus", h_ImmSetOpenStatus }, { "imm32", "ImmSetCompositionWindow", h_ImmSetCompositionWindow }, { "imm32", "ImmGetCompositionWindow", h_ImmGetCompositionWindow }, { "imm32", "ImmSetCompositionFontW", h_ImmSetCompositionFontW }, { "imm32", "ImmSetCompositionFontA", h_ImmSetCompositionFontA }, { "imm32", "ImmGetCompositionFontW", h_ImmGetCompositionFontW }, { "imm32", "ImmGetCompositionFontA", h_ImmGetCompositionFontA }, { "imm32", "ImmGetIMEFileNameW", h_ImmGetIMEFileNameW }, { "imm32", "ImmGetIMEFileNameA", h_ImmGetIMEFileNameA }, { "imm32", "ImmGetDescriptionW", h_ImmGetDescriptionW }, { "imm32", "ImmGetDescriptionA", h_ImmGetDescriptionA }, { "imm32", "ImmSetCandidateWindow", h_ImmSetCandidateWindow }, { "imm32", "ImmGetCandidateWindow", h_ImmGetCandidateWindow }, { "imm32", "ImmGetCandidateListW", h_ImmGetCandidateListW }, { "imm32", "ImmGetCandidateListA", h_ImmGetCandidateListA }, { "imm32", "ImmDisableIME", h_ImmDisableIME }, { "imm32", "ImmIsIME", h_ImmIsIME }, U(OpenClipboard) U(CloseClipboard) U(EmptyClipboard) U(SetClipboardData) U(GetClipboardData) U(IsClipboardFormatAvailable) U(CountClipboardFormats) U(EnumClipboardFormats) U(GetClipboardSequenceNumber) U(GetClipboardOwner) U(GetOpenClipboardWindow) U(RegisterClipboardFormatA) U(RegisterClipboardFormatW) U(GetClipboardFormatNameA) U(GetClipboardFormatNameW) U(GetPriorityClipboardFormat) U(GetMonitorInfoA)
    U(EnumDisplaySettingsW) U(EnumDisplaySettingsA) U(EnumDisplaySettingsExW) U(EnumDisplaySettingsExA) U(EnumDisplayDevicesW)
    U(EnumDisplayDevicesA)
};
const size_t y0_user32_nexports = sizeof y0_user32_exports / sizeof y0_user32_exports[0];
