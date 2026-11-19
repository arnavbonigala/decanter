#include <strings.h>
#include "host.h"
#include "com.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAG(a, b, c, d) ((uint32_t)(a) | (uint32_t)(b) << 8 | (uint32_t)(c) << 16 | (uint32_t)(d) << 24)

typedef struct rtype rtype;
typedef struct { const char* name; rtype* type; uint32_t offset; } rmember;
struct rtype {
    com_obj* obj;
    uint16_t cls, typ, rows, cols, elems, nmem;
    const char* name;
    rmember* mem;
};
typedef struct rcb rcb;
typedef struct {
    com_obj* obj;
    rcb* cb;
    const char* name;
    uint32_t start, size, flags, tex0, texn, smp0, smpn;
    const void* def;
    rtype* type;
} rvar;
struct rcb {
    com_obj* obj;
    const char* name;
    uint32_t type, size, flags, nvar;
    rvar* var;
};
typedef struct { const char* name; uint32_t type, ret, dim, samples, point, count, flags; } rbind;
typedef struct { const char* name; uint32_t index, reg, sysval, ctype, stream, minprec; uint8_t mask, rw; } rsig;
typedef struct {
    uint8_t* blob;
    size_t n;
    uint32_t version, flags, ncb, nbind, nin, nout, npc;
    const char* creator;
    rcb* cb;
    rbind* bind;
    rsig *in, *out, *pc;
    uint32_t stat[40], nstat;
    uint32_t tg[3];
    uint64_t sfi0;
    int aon9;
} refl;

static const com_class cls_refl, cls_rcb, cls_rvar, cls_rtype;
static rcb null_cb;
static rvar null_var;
static rtype null_type;

static const uint8_t* chunk(refl* r, uint32_t tag, uint32_t* size) {
    if (r->n < 32 || memcmp(r->blob, "DXBC", 4)) return NULL;
    uint32_t cnt = *(uint32_t*)(r->blob + 28);
    for (uint32_t i = 0; i < cnt && 32 + 4 * i + 4 <= r->n; i++) {
        uint32_t off = *(uint32_t*)(r->blob + 32 + 4 * i);
        if (off + 8 > r->n) continue;
        if (*(uint32_t*)(r->blob + off) == tag) { *size = *(uint32_t*)(r->blob + off + 4); return r->blob + off + 8; }
    }
    return NULL;
}

static rtype* parse_type(refl* r, const uint8_t* base, uint32_t sz, uint32_t off, int sm5) {
    if (off + 16 > sz) return &null_type;
    rtype* t = calloc(1, sizeof *t);
    const uint16_t* h = (const uint16_t*)(base + off);
    t->cls = h[0]; t->typ = h[1]; t->rows = h[2]; t->cols = h[3]; t->elems = h[4]; t->nmem = h[5];
    uint32_t moff = *(const uint32_t*)(base + off + 12);
    if (sm5 && off + 36 <= sz) { uint32_t no = *(const uint32_t*)(base + off + 32); if (no && no < sz) t->name = (const char*)base + no; }
    if (t->nmem && moff + 12u * t->nmem <= sz) {
        t->mem = calloc(t->nmem, sizeof *t->mem);
        for (uint32_t i = 0; i < t->nmem; i++) {
            const uint32_t* m = (const uint32_t*)(base + moff + 12 * i);
            t->mem[i].name = m[0] < sz ? (const char*)base + m[0] : "";
            t->mem[i].type = parse_type(r, base, sz, m[1], sm5);
            t->mem[i].offset = m[2];
        }
    } else t->nmem = 0;
    t->obj = com_new(&cls_rtype, t);
    return t;
}

static void parse_rdef(refl* r) {
    uint32_t sz;
    const uint8_t* p = chunk(r, TAG('R', 'D', 'E', 'F'), &sz);
    if (!p || sz < 28) return;
    const uint32_t* h = (const uint32_t*)p;
    uint32_t ncb = h[0], cboff = h[1], nb = h[2], boff = h[3], target = h[4], creator = h[6];
    uint32_t major = (target >> 8) & 0xff, minor = target & 0xff;
    int sm5 = major >= 5;
    r->flags = h[5];
    r->creator = creator < sz ? (const char*)p + creator : "";
    uint32_t bsz = sm5 && minor >= 1 ? 40 : 32, vsz = sm5 ? 40 : 24;
    if (nb && boff + (uint64_t)bsz * nb <= sz) {
        r->bind = calloc(nb, sizeof *r->bind);
        r->nbind = nb;
        for (uint32_t i = 0; i < nb; i++) {
            const uint32_t* b = (const uint32_t*)(p + boff + bsz * i);
            r->bind[i] = (rbind){ b[0] < sz ? (const char*)p + b[0] : "", b[1], b[2], b[3], b[4], b[5], b[6], b[7] };
        }
    }
    if (ncb && cboff + 24ull * ncb <= sz) {
        r->cb = calloc(ncb, sizeof *r->cb);
        r->ncb = ncb;
        for (uint32_t i = 0; i < ncb; i++) {
            const uint32_t* b = (const uint32_t*)(p + cboff + 24 * i);
            rcb* cb = &r->cb[i];
            cb->name = b[0] < sz ? (const char*)p + b[0] : "";
            cb->nvar = b[1];
            cb->size = b[3]; cb->flags = b[4]; cb->type = b[5];
            if (cb->nvar && b[2] + (uint64_t)vsz * cb->nvar <= sz) {
                cb->var = calloc(cb->nvar, sizeof *cb->var);
                for (uint32_t k = 0; k < cb->nvar; k++) {
                    const uint32_t* v = (const uint32_t*)(p + b[2] + vsz * k);
                    rvar* x = &cb->var[k];
                    x->cb = cb;
                    x->name = v[0] < sz ? (const char*)p + v[0] : "";
                    x->start = v[1]; x->size = v[2]; x->flags = v[3];
                    x->type = parse_type(r, p, sz, v[4], sm5);
                    x->def = v[5] && v[5] < sz ? p + v[5] : NULL;
                    if (sm5) { x->tex0 = v[6]; x->texn = v[7]; x->smp0 = v[8]; x->smpn = v[9]; }
                    else { x->tex0 = x->smp0 = ~0u; }
                    x->obj = com_new(&cls_rvar, x);
                }
            } else cb->nvar = 0;
            cb->obj = com_new(&cls_rcb, cb);
        }
    }
}

static rsig* parse_sig(refl* r, uint32_t* n, const uint32_t* tags, const int* sizes, int nt) {
    for (int t = 0; t < nt; t++) {
        uint32_t sz;
        const uint8_t* p = chunk(r, tags[t], &sz);
        if (!p || sz < 8) continue;
        uint32_t cnt = *(const uint32_t*)p, es = (uint32_t)sizes[t];
        if (8 + (uint64_t)cnt * es > sz) return NULL;
        rsig* s = calloc(cnt ? cnt : 1, sizeof *s);
        for (uint32_t i = 0; i < cnt; i++) {
            const uint32_t* e = (const uint32_t*)(p + 8 + es * i);
            int k = 0;
            uint32_t stream = es >= 28 ? e[k++] : 0;
            uint32_t no = e[k++];
            s[i].name = no < sz ? (const char*)p + no : "";
            s[i].index = e[k++]; s[i].sysval = e[k++]; s[i].ctype = e[k++]; s[i].reg = e[k++];
            s[i].mask = (uint8_t)e[k]; s[i].rw = (uint8_t)(e[k] >> 8); k++;
            s[i].stream = stream;
            s[i].minprec = es >= 32 ? e[k] : 0;
            if (!s[i].sysval) {
                static const struct { const char* n; uint32_t v; } sv[] = { { "SV_Target", 64 }, { "SV_Depth", 65 }, { "SV_Coverage", 66 },
                    { "SV_DepthGreaterEqual", 67 }, { "SV_DepthLessEqual", 68 }, { "SV_StencilRef", 69 }, { "SV_InnerCoverage", 70 } };
                for (size_t q = 0; q < sizeof sv / sizeof *sv; q++) if (!strcasecmp(s[i].name, sv[q].n)) { s[i].sysval = sv[q].v; break; }
            }
        }
        *n = cnt;
        return s;
    }
    return NULL;
}

static void parse_code(refl* r) {
    uint32_t sz;
    const uint8_t* p = chunk(r, TAG('S', 'H', 'E', 'X'), &sz);
    if (!p) p = chunk(r, TAG('S', 'H', 'D', 'R'), &sz);
    if (!p || sz < 8) return;
    const uint32_t* t = (const uint32_t*)p;
    r->version = t[0];
    uint32_t n = t[1] < sz / 4 ? t[1] : sz / 4;
    for (uint32_t i = 2; i < n;) {
        uint32_t op = t[i] & 0x7ff, len = (t[i] >> 24) & 0x7f;
        if (op == 0x35) len = i + 1 < n ? t[i + 1] : 0;
        if (op == 0x9b && i + 3 < n) { r->tg[0] = t[i + 1]; r->tg[1] = t[i + 2]; r->tg[2] = t[i + 3]; }
        if (!len) break;
        i += len;
    }
}

static void parse_stat(refl* r) {
    uint32_t sz;
    const uint8_t* p = chunk(r, TAG('S', 'T', 'A', 'T'), &sz);
    if (!p) return;
    r->nstat = sz / 4 < 40 ? sz / 4 : 40;
    memcpy(r->stat, p, 4 * r->nstat);
}

static uint32_t st(refl* r, int i) { return i < (int)r->nstat ? r->stat[i] : 0; }

#define M(n) static void n(y0_ctx* c)
#define THIS ((refl*)com_this(c)->host)

M(refl_GetDesc) {
    refl* r = THIS;
    uint8_t* d = (uint8_t*)c->rdx;
    if (!d) { RET(c, 0x80070057); return; }
    memset(d, 0, 160);
    uint32_t* u = (uint32_t*)d;
    u[0] = r->version;
    *(const char**)(d + 8) = r->creator ? r->creator : "";
    u[4] = r->flags; u[5] = r->ncb; u[6] = r->nbind; u[7] = r->nin; u[8] = r->nout;
    u[9] = st(r, 0); u[10] = st(r, 1); u[11] = st(r, 10); u[12] = st(r, 2); u[13] = st(r, 3);
    u[14] = st(r, 14); u[15] = st(r, 15); u[16] = st(r, 16); u[17] = st(r, 17); u[18] = st(r, 18);
    u[19] = st(r, 4); u[20] = st(r, 5); u[21] = st(r, 6); u[22] = st(r, 7); u[23] = st(r, 8); u[24] = st(r, 9);
    u[25] = st(r, 11); u[26] = st(r, 12); u[27] = st(r, 13);
    u[28] = st(r, 24); u[29] = st(r, 25); u[30] = st(r, 23); u[31] = r->npc;
    u[33] = st(r, 30); u[34] = st(r, 31); u[35] = st(r, 32); u[36] = st(r, 33);
    RET(c, 0);
}
M(refl_GetConstantBufferByIndex) {
    refl* r = THIS;
    uint32_t i = (uint32_t)c->rdx;
    RET(c, i < r->ncb ? r->cb[i].obj : null_cb.obj);
}
M(refl_GetConstantBufferByName) {
    refl* r = THIS;
    const char* n = (const char*)c->rdx;
    for (uint32_t i = 0; n && i < r->ncb; i++) if (!strcmp(r->cb[i].name, n)) { RET(c, r->cb[i].obj); return; }
    RET(c, null_cb.obj);
}
static void bind_out(rbind* b, uint8_t* d) {
    memset(d, 0, 40);
    *(const char**)d = b->name;
    uint32_t* u = (uint32_t*)(d + 8);
    u[0] = b->type; u[1] = b->point; u[2] = b->count; u[3] = b->flags; u[4] = b->ret; u[5] = b->dim; u[6] = b->samples;
}
M(refl_GetResourceBindingDesc) {
    refl* r = THIS;
    uint32_t i = (uint32_t)c->rdx;
    if (!c->r8 || i >= r->nbind) { RET(c, 0x80070057); return; }
    bind_out(&r->bind[i], (uint8_t*)c->r8);
    RET(c, 0);
}
M(refl_GetResourceBindingDescByName) {
    refl* r = THIS;
    const char* n = (const char*)c->rdx;
    for (uint32_t i = 0; n && c->r8 && i < r->nbind; i++)
        if (!strcmp(r->bind[i].name, n)) { bind_out(&r->bind[i], (uint8_t*)c->r8); RET(c, 0); return; }
    RET(c, 0x80070057);
}
static void sig_out(y0_ctx* c, rsig* s, uint32_t n) {
    uint32_t i = (uint32_t)c->rdx;
    uint8_t* d = (uint8_t*)c->r8;
    if (!d || i >= n) { RET(c, 0x80070057); return; }
    memset(d, 0, 40);
    *(const char**)d = s[i].name;
    uint32_t* u = (uint32_t*)(d + 8);
    u[0] = s[i].index; u[1] = s[i].reg; u[2] = s[i].sysval; u[3] = s[i].ctype;
    d[24] = s[i].mask; d[25] = s[i].rw;
    *(uint32_t*)(d + 28) = s[i].stream;
    *(uint32_t*)(d + 32) = s[i].minprec;
    RET(c, 0);
}
M(refl_GetInputParameterDesc) { sig_out(c, THIS->in, THIS->nin); }
M(refl_GetOutputParameterDesc) { sig_out(c, THIS->out, THIS->nout); }
M(refl_GetPatchConstantParameterDesc) { sig_out(c, THIS->pc, THIS->npc); }
M(refl_GetVariableByName) {
    refl* r = THIS;
    const char* n = (const char*)c->rdx;
    for (uint32_t i = 0; n && i < r->ncb; i++)
        for (uint32_t k = 0; k < r->cb[i].nvar; k++)
            if (!strcmp(r->cb[i].var[k].name, n)) { RET(c, r->cb[i].var[k].obj); return; }
    RET(c, null_var.obj);
}
M(refl_GetMovInstructionCount) { RET(c, st(THIS, 19)); }
M(refl_GetMovcInstructionCount) { RET(c, st(THIS, 20)); }
M(refl_GetConversionInstructionCount) { RET(c, st(THIS, 21)); }
M(refl_GetBitwiseInstructionCount) { RET(c, 0); }
M(refl_GetGSInputPrimitive) { RET(c, st(THIS, 23)); }
M(refl_IsSampleFrequencyShader) { RET(c, THIS->nstat > 28 ? st(THIS, 28) != 0 : 0); }
M(refl_GetNumInterfaceSlots) { RET(c, 0); }
M(refl_GetMinFeatureLevel) {
    refl* r = THIS;
    if (!c->rdx) { RET(c, 0x80070057); return; }
    uint32_t maj = (r->version >> 4) & 0xf, min = r->version & 0xf;
    *(uint32_t*)c->rdx = r->aon9 ? 0x9100 : maj >= 5 ? 0xb000 : maj == 4 && min >= 1 ? 0xa100 : 0xa000;
    RET(c, 0);
}
M(refl_GetThreadGroupSize) {
    refl* r = THIS;
    if (c->rdx) *(uint32_t*)c->rdx = r->tg[0];
    if (c->r8) *(uint32_t*)c->r8 = r->tg[1];
    if (c->r9) *(uint32_t*)c->r9 = r->tg[2];
    RET(c, r->tg[0] * r->tg[1] * r->tg[2]);
}
M(refl_GetRequiresFlags) { RET(c, THIS->sfi0 & ~2ull); }
static const com_method refl_methods[] = {
    { "GetDesc", refl_GetDesc }, { "GetConstantBufferByIndex", refl_GetConstantBufferByIndex }, { "GetConstantBufferByName", refl_GetConstantBufferByName },
    { "GetResourceBindingDesc", refl_GetResourceBindingDesc }, { "GetInputParameterDesc", refl_GetInputParameterDesc },
    { "GetOutputParameterDesc", refl_GetOutputParameterDesc }, { "GetPatchConstantParameterDesc", refl_GetPatchConstantParameterDesc },
    { "GetVariableByName", refl_GetVariableByName }, { "GetResourceBindingDescByName", refl_GetResourceBindingDescByName },
    { "GetMovInstructionCount", refl_GetMovInstructionCount }, { "GetMovcInstructionCount", refl_GetMovcInstructionCount },
    { "GetConversionInstructionCount", refl_GetConversionInstructionCount }, { "GetBitwiseInstructionCount", refl_GetBitwiseInstructionCount },
    { "GetGSInputPrimitive", refl_GetGSInputPrimitive }, { "IsSampleFrequencyShader", refl_IsSampleFrequencyShader },
    { "GetNumInterfaceSlots", refl_GetNumInterfaceSlots }, { "GetMinFeatureLevel", refl_GetMinFeatureLevel },
    { "GetThreadGroupSize", refl_GetThreadGroupSize }, { "GetRequiresFlags", refl_GetRequiresFlags }, { NULL, NULL } };
static void destroy_refl(void* h) { refl* r = h; free(r->blob); free(r); }
static const com_class cls_refl = { "ShaderReflection", "ID3D11ShaderReflection", refl_methods, destroy_refl };

M(rcb_GetDesc) {
    rcb* b = com_this(c)->host;
    uint8_t* d = (uint8_t*)c->rdx;
    if (b == &null_cb || !d) { RET(c, 0x80004005); return; }
    memset(d, 0, 24);
    *(const char**)d = b->name;
    uint32_t* u = (uint32_t*)(d + 8);
    u[0] = b->type; u[1] = b->nvar; u[2] = b->size; u[3] = b->flags;
    RET(c, 0);
}
M(rcb_GetVariableByIndex) {
    rcb* b = com_this(c)->host;
    uint32_t i = (uint32_t)c->rdx;
    RET(c, i < b->nvar ? b->var[i].obj : null_var.obj);
}
M(rcb_GetVariableByName) {
    rcb* b = com_this(c)->host;
    const char* n = (const char*)c->rdx;
    for (uint32_t i = 0; n && i < b->nvar; i++) if (!strcmp(b->var[i].name, n)) { RET(c, b->var[i].obj); return; }
    RET(c, null_var.obj);
}
static const com_method rcb_methods[] = { { "GetDesc", rcb_GetDesc }, { "GetVariableByIndex", rcb_GetVariableByIndex }, { "GetVariableByName", rcb_GetVariableByName }, { NULL, NULL } };
static const com_class cls_rcb = { "ShaderReflectionConstantBuffer", "ID3D11ShaderReflectionConstantBuffer", rcb_methods, NULL };

M(rvar_GetDesc) {
    rvar* v = com_this(c)->host;
    uint8_t* d = (uint8_t*)c->rdx;
    if (v == &null_var || !d) { RET(c, 0x80004005); return; }
    memset(d, 0, 48);
    *(const char**)d = v->name;
    uint32_t* u = (uint32_t*)(d + 8);
    u[0] = v->start; u[1] = v->size; u[2] = v->flags;
    *(const void**)(d + 24) = v->def;
    u[6] = v->tex0; u[7] = v->texn; u[8] = v->smp0; u[9] = v->smpn;
    RET(c, 0);
}
M(rvar_GetType) { rvar* v = com_this(c)->host; RET(c, v->type ? v->type->obj : null_type.obj); }
M(rvar_GetBuffer) { rvar* v = com_this(c)->host; RET(c, v->cb ? v->cb->obj : null_cb.obj); }
M(rvar_GetInterfaceSlot) { RET(c, ~0u); }
static const com_method rvar_methods[] = { { "GetDesc", rvar_GetDesc }, { "GetType", rvar_GetType }, { "GetBuffer", rvar_GetBuffer }, { "GetInterfaceSlot", rvar_GetInterfaceSlot }, { NULL, NULL } };
static const com_class cls_rvar = { "ShaderReflectionVariable", "ID3D11ShaderReflectionVariable", rvar_methods, NULL };

M(rtype_GetDesc) {
    rtype* t = com_this(c)->host;
    uint8_t* d = (uint8_t*)c->rdx;
    if (t == &null_type || !d) { RET(c, 0x80004005); return; }
    memset(d, 0, 40);
    uint32_t* u = (uint32_t*)d;
    u[0] = t->cls; u[1] = t->typ; u[2] = t->rows; u[3] = t->cols; u[4] = t->elems; u[5] = t->nmem; u[6] = 0;
    *(const char**)(d + 32) = t->name;
    RET(c, 0);
}
M(rtype_GetMemberTypeByIndex) { rtype* t = com_this(c)->host; uint32_t i = (uint32_t)c->rdx; RET(c, i < t->nmem ? t->mem[i].type->obj : null_type.obj); }
M(rtype_GetMemberTypeByName) {
    rtype* t = com_this(c)->host;
    const char* n = (const char*)c->rdx;
    for (uint32_t i = 0; n && i < t->nmem; i++) if (!strcmp(t->mem[i].name, n)) { RET(c, t->mem[i].type->obj); return; }
    RET(c, null_type.obj);
}
M(rtype_GetMemberTypeName) { rtype* t = com_this(c)->host; uint32_t i = (uint32_t)c->rdx; RET(c, i < t->nmem ? t->mem[i].name : NULL); }
static int type_eq(rtype* a, rtype* b) {
    if (a == b) return 1;
    if (!a || !b || a->cls != b->cls || a->typ != b->typ || a->rows != b->rows || a->cols != b->cols || a->elems != b->elems || a->nmem != b->nmem) return 0;
    for (uint32_t i = 0; i < a->nmem; i++)
        if (a->mem[i].offset != b->mem[i].offset || strcmp(a->mem[i].name, b->mem[i].name) || !type_eq(a->mem[i].type, b->mem[i].type)) return 0;
    return 1;
}
M(rtype_IsEqual) {
    rtype* t = com_this(c)->host;
    com_obj* o = (com_obj*)c->rdx;
    if (!o || t == &null_type) { RET(c, 0x80070057); return; }
    RET(c, type_eq(t, o->host) ? 0 : 1);
}
M(rtype_GetSubType) { RET(c, 0); }
M(rtype_GetBaseClass) { RET(c, 0); }
M(rtype_GetNumInterfaces) { RET(c, 0); }
M(rtype_GetInterfaceByIndex) { RET(c, 0); }
M(rtype_IsOfType) { rtype* t = com_this(c)->host; com_obj* o = (com_obj*)c->rdx; RET(c, o && type_eq(t, o->host) ? 0 : 1); }
M(rtype_ImplementsInterface) { RET(c, 1); }
static const com_method rtype_methods[] = {
    { "GetDesc", rtype_GetDesc }, { "GetMemberTypeByIndex", rtype_GetMemberTypeByIndex }, { "GetMemberTypeByName", rtype_GetMemberTypeByName },
    { "GetMemberTypeName", rtype_GetMemberTypeName }, { "IsEqual", rtype_IsEqual }, { "GetSubType", rtype_GetSubType }, { "GetBaseClass", rtype_GetBaseClass },
    { "GetNumInterfaces", rtype_GetNumInterfaces }, { "GetInterfaceByIndex", rtype_GetInterfaceByIndex }, { "IsOfType", rtype_IsOfType },
    { "ImplementsInterface", rtype_ImplementsInterface }, { NULL, NULL } };
static const com_class cls_rtype = { "ShaderReflectionType", "ID3D11ShaderReflectionType", rtype_methods, NULL };

static const uint8_t iid_v40[16] = { 0x86, 0x74, 0xf2, 0x17, 0x42, 0xa3, 0x10, 0x4d, 0x88, 0x42, 0xab, 0x08, 0x74, 0xe7, 0xf6, 0x70 };
static const uint8_t iid_v43[16] = { 0x19, 0x37, 0x23, 0x0a, 0x60, 0x39, 0x78, 0x45, 0x9d, 0x7c, 0x20, 0x3b, 0x8b, 0x1d, 0x9c, 0xc1 };
static const uint8_t iid_v46[16] = { 0xa1, 0x6c, 0x53, 0x8d, 0xca, 0x0c, 0x56, 0x49, 0xa8, 0x37, 0x78, 0x69, 0x63, 0x75, 0x55, 0x84 };

static void h_D3DReflect(y0_ctx* c) {
    uint64_t ppv = c->r9;
    if (ppv) *(uint64_t*)ppv = 0;
    const uint8_t* src = (const uint8_t*)c->rcx;
    const uint8_t* iid = (const uint8_t*)c->r8;
    if (!src || !ppv || !iid || c->rdx < 32 || memcmp(src, "DXBC", 4)) { RET(c, 0x80070057); return; }
    if (memcmp(iid, iid_v46, 16) && memcmp(iid, iid_v43, 16) && memcmp(iid, iid_v40, 16)) {
        const char* nm = com_iid_name(iid);
        fprintf(stderr, "[y0 d3dcompiler] D3DReflect for %s: only ID3D11ShaderReflection is implemented\n", nm ? nm : "unknown interface");
        RET(c, 0x80004002);
        return;
    }
    if (!null_cb.obj) {
        null_cb.obj = com_new(&cls_rcb, &null_cb);
        null_var.obj = com_new(&cls_rvar, &null_var);
        null_var.cb = &null_cb;
        null_type.obj = com_new(&cls_rtype, &null_type);
        null_var.type = &null_type;
    }
    refl* r = calloc(1, sizeof *r);
    r->n = c->rdx;
    r->blob = malloc(r->n);
    memcpy(r->blob, src, r->n);
    parse_rdef(r);
    parse_code(r);
    parse_stat(r);
    static const uint32_t in_t[] = { TAG('I', 'S', 'G', '1'), TAG('I', 'S', 'G', 'N') }, out_t[] = { TAG('O', 'S', 'G', '1'), TAG('O', 'S', 'G', '5'), TAG('O', 'S', 'G', 'N') },
                          pc_t[] = { TAG('P', 'S', 'G', '1'), TAG('P', 'C', 'S', 'G') };
    static const int in_s[] = { 32, 24 }, out_s[] = { 32, 28, 24 }, pc_s[] = { 32, 24 };
    r->in = parse_sig(r, &r->nin, in_t, in_s, 2);
    r->out = parse_sig(r, &r->nout, out_t, out_s, 3);
    r->pc = parse_sig(r, &r->npc, pc_t, pc_s, 2);
    uint32_t sz;
    const uint8_t* sf = chunk(r, TAG('S', 'F', 'I', '0'), &sz);
    if (sf && sz >= 8) memcpy(&r->sfi0, sf, 8);
    r->aon9 = chunk(r, TAG('A', 'o', 'n', '9'), &sz) != NULL;
    *(uint64_t*)ppv = (uint64_t)com_new(&cls_refl, r);
    RET(c, 0);
}

#define D(n) { "d3dcompiler_47", #n, h_##n }, { "d3dcompiler_43", #n, h_##n },
const y0_export y0_d3dreflect_exports[] = { D(D3DReflect) };
const size_t y0_d3dreflect_nexports = sizeof y0_d3dreflect_exports / sizeof y0_d3dreflect_exports[0];
