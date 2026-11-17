#include "k32.h"
#include <IOKit/hid/IOHIDManager.h>
#include <IOKit/hid/IOHIDKeys.h>
#include <string.h>
#include <strings.h>

#define HIDP_OK 0x00110000u
#define HIDP_NULL 0x80110001u
#define HIDP_BAD_PP 0xC0110001u
#define HIDP_BAD_TYPE 0xC0110002u
#define HIDP_BAD_LEN 0xC0110003u
#define HIDP_NO_USAGE 0xC0110004u
#define HIDP_RANGE 0xC0110005u
#define HIDP_BAD_LOGPHY 0xC0110006u
#define HIDP_SMALL 0xC0110007u
#define HIDP_BAD_ID 0xC011000Au
#define HIDP_NO_REPORT 0xC0110010u

static const uint8_t GUID_HID_IF[16] = { 0xb2, 0x55, 0x1e, 0x4d, 0x6f, 0xf1, 0xcf, 0x11, 0x88, 0xcb, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30 };
static const uint8_t GUID_HID_CLASS[16] = { 0xa0, 0x17, 0x5a, 0x74, 0xd3, 0x74, 0xd0, 0x11, 0xb6, 0xfe, 0x00, 0xa0, 0xc9, 0x0f, 0x57, 0xda };

typedef struct {
    uint8_t kind, rid, bits, is_range, button, array;
    uint16_t pos, count, flags, link, nusage;
    uint16_t page, umin, umax;
    uint16_t usage[32];
    int32_t lmin, lmax, pmin, pmax;
    uint32_t unit, uexp;
} fld;
typedef struct { uint16_t usage, page, parent, nchild, next, first; uint8_t type; } lnode;
typedef struct {
    char magic[8];
    uint16_t usage, page;
    uint16_t len[3];
    int nf, nl;
    fld f[256];
    lnode l[64];
} pp_t;

static int32_t sext(uint32_t v, int bytes) { return bytes == 1 ? (int8_t)v : bytes == 2 ? (int16_t)v : (int32_t)v; }

int y0_hid_parse(const uint8_t* d, size_t n, pp_t* p) {
    memset(p, 0, sizeof *p);
    memcpy(p->magic, "HidP KDR", 8);
    struct { uint16_t page; int32_t lmin, lmax, pmin, pmax; uint32_t unit, uexp, size, count, rid; } g = { 0 }, stack[8];
    int sp = 0;
    uint16_t usages[32];
    uint32_t umin = 0, umax = 0;
    int nu = 0, has_min = 0, has_max = 0;
    uint32_t bitpos[3][256] = { { 0 } };
    int cur = -1, depth = 0;
    int lstack[16];
    for (size_t i = 0; i < n;) {
        uint8_t b = d[i++];
        if (b == 0xfe) { if (i + 1 < n) i += 2 + d[i]; continue; }
        int sz = (b & 3) == 3 ? 4 : b & 3;
        if (i + sz > n) break;
        uint32_t v = 0;
        for (int k = 0; k < sz; k++) v |= (uint32_t)d[i + k] << (8 * k);
        i += sz;
        int type = (b >> 2) & 3, tag = b >> 4;
        if (type == 1) {
            switch (tag) {
            case 0: g.page = (uint16_t)v; break;
            case 1: g.lmin = sext(v, sz); break;
            case 2: g.lmax = g.lmin < 0 ? sext(v, sz) : (int32_t)v; break;
            case 3: g.pmin = sext(v, sz); break;
            case 4: g.pmax = g.pmin < 0 ? sext(v, sz) : (int32_t)v; break;
            case 5: g.uexp = v; break;
            case 6: g.unit = v; break;
            case 7: g.size = v; break;
            case 8: g.rid = v; break;
            case 9: g.count = v; break;
            case 10: if (sp < 8) stack[sp++] = g; break;
            case 11: if (sp) g = stack[--sp]; break;
            }
        } else if (type == 2) {
            uint32_t full = sz == 4 ? v : ((uint32_t)g.page << 16) | v;
            if (tag == 0 && nu < 32) usages[nu++] = (uint16_t)full;
            if (tag == 1) { umin = full; has_min = 1; }
            if (tag == 2) { umax = full; has_max = 1; }
            if (sz == 4 && tag == 0) g.page = (uint16_t)(v >> 16);
        } else if (type == 0) {
            if (tag == 10) {
                uint16_t usage = nu ? usages[0] : has_min ? (uint16_t)umin : 0;
                if (p->nl < 64) {
                    lnode* ln = &p->l[p->nl];
                    ln->usage = usage;
                    ln->page = g.page;
                    ln->type = (uint8_t)v;
                    ln->parent = cur < 0 ? 0 : (uint16_t)cur;
                    if (cur >= 0) {
                        lnode* par = &p->l[cur];
                        if (!par->nchild) par->first = (uint16_t)p->nl;
                        else { uint16_t s = par->first; while (p->l[s].next) s = p->l[s].next; p->l[s].next = (uint16_t)p->nl; }
                        par->nchild++;
                    }
                    if (!p->nl) { p->usage = usage; p->page = g.page; }
                    if (depth < 16) lstack[depth++] = cur;
                    cur = p->nl++;
                }
            } else if (tag == 12) {
                if (depth) cur = lstack[--depth];
            } else if (tag == 8 || tag == 9 || tag == 11) {
                int kind = tag == 8 ? 0 : tag == 9 ? 1 : 2;
                uint32_t* bp = &bitpos[kind][g.rid & 255];
                int cnst = v & 1, var = (v >> 1) & 1;
                int has_usage = nu || has_min;
                if (!(cnst && !has_usage) && p->nf < 256) {
                    fld* f = &p->f[p->nf++];
                    f->kind = (uint8_t)kind;
                    f->rid = (uint8_t)g.rid;
                    f->bits = (uint8_t)g.size;
                    f->count = (uint16_t)g.count;
                    f->pos = (uint16_t)*bp;
                    f->flags = (uint16_t)v;
                    f->link = cur < 0 ? 0 : (uint16_t)cur;
                    f->page = has_min ? (uint16_t)(umin >> 16) : nu ? g.page : g.page;
                    f->lmin = g.lmin; f->lmax = g.lmax; f->pmin = g.pmin; f->pmax = g.pmax;
                    f->unit = g.unit; f->uexp = g.uexp;
                    f->array = !var;
                    f->button = !var || (g.size == 1 && g.lmin == 0 && g.lmax == 1);
                    if (has_min && has_max) { f->is_range = 1; f->umin = (uint16_t)umin; f->umax = (uint16_t)umax; }
                    else { f->nusage = (uint16_t)nu; memcpy(f->usage, usages, sizeof usages); if (!nu && has_min) { f->nusage = 1; f->usage[0] = (uint16_t)umin; } }
                }
                *bp += g.size * g.count;
            }
            nu = 0; has_min = has_max = 0;
        }
    }
    for (int k = 0; k < 3; k++) {
        uint32_t m = 0;
        int seen = 0;
        for (int r = 0; r < 256; r++) if (bitpos[k][r]) { seen = 1; if ((bitpos[k][r] + 7) / 8 > m) m = (bitpos[k][r] + 7) / 8; }
        p->len[k] = seen ? (uint16_t)(m + 1) : 0;
    }
    if (!p->nl) p->nl = 1;
    return 1;
}

typedef struct { uint16_t page, usage_min, usage_max, data_min, data_max; uint8_t rid, is_range, absolute, has_null; uint16_t link, report_count, bits; const fld* f; uint16_t elem; } cap;
static int caps_of(const pp_t* p, int kind, int buttons, cap* out, int max) {
    int n = 0;
    uint16_t index = 0;
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < p->nf; i++) {
            const fld* f = &p->f[i];
            if (f->kind != kind || f->button != (pass == 0)) continue;
            if (f->is_range) {
                cap c = { f->page, f->umin, f->umax, index, (uint16_t)(index + f->umax - f->umin), f->rid, 1, !(f->flags & 4), (f->flags >> 6) & 1, f->link, f->count, f->bits, f, 0 };
                index = (uint16_t)(index + f->umax - f->umin + 1);
                if (f->button == buttons && n < max) out[n++] = c;
                else if (f->button == buttons) n++;
            } else {
                int nus = f->nusage ? f->nusage : 1;
                for (int u = 0; u < nus; u++) {
                    int rc = f->array ? f->count : (u == nus - 1 ? f->count - u : 1);
                    if (rc <= 0) break;
                    cap c = { f->page, f->usage[u], f->usage[u], index, index, f->rid, 0, !(f->flags & 4), (f->flags >> 6) & 1, f->link, (uint16_t)rc, f->bits, f, (uint16_t)u };
                    index++;
                    if (f->button == buttons) { if (n < max) out[n] = c; n++; }
                }
            }
        }
    }
    return n;
}

static uint32_t get_bits(const uint8_t* r, uint32_t pos, int bits) {
    uint32_t v = 0;
    for (int b = 0; b < bits && b < 32; b++) if (r[1 + (pos + b) / 8] >> ((pos + b) % 8) & 1) v |= 1u << b;
    return v;
}
static void put_bits(uint8_t* r, uint32_t pos, int bits, uint32_t v) {
    for (int b = 0; b < bits && b < 32; b++) {
        uint8_t* q = &r[1 + (pos + b) / 8];
        uint8_t m = (uint8_t)(1 << ((pos + b) % 8));
        if (v >> b & 1) *q |= m; else *q &= (uint8_t)~m;
    }
}

static const pp_t* PP(uint64_t v) { const pp_t* p = (const pp_t*)v; return p && !memcmp(p->magic, "HidP KDR", 8) ? p : NULL; }

static void h_HidP_GetCaps(y0_ctx* c) {
    const pp_t* p = PP(c->rcx);
    uint16_t* o = (uint16_t*)c->rdx;
    if (!p) { RET(c, HIDP_BAD_PP); return; }
    memset(o, 0, 64);
    o[0] = p->usage; o[1] = p->page; o[2] = p->len[0]; o[3] = p->len[1]; o[4] = p->len[2];
    o[22] = (uint16_t)p->nl;
    cap tmp[1];
    for (int k = 0; k < 3; k++) {
        o[23 + 3 * k] = (uint16_t)caps_of(p, k, 1, tmp, 0);
        o[24 + 3 * k] = (uint16_t)caps_of(p, k, 0, tmp, 0);
        cap all[512];
        int nb = caps_of(p, k, 1, all, 512), nv = caps_of(p, k, 0, all + (nb < 512 ? nb : 512), 512 - (nb < 512 ? nb : 512));
        uint16_t top = 0;
        for (int i = 0; i < nb + nv && i < 512; i++) if (all[i].data_max + 1 > top) top = (uint16_t)(all[i].data_max + 1);
        o[25 + 3 * k] = top;
    }
    RET(c, HIDP_OK);
}

static void fill_cap(uint8_t* o, const cap* k, int value) {
    memset(o, 0, 72);
    *(uint16_t*)o = k->page;
    o[2] = k->rid;
    *(uint16_t*)(o + 4) = k->f->flags;
    *(uint16_t*)(o + 6) = k->link;
    o[12] = k->is_range;
    o[15] = k->absolute;
    if (value) {
        o[16] = k->has_null;
        *(uint16_t*)(o + 18) = k->bits;
        *(uint16_t*)(o + 20) = k->report_count;
        *(uint32_t*)(o + 32) = k->f->uexp;
        *(uint32_t*)(o + 36) = k->f->unit;
        *(int32_t*)(o + 40) = k->f->lmin;
        *(int32_t*)(o + 44) = k->f->lmax;
        *(int32_t*)(o + 48) = k->f->pmin;
        *(int32_t*)(o + 52) = k->f->pmax;
    } else {
        *(uint16_t*)(o + 16) = k->report_count;
    }
    uint16_t* u = (uint16_t*)(o + 56);
    if (k->is_range) { u[0] = k->usage_min; u[1] = k->usage_max; u[6] = k->data_min; u[7] = k->data_max; }
    else { u[0] = k->usage_min; u[6] = k->data_min; }
}
static void caps_api(y0_ctx* c, int value, int specific) {
    uint32_t kind = (uint32_t)c->rcx;
    uint16_t page = specific ? (uint16_t)c->rdx : 0, link = specific ? (uint16_t)c->r8 : 0, usage = specific ? (uint16_t)c->r9 : 0;
    uint8_t* out = (uint8_t*)(specific ? ARG(c, 4) : c->rdx);
    uint16_t* len = (uint16_t*)(specific ? ARG(c, 5) : c->r8);
    const pp_t* p = PP(specific ? ARG(c, 6) : c->r9);
    if (!p) { RET(c, HIDP_BAD_PP); return; }
    if (kind > 2) { RET(c, HIDP_BAD_TYPE); return; }
    cap all[512];
    int n = caps_of(p, (int)kind, !value, all, 512), m = 0;
    for (int i = 0; i < n && i < 512; i++) {
        const cap* k = &all[i];
        if (page && k->page != page) continue;
        if (link && k->link != link) continue;
        if (usage && (usage < k->usage_min || usage > k->usage_max)) continue;
        if (m < *len) fill_cap(out + 72 * m, k, value);
        m++;
    }
    int small = m > *len;
    *len = (uint16_t)(small ? *len : m);
    RET(c, !m ? HIDP_NO_USAGE : small ? HIDP_SMALL : HIDP_OK);
}
static void h_HidP_GetButtonCaps(y0_ctx* c) { caps_api(c, 0, 0); }
static void h_HidP_GetValueCaps(y0_ctx* c) { caps_api(c, 1, 0); }
static void h_HidP_GetSpecificButtonCaps(y0_ctx* c) { caps_api(c, 0, 1); }
static void h_HidP_GetSpecificValueCaps(y0_ctx* c) { caps_api(c, 1, 1); }

static void h_HidP_MaxUsageListLength(y0_ctx* c) {
    const pp_t* p = PP(c->r8);
    if (!p || c->rcx > 2) { RET(c, 0); return; }
    cap all[512];
    int n = caps_of(p, (int)c->rcx, 1, all, 512);
    uint32_t total = 0;
    for (int i = 0; i < n && i < 512; i++)
        if (!(uint16_t)c->rdx || all[i].page == (uint16_t)c->rdx) total += all[i].f->array ? all[i].report_count : (uint32_t)(all[i].usage_max - all[i].usage_min + 1);
    RET(c, total);
}

static int report_check(y0_ctx* c, const pp_t* p, uint32_t kind, const uint8_t* r, uint32_t rlen) {
    if (!p) { RET(c, HIDP_BAD_PP); return 0; }
    if (kind > 2) { RET(c, HIDP_BAD_TYPE); return 0; }
    if (!r || rlen != p->len[kind]) { RET(c, HIDP_BAD_LEN); return 0; }
    return 1;
}
static void h_HidP_GetUsages(y0_ctx* c) {
    uint32_t kind = (uint32_t)c->rcx;
    uint16_t page = (uint16_t)c->rdx, link = (uint16_t)c->r8;
    uint16_t* list = (uint16_t*)c->r9;
    uint32_t* len = (uint32_t*)ARG(c, 4);
    const pp_t* p = PP(ARG(c, 5));
    const uint8_t* r = (const uint8_t*)ARG(c, 6);
    uint32_t rlen = (uint32_t)ARG(c, 7);
    if (!report_check(c, p, kind, r, rlen)) return;
    cap all[512];
    int n = caps_of(p, (int)kind, 1, all, 512), found = 0, idmatch = 0;
    uint32_t m = 0, cap_len = *len;
    for (int i = 0; i < n && i < 512; i++) {
        const cap* k = &all[i];
        if (k->page != page || (link && k->link != link)) continue;
        found = 1;
        if (k->rid != r[0]) continue;
        idmatch = 1;
        const fld* f = k->f;
        if (f->array) {
            for (int e = 0; e < f->count; e++) {
                int32_t v = (int32_t)get_bits(r, f->pos + (uint32_t)e * f->bits, f->bits);
                if (v < f->lmin || v > f->lmax) continue;
                uint16_t u = f->is_range ? (uint16_t)(f->umin + (v - f->lmin)) : (v - f->lmin < f->nusage ? f->usage[v - f->lmin] : 0);
                if (!u) continue;
                if (m < cap_len) list[m] = u;
                m++;
            }
        } else if (f->is_range) {
            for (uint32_t u = f->umin; u <= f->umax; u++)
                if (get_bits(r, f->pos + (u - f->umin), 1)) { if (m < cap_len) list[m] = (uint16_t)u; m++; }
        } else if (get_bits(r, f->pos + k->elem, 1)) {
            if (m < cap_len) list[m] = k->usage_min;
            m++;
        }
    }
    *len = m;
    RET(c, !found ? HIDP_NO_USAGE : !idmatch ? HIDP_BAD_ID : m > cap_len ? HIDP_SMALL : HIDP_OK);
}

static const cap* find_value(const pp_t* p, int kind, uint16_t page, uint16_t link, uint16_t usage, cap* all, int* pn, uint32_t* elem) {
    int n = caps_of(p, kind, 0, all, 512);
    *pn = n;
    for (int i = 0; i < n && i < 512; i++) {
        const cap* k = &all[i];
        if (k->page != page || (link && k->link != link) || usage < k->usage_min || usage > k->usage_max) continue;
        *elem = k->is_range ? (uint32_t)(usage - k->usage_min) : k->elem;
        return k;
    }
    return NULL;
}
static void value_api(y0_ctx* c, int set, int scaled) {
    uint32_t kind = (uint32_t)c->rcx;
    uint16_t page = (uint16_t)c->rdx, link = (uint16_t)c->r8, usage = (uint16_t)c->r9;
    uint64_t val = ARG(c, 4);
    const pp_t* p = PP(ARG(c, 5));
    uint8_t* r = (uint8_t*)ARG(c, 6);
    uint32_t rlen = (uint32_t)ARG(c, 7);
    if (!report_check(c, p, kind, r, rlen)) return;
    cap all[512];
    int n;
    uint32_t elem = 0;
    const cap* k = find_value(p, (int)kind, page, link, usage, all, &n, &elem);
    if (!k) { RET(c, HIDP_NO_USAGE); return; }
    if (k->rid != r[0]) { RET(c, HIDP_BAD_ID); return; }
    const fld* f = k->f;
    uint32_t pos = f->pos + elem * f->bits;
    if (set) {
        uint32_t raw = (uint32_t)val;
        if (scaled) {
            int32_t s = (int32_t)val;
            if (f->pmin == f->pmax || f->lmin >= f->lmax) { RET(c, HIDP_BAD_LOGPHY); return; }
            if (s < f->pmin || s > f->pmax) { RET(c, HIDP_RANGE); return; }
            raw = (uint32_t)(f->lmin + (int64_t)(s - f->pmin) * (f->lmax - f->lmin) / (f->pmax - f->pmin));
        }
        put_bits(r, pos, f->bits, raw);
        RET(c, HIDP_OK);
        return;
    }
    uint32_t raw = get_bits(r, pos, f->bits);
    if (!scaled) { *(uint32_t*)val = raw; RET(c, HIDP_OK); return; }
    int32_t s = (int32_t)raw;
    if (f->lmin < 0 && f->bits < 32 && (raw >> (f->bits - 1) & 1)) s = (int32_t)(raw | (~0u << f->bits));
    if (f->lmin >= f->lmax) { RET(c, HIDP_BAD_LOGPHY); return; }
    if (s < f->lmin || s > f->lmax) { RET(c, (f->flags >> 6) & 1 ? HIDP_NULL : HIDP_RANGE); return; }
    if (f->pmin == 0 && f->pmax == 0) { *(int32_t*)val = s; RET(c, HIDP_OK); return; }
    *(int32_t*)val = (int32_t)(f->pmin + (int64_t)(s - f->lmin) * (f->pmax - f->pmin) / (f->lmax - f->lmin));
    RET(c, HIDP_OK);
}
static void h_HidP_GetUsageValue(y0_ctx* c) { value_api(c, 0, 0); }
static void h_HidP_GetScaledUsageValue(y0_ctx* c) { value_api(c, 0, 1); }
static void h_HidP_SetUsageValue(y0_ctx* c) { value_api(c, 1, 0); }
static void h_HidP_SetScaledUsageValue(y0_ctx* c) { value_api(c, 1, 1); }
static void h_HidP_SetUsages(y0_ctx* c) {
    uint32_t kind = (uint32_t)c->rcx;
    uint16_t page = (uint16_t)c->rdx, link = (uint16_t)c->r8;
    const uint16_t* list = (const uint16_t*)c->r9;
    uint32_t* len = (uint32_t*)ARG(c, 4);
    const pp_t* p = PP(ARG(c, 5));
    uint8_t* r = (uint8_t*)ARG(c, 6);
    if (!report_check(c, p, kind, r, (uint32_t)ARG(c, 7))) return;
    cap all[512];
    int n = caps_of(p, (int)kind, 1, all, 512);
    for (uint32_t j = 0; j < *len; j++) {
        int done = 0;
        for (int i = 0; i < n && i < 512 && !done; i++) {
            const cap* k = &all[i];
            if (k->page != page || (link && k->link != link) || list[j] < k->usage_min || list[j] > k->usage_max || k->rid != r[0]) continue;
            if (!k->f->array) { put_bits(r, k->f->pos + (k->is_range ? (uint32_t)(list[j] - k->usage_min) : k->elem), 1, 1); done = 1; }
        }
        if (!done) { *len = j; RET(c, HIDP_NO_USAGE); return; }
    }
    RET(c, HIDP_OK);
}
static void h_HidP_InitializeReportForID(y0_ctx* c) {
    uint32_t kind = (uint32_t)c->rcx;
    uint8_t rid = (uint8_t)c->rdx;
    const pp_t* p = PP(c->r8);
    uint8_t* r = (uint8_t*)c->r9;
    if (!report_check(c, p, kind, r, (uint32_t)ARG(c, 4))) return;
    int ok = 0;
    for (int i = 0; i < p->nf; i++) ok |= p->f[i].kind == kind && p->f[i].rid == rid;
    if (!ok) { RET(c, HIDP_NO_REPORT); return; }
    memset(r, 0, p->len[kind]);
    r[0] = rid;
    RET(c, HIDP_OK);
}
static void h_HidP_GetLinkCollectionNodes(y0_ctx* c) {
    uint8_t* out = (uint8_t*)c->rcx;
    uint32_t* len = (uint32_t*)c->rdx;
    const pp_t* p = PP(c->r8);
    if (!p) { RET(c, HIDP_BAD_PP); return; }
    uint32_t cap_len = *len;
    *len = (uint32_t)p->nl;
    if (cap_len < (uint32_t)p->nl) { RET(c, HIDP_SMALL); return; }
    for (int i = 0; i < p->nl; i++) {
        uint8_t* o = out + 24 * i;
        memset(o, 0, 24);
        const lnode* l = &p->l[i];
        uint16_t* w = (uint16_t*)o;
        w[0] = l->usage; w[1] = l->page; w[2] = l->parent; w[3] = l->nchild; w[4] = l->next; w[5] = l->first;
        o[12] = l->type;
    }
    RET(c, HIDP_OK);
}

typedef struct hdev {
    struct hdev* next;
    IOHIDDeviceRef ref;
    uint16_t vid, pid, ver;
    uint32_t loc;
    char path[160];
    uint16_t wpath[160];
    pp_t* pp;
    int has_ids;
} hdev;
static hdev* devs;
static pthread_mutex_t devs_lk = PTHREAD_MUTEX_INITIALIZER;
static IOHIDManagerRef mgr;
static CFRunLoopRef hid_loop;
static pthread_once_t mgr_once = PTHREAD_ONCE_INIT;

static int32_t num_prop(IOHIDDeviceRef d, CFStringRef k) {
    CFTypeRef v = IOHIDDeviceGetProperty(d, k);
    int32_t n = 0;
    if (v && CFGetTypeID(v) == CFNumberGetTypeID()) CFNumberGetValue(v, kCFNumberSInt32Type, &n);
    return n;
}
static void added(void* ctx, IOReturn r, void* sender, IOHIDDeviceRef d) {
    pthread_mutex_lock(&devs_lk);
    for (hdev* h = devs; h; h = h->next) if (h->ref == d) { pthread_mutex_unlock(&devs_lk); return; }
    hdev* h = calloc(1, sizeof *h);
    h->ref = (IOHIDDeviceRef)CFRetain(d);
    h->vid = (uint16_t)num_prop(d, CFSTR(kIOHIDVendorIDKey));
    h->pid = (uint16_t)num_prop(d, CFSTR(kIOHIDProductIDKey));
    h->ver = (uint16_t)num_prop(d, CFSTR(kIOHIDVersionNumberKey));
    h->loc = (uint32_t)num_prop(d, CFSTR(kIOHIDLocationIDKey));
    snprintf(h->path, sizeof h->path, "\\\\?\\hid#vid_%04x&pid_%04x#7&%08x&0&0000#{4d1e55b2-f16f-11cf-88cb-001111000030}", h->vid, h->pid, h->loc);
    for (size_t i = 0; i < sizeof h->path && h->path[i]; i++) h->wpath[i] = (uint8_t)h->path[i];
    h->pp = calloc(1, sizeof *h->pp);
    CFTypeRef desc = IOHIDDeviceGetProperty(d, CFSTR(kIOHIDReportDescriptorKey));
    if (desc && CFGetTypeID(desc) == CFDataGetTypeID()) {
        const uint8_t* b = CFDataGetBytePtr(desc);
        y0_hid_parse(b, (size_t)CFDataGetLength(desc), h->pp);
        for (int i = 0; i < h->pp->nf; i++) h->has_ids |= h->pp->f[i].rid != 0;
    } else y0_hid_parse(NULL, 0, h->pp);
    hdev** t = &devs;
    while (*t) t = &(*t)->next;
    *t = h;
    pthread_mutex_unlock(&devs_lk);
}
static void removed(void* ctx, IOReturn r, void* sender, IOHIDDeviceRef d) {
    pthread_mutex_lock(&devs_lk);
    for (hdev* h = devs; h; h = h->next) if (h->ref == d) h->ref = NULL;
    pthread_mutex_unlock(&devs_lk);
}
static void* loop_main(void* arg) {
    hid_loop = CFRunLoopGetCurrent();
    mgr = IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDOptionsTypeNone);
    int usages[3] = { 4, 5, 8 };
    CFMutableArrayRef arr = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    for (int i = 0; i < 3; i++) {
        int page = 1;
        CFNumberRef p = CFNumberCreate(NULL, kCFNumberIntType, &page), u = CFNumberCreate(NULL, kCFNumberIntType, &usages[i]);
        const void* k[2] = { CFSTR(kIOHIDDeviceUsagePageKey), CFSTR(kIOHIDDeviceUsageKey) };
        const void* v[2] = { p, u };
        CFDictionaryRef dct = CFDictionaryCreate(NULL, k, v, 2, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        CFArrayAppendValue(arr, dct);
        CFRelease(dct); CFRelease(p); CFRelease(u);
    }
    IOHIDManagerSetDeviceMatchingMultiple(mgr, arr);
    CFRelease(arr);
    IOHIDManagerRegisterDeviceMatchingCallback(mgr, added, NULL);
    IOHIDManagerRegisterDeviceRemovalCallback(mgr, removed, NULL);
    IOHIDManagerScheduleWithRunLoop(mgr, hid_loop, kCFRunLoopDefaultMode);
    IOHIDManagerOpen(mgr, kIOHIDOptionsTypeNone);
    CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.2, false);
    pthread_mutex_t* m = arg;
    pthread_mutex_unlock(m);
    CFRunLoopRun();
    return NULL;
}
static void mgr_start(void) {
    static pthread_mutex_t ready = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&ready);
    pthread_t t;
    pthread_create(&t, NULL, loop_main, &ready);
    pthread_detach(t);
    pthread_mutex_lock(&ready);
    pthread_mutex_unlock(&ready);
}
static int snapshot(hdev** out, int max) {
    pthread_once(&mgr_once, mgr_start);
    int n = 0;
    pthread_mutex_lock(&devs_lk);
    for (hdev* h = devs; h; h = h->next) if (h->ref && n < max) out[n++] = h;
    pthread_mutex_unlock(&devs_lk);
    return n;
}

typedef struct { uint8_t* data[32]; int head, count, max; uint8_t* rbuf; uint32_t rlen; uint64_t ov; uint32_t* got; int pending; } rq;
typedef struct { hdev* d; pthread_mutex_t m; pthread_cond_t cv; rq q; uint8_t in[1024]; int opened; } hhandle;
static const k32_devops hid_ops;

static hhandle* HH(uint64_t h) {
    hobj* o = h >= 0xfffffffffffffff4ull ? NULL : k32_hget(h);
    return o && o->type == H_DEVICE && o->ops == &hid_ops ? o->data : NULL;
}

static void deliver(hhandle* hh, const uint8_t* rep, uint32_t n) {
    uint32_t len = hh->d->pp->len[0];
    if (!len) return;
    uint8_t* buf = calloc(1, len);
    if (hh->d->has_ids) memcpy(buf, rep, n < len ? n : len);
    else memcpy(buf + 1, rep, n < len - 1 ? n : len - 1);
    pthread_mutex_lock(&hh->m);
    if (hh->q.pending) {
        memcpy(hh->q.rbuf, buf, len);
        hh->q.pending = 0;
        uint64_t ov = hh->q.ov;
        free(buf);
        pthread_mutex_unlock(&hh->m);
        k32_ov_complete(NULL, ov, len, 0);
        return;
    }
    if (hh->q.count == hh->q.max) { free(hh->q.data[hh->q.head]); hh->q.head = (hh->q.head + 1) % 32; hh->q.count--; }
    hh->q.data[(hh->q.head + hh->q.count++) % 32] = buf;
    pthread_cond_broadcast(&hh->cv);
    pthread_mutex_unlock(&hh->m);
}
static void input_cb(void* ctx, IOReturn r, void* sender, IOHIDReportType type, uint32_t id, uint8_t* rep, CFIndex n) { deliver(ctx, rep, (uint32_t)n); }

static int hid_read(hobj* o, void* buf, uint32_t n, uint32_t* got, uint64_t ov) {
    hhandle* hh = o->data;
    uint32_t len = hh->d->pp->len[0];
    if (!(o->access & 0x80000000u) && !(o->access & 1)) { SETERR(5); return 0; }
    if (!len || n < len) { SETERR(1784); return 0; }
    pthread_mutex_lock(&hh->m);
    for (;;) {
        if (hh->q.count) {
            uint8_t* r = hh->q.data[hh->q.head];
            hh->q.head = (hh->q.head + 1) % 32;
            hh->q.count--;
            pthread_mutex_unlock(&hh->m);
            memcpy(buf, r, len);
            free(r);
            if (got) *got = len;
            if (ov) k32_ov_complete(o, ov, len, 0);
            return 1;
        }
        if (ov && o->async) {
            hh->q.pending = 1;
            hh->q.rbuf = buf;
            hh->q.ov = ov;
            *(uint64_t*)ov = 0x103;
            *(uint64_t*)(ov + 8) = 0;
            uint64_t ev = *(uint64_t*)(ov + 24) & ~1ull;
            hobj* e = ev ? k32_hget(ev) : NULL;
            if (e && e->type == H_EVENT) { pthread_mutex_lock(&k32_dlk); e->signaled = 0; pthread_mutex_unlock(&k32_dlk); }
            pthread_mutex_unlock(&hh->m);
            SETERR(997);
            return 0;
        }
        pthread_cond_wait(&hh->cv, &hh->m);
    }
}
static int hid_write(hobj* o, const void* buf, uint32_t n, uint32_t* put, uint64_t ov) {
    hhandle* hh = o->data;
    uint32_t len = hh->d->pp->len[1];
    if (!(o->access & 0x40000000u) && !(o->access & 2)) { SETERR(5); return 0; }
    if (!len || n < len) { SETERR(1784); return 0; }
    const uint8_t* b = buf;
    IOReturn r = hh->d->ref ? IOHIDDeviceSetReport(hh->d->ref, kIOHIDReportTypeOutput, b[0], b[0] ? b : b + 1, b[0] ? len : len - 1) : kIOReturnNoDevice;
    if (r != kIOReturnSuccess) { SETERR(r == kIOReturnNoDevice ? 1167 : 31); return 0; }
    if (put) *put = len;
    if (ov) k32_ov_complete(o, ov, len, 0);
    return 1;
}
static void hid_cancel(hobj* o) {
    hhandle* hh = o->data;
    pthread_mutex_lock(&hh->m);
    uint64_t ov = hh->q.pending ? hh->q.ov : 0;
    hh->q.pending = 0;
    pthread_mutex_unlock(&hh->m);
    if (ov) k32_ov_complete(NULL, ov, 0, 0xC0000120u);
}
static void hid_close(hobj* o) {
    hhandle* hh = o->data;
    if (!hh) return;
    hid_cancel(o);
    if (hh->opened && hh->d->ref) {
        IOHIDDeviceRegisterInputReportCallback(hh->d->ref, hh->in, sizeof hh->in, NULL, NULL);
        IOHIDDeviceClose(hh->d->ref, kIOHIDOptionsTypeNone);
    }
    for (int i = 0; i < hh->q.count; i++) free(hh->q.data[(hh->q.head + i) % 32]);
    o->data = NULL;
    free(hh);
}
static const k32_devops hid_ops = { hid_read, hid_write, hid_cancel, hid_close };

static void open_on_loop(void* p) {
    hhandle* hh = p;
    if (IOHIDDeviceOpen(hh->d->ref, kIOHIDOptionsTypeNone) == kIOReturnSuccess) {
        hh->opened = 1;
        IOHIDDeviceRegisterInputReportCallback(hh->d->ref, hh->in, sizeof hh->in, input_cb, hh);
        IOHIDDeviceScheduleWithRunLoop(hh->d->ref, hid_loop, kCFRunLoopDefaultMode);
    }
}
static uint64_t hid_open(const char* path, uint32_t access, uint32_t share, uint32_t flags) {
    if (strncasecmp(path + 4, "hid#", 4)) return 0;
    hdev* list[64];
    int n = snapshot(list, 64);
    hdev* d = NULL;
    for (int i = 0; i < n; i++) if (!strcasecmp(list[i]->path, path)) d = list[i];
    if (!d) { SETERR(2); return (uint64_t)-1; }
    hhandle* hh = calloc(1, sizeof *hh);
    hh->d = d;
    hh->q.max = 32;
    pthread_mutex_init(&hh->m, NULL);
    pthread_cond_init(&hh->cv, NULL);
    if (access & 0xC0000003u) {
        dispatch_semaphore_t s = dispatch_semaphore_create(0);
        CFRunLoopPerformBlock(hid_loop, kCFRunLoopDefaultMode, ^{ open_on_loop(hh); dispatch_semaphore_signal(s); });
        CFRunLoopWakeUp(hid_loop);
        dispatch_semaphore_wait(s, DISPATCH_TIME_FOREVER);
    }
    hobj* o = k32_obj_new(H_DEVICE);
    o->fd = -1;
    o->ops = &hid_ops;
    o->data = hh;
    o->access = access;
    o->share = share;
    o->async = (flags & 0x40000000u) != 0;
    SETERR(0);
    return k32_handle_add(o);
}

static void h_HidD_GetHidGuid(y0_ctx* c) { if (c->rcx) memcpy((void*)c->rcx, GUID_HID_IF, 16); }
static void h_HidD_GetAttributes(y0_ctx* c) {
    hhandle* hh = HH(c->rcx);
    uint8_t* a = (uint8_t*)c->rdx;
    if (!hh) { SETERR(6); RET(c, 0); return; }
    *(uint32_t*)a = 12;
    *(uint16_t*)(a + 4) = hh->d->vid;
    *(uint16_t*)(a + 6) = hh->d->pid;
    *(uint16_t*)(a + 8) = hh->d->ver;
    RET(c, 1);
}
static void h_HidD_GetPreparsedData(y0_ctx* c) {
    hhandle* hh = HH(c->rcx);
    if (!hh) { SETERR(6); RET(c, 0); return; }
    pp_t* p = malloc(sizeof *p);
    memcpy(p, hh->d->pp, sizeof *p);
    *(uint64_t*)c->rdx = (uint64_t)p;
    RET(c, 1);
}
static void h_HidD_FreePreparsedData(y0_ctx* c) {
    pp_t* p = (pp_t*)c->rcx;
    if (!PP(c->rcx)) { RET(c, 0); return; }
    memset(p->magic, 0, 8);
    free(p);
    RET(c, 1);
}
static void string_prop(y0_ctx* c, CFStringRef key) {
    hhandle* hh = HH(c->rcx);
    uint16_t* out = (uint16_t*)c->rdx;
    uint32_t bytes = (uint32_t)c->r8;
    if (!hh) { SETERR(6); RET(c, 0); return; }
    CFTypeRef v = hh->d->ref ? IOHIDDeviceGetProperty(hh->d->ref, key) : NULL;
    if (!v || CFGetTypeID(v) != CFStringGetTypeID()) { SETERR(1); RET(c, 0); return; }
    CFIndex n = CFStringGetLength(v);
    if ((uint32_t)(n + 1) * 2 > bytes) { SETERR(87); RET(c, 0); return; }
    CFStringGetCharacters(v, CFRangeMake(0, n), out);
    out[n] = 0;
    RET(c, 1);
}
static void h_HidD_GetProductString(y0_ctx* c) { string_prop(c, CFSTR(kIOHIDProductKey)); }
static void h_HidD_GetManufacturerString(y0_ctx* c) { string_prop(c, CFSTR(kIOHIDManufacturerKey)); }
static void h_HidD_GetSerialNumberString(y0_ctx* c) { string_prop(c, CFSTR(kIOHIDSerialNumberKey)); }
static void h_HidD_GetIndexedString(y0_ctx* c) { SETERR(1); RET(c, 0); }
static void h_HidD_GetPhysicalDescriptor(y0_ctx* c) { SETERR(1); RET(c, 0); }
static void report_io(y0_ctx* c, IOHIDReportType type, int set, int kind) {
    hhandle* hh = HH(c->rcx);
    uint8_t* b = (uint8_t*)c->rdx;
    uint32_t n = (uint32_t)c->r8;
    if (!hh) { SETERR(6); RET(c, 0); return; }
    if (!b || !n || n < hh->d->pp->len[kind]) { SETERR(87); RET(c, 0); return; }
    if (!hh->d->ref) { SETERR(1167); RET(c, 0); return; }
    CFIndex len = n - (b[0] ? 0 : 1);
    uint8_t* data = b[0] ? b : b + 1;
    IOReturn r = set ? IOHIDDeviceSetReport(hh->d->ref, type, b[0], data, len) : IOHIDDeviceGetReport(hh->d->ref, type, b[0], data, &len);
    if (r != kIOReturnSuccess) { SETERR(31); RET(c, 0); return; }
    RET(c, 1);
}
static void h_HidD_GetFeature(y0_ctx* c) { report_io(c, kIOHIDReportTypeFeature, 0, 2); }
static void h_HidD_SetFeature(y0_ctx* c) { report_io(c, kIOHIDReportTypeFeature, 1, 2); }
static void h_HidD_GetInputReport(y0_ctx* c) { report_io(c, kIOHIDReportTypeInput, 0, 0); }
static void h_HidD_SetOutputReport(y0_ctx* c) { report_io(c, kIOHIDReportTypeOutput, 1, 1); }
static void h_HidD_SetNumInputBuffers(y0_ctx* c) {
    hhandle* hh = HH(c->rcx);
    uint32_t n = (uint32_t)c->rdx;
    if (!hh) { SETERR(6); RET(c, 0); return; }
    if (n < 2 || n > 512) { SETERR(87); RET(c, 0); return; }
    hh->q.max = n > 32 ? 32 : (int)n;
    RET(c, 1);
}
static void h_HidD_GetNumInputBuffers(y0_ctx* c) {
    hhandle* hh = HH(c->rcx);
    if (!hh) { SETERR(6); RET(c, 0); return; }
    *(uint32_t*)c->rdx = (uint32_t)hh->q.max;
    RET(c, 1);
}
static void h_HidD_FlushQueue(y0_ctx* c) {
    hhandle* hh = HH(c->rcx);
    if (!hh) { SETERR(6); RET(c, 0); return; }
    pthread_mutex_lock(&hh->m);
    for (int i = 0; i < hh->q.count; i++) free(hh->q.data[(hh->q.head + i) % 32]);
    hh->q.count = 0;
    pthread_mutex_unlock(&hh->m);
    RET(c, 1);
}

typedef struct { char magic[4]; int n, iface; hdev* d[64]; } devset;
static devset* DS(uint64_t v) { devset* s = (devset*)v; return v && v != (uint64_t)-1 && !memcmp(s->magic, "DSET", 4) ? s : NULL; }
static void classdevs(y0_ctx* c) {
    const uint8_t* g = (const uint8_t*)c->rcx;
    uint32_t flags = (uint32_t)ARG(c, 3);
    devset* s = calloc(1, sizeof *s);
    memcpy(s->magic, "DSET", 4);
    s->iface = (flags & 0x10) != 0;
    int all = (flags & 4) != 0;
    int match = all || (g && !memcmp(g, s->iface ? GUID_HID_IF : GUID_HID_CLASS, 16));
    if (!g && !all) { free(s); SETERR(87); RET(c, -1); return; }
    if (match) s->n = snapshot(s->d, 64);
    SETERR(0);
    RET(c, s);
}
static void h_SetupDiGetClassDevsW(y0_ctx* c) { classdevs(c); }
static void h_SetupDiGetClassDevsA(y0_ctx* c) { classdevs(c); }
static void h_SetupDiGetClassDevsExW(y0_ctx* c) { classdevs(c); }
static void h_SetupDiDestroyDeviceInfoList(y0_ctx* c) {
    devset* s = DS(c->rcx);
    if (!s) { SETERR(6); RET(c, 0); return; }
    memset(s->magic, 0, 4);
    free(s);
    RET(c, 1);
}
static int devinfo_out(uint8_t* di, int i) {
    if (!di) return 1;
    if (*(uint32_t*)di != 32) { SETERR(1784); return 0; }
    memcpy(di + 4, GUID_HID_CLASS, 16);
    *(uint32_t*)(di + 20) = (uint32_t)i + 1;
    return 1;
}
static int devinfo_index(devset* s, const uint8_t* di) {
    if (!di || *(const uint32_t*)di != 32) { SETERR(1784); return -1; }
    int i = (int)*(const uint32_t*)(di + 20) - 1;
    if (i < 0 || i >= s->n) { SETERR(87); return -1; }
    return i;
}
static void h_SetupDiEnumDeviceInterfaces(y0_ctx* c) {
    devset* s = DS(c->rcx);
    const uint8_t* g = (const uint8_t*)c->r8;
    uint32_t idx = (uint32_t)c->r9;
    uint8_t* out = (uint8_t*)ARG(c, 4);
    if (!s) { SETERR(6); RET(c, 0); return; }
    if (!out || *(uint32_t*)out != 32) { SETERR(1784); RET(c, 0); return; }
    if (!g || memcmp(g, GUID_HID_IF, 16) || idx >= (uint32_t)s->n) { SETERR(259); RET(c, 0); return; }
    memcpy(out + 4, GUID_HID_IF, 16);
    *(uint32_t*)(out + 20) = 1;
    *(uint64_t*)(out + 24) = idx + 1;
    RET(c, 1);
}
static void iface_detail(y0_ctx* c, int wide) {
    devset* s = DS(c->rcx);
    const uint8_t* ifd = (const uint8_t*)c->rdx;
    uint8_t* det = (uint8_t*)c->r8;
    uint32_t size = (uint32_t)c->r9;
    uint32_t* req = (uint32_t*)ARG(c, 4);
    uint8_t* di = (uint8_t*)ARG(c, 5);
    if (!s) { SETERR(6); RET(c, 0); return; }
    if (!ifd || *(const uint32_t*)ifd != 32) { SETERR(1784); RET(c, 0); return; }
    int i = (int)*(const uint64_t*)(ifd + 24) - 1;
    if (i < 0 || i >= s->n) { SETERR(87); RET(c, 0); return; }
    size_t plen = strlen(s->d[i]->path);
    uint32_t need = 4 + (uint32_t)(plen + 1) * (wide ? 2 : 1);
    if (req) *req = need;
    if (!det) { if (size) { SETERR(1784); RET(c, 0); return; } SETERR(122); RET(c, 0); return; }
    if (*(uint32_t*)det != (wide ? 8u : 8u)) { SETERR(1784); RET(c, 0); return; }
    if (size < need) { SETERR(122); RET(c, 0); return; }
    if (wide) memcpy(det + 4, s->d[i]->wpath, (plen + 1) * 2);
    else memcpy(det + 4, s->d[i]->path, plen + 1);
    if (!devinfo_out(di, i)) { RET(c, 0); return; }
    RET(c, 1);
}
static void h_SetupDiGetDeviceInterfaceDetailW(y0_ctx* c) { iface_detail(c, 1); }
static void h_SetupDiGetDeviceInterfaceDetailA(y0_ctx* c) { iface_detail(c, 0); }
static void h_SetupDiEnumDeviceInfo(y0_ctx* c) {
    devset* s = DS(c->rcx);
    uint32_t idx = (uint32_t)c->rdx;
    uint8_t* di = (uint8_t*)c->r8;
    if (!s) { SETERR(6); RET(c, 0); return; }
    if (!di || *(uint32_t*)di != 32) { SETERR(1784); RET(c, 0); return; }
    if (idx >= (uint32_t)s->n) { SETERR(259); RET(c, 0); return; }
    devinfo_out(di, (int)idx);
    RET(c, 1);
}
static size_t instance_id(hdev* d, char* out, size_t cap) {
    return (size_t)snprintf(out, cap, "HID\\VID_%04X&PID_%04X\\7&%08X&0&0000", d->vid, d->pid, d->loc);
}
static int reg_prop(hdev* d, uint32_t prop, char* out, size_t cap, uint32_t* type) {
    size_t n = 0;
    *type = 1;
    switch (prop) {
    case 0: n = (size_t)snprintf(out, cap, "HID-compliant game controller") + 1; break;
    case 1:
        *type = 7;
        n = (size_t)snprintf(out, cap, "HID\\VID_%04X&PID_%04X&REV_%04X", d->vid, d->pid, d->ver) + 1;
        n += (size_t)snprintf(out + n, cap > n ? cap - n : 0, "HID\\VID_%04X&PID_%04X", d->vid, d->pid) + 1;
        n += (size_t)snprintf(out + n, cap > n ? cap - n : 0, "HID_DEVICE_UP:%04X_U:%04X", d->pp->page, d->pp->usage) + 1;
        n += (size_t)snprintf(out + n, cap > n ? cap - n : 0, "HID_DEVICE_SYSTEM_GAME") + 1;
        n += (size_t)snprintf(out + n, cap > n ? cap - n : 0, "HID_DEVICE") + 1;
        if (n < cap) out[n] = 0;
        n++;
        break;
    case 7: n = (size_t)snprintf(out, cap, "HIDClass") + 1; break;
    case 8: n = (size_t)snprintf(out, cap, "{745a17a0-74d3-11d0-b6fe-00a0c90f57da}") + 1; break;
    case 0xb: n = (size_t)snprintf(out, cap, "(Standard system devices)") + 1; break;
    case 0x16: n = (size_t)snprintf(out, cap, "HID") + 1; break;
    default: return -1;
    }
    return (int)n;
}
static void regprop_api(y0_ctx* c, int wide) {
    devset* s = DS(c->rcx);
    uint32_t prop = (uint32_t)c->r8;
    uint32_t* type = (uint32_t*)c->r9;
    uint8_t* buf = (uint8_t*)ARG(c, 4);
    uint32_t size = (uint32_t)ARG(c, 5);
    uint32_t* req = (uint32_t*)ARG(c, 6);
    if (!s) { SETERR(6); RET(c, 0); return; }
    int i = devinfo_index(s, (const uint8_t*)c->rdx);
    if (i < 0) { RET(c, 0); return; }
    char tmp[1024];
    uint32_t t;
    int n = reg_prop(s->d[i], prop, tmp, sizeof tmp, &t);
    if (n < 0) { SETERR(13); RET(c, 0); return; }
    uint32_t bytes = (uint32_t)n * (wide ? 2 : 1);
    if (type) *type = t;
    if (req) *req = bytes;
    if (!buf || size < bytes) { SETERR(122); RET(c, 0); return; }
    for (int k = 0; k < n; k++) { if (wide) ((uint16_t*)buf)[k] = (uint8_t)tmp[k]; else buf[k] = (uint8_t)tmp[k]; }
    RET(c, 1);
}
static void h_SetupDiGetDeviceRegistryPropertyW(y0_ctx* c) { regprop_api(c, 1); }
static void h_SetupDiGetDeviceRegistryPropertyA(y0_ctx* c) { regprop_api(c, 0); }
static void instid_api(y0_ctx* c, int wide) {
    devset* s = DS(c->rcx);
    uint8_t* buf = (uint8_t*)c->r8;
    uint32_t cap = (uint32_t)c->r9;
    uint32_t* req = (uint32_t*)ARG(c, 4);
    if (!s) { SETERR(6); RET(c, 0); return; }
    int i = devinfo_index(s, (const uint8_t*)c->rdx);
    if (i < 0) { RET(c, 0); return; }
    char tmp[128];
    size_t n = instance_id(s->d[i], tmp, sizeof tmp) + 1;
    if (req) *req = (uint32_t)n;
    if (!buf || cap < n) { SETERR(122); RET(c, 0); return; }
    for (size_t k = 0; k < n; k++) { if (wide) ((uint16_t*)buf)[k] = (uint8_t)tmp[k]; else buf[k] = (uint8_t)tmp[k]; }
    RET(c, 1);
}
static void h_SetupDiGetDeviceInstanceIdW(y0_ctx* c) { instid_api(c, 1); }
static void h_SetupDiGetDeviceInstanceIdA(y0_ctx* c) { instid_api(c, 0); }
static void h_SetupDiGetDevicePropertyW(y0_ctx* c) { SETERR(1168); RET(c, 0); }
static void h_SetupDiOpenDevRegKey(y0_ctx* c) { SETERR(2); RET(c, -1); }

static hdev* by_devinst(uint32_t inst) {
    hdev* list[64];
    int n = snapshot(list, 64);
    uint32_t i = (inst & 0xffff) - 1;
    return i < (uint32_t)n ? list[i] : NULL;
}
static void h_CM_Get_Parent(y0_ctx* c) {
    hdev* d = by_devinst((uint32_t)c->rdx);
    if (!d || (c->rdx & 0x10000)) { RET(c, 13); return; }
    *(uint32_t*)c->rcx = (uint32_t)c->rdx | 0x10000;
    RET(c, 0);
}
static void h_CM_Get_Child(y0_ctx* c) { RET(c, 13); }
static void h_CM_Get_Sibling(y0_ctx* c) { RET(c, 13); }
static void h_CM_Get_DevNode_Status(y0_ctx* c) {
    if (!by_devinst((uint32_t)c->r8)) { RET(c, 13); return; }
    *(uint32_t*)c->rcx = 0x0180200a;
    *(uint32_t*)c->rdx = 0;
    RET(c, 0);
}
static void devid(y0_ctx* c, int wide) {
    uint32_t inst = (uint32_t)c->rcx;
    uint8_t* buf = (uint8_t*)c->rdx;
    uint32_t cap = (uint32_t)c->r8;
    hdev* d = by_devinst(inst);
    if (!d) { RET(c, 13); return; }
    char tmp[128];
    size_t n = inst & 0x10000 ? (size_t)snprintf(tmp, sizeof tmp, "USB\\VID_%04X&PID_%04X\\%08X", d->vid, d->pid, d->loc) : instance_id(d, tmp, sizeof tmp);
    if (cap < n + 1) { RET(c, 0x1a); return; }
    for (size_t k = 0; k <= n; k++) { if (wide) ((uint16_t*)buf)[k] = (uint8_t)tmp[k]; else buf[k] = (uint8_t)tmp[k]; }
    RET(c, 0);
}
static void h_CM_Get_Device_IDW(y0_ctx* c) { devid(c, 1); }
static void h_CM_Get_Device_IDA(y0_ctx* c) { devid(c, 0); }
static size_t iface_list(const uint8_t* g, uint16_t* out, size_t cap) {
    hdev* list[64];
    int n = g && !memcmp(g, GUID_HID_IF, 16) ? snapshot(list, 64) : 0;
    size_t w = 0;
    for (int i = 0; i < n; i++) {
        for (const uint16_t* p = list[i]->wpath; *p; p++) { if (out && w < cap) out[w] = *p; w++; }
        if (out && w < cap) out[w] = 0;
        w++;
    }
    if (out && w < cap) out[w] = 0;
    return w + 1;
}
static void h_CM_Get_Device_Interface_List_SizeW(y0_ctx* c) {
    if (!c->rcx) { RET(c, 0x1f); return; }
    *(uint32_t*)c->rcx = (uint32_t)iface_list((const uint8_t*)c->rdx, NULL, 0);
    RET(c, 0);
}
static void h_CM_Get_Device_Interface_ListW(y0_ctx* c) {
    uint16_t* buf = (uint16_t*)c->r8;
    uint32_t cap = (uint32_t)c->r9;
    size_t need = iface_list((const uint8_t*)c->rcx, NULL, 0);
    if (!buf || cap < need) { RET(c, 0x1a); return; }
    iface_list((const uint8_t*)c->rcx, buf, cap);
    RET(c, 0);
}

static void setup(void) { k32_device_open = hid_open; }
__attribute__((constructor)) static void hid_init(void) { setup(); }

#define E(d, n) { d, #n, h_##n },
const y0_export y0_hid_exports[] = {
    E("hid", HidD_GetHidGuid) E("hid", HidD_GetAttributes) E("hid", HidD_GetPreparsedData) E("hid", HidD_FreePreparsedData)
    E("hid", HidD_GetProductString) E("hid", HidD_GetManufacturerString) E("hid", HidD_GetSerialNumberString) E("hid", HidD_GetIndexedString)
    E("hid", HidD_GetPhysicalDescriptor) E("hid", HidD_GetFeature) E("hid", HidD_SetFeature) E("hid", HidD_GetInputReport)
    E("hid", HidD_SetOutputReport) E("hid", HidD_SetNumInputBuffers) E("hid", HidD_GetNumInputBuffers) E("hid", HidD_FlushQueue)
    E("hid", HidP_GetCaps) E("hid", HidP_GetButtonCaps) E("hid", HidP_GetValueCaps) E("hid", HidP_GetSpecificButtonCaps)
    E("hid", HidP_GetSpecificValueCaps) E("hid", HidP_MaxUsageListLength) E("hid", HidP_GetUsages) E("hid", HidP_GetUsageValue)
    E("hid", HidP_GetScaledUsageValue) E("hid", HidP_SetUsageValue) E("hid", HidP_SetScaledUsageValue) E("hid", HidP_SetUsages)
    E("hid", HidP_InitializeReportForID) E("hid", HidP_GetLinkCollectionNodes)
    E("setupapi", SetupDiGetClassDevsW) E("setupapi", SetupDiGetClassDevsA) E("setupapi", SetupDiGetClassDevsExW)
    E("setupapi", SetupDiDestroyDeviceInfoList) E("setupapi", SetupDiEnumDeviceInterfaces) E("setupapi", SetupDiGetDeviceInterfaceDetailW)
    E("setupapi", SetupDiGetDeviceInterfaceDetailA) E("setupapi", SetupDiEnumDeviceInfo) E("setupapi", SetupDiGetDeviceRegistryPropertyW)
    E("setupapi", SetupDiGetDeviceRegistryPropertyA) E("setupapi", SetupDiGetDeviceInstanceIdW) E("setupapi", SetupDiGetDeviceInstanceIdA)
    E("setupapi", SetupDiGetDevicePropertyW) E("setupapi", SetupDiOpenDevRegKey)
    E("cfgmgr32", CM_Get_Parent) E("cfgmgr32", CM_Get_Child) E("cfgmgr32", CM_Get_Sibling) E("cfgmgr32", CM_Get_DevNode_Status)
    E("cfgmgr32", CM_Get_Device_IDW) E("cfgmgr32", CM_Get_Device_IDA) E("cfgmgr32", CM_Get_Device_Interface_List_SizeW)
    E("cfgmgr32", CM_Get_Device_Interface_ListW)
    E("setupapi", CM_Get_Parent) E("setupapi", CM_Get_Child) E("setupapi", CM_Get_Sibling) E("setupapi", CM_Get_DevNode_Status)
    E("setupapi", CM_Get_Device_IDW) E("setupapi", CM_Get_Device_IDA) E("setupapi", CM_Get_Device_Interface_List_SizeW) E("setupapi", CM_Get_Device_Interface_ListW)
};
const size_t y0_hid_nexports = sizeof y0_hid_exports / sizeof y0_hid_exports[0];

int y0_selftest_hid(void) {
    static const uint8_t kb[] = { 0x05, 0x01, 0x09, 0x06, 0xa1, 0x01, 0x05, 0x07, 0x19, 0xe0, 0x29, 0xe7, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x08,
                                  0x81, 0x02, 0x95, 0x01, 0x75, 0x08, 0x81, 0x01, 0x95, 0x05, 0x75, 0x01, 0x05, 0x08, 0x19, 0x01, 0x29, 0x05, 0x91, 0x02,
                                  0x95, 0x01, 0x75, 0x03, 0x91, 0x01, 0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x25, 0x65, 0x05, 0x07, 0x19, 0x00, 0x29, 0x65,
                                  0x81, 0x00, 0xc0 };
    static const uint8_t pad[] = { 0x05, 0x01, 0x09, 0x05, 0xa1, 0x01, 0x85, 0x01, 0x05, 0x09, 0x19, 0x01, 0x29, 0x0c, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01,
                                   0x95, 0x0c, 0x81, 0x02, 0x95, 0x04, 0x81, 0x03, 0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x15, 0x81, 0x25, 0x7f, 0x35, 0x00,
                                   0x46, 0xff, 0x00, 0x75, 0x08, 0x95, 0x02, 0x81, 0x02, 0x85, 0x02, 0x06, 0x00, 0xff, 0x09, 0x01, 0x15, 0x00, 0x26, 0xff,
                                   0x00, 0x95, 0x04, 0x91, 0x02, 0xc0 };
    pp_t* p = malloc(sizeof *p);
    int bad = 0;
    y0_ctx c = { 0 };
    uint16_t caps[32];
#define CHECK_EQ(what, got, want) do { if ((long)(got) != (long)(want)) { printf("FAIL %s: %ld want %ld\n", what, (long)(got), (long)(want)); bad++; } } while (0)
    y0_hid_parse(kb, sizeof kb, p);
    c.rcx = (uint64_t)p; c.rdx = (uint64_t)caps;
    h_HidP_GetCaps(&c);
    CHECK_EQ("kb status", c.rax, HIDP_OK);
    CHECK_EQ("kb usage", caps[0], 6); CHECK_EQ("kb page", caps[1], 1);
    CHECK_EQ("kb input len", caps[2], 9); CHECK_EQ("kb output len", caps[3], 2); CHECK_EQ("kb feature len", caps[4], 0);
    CHECK_EQ("kb links", caps[22], 1);
    CHECK_EQ("kb in buttons", caps[23], 2); CHECK_EQ("kb in values", caps[24], 0); CHECK_EQ("kb in indices", caps[25], 110);
    CHECK_EQ("kb out buttons", caps[26], 1); CHECK_EQ("kb out indices", caps[28], 5);
    uint8_t rep[9] = { 0, 0x02, 0, 0x04, 0x1d, 0, 0, 0, 0 };
    uint16_t list[16];
    uint32_t n = 16;
    uint64_t stack[16] = { 0 };
    c.rsp = (uint64_t)stack - 8;
    c.rcx = 0; c.rdx = 7; c.r8 = 0; c.r9 = (uint64_t)list;
    stack[4] = (uint64_t)&n; stack[5] = (uint64_t)p; stack[6] = (uint64_t)rep; stack[7] = 9;
    h_HidP_GetUsages(&c);
    CHECK_EQ("kb usages status", c.rax, HIDP_OK);
    CHECK_EQ("kb usages count", n, 3);
    CHECK_EQ("kb usage 0", list[0], 0xe1); CHECK_EQ("kb usage 1", list[1], 0x04); CHECK_EQ("kb usage 2", list[2], 0x1d);
    y0_hid_parse(pad, sizeof pad, p);
    c.rcx = (uint64_t)p; c.rdx = (uint64_t)caps;
    h_HidP_GetCaps(&c);
    CHECK_EQ("pad usage", caps[0], 5); CHECK_EQ("pad input len", caps[2], 5); CHECK_EQ("pad output len", caps[3], 5);
    CHECK_EQ("pad in buttons", caps[23], 1); CHECK_EQ("pad in values", caps[24], 2); CHECK_EQ("pad in indices", caps[25], 14);
    uint8_t prep[5] = { 1, 0x05, 0x00, 0x81, 0x7f };
    int32_t v = 0;
    c.rcx = 0; c.rdx = 1; c.r8 = 0; c.r9 = 0x30;
    stack[4] = (uint64_t)&v; stack[5] = (uint64_t)p; stack[6] = (uint64_t)prep; stack[7] = 5;
    h_HidP_GetScaledUsageValue(&c);
    CHECK_EQ("pad x status", c.rax, HIDP_OK); CHECK_EQ("pad x scaled", v, 0);
    c.r9 = 0x31;
    h_HidP_GetScaledUsageValue(&c);
    CHECK_EQ("pad y scaled", v, 255);
    uint32_t raw = 0;
    c.r9 = 0x30; stack[4] = (uint64_t)&raw;
    h_HidP_GetUsageValue(&c);
    CHECK_EQ("pad x raw", raw, 0x81);
    prep[0] = 2;
    h_HidP_GetUsageValue(&c);
    CHECK_EQ("pad wrong id", c.rax, HIDP_BAD_ID);
    prep[0] = 1;
    n = 16; c.rdx = 9; c.r9 = (uint64_t)list; stack[4] = (uint64_t)&n;
    h_HidP_GetUsages(&c);
    CHECK_EQ("pad buttons", n, 2); CHECK_EQ("pad button a", list[0], 1); CHECK_EQ("pad button b", list[1], 3);
    free(p);
    printf("hid selftest: %s\n", bad ? "FAILED" : "ok");
    return bad ? 1 : 0;
}
