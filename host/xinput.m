#import <GameController/GameController.h>
#include "host.h"
#include <pthread.h>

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
static int read_pad(uint32_t i, uint8_t* s, int guide) {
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
    if (!enabled) b = 0;
    uint8_t gp[12];
    memcpy(gp, &b, 2);
    gp[2] = enabled ? (uint8_t)(e.leftTrigger.value * 255.0f + 0.5f) : 0;
    gp[3] = enabled ? (uint8_t)(e.rightTrigger.value * 255.0f + 0.5f) : 0;
    int16_t ax[4] = { 0, 0, 0, 0 };
    if (enabled) {
        ax[0] = axis(e.leftThumbstick.xAxis.value);
        ax[1] = axis(e.leftThumbstick.yAxis.value);
        ax[2] = axis(e.rightThumbstick.xAxis.value);
        ax[3] = axis(e.rightThumbstick.yAxis.value);
    }
    memcpy(gp + 4, ax, 8);
    pthread_mutex_lock(&xm);
    if (memcmp(last[i], gp, 12)) { memcpy(last[i], gp, 12); packet[i]++; }
    uint32_t pk = packet[i];
    pthread_mutex_unlock(&xm);
    memcpy(s, &pk, 4);
    memcpy(s + 4, gp, 12);
    return 1;
}
static void get_state(y0_ctx* c, int guide) {
    uint32_t i = (uint32_t)c->rcx;
    if (i > 3 || !c->rdx) { RET(c, 160); return; }
    RET(c, read_pad(i, (uint8_t*)c->rdx, guide) ? 0 : 1167);
}
static void h_XInputGetState(y0_ctx* c) { get_state(c, 0); }
static void h_XInputGetStateEx(y0_ctx* c) { get_state(c, 1); }
static void h_XInputSetState(y0_ctx* c) {
    uint32_t i = (uint32_t)c->rcx;
    if (i > 3 || !c->rdx) { RET(c, 160); return; }
    RET(c, pad(i).extendedGamepad ? 0 : 1167);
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
    uint16_t vib = 0xffff;
    memcpy(p + 16, &vib, 2);
    memcpy(p + 18, &vib, 2);
    RET(c, 0);
}
static void h_XInputEnable(y0_ctx* c) { enabled = (uint32_t)c->rcx != 0; }
static void h_XInputGetBatteryInformation(y0_ctx* c) {
    uint32_t i = (uint32_t)c->rcx;
    uint8_t* p = (uint8_t*)c->r8;
    if (i > 3 || !p) { RET(c, 160); return; }
    GCController* g = pad(i);
    if (!g.extendedGamepad) { p[0] = 0; p[1] = 0; RET(c, 1167); return; }
    GCDeviceBattery* b = g.battery;
    if (!b || b.batteryState == GCDeviceBatteryStateUnknown) { p[0] = 1; p[1] = 3; RET(c, 0); return; }
    p[0] = b.batteryState == GCDeviceBatteryStateCharging || b.batteryState == GCDeviceBatteryStateFull ? 1 : 2;
    p[1] = b.batteryLevel > 0.7f ? 3 : b.batteryLevel > 0.4f ? 2 : b.batteryLevel > 0.1f ? 1 : 0;
    RET(c, 0);
}
static void h_XInputGetKeystroke(y0_ctx* c) {
    uint32_t i = (uint32_t)c->rcx;
    if (i != 0xff && i > 3) { RET(c, 160); return; }
    if (i != 0xff && !pad(i).extendedGamepad) { RET(c, 1167); return; }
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
