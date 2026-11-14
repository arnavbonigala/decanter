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

#include "com.h"

static uint64_t m(uint64_t obj, const char* iface, const char* name) {
    for (int i = 0; i < com_nifaces; i++) {
        if (strcmp(com_ifaces[i].name, iface)) continue;
        for (int k = 0; k < com_ifaces[i].n; k++) if (!strcmp(com_ifaces[i].m[k].name, name)) return vt(obj, k);
    }
    y0_fatal("no method %s::%s", iface, name);
}

static void* slurp(const char* path, uint64_t* len) {
    FILE* f = fopen(path, "rb");
    if (!f) y0_fatal("cannot open %s", path);
    fseek(f, 0, SEEK_END);
    *len = (uint64_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    void* p = malloc(*len);
    fread(p, 1, *len, f);
    fclose(f);
    return p;
}

int y0_selftest_draw(y0_ctx* c, const char* shader_dir) {
    uint16_t cls[] = { 'Y', '1', 0 };
    uint8_t wc[72] = { 0 };
    uint64_t clsp = (uint64_t)cls, def = y0_thunk_for("user32", "DefWindowProcW");
    memcpy(wc + 64, &clsp, 8);
    memcpy(wc + 8, &def, 8);
    uint64_t a1[1] = { (uint64_t)wc };
    gcall(c, y0_thunk_for("user32", "RegisterClassW"), 1, a1);
    uint16_t title[] = { 'Y', 'a', 'k', 'u', 'z', 'a', ' ', '0', ' ', 's', 'h', 'a', 'd', 'e', 'r', 's', 0 };
    uint64_t w[12] = { 0, (uint64_t)cls, (uint64_t)title, 0x10cf0000, 0, 0, 512, 512, 0, 0, 0, 0 };
    uint64_t hwnd = gcall(c, y0_thunk_for("user32", "CreateWindowExW"), 12, w);
    uint64_t dev = 0, ctx = 0, fl = 0, fac = 0, sc = 0, back = 0, rtv = 0;
    uint64_t d[10] = { 0, 1, 0, 0, 0, 0, 7, (uint64_t)&dev, (uint64_t)&fl, (uint64_t)&ctx };
    gcall(c, y0_thunk_for("d3d11", "D3D11CreateDevice"), 10, d);
    uint8_t iid[16] = { 0 };
    uint64_t f[2] = { (uint64_t)iid, (uint64_t)&fac };
    gcall(c, y0_thunk_for("dxgi", "CreateDXGIFactory1"), 2, f);
    uint8_t sd[72] = { 0 };
    uint32_t wh[5] = { 512, 512, 60, 1, 87 };
    memcpy(sd, wh, 20);
    memcpy(sd + 48, &hwnd, 8);
    uint64_t s4[4] = { fac, dev, (uint64_t)sd, (uint64_t)&sc };
    gcall(c, m(fac, "IDXGIFactory1", "CreateSwapChain"), 4, s4);
    uint64_t gb[4] = { sc, 0, (uint64_t)iid, (uint64_t)&back };
    gcall(c, m(sc, "IDXGISwapChain", "GetBuffer"), 4, gb);
    uint64_t cr[4] = { dev, back, 0, (uint64_t)&rtv };
    gcall(c, m(dev, "ID3D11Device", "CreateRenderTargetView"), 4, cr);

    char p[1024];
    uint64_t vlen, plen, vs = 0, ps = 0, layout = 0;
    snprintf(p, sizeof p, "%s/cima_shader_w64_0000.dxbc", shader_dir);
    void* vcode = slurp(p, &vlen);
    snprintf(p, sizeof p, "%s/cima_shader_w64_0001.dxbc", shader_dir);
    void* pcode = slurp(p, &plen);
    uint64_t cv[5] = { dev, (uint64_t)vcode, vlen, 0, (uint64_t)&vs };
    if (gcall(c, m(dev, "ID3D11Device", "CreateVertexShader"), 5, cv)) return 3;
    uint64_t cp[5] = { dev, (uint64_t)pcode, plen, 0, (uint64_t)&ps };
    if (gcall(c, m(dev, "ID3D11Device", "CreatePixelShader"), 5, cp)) return 4;

    static const char* names[3] = { "POSITION", "NORMAL", "TEXCOORD" };
    uint8_t els[3][32];
    uint32_t fmts[3] = { 6, 6, 16 }, offs[3] = { 0, 12, 24 };
    for (int i = 0; i < 3; i++) {
        memset(els[i], 0, 32);
        uint64_t np = (uint64_t)names[i];
        memcpy(els[i], &np, 8);
        memcpy(els[i] + 12, &fmts[i], 4);
        memcpy(els[i] + 20, &offs[i], 4);
    }
    uint64_t il[6] = { dev, (uint64_t)els, 3, (uint64_t)vcode, vlen, (uint64_t)&layout };
    gcall(c, m(dev, "ID3D11Device", "CreateInputLayout"), 6, il);

    float verts[6][8] = {
        { -0.8f, -0.8f, 0.5f, 0, 0, -1, 0, 1 }, { -0.8f, 0.8f, 0.5f, 0, 0, -1, 0, 0 }, { 0.8f, 0.8f, 0.5f, 0, 0, -1, 1, 0 },
        { -0.8f, -0.8f, 0.5f, 0, 0, -1, 0, 1 }, { 0.8f, 0.8f, 0.5f, 0, 0, -1, 1, 0 }, { 0.8f, -0.8f, 0.5f, 0, 0, -1, 1, 1 } };
    uint32_t bd[6] = { sizeof verts, 0, 1, 0, 0, 0 };
    uint64_t init[2] = { (uint64_t)verts, 0 };
    uint64_t vb = 0;
    uint64_t cb_[4] = { dev, (uint64_t)bd, (uint64_t)init, (uint64_t)&vb };
    gcall(c, m(dev, "ID3D11Device", "CreateBuffer"), 4, cb_);

    float cbdata[16][32][4];
    memset(cbdata, 0, sizeof cbdata);
    float (*c10)[4] = cbdata[10];
    c10[0][0] = 1; c10[1][1] = 1; c10[2][2] = 1;
    float (*c12)[4] = cbdata[12];
    c12[0][0] = 1; c12[1][1] = 1; c12[2][2] = 1; c12[3][3] = 1;
    c12[4][0] = 1; c12[5][1] = 1; c12[6][2] = 1;
    cbdata[3][6][2] = 1;
    cbdata[3][0][0] = cbdata[3][0][1] = cbdata[3][0][2] = 1;
    for (int k = 0; k < 4; k++) { cbdata[7][9][k] = 1; cbdata[6][0][k] = 1; }
    cbdata[5][1][3] = 1;
    uint64_t cbs[16] = { 0 };
    int used[] = { 3, 5, 6, 7, 10, 12 };
    for (int i = 0; i < 6; i++) {
        uint32_t cbd[6] = { 512, 0, 4, 0, 0, 0 };
        uint64_t ci[2] = { (uint64_t)cbdata[used[i]], 0 };
        uint64_t a[4] = { dev, (uint64_t)cbd, (uint64_t)ci, (uint64_t)&cbs[used[i]] };
        gcall(c, m(dev, "ID3D11Device", "CreateBuffer"), 4, a);
    }

    uint32_t tex[64 * 64];
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) tex[y * 64 + x] = ((x / 8 + y / 8) & 1) ? 0xff2060e0 : 0xfff0c020;
    uint32_t td[11] = { 64, 64, 1, 1, 28, 1, 0, 0, 8, 0, 0 };
    uint64_t tinit[2] = { (uint64_t)tex, 256 };
    uint64_t t2d = 0, srv = 0, samp = 0;
    uint64_t ta[4] = { dev, (uint64_t)td, (uint64_t)tinit, (uint64_t)&t2d };
    gcall(c, m(dev, "ID3D11Device", "CreateTexture2D"), 4, ta);
    uint64_t sa[4] = { dev, t2d, 0, (uint64_t)&srv };
    gcall(c, m(dev, "ID3D11Device", "CreateShaderResourceView"), 4, sa);
    uint32_t smp[13] = { 0, 3, 3, 3, 0, 1, 0, 0, 0, 0, 0, 0, 0x7f7fffff };
    uint64_t sma[3] = { dev, (uint64_t)smp, (uint64_t)&samp };
    gcall(c, m(dev, "ID3D11Device", "CreateSamplerState"), 3, sma);

    uint64_t msg[6] = { 0 };
    for (int frame = 0; frame < 150; frame++) {
        float col[4] = { 0.05f, 0.05f, 0.08f, 1 };
        uint64_t cl[3] = { ctx, rtv, (uint64_t)col };
        gcall(c, m(ctx, "ID3D11DeviceContext", "ClearRenderTargetView"), 3, cl);
        uint64_t om[4] = { ctx, 1, (uint64_t)&rtv, 0 };
        gcall(c, m(ctx, "ID3D11DeviceContext", "OMSetRenderTargets"), 4, om);
        float vp[6] = { 0, 0, 512, 512, 0, 1 };
        uint64_t rv[3] = { ctx, 1, (uint64_t)vp };
        gcall(c, m(ctx, "ID3D11DeviceContext", "RSSetViewports"), 3, rv);
        uint64_t ila[2] = { ctx, layout };
        gcall(c, m(ctx, "ID3D11DeviceContext", "IASetInputLayout"), 2, ila);
        uint32_t stride = 32, off = 0;
        uint64_t vba[6] = { ctx, 0, 1, (uint64_t)&vb, (uint64_t)&stride, (uint64_t)&off };
        gcall(c, m(ctx, "ID3D11DeviceContext", "IASetVertexBuffers"), 6, vba);
        uint64_t tp[2] = { ctx, 4 };
        gcall(c, m(ctx, "ID3D11DeviceContext", "IASetPrimitiveTopology"), 2, tp);
        uint64_t vsa[4] = { ctx, vs, 0, 0 };
        gcall(c, m(ctx, "ID3D11DeviceContext", "VSSetShader"), 4, vsa);
        uint64_t psa[4] = { ctx, ps, 0, 0 };
        gcall(c, m(ctx, "ID3D11DeviceContext", "PSSetShader"), 4, psa);
        uint64_t cba[4] = { ctx, 0, 16, (uint64_t)cbs };
        gcall(c, m(ctx, "ID3D11DeviceContext", "VSSetConstantBuffers"), 4, cba);
        uint64_t sra[4] = { ctx, 0, 1, (uint64_t)&srv };
        gcall(c, m(ctx, "ID3D11DeviceContext", "PSSetShaderResources"), 4, sra);
        uint64_t spa[4] = { ctx, 0, 1, (uint64_t)&samp };
        gcall(c, m(ctx, "ID3D11DeviceContext", "PSSetSamplers"), 4, spa);
        uint64_t dr[3] = { ctx, 6, 0 };
        gcall(c, m(ctx, "ID3D11DeviceContext", "Draw"), 3, dr);
        uint64_t pr[3] = { sc, 1, 0 };
        gcall(c, m(sc, "IDXGISwapChain", "Present"), 3, pr);
        uint64_t pm[5] = { (uint64_t)msg, 0, 0, 0, 1 };
        while (gcall(c, y0_thunk_for("user32", "PeekMessageW"), 5, pm)) {}
        usleep(16000);
    }
    fprintf(stderr, "selftest draw: 150 frames drawn with Yakuza 0 shaders cima_shader_w64_0000/0001\n");
    return 0;
}

const uint32_t* y0_lookup_function(uint64_t pc);
uint64_t y0_virtual_unwind(int type, uint64_t base, uint64_t pc, const uint32_t* fe, uint8_t* ctx, uint64_t* hd, uint64_t* frame);

int y0_selftest_unwind(void) {
    const uint32_t* rf = (const uint32_t*)(y0_main.base + y0_main.pdata_rva);
    size_t n = y0_main.pdata_size / 12, ok = 0, bad = 0, with_handler = 0;
    for (size_t i = 0; i < n; i++) {
        const uint32_t* e = rf + 3 * i;
        if (!e[0]) continue;
        const uint32_t* f = y0_lookup_function(y0_main.image_base + e[0]);
        const uint32_t* g = y0_lookup_function(y0_main.image_base + e[1] - 1);
        if (f == e && g == e) ok++; else bad++;
        const uint8_t* ui = y0_main.base + e[2];
        if (!((ui[0] >> 3) & 4) && ((ui[0] >> 3) & 3)) with_handler++;
    }
    static uint8_t stack[1 << 20];
    uint8_t ctx[0x4d0];
    int unwound = 0, tested = 0;
    for (size_t i = 0; i < n && tested < 2000; i++) {
        const uint32_t* e = rf + 3 * i;
        const uint8_t* ui = y0_main.base + e[2];
        if (((ui[0] >> 3) & 4) || (ui[3] & 15)) continue;
        tested++;
        memset(ctx, 0, sizeof ctx);
        for (int k = 0; k < (1 << 17); k++) ((uint64_t*)stack)[k] = 0x1111111100000000ull + k;
        *(uint64_t*)(ctx + 0x98) = (uint64_t)stack + 1024;
        uint64_t frame = 0, hd = 0;
        uint64_t pc = y0_main.image_base + e[0] + ui[1];
        y0_virtual_unwind(0, y0_main.image_base, pc, e, ctx, &hd, &frame);
        uint64_t rsp = *(uint64_t*)(ctx + 0x98), rip = *(uint64_t*)(ctx + 0xf8);
        uint64_t idx = (rsp - 8 - (uint64_t)stack) / 8;
        if (rsp > (uint64_t)stack + 1024 && rip == 0x1111111100000000ull + idx) unwound++;
    }
    fprintf(stderr, "unwind selftest: lookup %zu ok / %zu bad over %zu pdata entries; %zu functions with EH/UH handlers;\n"
            "  after-prolog virtual unwind recovered the planted return address for %d / %d frame-less functions\n",
            ok, bad, n, with_handler, unwound, tested);
    return bad != 0 || unwound != tested;
}

int y0_selftest_unwind_misses(void) {
    const uint32_t* rf = (const uint32_t*)(y0_main.base + y0_main.pdata_rva);
    size_t n = y0_main.pdata_size / 12;
    static uint8_t stack[1 << 20];
    uint8_t ctx[0x4d0];
    int tested = 0, shown = 0;
    for (size_t i = 0; i < n && tested < 2000; i++) {
        const uint32_t* e = rf + 3 * i;
        const uint8_t* ui = y0_main.base + e[2];
        if (((ui[0] >> 3) & 4) || (ui[3] & 15)) continue;
        tested++;
        memset(ctx, 0, sizeof ctx);
        for (int k = 0; k < (1 << 17); k++) ((uint64_t*)stack)[k] = 0x1111111100000000ull + k;
        *(uint64_t*)(ctx + 0x98) = (uint64_t)stack + 1024;
        uint64_t frame = 0, hd = 0, pc = y0_main.image_base + e[0] + ui[1];
        y0_virtual_unwind(0, y0_main.image_base, pc, e, ctx, &hd, &frame);
        uint64_t rsp = *(uint64_t*)(ctx + 0x98), rip = *(uint64_t*)(ctx + 0xf8);
        uint64_t idx = (rsp - 8 - (uint64_t)stack) / 8;
        if (rsp > (uint64_t)stack + 1024 && rip == 0x1111111100000000ull + idx) continue;
        if (shown++ < 13) {
            fprintf(stderr, "miss rva %x prolog %u codes %u bytes@pc:", e[0], ui[1], ui[2]);
            for (int k = 0; k < 8; k++) fprintf(stderr, " %02x", ((uint8_t*)pc)[k]);
            fprintf(stderr, "  ops:");
            for (int k = 0; k < ui[2]; k++) fprintf(stderr, " %04x", ((uint16_t*)(ui + 4))[k]);
            fprintf(stderr, "\n");
        }
    }
    return 0;
}
