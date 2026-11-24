#include "host.h"
#include <string.h>
#include <vkd3d_shader.h>
#include <spirv_cross/spirv_cross_c.h>
#include "spvx.h"

enum { BIND_CBV = 0, BIND_SRV = 100, BIND_SAMPLER = 200, BIND_UAV = 300, BIND_COUNTER = 400 };

typedef struct {
    char* msl;
    char entry[64];
    int stage;
    uint32_t cb_mask, srv_mask, sampler_mask, uav_mask, srv_buf_mask, uav_buf_mask, counter_mask;
    uint32_t tg[3];
    y0_spvx_info xi;
} y0_shader_out;

static unsigned base_for(enum vkd3d_shader_descriptor_type t) {
    return t == VKD3D_SHADER_DESCRIPTOR_TYPE_CBV ? BIND_CBV : t == VKD3D_SHADER_DESCRIPTOR_TYPE_SRV ? BIND_SRV
         : t == VKD3D_SHADER_DESCRIPTOR_TYPE_SAMPLER ? BIND_SAMPLER : BIND_UAV;
}

static const uint32_t xbind_vs[][2] = { { Y0_SPVX_VS_OUT, 14 }, { Y0_SPVX_VS_PARAMS, 15 } };
static const uint32_t xbind_gs[][2] = { { Y0_SPVX_GS_IN, 16 }, { Y0_SPVX_GS_OUT, 17 }, { Y0_SPVX_GS_IDX, 18 }, { Y0_SPVX_GS_VERTS, 19 }, { Y0_SPVX_GS_PARAMS, 20 } };
static const uint32_t xbind_hs[][2] = { { Y0_SPVX_HS_IN, 16 }, { Y0_SPVX_HS_OUT, 17 }, { Y0_SPVX_HS_PATCH, 18 }, { Y0_SPVX_HS_FACTORS, 19 }, { Y0_SPVX_HS_VERTS, 20 }, { Y0_SPVX_HS_PARAMS, 21 } };
static int spv_to_msl(const struct vkd3d_shader_code* spv, y0_shader_out* out, int point_size, int mode) {
    spvc_context ctx;
    spvc_context_create(&ctx);
    spvc_parsed_ir ir;
    spvc_compiler comp;
    spvc_compiler_options opts;
    const char* src = NULL;
    int rc = -3;
    if (spvc_context_parse_spirv(ctx, (const SpvId*)spv->code, spv->size / 4, &ir) != SPVC_SUCCESS) goto done;
    if (spvc_context_create_compiler(ctx, SPVC_BACKEND_MSL, ir, SPVC_CAPTURE_MODE_TAKE_OWNERSHIP, &comp) != SPVC_SUCCESS) goto done;
    spvc_compiler_create_compiler_options(comp, &opts);
    spvc_compiler_options_set_uint(opts, SPVC_COMPILER_OPTION_MSL_VERSION, SPVC_MAKE_MSL_VERSION(2, 3, 0));
    spvc_compiler_options_set_bool(opts, SPVC_COMPILER_OPTION_MSL_ENABLE_DECORATION_BINDING, SPVC_FALSE);
    spvc_compiler_options_set_bool(opts, SPVC_COMPILER_OPTION_MSL_TEXTURE_BUFFER_NATIVE, SPVC_TRUE);
    spvc_compiler_options_set_bool(opts, SPVC_COMPILER_OPTION_MSL_TEXTURE_1D_AS_2D, SPVC_TRUE);
    if (!point_size) spvc_compiler_options_set_bool(opts, SPVC_COMPILER_OPTION_MSL_ENABLE_POINT_SIZE_BUILTIN, SPVC_FALSE);
    spvc_compiler_install_compiler_options(comp, opts);
    SpvExecutionModel model = spvc_compiler_get_execution_model(comp);
    out->stage = model == SpvExecutionModelVertex ? 1 : model == SpvExecutionModelGLCompute ? 2 : 0;
    for (int i = 0; i < 3; i++) out->tg[i] = spvc_compiler_get_execution_mode_argument_by_index(comp, SpvExecutionModeLocalSize, i);
    for (int kind = 0; kind < 5; kind++)
        for (unsigned r = 0; r < 32; r++) {
            uint32_t mask = kind == 0 ? out->cb_mask : kind == 1 ? out->srv_mask : kind == 2 ? out->sampler_mask : kind == 3 ? out->uav_mask : out->counter_mask;
            if (!(mask & (1u << r))) continue;
            spvc_msl_resource_binding rb;
            spvc_msl_resource_binding_init(&rb);
            rb.stage = model;
            rb.desc_set = 0;
            rb.binding = (kind == 0 ? BIND_CBV : kind == 1 ? BIND_SRV : kind == 2 ? BIND_SAMPLER : kind == 3 ? BIND_UAV : BIND_COUNTER) + r;
            rb.msl_buffer = kind == 3 ? 16 + r : kind == 4 ? 24 + r : r;
            rb.msl_texture = kind == 3 ? 64 + r : kind == 4 ? 72 + r : r;
            rb.msl_sampler = r;
            spvc_compiler_msl_add_resource_binding(comp, &rb);
        }
    if (mode >= 2) {
        const uint32_t (*xb)[2] = mode == 2 ? xbind_vs : mode == 3 ? xbind_gs : xbind_hs;
        int nx = mode == 2 ? 2 : mode == 3 ? 5 : 6;
        for (int k = 0; k < nx; k++) {
            spvc_msl_resource_binding rb;
            spvc_msl_resource_binding_init(&rb);
            rb.stage = model;
            rb.desc_set = 0;
            rb.binding = xb[k][0];
            rb.msl_buffer = xb[k][1];
            spvc_compiler_msl_add_resource_binding(comp, &rb);
        }
    }
    if (spvc_compiler_compile(comp, &src) != SPVC_SUCCESS) { fprintf(stderr, "[y0 shader] spirv-cross: %s\n", spvc_context_get_last_error_string(ctx)); goto done; }
    free(out->msl);
    out->msl = strdup(src);
    snprintf(out->entry, sizeof out->entry, "%s", spvc_compiler_get_cleansed_entry_point_name(comp, "main", model));
    rc = 0;
done:
    spvc_context_destroy(ctx);
    return rc;
}

int y0_translate_shader_ex(const void* dxbc, size_t len, y0_shader_out* out, int dual);
int y0_translate_shader(const void* dxbc, size_t len, y0_shader_out* out) { return y0_translate_shader_ex(dxbc, len, out, 0); }
int y0_translate_shader_ex(const void* dxbc, size_t len, y0_shader_out* out, int dual) {
    memset(out, 0, sizeof *out);
    struct vkd3d_shader_scan_descriptor_info scan = { .type = VKD3D_SHADER_STRUCTURE_TYPE_SCAN_DESCRIPTOR_INFO };
    struct vkd3d_shader_compile_info ci = {
        .type = VKD3D_SHADER_STRUCTURE_TYPE_COMPILE_INFO,
        .next = &scan,
        .source = { dxbc, len },
        .source_type = VKD3D_SHADER_SOURCE_DXBC_TPF,
        .target_type = VKD3D_SHADER_TARGET_SPIRV_BINARY,
        .log_level = VKD3D_SHADER_LOG_WARNING,
    };
    char* log = NULL;
    if (vkd3d_shader_scan(&ci, &log) < 0) { fprintf(stderr, "[y0 shader] scan failed: %s\n", log ? log : ""); vkd3d_shader_free_messages(log); return -1; }
    vkd3d_shader_free_messages(log);
    log = NULL;

    struct vkd3d_shader_resource_binding* b = calloc(scan.descriptor_count + 1, sizeof *b);
    for (unsigned i = 0; i < scan.descriptor_count; i++) {
        const struct vkd3d_shader_descriptor_info* d = &scan.descriptors[i];
        b[i].type = d->type;
        b[i].register_space = d->register_space;
        b[i].register_index = d->register_index;
        b[i].shader_visibility = VKD3D_SHADER_VISIBILITY_ALL;
        b[i].flags = d->resource_type == VKD3D_SHADER_RESOURCE_BUFFER ? VKD3D_SHADER_BINDING_FLAG_BUFFER : VKD3D_SHADER_BINDING_FLAG_IMAGE;
        if (d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_CBV || d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_SAMPLER) b[i].flags = VKD3D_SHADER_BINDING_FLAG_BUFFER | VKD3D_SHADER_BINDING_FLAG_IMAGE;
        b[i].binding.set = 0;
        b[i].binding.binding = base_for(d->type) + d->register_index;
        b[i].binding.count = 1;
        if (d->register_index < 32) {
            if (d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_CBV) out->cb_mask |= 1u << d->register_index;
            if (d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_SRV) out->srv_mask |= 1u << d->register_index;
            if (d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_SAMPLER) out->sampler_mask |= 1u << d->register_index;
            if (d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_UAV) out->uav_mask |= 1u << d->register_index;
            if (d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_UAV && (d->flags & VKD3D_SHADER_DESCRIPTOR_INFO_FLAG_UAV_COUNTER)) out->counter_mask |= 1u << d->register_index;
            if (d->resource_type == VKD3D_SHADER_RESOURCE_BUFFER && d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_SRV) out->srv_buf_mask |= 1u << d->register_index;
            if (d->resource_type == VKD3D_SHADER_RESOURCE_BUFFER && d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_UAV) out->uav_buf_mask |= 1u << d->register_index;
        }
    }
    unsigned nb = scan.descriptor_count;
    struct vkd3d_shader_uav_counter_binding cnt[32];
    unsigned ncnt = 0;
    for (unsigned r = 0; r < 32; r++) if (out->counter_mask & (1u << r)) {
        memset(&cnt[ncnt], 0, sizeof cnt[ncnt]);
        cnt[ncnt].register_index = r;
        cnt[ncnt].shader_visibility = VKD3D_SHADER_VISIBILITY_ALL;
        cnt[ncnt].binding.binding = BIND_COUNTER + r;
        cnt[ncnt].binding.count = 1;
        ncnt++;
    }
    vkd3d_shader_free_scan_descriptor_info(&scan);

    static const enum vkd3d_shader_spirv_extension exts[] = { VKD3D_SHADER_SPIRV_EXTENSION_EXT_VIEWPORT_INDEX_LAYER };
    struct vkd3d_shader_spirv_target_info ti = {
        .type = VKD3D_SHADER_STRUCTURE_TYPE_SPIRV_TARGET_INFO,
        .environment = VKD3D_SHADER_SPIRV_ENVIRONMENT_VULKAN_1_0,
        .extensions = exts,
        .extension_count = 1,
        .dual_source_blending = dual == 1,
    };
    struct vkd3d_shader_interface_info ii = {
        .type = VKD3D_SHADER_STRUCTURE_TYPE_INTERFACE_INFO,
        .next = &ti,
        .bindings = b,
        .binding_count = nb,
        .uav_counters = cnt,
        .uav_counter_count = ncnt,
    };
    ci.next = &ii;
    struct vkd3d_shader_code spv = { 0 };
    int rc = vkd3d_shader_compile(&ci, &spv, &log);
    free(b);
    if (rc < 0) { fprintf(stderr, "[y0 shader] compile failed: %s\n", log ? log : ""); vkd3d_shader_free_messages(log); return -2; }
    vkd3d_shader_free_messages(log);

    if (dual == 5) {
        y0_spvx_inputs(spv.code, spv.size / 4, &out->xi);
        rc = spv_to_msl(&spv, out, 1, 0);
        vkd3d_shader_free_shader_code(&spv);
        return rc;
    }
    if (dual >= 2) {
        size_t on = 0;
        uint32_t* x = dual == 2 ? y0_spvx_vs_capture(spv.code, spv.size / 4, &on, &out->xi) : dual == 3 ? y0_spvx_gs_compute(spv.code, spv.size / 4, &on, &out->xi) : y0_spvx_hs_compute(spv.code, spv.size / 4, &on, &out->xi);
        vkd3d_shader_free_shader_code(&spv);
        if (!x) return -4;
        struct vkd3d_shader_code xs = { x, on * 4 };
        rc = spv_to_msl(&xs, out, dual == 2 ? 0 : 1, dual);
        free(x);
        return rc;
    }
    rc = spv_to_msl(&spv, out, 1, 0);
    if (!rc && out->stage == 1 && (strstr(out->msl, "[[render_target_array_index]]") || strstr(out->msl, "[[viewport_array_index]]")) && strstr(out->msl, "[[point_size]]")) rc = spv_to_msl(&spv, out, 0, 0);
    vkd3d_shader_free_shader_code(&spv);
    return rc;
}

#include "shader12.h"
static int has_chunk(const uint8_t* b, size_t len, const char* tag) {
    if (len < 32 || memcmp(b, "DXBC", 4)) return 0;
    uint32_t n = *(const uint32_t*)(b + 28);
    for (uint32_t k = 0; k < n && 32 + 4 * k + 4 <= len; k++) {
        uint32_t off = *(const uint32_t*)(b + 32 + 4 * k);
        if (off + 4 <= len && !memcmp(b + off, tag, 4)) return 1;
    }
    return 0;
}
static void copy_sig(const struct vkd3d_shader_signature* s, y0_sig12* out, int* n) {
    *n = 0;
    for (unsigned i = 0; i < s->element_count && *n < 32; i++) {
        const struct vkd3d_shader_signature_element* e = &s->elements[i];
        y0_sig12* o = &out[(*n)++];
        snprintf(o->name, sizeof o->name, "%s", e->semantic_name);
        o->index = e->semantic_index;
        o->reg = e->register_index;
        o->sysval = e->sysval_semantic;
        o->mask = e->mask;
    }
}
static const enum vkd3d_shader_spirv_extension exts12[] = { VKD3D_SHADER_SPIRV_EXTENSION_EXT_DESCRIPTOR_INDEXING, VKD3D_SHADER_SPIRV_EXTENSION_EXT_VIEWPORT_INDEX_LAYER };
static const char wave64_msl[] =
    "static inline ulong y0_sh(ulong v, ushort l) { return as_type<ulong>(simd_shuffle(as_type<uint2>(v), l)); }\n"
    "static inline long y0_sh(long v, ushort l) { return as_type<long>(simd_shuffle(as_type<uint2>(v), l)); }\n"
    "static inline ulong y0_mask() { return ulong(simd_vote::vote_t(simd_active_threads_mask())); }\n"
    "static inline ushort y0_lane(ulong m) { uint k = simd_prefix_exclusive_sum(1u); ushort l = 0; for (; l < 64; l++) if ((m >> l) & 1) { if (!k) break; k--; } return l; }\n"
    "#define Y0_RED(T, N, OP) static inline T N(T v) { ulong m = y0_mask(); ushort f = ushort(ctz(m)); T r = y0_sh(v, f); for (ushort l = f + 1; l < 64; l++) if ((m >> l) & 1) { T x = y0_sh(v, l); r = OP; } return r; }\n"
    "#define Y0_PRE(T, N, OP, I) static inline T N(T v) { ulong m = y0_mask(); ushort me = y0_lane(m); T r = I; for (ushort l = 0; l < 64; l++) if ((m >> l) & 1) { T x = y0_sh(v, l); if (l < me) r = OP; } return r; }\n"
    "#define Y0_W64(T) Y0_RED(T, simd_sum, r + x) Y0_RED(T, simd_product, r * x) Y0_RED(T, simd_min, min(r, x)) Y0_RED(T, simd_max, max(r, x)) "
    "Y0_RED(T, simd_and, r & x) Y0_RED(T, simd_or, r | x) Y0_RED(T, simd_xor, r ^ x) "
    "Y0_PRE(T, simd_prefix_exclusive_sum, r + x, 0) Y0_PRE(T, simd_prefix_exclusive_product, r * x, 1) "
    "static inline T simd_broadcast_first(T v) { return as_type<T>(simd_broadcast_first(as_type<uint2>(v))); } "
    "static inline T simd_broadcast(T v, ushort l) { return as_type<T>(simd_broadcast(as_type<uint2>(v), l)); } "
    "static inline T simd_shuffle(T v, ushort l) { return as_type<T>(simd_shuffle(as_type<uint2>(v), l)); } "
    "static inline T simd_shuffle_xor(T v, ushort l) { return as_type<T>(simd_shuffle_xor(as_type<uint2>(v), l)); } "
    "static inline T quad_broadcast(T v, ushort l) { return as_type<T>(quad_broadcast(as_type<uint2>(v), l)); } "
    "static inline T quad_shuffle(T v, ushort l) { return as_type<T>(quad_shuffle(as_type<uint2>(v), l)); } "
    "static inline T quad_shuffle_xor(T v, ushort l) { return as_type<T>(quad_shuffle_xor(as_type<uint2>(v), l)); }\n"
    "Y0_W64(ulong)\nY0_W64(long)\n";
static char* add_wave64(const char* src) {
    const char* at = strstr(src, "using namespace metal;\n");
    if (!at || !strstr(src, "long") || !(strstr(src, "simd_") || strstr(src, "quad_"))) return strdup(src);
    at += strlen("using namespace metal;\n");
    size_t a = (size_t)(at - src), n = strlen(src);
    char* r = malloc(n + sizeof wave64_msl);
    memcpy(r, src, a);
    memcpy(r + a, wave64_msl, sizeof wave64_msl - 1);
    memcpy(r + a + sizeof wave64_msl - 1, at, n - a + 1);
    return r;
}
static int texel_atomics(const uint32_t* w, size_t n) {
    uint32_t bound = n > 3 ? w[3] : 0, *t = calloc(bound + 1, sizeof *t);
    int r = 0;
    for (size_t i = 5; i < n && w[i] >> 16; i += w[i] >> 16) {
        uint32_t op = w[i] & 0xffff;
        if (op == SpvOpTypeImage && w[i + 1] < bound) t[w[i + 1]] = w[i + 3] + 1;
        else if (op == SpvOpTypePointer && w[i + 1] < bound && w[i + 3] < bound) t[w[i + 1]] = t[w[i + 3]];
        else if ((op == SpvOpTypeArray || op == SpvOpTypeRuntimeArray) && w[i + 1] < bound && w[i + 2] < bound) t[w[i + 1]] = t[w[i + 2]];
        else if ((op == SpvOpVariable || op == SpvOpAccessChain) && w[i + 1] < bound && w[i + 2] < bound) t[w[i + 2]] = t[w[i + 1]];
        else if (op == SpvOpImageTexelPointer && w[i + 3] < bound && t[w[i + 3]]) r |= t[w[i + 3]] == SpvDimBuffer + 1 ? 2 : 1;
    }
    free(t);
    return r;
}
static const struct vkd3d_shader_compile_option opts12[] = { { VKD3D_SHADER_COMPILE_OPTION_FEATURE, VKD3D_SHADER_COMPILE_OPTION_FEATURE_INT64 | VKD3D_SHADER_COMPILE_OPTION_FEATURE_WAVE_OPS } };
static const uint32_t xbind12_vs[][2] = { { Y0_SPVX_VS_OUT, 13 }, { Y0_SPVX_VS_PARAMS, 12 } };
int y0_translate_shader12_ex(const void* code, size_t len, y0_shader12* out, int mode) {
    memset(out, 0, sizeof *out);
    int dxil = has_chunk(code, len, "DXIL");
    struct vkd3d_shader_scan_signature_info sig = { .type = VKD3D_SHADER_STRUCTURE_TYPE_SCAN_SIGNATURE_INFO };
    struct vkd3d_shader_scan_descriptor_info scan = { .type = VKD3D_SHADER_STRUCTURE_TYPE_SCAN_DESCRIPTOR_INFO, .next = &sig };
    struct vkd3d_shader_compile_info ci = {
        .type = VKD3D_SHADER_STRUCTURE_TYPE_COMPILE_INFO,
        .next = &scan,
        .source = { code, len },
        .source_type = dxil ? VKD3D_SHADER_SOURCE_DXBC_DXIL : VKD3D_SHADER_SOURCE_DXBC_TPF,
        .target_type = VKD3D_SHADER_TARGET_SPIRV_BINARY,
        .options = opts12,
        .option_count = 1,
        .log_level = VKD3D_SHADER_LOG_WARNING,
    };
    char* log = NULL;
    if (vkd3d_shader_scan(&ci, &log) < 0) { fprintf(stderr, "[y0 d3d12] scan failed: %s\n", log ? log : ""); vkd3d_shader_free_messages(log); return -1; }
    vkd3d_shader_free_messages(log);
    log = NULL;
    copy_sig(&sig.input, out->in, &out->nin);
    copy_sig(&sig.output, out->out, &out->nout);
    vkd3d_shader_free_scan_signature_info(&sig);
    struct vkd3d_shader_resource_binding* b = calloc(scan.descriptor_count + 1, sizeof *b);
    unsigned nb = 0, nbuf = 0, ntex = 0, nsamp = 0, nset = 0;
    for (unsigned i = 0; i < scan.descriptor_count && out->nb < Y0_MAX_BIND12; i++) {
        const struct vkd3d_shader_descriptor_info* d = &scan.descriptors[i];
        uint32_t cnt = d->count ? d->count : 1, unb = cnt == ~0u;
        y0_bind12* o = &out->b[out->nb++];
        o->type = (uint8_t)d->type;
        o->space = d->register_space;
        o->reg = d->register_index;
        o->count = cnt;
        o->is_buffer = d->resource_type == VKD3D_SHADER_RESOURCE_BUFFER;
        o->rtype = (uint8_t)d->resource_type;
        o->dtype = (uint8_t)d->resource_data_type;
        o->abuf = ~0u;
        if (unb) { o->slot = nbuf++; o->set = ++nset; }
        else {
            o->slot = d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_CBV ? nbuf : d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_SAMPLER ? nsamp : ntex;
            if (d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_CBV) nbuf += cnt;
            else if (d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_SAMPLER) nsamp += cnt;
            else ntex += cnt;
            if (d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_UAV && o->is_buffer) { o->abuf = nbuf; nbuf += cnt; }
        }
        struct vkd3d_shader_resource_binding* rb = &b[nb++];
        rb->type = d->type;
        rb->register_space = d->register_space;
        rb->register_index = d->register_index;
        rb->shader_visibility = VKD3D_SHADER_VISIBILITY_ALL;
        rb->flags = o->is_buffer ? VKD3D_SHADER_BINDING_FLAG_BUFFER : VKD3D_SHADER_BINDING_FLAG_IMAGE;
        if (d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_CBV || d->type == VKD3D_SHADER_DESCRIPTOR_TYPE_SAMPLER) rb->flags = VKD3D_SHADER_BINDING_FLAG_BUFFER | VKD3D_SHADER_BINDING_FLAG_IMAGE;
        rb->binding.set = o->set;
        rb->binding.binding = unb ? 0 : out->nb - 1;
        rb->binding.count = cnt;
    }
    out->nbuf = nbuf;
    vkd3d_shader_free_scan_descriptor_info(&scan);
    if (nbuf > Y0_VB12_FIRST || ntex > 128 || nsamp > 16) fprintf(stderr, "[y0 d3d12] shader uses %u buffers, %u textures, %u samplers; over Metal limits\n", nbuf, ntex, nsamp);
    struct vkd3d_shader_spirv_target_info ti = {
        .type = VKD3D_SHADER_STRUCTURE_TYPE_SPIRV_TARGET_INFO,
        .environment = VKD3D_SHADER_SPIRV_ENVIRONMENT_VULKAN_1_1,
        .extensions = exts12,
        .extension_count = 2,
    };
    struct vkd3d_shader_interface_info ii = {
        .type = VKD3D_SHADER_STRUCTURE_TYPE_INTERFACE_INFO,
        .next = &ti,
        .bindings = b,
        .binding_count = nb,
    };
    ci.next = &ii;
    struct vkd3d_shader_code spv = { 0 };
    int rc = vkd3d_shader_compile(&ci, &spv, &log);
    free(b);
    if (rc < 0) { fprintf(stderr, "[y0 d3d12] compile failed: %s\n", log ? log : ""); vkd3d_shader_free_messages(log); return -2; }
    vkd3d_shader_free_messages(log);
    if (mode == 5) y0_spvx_inputs(spv.code, spv.size / 4, &out->xi);
    if (mode >= 2 && mode <= 4) {
        y0_spvx_info xi;
        size_t on = 0;
        uint32_t* x = mode == 2 ? y0_spvx_vs_capture(spv.code, spv.size / 4, &on, &xi) : mode == 3 ? y0_spvx_gs_compute(spv.code, spv.size / 4, &on, &xi) : y0_spvx_hs_compute(spv.code, spv.size / 4, &on, &xi);
        vkd3d_shader_free_shader_code(&spv);
        if (!x) return -4;
        spv.code = x;
        spv.size = on * 4;
        memcpy(&out->xi, &xi, sizeof xi);
    }
    int msl31 = nset || texel_atomics(spv.code, spv.size / 4) == 1;
    spvc_context ctx;
    spvc_context_create(&ctx);
    spvc_parsed_ir ir;
    spvc_compiler comp;
    spvc_compiler_options opts;
    const char* src = NULL;
    rc = -3;
    if (spvc_context_parse_spirv(ctx, (const SpvId*)spv.code, spv.size / 4, &ir) != SPVC_SUCCESS) goto done;
    if (spvc_context_create_compiler(ctx, SPVC_BACKEND_MSL, ir, SPVC_CAPTURE_MODE_TAKE_OWNERSHIP, &comp) != SPVC_SUCCESS) goto done;
    spvc_compiler_create_compiler_options(comp, &opts);
    spvc_compiler_options_set_uint(opts, SPVC_COMPILER_OPTION_MSL_VERSION, msl31 ? SPVC_MAKE_MSL_VERSION(3, 1, 0) : SPVC_MAKE_MSL_VERSION(2, 3, 0));
    spvc_compiler_options_set_bool(opts, SPVC_COMPILER_OPTION_MSL_ENABLE_DECORATION_BINDING, SPVC_FALSE);
    spvc_compiler_options_set_bool(opts, SPVC_COMPILER_OPTION_MSL_TEXTURE_BUFFER_NATIVE, SPVC_TRUE);
    spvc_compiler_options_set_bool(opts, SPVC_COMPILER_OPTION_MSL_ENABLE_POINT_SIZE_BUILTIN, SPVC_FALSE);
    if (nset) {
        spvc_compiler_options_set_bool(opts, SPVC_COMPILER_OPTION_MSL_ARGUMENT_BUFFERS, SPVC_TRUE);
        spvc_compiler_options_set_uint(opts, SPVC_COMPILER_OPTION_MSL_ARGUMENT_BUFFERS_TIER, 1);
    }
    spvc_compiler_install_compiler_options(comp, opts);
    if (nset) spvc_compiler_msl_add_discrete_descriptor_set(comp, 0);
    SpvExecutionModel model = spvc_compiler_get_execution_model(comp);
    out->stage = model == SpvExecutionModelVertex ? 1 : model == SpvExecutionModelGLCompute ? 2 : 0;
    for (int i = 0; i < 3; i++) out->tg[i] = spvc_compiler_get_execution_mode_argument_by_index(comp, SpvExecutionModeLocalSize, i);
    for (int i = 0; i < out->nb; i++) {
        spvc_msl_resource_binding_2 rb;
        spvc_msl_resource_binding_init_2(&rb);
        rb.stage = model;
        rb.desc_set = out->b[i].set;
        if (out->b[i].set) {
            spvc_compiler_msl_set_argument_buffer_device_address_space(comp, out->b[i].set, SPVC_TRUE);
            rb.binding = SPVC_MSL_ARGUMENT_BUFFER_BINDING;
            rb.msl_buffer = out->b[i].slot;
            spvc_compiler_msl_add_resource_binding_2(comp, &rb);
            spvc_msl_resource_binding_init_2(&rb);
            rb.stage = model;
            rb.desc_set = out->b[i].set;
            rb.binding = 0;
            rb.count = 0;
            spvc_compiler_msl_add_resource_binding_2(comp, &rb);
            continue;
        }
        rb.binding = (unsigned)i;
        rb.count = out->b[i].count;
        rb.msl_buffer = rb.msl_texture = rb.msl_sampler = out->b[i].slot;
        if (out->b[i].abuf != ~0u) rb.msl_buffer = out->b[i].abuf;
        spvc_compiler_msl_add_resource_binding_2(comp, &rb);
    }
    if (mode >= 2 && mode <= 4) {
        const uint32_t (*xb)[2] = mode == 2 ? xbind12_vs : mode == 3 ? xbind_gs : xbind_hs;
        int nx = mode == 2 ? 2 : mode == 3 ? 5 : 6;
        for (int k = 0; k < nx; k++) {
            spvc_msl_resource_binding_2 rb;
            spvc_msl_resource_binding_init_2(&rb);
            rb.stage = model;
            rb.binding = xb[k][0];
            rb.msl_buffer = xb[k][1];
            spvc_compiler_msl_add_resource_binding_2(comp, &rb);
        }
    }
    if (spvc_compiler_compile(comp, &src) != SPVC_SUCCESS) { fprintf(stderr, "[y0 d3d12] spirv-cross: %s\n", spvc_context_get_last_error_string(ctx)); goto done; }
    out->msl = add_wave64(src);
    snprintf(out->entry, sizeof out->entry, "%s", spvc_compiler_get_cleansed_entry_point_name(comp, "main", model));
    rc = 0;
done:
    spvc_context_destroy(ctx);
    if (mode >= 2 && mode <= 4) free((void*)spv.code);
    else vkd3d_shader_free_shader_code(&spv);
    return rc;
}
int y0_translate_shader12(const void* code, size_t len, y0_shader12* out) { return y0_translate_shader12_ex(code, len, out, 0); }
