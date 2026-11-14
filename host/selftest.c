#include "host.h"
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>

static uint64_t gcall(y0_ctx* c, uint64_t va, int n, const uint64_t* a) { return y0_guest_call(c, va, n, a); }
static uint64_t vt(uint64_t obj, int idx) { return ((uint64_t*)*(uint64_t*)obj)[idx]; }

int y0_selftest(y0_ctx* c) {
    uint16_t cls[] = { 'Y', '0', 0 };
    uint8_t wc[72] = { 0 };
    uint64_t clsp = (uint64_t)cls;
    memcpy(wc + 64, &clsp, 8);
    uint64_t def = y0_thunk_for("user32", "DefWindowProcW");
    memcpy(wc + 8, &def, 8);
    uint64_t a[12] = { (uint64_t)wc };
    gcall(c, y0_thunk_for("user32", "RegisterClassW"), 1, a);
    uint16_t title[] = { 'y', '0', 'h', 'o', 's', 't', ' ', 's', 'e', 'l', 'f', 't', 'e', 's', 't', 0 };
    uint64_t w[12] = { 0, (uint64_t)cls, (uint64_t)title, 0x10cf0000, 0, 0, 640, 360, 0, 0, 0, 0 };
    uint64_t hwnd = gcall(c, y0_thunk_for("user32", "CreateWindowExW"), 12, w);
    uint64_t dev = 0, ctx = 0, fl = 0;
    uint64_t d[10] = { 0, 1, 0, 0, 0, 0, 7, (uint64_t)&dev, (uint64_t)&fl, (uint64_t)&ctx };
    if (gcall(c, y0_thunk_for("d3d11", "D3D11CreateDevice"), 10, d)) return 1;
    uint64_t fac = 0;
    uint8_t iid[16] = { 0 };
    uint64_t f[2] = { (uint64_t)iid, (uint64_t)&fac };
    gcall(c, y0_thunk_for("dxgi", "CreateDXGIFactory1"), 2, f);
    uint8_t sd[72] = { 0 };
    uint32_t wh[5] = { 640, 360, 60, 1, 87 };
    memcpy(sd, wh, 20);
    memcpy(sd + 48, &hwnd, 8);
    uint64_t sc = 0;
    uint64_t s[4] = { fac, dev, (uint64_t)sd, (uint64_t)&sc };
    if (gcall(c, vt(fac, 10), 4, s)) return 2;
    uint64_t back = 0, rtv = 0;
    uint64_t gb[4] = { sc, 0, (uint64_t)iid, (uint64_t)&back };
    gcall(c, vt(sc, 9), 4, gb);
    uint64_t cr[4] = { dev, back, 0, (uint64_t)&rtv };
    gcall(c, vt(dev, 9), 4, cr);
    uint64_t msg[6] = { 0 };
    for (int i = 0; i < 180; i++) {
        float col[4] = { 0.1f + 0.5f * (i % 60) / 60.0f, 0.2f, 0.45f, 1 };
        uint64_t cl[3] = { ctx, rtv, (uint64_t)col };
        gcall(c, vt(ctx, 50), 3, cl);
        uint64_t p[3] = { sc, 1, 0 };
        gcall(c, vt(sc, 8), 3, p);
        uint64_t pm[5] = { (uint64_t)msg, 0, 0, 0, 1 };
        while (gcall(c, y0_thunk_for("user32", "PeekMessageW"), 5, pm)) {}
        usleep(16000);
    }
    fprintf(stderr, "selftest: window %llx, device %llx, swapchain %llx, 180 frames cleared and presented\n",
            (unsigned long long)hwnd, (unsigned long long)dev, (unsigned long long)sc);
    return 0;
}
