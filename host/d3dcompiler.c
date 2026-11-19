#include "host.h"
#include "com.h"
#include "k32.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vkd3d_shader.h>

com_obj* y0_make_blob(const void* data, size_t n);

#define TAG(a, b, c, d) ((uint32_t)(a) | (uint32_t)(b) << 8 | (uint32_t)(c) << 16 | (uint32_t)(d) << 24)

typedef struct { y0_ctx* c; uint64_t inc; char dir[1024]; } inc_ctx;

static int open_include(const char* name, bool local, const char* parent, void* ctx, struct vkd3d_shader_code* out) {
    inc_ctx* ic = ctx;
    if (ic->inc == 1) {
        char win[2048], host[4096];
        if (name[0] && name[1] == ':') snprintf(win, sizeof win, "%s", name);
        else snprintf(win, sizeof win, "%s%s", ic->dir, name);
        if (k32_to_host(win, host) < 0) return VKD3D_ERROR;
        FILE* f = fopen(host, "rb");
        if (!f) return VKD3D_ERROR;
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        fseek(f, 0, SEEK_SET);
        char* b = malloc(n + 1);
        if (fread(b, 1, n, f) != (size_t)n) { fclose(f); free(b); return VKD3D_ERROR; }
        fclose(f);
        out->code = b;
        out->size = n;
        return VKD3D_OK;
    }
    uint64_t data = 0;
    uint32_t bytes = 0;
    uint64_t vt = *(uint64_t*)ic->inc;
    uint64_t a[6] = { ic->inc, local ? 0 : 1, (uint64_t)name, (uint64_t)parent, (uint64_t)&data, (uint64_t)&bytes };
    if ((int32_t)y0_guest_call(ic->c, *(uint64_t*)vt, 6, a) < 0) return VKD3D_ERROR;
    out->code = (const void*)data;
    out->size = bytes;
    return VKD3D_OK;
}

static void close_include(const struct vkd3d_shader_code* code, void* ctx) {
    inc_ctx* ic = ctx;
    if (ic->inc == 1) { free((void*)code->code); return; }
    uint64_t vt = *(uint64_t*)ic->inc;
    uint64_t a[2] = { ic->inc, (uint64_t)code->code };
    y0_guest_call(ic->c, *(uint64_t*)(vt + 8), 2, a);
}

static unsigned count_macros(uint64_t defs) {
    unsigned n = 0;
    if (defs) while (((uint64_t*)defs)[2 * n]) n++;
    return n;
}

static void set_errors(uint64_t pp, char* msg) {
    if (!pp) { vkd3d_shader_free_messages(msg); return; }
    *(uint64_t*)pp = msg && *msg ? (uint64_t)y0_make_blob(msg, strlen(msg) + 1) : 0;
    vkd3d_shader_free_messages(msg);
}

static void src_dir(inc_ctx* ic, uint64_t srcname) {
    ic->dir[0] = 0;
    if (!srcname) return;
    snprintf(ic->dir, sizeof ic->dir, "%s", (const char*)srcname);
    char* s = strrchr(ic->dir, '\\');
    char* f = strrchr(ic->dir, '/');
    if (f > s) s = f;
    if (s) s[1] = 0; else ic->dir[0] = 0;
}

static uint32_t compile(y0_ctx* c, const void* src, size_t n, uint64_t srcname, uint64_t defs, uint64_t inc, const char* entry, const char* target,
                        uint32_t flags, uint64_t ppcode, uint64_t pperr) {
    if (ppcode) *(uint64_t*)ppcode = 0;
    if (pperr) *(uint64_t*)pperr = 0;
    if (!src || !target) return 0x80070057;
    int major = 0, minor = 0;
    const char* u = strchr(target, '_');
    if (u) sscanf(u + 1, "%d_%d", &major, &minor);
    inc_ctx ic = { c, inc };
    src_dir(&ic, srcname);
    struct vkd3d_shader_compile_option opts[4];
    unsigned no = 0;
    opts[no++] = (struct vkd3d_shader_compile_option){ VKD3D_SHADER_COMPILE_OPTION_API_VERSION, VKD3D_SHADER_API_VERSION_1_19 };
    if (flags & (1u << 3)) opts[no++] = (struct vkd3d_shader_compile_option){ VKD3D_SHADER_COMPILE_OPTION_PACK_MATRIX_ORDER, VKD3D_SHADER_COMPILE_OPTION_PACK_MATRIX_ROW_MAJOR };
    else if (flags & (1u << 4)) opts[no++] = (struct vkd3d_shader_compile_option){ VKD3D_SHADER_COMPILE_OPTION_PACK_MATRIX_ORDER, VKD3D_SHADER_COMPILE_OPTION_PACK_MATRIX_COLUMN_MAJOR };
    if (flags & (1u << 12)) opts[no++] = (struct vkd3d_shader_compile_option){ VKD3D_SHADER_COMPILE_OPTION_BACKWARD_COMPATIBILITY, VKD3D_SHADER_COMPILE_OPTION_BACKCOMPAT_MAP_SEMANTIC_NAMES };
    struct vkd3d_shader_preprocess_info pp = { VKD3D_SHADER_STRUCTURE_TYPE_PREPROCESS_INFO, NULL, (const struct vkd3d_shader_macro*)defs, count_macros(defs),
                                               inc ? open_include : NULL, inc ? close_include : NULL, &ic };
    struct vkd3d_shader_hlsl_source_info hi = { VKD3D_SHADER_STRUCTURE_TYPE_HLSL_SOURCE_INFO, &pp, entry, { 0 }, target };
    struct vkd3d_shader_compile_info ci = { VKD3D_SHADER_STRUCTURE_TYPE_COMPILE_INFO, &hi, { src, n }, VKD3D_SHADER_SOURCE_HLSL,
                                            major >= 4 ? VKD3D_SHADER_TARGET_DXBC_TPF : major == 1 && !strncmp(target, "fx", 2) ? VKD3D_SHADER_TARGET_FX : VKD3D_SHADER_TARGET_D3D_BYTECODE,
                                            opts, no, VKD3D_SHADER_LOG_INFO, srcname ? (const char*)srcname : NULL };
    if (!strncmp(target, "fx_", 3)) ci.target_type = VKD3D_SHADER_TARGET_FX;
    struct vkd3d_shader_code out = { 0 };
    char* msg = NULL;
    int r = vkd3d_shader_compile(&ci, &out, &msg);
    set_errors(pperr, msg);
    if (r < 0) {
        fprintf(stderr, "[y0 d3dcompiler] D3DCompile(%s, %s) failed: %d\n", entry ? entry : "main", target, r);
        return r == VKD3D_ERROR_OUT_OF_MEMORY ? 0x8007000e : 0x80004005;
    }
    if (ppcode) *(uint64_t*)ppcode = (uint64_t)y0_make_blob(out.code, out.size);
    vkd3d_shader_free_shader_code(&out);
    return 0;
}

static void h_D3DCompile(y0_ctx* c) {
    RET(c, compile(c, (const void*)c->rcx, c->rdx, c->r8, c->r9, ARG(c, 4), (const char*)ARG(c, 5), (const char*)ARG(c, 6), (uint32_t)ARG(c, 7), ARG(c, 9), ARG(c, 10)));
}

static void h_D3DCompile2(y0_ctx* c) {
    if (ARG(c, 9) || ARG(c, 10)) fprintf(stderr, "[y0 d3dcompiler] D3DCompile2 secondary data (flags %llx) is ignored\n", (unsigned long long)ARG(c, 9));
    RET(c, compile(c, (const void*)c->rcx, c->rdx, c->r8, c->r9, ARG(c, 4), (const char*)ARG(c, 5), (const char*)ARG(c, 6), (uint32_t)ARG(c, 7), ARG(c, 12), ARG(c, 13)));
}

static void h_D3DCompileFromFile(y0_ctx* c) {
    char win[2048], host[4096];
    k32_w2u((const uint16_t*)c->rcx, win, sizeof win);
    uint64_t ppcode = ARG(c, 7), pperr = ARG(c, 8);
    if (ppcode) *(uint64_t*)ppcode = 0;
    if (pperr) *(uint64_t*)pperr = 0;
    FILE* f = k32_to_host(win, host) >= 0 ? fopen(host, "rb") : NULL;
    if (!f) { RET(c, 0x80070002); return; }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char* b = malloc(n + 1);
    size_t got = fread(b, 1, n, f);
    fclose(f);
    RET(c, compile(c, b, got, (uint64_t)win, c->rdx, c->r8, (const char*)c->r9, (const char*)ARG(c, 4), (uint32_t)ARG(c, 5), ppcode, pperr));
    free(b);
}

static void h_D3DPreprocess(y0_ctx* c) {
    uint64_t ppcode = ARG(c, 5), pperr = ARG(c, 6);
    if (ppcode) *(uint64_t*)ppcode = 0;
    if (pperr) *(uint64_t*)pperr = 0;
    inc_ctx ic = { c, ARG(c, 4) };
    src_dir(&ic, c->r8);
    struct vkd3d_shader_preprocess_info pp = { VKD3D_SHADER_STRUCTURE_TYPE_PREPROCESS_INFO, NULL, (const struct vkd3d_shader_macro*)c->r9, count_macros(c->r9),
                                               ic.inc ? open_include : NULL, ic.inc ? close_include : NULL, &ic };
    struct vkd3d_shader_compile_info ci = { VKD3D_SHADER_STRUCTURE_TYPE_COMPILE_INFO, &pp, { (const void*)c->rcx, c->rdx }, VKD3D_SHADER_SOURCE_HLSL,
                                            VKD3D_SHADER_TARGET_NONE, NULL, 0, VKD3D_SHADER_LOG_INFO, c->r8 ? (const char*)c->r8 : NULL };
    struct vkd3d_shader_code out = { 0 };
    char* msg = NULL;
    int r = vkd3d_shader_preprocess(&ci, &out, &msg);
    set_errors(pperr, msg);
    if (r < 0) { RET(c, 0x80004005); return; }
    if (ppcode) *(uint64_t*)ppcode = (uint64_t)y0_make_blob(out.code, out.size);
    vkd3d_shader_free_shader_code(&out);
    RET(c, 0);
}

static void h_D3DDisassemble(y0_ctx* c) {
    uint64_t pp = ARG(c, 4);
    if (pp) *(uint64_t*)pp = 0;
    const uint8_t* src = (const uint8_t*)c->rcx;
    if (!src || !pp) { RET(c, 0x80070057); return; }
    enum vkd3d_shader_source_type st = c->rdx >= 4 && !memcmp(src, "DXBC", 4) ? VKD3D_SHADER_SOURCE_DXBC_TPF : VKD3D_SHADER_SOURCE_D3D_BYTECODE;
    struct vkd3d_shader_compile_option o = { VKD3D_SHADER_COMPILE_OPTION_API_VERSION, VKD3D_SHADER_API_VERSION_1_19 };
    struct vkd3d_shader_compile_info ci = { VKD3D_SHADER_STRUCTURE_TYPE_COMPILE_INFO, NULL, { src, c->rdx }, st, VKD3D_SHADER_TARGET_D3D_ASM, &o, 1, VKD3D_SHADER_LOG_INFO, NULL };
    struct vkd3d_shader_code out = { 0 };
    char* msg = NULL;
    int r = vkd3d_shader_compile(&ci, &out, &msg);
    vkd3d_shader_free_messages(msg);
    if (r < 0) { RET(c, 0x80004005); return; }
    char* t = malloc(out.size + 1);
    memcpy(t, out.code, out.size);
    t[out.size] = 0;
    *(uint64_t*)pp = (uint64_t)y0_make_blob(t, out.size + 1);
    free(t);
    vkd3d_shader_free_shader_code(&out);
    RET(c, 0);
}

static void h_D3DCreateBlob(y0_ctx* c) {
    if (!c->rdx) { RET(c, 0x80070057); return; }
    void* z = calloc(1, c->rcx ? c->rcx : 1);
    *(uint64_t*)c->rdx = (uint64_t)y0_make_blob(z, c->rcx);
    free(z);
    RET(c, 0);
}

static int part_tags(uint32_t part, uint32_t* t) {
    switch (part) {
    case 0: t[0] = TAG('I', 'S', 'G', 'N'); t[1] = TAG('I', 'S', 'G', '1'); return 2;
    case 1: t[0] = TAG('O', 'S', 'G', 'N'); t[1] = TAG('O', 'S', 'G', '5'); t[2] = TAG('O', 'S', 'G', '1'); return 3;
    case 2: t[0] = TAG('I', 'S', 'G', 'N'); t[1] = TAG('I', 'S', 'G', '1'); t[2] = TAG('O', 'S', 'G', 'N'); t[3] = TAG('O', 'S', 'G', '5'); t[4] = TAG('O', 'S', 'G', '1'); return 5;
    case 3: t[0] = TAG('P', 'C', 'S', 'G'); t[1] = TAG('P', 'S', 'G', '1'); return 2;
    case 4: t[0] = TAG('I', 'S', 'G', 'N'); t[1] = TAG('I', 'S', 'G', '1'); t[2] = TAG('O', 'S', 'G', 'N'); t[3] = TAG('O', 'S', 'G', '5'); t[4] = TAG('O', 'S', 'G', '1');
            t[5] = TAG('P', 'C', 'S', 'G'); t[6] = TAG('P', 'S', 'G', '1'); return 7;
    case 5: t[0] = TAG('S', 'D', 'B', 'G'); return 1;
    case 6: t[0] = TAG('A', 'o', 'n', '9'); return 1;
    case 7: t[0] = TAG('X', 'N', 'A', 'P'); return 1;
    case 8: t[0] = TAG('X', 'N', 'A', 'S'); return 1;
    case 9: t[0] = TAG('I', 'L', 'D', 'B'); return 1;
    case 10: t[0] = TAG('P', 'R', 'I', 'V'); return 1;
    case 11: t[0] = TAG('R', 'T', 'S', '0'); return 1;
    case 12: t[0] = TAG('I', 'L', 'D', 'N'); return 1;
    }
    return 0;
}

static uint32_t extract(const void* src, size_t n, const uint32_t* tags, int nt, int keep, uint64_t pp) {
    if (pp) *(uint64_t*)pp = 0;
    if (!src || !pp) return 0x80070057;
    struct vkd3d_shader_dxbc_desc d;
    char* msg = NULL;
    if (vkd3d_shader_parse_dxbc(&(struct vkd3d_shader_code){ src, n }, 0, &d, &msg) < 0) { vkd3d_shader_free_messages(msg); return 0x80004005; }
    vkd3d_shader_free_messages(msg);
    struct vkd3d_shader_dxbc_section_desc* s = calloc(d.section_count + 1, sizeof *s);
    size_t k = 0;
    for (size_t i = 0; i < d.section_count; i++) {
        int hit = 0;
        for (int j = 0; j < nt; j++) if (d.sections[i].tag == tags[j]) hit = 1;
        if (hit == keep) s[k++] = d.sections[i];
    }
    uint32_t hr = 0;
    if (keep && nt == 1 && k == 1) {
        *(uint64_t*)pp = (uint64_t)y0_make_blob(s[0].data.code, s[0].data.size);
    } else if (keep && !k) {
        hr = 0x80004005;
    } else {
        struct vkd3d_shader_code out = { 0 };
        if (vkd3d_shader_serialize_dxbc(k, s, &out, &msg) < 0) hr = 0x80004005;
        else { *(uint64_t*)pp = (uint64_t)y0_make_blob(out.code, out.size); vkd3d_shader_free_shader_code(&out); }
        vkd3d_shader_free_messages(msg);
    }
    free(s);
    vkd3d_shader_free_dxbc(&d);
    return hr;
}

static void h_D3DGetBlobPart(y0_ctx* c) {
    uint32_t t[8];
    int nt = part_tags((uint32_t)c->r8, t);
    if (!nt) { if (ARG(c, 4)) *(uint64_t*)ARG(c, 4) = 0; RET(c, 0x80070057); return; }
    RET(c, extract((const void*)c->rcx, c->rdx, t, nt, 1, ARG(c, 4)));
}

static void sig_blob(y0_ctx* c, uint32_t part) {
    uint32_t t[8];
    int nt = part_tags(part, t);
    RET(c, extract((const void*)c->rcx, c->rdx, t, nt, 1, c->r8));
}
static void h_D3DGetInputSignatureBlob(y0_ctx* c) { sig_blob(c, 0); }
static void h_D3DGetOutputSignatureBlob(y0_ctx* c) { sig_blob(c, 1); }
static void h_D3DGetInputAndOutputSignatureBlob(y0_ctx* c) { sig_blob(c, 2); }

static void h_D3DStripShader(y0_ctx* c) {
    uint32_t f = (uint32_t)c->r8, t[16];
    int n = 0;
    if (f & 1) { t[n++] = TAG('R', 'D', 'E', 'F'); t[n++] = TAG('S', 'T', 'A', 'T'); }
    if (f & 2) { t[n++] = TAG('S', 'D', 'B', 'G'); t[n++] = TAG('S', 'P', 'D', 'B'); t[n++] = TAG('I', 'L', 'D', 'B'); t[n++] = TAG('I', 'L', 'D', 'N'); }
    if (f & 4) { t[n++] = TAG('X', 'N', 'A', 'P'); t[n++] = TAG('X', 'N', 'A', 'S'); }
    if (f & 8) t[n++] = TAG('P', 'R', 'I', 'V');
    if (f & 16) t[n++] = TAG('R', 'T', 'S', '0');
    RET(c, extract((const void*)c->rcx, c->rdx, t, n, 0, c->r9));
}

#define D(n) { "d3dcompiler_47", #n, h_##n }, { "d3dcompiler_43", #n, h_##n },
const y0_export y0_d3dcompiler_exports[] = {
    D(D3DCompile) D(D3DCompile2) D(D3DCompileFromFile) D(D3DPreprocess) D(D3DDisassemble) D(D3DCreateBlob) D(D3DGetBlobPart)
    D(D3DGetInputSignatureBlob) D(D3DGetOutputSignatureBlob) D(D3DGetInputAndOutputSignatureBlob) D(D3DStripShader)
};
const size_t y0_d3dcompiler_nexports = sizeof y0_d3dcompiler_exports / sizeof y0_d3dcompiler_exports[0];
