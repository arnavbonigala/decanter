#import <GameController/GameController.h>
#import <CoreHaptics/CoreHaptics.h>
#include "host.h"
#include <pthread.h>
#include <time.h>

static pthread_mutex_t xm = PTHREAD_MUTEX_INITIALIZER;
static GCController* slots[4];
static uint32_t packet[4];
static uint8_t last[4][12];
static int enabled = 1, watching;

static void assign(void) {
    NSArray<GCController*>* list = [GCController controllers];
    pthread_mutex_lock(&xm);
    for (int i = 0; i < 4; i++) if (slots[i] && ![list containsObject:slots[i]]) slots[i] = nil;
    for (GCController* g in list) {
        if (!g.extendedGamepad) continue;
        int have = 0;
        for (int i = 0; i < 4; i++) if (slots[i] == g) have = 1;
        if (have) continue;
        for (int i = 0; i < 4; i++) if (!slots[i]) { slots[i] = g; g.playerIndex = (GCControllerPlayerIndex)i; break; }
    }
    pthread_mutex_unlock(&xm);
}
static void watch(void) {
    if (watching) return;
    watching = 1;
    void (^go)(void) = ^{
        NSNotificationCenter* nc = [NSNotificationCenter defaultCenter];
        [nc addObserverForName:GCControllerDidConnectNotification object:nil queue:nil usingBlock:^(NSNotification* n) { assign(); }];
        [nc addObserverForName:GCControllerDidDisconnectNotification object:nil queue:nil usingBlock:^(NSNotification* n) { assign(); }];
        GCController.shouldMonitorBackgroundEvents = YES;
        assign();
    };
    if (pthread_main_np()) go(); else dispatch_async(dispatch_get_main_queue(), go);
}
static GCController* pad(uint32_t i) {
    watch();
    pthread_mutex_lock(&xm);
    GCController* g = i < 4 ? slots[i] : nil;
    pthread_mutex_unlock(&xm);
    return g;
}
static int16_t axis(float v) {
    if (v > 1) v = 1;
    if (v < -1) v = -1;
    return (int16_t)(v >= 0 ? v * 32767.0f : v * 32768.0f);
}
static int read_pad_en(uint32_t i, uint8_t* s, int guide, int en) {
    GCController* g = pad(i);
    GCExtendedGamepad* e = g.extendedGamepad;
    if (!e) return 0;
    uint16_t b = 0;
    if (e.dpad.up.pressed) b |= 0x1;
    if (e.dpad.down.pressed) b |= 0x2;
    if (e.dpad.left.pressed) b |= 0x4;
    if (e.dpad.right.pressed) b |= 0x8;
    if (e.buttonMenu.pressed) b |= 0x10;
    if (e.buttonOptions.pressed) b |= 0x20;
    if (e.leftThumbstickButton.pressed) b |= 0x40;
    if (e.rightThumbstickButton.pressed) b |= 0x80;
    if (e.leftShoulder.pressed) b |= 0x100;
    if (e.rightShoulder.pressed) b |= 0x200;
    if (guide && e.buttonHome.pressed) b |= 0x400;
    if (e.buttonA.pressed) b |= 0x1000;
    if (e.buttonB.pressed) b |= 0x2000;
    if (e.buttonX.pressed) b |= 0x4000;
    if (e.buttonY.pressed) b |= 0x8000;
    if (!en) b = 0;
    uint8_t gp[12];
    memcpy(gp, &b, 2);
    gp[2] = en ? (uint8_t)(e.leftTrigger.value * 255.0f + 0.5f) : 0;
    gp[3] = en ? (uint8_t)(e.rightTrigger.value * 255.0f + 0.5f) : 0;
    int16_t ax[4] = { 0, 0, 0, 0 };
    if (en) {
        ax[0] = axis(e.leftThumbstick.xAxis.value);
        ax[1] = axis(e.leftThumbstick.yAxis.value);
        ax[2] = axis(e.rightThumbstick.xAxis.value);
        ax[3] = axis(e.rightThumbstick.yAxis.value);
    }
    memcpy(gp + 4, ax, 8);
    if (guide > 1) { memcpy(s + 4, gp, 12); return 1; }
    pthread_mutex_lock(&xm);
    if (memcmp(last[i], gp, 12)) { memcpy(last[i], gp, 12); packet[i]++; }
    uint32_t pk = packet[i];
    pthread_mutex_unlock(&xm);
    memcpy(s, &pk, 4);
    memcpy(s + 4, gp, 12);
    return 1;
}
static int read_pad(uint32_t i, uint8_t* s, int guide) { return read_pad_en(i, s, guide, enabled); }
int y0_pad_raw(uint32_t i, uint8_t* gp, char* name, int cap) {
    uint8_t s[16];
    if (!read_pad_en(i, s, 2, 1)) return 0;
    memcpy(gp, s + 4, 12);
    if (name && cap > 0) {
        GCController* g = pad(i);
        snprintf(name, (size_t)cap, "%s", g.vendorName ? g.vendorName.UTF8String : "Controller");
    }
    return 1;
}
static void get_state(y0_ctx* c, int guide) {
    uint32_t i = (uint32_t)c->rcx;
    if (i > 3 || !c->rdx) { RET(c, 160); return; }
    RET(c, read_pad(i, (uint8_t*)c->rdx, guide) ? 0 : 1167);
}
static void h_XInputGetState(y0_ctx* c) { get_state(c, 0); }
static void h_XInputGetStateEx(y0_ctx* c) { get_state(c, 1); }
typedef struct { CHHapticEngine* engine; id<CHHapticAdvancedPatternPlayer> player; float level; int failed; } motor;
static motor motors[4][2];
static __weak GCController* motor_owner[4];
static dispatch_queue_t hq;

static void motor_set(GCController* g, int slot, int side, float level) API_AVAILABLE(macos(11.0)) {
    motor* m = &motors[slot][side];
    if (motor_owner[slot] != g) {
        for (int k = 0; k < 2; k++) {
            [motors[slot][k].player stopAtTime:0 error:nil];
            [motors[slot][k].engine stopWithCompletionHandler:nil];
            motors[slot][k] = (motor){ 0 };
        }
        motor_owner[slot] = g;
    }
    if (m->failed || (m->level == level && m->player)) return;
    m->level = level;
    NSError* err = nil;
    if (!m->engine) {
        GCDeviceHaptics* h = g.haptics;
        if (!h) { m->failed = 1; return; }
        GCHapticsLocality loc = side == 0 ? GCHapticsLocalityLeftHandle : GCHapticsLocalityRightHandle;
        if (![h.supportedLocalities containsObject:loc]) loc = GCHapticsLocalityDefault;
        m->engine = [h createEngineWithLocality:loc];
        if (!m->engine) { m->failed = 1; return; }
        m->engine.playsHapticsOnly = YES;
        m->engine.autoShutdownEnabled = NO;
        m->engine.resetHandler = ^{ motors[slot][side].player = nil; [motors[slot][side].engine startAndReturnError:nil]; };
        if (![m->engine startAndReturnError:&err]) { fprintf(stderr, "[y0 xinput] haptics engine failed: %s\n", err.localizedDescription.UTF8String); m->engine = nil; m->failed = 1; return; }
    }
    if (level <= 0) { [m->player stopAtTime:0 error:nil]; m->player = nil; return; }
    if (!m->player) {
        CHHapticEventParameter* in = [[CHHapticEventParameter alloc] initWithParameterID:CHHapticEventParameterIDHapticIntensity value:1.0f];
        CHHapticEventParameter* sh = [[CHHapticEventParameter alloc] initWithParameterID:CHHapticEventParameterIDHapticSharpness value:side == 0 ? 0.2f : 0.8f];
        CHHapticEvent* ev = [[CHHapticEvent alloc] initWithEventType:CHHapticEventTypeHapticContinuous parameters:@[ in, sh ] relativeTime:0 duration:30];
        CHHapticPattern* pat = [[CHHapticPattern alloc] initWithEvents:@[ ev ] parameters:@[] error:&err];
        m->player = pat ? [m->engine createAdvancedPlayerWithPattern:pat error:&err] : nil;
        if (!m->player) { fprintf(stderr, "[y0 xinput] haptics pattern failed: %s\n", err.localizedDescription.UTF8String); return; }
        m->player.loopEnabled = YES;
        [m->player startAtTime:CHHapticTimeImmediate error:&err];
    }
    CHHapticDynamicParameter* p = [[CHHapticDynamicParameter alloc] initWithParameterID:CHHapticDynamicParameterIDHapticIntensityControl value:level relativeTime:0];
    [m->player sendParameters:@[ p ] atTime:CHHapticTimeImmediate error:nil];
}

static int pad_has_haptics(GCController* g) {
    if (@available(macOS 11.0, *)) return g.haptics != nil;
    return 0;
}

static void h_XInputSetState(y0_ctx* c) {
    uint32_t i = (uint32_t)c->rcx;
    if (i > 3 || !c->rdx) { RET(c, 160); return; }
    GCController* g = pad(i);
    if (!g.extendedGamepad) { RET(c, 1167); return; }
    uint16_t lo, hi;
    memcpy(&lo, (const void*)c->rdx, 2);
    memcpy(&hi, (const uint8_t*)c->rdx + 2, 2);
    if (!enabled) lo = hi = 0;
    if (@available(macOS 11.0, *)) {
        if (!hq) hq = dispatch_queue_create("y0.xinput.haptics", DISPATCH_QUEUE_SERIAL);
        float l = lo / 65535.0f, r = hi / 65535.0f;
        dispatch_async(hq, ^{ motor_set(g, (int)i, 0, l); motor_set(g, (int)i, 1, r); });
    }
    RET(c, 0);
}
static void h_XInputGetCapabilities(y0_ctx* c) {
    uint32_t i = (uint32_t)c->rcx;
    uint8_t* p = (uint8_t*)c->r8;
    if (i > 3 || !p || ((uint32_t)c->rdx & ~1u)) { RET(c, 160); return; }
    if (!pad(i).extendedGamepad) { RET(c, 1167); return; }
    memset(p, 0, 20);
    p[0] = 1;
    p[1] = 1;
    uint16_t btn = 0xf3ff;
    memcpy(p + 4, &btn, 2);
    p[6] = p[7] = 0xff;
    int16_t ax = (int16_t)0xffc0;
    for (int k = 0; k < 4; k++) memcpy(p + 8 + 2 * k, &ax, 2);
    uint16_t vib = pad_has_haptics(pad(i)) ? 0xffff : 0;
    memcpy(p + 16, &vib, 2);
    memcpy(p + 18, &vib, 2);
    RET(c, 0);
}
static void h_XInputEnable(y0_ctx* c) {
    enabled = (uint32_t)c->rcx != 0;
    if (!enabled && hq) {
        if (@available(macOS 11.0, *)) {
            for (uint32_t i = 0; i < 4; i++) {
                GCController* g = pad(i);
                if (g) dispatch_async(hq, ^{ motor_set(g, (int)i, 0, 0); motor_set(g, (int)i, 1, 0); });
            }
        }
    }
}
static void h_XInputGetBatteryInformation(y0_ctx* c) {
    uint32_t i = (uint32_t)c->rcx;
    uint8_t* p = (uint8_t*)c->r8;
    if (i > 3 || !p) { RET(c, 160); return; }
    GCController* g = pad(i);
    if (!g.extendedGamepad) { p[0] = 0; p[1] = 0; RET(c, 1167); return; }
    if ((uint8_t)c->rdx == 1) { p[0] = 0; p[1] = 0; RET(c, 0); return; }
    GCDeviceBattery* b = g.battery;
    if (!b || b.batteryState == GCDeviceBatteryStateUnknown) { p[0] = 1; p[1] = 3; RET(c, 0); return; }
    p[0] = b.batteryState == GCDeviceBatteryStateCharging || b.batteryState == GCDeviceBatteryStateFull ? 1 : 2;
    p[1] = b.batteryLevel > 0.7f ? 3 : b.batteryLevel > 0.4f ? 2 : b.batteryLevel > 0.1f ? 1 : 0;
    RET(c, 0);
}
typedef struct { uint16_t vk, flags; uint8_t user; } kstroke;
static kstroke kq[64];
static int kqh, kqt;
static uint64_t kheld[4];
static uint64_t krep_t[4][34];
static uint16_t kvk(int bit) {
    static const uint16_t v[18] = { 0x5810, 0x5811, 0x5812, 0x5813, 0x5814, 0x5815, 0x5816, 0x5817, 0x5805, 0x5804, 0, 0, 0x5800, 0x5801, 0x5802, 0x5803, 0x5806, 0x5807 };
    if (bit < 18) return v[bit];
    return (uint16_t)(bit < 26 ? 0x5820 + bit - 18 : 0x5830 + bit - 26);
}
static uint64_t thumb_bits(int16_t x, int16_t y, int dz, int base) {
    int up = y > dz, down = y < -dz, right = x > dz, left = x < -dz;
    int k = up && left ? 4 : up && right ? 5 : down && right ? 6 : down && left ? 7 : up ? 0 : down ? 1 : right ? 2 : left ? 3 : -1;
    return k < 0 ? 0 : 1ull << (base + k);
}
static void kpush(uint16_t vk, uint16_t flags, uint8_t user) {
    int n = (kqt + 1) % 64;
    if (n == kqh) return;
    kq[kqt] = (kstroke){ vk, flags, user };
    kqt = n;
}
static void kpoll(uint32_t i) {
    uint8_t s[16];
    if (!read_pad(i, s, 0)) { kheld[i] = 0; return; }
    uint16_t b;
    int16_t ax[4];
    memcpy(&b, s + 4, 2);
    memcpy(ax, s + 8, 8);
    uint64_t now = b & 0xf3ffu;
    if (s[6] > 30) now |= 1ull << 16;
    if (s[7] > 30) now |= 1ull << 17;
    now |= thumb_bits(ax[0], ax[1], 7849, 18) | thumb_bits(ax[2], ax[3], 8689, 26);
    uint64_t t = clock_gettime_nsec_np(CLOCK_MONOTONIC) / 1000000;
    uint64_t prev = kheld[i];
    for (int bit = 0; bit < 34; bit++) {
        uint64_t m = 1ull << bit;
        if (!kvk(bit)) continue;
        if ((now & m) && !(prev & m)) { kpush(kvk(bit), 1, (uint8_t)i); krep_t[i][bit] = t + 400; }
        else if (!(now & m) && (prev & m)) kpush(kvk(bit), 2, (uint8_t)i);
        else if ((now & m) && t >= krep_t[i][bit]) { kpush(kvk(bit), 5, (uint8_t)i); krep_t[i][bit] = t + 100; }
    }
    kheld[i] = now;
}
static void h_XInputGetKeystroke(y0_ctx* c) {
    uint32_t i = (uint32_t)c->rcx;
    uint8_t* out = (uint8_t*)c->r8;
    if ((i != 0xff && i > 3) || !out) { RET(c, 160); return; }
    if (i != 0xff && !pad(i).extendedGamepad) { RET(c, 1167); return; }
    static pthread_mutex_t km = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&km);
    int any = 0;
    for (uint32_t k = 0; k < 4; k++) if ((i == 0xff || k == i) && pad(k).extendedGamepad) { kpoll(k); any = 1; }
    if (!any) { pthread_mutex_unlock(&km); RET(c, 1167); return; }
    for (int k = kqh; k != kqt; k = (k + 1) % 64) {
        if (i != 0xff && kq[k].user != i) continue;
        kstroke e = kq[k];
        for (int j = k; j != kqh; j = (j + 63) % 64) kq[j] = kq[(j + 63) % 64];
        kqh = (kqh + 1) % 64;
        memset(out, 0, 8);
        memcpy(out, &e.vk, 2);
        memcpy(out + 4, &e.flags, 2);
        out[6] = e.user;
        pthread_mutex_unlock(&km);
        RET(c, 0);
        return;
    }
    pthread_mutex_unlock(&km);
    RET(c, 4306);
}
static void h_XInputGetDSoundAudioDeviceGuids(y0_ctx* c) { RET(c, (uint32_t)c->rcx > 3 ? 160 : 1167); }
static void h_XInputGetAudioDeviceIds(y0_ctx* c) { RET(c, (uint32_t)c->rcx > 3 ? 160 : 1167); }
static void h_XInputWaitForGuideButton(y0_ctx* c) { RET(c, 1167); }
static void h_XInputCancelGuideButtonWait(y0_ctx* c) { RET(c, 1167); }
static void h_XInputPowerOffController(y0_ctx* c) { RET(c, 1167); }

#define XN(d, n) { d, #n, h_##n },
#define XS(d)                                                                                                                        \
    XN(d, XInputGetState) XN(d, XInputSetState) XN(d, XInputGetCapabilities) XN(d, XInputEnable) XN(d, XInputGetBatteryInformation) \
    XN(d, XInputGetKeystroke) XN(d, XInputGetDSoundAudioDeviceGuids) XN(d, XInputGetAudioDeviceIds) XN(d, XInputGetStateEx)          \
    { d, "#2", h_XInputGetState }, { d, "#3", h_XInputSetState }, { d, "#4", h_XInputGetCapabilities }, { d, "#5", h_XInputEnable },     \
    { d, "#6", h_XInputGetDSoundAudioDeviceGuids }, { d, "#7", h_XInputGetBatteryInformation }, { d, "#8", h_XInputGetKeystroke },      \
    { d, "#100", h_XInputGetStateEx }, { d, "#101", h_XInputWaitForGuideButton }, { d, "#102", h_XInputCancelGuideButtonWait },          \
    { d, "#103", h_XInputPowerOffController },
const y0_export y0_xinput_exports[] = {
    XS("xinput1_1") XS("xinput1_2") XS("xinput1_3") XS("xinput1_4") XS("xinput9_1_0") XS("xinputuap")
};
const size_t y0_xinput_nexports = sizeof y0_xinput_exports / sizeof y0_xinput_exports[0];
