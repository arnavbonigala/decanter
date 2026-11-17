#include <time.h>
#import <Cocoa/Cocoa.h>
#import <QuartzCore/CAMetalLayer.h>
#import <Metal/Metal.h>
#include "host.h"
#include <pthread.h>

enum { WM_CREATE = 1, WM_DESTROY = 2, WM_MOVE = 3, WM_SIZE = 5, WM_ACTIVATE = 6, WM_SETFOCUS = 7, WM_KILLFOCUS = 8, WM_CLOSE = 0x10,
       WM_QUIT = 0x12, WM_SHOWWINDOW = 0x18, WM_ACTIVATEAPP = 0x1c, WM_WINDOWPOSCHANGING = 0x46, WM_WINDOWPOSCHANGED = 0x47,
       WM_NCACTIVATE = 0x86, WM_NCCREATE = 0x81, WM_KEYDOWN = 0x100, WM_KEYUP = 0x101, WM_CHAR = 0x102,
       WM_SYSKEYDOWN = 0x104, WM_SYSKEYUP = 0x105, WM_INPUT = 0xff, WM_MOUSEMOVE = 0x200, WM_LBUTTONDOWN = 0x201,
       WM_LBUTTONUP = 0x202, WM_RBUTTONDOWN = 0x204, WM_RBUTTONUP = 0x205, WM_MBUTTONDOWN = 0x207, WM_MBUTTONUP = 0x208,
       WM_MOUSEWHEEL = 0x20a };

typedef struct { uint64_t hwnd; uint32_t msg; uint32_t pad; uint64_t wparam, lparam; uint32_t time; int32_t x, y; uint32_t priv; } MSG;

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
} wnd;

#define WMAX 64
static wnd* wins[WMAX];
typedef struct { uint16_t name[128]; uint64_t wndproc; } wclass;
static wclass classes[32];
static int nclasses;

#define QMAX 1024
static MSG queue[QMAX];
static int qhead, qtail;
static pthread_mutex_t qlk = PTHREAD_MUTEX_INITIALIZER;
static uint8_t keystate[256];
static int raw_mouse, raw_kbd;
typedef struct { uint16_t flags, data; int32_t dx, dy; } raw_ev;
static raw_ev raw_q[256];
static uint32_t raw_seq;
static void post(uint64_t h, uint32_t msg, uint64_t wp, uint64_t lp);
static void raw_post(uint64_t h, uint16_t flags, uint16_t data, int32_t dx, int32_t dy) {
    if (!raw_mouse) return;
    uint32_t i = raw_seq++;
    raw_q[i & 255] = (raw_ev){ flags, data, dx, dy };
    post(h, 0xff, 0, 0x7000000ull + i);
}
static int quit_posted;
static y0_ctx* pump_ctx;

static void post(uint64_t hwnd, uint32_t msg, uint64_t wp, uint64_t lp) {
    pthread_mutex_lock(&qlk);
    int next = (qtail + 1) % QMAX;
    if (next != qhead) {
        MSG* m = &queue[qtail];
        memset(m, 0, sizeof *m);
        m->hwnd = hwnd; m->msg = msg; m->wparam = wp; m->lparam = lp;
        m->time = (uint32_t)(CACurrentMediaTime() * 1000);
        qtail = next;
    }
    pthread_mutex_unlock(&qlk);
}

static wnd* wget(uint64_t h) {
    if (h < 0x10000 || h >= 0x10000 + WMAX) return NULL;
    return wins[h - 0x10000];
}

static uint64_t wsend(y0_ctx* c, wnd* w, uint32_t msg, uint64_t wp, uint64_t lp) {
    if (!w || !w->wndproc) return 0;
    uint64_t a[4] = { w->id, msg, wp, lp };
    return y0_guest_call(c, w->wndproc, 4, a);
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
    int32_t g[4] = { w->x, w->y, w->w, w->h };
    memcpy((uint8_t*)wp + 16, g, 16);
    memcpy((uint8_t*)wp + 32, &flags, 4);
    smsg(c, w, msg, 0, (uint64_t)wp);
}

static int ever_active;
static int user_away(void) { return ever_active && ![NSApp isActive]; }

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
    if (noact) {
        [w->ns orderFront:nil];
    } else if (user_away()) {
        if (!was) [w->ns orderFront:nil];
    } else {
        [NSApp activateIgnoringOtherApps:YES];
        activate(c, w);
        [w->ns makeKeyAndOrderFront:nil];
    }
    if (!was) send_pos(c, w, WM_WINDOWPOSCHANGED, 0x40);
}

@interface Y0WinDelegate : NSObject <NSWindowDelegate>
@property uint64_t hwnd;
@end
@implementation Y0WinDelegate
- (BOOL)windowShouldClose:(NSWindow*)sender { post(self.hwnd, WM_CLOSE, 0, 0); return NO; }
- (void)windowDidBecomeKey:(NSNotification*)n { wnd* w = wget(self.hwnd); if (w && w->visible) activate(pump_ctx, w); }
- (void)windowDidResignKey:(NSNotification*)n { if (assume_active) return; wnd* w = wget(self.hwnd); if (w) deactivate(pump_ctx, w); }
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
    [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
    [NSApp finishLaunching];
    assume_active = getenv("Y0_ASSUME_ACTIVE") != NULL;
    [[NSNotificationCenter defaultCenter] addObserverForName:NSApplicationDidBecomeActiveNotification object:nil queue:nil usingBlock:^(NSNotification* n) {
        ever_active = 1;
        if (fs_pending >= 0) { int on = fs_pending; fs_pending = -1; y0_window_fullscreen(fs_pending_hwnd, on); }
    }];
    CGSetLocalEventsSuppressionInterval(0.0);
    [NSApp activateIgnoringOtherApps:YES];
}

static wnd* front_window(void) {
    for (int i = 0; i < WMAX; i++) if (wins[i] && wins[i]->alive && wins[i]->ns) return wins[i];
    return NULL;
}

static struct { NSRect img; int32_t cw, ch, wx, wy; int valid, fs; } cmap;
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
    cmap.wx = w->x;
    cmap.wy = w->y;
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
    screen_to_client([NSEvent mouseLocation], &x, &y);
    return (uint32_t)(uint16_t)x | (uint64_t)(uint16_t)y << 16;
}
static void confine_cursor(wnd* w) {
    if (!w || !cmap.valid || ![NSApp isActive] || !w->ns.isKeyWindow) return;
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

static void translate(NSEvent* e) {
    wnd* w = front_window();
    if (!w) return;
    uint64_t h = w->id;
    switch ([e type]) {
    case NSEventTypeKeyDown: case NSEventTypeKeyUp: {
        uint8_t vk = vk_from_mac([e keyCode]);
        if (!vk) break;
        int down = [e type] == NSEventTypeKeyDown;
        uint16_t sc = vk_scan(vk);
        uint64_t lp = key_lparam(sc) | (down ? ([e isARepeat] ? 1ull << 30 : 0) : 3ull << 30);
        keystate[vk] = (uint8_t)down;
        y0_di_key(dik_of(sc), down);
        post(h, down ? WM_KEYDOWN : WM_KEYUP, vk, lp);
        if (down) {
            NSString* s = [e characters];
            for (NSUInteger i = 0; i < [s length]; i++) post(h, WM_CHAR, [s characterAtIndex:i], lp);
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
                post(h, down ? WM_KEYDOWN : WM_KEYUP, mods[i].vk, key_lparam(sc) | (down ? 0 : 3ull << 30));
            }
        }
        break;
    }
    case NSEventTypeMouseMoved: case NSEventTypeLeftMouseDragged: case NSEventTypeRightMouseDragged: case NSEventTypeOtherMouseDragged:
        if ((int32_t)[e deltaX] || (int32_t)[e deltaY]) raw_post(h, 0, 0, (int32_t)[e deltaX], (int32_t)[e deltaY]);
        if ((int32_t)[e deltaX]) y0_di_mouse(0, (int32_t)[e deltaX]);
        if ((int32_t)[e deltaY]) y0_di_mouse(4, (int32_t)[e deltaY]);
        post(h, WM_MOUSEMOVE, 0, mouse_lparam(w, e));
        confine_cursor(w);
        break;
    case NSEventTypeLeftMouseDown: raw_post(h, 0x1, 0, 0, 0); keystate[1] = 1; y0_di_mouse(12, 0x80); post(h, WM_LBUTTONDOWN, 1, mouse_lparam(w, e)); break;
    case NSEventTypeLeftMouseUp: raw_post(h, 0x2, 0, 0, 0); keystate[1] = 0; y0_di_mouse(12, 0); post(h, WM_LBUTTONUP, 0, mouse_lparam(w, e)); break;
    case NSEventTypeRightMouseDown: raw_post(h, 0x4, 0, 0, 0); keystate[2] = 1; y0_di_mouse(13, 0x80); post(h, WM_RBUTTONDOWN, 2, mouse_lparam(w, e)); break;
    case NSEventTypeRightMouseUp: raw_post(h, 0x8, 0, 0, 0); keystate[2] = 0; y0_di_mouse(13, 0); post(h, WM_RBUTTONUP, 0, mouse_lparam(w, e)); break;
    case NSEventTypeOtherMouseDown: case NSEventTypeOtherMouseUp: {
        int down = [e type] == NSEventTypeOtherMouseDown;
        NSInteger b = [e buttonNumber];
        if (b == 3 || b == 4) {
            int x = (int)b - 2;
            raw_post(h, (x == 1 ? 0x40 : 0x100) << (down ? 0 : 1), 0, 0, 0);
            keystate[4 + x] = down;
            y0_di_mouse(12 + (uint32_t)b, down ? 0x80 : 0);
            post(h, down ? 0x020B : 0x020C, (uint64_t)x << 16 | (down ? (x == 1 ? 0x20 : 0x40) : 0), mouse_lparam(w, e));
        } else if (b == 2) {
            raw_post(h, down ? 0x10 : 0x20, 0, 0, 0);
            keystate[4] = down;
            y0_di_mouse(14, down ? 0x80 : 0);
            post(h, down ? WM_MBUTTONDOWN : WM_MBUTTONUP, down ? 0x10 : 0, mouse_lparam(w, e));
        }
        break;
    }
    case NSEventTypeScrollWheel: raw_post(h, 0x400, (uint16_t)(int16_t)([e scrollingDeltaY] * 40), 0, 0); y0_di_mouse(8, (int32_t)([e scrollingDeltaY] * 40)); post(h, WM_MOUSEWHEEL, (uint64_t)(uint16_t)(int16_t)([e scrollingDeltaY] * 40) << 16, mouse_lparam(w, e)); break;
    default: break;
    }
}

static void autokeys(void) {
    static int n = -1;
    static double at[64], hold[64];
    static uint8_t vk[64], phase[64];
    static int32_t mdx[64], mdy[64];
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
            if (sscanf(e, "%lf:m%c:%d", &t, &axis, &d) == 3) { at[n] = t; vk[n] = 0; mdx[n] = axis == 'x' ? d : 0; mdy[n] = axis == 'y' ? d : 0; n++; }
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
                if (n == 64) { int k = 0; for (int i = 0; i < n; i++) if (phase[i] < (vk[i] ? 2 : 1)) { at[k] = at[i]; hold[k] = hold[i]; vk[k] = vk[i]; phase[k] = phase[i]; mdx[k] = mdx[i]; mdy[k] = mdy[i]; k++; } n = k; }
                if (n == 64) break;
                double h = 0.15;
                unsigned v;
                int d;
                char axis;
                if (sscanf(line, "m%c %d", &axis, &d) == 2) { at[n] = now; vk[n] = 0; phase[n] = 0; mdx[n] = axis == 'x' ? d : 0; mdy[n] = axis == 'y' ? d : 0; n++; }
                else if (sscanf(line, "%x %lf", &v, &h) >= 1 && v) { at[n] = now; hold[n] = h; vk[n] = (uint8_t)v; phase[n] = 0; n++; }
            }
            fclose(f);
        }
    }
    if (!n) return;
    for (int i = 0; i < n; i++) {
        if (!vk[i]) {
            if (phase[i] || now < at[i]) continue;
            phase[i] = 2;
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
            post(w->id, r ? (down ? WM_RBUTTONDOWN : WM_RBUTTONUP) : (down ? WM_LBUTTONDOWN : WM_LBUTTONUP), down ? vk[i] : 0, 0);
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

static size_t w16len(const uint16_t* s) { size_t n = 0; while (s && s[n]) n++; return n; }

static void h_RegisterClassW(y0_ctx* c) {
    uint8_t* wc = (uint8_t*)c->rcx;
    if (nclasses >= 32) { RET(c, 0); return; }
    wclass* k = &classes[nclasses];
    k->wndproc = *(uint64_t*)(wc + 8);
    const uint16_t* name = *(const uint16_t**)(wc + 64);
    size_t n = w16len(name);
    if (n > 127) n = 127;
    memcpy(k->name, name, n * 2);
    k->name[n] = 0;
    RET(c, 0xc000 + nclasses++);
}

static void h_CreateWindowExW(y0_ctx* c) {
    app_init();
    const uint16_t* cls = (const uint16_t*)c->rdx;
    const uint16_t* title = (const uint16_t*)c->r8;
    uint32_t style = (uint32_t)c->r9;
    int32_t x = (int32_t)ARG(c, 4), y = (int32_t)ARG(c, 5), w = (int32_t)ARG(c, 6), h = (int32_t)ARG(c, 7);
    uint64_t lpparam = ARG(c, 11);
    uint64_t proc = 0;
    for (int i = 0; i < nclasses; i++) {
        if (((uint64_t)cls >> 16) == 0 ? (uint64_t)cls == 0xc000u + (uint64_t)i : !memcmp(classes[i].name, cls, (w16len(cls) + 1) * 2)) {
            proc = classes[i].wndproc;
            break;
        }
    }
    int slot = -1;
    for (int i = 0; i < WMAX; i++) if (!wins[i]) { slot = i; break; }
    if (slot < 0) { RET(c, 0); return; }
    wnd* o = calloc(1, sizeof *o);
    o->id = 0x10000 + (uint64_t)slot;
    o->wndproc = proc;
    o->style = (int32_t)style;
    o->exstyle = (int32_t)c->rcx;
    if (w <= 0 || w == (int32_t)0x80000000) w = 1280;
    if (h <= 0 || h == (int32_t)0x80000000) h = 720;
    o->x = x; o->y = y; o->w = w; o->h = h;
    o->alive = 1;
    if (title) { size_t n = w16len(title); if (n > 255) n = 255; memcpy(o->title, title, n * 2); }
    wins[slot] = o;
    NSRect vis = [[NSScreen mainScreen] visibleFrame];
    CGFloat fit = fmin(1.0, fmin((vis.size.width) / w, (vis.size.height - 28) / h));
    NSRect r = NSMakeRect(vis.origin.x, vis.origin.y, floor(w * fit), floor(h * fit));
    o->ns = [[NSWindow alloc] initWithContentRect:r styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable
                                         backing:NSBackingStoreBuffered defer:NO];
    o->ns.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary;
    o->ns.backgroundColor = [NSColor blackColor];
    o->view = [[Y0View alloc] initWithFrame:r];
    o->view.wantsLayer = YES;
    [o->ns setContentView:o->view];
    o->ns.acceptsMouseMovedEvents = YES;
    Y0WinDelegate* d = [Y0WinDelegate new];
    d.hwnd = o->id;
    o->ns.delegate = d;
    o->ns.releasedWhenClosed = NO;
    [o->ns setTitle:[NSString stringWithCharacters:o->title length:w16len(o->title)]];
    fprintf(stderr, "[y0 win] CreateWindowExW -> %llx %dx%d style %x ex %x\n", (unsigned long long)o->id, w, h, (unsigned)style, (unsigned)o->exstyle);
    uint8_t cs[80] = { 0 };
    memcpy(cs, &lpparam, 8);
    int32_t geo[4] = { h, w, y, x };
    memcpy(cs + 32, geo, 16);
    memcpy(cs + 48, &style, 4);
    memcpy(cs + 56, &title, 8);
    memcpy(cs + 64, &cls, 8);
    wsend(c, o, WM_NCCREATE, 0, (uint64_t)cs);
    wsend(c, o, WM_CREATE, 0, (uint64_t)cs);
    send_pos(c, o, WM_WINDOWPOSCHANGING, 0x14);
    send_pos(c, o, WM_WINDOWPOSCHANGED, 0x14);
    smsg(c, o, WM_SIZE, 0, (uint64_t)(uint16_t)w | (uint64_t)(uint16_t)h << 16);
    smsg(c, o, WM_MOVE, 0, (uint64_t)(uint16_t)x | (uint64_t)(uint16_t)y << 16);
    if (style & 0x10000000) show_window(c, o, 5);
    RET(c, o->id);
}

static void h_ShowWindow(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    int was = w && w->visible;
    if (w) show_window(c, w, (int)(uint32_t)c->rdx);
    RET(c, was);
}
static void h_ShowWindowAsync(y0_ctx* c) { h_ShowWindow(c); }
static void h_UpdateWindow(y0_ctx* c) { RET(c, 1); }
static void h_DestroyWindow(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (w) { w->visible = 0; deactivate(c, w); wsend(c, w, WM_DESTROY, 0, 0); [w->ns close]; w->alive = 0; }
    RET(c, 1);
}
static void h_IsWindow(y0_ctx* c) { wnd* w = wget(c->rcx); RET(c, w && w->alive); }
static void h_IsWindowVisible(y0_ctx* c) { wnd* w = wget(c->rcx); RET(c, w && w->visible); }

static void h_PeekMessageW(y0_ctx* c) {
    pump_ctx = c;
    pump();
    MSG* out = (MSG*)c->rcx;
    uint32_t flags = (uint32_t)ARG(c, 4);
    pthread_mutex_lock(&qlk);
    if (qhead == qtail) {
        pthread_mutex_unlock(&qlk);
        if (quit_posted) { memset(out, 0, sizeof *out); out->msg = WM_QUIT; if (flags & 1) quit_posted = 0; RET(c, 1); return; }
        RET(c, 0);
        return;
    }
    *out = queue[qhead];
    if (flags & 1) qhead = (qhead + 1) % QMAX;
    pthread_mutex_unlock(&qlk);
    RET(c, 1);
}
static void h_TranslateMessage(y0_ctx* c) { RET(c, 0); }
static void h_DispatchMessageW(y0_ctx* c) {
    MSG* m = (MSG*)c->rcx;
    RET(c, wsend(c, wget(m->hwnd), m->msg, m->wparam, m->lparam));
}
static void h_PostMessageW(y0_ctx* c) { post(c->rcx, (uint32_t)c->rdx, c->r8, c->r9); RET(c, 1); }
static void h_SendMessageW(y0_ctx* c) { RET(c, wsend(c, wget(c->rcx), (uint32_t)c->rdx, c->r8, c->r9)); }
static void h_PostQuitMessage(y0_ctx* c) { quit_posted = 1; }
static void h_DefWindowProcW(y0_ctx* c) {
    uint32_t msg = (uint32_t)c->rdx;
    if (msg == WM_CLOSE) { uint64_t h = c->rcx; c->rcx = h; h_DestroyWindow(c); RET(c, 0); return; }
    RET(c, msg == WM_NCCREATE ? 1 : 0);
}

static void h_GetWindowLongPtrW(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    int32_t idx = (int32_t)c->rdx;
    if (!w) { RET(c, 0); return; }
    RET(c, idx == -21 ? w->userdata : idx == -4 ? w->wndproc : idx == -16 ? (uint64_t)(uint32_t)w->style : idx == -20 ? (uint64_t)(uint32_t)w->exstyle : 0);
}
static void h_SetWindowLongPtrW(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    int32_t idx = (int32_t)c->rdx;
    uint64_t old = 0;
    if (w) {
        if (idx == -21) { old = w->userdata; w->userdata = c->r8; }
        else if (idx == -4) { old = w->wndproc; w->wndproc = c->r8; }
        else if (idx == -16) { old = (uint32_t)w->style; w->style = (int32_t)c->r8; }
        else if (idx == -20) { old = (uint32_t)w->exstyle; w->exstyle = (int32_t)c->r8; }
    }
    RET(c, old);
}
static void h_GetWindowLongW(y0_ctx* c) { h_GetWindowLongPtrW(c); c->rax = (uint32_t)c->rax; }
static void h_SetWindowLongW(y0_ctx* c) { c->r8 = (uint64_t)(int64_t)(int32_t)c->r8; h_SetWindowLongPtrW(c); c->rax = (uint32_t)c->rax; }

static void put_rect(uint64_t p, int32_t l, int32_t t, int32_t r, int32_t b) { int32_t v[4] = { l, t, r, b }; memcpy((void*)p, v, 16); }
static void h_GetClientRect(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (!w) { RET(c, 0); return; }
    put_rect(c->rdx, 0, 0, w->w, w->h);
    RET(c, 1);
}
static void h_GetWindowRect(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (!w) { RET(c, 0); return; }
    put_rect(c->rdx, w->x, w->y, w->x + w->w, w->y + w->h);
    RET(c, 1);
}
static void resize(wnd* w, int32_t x, int32_t y, int32_t cw, int32_t ch) {
    w->x = x; w->y = y;
    if (cw > 0 && ch > 0) {
        w->w = cw; w->h = ch;
        if (w->ns.styleMask & NSWindowStyleMaskFullScreen) return;
        NSRect vis = [[NSScreen mainScreen] visibleFrame];
        CGFloat fit = fmin(1.0, fmin(vis.size.width / cw, (vis.size.height - 28) / ch));
        [w->ns setContentSize:NSMakeSize(floor(cw * fit), floor(ch * fit))];
    }
}
static void h_SetWindowPos(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    uint32_t flags = (uint32_t)ARG(c, 6);
    if (w && !(flags & 1)) resize(w, (int32_t)c->r8, (int32_t)c->r9, (int32_t)ARG(c, 4), (int32_t)ARG(c, 5));
    if (w && (flags & 0x40)) show_window(c, w, 5);
    if (w && (flags & 0x80)) show_window(c, w, 0);
    RET(c, 1);
}
static void h_MoveWindow(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (w) resize(w, (int32_t)c->rdx, (int32_t)c->r8, (int32_t)c->r9, (int32_t)ARG(c, 4));
    RET(c, 1);
}
static void h_AdjustWindowRectEx(y0_ctx* c) { RET(c, 1); }
static void h_OffsetRect(y0_ctx* c) {
    int32_t* r = (int32_t*)c->rcx;
    r[0] += (int32_t)c->rdx; r[2] += (int32_t)c->rdx; r[1] += (int32_t)c->r8; r[3] += (int32_t)c->r8;
    RET(c, 1);
}
static void h_InflateRect(y0_ctx* c) {
    int32_t* r = (int32_t*)c->rcx;
    r[0] -= (int32_t)c->rdx; r[2] += (int32_t)c->rdx; r[1] -= (int32_t)c->r8; r[3] += (int32_t)c->r8;
    RET(c, 1);
}
static void h_PtInRect(y0_ctx* c) {
    int32_t* r = (int32_t*)c->rcx;
    int32_t x = (int32_t)c->rdx, y = (int32_t)(c->rdx >> 32);
    RET(c, x >= r[0] && x < r[2] && y >= r[1] && y < r[3]);
}
static void h_ScreenToClient(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (w) { int32_t* p = (int32_t*)c->rdx; p[0] -= w->x; p[1] -= w->y; }
    RET(c, 1);
}
static void h_ClientToScreen(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (w) { int32_t* p = (int32_t*)c->rdx; p[0] += w->x; p[1] += w->y; }
    RET(c, 1);
}

static NSRect main_screen(void) { app_init(); return [[NSScreen mainScreen] frame]; }
static void h_GetSystemMetrics(y0_ctx* c) {
    NSRect s = main_screen();
    int32_t i = (int32_t)c->rcx;
    RET(c, i == 0 || i == 78 ? (int64_t)s.size.width : i == 1 || i == 79 ? (int64_t)s.size.height : i == 80 ? 1 : i == 43 ? 3 : 0);
}
int y0_display_modes(int32_t (*out)[2], int cap) {
    __block NSRect s;
    if (pthread_main_np()) s = main_screen();
    else dispatch_sync(dispatch_get_main_queue(), ^{ s = main_screen(); });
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
static void h_EnumDisplaySettingsW(y0_ctx* c) {
    uint8_t* dm = (uint8_t*)c->r8;
    uint32_t mode = (uint32_t)c->rdx;
    int32_t modes[16][2];
    int n = y0_display_modes(modes, 16);
    int32_t w, h;
    if (mode == 0xffffffffu || mode == 0xfffffffeu) { w = modes[n - 1][0]; h = modes[n - 1][1]; }
    else if (mode < (uint32_t)n) { w = modes[mode][0]; h = modes[mode][1]; }
    else { RET(c, 0); return; }
    uint32_t bpp = 32, hz = 60, fields = 0x5c0000;
    memcpy(dm + 0x48, &fields, 4);
    memcpy(dm + 0xa8, &bpp, 4);
    memcpy(dm + 0xac, &w, 4);
    memcpy(dm + 0xb0, &h, 4);
    memcpy(dm + 0xb8, &hz, 4);
    RET(c, 1);
}
static void h_EnumDisplayDevicesW(y0_ctx* c) {
    if ((uint32_t)c->rdx > 0) { RET(c, 0); return; }
    uint8_t* dd = (uint8_t*)c->r8;
    const char* n = "\\\\.\\DISPLAY1";
    for (int i = 0; n[i]; i++) ((uint16_t*)(dd + 4))[i] = (uint16_t)n[i];
    const char* d = "Apple GPU";
    for (int i = 0; d[i]; i++) ((uint16_t*)(dd + 68))[i] = (uint16_t)d[i];
    uint32_t fl = 5;
    memcpy(dd + 324, &fl, 4);
    RET(c, 1);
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
static void h_GetCursorPos(y0_ctx* c) {
    NSPoint p = [NSEvent mouseLocation];
    int32_t v[2];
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
    CGFloat top = NSMaxY([[NSScreen screens][0] frame]);
    CGPoint g = CGPointMake(q.x, top - q.y);
    if (pthread_main_np()) CGWarpMouseCursorPosition(g); else dispatch_async(dispatch_get_main_queue(), ^{ CGWarpMouseCursorPosition(g); });
    RET(c, 1);
}
static _Atomic int cursor_count;
static void h_GetCursorInfo(y0_ctx* c) {
    uint8_t* ci = (uint8_t*)c->rcx;
    uint32_t fl = cursor_count >= 0;
    memcpy(ci + 4, &fl, 4);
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
static void h_LoadCursorW(y0_ctx* c) { RET(c, 0x30001); }
static void h_LoadIconW(y0_ctx* c) { RET(c, 0x30002); }
static void h_RegisterRawInputDevices(y0_ctx* c) {
    const uint8_t* d = (const uint8_t*)c->rcx;
    for (uint32_t i = 0; d && i < (uint32_t)c->rdx; i++, d += 16) {
        uint16_t page = *(const uint16_t*)d, usage = *(const uint16_t*)(d + 2);
        uint32_t flags = *(const uint32_t*)(d + 4);
        int on = !(flags & 1);
        if (page == 1 && usage == 2) raw_mouse = on;
        if (page == 1 && usage == 6) raw_kbd = on;
        static int logged;
        if (!logged++) fprintf(stderr, "[y0 input] raw input page %u usage %u flags %x\n", page, usage, flags);
    }
    RET(c, 1);
}
static void h_GetRawInputData(y0_ctx* c) {
    uint32_t cmd = (uint32_t)c->rdx;
    uint32_t* size = (uint32_t*)c->r9;
    if (cmd != 0x10000003) { RET(c, (uint32_t)-1); return; }
    if (!c->r8) { *size = 48; RET(c, 0); return; }
    if (*size < 48) { *size = 48; RET(c, (uint32_t)-1); return; }
    uint8_t* r = (uint8_t*)c->r8;
    memset(r, 0, 48);
    uint32_t type = 0, sz = 48;
    memcpy(r, &type, 4);
    memcpy(r + 4, &sz, 4);
    uint64_t dev = 0x10001;
    memcpy(r + 8, &dev, 8);
    uint32_t i = (uint32_t)(c->rcx - 0x7000000ull);
    if (c->rcx >= 0x7000000ull && raw_seq - i <= 256) {
        raw_ev* e = &raw_q[i & 255];
        memcpy(r + 28, &e->flags, 2);
        memcpy(r + 30, &e->data, 2);
        memcpy(r + 36, &e->dx, 4);
        memcpy(r + 40, &e->dy, 4);
    }
    RET(c, 48);
}

static void h_GetActiveWindow(y0_ctx* c) { RET(c, active_hwnd); }
static void h_GetForegroundWindow(y0_ctx* c) { RET(c, active_hwnd); }
static void h_GetFocus(y0_ctx* c) { RET(c, active_hwnd); }
static void h_SetFocus(y0_ctx* c) { uint64_t old = active_hwnd; wnd* w = wget(c->rcx); if (w && w->visible && !user_away()) show_window(c, w, 5); RET(c, old); }
static void h_SetForegroundWindow(y0_ctx* c) { wnd* w = wget(c->rcx); if (!w || user_away()) { RET(c, 0); return; } if (w->visible) show_window(c, w, 5); RET(c, 1); }
static void h_GetDesktopWindow(y0_ctx* c) { RET(c, 0x1fffe); }
static void h_GetParent(y0_ctx* c) { RET(c, 0); }
static void h_EnumWindows(y0_ctx* c) { RET(c, 1); }
static void h_GetMenu(y0_ctx* c) { RET(c, 0); }
static void h_GetSystemMenu(y0_ctx* c) { RET(c, 0); }
static void h_EnableMenuItem(y0_ctx* c) { RET(c, 0); }
static void h_LockWindowUpdate(y0_ctx* c) { RET(c, 1); }
static void h_InvalidateRect(y0_ctx* c) { RET(c, 1); }
static void h_ShowScrollBar(y0_ctx* c) { RET(c, 1); }
static void h_GetDC(y0_ctx* c) { RET(c, 0x40001); }
static void h_ReleaseDC(y0_ctx* c) { RET(c, 1); }
static void h_BeginPaint(y0_ctx* c) { memset((void*)c->rdx, 0, 72); RET(c, 0x40001); }
static void h_EndPaint(y0_ctx* c) { RET(c, 1); }
static void h_DrawTextA(y0_ctx* c) { RET(c, 16); }
static void h_SelectObject(y0_ctx* c) { RET(c, 0x50001); }
static void h_GetStockObject(y0_ctx* c) { RET(c, 0x50002); }
static void h_SetWindowTextW(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (w && c->rdx) [w->ns setTitle:[NSString stringWithCharacters:(const unichar*)c->rdx length:w16len((const uint16_t*)c->rdx)]];
    RET(c, 1);
}
static void h_SetWindowTextA(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    if (w && c->rdx) [w->ns setTitle:[NSString stringWithUTF8String:(const char*)c->rdx]];
    RET(c, 1);
}
static void h_GetWindowTextA(y0_ctx* c) {
    wnd* w = wget(c->rcx);
    char* out = (char*)c->rdx;
    int32_t cap = (int32_t)c->r8;
    int32_t n = 0;
    if (w && cap > 0) { for (; w->title[n] && n < cap - 1; n++) out[n] = (char)w->title[n]; out[n] = 0; }
    RET(c, n);
}
static void h_GetDlgItem(y0_ctx* c) { RET(c, 0); }
static void h_GetDlgCtrlID(y0_ctx* c) { RET(c, 0); }
static void h_EndDialog(y0_ctx* c) { RET(c, 1); }
static void h_DialogBoxParamW(y0_ctx* c) { y0_log("DialogBoxParamW template %llx", (unsigned long long)c->rdx); RET(c, (uint64_t)-1); }
static void h_MessageBoxA(y0_ctx* c) {
    fprintf(stderr, "[MessageBox] %s: %s\n", c->r8 ? (const char*)c->r8 : "", c->rdx ? (const char*)c->rdx : "");
    RET(c, 1);
}

void y0_window_fullscreen(uint64_t hwnd, int on) {
    wnd* w = wget(hwnd);
    if (!w || !w->ns || getenv("Y0_WINDOWED")) return;
    NSWindow* ns = w->ns;
    void (^go)(void) = ^{
        if (user_away()) { fs_pending = on; fs_pending_hwnd = hwnd; return; }
        if (!!(ns.styleMask & NSWindowStyleMaskFullScreen) != !!on) [ns toggleFullScreen:nil];
    };
    if (pthread_main_np()) go(); else dispatch_async(dispatch_get_main_queue(), go);
}
void* y0_metal_layer(uint64_t hwnd) {
    wnd* w = wget(hwnd);
    return w ? (__bridge void*)w->view.layer : NULL;
}

#define U(n) { "user32", #n, h_##n },
const y0_export y0_user32_exports[] = {
    U(RegisterClassW) U(CreateWindowExW) U(ShowWindow) U(ShowWindowAsync) U(UpdateWindow) U(DestroyWindow) U(IsWindow)
    U(IsWindowVisible) U(PeekMessageW) U(TranslateMessage) U(DispatchMessageW) U(PostMessageW) U(SendMessageW) U(PostQuitMessage)
    U(DefWindowProcW) U(GetWindowLongPtrW) U(SetWindowLongPtrW) U(GetWindowLongW) U(SetWindowLongW) U(GetClientRect) U(GetWindowRect)
    U(SetWindowPos) U(MoveWindow) U(AdjustWindowRectEx) U(OffsetRect) U(InflateRect) U(PtInRect) U(ScreenToClient) U(ClientToScreen)
    U(GetSystemMetrics) U(EnumDisplaySettingsW) U(EnumDisplayDevicesW) U(EnumDisplayMonitors) U(GetMonitorInfoW) U(GetAsyncKeyState)
    U(GetKeyboardLayout) U(GetCursorPos) U(GetCursorInfo) U(ShowCursor) U(ClipCursor) U(GetClipCursor) U(SetCursorPos) U(LoadCursorW) U(LoadIconW)
    U(RegisterRawInputDevices) U(GetRawInputData) U(GetActiveWindow) U(GetForegroundWindow) U(GetFocus) U(SetFocus)
    U(SetForegroundWindow) U(GetDesktopWindow) U(GetParent) U(EnumWindows) U(GetMenu) U(GetSystemMenu) U(EnableMenuItem)
    U(LockWindowUpdate) U(InvalidateRect) U(ShowScrollBar) U(GetDC) U(ReleaseDC) U(BeginPaint) U(EndPaint) U(DrawTextA)
    U(SetWindowTextW) U(SetWindowTextA) U(GetWindowTextA) U(GetDlgItem) U(GetDlgCtrlID) U(EndDialog) U(DialogBoxParamW) U(MessageBoxA)
    { "gdi32", "SelectObject", h_SelectObject }, { "gdi32", "GetStockObject", h_GetStockObject },
};
const size_t y0_user32_nexports = sizeof y0_user32_exports / sizeof y0_user32_exports[0];
