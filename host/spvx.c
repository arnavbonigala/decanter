#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <spirv_cross/spirv.h>
#include "spvx.h"

typedef struct { uint32_t* w; size_t n, cap; } wb;

static void wput(wb* b, uint32_t v) {
    if (b->n == b->cap) { b->cap = b->cap ? b->cap * 2 : 256; b->w = realloc(b->w, b->cap * 4); }
    b->w[b->n++] = v;
}
static void wcat(wb* b, const uint32_t* w, size_t n) { for (size_t i = 0; i < n; i++) wput(b, w[i]); }
static void ins(wb* b, uint32_t op, int n, ...) {
    va_list ap;
    va_start(ap, n);
    wput(b, ((uint32_t)(n + 1) << 16) | op);
    for (int i = 0; i < n; i++) wput(b, va_arg(ap, uint32_t));
    va_end(ap);
}

enum { S_CAP, S_EXT, S_IMPORT, S_MEM, S_ENTRY, S_MODE, S_DEBUG, S_ANNOT, S_TYPES, S_FUNCS, S_N };

typedef struct {
    wb sec[S_N];
    uint32_t bound;
    uint32_t* ptr_sc;
    uint32_t* ptr_to;
    uint32_t* tkind;
    uint32_t* tcomp;
    uint32_t* telem;
    uint32_t* var_sc;
    uint32_t* var_type;
    int32_t* loc;
    int32_t* builtin;
    uint8_t* is_ptr;
    uint32_t* cval;
    uint8_t* patch;
    uint32_t main_id, model;
    uint32_t t_void, t_bool, t_uint, t_int, t_float, t_uv3, t_uv4, t_fnvoid;
} mod;

static uint32_t nid(mod* m) { return m->bound++; }

static int section_of(uint32_t op) {
    switch (op) {
    case SpvOpCapability: return S_CAP;
    case SpvOpExtension: return S_EXT;
    case SpvOpExtInstImport: return S_IMPORT;
    case SpvOpMemoryModel: return S_MEM;
    case SpvOpEntryPoint: return S_ENTRY;
    case SpvOpExecutionMode: case SpvOpExecutionModeId: return S_MODE;
    case SpvOpString: case SpvOpSourceExtension: case SpvOpSource: case SpvOpSourceContinued: case SpvOpName: case SpvOpMemberName: case SpvOpModuleProcessed: return S_DEBUG;
    case SpvOpDecorate: case SpvOpMemberDecorate: case SpvOpDecorationGroup: case SpvOpGroupDecorate: case SpvOpGroupMemberDecorate: case SpvOpDecorateId: return S_ANNOT;
    default: return -1;
    }
}

static int parse(mod* m, const uint32_t* w, size_t n) {
    if (n < 5 || w[0] != SpvMagicNumber) return -1;
    memset(m, 0, sizeof *m);
    m->bound = w[3];
    size_t cap = m->bound + 4096;
    m->ptr_sc = calloc(cap, 4); m->ptr_to = calloc(cap, 4); m->tkind = calloc(cap, 4); m->tcomp = calloc(cap, 4); m->telem = calloc(cap, 4);
    m->var_sc = calloc(cap, 4); m->var_type = calloc(cap, 4); m->loc = malloc(cap * 4); m->builtin = malloc(cap * 4); m->is_ptr = calloc(cap, 1); m->cval = calloc(cap, 4); m->patch = calloc(cap, 1);
    for (size_t i = 0; i < cap; i++) { m->loc[i] = -1; m->builtin[i] = -1; }
    int in_funcs = 0;
    for (size_t i = 5; i < n;) {
        uint32_t op = w[i] & 0xffff, len = w[i] >> 16;
        if (!len || i + len > n) return -1;
        const uint32_t* a = w + i;
        int s = section_of(op);
        if (op == SpvOpFunction) in_funcs = 1;
        if (in_funcs) s = S_FUNCS;
        else if (s < 0) s = S_TYPES;
        if (op == SpvOpLine || op == SpvOpNoLine) { i += len; continue; }
        wcat(&m->sec[s], a, len);
        switch (op) {
        case SpvOpEntryPoint: m->model = a[1]; m->main_id = a[2]; break;
        case SpvOpTypeVoid: m->t_void = a[1]; break;
        case SpvOpTypeBool: m->t_bool = a[1]; m->tkind[a[1]] = 4; m->tcomp[a[1]] = 1; break;
        case SpvOpTypeFloat: if (a[2] == 32) { m->t_float = a[1]; m->tkind[a[1]] = 1; m->tcomp[a[1]] = 1; m->telem[a[1]] = a[1]; } break;
        case SpvOpTypeInt:
            if (a[2] == 32) {
                if (a[3]) m->t_int = a[1]; else m->t_uint = a[1];
                m->tkind[a[1]] = a[3] ? 2 : 3; m->tcomp[a[1]] = 1; m->telem[a[1]] = a[1];
            }
            break;
        case SpvOpTypeVector:
            m->tkind[a[1]] = m->tkind[a[2]]; m->tcomp[a[1]] = a[3]; m->telem[a[1]] = a[2];
            if (a[2] == m->t_uint && a[3] == 3) m->t_uv3 = a[1];
            if (a[2] == m->t_uint && a[3] == 4) m->t_uv4 = a[1];
            break;
        case SpvOpTypeArray: m->tkind[a[1]] = 5; m->telem[a[1]] = a[2]; m->tcomp[a[1]] = m->cval[a[3]]; break;
        case SpvOpConstant: if (len == 4) m->cval[a[2]] = a[3]; break;
        case SpvOpTypePointer: m->ptr_sc[a[1]] = a[2]; m->ptr_to[a[1]] = a[3]; m->is_ptr[a[1]] = 1; break;
        case SpvOpVariable: if (!in_funcs) { m->var_sc[a[2]] = a[3]; m->var_type[a[2]] = m->ptr_to[a[1]]; } break;
        case SpvOpDecorate:
            if (a[2] == SpvDecorationLocation) m->loc[a[1]] = (int32_t)a[3];
            if (a[2] == SpvDecorationBuiltIn) m->builtin[a[1]] = (int32_t)a[3];
            if (a[2] == SpvDecorationPatch) m->patch[a[1]] = 1;
            break;
        }
        i += len;
    }
    return m->main_id ? 0 : -1;
}

static uint32_t type_vec(mod* m, uint32_t elem, uint32_t n) {
    if (n == 1) return elem;
    const wb* t = &m->sec[S_TYPES];
    for (size_t i = 0; i < t->n;) {
        uint32_t op = t->w[i] & 0xffff, len = t->w[i] >> 16;
        if (op == SpvOpTypeVector && t->w[i + 2] == elem && t->w[i + 3] == n) return t->w[i + 1];
        i += len;
    }
    uint32_t id = nid(m);
    ins(&m->sec[S_TYPES], SpvOpTypeVector, 3, id, elem, n);
    m->tkind[id] = m->tkind[elem]; m->tcomp[id] = n; m->telem[id] = elem;
    return id;
}
static uint32_t type_ptr(mod* m, uint32_t sc, uint32_t to) {
    const wb* t = &m->sec[S_TYPES];
    for (size_t i = 0; i < t->n;) {
        uint32_t op = t->w[i] & 0xffff, len = t->w[i] >> 16;
        if (op == SpvOpTypePointer && t->w[i + 2] == sc && t->w[i + 3] == to) return t->w[i + 1];
        i += len;
    }
    uint32_t id = nid(m);
    ins(&m->sec[S_TYPES], SpvOpTypePointer, 3, id, sc, to);
    m->ptr_sc[id] = sc; m->ptr_to[id] = to; m->is_ptr[id] = 1;
    return id;
}
static uint32_t cu(mod* m, uint32_t v) {
    const wb* t = &m->sec[S_TYPES];
    for (size_t i = 0; i < t->n;) {
        uint32_t op = t->w[i] & 0xffff, len = t->w[i] >> 16;
        if (op == SpvOpConstant && t->w[i + 1] == m->t_uint && t->w[i + 3] == v) return t->w[i + 2];
        i += len;
    }
    uint32_t id = nid(m);
    ins(&m->sec[S_TYPES], SpvOpConstant, 3, m->t_uint, id, v);
    return id;
}

static void base_types(mod* m) {
    wb* t = &m->sec[S_TYPES];
    if (!m->t_void) { m->t_void = nid(m); ins(t, SpvOpTypeVoid, 1, m->t_void); }
    if (!m->t_bool) { m->t_bool = nid(m); ins(t, SpvOpTypeBool, 1, m->t_bool); m->tkind[m->t_bool] = 4; m->tcomp[m->t_bool] = 1; }
    if (!m->t_uint) { m->t_uint = nid(m); ins(t, SpvOpTypeInt, 3, m->t_uint, 32, 0); m->tkind[m->t_uint] = 3; m->tcomp[m->t_uint] = 1; m->telem[m->t_uint] = m->t_uint; }
    if (!m->t_int) { m->t_int = nid(m); ins(t, SpvOpTypeInt, 3, m->t_int, 32, 1); m->tkind[m->t_int] = 2; m->tcomp[m->t_int] = 1; m->telem[m->t_int] = m->t_int; }
    if (!m->t_float) { m->t_float = nid(m); ins(t, SpvOpTypeFloat, 2, m->t_float, 32); m->tkind[m->t_float] = 1; m->tcomp[m->t_float] = 1; m->telem[m->t_float] = m->t_float; }
    m->t_uv3 = type_vec(m, m->t_uint, 3);
    m->t_uv4 = type_vec(m, m->t_uint, 4);
    m->t_fnvoid = 0;
    for (size_t i = 0; i < t->n;) {
        uint32_t op = t->w[i] & 0xffff, len = t->w[i] >> 16;
        if (op == SpvOpTypeFunction && len == 3 && t->w[i + 2] == m->t_void) m->t_fnvoid = t->w[i + 1];
        i += len;
    }
    if (!m->t_fnvoid) { m->t_fnvoid = nid(m); ins(t, SpvOpTypeFunction, 2, m->t_fnvoid, m->t_void); }
}

typedef struct { uint32_t arr_u4, st_u4, p_st_u4, p_u4, arr_u, st_u, p_st_u, p_u, p_st_u4_ro, p_st_u_ro; } ssbo_t;

static void ssbo_types(mod* m, ssbo_t* s) {
    wb* t = &m->sec[S_TYPES];
    wb* an = &m->sec[S_ANNOT];
    s->arr_u4 = nid(m); ins(t, SpvOpTypeRuntimeArray, 2, s->arr_u4, m->t_uv4);
    s->st_u4 = nid(m); ins(t, SpvOpTypeStruct, 2, s->st_u4, s->arr_u4);
    s->arr_u = nid(m); ins(t, SpvOpTypeRuntimeArray, 2, s->arr_u, m->t_uint);
    s->st_u = nid(m); ins(t, SpvOpTypeStruct, 2, s->st_u, s->arr_u);
    ins(an, SpvOpDecorate, 3, s->arr_u4, SpvDecorationArrayStride, 16);
    ins(an, SpvOpDecorate, 3, s->arr_u, SpvDecorationArrayStride, 4);
    ins(an, SpvOpDecorate, 2, s->st_u4, SpvDecorationBufferBlock);
    ins(an, SpvOpDecorate, 2, s->st_u, SpvDecorationBufferBlock);
    ins(an, SpvOpMemberDecorate, 4, s->st_u4, 0, SpvDecorationOffset, 0);
    ins(an, SpvOpMemberDecorate, 4, s->st_u, 0, SpvDecorationOffset, 0);
    uint32_t ro4 = nid(m), ro1 = nid(m);
    ins(t, SpvOpTypeStruct, 2, ro4, s->arr_u4);
    ins(t, SpvOpTypeStruct, 2, ro1, s->arr_u);
    ins(an, SpvOpDecorate, 2, ro4, SpvDecorationBufferBlock);
    ins(an, SpvOpDecorate, 2, ro1, SpvDecorationBufferBlock);
    ins(an, SpvOpMemberDecorate, 4, ro4, 0, SpvDecorationOffset, 0);
    ins(an, SpvOpMemberDecorate, 4, ro1, 0, SpvDecorationOffset, 0);
    ins(an, SpvOpMemberDecorate, 3, ro4, 0, SpvDecorationNonWritable);
    ins(an, SpvOpMemberDecorate, 3, ro1, 0, SpvDecorationNonWritable);
    s->p_st_u4_ro = type_ptr(m, SpvStorageClassUniform, ro4);
    s->p_st_u_ro = type_ptr(m, SpvStorageClassUniform, ro1);
    s->p_st_u4 = type_ptr(m, SpvStorageClassUniform, s->st_u4);
    s->p_u4 = type_ptr(m, SpvStorageClassUniform, m->t_uv4);
    s->p_st_u = type_ptr(m, SpvStorageClassUniform, s->st_u);
    s->p_u = type_ptr(m, SpvStorageClassUniform, m->t_uint);
}

static uint32_t ssbo_var(mod* m, uint32_t ptype, uint32_t binding) {
    uint32_t v = nid(m);
    ins(&m->sec[S_TYPES], SpvOpVariable, 3, ptype, v, SpvStorageClassUniform);

    ins(&m->sec[S_ANNOT], SpvOpDecorate, 3, v, SpvDecorationDescriptorSet, 0);
    ins(&m->sec[S_ANNOT], SpvOpDecorate, 3, v, SpvDecorationBinding, binding);
    return v;
}
static uint32_t priv_var(mod* m, uint32_t type) {
    uint32_t v = nid(m);
    ins(&m->sec[S_TYPES], SpvOpVariable, 3, type_ptr(m, SpvStorageClassPrivate, type), v, SpvStorageClassPrivate);
    return v;
}

static uint32_t load_u(mod* m, wb* f, const ssbo_t* s, uint32_t var, uint32_t idx) {
    uint32_t p = nid(m), r = nid(m);
    ins(f, SpvOpAccessChain, 5, s->p_u, p, var, cu(m, 0), idx);
    ins(f, SpvOpLoad, 3, m->t_uint, r, p);
    return r;
}
static void store_u(mod* m, wb* f, const ssbo_t* s, uint32_t var, uint32_t idx, uint32_t val) {
    uint32_t p = nid(m);
    ins(f, SpvOpAccessChain, 5, s->p_u, p, var, cu(m, 0), idx);
    ins(f, SpvOpStore, 2, p, val);
}
static uint32_t bin(mod* m, wb* f, uint32_t op, uint32_t type, uint32_t a, uint32_t b) {
    uint32_t r = nid(m);
    ins(f, op, 4, type, r, a, b);
    return r;
}
static uint32_t ld(mod* m, wb* f, uint32_t type, uint32_t ptr) { uint32_t r = nid(m); ins(f, SpvOpLoad, 3, type, r, ptr); return r; }

static uint32_t scalar_type(mod* m, uint32_t kind) { return kind == 1 ? m->t_float : kind == 2 ? m->t_int : m->t_uint; }

static uint32_t from_u4(mod* m, wb* f, uint32_t type, uint32_t u4) {
    uint32_t n = m->tcomp[type] ? m->tcomp[type] : 1, kind = m->tkind[type];
    uint32_t src = u4;
    if (n < 4) {
        uint32_t ut = type_vec(m, m->t_uint, n);
        src = nid(m);
        if (n == 1) ins(f, SpvOpCompositeExtract, 4, m->t_uint, src, u4, 0);
        else if (n == 2) ins(f, SpvOpVectorShuffle, 6, ut, src, u4, u4, 0, 1);
        else ins(f, SpvOpVectorShuffle, 7, ut, src, u4, u4, 0, 1, 2);
    }
    if (kind == 3) return src;
    if (kind == 4) {
        uint32_t r = nid(m);
        ins(f, SpvOpINotEqual, 4, type, r, src, n == 1 ? cu(m, 0) : 0);
        return r;
    }
    uint32_t r = nid(m);
    ins(f, SpvOpBitcast, 3, type, r, src);
    return r;
}
static uint32_t to_u4(mod* m, wb* f, uint32_t type, uint32_t val) {
    uint32_t n = m->tcomp[type] ? m->tcomp[type] : 1, kind = m->tkind[type];
    uint32_t ut = type_vec(m, m->t_uint, n), u = val;
    if (kind == 1 || kind == 2) { u = nid(m); ins(f, SpvOpBitcast, 3, ut, u, val); }
    else if (kind == 4) { u = nid(m); ins(f, SpvOpSelect, 5, ut, u, val, cu(m, 1), cu(m, 0)); }
    if (n == 4) return u;
    uint32_t r = nid(m), z = cu(m, 0);
    if (n == 1) ins(f, SpvOpCompositeConstruct, 6, m->t_uv4, r, u, z, z, z);
    else {
        uint32_t c[4];
        for (uint32_t i = 0; i < 4; i++) {
            if (i < n) { c[i] = nid(m); ins(f, SpvOpCompositeExtract, 4, m->t_uint, c[i], u, i); }
            else c[i] = z;
        }
        ins(f, SpvOpCompositeConstruct, 6, m->t_uv4, r, c[0], c[1], c[2], c[3]);
    }
    return r;
}

static int slot_for(mod* m, uint32_t var) {
    int b = m->builtin[var];
    if (b == SpvBuiltInPosition) return 0;
    if (b == SpvBuiltInLayer) return 33;
    if (b == SpvBuiltInViewportIndex) return 34;
    if (b >= 0) return -1;
    return m->loc[var] >= 0 && m->loc[var] < 32 ? m->loc[var] + 1 : -1;
}

static int is_stage_var_decoration(uint32_t d) {
    return d == SpvDecorationLocation || d == SpvDecorationBuiltIn || d == SpvDecorationFlat || d == SpvDecorationNoPerspective ||
           d == SpvDecorationCentroid || d == SpvDecorationSample || d == SpvDecorationComponent || d == SpvDecorationPatch ||
           d == SpvDecorationInvariant || d == SpvDecorationStream || d == SpvDecorationIndex;
}

static void privatize_to(mod* m, int inputs, uint32_t out_sc) {
    wb t = { 0 };
    const wb* o = &m->sec[S_TYPES];
    for (size_t i = 0; i < o->n;) {
        uint32_t op = o->w[i] & 0xffff, len = o->w[i] >> 16;
        size_t at = t.n;
        wcat(&t, o->w + i, len);
        if (op == SpvOpTypePointer && ((inputs && o->w[i + 2] == SpvStorageClassInput) || o->w[i + 2] == SpvStorageClassOutput)) {
            uint32_t sc = o->w[i + 2] == SpvStorageClassOutput ? out_sc : SpvStorageClassPrivate;
            t.w[at + 2] = sc;
            m->ptr_sc[o->w[i + 1]] = sc;
        }
        if (op == SpvOpVariable && ((inputs && o->w[i + 3] == SpvStorageClassInput) || o->w[i + 3] == SpvStorageClassOutput))
            t.w[at + 3] = o->w[i + 3] == SpvStorageClassOutput ? out_sc : SpvStorageClassPrivate;
        i += len;
    }
    free(m->sec[S_TYPES].w);
    m->sec[S_TYPES] = t;
    wb a = { 0 };
    o = &m->sec[S_ANNOT];
    for (size_t i = 0; i < o->n;) {
        uint32_t op = o->w[i] & 0xffff, len = o->w[i] >> 16;
        uint32_t sc = op == SpvOpDecorate ? m->var_sc[o->w[i + 1]] : 0;
        int drop = op == SpvOpDecorate && ((inputs && sc == SpvStorageClassInput) || sc == SpvStorageClassOutput) && is_stage_var_decoration(o->w[i + 2]);
        if (!drop) wcat(&a, o->w + i, len);
        i += len;
    }
    free(m->sec[S_ANNOT].w);
    m->sec[S_ANNOT] = a;
}

static void privatize(mod* m, int inputs) { privatize_to(m, inputs, SpvStorageClassPrivate); }

static uint32_t* finish(mod* m, size_t* outn) {
    wb o = { 0 };
    wput(&o, SpvMagicNumber); wput(&o, 0x00010000); wput(&o, 0); wput(&o, m->bound); wput(&o, 0);
    for (int s = 0; s < S_N; s++) wcat(&o, m->sec[s].w, m->sec[s].n);
    for (int s = 0; s < S_N; s++) free(m->sec[s].w);
    free(m->ptr_sc); free(m->ptr_to); free(m->tkind); free(m->tcomp); free(m->telem); free(m->var_sc); free(m->var_type);
    free(m->loc); free(m->builtin); free(m->is_ptr); free(m->cval); free(m->patch);
    *outn = o.n;
    return o.w;
}

static void info_add(y0_spvx_info* info, int slot, uint32_t kind, uint32_t comps, int builtin, int loc) {
    if (info->nslots >= 40) return;
    y0_spvx_slot* s = &info->slots[info->nslots++];
    s->slot = slot; s->kind = kind; s->comps = comps; s->builtin = builtin; s->loc = loc;
    if (slot + 1 > info->stride) info->stride = slot + 1;
}

uint32_t* y0_spvx_vs_capture(const uint32_t* w, size_t n, size_t* outn, y0_spvx_info* info) {
    mod mm, *m = &mm;
    memset(info, 0, sizeof *info);
    if (parse(m, w, n) || m->model != SpvExecutionModelVertex) return NULL;
    base_types(m);
    ssbo_t s;
    ssbo_types(m, &s);
    uint32_t outbuf = ssbo_var(m, s.p_st_u4, Y0_SPVX_VS_OUT);
    uint32_t params = ssbo_var(m, s.p_st_u_ro, Y0_SPVX_VS_PARAMS);
    uint32_t vidx = 0, binst = 0;
    for (uint32_t id = 1; id < m->bound; id++) if (m->var_sc[id] == SpvStorageClassInput && m->builtin[id] == SpvBuiltInVertexIndex) vidx = id;
    for (uint32_t id = 1; id < m->bound; id++) if (m->var_sc[id] == SpvStorageClassInput && m->builtin[id] == SpvBuiltInBaseInstance) binst = id;
    int added_vidx = 0;
    if (!vidx) {
        vidx = nid(m);
        ins(&m->sec[S_TYPES], SpvOpVariable, 3, type_ptr(m, SpvStorageClassInput, m->t_uint), vidx, SpvStorageClassInput);
        ins(&m->sec[S_ANNOT], SpvOpDecorate, 3, vidx, SpvDecorationBuiltIn, SpvBuiltInVertexIndex);
        m->var_sc[vidx] = SpvStorageClassInput; m->var_type[vidx] = m->t_uint;
        added_vidx = 1;
    }
    uint32_t outs[64], nouts = 0;
    for (uint32_t id = 1; id < m->bound && nouts < 64; id++) {
        if (m->var_sc[id] != SpvStorageClassOutput) continue;
        int sl = slot_for(m, id);
        uint32_t t = m->var_type[id];
        if (sl < 0 || m->tkind[t] == 5 || !m->tkind[t]) continue;
        outs[nouts++] = id;
        info_add(info, sl, m->tkind[t], m->tcomp[t], m->builtin[id], m->loc[id]);
    }
    {
        const wb* old = &m->sec[S_ENTRY];
        uint32_t len = old->w[0] >> 16, k = 3;
        while (k < len && (old->w[k] >> 24) != 0) k++;
        k++;
        wb e = { 0 };
        wput(&e, 0);
        wcat(&e, old->w + 1, k - 1);
        for (uint32_t j = k; j < len; j++) if (m->var_sc[old->w[j]] != SpvStorageClassOutput) wput(&e, old->w[j]);
        if (added_vidx) wput(&e, vidx);
        e.w[0] = ((uint32_t)e.n << 16) | SpvOpEntryPoint;
        wcat(&e, old->w + len, old->n - len);
        free(m->sec[S_ENTRY].w);
        m->sec[S_ENTRY] = e;
    }
    privatize(m, 0);
    wb f = { 0 };
    const wb* src = &m->sec[S_FUNCS];
    uint32_t cur_fn = 0;
    for (size_t i = 0; i < src->n;) {
        uint32_t op = src->w[i] & 0xffff, len = src->w[i] >> 16;
        if (op == SpvOpFunction) cur_fn = src->w[i + 2];
        if (op == SpvOpLoad && binst && src->w[i + 3] == binst) {
            uint32_t t = src->w[i + 1], r = src->w[i + 2], p = nid(m);
            ins(&f, SpvOpAccessChain, 5, s.p_u, p, params, cu(m, 0), cu(m, 2));
            if (t == m->t_uint) ins(&f, SpvOpLoad, 3, t, r, p);
            else ins(&f, SpvOpBitcast, 3, t, r, ld(m, &f, m->t_uint, p));
            i += len;
            continue;
        }
        if (op == SpvOpReturn && cur_fn == m->main_id) {
            uint32_t vt = m->var_type[vidx];
            uint32_t vi = ld(m, &f, vt, vidx);
            if (vt != m->t_uint) { uint32_t c = nid(m); ins(&f, SpvOpBitcast, 3, m->t_uint, c, vi); vi = c; }
            uint32_t base = load_u(m, &f, &s, params, cu(m, 0));
            uint32_t stride = load_u(m, &f, &s, params, cu(m, 1));
            uint32_t rel = bin(m, &f, SpvOpISub, m->t_uint, vi, base);
            uint32_t at = bin(m, &f, SpvOpIMul, m->t_uint, rel, stride);
            for (uint32_t k = 0; k < nouts; k++) {
                uint32_t v = ld(m, &f, m->var_type[outs[k]], outs[k]);
                uint32_t u = to_u4(m, &f, m->var_type[outs[k]], v);
                uint32_t a = bin(m, &f, SpvOpIAdd, m->t_uint, at, cu(m, (uint32_t)slot_for(m, outs[k])));
                uint32_t p = nid(m);
                ins(&f, SpvOpAccessChain, 5, s.p_u4, p, outbuf, cu(m, 0), a);
                ins(&f, SpvOpStore, 2, p, u);
            }
        }
        wcat(&f, src->w + i, len);
        i += len;
    }
    free(m->sec[S_FUNCS].w);
    m->sec[S_FUNCS] = f;
    return finish(m, outn);
}

uint32_t* y0_spvx_gs_compute(const uint32_t* w, size_t n, size_t* outn, y0_spvx_info* info) {
    mod mm, *m = &mm;
    memset(info, 0, sizeof *info);
    if (parse(m, w, n) || m->model != SpvExecutionModelGeometry) return NULL;
    info->ninst = 1;
    const wb* md = &m->sec[S_MODE];
    for (size_t i = 0; i < md->n;) {
        uint32_t op = md->w[i] & 0xffff, len = md->w[i] >> 16;
        if (op == SpvOpExecutionMode && md->w[i + 1] == m->main_id) {
            uint32_t mode = md->w[i + 2];
            if (mode == SpvExecutionModeInputPoints) info->nin = 1;
            if (mode == SpvExecutionModeInputLines) info->nin = 2;
            if (mode == SpvExecutionModeInputLinesAdjacency) info->nin = 4;
            if (mode == SpvExecutionModeTriangles) info->nin = 3;
            if (mode == SpvExecutionModeInputTrianglesAdjacency) info->nin = 6;
            if (mode == SpvExecutionModeOutputPoints) info->out_topo = 1;
            if (mode == SpvExecutionModeOutputLineStrip) info->out_topo = 2;
            if (mode == SpvExecutionModeOutputTriangleStrip) info->out_topo = 3;
            if (mode == SpvExecutionModeOutputVertices) info->maxout = md->w[i + 3];
            if (mode == SpvExecutionModeInvocations) info->ninst = md->w[i + 3];
        }
        i += len;
    }
    if (!info->nin || !info->out_topo || !info->maxout) return NULL;
    uint32_t ins_vars[64], nin_vars = 0, outs[64], nouts = 0, primid = 0, invid = 0;
    for (uint32_t id = 1; id < m->bound; id++) {
        if (m->var_sc[id] == SpvStorageClassInput) {
            if (m->builtin[id] == SpvBuiltInPrimitiveId) primid = id;
            else if (m->builtin[id] == SpvBuiltInInvocationId) invid = id;
            else if (nin_vars < 64 && m->tkind[m->var_type[id]] == 5 && slot_for(m, id) >= 0) ins_vars[nin_vars++] = id;
        } else if (m->var_sc[id] == SpvStorageClassOutput && nouts < 64) {
            int sl = slot_for(m, id);
            uint32_t t = m->var_type[id];
            if (sl < 0 || m->tkind[t] == 5 || !m->tkind[t]) continue;
            outs[nouts++] = id;
            info_add(info, sl, m->tkind[t], m->tcomp[t], m->builtin[id], m->loc[id]);
        }
    }
    privatize(m, 1);
    {
        wb c = { 0 };
        const wb* o = &m->sec[S_CAP];
        int shader = 0;
        for (size_t i = 0; i < o->n;) {
            uint32_t len = o->w[i] >> 16, cap = o->w[i + 1];
            if (cap == SpvCapabilityShader) shader = 1;
            if (cap != SpvCapabilityGeometry && cap != SpvCapabilityGeometryStreams && cap != SpvCapabilityGeometryPointSize) wcat(&c, o->w + i, len);
            i += len;
        }
        if (!shader) ins(&c, SpvOpCapability, 1, SpvCapabilityShader);
        free(m->sec[S_CAP].w);
        m->sec[S_CAP] = c;
    }
    base_types(m);
    ssbo_t s;
    ssbo_types(m, &s);
    uint32_t inbuf = ssbo_var(m, s.p_st_u4_ro, Y0_SPVX_GS_IN);
    uint32_t outbuf = ssbo_var(m, s.p_st_u4, Y0_SPVX_GS_OUT);
    uint32_t idxbuf = ssbo_var(m, s.p_st_u, Y0_SPVX_GS_IDX);
    uint32_t verts = ssbo_var(m, s.p_st_u_ro, Y0_SPVX_GS_VERTS);
    uint32_t params = ssbo_var(m, s.p_st_u_ro, Y0_SPVX_GS_PARAMS);
    uint32_t gid = nid(m);
    ins(&m->sec[S_TYPES], SpvOpVariable, 3, type_ptr(m, SpvStorageClassInput, m->t_uv3), gid, SpvStorageClassInput);
    ins(&m->sec[S_ANNOT], SpvOpDecorate, 3, gid, SpvDecorationBuiltIn, SpvBuiltInGlobalInvocationId);
    uint32_t v_prim = priv_var(m, m->t_uint), v_inst = priv_var(m, m->t_uint), v_emit = priv_var(m, m->t_uint), v_strip = priv_var(m, m->t_uint), v_tri = priv_var(m, m->t_uint);
    free(m->sec[S_ENTRY].w);
    memset(&m->sec[S_ENTRY], 0, sizeof m->sec[S_ENTRY]);
    ins(&m->sec[S_ENTRY], SpvOpEntryPoint, 5, SpvExecutionModelGLCompute, m->main_id, 0x6e69616d, 0, gid);
    free(m->sec[S_MODE].w);
    memset(&m->sec[S_MODE], 0, sizeof m->sec[S_MODE]);
    ins(&m->sec[S_MODE], SpvOpExecutionMode, 5, m->main_id, SpvExecutionModeLocalSize, 64, 1, 1);
    uint32_t maxout = info->maxout;
    uint32_t per_prim = info->out_topo == 3 ? (maxout > 2 ? maxout - 2 : 0) * 3 : info->out_topo == 2 ? (maxout > 1 ? maxout - 1 : 0) * 2 : maxout;
    info->idx_per_prim = per_prim;
    uint32_t f_emit = nid(m), f_end = nid(m);
    wb f = { 0 };
    const wb* src = &m->sec[S_FUNCS];
    uint32_t cur_fn = 0;
    int pending_prologue = 0, prologue_done = 0;
    for (size_t i = 0; i < src->n;) {
        uint32_t op = src->w[i] & 0xffff, len = src->w[i] >> 16;
        if (op == SpvOpFunction) cur_fn = src->w[i + 2];
        if (op == SpvOpEmitVertex || op == SpvOpEmitStreamVertex) { ins(&f, SpvOpFunctionCall, 3, m->t_void, nid(m), f_emit); i += len; continue; }
        if (op == SpvOpEndPrimitive || op == SpvOpEndStreamPrimitive) { ins(&f, SpvOpFunctionCall, 3, m->t_void, nid(m), f_end); i += len; continue; }
        if (pending_prologue && op != SpvOpVariable) {
            pending_prologue = 0;
            uint32_t g = ld(m, &f, m->t_uv3, gid);
            uint32_t px = nid(m), py = nid(m);
            ins(&f, SpvOpCompositeExtract, 4, m->t_uint, px, g, 0);
            ins(&f, SpvOpCompositeExtract, 4, m->t_uint, py, g, 1);
            uint32_t np = load_u(m, &f, &s, params, cu(m, 0));
            uint32_t cond = bin(m, &f, SpvOpUGreaterThanEqual, m->t_bool, px, np);
            uint32_t lret = nid(m), lcont = nid(m);
            ins(&f, SpvOpSelectionMerge, 2, lcont, 0);
            ins(&f, SpvOpBranchConditional, 3, cond, lret, lcont);
            ins(&f, SpvOpLabel, 1, lret);
            ins(&f, SpvOpReturn, 0);
            ins(&f, SpvOpLabel, 1, lcont);
            ins(&f, SpvOpStore, 2, v_prim, px);
            ins(&f, SpvOpStore, 2, v_inst, py);
            ins(&f, SpvOpStore, 2, v_emit, cu(m, 0));
            ins(&f, SpvOpStore, 2, v_strip, cu(m, 0));
            ins(&f, SpvOpStore, 2, v_tri, cu(m, 0));
            uint32_t istride = load_u(m, &f, &s, params, cu(m, 1));
            uint32_t vbase = bin(m, &f, SpvOpIMul, m->t_uint, px, cu(m, (uint32_t)info->nin));
            for (uint32_t k = 0; k < nin_vars; k++) {
                uint32_t var = ins_vars[k], at = m->var_type[var], et = m->telem[at];
                uint32_t pe = type_ptr(m, SpvStorageClassPrivate, et);
                for (int j = 0; j < info->nin; j++) {
                    uint32_t vi = load_u(m, &f, &s, verts, bin(m, &f, SpvOpIAdd, m->t_uint, vbase, cu(m, (uint32_t)j)));
                    uint32_t a = bin(m, &f, SpvOpIAdd, m->t_uint, bin(m, &f, SpvOpIMul, m->t_uint, vi, istride), cu(m, (uint32_t)slot_for(m, var)));
                    uint32_t p = nid(m);
                    ins(&f, SpvOpAccessChain, 5, s.p_u4, p, inbuf, cu(m, 0), a);
                    uint32_t u = ld(m, &f, m->t_uv4, p);
                    uint32_t val = from_u4(m, &f, et, u);
                    uint32_t dst = nid(m);
                    ins(&f, SpvOpAccessChain, 4, pe, dst, var, cu(m, (uint32_t)j));
                    ins(&f, SpvOpStore, 2, dst, val);
                }
            }
            if (primid) {
                uint32_t t = m->var_type[primid], v = px;
                if (t != m->t_uint) { v = nid(m); ins(&f, SpvOpBitcast, 3, t, v, px); }
                ins(&f, SpvOpStore, 2, primid, v);
            }
            if (invid) {
                uint32_t t = m->var_type[invid], v = py;
                if (t != m->t_uint) { v = nid(m); ins(&f, SpvOpBitcast, 3, t, v, py); }
                ins(&f, SpvOpStore, 2, invid, v);
            }
        }
        wcat(&f, src->w + i, len);
        if (op == SpvOpLabel && cur_fn == m->main_id && !prologue_done) { pending_prologue = 1; prologue_done = 1; }
        i += len;
    }
    {
        ins(&f, SpvOpFunction, 4, m->t_void, f_emit, 0, m->t_fnvoid);
        uint32_t l0 = nid(m), lbody = nid(m), lend = nid(m);
        ins(&f, SpvOpLabel, 1, l0);
        uint32_t e = ld(m, &f, m->t_uint, v_emit);
        uint32_t ok = bin(m, &f, SpvOpULessThan, m->t_bool, e, cu(m, maxout));
        ins(&f, SpvOpSelectionMerge, 2, lend, 0);
        ins(&f, SpvOpBranchConditional, 3, ok, lbody, lend);
        ins(&f, SpvOpLabel, 1, lbody);
        uint32_t p = ld(m, &f, m->t_uint, v_prim), in = ld(m, &f, m->t_uint, v_inst);
        uint32_t ninst = load_u(m, &f, &s, params, cu(m, 3));
        uint32_t pidx = bin(m, &f, SpvOpIAdd, m->t_uint, bin(m, &f, SpvOpIMul, m->t_uint, p, ninst), in);
        uint32_t sl0 = bin(m, &f, SpvOpIAdd, m->t_uint, bin(m, &f, SpvOpIMul, m->t_uint, pidx, cu(m, maxout)), e);
        uint32_t ostride = load_u(m, &f, &s, params, cu(m, 2));
        uint32_t at = bin(m, &f, SpvOpIMul, m->t_uint, sl0, ostride);
        for (uint32_t k = 0; k < nouts; k++) {
            uint32_t v = ld(m, &f, m->var_type[outs[k]], outs[k]);
            uint32_t u = to_u4(m, &f, m->var_type[outs[k]], v);
            uint32_t a = bin(m, &f, SpvOpIAdd, m->t_uint, at, cu(m, (uint32_t)slot_for(m, outs[k])));
            uint32_t pp = nid(m);
            ins(&f, SpvOpAccessChain, 5, s.p_u4, pp, outbuf, cu(m, 0), a);
            ins(&f, SpvOpStore, 2, pp, u);
        }
        uint32_t sl = ld(m, &f, m->t_uint, v_strip);
        if (info->out_topo == 1) {
            store_u(m, &f, &s, idxbuf, bin(m, &f, SpvOpIAdd, m->t_uint, bin(m, &f, SpvOpIMul, m->t_uint, pidx, cu(m, maxout)), e), sl0);
        } else {
            uint32_t need = info->out_topo == 3 ? 2 : 1, per = info->out_topo == 3 ? 3 : 2, maxp = per_prim / per;
            uint32_t cond = bin(m, &f, SpvOpUGreaterThanEqual, m->t_bool, sl, cu(m, need));
            uint32_t lp = nid(m), lafter = nid(m);
            ins(&f, SpvOpSelectionMerge, 2, lafter, 0);
            ins(&f, SpvOpBranchConditional, 3, cond, lp, lafter);
            ins(&f, SpvOpLabel, 1, lp);
            uint32_t t = ld(m, &f, m->t_uint, v_tri);
            uint32_t base = bin(m, &f, SpvOpIMul, m->t_uint, bin(m, &f, SpvOpIAdd, m->t_uint, bin(m, &f, SpvOpIMul, m->t_uint, pidx, cu(m, maxp)), t), cu(m, per));
            uint32_t sm1 = bin(m, &f, SpvOpISub, m->t_uint, sl0, cu(m, 1));
            if (info->out_topo == 3) {
                uint32_t sm2 = bin(m, &f, SpvOpISub, m->t_uint, sl0, cu(m, 2));
                uint32_t odd = bin(m, &f, SpvOpINotEqual, m->t_bool, bin(m, &f, SpvOpBitwiseAnd, m->t_uint, sl, cu(m, 1)), cu(m, 0));
                uint32_t i0 = nid(m), i1 = nid(m);
                ins(&f, SpvOpSelect, 5, m->t_uint, i0, odd, sm1, sm2);
                ins(&f, SpvOpSelect, 5, m->t_uint, i1, odd, sm2, sm1);
                store_u(m, &f, &s, idxbuf, base, i0);
                store_u(m, &f, &s, idxbuf, bin(m, &f, SpvOpIAdd, m->t_uint, base, cu(m, 1)), i1);
                store_u(m, &f, &s, idxbuf, bin(m, &f, SpvOpIAdd, m->t_uint, base, cu(m, 2)), sl0);
            } else {
                store_u(m, &f, &s, idxbuf, base, sm1);
                store_u(m, &f, &s, idxbuf, bin(m, &f, SpvOpIAdd, m->t_uint, base, cu(m, 1)), sl0);
            }
            ins(&f, SpvOpStore, 2, v_tri, bin(m, &f, SpvOpIAdd, m->t_uint, t, cu(m, 1)));
            ins(&f, SpvOpBranch, 1, lafter);
            ins(&f, SpvOpLabel, 1, lafter);
        }
        ins(&f, SpvOpStore, 2, v_strip, bin(m, &f, SpvOpIAdd, m->t_uint, sl, cu(m, 1)));
        ins(&f, SpvOpStore, 2, v_emit, bin(m, &f, SpvOpIAdd, m->t_uint, e, cu(m, 1)));
        ins(&f, SpvOpBranch, 1, lend);
        ins(&f, SpvOpLabel, 1, lend);
        ins(&f, SpvOpReturn, 0);
        ins(&f, SpvOpFunctionEnd, 0);
    }
    {
        ins(&f, SpvOpFunction, 4, m->t_void, f_end, 0, m->t_fnvoid);
        ins(&f, SpvOpLabel, 1, nid(m));
        ins(&f, SpvOpStore, 2, v_strip, cu(m, 0));
        ins(&f, SpvOpReturn, 0);
        ins(&f, SpvOpFunctionEnd, 0);
    }
    free(m->sec[S_FUNCS].w);
    m->sec[S_FUNCS] = f;
    return finish(m, outn);
}

int y0_spvx_inputs(const uint32_t* w, size_t n, y0_spvx_info* info) {
    mod mm, *m = &mm;
    memset(info, 0, sizeof *info);
    if (parse(m, w, n)) return -1;
    for (uint32_t id = 1; id < m->bound && info->nslots < 40; id++) {
        if (m->var_sc[id] != SpvStorageClassInput) continue;
        uint32_t t = m->var_type[id];
        if (m->tkind[t] == 5 && !m->patch[id]) { if (m->tcomp[t] > (uint32_t)info->nin) info->nin = (int)m->tcomp[t]; t = m->telem[t]; }
        if (m->tkind[t] == 5 || !m->tkind[t]) continue;
        y0_spvx_slot* s = &info->slots[info->nslots++];
        s->slot = m->loc[id]; s->loc = m->loc[id]; s->builtin = m->builtin[id]; s->patch = m->patch[id]; s->kind = m->tkind[t]; s->comps = m->tcomp[t];
    }
    size_t on;
    free(finish(m, &on));
    return 0;
}

uint32_t* y0_spvx_hs_compute(const uint32_t* w, size_t n, size_t* outn, y0_spvx_info* info) {
    mod mm, *m = &mm;
    memset(info, 0, sizeof *info);
    if (parse(m, w, n) || m->model != SpvExecutionModelTessellationControl) return NULL;
    const wb* md = &m->sec[S_MODE];
    for (size_t i = 0; i < md->n;) {
        uint32_t op = md->w[i] & 0xffff, len = md->w[i] >> 16;
        if (op == SpvOpExecutionMode && md->w[i + 1] == m->main_id) {
            uint32_t mode = md->w[i + 2];
            if (mode == SpvExecutionModeTriangles) info->domain = 1;
            if (mode == SpvExecutionModeQuads) info->domain = 2;
            if (mode == SpvExecutionModeIsolines) info->domain = 3;
            if (mode == SpvExecutionModeOutputVertices) info->maxout = md->w[i + 3];
            if (mode == SpvExecutionModeSpacingEqual) info->spacing = 0;
            if (mode == SpvExecutionModeSpacingFractionalEven) info->spacing = 1;
            if (mode == SpvExecutionModeSpacingFractionalOdd) info->spacing = 2;
            if (mode == SpvExecutionModeVertexOrderCw) info->cw = 1;
        }
        i += len;
    }
    if (!info->domain || !info->maxout) return NULL;
    uint32_t in_vars[64], nin_vars = 0, cp_outs[64], ncp = 0, pt_outs[64], npt = 0, outer = 0, inner = 0, invid = 0, primid = 0;
    int pslot = 0;
    for (uint32_t id = 1; id < m->bound; id++) {
        uint32_t t = m->var_type[id];
        if (m->var_sc[id] == SpvStorageClassInput) {
            if (m->builtin[id] == SpvBuiltInInvocationId) invid = id;
            else if (m->builtin[id] == SpvBuiltInPrimitiveId) primid = id;
            else if (m->tkind[t] == 5 && slot_for(m, id) >= 0 && nin_vars < 64) { in_vars[nin_vars++] = id; info->nin = (int)m->tcomp[t]; }
        } else if (m->var_sc[id] == SpvStorageClassOutput) {
            if (m->builtin[id] == SpvBuiltInTessLevelOuter) outer = id;
            else if (m->builtin[id] == SpvBuiltInTessLevelInner) inner = id;
            else if (m->patch[id]) {
                if (m->tkind[t] == 5 || npt >= 64 || m->loc[id] < 0) continue;
                pt_outs[npt++] = id;
                if (info->nslots < 40) {
                    y0_spvx_slot* s = &info->slots[info->nslots++];
                    s->slot = pslot++; s->loc = m->loc[id]; s->builtin = -1; s->patch = 1; s->kind = m->tkind[t]; s->comps = m->tcomp[t];
                }
            } else if (m->tkind[t] == 5 && slot_for(m, id) >= 0 && ncp < 64) {
                uint32_t et = m->telem[t];
                cp_outs[ncp++] = id;
                info_add(info, slot_for(m, id), m->tkind[et], m->tcomp[et], m->builtin[id], m->loc[id]);
            }
        }
    }
    info->pstride = pslot ? pslot : 1;
    privatize_to(m, 1, SpvStorageClassWorkgroup);
    {
        wb c = { 0 };
        const wb* o = &m->sec[S_CAP];
        int shader = 0;
        for (size_t i = 0; i < o->n;) {
            uint32_t len = o->w[i] >> 16, cp = o->w[i + 1];
            if (cp == SpvCapabilityShader) shader = 1;
            if (cp != SpvCapabilityTessellation && cp != SpvCapabilityTessellationPointSize) wcat(&c, o->w + i, len);
            i += len;
        }
        if (!shader) ins(&c, SpvOpCapability, 1, SpvCapabilityShader);
        free(m->sec[S_CAP].w);
        m->sec[S_CAP] = c;
    }
    base_types(m);
    ssbo_t s;
    ssbo_types(m, &s);
    uint32_t inbuf = ssbo_var(m, s.p_st_u4_ro, Y0_SPVX_HS_IN);
    uint32_t outbuf = ssbo_var(m, s.p_st_u4, Y0_SPVX_HS_OUT);
    uint32_t patchbuf = ssbo_var(m, s.p_st_u4, Y0_SPVX_HS_PATCH);
    uint32_t facbuf = ssbo_var(m, s.p_st_u, Y0_SPVX_HS_FACTORS);
    uint32_t verts = ssbo_var(m, s.p_st_u_ro, Y0_SPVX_HS_VERTS);
    uint32_t params = ssbo_var(m, s.p_st_u_ro, Y0_SPVX_HS_PARAMS);
    uint32_t wgid = nid(m), lid = nid(m);
    ins(&m->sec[S_TYPES], SpvOpVariable, 3, type_ptr(m, SpvStorageClassInput, m->t_uv3), wgid, SpvStorageClassInput);
    ins(&m->sec[S_TYPES], SpvOpVariable, 3, type_ptr(m, SpvStorageClassInput, m->t_uv3), lid, SpvStorageClassInput);
    ins(&m->sec[S_ANNOT], SpvOpDecorate, 3, wgid, SpvDecorationBuiltIn, SpvBuiltInWorkgroupId);
    ins(&m->sec[S_ANNOT], SpvOpDecorate, 3, lid, SpvDecorationBuiltIn, SpvBuiltInLocalInvocationId);
    uint32_t glsl = 0;
    for (size_t i = 0; i < m->sec[S_IMPORT].n;) {
        uint32_t len = m->sec[S_IMPORT].w[i] >> 16;
        if (!memcmp(m->sec[S_IMPORT].w + i + 2, "GLSL.std.450", 12)) glsl = m->sec[S_IMPORT].w[i + 1];
        i += len;
    }
    if (!glsl) {
        glsl = nid(m);
        uint32_t nm[4];
        memcpy(nm, "GLSL.std.450\0\0\0", 16);
        ins(&m->sec[S_IMPORT], SpvOpExtInstImport, 5, glsl, nm[0], nm[1], nm[2], nm[3]);
    }
    uint32_t v2f = type_vec(m, m->t_float, 2);
    uint32_t v_prim = priv_var(m, m->t_uint), v_iid = priv_var(m, m->t_uint);
    free(m->sec[S_ENTRY].w);
    memset(&m->sec[S_ENTRY], 0, sizeof m->sec[S_ENTRY]);
    ins(&m->sec[S_ENTRY], SpvOpEntryPoint, 6, SpvExecutionModelGLCompute, m->main_id, 0x6e69616d, 0, wgid, lid);
    free(m->sec[S_MODE].w);
    memset(&m->sec[S_MODE], 0, sizeof m->sec[S_MODE]);
    ins(&m->sec[S_MODE], SpvOpExecutionMode, 5, m->main_id, SpvExecutionModeLocalSize, (uint32_t)info->maxout, 1, 1);
    wb f = { 0 };
    const wb* src = &m->sec[S_FUNCS];
    uint32_t cur_fn = 0;
    int pending = 0, done = 0;
    for (size_t i = 0; i < src->n;) {
        uint32_t op = src->w[i] & 0xffff, len = src->w[i] >> 16;
        if (op == SpvOpFunction) cur_fn = src->w[i + 2];
        if (pending && op != SpvOpVariable) {
            pending = 0;
            uint32_t g = ld(m, &f, m->t_uv3, wgid), l = ld(m, &f, m->t_uv3, lid);
            uint32_t p = nid(m), iid = nid(m);
            ins(&f, SpvOpCompositeExtract, 4, m->t_uint, p, g, 0);
            ins(&f, SpvOpCompositeExtract, 4, m->t_uint, iid, l, 0);
            ins(&f, SpvOpStore, 2, v_prim, p);
            ins(&f, SpvOpStore, 2, v_iid, iid);
            if (invid) {
                uint32_t t = m->var_type[invid], v = iid;
                if (t != m->t_uint) { v = nid(m); ins(&f, SpvOpBitcast, 3, t, v, iid); }
                ins(&f, SpvOpStore, 2, invid, v);
            }
            if (primid) {
                uint32_t t = m->var_type[primid], v = p;
                if (t != m->t_uint) { v = nid(m); ins(&f, SpvOpBitcast, 3, t, v, p); }
                ins(&f, SpvOpStore, 2, primid, v);
            }
            uint32_t istride = load_u(m, &f, &s, params, cu(m, 0));
            uint32_t vbase = bin(m, &f, SpvOpIMul, m->t_uint, p, cu(m, (uint32_t)info->nin));
            for (uint32_t k = 0; k < nin_vars; k++) {
                uint32_t var = in_vars[k], et = m->telem[m->var_type[var]];
                uint32_t pe = type_ptr(m, SpvStorageClassPrivate, et);
                for (int j = 0; j < info->nin; j++) {
                    uint32_t vi = load_u(m, &f, &s, verts, bin(m, &f, SpvOpIAdd, m->t_uint, vbase, cu(m, (uint32_t)j)));
                    uint32_t a = bin(m, &f, SpvOpIAdd, m->t_uint, bin(m, &f, SpvOpIMul, m->t_uint, vi, istride), cu(m, (uint32_t)slot_for(m, var)));
                    uint32_t pp = nid(m);
                    ins(&f, SpvOpAccessChain, 5, s.p_u4, pp, inbuf, cu(m, 0), a);
                    uint32_t val = from_u4(m, &f, et, ld(m, &f, m->t_uv4, pp));
                    uint32_t dst = nid(m);
                    ins(&f, SpvOpAccessChain, 4, pe, dst, var, cu(m, (uint32_t)j));
                    ins(&f, SpvOpStore, 2, dst, val);
                }
            }
        }
        if (op == SpvOpReturn && cur_fn == m->main_id) {
            ins(&f, SpvOpControlBarrier, 3, cu(m, SpvScopeWorkgroup), cu(m, SpvScopeWorkgroup), cu(m, 0x108));
            uint32_t p = ld(m, &f, m->t_uint, v_prim), iid = ld(m, &f, m->t_uint, v_iid);
            uint32_t ostride = load_u(m, &f, &s, params, cu(m, 1));
            uint32_t at = bin(m, &f, SpvOpIMul, m->t_uint, bin(m, &f, SpvOpIAdd, m->t_uint, bin(m, &f, SpvOpIMul, m->t_uint, p, cu(m, (uint32_t)info->maxout)), iid), ostride);
            for (uint32_t k = 0; k < ncp; k++) {
                uint32_t var = cp_outs[k], et = m->telem[m->var_type[var]];
                uint32_t pe = type_ptr(m, SpvStorageClassWorkgroup, et), src_p = nid(m);
                ins(&f, SpvOpAccessChain, 4, pe, src_p, var, iid);
                uint32_t u = to_u4(m, &f, et, ld(m, &f, et, src_p));
                uint32_t a = bin(m, &f, SpvOpIAdd, m->t_uint, at, cu(m, (uint32_t)slot_for(m, var)));
                uint32_t pp = nid(m);
                ins(&f, SpvOpAccessChain, 5, s.p_u4, pp, outbuf, cu(m, 0), a);
                ins(&f, SpvOpStore, 2, pp, u);
            }
            uint32_t first = bin(m, &f, SpvOpIEqual, m->t_bool, iid, cu(m, 0));
            uint32_t lp = nid(m), lafter = nid(m);
            ins(&f, SpvOpSelectionMerge, 2, lafter, 0);
            ins(&f, SpvOpBranchConditional, 3, first, lp, lafter);
            ins(&f, SpvOpLabel, 1, lp);
            uint32_t pstride = load_u(m, &f, &s, params, cu(m, 2));
            uint32_t pat = bin(m, &f, SpvOpIMul, m->t_uint, p, pstride);
            for (uint32_t k = 0; k < npt; k++) {
                uint32_t var = pt_outs[k], t = m->var_type[var];
                uint32_t u = to_u4(m, &f, t, ld(m, &f, t, var));
                uint32_t pp = nid(m);
                ins(&f, SpvOpAccessChain, 5, s.p_u4, pp, patchbuf, cu(m, 0), bin(m, &f, SpvOpIAdd, m->t_uint, pat, cu(m, k)));
                ins(&f, SpvOpStore, 2, pp, u);
            }
            uint32_t pf = type_ptr(m, SpvStorageClassWorkgroup, m->t_float);
            uint32_t lv[6], nl = info->domain == 2 ? 6 : 4;
            for (uint32_t k = 0; k < 6; k++) lv[k] = 0;
            for (uint32_t k = 0; k < nl; k++) {
                uint32_t var = 0, idx = 0;
                if (info->domain == 2) { var = k < 4 ? outer : inner; idx = k < 4 ? k : k - 4; }
                else { var = k < 3 ? outer : inner; idx = k < 3 ? k : 0; }
                if (!var) { lv[k] = 0; continue; }
                uint32_t pp = nid(m);
                ins(&f, SpvOpAccessChain, 4, pf, pp, var, cu(m, idx));
                lv[k] = ld(m, &f, m->t_float, pp);
            }
            uint32_t zf = 0;
            for (uint32_t k = 0; k < nl; k++) if (!lv[k]) {
                if (!zf) { zf = nid(m); ins(&m->sec[S_TYPES], SpvOpConstant, 3, m->t_float, zf, 0); }
                lv[k] = zf;
            }
            uint32_t nw = nl / 2;
            for (uint32_t k = 0; k < nw; k++) {
                uint32_t v = nid(m), packed = nid(m);
                ins(&f, SpvOpCompositeConstruct, 4, v2f, v, lv[2 * k], lv[2 * k + 1]);
                ins(&f, SpvOpExtInst, 5, m->t_uint, packed, glsl, 58, v);
                store_u(m, &f, &s, facbuf, bin(m, &f, SpvOpIAdd, m->t_uint, bin(m, &f, SpvOpIMul, m->t_uint, p, cu(m, nw)), cu(m, k)), packed);
            }
            ins(&f, SpvOpBranch, 1, lafter);
            ins(&f, SpvOpLabel, 1, lafter);
        }
        wcat(&f, src->w + i, len);
        if (op == SpvOpLabel && cur_fn == m->main_id && !done) { pending = 1; done = 1; }
        i += len;
    }
    free(m->sec[S_FUNCS].w);
    m->sec[S_FUNCS] = f;
    return finish(m, outn);
}
