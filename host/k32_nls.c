#include "k32.h"
#include <iconv.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <wctype.h>
#include <xlocale.h>
#include <CoreFoundation/CoreFoundation.h>

static locale_t uloc;
static void nls_init(void) { if (!uloc) uloc = newlocale(LC_ALL_MASK, "en_US.UTF-8", NULL); }

static const uint16_t cp1252_hi[32] = { 0x20ac, 0x81, 0x201a, 0x192, 0x201e, 0x2026, 0x2020, 0x2021, 0x2c6, 0x2030, 0x160, 0x2039, 0x152, 0x8d, 0x17d, 0x8f,
                                        0x90, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x2dc, 0x2122, 0x161, 0x203a, 0x153, 0x9d, 0x17e, 0x178 };
static const uint16_t cp437_hi[128] = {
    0xc7, 0xfc, 0xe9, 0xe2, 0xe4, 0xe0, 0xe5, 0xe7, 0xea, 0xeb, 0xe8, 0xef, 0xee, 0xec, 0xc4, 0xc5, 0xc9, 0xe6, 0xc6, 0xf4, 0xf6, 0xf2, 0xfb, 0xf9,
    0xff, 0xd6, 0xdc, 0xa2, 0xa3, 0xa5, 0x20a7, 0x192, 0xe1, 0xed, 0xf3, 0xfa, 0xf1, 0xd1, 0xaa, 0xba, 0xbf, 0x2310, 0xac, 0xbd, 0xbc, 0xa1, 0xab, 0xbb,
    0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x2561, 0x2562, 0x2556, 0x2555, 0x2563, 0x2551, 0x2557, 0x255d, 0x255c, 0x255b, 0x2510, 0x2514, 0x2534,
    0x252c, 0x251c, 0x2500, 0x253c, 0x255e, 0x255f, 0x255a, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256c, 0x2567, 0x2568, 0x2564, 0x2565, 0x2559,
    0x2558, 0x2552, 0x2553, 0x256b, 0x256a, 0x2518, 0x250c, 0x2588, 0x2584, 0x258c, 0x2590, 0x2580, 0x3b1, 0xdf, 0x393, 0x3c0, 0x3a3, 0x3c3, 0xb5,
    0x3c4, 0x3a6, 0x398, 0x3a9, 0x3b4, 0x221e, 0x3c6, 0x3b5, 0x2229, 0x2261, 0xb1, 0x2265, 0x2264, 0x2320, 0x2321, 0xf7, 0x2248, 0xb0, 0x2219, 0xb7,
    0x221a, 0x207f, 0xb2, 0x25a0, 0xa0 };

typedef struct cpinfo_t {
    uint32_t cp;
    int dbcs;
    uint16_t sb[256];
    uint8_t lead[256];
    uint16_t* mb2w;
    uint16_t* w2mb;
    uint16_t udef;
    struct cpinfo_t* next;
} cpinfo_t;
static cpinfo_t* cps;
static pthread_mutex_t cp_m = PTHREAD_MUTEX_INITIALIZER;

static uint32_t cp_real(uint32_t cp) {
    if (cp == 0 || cp == 3) return 1252;
    if (cp == 1) return 437;
    if (cp == 2) return 10000;
    return cp;
}

static const char* iconv_name(uint32_t cp) {
    static char b[32];
    switch (cp) {
    case 874: return "CP874";
    case 932: return "CP932";
    case 936: return "CP936";
    case 949: return "CP949";
    case 950: return "CP950";
    case 10000: return "MACINTOSH";
    case 20127: return "US-ASCII";
    case 20866: return "KOI8-R";
    case 21866: return "KOI8-U";
    case 51932: return "EUC-JP";
    case 51949: return "EUC-KR";
    case 54936: return "GB18030";
    case 50220: return "ISO-2022-JP";
    }
    if (cp >= 1250 && cp <= 1258) { snprintf(b, sizeof b, "CP%u", cp); return b; }
    if (cp >= 28591 && cp <= 28605) { snprintf(b, sizeof b, "ISO-8859-%u", cp - 28590); return b; }
    if (cp == 437 || cp == 737 || cp == 775 || cp == 850 || cp == 852 || cp == 855 || cp == 857 || cp == 860 || cp == 861 || cp == 862 || cp == 863 ||
        cp == 865 || cp == 866 || cp == 869) { snprintf(b, sizeof b, "CP%u", cp); return b; }
    return NULL;
}

static int ic_conv(iconv_t ic, const uint8_t* in, size_t n, uint16_t* out) {
    char* ip = (char*)in;
    char* op = (char*)out;
    size_t il = n, ol = 8;
    iconv(ic, NULL, NULL, NULL, NULL);
    if (iconv(ic, &ip, &il, &op, &ol) == (size_t)-1 || il) return -1;
    return (int)((8 - ol) / 2);
}

static cpinfo_t* cp_get(uint32_t cp) {
    cp = cp_real(cp);
    if (cp == 65001 || cp == 65000 || cp == 1200 || cp == 1201) return NULL;
    pthread_mutex_lock(&cp_m);
    for (cpinfo_t* c = cps; c; c = c->next) if (c->cp == cp) { pthread_mutex_unlock(&cp_m); return c; }
    const char* nm = iconv_name(cp);
    if (!nm && cp != 1252) { pthread_mutex_unlock(&cp_m); return NULL; }
    cpinfo_t* c = calloc(1, sizeof *c);
    c->cp = cp;
    c->udef = cp == 932 ? 0x30fb : 0x3f;
    if (cp == 1252 || cp == 437) {
        for (int i = 0; i < 128; i++) c->sb[i] = (uint16_t)i;
        for (int i = 128; i < 256; i++) c->sb[i] = cp == 437 ? cp437_hi[i - 128] : i < 160 ? cp1252_hi[i - 128] : (uint16_t)i;
    } else {
        iconv_t ic = iconv_open("UTF-16LE", nm);
        if (ic == (iconv_t)-1) { free(c); pthread_mutex_unlock(&cp_m); return NULL; }
        for (int i = 0; i < 256; i++) {
            uint8_t b = (uint8_t)i;
            uint16_t w[4];
            char* ip = (char*)&b;
            char* op = (char*)w;
            size_t il = 1, ol = 8;
            iconv(ic, NULL, NULL, NULL, NULL);
            size_t r = iconv(ic, &ip, &il, &op, &ol);
            if (r != (size_t)-1 && !il && ol < 8) c->sb[i] = w[0];
            else if (r == (size_t)-1 && errno == EINVAL) { c->lead[i] = 1; c->dbcs = 1; c->sb[i] = 0; }
            else c->sb[i] = i < 0x80 ? (uint16_t)i : c->udef;
        }
        if (c->dbcs) {
            c->mb2w = calloc(65536, 2);
            for (int l = 0; l < 256; l++) {
                if (!c->lead[l]) continue;
                for (int t = 0; t < 256; t++) {
                    uint8_t p[2] = { (uint8_t)l, (uint8_t)t };
                    uint16_t w[4];
                    if (ic_conv(ic, p, 2, w) == 1) c->mb2w[l << 8 | t] = w[0];
                }
            }
        }
        iconv_close(ic);
    }
    c->w2mb = calloc(65536, 2);
    for (int i = 255; i >= 0; i--) if (!c->lead[i] && (c->sb[i] != c->udef || i == 0x3f || (c->udef == 0x3f && i == 0x3f))) {
        if (!c->w2mb[c->sb[i]] || c->sb[i] == i) c->w2mb[c->sb[i]] = (uint16_t)i;
    }
    c->w2mb[0] = 0;
    if (c->dbcs)
        for (int k = 65535; k >= 256; k--) if (c->mb2w[k] && !c->w2mb[c->mb2w[k]]) c->w2mb[c->mb2w[k]] = (uint16_t)k;
    c->next = cps;
    cps = c;
    pthread_mutex_unlock(&cp_m);
    return c;
}

int k32_w_to_acp(uint16_t w, uint8_t* out) {
    cpinfo_t* c = cp_get(1252);
    uint16_t m = c->w2mb[w];
    if (!m && w) return 0;
    *out = (uint8_t)m;
    return 1;
}

static int valid_cp(uint32_t cp) {
    cp = cp_real(cp);
    return cp == 65001 || cp == 65000 || cp_get(cp) != NULL;
}

typedef struct { uint16_t base; uint16_t accent; } decomp_t;
static decomp_t* dtab;
static decomp_t decomp(uint16_t ch) {
    if (ch < 0xc0) return (decomp_t){ ch, 0 };
    if (!dtab) {
        decomp_t* t = calloc(65536, sizeof *t);
        if (!__sync_bool_compare_and_swap(&dtab, NULL, t)) free(t);
    }
    decomp_t d = dtab[ch];
    if (d.base) return d;
    d.base = ch;
    d.accent = 0;
    if (ch >= 0xd800 && ch < 0xe000) { dtab[ch] = d; return d; }
    UniChar u = ch;
    CFMutableStringRef s = CFStringCreateMutable(NULL, 0);
    CFStringAppendCharacters(s, &u, 1);
    CFStringNormalize(s, kCFStringNormalizationFormD);
    CFIndex n = CFStringGetLength(s);
    if (n >= 2) {
        UniChar b[8];
        CFStringGetCharacters(s, CFRangeMake(0, n < 8 ? n : 8), b);
        d.base = b[0];
        uint16_t acc = 0;
        for (CFIndex i = 1; i < n && i < 8; i++) acc = (uint16_t)(acc * 31 + b[i]);
        d.accent = acc ? acc : 1;
    }
    CFRelease(s);
    dtab[ch] = d;
    return d;
}

static uint16_t wupper(uint16_t c) {
    if (c < 0x80) return c >= 'a' && c <= 'z' ? c - 32 : c;
    if (c == 0xdf || c == 0x131 || c == 0x130 || c == 0x17f) return c;
    if (c == 0xff) return 0x178;
    if (c >= 0xe0 && c <= 0xfe && c != 0xf7) return c - 32;
    nls_init();
    wint_t r = towupper_l(c, uloc);
    return r < 0x10000 ? (uint16_t)r : c;
}
static uint16_t wlower(uint16_t c) {
    if (c < 0x80) return c >= 'A' && c <= 'Z' ? c + 32 : c;
    if (c == 0x130 || c == 0x131) return c;
    if (c >= 0xc0 && c <= 0xde && c != 0xd7) return c + 32;
    nls_init();
    wint_t r = towlower_l(c, uloc);
    return r < 0x10000 ? (uint16_t)r : c;
}

static uint16_t ctype1(uint16_t c) {
    nls_init();
    uint16_t t = 0;
    if (c >= 0xd800 && c < 0xe000) return 0;
    int alpha = c < 0x80 ? ((c | 32) >= 'a' && (c | 32) <= 'z') : iswalpha_l(c, uloc);
    if (c < 0x80 ? (c >= 'A' && c <= 'Z') : iswupper_l(c, uloc)) t |= 0x001;
    if (c < 0x80 ? (c >= 'a' && c <= 'z') : iswlower_l(c, uloc)) t |= 0x002;
    if (c >= '0' && c <= '9') t |= 0x004;
    if (c < 0x80 ? (c == ' ' || (c >= 9 && c <= 13)) : iswspace_l(c, uloc)) t |= 0x008;
    if (c < 0x80 ? (c > 32 && c < 127 && !alpha && !(c >= '0' && c <= '9')) : iswpunct_l(c, uloc)) t |= 0x010;
    if (c < 32 || (c >= 127 && c < 160)) t |= 0x020;
    if (c == ' ' || c == '\t' || c == 0xa0 || c == 0x3000) t |= 0x040;
    if ((c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'f')) t |= 0x080;
    if (alpha) t |= 0x100;
    if (t || iswprint_l(c, uloc)) t |= 0x200;
    return t;
}

typedef struct { uint32_t pri; uint16_t sec, ter; uint8_t ignored, pos; } skey;
static int sort_key(const uint16_t* s, int n, uint32_t flags, skey* out, int cap) {
    int k = 0;
    int word = !(flags & 0x1000);
    for (int i = 0; i < n && k < cap - 2; i++) {
        uint16_t c = s[i];
        skey e = { 0, 0, 0, 0, (uint8_t)(i < 255 ? i : 255) };
        uint16_t t = ctype1(c);
        if (!(t & 0x200) || (t & 0x020)) continue;
        if (c >= 0x300 && c < 0x370) { if (k && !(flags & 2)) out[k - 1].sec = (uint16_t)(out[k - 1].sec * 31 + c); continue; }
        if (word && (c == '-' || c == '\'' || c == 0xad || c == 0x2010 || c == 0x2011)) {
            if (flags & 4) continue;
            e.ignored = 1;
            e.pri = c;
            out[k++] = e;
            continue;
        }
        if ((flags & 4) && (t & 0x018) && !(t & 0x100)) continue;
        if (t & 0x100) {
            decomp_t d = decomp(c);
            uint16_t b = wlower(d.base);
            int up = (t & 1) || (b != d.base && wlower(d.base) != d.base && !(t & 2));
            if (c == 0xdf || c == 0x1e9e) {
                skey a = { 0x3000 + 's', 0, (uint16_t)(c == 0x1e9e), 0, e.pos };
                out[k++] = a;
                out[k++] = a;
                continue;
            }
            if (c == 0xe6 || c == 0xc6 || c == 0x153 || c == 0x152) {
                skey a = { 0x3000 + 'a', 0, (uint16_t)(c == 0xc6 || c == 0x152), 0, e.pos };
                skey z = { 0x3000 + (c == 0xe6 || c == 0xc6 ? 'e' : 'e'), 0, a.ter, 0, e.pos };
                if (c == 0x153 || c == 0x152) a.pri = 0x3000 + 'o';
                out[k++] = a;
                out[k++] = z;
                continue;
            }
            e.pri = b < 0x80 ? 0x3000u + b : 0x10000u + b;
            e.sec = d.accent;
            e.ter = (uint16_t)up;
        } else if (t & 0x004) e.pri = 0x2000u + c;
        else if (c >= 0x3040) e.pri = 0x10000u + c;
        else e.pri = 0x1000u + c;
        out[k++] = e;
    }
    return k;
}

static int cmp_strings(const uint16_t* a, int na, const uint16_t* b, int nb, uint32_t flags) {
    if (na < 0) na = (int)k32_wlen(a);
    if (nb < 0) nb = (int)k32_wlen(b);
    skey ka[512], kb[512];
    int la = sort_key(a, na < 500 ? na : 500, flags, ka, 512), lb = sort_key(b, nb < 500 ? nb : 500, flags, kb, 512);
    int ia = 0, ib = 0;
    for (;;) {
        while (ia < la && ka[ia].ignored) ia++;
        while (ib < lb && kb[ib].ignored) ib++;
        if (ia >= la || ib >= lb) break;
        if (ka[ia].pri != kb[ib].pri) return ka[ia].pri < kb[ib].pri ? 1 : 3;
        ia++, ib++;
    }
    if (ia < la) return 3;
    if (ib < lb) return 1;
    if (!(flags & 2)) {
        for (int i = 0, j = 0;;) {
            while (i < la && ka[i].ignored) i++;
            while (j < lb && kb[j].ignored) j++;
            if (i >= la || j >= lb) break;
            if (ka[i].sec != kb[j].sec) return ka[i].sec < kb[j].sec ? 1 : 3;
            i++, j++;
        }
    }
    if (!(flags & 1) && !(flags & 0x10)) {
        for (int i = 0, j = 0;;) {
            while (i < la && ka[i].ignored) i++;
            while (j < lb && kb[j].ignored) j++;
            if (i >= la || j >= lb) break;
            if (ka[i].ter != kb[j].ter) return ka[i].ter < kb[j].ter ? 1 : 3;
            i++, j++;
        }
    }
    int ca = 0, cb = 0;
    for (int i = 0; i < la; i++) ca += ka[i].ignored;
    for (int j = 0; j < lb; j++) cb += kb[j].ignored;
    if (ca != cb) return ca < cb ? 1 : 3;
    for (int i = 0, j = 0; i < la && j < lb; i++, j++) {
        while (i < la && !ka[i].ignored) i++;
        while (j < lb && !kb[j].ignored) j++;
        if (i >= la || j >= lb) break;
        if (ka[i].pri != kb[j].pri) return ka[i].pri < kb[j].pri ? 1 : 3;
        if (ka[i].pos != kb[j].pos) return ka[i].pos > kb[j].pos ? 1 : 3;
    }
    return 2;
}

static uint16_t* a2w(uint32_t cp, const char* s, int n, int* outn) {
    cpinfo_t* c = cp_get(cp);
    if (n < 0) n = (int)strlen(s);
    uint16_t* w = malloc(((size_t)n + 1) * 2);
    int o = 0;
    for (int i = 0; i < n; i++) {
        uint8_t ch = (uint8_t)s[i];
        if (c && c->lead[ch] && i + 1 < n) { w[o++] = c->mb2w[ch << 8 | (uint8_t)s[i + 1]] ? c->mb2w[ch << 8 | (uint8_t)s[i + 1]] : c->udef; i++; }
        else w[o++] = c ? c->sb[ch] : ch;
    }
    w[o] = 0;
    *outn = o;
    return w;
}

static int utf8_decode(const uint8_t* s, int n, uint16_t* out, int strict, int* bad) {
    int o = 0;
    *bad = 0;
    for (int i = 0; i < n;) {
        uint8_t b = s[i];
        if (b < 0x80) { if (out) out[o] = b; o++; i++; continue; }
        int need = 0;
        uint32_t cp = 0, lo = 0x80, hi = 0xbf;
        if (b >= 0xc2 && b <= 0xdf) { need = 1; cp = b & 31; }
        else if (b >= 0xe0 && b <= 0xef) { need = 2; cp = b & 15; if (b == 0xe0) lo = 0xa0; if (b == 0xed) hi = 0x9f; }
        else if (b >= 0xf0 && b <= 0xf4) { need = 3; cp = b & 7; if (b == 0xf0) lo = 0x90; if (b == 0xf4) hi = 0x8f; }
        else { *bad = 1; if (strict) return -1; if (out) out[o] = 0xfffd; o++; i++; continue; }
        int k = 1;
        for (; k <= need && i + k < n; k++) {
            uint8_t t = s[i + k];
            uint32_t l = k == 1 ? lo : 0x80, h = k == 1 ? hi : 0xbf;
            if (t < l || t > h) break;
            cp = cp << 6 | (t & 63);
        }
        if (k <= need) { *bad = 1; if (strict) return -1; if (out) out[o] = 0xfffd; o++; i += k; continue; }
        i += need + 1;
        if (cp >= 0x10000) {
            cp -= 0x10000;
            if (out) { out[o] = (uint16_t)(0xd800 + (cp >> 10)); out[o + 1] = (uint16_t)(0xdc00 + (cp & 0x3ff)); }
            o += 2;
        } else { if (out) out[o] = (uint16_t)cp; o++; }
    }
    return o;
}

static int mb2wc(uint32_t cp, uint32_t flags, const uint8_t* src, int n, uint16_t* dst, int cap) {
    if (!src || n == 0 || cap < 0 || (cap && !dst)) { SETERR(87); return 0; }
    cp = cp_real(cp);
    if (!valid_cp(cp)) { SETERR(87); return 0; }
    if (cp == 65001 && (flags & ~8u)) { SETERR(1004); return 0; }
    int len = n < 0 ? (int)strlen((const char*)src) + 1 : n;
    uint16_t* tmp = malloc(((size_t)len + 2) * 4);
    int o = 0, bad = 0;
    if (cp == 65001) {
        o = utf8_decode(src, len, tmp, (flags & 8) != 0, &bad);
        if (o < 0) { free(tmp); SETERR(1113); return 0; }
    } else if (cp == 65000) {
        iconv_t ic = iconv_open("UTF-16LE", "UTF-7");
        char* ip = (char*)src;
        char* op = (char*)tmp;
        size_t il = (size_t)len, ol = ((size_t)len + 2) * 4;
        iconv(ic, &ip, &il, &op, &ol);
        iconv_close(ic);
        o = (int)((((size_t)len + 2) * 4 - ol) / 2);
    } else {
        cpinfo_t* c = cp_get(cp);
        for (int i = 0; i < len; i++) {
            uint8_t ch = src[i];
            if (c->lead[ch]) {
                if (i + 1 >= len) { if (flags & 8) { free(tmp); SETERR(1113); return 0; } tmp[o++] = c->udef; continue; }
                uint16_t w = c->mb2w[ch << 8 | src[i + 1]];
                if (!w) { if (flags & 8) { free(tmp); SETERR(1113); return 0; } w = c->udef; }
                tmp[o++] = w;
                i++;
            } else tmp[o++] = c->sb[ch];
        }
    }
    if (!cap) { free(tmp); return o; }
    if (o > cap) { memcpy(dst, tmp, (size_t)cap * 2); free(tmp); SETERR(122); return 0; }
    memcpy(dst, tmp, (size_t)o * 2);
    free(tmp);
    return o;
}

static int wc2mb(uint32_t cp, uint32_t flags, const uint16_t* src, int n, uint8_t* dst, int cap, const char* defc, int* used) {
    if (!src || n == 0 || cap < 0 || (cap && !dst)) { SETERR(87); return 0; }
    cp = cp_real(cp);
    if (!valid_cp(cp)) { SETERR(87); return 0; }
    if (cp == 65001 && (defc || used)) { SETERR(87); return 0; }
    int len = n < 0 ? (int)k32_wlen(src) + 1 : n;
    uint8_t* tmp = malloc((size_t)len * 4 + 4);
    int o = 0, any = 0;
    if (cp == 65001 || cp == 65000) {
        for (int i = 0; i < len; i++) {
            uint32_t ch = src[i];
            if (ch >= 0xd800 && ch < 0xdc00 && i + 1 < len && src[i + 1] >= 0xdc00 && src[i + 1] < 0xe000) { ch = 0x10000 + ((ch - 0xd800) << 10) + (src[i + 1] - 0xdc00); i++; }
            else if (ch >= 0xd800 && ch < 0xe000) { if (flags & 0x80) { free(tmp); SETERR(1113); return 0; } ch = 0xfffd; }
            if (ch < 0x80) tmp[o++] = (uint8_t)ch;
            else if (ch < 0x800) { tmp[o++] = (uint8_t)(0xc0 | ch >> 6); tmp[o++] = (uint8_t)(0x80 | (ch & 63)); }
            else if (ch < 0x10000) { tmp[o++] = (uint8_t)(0xe0 | ch >> 12); tmp[o++] = (uint8_t)(0x80 | ((ch >> 6) & 63)); tmp[o++] = (uint8_t)(0x80 | (ch & 63)); }
            else { tmp[o++] = (uint8_t)(0xf0 | ch >> 18); tmp[o++] = (uint8_t)(0x80 | ((ch >> 12) & 63)); tmp[o++] = (uint8_t)(0x80 | ((ch >> 6) & 63)); tmp[o++] = (uint8_t)(0x80 | (ch & 63)); }
        }
    } else {
        cpinfo_t* c = cp_get(cp);
        uint8_t dch = defc ? (uint8_t)defc[0] : '?';
        for (int i = 0; i < len; i++) {
            uint16_t w = src[i];
            uint16_t m = c->w2mb[w];
            if (!m && w) {
                if (!(flags & 0x400)) {
                    decomp_t d = decomp(w);
                    if (d.base != w && c->w2mb[d.base] && d.base < 0x80) m = c->w2mb[d.base];
                }
                if (!m) { m = dch; any = 1; }
            }
            if (m > 0xff) { tmp[o++] = (uint8_t)(m >> 8); tmp[o++] = (uint8_t)m; }
            else tmp[o++] = (uint8_t)m;
        }
    }
    if (used) *used = any;
    if (!cap) { free(tmp); return o; }
    if (o > cap) { memcpy(dst, tmp, (size_t)cap); free(tmp); SETERR(122); return 0; }
    memcpy(dst, tmp, (size_t)o);
    free(tmp);
    return o;
}

int k32_cp_a2w(uint32_t cp, const char* s, int n, uint16_t* out, int cap) { return mb2wc(cp, 0, (const uint8_t*)s, n, out, cap); }
int k32_cp_w2a(uint32_t cp, const uint16_t* s, int n, char* out, int cap) { return wc2mb(cp, 0, s, n, (uint8_t*)out, cap, NULL, NULL); }
int k32_cp_valid(uint32_t cp) { return valid_cp(cp); }
int k32_cp_lead(uint32_t cp, uint8_t b) { cpinfo_t* ci = cp_get(cp); return ci && ci->lead[b]; }
static void h_MultiByteToWideChar(y0_ctx* c) { RET(c, (uint32_t)mb2wc((uint32_t)c->rcx, (uint32_t)c->rdx, (const uint8_t*)c->r8, (int32_t)c->r9, (uint16_t*)ARG(c, 4), (int32_t)ARG(c, 5))); }
static void h_WideCharToMultiByte(y0_ctx* c) {
    int used = 0;
    int* up = ARG(c, 7) ? &used : NULL;
    int r = wc2mb((uint32_t)c->rcx, (uint32_t)c->rdx, (const uint16_t*)c->r8, (int32_t)c->r9, (uint8_t*)ARG(c, 4), (int32_t)ARG(c, 5), (const char*)ARG(c, 6), up);
    if (ARG(c, 7)) *(uint32_t*)ARG(c, 7) = (uint32_t)used;
    RET(c, (uint32_t)r);
}

static void h_GetACP(y0_ctx* c) { RET(c, 1252); }
static void h_GetOEMCP(y0_ctx* c) { RET(c, 437); }
static void h_IsValidCodePage(y0_ctx* c) { uint32_t cp = (uint32_t)c->rcx; RET(c, cp > 3 && cp != 42 && valid_cp(cp)); }
static void fill_cpinfo(uint32_t cp, uint8_t* o) {
    memset(o, 0, 18);
    cp = cp_real(cp);
    cpinfo_t* ci = cp_get(cp);
    *(uint32_t*)o = cp == 65001 ? 4 : cp == 65000 ? 5 : ci && ci->dbcs ? 2 : 1;
    o[4] = '?';
    if (ci && ci->dbcs) {
        int k = 0;
        for (int i = 0; i < 256 && k < 10; i++)
            if (ci->lead[i]) {
                int j = i;
                while (j + 1 < 256 && ci->lead[j + 1]) j++;
                o[6 + k++] = (uint8_t)i;
                o[6 + k++] = (uint8_t)j;
                i = j;
            }
    }
}
static void h_GetCPInfo(y0_ctx* c) {
    if (!valid_cp((uint32_t)c->rcx) || (uint32_t)c->rcx == 1200) { SETERR(87); RET(c, 0); return; }
    fill_cpinfo((uint32_t)c->rcx, (uint8_t*)c->rdx);
    RET(c, 1);
}
static const char* cp_desc(uint32_t cp) {
    switch (cp) {
    case 1252: return "1252  (ANSI - Latin I)";
    case 437: return "437   (OEM - United States)";
    case 932: return "932   (ANSI/OEM - Japanese Shift-JIS)";
    case 936: return "936   (ANSI/OEM - Simplified Chinese GBK)";
    case 949: return "949   (ANSI/OEM - Korean)";
    case 950: return "950   (ANSI/OEM - Traditional Chinese Big5)";
    case 65001: return "65001 (UTF-8)";
    }
    return NULL;
}
static void cpinfo_ex(y0_ctx* c, int wide) {
    uint32_t cp = cp_real((uint32_t)c->rcx);
    if (!valid_cp(cp)) { SETERR(87); RET(c, 0); return; }
    uint8_t* o = (uint8_t*)c->r8;
    fill_cpinfo(cp, o);
    cpinfo_t* ci = cp_get(cp);
    *(uint16_t*)(o + 18) = ci ? ci->udef : 0xfffd;
    *(uint32_t*)(o + 20) = cp;
    char nm[64];
    const char* d = cp_desc(cp);
    if (d) snprintf(nm, sizeof nm, "%s", d); else snprintf(nm, sizeof nm, "%u", cp);
    if (wide) k32_u2w(nm, (uint16_t*)(o + 24), 260); else snprintf((char*)(o + 24), 260, "%s", nm);
    RET(c, 1);
}
static void h_GetCPInfoExA(y0_ctx* c) { cpinfo_ex(c, 0); }
static void h_GetCPInfoExW(y0_ctx* c) { cpinfo_ex(c, 1); }
static int lead_byte(uint32_t cp, uint8_t b) { cpinfo_t* ci = cp_get(cp); return ci && ci->lead[b]; }
static void h_IsDBCSLeadByte(y0_ctx* c) { RET(c, lead_byte(1252, (uint8_t)c->rcx)); }
static void h_IsDBCSLeadByteEx(y0_ctx* c) { RET(c, lead_byte((uint32_t)c->rcx, (uint8_t)c->rdx)); }

static int cmp_args_ok(uint32_t flags) { return !(flags & ~(0x1u | 0x2 | 0x4 | 0x8 | 0x10 | 0x20 | 0x1000 | 0x10000 | 0x20000 | 0x8000000 | 0x10000000 | 0x20000000)); }
static uint32_t cmp_flags(uint32_t f) {
    uint32_t r = f & 0x1007;
    if (f & 0x10) r |= 1;
    if (f & 0x10000000) r |= 1;
    if (f & 0x20000) r |= 2;
    return r;
}
static void h_CompareStringW(y0_ctx* c) {
    uint32_t f = (uint32_t)c->rdx;
    if (!cmp_args_ok(f)) { SETERR(1004); RET(c, 0); return; }
    if (!c->r8 || !ARG(c, 4)) { SETERR(87); RET(c, 0); return; }
    RET(c, cmp_strings((const uint16_t*)c->r8, (int32_t)c->r9, (const uint16_t*)ARG(c, 4), (int32_t)ARG(c, 5), cmp_flags(f)));
}
static void h_CompareStringEx(y0_ctx* c) {
    uint32_t f = (uint32_t)c->rdx;
    if (!cmp_args_ok(f)) { SETERR(1004); RET(c, 0); return; }
    if (!c->r8 || !ARG(c, 4)) { SETERR(87); RET(c, 0); return; }
    RET(c, cmp_strings((const uint16_t*)c->r8, (int32_t)c->r9, (const uint16_t*)ARG(c, 4), (int32_t)ARG(c, 5), cmp_flags(f)));
}
static void h_CompareStringA(y0_ctx* c) {
    uint32_t f = (uint32_t)c->rdx;
    if (!cmp_args_ok(f)) { SETERR(1004); RET(c, 0); return; }
    if (!c->r8 || !ARG(c, 4)) { SETERR(87); RET(c, 0); return; }
    int na, nb;
    int32_t la = (int32_t)c->r9, lb = (int32_t)ARG(c, 5);
    uint16_t* a = a2w(0, (const char*)c->r8, la < 0 ? (int)strlen((const char*)c->r8) : la, &na);
    uint16_t* b = a2w(0, (const char*)ARG(c, 4), lb < 0 ? (int)strlen((const char*)ARG(c, 4)) : lb, &nb);
    RET(c, cmp_strings(a, na, b, nb, cmp_flags(f)));
    free(a);
    free(b);
}
static int ord_cmp(const uint16_t* a, int na, const uint16_t* b, int nb, int ci) {
    if (na < 0) na = (int)k32_wlen(a);
    if (nb < 0) nb = (int)k32_wlen(b);
    for (int i = 0; i < na && i < nb; i++) {
        uint16_t x = ci ? wupper(a[i]) : a[i], y = ci ? wupper(b[i]) : b[i];
        if (x != y) return x < y ? 1 : 3;
    }
    return na < nb ? 1 : na > nb ? 3 : 2;
}
static void h_CompareStringOrdinal(y0_ctx* c) { RET(c, ord_cmp((const uint16_t*)c->rcx, (int32_t)c->rdx, (const uint16_t*)c->r8, (int32_t)c->r9, (int)(uint32_t)ARG(c, 4))); }
static void h_lstrcmpW(y0_ctx* c) {
    const uint16_t* a = c->rcx ? (const uint16_t*)c->rcx : (const uint16_t*)u"";
    const uint16_t* b = c->rdx ? (const uint16_t*)c->rdx : (const uint16_t*)u"";
    RET(c, (uint32_t)(cmp_strings(a, -1, b, -1, 0) - 2));
}
static void h_lstrcmpiW(y0_ctx* c) {
    const uint16_t* a = c->rcx ? (const uint16_t*)c->rcx : (const uint16_t*)u"";
    const uint16_t* b = c->rdx ? (const uint16_t*)c->rdx : (const uint16_t*)u"";
    RET(c, (uint32_t)(cmp_strings(a, -1, b, -1, 1) - 2));
}
static void lstrcmp_a(y0_ctx* c, uint32_t f) {
    int na, nb;
    uint16_t* a = a2w(0, c->rcx ? (const char*)c->rcx : "", -1, &na);
    uint16_t* b = a2w(0, c->rdx ? (const char*)c->rdx : "", -1, &nb);
    RET(c, (uint32_t)(cmp_strings(a, na, b, nb, f) - 2));
    free(a);
    free(b);
}
static void h_lstrcmpA(y0_ctx* c) { lstrcmp_a(c, 0); }
static void h_lstrcmpiA(y0_ctx* c) { lstrcmp_a(c, 1); }
static void h_lstrlenA(y0_ctx* c) { RET(c, c->rcx ? strlen((const char*)c->rcx) : 0); }
static void h_lstrlenW(y0_ctx* c) { RET(c, c->rcx ? k32_wlen((const uint16_t*)c->rcx) : 0); }
static void h_lstrcpyA(y0_ctx* c) { strcpy((char*)c->rcx, (const char*)c->rdx); RET(c, c->rcx); }
static void h_lstrcpyW(y0_ctx* c) { const uint16_t* s = (const uint16_t*)c->rdx; memmove((void*)c->rcx, s, (k32_wlen(s) + 1) * 2); RET(c, c->rcx); }
static void h_lstrcpynA(y0_ctx* c) {
    int n = (int)c->r8;
    char* d = (char*)c->rcx;
    if (n <= 0) { RET(c, d); return; }
    int i = 0;
    for (; i < n - 1 && ((const char*)c->rdx)[i]; i++) d[i] = ((const char*)c->rdx)[i];
    d[i] = 0;
    RET(c, d);
}
static void h_lstrcpynW(y0_ctx* c) {
    int n = (int)c->r8;
    uint16_t* d = (uint16_t*)c->rcx;
    if (n <= 0) { RET(c, d); return; }
    int i = 0;
    for (; i < n - 1 && ((const uint16_t*)c->rdx)[i]; i++) d[i] = ((const uint16_t*)c->rdx)[i];
    d[i] = 0;
    RET(c, d);
}
static void h_lstrcatA(y0_ctx* c) { strcat((char*)c->rcx, (const char*)c->rdx); RET(c, c->rcx); }
static void h_lstrcatW(y0_ctx* c) {
    uint16_t* d = (uint16_t*)c->rcx;
    const uint16_t* s = (const uint16_t*)c->rdx;
    memmove(d + k32_wlen(d), s, (k32_wlen(s) + 1) * 2);
    RET(c, c->rcx);
}

static int lcmap(uint32_t flags, const uint16_t* src, int n, uint16_t* dst, int cap) {
    if (n < 0) n = (int)k32_wlen(src) + 1;
    if (flags & 0x400) {
        skey k[512];
        int nk = sort_key(src, n < 500 ? n : 500, cmp_flags(flags), k, 512);
        uint8_t buf[4096];
        int o = 0;
        for (int i = 0; i < nk; i++) if (!k[i].ignored) { buf[o++] = (uint8_t)(k[i].pri >> 8); buf[o++] = (uint8_t)k[i].pri; }
        buf[o++] = 1;
        for (int i = 0; i < nk; i++) if (k[i].sec) { buf[o++] = (uint8_t)(k[i].sec >> 8 | 2); buf[o++] = (uint8_t)k[i].sec; }
        buf[o++] = 1;
        for (int i = 0; i < nk; i++) if (k[i].ter) buf[o++] = 0x12;
        buf[o++] = 1;
        buf[o++] = 1;
        buf[o++] = 0;
        if (!cap) return o;
        if (o > cap) { SETERR(122); return 0; }
        memcpy(dst, buf, (size_t)o);
        return o;
    }
    if (!cap) return n;
    if (n > cap) { SETERR(122); return 0; }
    for (int i = 0; i < n; i++) {
        uint16_t ch = src[i];
        if (flags & 0x100) ch = wlower(ch);
        if (flags & 0x200) ch = wupper(ch);
        if ((flags & 0x800000) && ch >= 0x21 && ch <= 0x7e) ch = (uint16_t)(ch + 0xfee0);
        if ((flags & 0x800000) && ch == 0x20) ch = 0x3000;
        if ((flags & 0x400000) && ch >= 0xff01 && ch <= 0xff5e) ch = (uint16_t)(ch - 0xfee0);
        if ((flags & 0x400000) && ch == 0x3000) ch = 0x20;
        if ((flags & 0x100000) && ch >= 0x30a1 && ch <= 0x30f6) ch = (uint16_t)(ch - 0x60);
        if ((flags & 0x200000) && ch >= 0x3041 && ch <= 0x3096) ch = (uint16_t)(ch + 0x60);
        if (flags & 0x800) ch = (uint16_t)(ch << 8 | ch >> 8);
        dst[i] = ch;
    }
    return n;
}
static void h_LCMapStringW(y0_ctx* c) { RET(c, (uint32_t)lcmap((uint32_t)c->rdx, (const uint16_t*)c->r8, (int32_t)c->r9, (uint16_t*)ARG(c, 4), (int32_t)ARG(c, 5))); }
static void h_LCMapStringEx(y0_ctx* c) { RET(c, (uint32_t)lcmap((uint32_t)c->rdx, (const uint16_t*)c->r8, (int32_t)c->r9, (uint16_t*)ARG(c, 4), (int32_t)ARG(c, 5))); }
static void h_LCMapStringA(y0_ctx* c) {
    uint32_t flags = (uint32_t)c->rdx;
    int n;
    int32_t l = (int32_t)c->r9;
    uint16_t* w = a2w(0, (const char*)c->r8, l < 0 ? (int)strlen((const char*)c->r8) + 1 : l, &n);
    uint16_t* o = malloc(((size_t)n + 1) * 2 + 8192);
    int r = lcmap(flags, w, n, o, (flags & 0x400) ? 8192 : n);
    int cap = (int32_t)ARG(c, 5);
    if (flags & 0x400) {
        if (cap && r > cap) { SETERR(122); r = 0; } else if (cap) memcpy((void*)ARG(c, 4), o, (size_t)r);
    } else {
        int used;
        r = wc2mb(0, 0, o, r, (uint8_t*)ARG(c, 4), cap, NULL, &used);
    }
    free(w);
    free(o);
    RET(c, (uint32_t)r);
}

static void string_type(uint32_t type, const uint16_t* s, int n, uint16_t* out) {
    if (n < 0) n = (int)k32_wlen(s) + 1;
    for (int i = 0; i < n; i++) {
        uint16_t ch = s[i];
        if (type == 1) out[i] = ctype1(ch);
        else if (type == 2) {
            uint16_t t = ctype1(ch);
            out[i] = (t & 0x100) ? 1 : (t & 0x004) ? 3 : (t & 0x008) ? 10 : (t & 0x010) ? 11 : 0;
        } else {
            uint16_t t = ctype1(ch), r = 0;
            if (t & 0x100) r |= 0x8000;
            if (ch >= 0x300 && ch < 0x370) r |= 0x0001 | 0x0002;
            if (ch >= 0xff00 && ch <= 0xffef) r |= 0x0080;
            if (ch >= 0x3040 && ch <= 0x309f) r |= 0x0020;
            if (ch >= 0x30a0 && ch <= 0x30ff) r |= 0x0010;
            if (ch >= 0x4e00 && ch <= 0x9fff) r |= 0x0100;
            if (t & 0x200) r |= 0x8000 & r;
            out[i] = r;
        }
    }
}
static void h_GetStringTypeW(y0_ctx* c) { string_type((uint32_t)c->rcx, (const uint16_t*)c->rdx, (int32_t)c->r8, (uint16_t*)c->r9); RET(c, 1); }
static void h_GetStringTypeExW(y0_ctx* c) { string_type((uint32_t)c->rdx, (const uint16_t*)c->r8, (int32_t)c->r9, (uint16_t*)ARG(c, 4)); RET(c, 1); }
static void string_type_a(uint32_t type, const char* s, int n, uint16_t* out) {
    int wn;
    uint16_t* w = a2w(0, s, n < 0 ? (int)strlen(s) + 1 : n, &wn);
    string_type(type, w, wn, out);
    free(w);
}
static void h_GetStringTypeA(y0_ctx* c) { string_type_a((uint32_t)c->rdx, (const char*)c->r8, (int32_t)c->r9, (uint16_t*)ARG(c, 4)); RET(c, 1); }
static void h_GetStringTypeExA(y0_ctx* c) { h_GetStringTypeA(c); }
static void h_FoldStringW(y0_ctx* c) {
    int n = (int32_t)c->r8;
    const uint16_t* s = (const uint16_t*)c->rdx;
    if (n < 0) n = (int)k32_wlen(s) + 1;
    int cap = (int32_t)ARG(c, 4);
    if (!cap) { RET(c, (uint32_t)n); return; }
    if (n > cap) { SETERR(122); RET(c, 0); return; }
    uint16_t* d = (uint16_t*)c->r9;
    for (int i = 0; i < n; i++) {
        uint16_t ch = s[i];
        if (((uint32_t)c->rcx & 0x80) && ch >= 0xff10 && ch <= 0xff19) ch = (uint16_t)(ch - 0xfee0);
        d[i] = ch;
    }
    RET(c, (uint32_t)n);
}

static void char_upper_lower(uint64_t p, int upper, int wide, y0_ctx* c) {
    if (p >> 16 == 0) {
        uint16_t ch = (uint16_t)p;
        if (!wide) {
            cpinfo_t* ci = cp_get(1252);
            uint16_t w = ci->sb[ch & 0xff];
            w = upper ? wupper(w) : wlower(w);
            uint16_t m = ci->w2mb[w];
            RET(c, m ? m : (ch & 0xff));
            return;
        }
        RET(c, upper ? wupper(ch) : wlower(ch));
        return;
    }
    if (wide) { for (uint16_t* s = (uint16_t*)p; *s; s++) *s = upper ? wupper(*s) : wlower(*s); }
    else {
        cpinfo_t* ci = cp_get(1252);
        for (uint8_t* s = (uint8_t*)p; *s; s++) {
            uint16_t w = upper ? wupper(ci->sb[*s]) : wlower(ci->sb[*s]);
            uint16_t m = ci->w2mb[w];
            if (m && m < 256) *s = (uint8_t)m;
        }
    }
    RET(c, p);
}
static void h_CharUpperA(y0_ctx* c) { char_upper_lower(c->rcx, 1, 0, c); }
static void h_CharLowerA(y0_ctx* c) { char_upper_lower(c->rcx, 0, 0, c); }
static void h_CharUpperW(y0_ctx* c) { char_upper_lower(c->rcx, 1, 1, c); }
static void h_CharLowerW(y0_ctx* c) { char_upper_lower(c->rcx, 0, 1, c); }
static void buff_case(y0_ctx* c, int upper, int wide) {
    uint32_t n = (uint32_t)c->rdx;
    if (wide) { uint16_t* s = (uint16_t*)c->rcx; for (uint32_t i = 0; i < n; i++) s[i] = upper ? wupper(s[i]) : wlower(s[i]); }
    else {
        cpinfo_t* ci = cp_get(1252);
        uint8_t* s = (uint8_t*)c->rcx;
        for (uint32_t i = 0; i < n; i++) { uint16_t m = ci->w2mb[upper ? wupper(ci->sb[s[i]]) : wlower(ci->sb[s[i]])]; if (m && m < 256) s[i] = (uint8_t)m; }
    }
    RET(c, n);
}
static void h_CharUpperBuffA(y0_ctx* c) { buff_case(c, 1, 0); }
static void h_CharLowerBuffA(y0_ctx* c) { buff_case(c, 0, 0); }
static void h_CharUpperBuffW(y0_ctx* c) { buff_case(c, 1, 1); }
static void h_CharLowerBuffW(y0_ctx* c) { buff_case(c, 0, 1); }
static void h_CharNextA(y0_ctx* c) { const char* p = (const char*)c->rcx; RET(c, *p ? p + 1 : p); }
static void h_CharNextW(y0_ctx* c) { const uint16_t* p = (const uint16_t*)c->rcx; RET(c, *p ? p + 1 : p); }
static void h_CharPrevA(y0_ctx* c) { RET(c, c->rdx > c->rcx ? c->rdx - 1 : c->rcx); }
static void h_CharPrevW(y0_ctx* c) { RET(c, c->rdx > c->rcx ? c->rdx - 2 : c->rcx); }
static uint16_t a_ctype(uint8_t b) { return ctype1(cp_get(1252)->sb[b]); }
static void h_IsCharAlphaW(y0_ctx* c) { RET(c, (ctype1((uint16_t)c->rcx) & 0x100) != 0); }
static void h_IsCharAlphaA(y0_ctx* c) { RET(c, (a_ctype((uint8_t)c->rcx) & 0x100) != 0); }
static void h_IsCharAlphaNumericW(y0_ctx* c) { RET(c, (ctype1((uint16_t)c->rcx) & 0x104) != 0); }
static void h_IsCharAlphaNumericA(y0_ctx* c) { RET(c, (a_ctype((uint8_t)c->rcx) & 0x104) != 0); }
static void h_IsCharUpperW(y0_ctx* c) { RET(c, (ctype1((uint16_t)c->rcx) & 1) != 0); }
static void h_IsCharUpperA(y0_ctx* c) { RET(c, (a_ctype((uint8_t)c->rcx) & 1) != 0); }
static void h_IsCharLowerW(y0_ctx* c) { RET(c, (ctype1((uint16_t)c->rcx) & 2) != 0); }
static void h_IsCharLowerA(y0_ctx* c) { RET(c, (a_ctype((uint8_t)c->rcx) & 2) != 0); }

typedef struct {
    uint32_t lcid;
    const char *name, *lang, *ctry, *iso1, *iso3, *c2, *c3;
    uint32_t ansi, oem;
    const char *native, *nctry, *dec, *thou, *sdate, *ldate, *tfmt, *cur, *intl;
} locdef;
static const locdef locs[] = {
    { 0x409, "en-US", "English", "United States", "en", "eng", "US", "USA", 1252, 437, "English", "United States", ".", ",", "M/d/yyyy", "dddd, MMMM d, yyyy", "h:mm:ss tt", "$", "USD" },
    { 0x809, "en-GB", "English", "United Kingdom", "en", "eng", "GB", "GBR", 1252, 850, "English", "United Kingdom", ".", ",", "dd/MM/yyyy", "dd MMMM yyyy", "HH:mm:ss", "\xc2\xa3", "GBP" },
    { 0xc09, "en-AU", "English", "Australia", "en", "eng", "AU", "AUS", 1252, 850, "English", "Australia", ".", ",", "d/MM/yyyy", "dddd, d MMMM yyyy", "h:mm:ss tt", "$", "AUD" },
    { 0x1009, "en-CA", "English", "Canada", "en", "eng", "CA", "CAN", 1252, 850, "English", "Canada", ".", ",", "yyyy-MM-dd", "MMMM d, yyyy", "h:mm:ss tt", "$", "CAD" },
    { 0x407, "de-DE", "German", "Germany", "de", "deu", "DE", "DEU", 1252, 850, "Deutsch", "Deutschland", ",", ".", "dd.MM.yyyy", "dddd, d. MMMM yyyy", "HH:mm:ss", "\xe2\x82\xac", "EUR" },
    { 0x40c, "fr-FR", "French", "France", "fr", "fra", "FR", "FRA", 1252, 850, "fran\xc3\xa7" "ais", "France", ",", "\xe2\x80\xaf", "dd/MM/yyyy", "dddd d MMMM yyyy", "HH:mm:ss", "\xe2\x82\xac", "EUR" },
    { 0xc0a, "es-ES", "Spanish", "Spain", "es", "spa", "ES", "ESP", 1252, 850, "espa\xc3\xb1ol", "Espa\xc3\xb1" "a", ",", ".", "dd/MM/yyyy", "dddd, d' de 'MMMM' de 'yyyy", "H:mm:ss", "\xe2\x82\xac", "EUR" },
    { 0x80a, "es-MX", "Spanish", "Mexico", "es", "spa", "MX", "MEX", 1252, 850, "espa\xc3\xb1ol", "M\xc3\xa9xico", ".", ",", "dd/MM/yyyy", "dddd, d' de 'MMMM' de 'yyyy", "hh:mm:ss tt", "$", "MXN" },
    { 0x410, "it-IT", "Italian", "Italy", "it", "ita", "IT", "ITA", 1252, 850, "italiano", "Italia", ",", ".", "dd/MM/yyyy", "dddd d MMMM yyyy", "HH:mm:ss", "\xe2\x82\xac", "EUR" },
    { 0x416, "pt-BR", "Portuguese", "Brazil", "pt", "por", "BR", "BRA", 1252, 850, "portugu\xc3\xaas", "Brasil", ",", ".", "dd/MM/yyyy", "dddd, d' de 'MMMM' de 'yyyy", "HH:mm:ss", "R$", "BRL" },
    { 0x816, "pt-PT", "Portuguese", "Portugal", "pt", "por", "PT", "PRT", 1252, 850, "portugu\xc3\xaas", "Portugal", ",", "\xc2\xa0", "dd/MM/yyyy", "dddd, d' de 'MMMM' de 'yyyy", "HH:mm:ss", "\xe2\x82\xac", "EUR" },
    { 0x413, "nl-NL", "Dutch", "Netherlands", "nl", "nld", "NL", "NLD", 1252, 850, "Nederlands", "Nederland", ",", ".", "d-M-yyyy", "dddd d MMMM yyyy", "HH:mm:ss", "\xe2\x82\xac", "EUR" },
    { 0x419, "ru-RU", "Russian", "Russia", "ru", "rus", "RU", "RUS", 1251, 866, "\xd1\x80\xd1\x83\xd1\x81\xd1\x81\xd0\xba\xd0\xb8\xd0\xb9", "\xd0\xa0\xd0\xbe\xd1\x81\xd1\x81\xd0\xb8\xd1\x8f", ",", "\xc2\xa0", "dd.MM.yyyy", "d MMMM yyyy '\xd0\xb3.'", "H:mm:ss", "\xe2\x82\xbd", "RUB" },
    { 0x415, "pl-PL", "Polish", "Poland", "pl", "pol", "PL", "POL", 1250, 852, "polski", "Polska", ",", "\xc2\xa0", "dd.MM.yyyy", "dddd, d MMMM yyyy", "HH:mm:ss", "z\xc5\x82", "PLN" },
    { 0x405, "cs-CZ", "Czech", "Czechia", "cs", "ces", "CZ", "CZE", 1250, 852, "\xc4\x8d" "e\xc5\xa1tina", "\xc4\x8c" "esko", ",", "\xc2\xa0", "dd.MM.yyyy", "dddd d. MMMM yyyy", "H:mm:ss", "K\xc4\x8d", "CZK" },
    { 0x41f, "tr-TR", "Turkish", "Turkey", "tr", "tur", "TR", "TUR", 1254, 857, "T\xc3\xbcrk\xc3\xa7" "e", "T\xc3\xbcrkiye", ",", ".", "d.MM.yyyy", "d MMMM yyyy dddd", "HH:mm:ss", "\xe2\x82\xba", "TRY" },
    { 0x408, "el-GR", "Greek", "Greece", "el", "ell", "GR", "GRC", 1253, 737, "\xce\x95\xce\xbb\xce\xbb\xce\xb7\xce\xbd\xce\xb9\xce\xba\xce\xac", "\xce\x95\xce\xbb\xce\xbb\xce\xac\xce\xb4\xce\xb1", ",", ".", "d/M/yyyy", "dddd, d MMMM yyyy", "h:mm:ss tt", "\xe2\x82\xac", "EUR" },
    { 0x41d, "sv-SE", "Swedish", "Sweden", "sv", "swe", "SE", "SWE", 1252, 850, "svenska", "Sverige", ",", "\xc2\xa0", "yyyy-MM-dd", "'den 'd MMMM yyyy", "HH:mm:ss", "kr", "SEK" },
    { 0x406, "da-DK", "Danish", "Denmark", "da", "dan", "DK", "DNK", 1252, 850, "dansk", "Danmark", ",", ".", "dd-MM-yyyy", "d. MMMM yyyy", "HH:mm:ss", "kr.", "DKK" },
    { 0x414, "nb-NO", "Norwegian Bokm\xc3\xa5l", "Norway", "nb", "nob", "NO", "NOR", 1252, 850, "norsk bokm\xc3\xa5l", "Norge", ",", "\xc2\xa0", "dd.MM.yyyy", "d. MMMM yyyy", "HH:mm:ss", "kr", "NOK" },
    { 0x40b, "fi-FI", "Finnish", "Finland", "fi", "fin", "FI", "FIN", 1252, 850, "suomi", "Suomi", ",", "\xc2\xa0", "d.M.yyyy", "dddd d. MMMM yyyy", "H:mm:ss", "\xe2\x82\xac", "EUR" },
    { 0x411, "ja-JP", "Japanese", "Japan", "ja", "jpn", "JP", "JPN", 932, 932, "\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e", "\xe6\x97\xa5\xe6\x9c\xac", ".", ",", "yyyy/MM/dd", "yyyy'\xe5\xb9\xb4'M'\xe6\x9c\x88'd'\xe6\x97\xa5'", "H:mm:ss", "\xc2\xa5", "JPY" },
    { 0x412, "ko-KR", "Korean", "Korea", "ko", "kor", "KR", "KOR", 949, 949, "\xed\x95\x9c\xea\xb5\xad\xec\x96\xb4", "\xeb\x8c\x80\xed\x95\x9c\xeb\xaf\xbc\xea\xb5\xad", ".", ",", "yyyy-MM-dd", "yyyy'\xeb\x85\x84' M'\xec\x9b\x94' d'\xec\x9d\xbc' dddd", "tt h:mm:ss", "\xe2\x82\xa9", "KRW" },
    { 0x804, "zh-CN", "Chinese", "China", "zh", "zho", "CN", "CHN", 936, 936, "\xe4\xb8\xad\xe6\x96\x87", "\xe4\xb8\xad\xe5\x9b\xbd", ".", ",", "yyyy/M/d", "yyyy'\xe5\xb9\xb4'M'\xe6\x9c\x88'd'\xe6\x97\xa5'", "H:mm:ss", "\xc2\xa5", "CNY" },
    { 0x404, "zh-TW", "Chinese", "Taiwan", "zh", "zho", "TW", "TWN", 950, 950, "\xe4\xb8\xad\xe6\x96\x87", "\xe5\x8f\xb0\xe7\x81\xa3", ".", ",", "yyyy/M/d", "yyyy'\xe5\xb9\xb4'M'\xe6\x9c\x88'd'\xe6\x97\xa5'", "tt hh:mm:ss", "$", "TWD" },
    { 0x7f, "", "Invariant Language", "Invariant Country", "iv", "IVL", "IV", "IVC", 1252, 437, "Invariant Language", "Invariant Country", ".", ",", "MM/dd/yyyy", "dddd, dd MMMM yyyy", "HH:mm:ss", "\xc2\xa4", "XDR" },
};
static const char* const days[7] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
static const char* const months[12] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };

static const struct { const char* c2; uint32_t geo; } geos[] = {
    { "US", 244 }, { "GB", 242 }, { "AU", 12 }, { "CA", 39 }, { "DE", 94 }, { "FR", 84 }, { "ES", 217 }, { "MX", 166 }, { "IT", 118 }, { "BR", 32 },
    { "PT", 193 }, { "NL", 176 }, { "RU", 203 }, { "PL", 191 }, { "CZ", 75 }, { "TR", 235 }, { "GR", 98 }, { "SE", 221 }, { "DK", 61 }, { "NO", 177 },
    { "FI", 77 }, { "JP", 122 }, { "KR", 134 }, { "CN", 45 }, { "TW", 237 },
};
#define NLOCS (sizeof locs / sizeof *locs)
static const locdef* loc_match(const char* name) {
    char b[64];
    snprintf(b, sizeof b, "%s", name);
    for (char* p = b; *p; p++) if (*p == '_') *p = '-';
    char* at = strchr(b, '@');
    if (at) *at = 0;
    if (!strncasecmp(b, "zh-Hans", 7)) snprintf(b, sizeof b, "zh-CN");
    else if (!strncasecmp(b, "zh-Hant", 7)) snprintf(b, sizeof b, "zh-TW");
    for (size_t i = 0; i + 1 < NLOCS; i++) if (!strcasecmp(locs[i].name, b)) return &locs[i];
    char lang[8] = { 0 };
    size_t n = strcspn(b, "-");
    if (n == 0 || n >= sizeof lang) return NULL;
    memcpy(lang, b, n);
    for (size_t i = 0; i + 1 < NLOCS; i++) if (!strcasecmp(locs[i].iso1, lang)) return &locs[i];
    return NULL;
}
static const locdef* user_locdef, *ui_locdef[8];
static int n_ui;
static pthread_once_t user_once = PTHREAD_ONCE_INIT;
static void user_init(void) {
    const char* env = getenv("Y0_LOCALE");
    char id[64] = "en-US";
    if (env && *env) snprintf(id, sizeof id, "%s", env);
    else {
        CFLocaleRef cl = CFLocaleCopyCurrent();
        CFStringRef lang = CFLocaleGetValue(cl, kCFLocaleLanguageCode), ctry = CFLocaleGetValue(cl, kCFLocaleCountryCode);
        char l[16] = "en", r[16] = "";
        if (lang) CFStringGetCString(lang, l, sizeof l, kCFStringEncodingUTF8);
        if (ctry) CFStringGetCString(ctry, r, sizeof r, kCFStringEncodingUTF8);
        snprintf(id, sizeof id, "%s%s%s", l, r[0] ? "-" : "", r);
        CFRelease(cl);
    }
    user_locdef = loc_match(id);
    if (!user_locdef) { fprintf(stderr, "[y0 nls] locale %s has no Windows locale data here; using en-US\n", id); user_locdef = &locs[0]; }
    if (env && *env) ui_locdef[n_ui++] = user_locdef;
    else {
        CFArrayRef pl = CFLocaleCopyPreferredLanguages();
        for (CFIndex i = 0; pl && i < CFArrayGetCount(pl) && n_ui < 8; i++) {
            char b[64];
            if (!CFStringGetCString(CFArrayGetValueAtIndex(pl, i), b, sizeof b, kCFStringEncodingUTF8)) continue;
            const locdef* L = loc_match(b);
            int dup = 0;
            for (int k = 0; k < n_ui; k++) dup |= ui_locdef[k] == L;
            if (L && !dup) ui_locdef[n_ui++] = L;
        }
        if (pl) CFRelease(pl);
    }
    if (!n_ui) ui_locdef[n_ui++] = user_locdef;
}
static const locdef* user_loc(void) { pthread_once(&user_once, user_init); return user_locdef; }
static const locdef* ui_loc(void) { pthread_once(&user_once, user_init); return ui_locdef[0]; }
static __thread uint32_t thread_lcid, thread_ui;
static const locdef* loc_by_lcid(uint32_t lcid) {
    if (lcid == 0x400 || lcid == 0x800 || lcid == 0 || lcid == 0xc00 || lcid == 0x1000 || lcid == 0x1400) return user_loc();
    if (lcid == 0x7f) return &locs[NLOCS - 1];
    if (lcid >> 20) return NULL;
    for (size_t i = 0; i < NLOCS; i++) if (locs[i].lcid == (lcid & 0xffff)) return &locs[i];
    return NULL;
}
static const locdef* loc_by_name(const uint16_t* w) {
    if (!w) return user_loc();
    char b[86];
    k32_w2u(w, b, sizeof b);
    if (!b[0]) return &locs[NLOCS - 1];
    if (!strcmp(b, "!x-sys-default-locale")) return user_loc();
    for (size_t i = 0; i < NLOCS; i++) if (!strcasecmp(locs[i].name, b)) return &locs[i];
    for (size_t i = 0; i < NLOCS; i++) if (!strncasecmp(locs[i].name, b, 2) && !b[2]) return &locs[i];
    return NULL;
}
const char* k32_locale_lookup(const char* name, uint32_t* lcid, uint32_t* acp, const char** lang, const char** ctry, const char** dec, const char** thou) {
    const locdef* L = NULL;
    if (!name) L = user_loc();
    else if (strchr(name, '-')) {
        L = loc_match(name);
        size_t n = strspn(name, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-");
        if (!L && n == strlen(name) && n >= 4 && name[0] != '-' && name[n - 1] != '-') L = &locs[0];
    }
    else {
        for (size_t i = 0; i + 1 < NLOCS && !L; i++) {
            size_t n = strlen(locs[i].lang);
            if (strncasecmp(name, locs[i].lang, n) || (name[n] && name[n] != '_' && name[n] != '.')) continue;
            if (name[n] != '_') { L = &locs[i]; break; }
            const char* cp = name + n + 1;
            for (size_t j = i; j + 1 < NLOCS; j++) {
                size_t m = strlen(locs[j].ctry);
                if (!strcasecmp(locs[j].lang, locs[i].lang) && !strncasecmp(cp, locs[j].ctry, m) && (!cp[m] || cp[m] == '.')) { L = &locs[j]; break; }
            }
            if (!L) return NULL;
        }
        if (!L && (strlen(name) == 2 || (strlen(name) == 5 && name[2] == '_'))) L = loc_match(name);
    }
    if (!L) return NULL;
    if (lcid) *lcid = L->lcid;
    if (acp) *acp = L->ansi;
    if (lang) *lang = L->lang;
    if (ctry) *ctry = L->ctry;
    if (dec) *dec = L->dec;
    if (thou) *thou = L->thou;
    return L->name;
}

static int locale_value(const locdef* L, uint32_t type, char* out, size_t cap) {
    uint32_t t = type & ~0x80000000u & ~0x20000000u & ~0x40000000u;
    const char* s = NULL;
    char tmp[128];
    switch (t) {
    case 0x1: snprintf(tmp, sizeof tmp, "%04x", L->lcid); s = tmp; break;
    case 0x2: case 0x72: case 0x6e: snprintf(tmp, sizeof tmp, "%s (%s)", L->lang, L->ctry); s = tmp; break;
    case 0x3: snprintf(tmp, sizeof tmp, "%.3s", L->iso3); for (char* p = tmp; *p; p++) *p = (char)toupper(*p); s = tmp; break;
    case 0x4: s = L->native; break;
    case 0x5: s = "1"; break;
    case 0x6: case 0x1002: s = L->ctry; break;
    case 0x7: s = L->c3; break;
    case 0x8: s = L->nctry; break;
    case 0x9: snprintf(tmp, sizeof tmp, "%04x", L->lcid & 0x3ff ? L->lcid : 0x409); s = tmp; break;
    case 0xa: s = "1"; break;
    case 0xb: snprintf(tmp, sizeof tmp, "%u", L->oem); s = tmp; break;
    case 0xc: s = ","; break;
    case 0xd: s = strcmp(L->c2, "US") ? "0" : "1"; break;
    case 0xe: case 0x16: s = L->dec; break;
    case 0xf: case 0x17: s = L->thou; break;
    case 0x10: case 0x18: s = "3;0"; break;
    case 0x11: case 0x19: case 0x1a: s = "2"; break;
    case 0x12: s = "1"; break;
    case 0x13: s = "0123456789"; break;
    case 0x14: s = L->cur; break;
    case 0x15: s = L->intl; break;
    case 0x1b: s = "0"; break;
    case 0x1c: s = "0"; break;
    case 0x1d: s = strchr(L->sdate, '/') ? "/" : strchr(L->sdate, '.') ? "." : "-"; break;
    case 0x1e: s = ":"; break;
    case 0x1f: s = L->sdate; break;
    case 0x20: s = L->ldate; break;
    case 0x1003: s = L->tfmt; break;
    case 0x21: case 0x22: s = L->sdate[0] == 'y' ? "2" : L->sdate[0] == 'd' ? "1" : "0"; break;
    case 0x23: s = strchr(L->tfmt, 'H') ? "1" : "0"; break;
    case 0x1005: s = L->tfmt[0] == 't' ? "1" : "0"; break;
    case 0x24: s = "1"; break;
    case 0x25: s = strstr(L->tfmt, "hh") || strstr(L->tfmt, "HH") ? "1" : "0"; break;
    case 0x26: s = strstr(L->sdate, "dd") ? "1" : "0"; break;
    case 0x27: s = strstr(L->sdate, "MM") ? "1" : "0"; break;
    case 0x28: s = "AM"; break;
    case 0x29: s = "PM"; break;
    case 0x50: s = ""; break;
    case 0x51: s = "-"; break;
    case 0x52: s = "3"; break;
    case 0x53: s = "0"; break;
    case 0x54: case 0x56: s = "1"; break;
    case 0x55: case 0x57: s = "0"; break;
    case 0x59: s = L->iso1; break;
    case 0x5a: s = L->c2; break;
    case 0x5c: case 0x6d: s = L->name; if (t == 0x6d) { snprintf(tmp, sizeof tmp, "%.2s", L->name); s = tmp; } break;
    case 0x67: s = L->iso3; break;
    case 0x68: s = L->c3; break;
    case 0x69: s = "NaN"; break;
    case 0x6a: s = "\xe2\x88\x9e"; break;
    case 0x6b: s = "-\xe2\x88\x9e"; break;
    case 0x6c: s = "Latn;"; break;
    case 0x70: s = "0"; break;
    case 0x73: s = "%"; break;
    case 0x74: s = "\xe2\x80\xb0"; break;
    case 0x1001: s = L->lang; break;
    case 0x1004: snprintf(tmp, sizeof tmp, "%u", L->ansi); s = tmp; break;
    case 0x1006: s = "MMMM yyyy"; break;
    case 0x1009: case 0x100b: s = "1"; break;
    case 0x100a: s = strcmp(L->c2, "US") && strcmp(L->c2, "CA") ? "9" : "1"; break;
    case 0x100c: s = strcmp(L->c2, "US") ? "0" : "6"; break;
    case 0x100d: s = "0"; break;
    case 0x100e: s = ""; break;
    case 0x1011: s = "10000"; break;
    case 0x1012: s = "37"; break;
    case 0x1010: s = "1"; break;
    case 0x1014: s = "1"; break;
    }
    if (!s && t >= 0x2a && t <= 0x30) s = days[(t - 0x2a + 1) % 7];
    if (!s && t >= 0x31 && t <= 0x37) { snprintf(tmp, sizeof tmp, "%.3s", days[(t - 0x31 + 1) % 7]); s = tmp; }
    if (!s && t >= 0x60 && t <= 0x66) { snprintf(tmp, sizeof tmp, "%.2s", days[(t - 0x60 + 1) % 7]); s = tmp; }
    if (!s && t >= 0x38 && t <= 0x43) s = months[t - 0x38];
    if (!s && t >= 0x44 && t <= 0x4f) { snprintf(tmp, sizeof tmp, "%.3s", months[t - 0x44]); s = tmp; }
    if (!s) return -1;
    if (type & 0x20000000) {
        uint32_t v = (uint32_t)strtoul(s, NULL, (t == 0x1 || t == 0x9) ? 16 : 10);
        if (cap >= 4) memcpy(out, &v, 4);
        return -2;
    }
    snprintf(out, cap, "%s", s);
    return 0;
}

static int locale_info(const locdef* L, uint32_t type, void* out, int cap, int wide) {
    if (!L) { SETERR(87); return 0; }
    char v[256];
    int r = locale_value(L, type, v, sizeof v);
    if (r == -1) { SETERR(1004); return 0; }
    if (r == -2) {
        int need = wide ? 2 : 4;
        if (!cap) return need;
        if (cap < need) { SETERR(122); return 0; }
        memcpy(out, v, 4);
        return need;
    }
    if (wide) {
        uint16_t w[256];
        int n = (int)k32_u2w(v, w, 256) + 1;
        if (!cap) return n;
        if (n > cap) { SETERR(122); return 0; }
        memcpy(out, w, (size_t)n * 2);
        return n;
    }
    uint16_t w[256];
    k32_u2w(v, w, 256);
    char a[512];
    int used;
    int n = wc2mb(L->ansi, 0, w, -1, (uint8_t*)a, sizeof a, NULL, &used);
    if (!cap) return n;
    if (n > cap) { SETERR(122); return 0; }
    memcpy(out, a, (size_t)n);
    return n;
}
static void h_GetLocaleInfoW(y0_ctx* c) { RET(c, (uint32_t)locale_info(loc_by_lcid((uint32_t)c->rcx), (uint32_t)c->rdx, (void*)c->r8, (int32_t)c->r9, 1)); }
static void h_GetLocaleInfoA(y0_ctx* c) { RET(c, (uint32_t)locale_info(loc_by_lcid((uint32_t)c->rcx), (uint32_t)c->rdx, (void*)c->r8, (int32_t)c->r9, 0)); }
static void h_GetLocaleInfoEx(y0_ctx* c) { RET(c, (uint32_t)locale_info(loc_by_name((const uint16_t*)c->rcx), (uint32_t)c->rdx, (void*)c->r8, (int32_t)c->r9, 1)); }
static void ver_language_name(y0_ctx* c, int wide) {
    uint32_t id = (uint32_t)c->rcx & 0xffff, cap = (uint32_t)c->r8;
    char name[160] = "Language Neutral";
    for (size_t i = 0; i < sizeof locs / sizeof *locs; i++) {
        if (locs[i].lcid == id && id >= 0x400) { snprintf(name, sizeof name, "%s (%s)", locs[i].lang, locs[i].ctry); break; }
        if (id == 0x7f && locs[i].lcid == 0x7f) { snprintf(name, sizeof name, "%s (%s)", locs[i].lang, locs[i].ctry); break; }
        if (id && id < 0x400 && id != 0x7f && (locs[i].lcid & 0x3ff) == id) { snprintf(name, sizeof name, "%s", locs[i].lang); break; }
    }
    uint16_t w[160];
    size_t n = k32_u2w(name, w, 160);
    if (!c->rdx || !cap) { RET(c, n); return; }
    if (n >= cap) n = cap - 1;
    if (wide) { memcpy((void*)c->rdx, w, n * 2); ((uint16_t*)c->rdx)[n] = 0; }
    else { n = (size_t)k32_w2a(w, (int)n, (char*)c->rdx, (int)cap - 1); ((char*)c->rdx)[n] = 0; }
    RET(c, n);
}
static void h_VerLanguageNameW(y0_ctx* c) { ver_language_name(c, 1); }
static void h_VerLanguageNameA(y0_ctx* c) { ver_language_name(c, 0); }
static void h_GetUserDefaultLCID(y0_ctx* c) { RET(c, user_loc()->lcid); }
static void h_GetSystemDefaultLCID(y0_ctx* c) { RET(c, user_loc()->lcid); }
static void h_GetUserDefaultLangID(y0_ctx* c) { RET(c, user_loc()->lcid & 0xffff); }
static void h_GetSystemDefaultLangID(y0_ctx* c) { RET(c, user_loc()->lcid & 0xffff); }
static void h_GetUserDefaultUILanguage(y0_ctx* c) { RET(c, ui_loc()->lcid & 0xffff); }
static void h_GetSystemDefaultUILanguage(y0_ctx* c) { RET(c, ui_loc()->lcid & 0xffff); }
static void h_GetThreadLocale(y0_ctx* c) { RET(c, thread_lcid ? thread_lcid : user_loc()->lcid); }
static void h_SetThreadLocale(y0_ctx* c) {
    uint32_t l = (uint32_t)c->rcx;
    const locdef* L = loc_by_lcid(l);
    if (!L || l == 0x7f) { SETERR(87); RET(c, 0); return; }
    thread_lcid = L->lcid;
    RET(c, 1);
}
static void h_GetThreadUILanguage(y0_ctx* c) { RET(c, thread_ui ? thread_ui : ui_loc()->lcid & 0xffff); }
static void h_SetThreadUILanguage(y0_ctx* c) {
    uint32_t l = (uint32_t)c->rcx & 0xffff;
    if (!l) { RET(c, thread_ui ? thread_ui : ui_loc()->lcid & 0xffff); return; }
    const locdef* L = loc_by_lcid(l);
    if (!L) { SETERR(87); RET(c, 0); return; }
    thread_ui = L->lcid & 0xffff;
    RET(c, thread_ui);
}
static int put_wstr(const char* s, uint16_t* out, int cap) {
    uint16_t w[128];
    int n = (int)k32_u2w(s, w, 128) + 1;
    if (!out || !cap) return n;
    if (n > cap) { SETERR(122); return 0; }
    memcpy(out, w, (size_t)n * 2);
    return n;
}
static void h_GetUserDefaultLocaleName(y0_ctx* c) { RET(c, (uint32_t)put_wstr(user_loc()->name, (uint16_t*)c->rcx, (int32_t)c->rdx)); }
static void h_GetSystemDefaultLocaleName(y0_ctx* c) { RET(c, (uint32_t)put_wstr(user_loc()->name, (uint16_t*)c->rcx, (int32_t)c->rdx)); }
static void h_LCIDToLocaleName(y0_ctx* c) {
    const locdef* L = loc_by_lcid((uint32_t)c->rcx);
    if (!L) { SETERR(87); RET(c, 0); return; }
    RET(c, (uint32_t)put_wstr(L->name, (uint16_t*)c->rdx, (int32_t)c->r8));
}
static void h_LocaleNameToLCID(y0_ctx* c) {
    const locdef* L = loc_by_name((const uint16_t*)c->rcx);
    if (!L) { SETERR(87); RET(c, 0); return; }
    RET(c, L->lcid);
}
static void h_IsValidLocale(y0_ctx* c) { RET(c, loc_by_lcid((uint32_t)c->rcx) != NULL); }
static void h_IsValidLocaleName(y0_ctx* c) { RET(c, loc_by_name((const uint16_t*)c->rcx) != NULL); }
static void h_ResolveLocaleName(y0_ctx* c) {
    const locdef* L = loc_by_name((const uint16_t*)c->rcx);
    if (!L) { if (c->rdx && c->r8) *(uint16_t*)c->rdx = 0; RET(c, 1); return; }
    RET(c, (uint32_t)put_wstr(L->name, (uint16_t*)c->rdx, (int32_t)c->r8));
}
static void enum_locales(y0_ctx* c, int mode) {
    for (size_t i = 0; i + 1 < sizeof locs / sizeof *locs; i++) {
        char b[32];
        uint16_t w[32];
        uint64_t a[3];
        if (mode == 2) { k32_u2w(locs[i].name, w, 32); a[0] = (uint64_t)w; a[1] = 1; a[2] = c->r8; }
        else {
            snprintf(b, sizeof b, "%08x", locs[i].lcid);
            if (mode == 1) { k32_u2w(b, w, 32); a[0] = (uint64_t)w; } else a[0] = (uint64_t)b;
        }
        if (!(uint32_t)y0_guest_call(c, c->rcx, mode == 2 ? 3 : 1, a)) break;
    }
    RET(c, 1);
}
static void h_EnumSystemLocalesA(y0_ctx* c) { enum_locales(c, 0); }
static void h_EnumSystemLocalesW(y0_ctx* c) { enum_locales(c, 1); }
static void h_EnumSystemLocalesEx(y0_ctx* c) { enum_locales(c, 2); }
static const locdef* proc_ui[8];
static int n_proc_ui;
static void ui_langs(y0_ctx* c, int which) {
    uint32_t flags = (uint32_t)c->rcx;
    uint32_t* num = (uint32_t*)c->rdx;
    uint16_t* buf = (uint16_t*)c->r8;
    uint32_t* len = (uint32_t*)c->r9;
    if (!num || !len || (flags & 0xc) == 0xc || (buf && !*len) || (!buf && *len)) { SETERR(87); RET(c, 0); return; }
    pthread_once(&user_once, user_init);
    const locdef* const* list = ui_locdef;
    int n = n_ui;
    if (which == 1) { list = proc_ui; n = n_proc_ui; }
    uint16_t out[512];
    uint32_t k = 0;
    for (int i = 0; i < n; i++) {
        char b[16];
        if (flags & 0x4) snprintf(b, sizeof b, "%04X", list[i]->lcid & 0xffff); else snprintf(b, sizeof b, "%s", list[i]->name);
        k += (uint32_t)k32_u2w(b, out + k, 32) + 1;
    }
    if (!n) out[k++] = 0;
    out[k++] = 0;
    if (n) *num = (uint32_t)n;
    if (!buf) { *len = k; SETERR(0); RET(c, 1); return; }
    if (*len < k) { *len = k; SETERR(122); RET(c, 0); return; }
    memcpy(buf, out, k * 2);
    *len = k;
    SETERR(0);
    RET(c, 1);
}
static void h_GetUserPreferredUILanguages(y0_ctx* c) { ui_langs(c, 0); }
static void h_GetThreadPreferredUILanguages(y0_ctx* c) { ui_langs(c, 0); }
static void h_GetProcessPreferredUILanguages(y0_ctx* c) { ui_langs(c, 1); }
static void h_GetSystemPreferredUILanguages(y0_ctx* c) { ui_langs(c, 0); }
static void set_ui(y0_ctx* c) {
    uint32_t flags = (uint32_t)c->rcx;
    const uint16_t* buf = (const uint16_t*)c->rdx;
    if (!buf) { n_proc_ui = 0; if (c->r8) *(uint32_t*)c->r8 = 0; RET(c, 1); return; }
    const locdef* got[8];
    int n = 0;
    for (const uint16_t* p = buf; *p && n < 8; p += k32_wlen(p) + 1) {
        const locdef* L = NULL;
        if (flags & 0x4) {
            char b[16];
            k32_w2u(p, b, sizeof b);
            L = loc_by_lcid((uint32_t)strtoul(b, NULL, 16));
        } else L = loc_by_name(p);
        if (!L) { SETERR(87); RET(c, 0); return; }
        got[n++] = L;
    }
    memcpy(proc_ui, got, sizeof(got[0]) * (size_t)n);
    n_proc_ui = n;
    if (c->r8) *(uint32_t*)c->r8 = (uint32_t)n;
    RET(c, 1);
}
static void h_SetProcessPreferredUILanguages(y0_ctx* c) { set_ui(c); }
static void h_SetThreadPreferredUILanguages(y0_ctx* c) { set_ui(c); }
static uint32_t geo_of(const char* c2) {
    for (size_t i = 0; i < sizeof geos / sizeof *geos; i++) if (!strcmp(geos[i].c2, c2)) return geos[i].geo;
    return 39070;
}
static void h_GetUserGeoID(y0_ctx* c) {
    uint32_t cls = (uint32_t)c->rcx;
    if (cls != 16) { RET(c, (uint32_t)-1); return; }
    RET(c, geo_of(user_loc()->c2));
}
static void h_GetUserDefaultGeoName(y0_ctx* c) { RET(c, (uint32_t)put_wstr(user_loc()->c2, (uint16_t*)c->rcx, (int32_t)c->rdx)); }
static void h_GetGeoInfoW(y0_ctx* c) {
    uint32_t id = (uint32_t)c->rcx, type = (uint32_t)c->rdx;
    const locdef* L = NULL;
    for (size_t g = 0; g < sizeof geos / sizeof *geos && !L; g++)
        if (geos[g].geo == id)
            for (size_t i = 0; i + 1 < NLOCS; i++) if (!strcmp(locs[i].c2, geos[g].c2)) { L = &locs[i]; break; }
    if (!L) { SETERR(87); RET(c, 0); return; }
    char b[64];
    switch (type) {
    case 1: snprintf(b, sizeof b, "%u", id); break;
    case 4: snprintf(b, sizeof b, "%s", L->c2); break;
    case 5: snprintf(b, sizeof b, "%s", L->c3); break;
    case 6: snprintf(b, sizeof b, "%s", L->name); break;
    case 7: snprintf(b, sizeof b, "%08x", L->lcid); break;
    case 8: case 9: snprintf(b, sizeof b, "%s", L->ctry); break;
    case 15: snprintf(b, sizeof b, "%s", L->intl); break;
    case 16: snprintf(b, sizeof b, "%s", L->cur); break;
    case 17: snprintf(b, sizeof b, "%s", L->c2); break;
    case 18: snprintf(b, sizeof b, "%u", id); break;
    default: SETERR(1004); RET(c, 0); return;
    }
    RET(c, (uint32_t)put_wstr(b, (uint16_t*)c->r8, (int32_t)c->r9));
}
static void h_IsValidLanguageGroup(y0_ctx* c) { RET(c, 1); }
static void h_NormalizeString(y0_ctx* c) {
    const uint16_t* s = (const uint16_t*)c->rdx;
    int n = (int32_t)c->r8;
    if (n < 0) n = (int)k32_wlen(s) + 1;
    CFMutableStringRef m = CFStringCreateMutable(NULL, 0);
    CFStringAppendCharacters(m, (const UniChar*)s, n);
    uint32_t form = (uint32_t)c->rcx;
    CFStringNormalize(m, form == 1 ? kCFStringNormalizationFormC : form == 2 ? kCFStringNormalizationFormD : form == 5 ? kCFStringNormalizationFormKC : kCFStringNormalizationFormKD);
    CFIndex l = CFStringGetLength(m);
    int cap = (int32_t)c->r9;
    if (!cap) { CFRelease(m); RET(c, (uint32_t)l); return; }
    if (l > cap) { CFRelease(m); SETERR(122); RET(c, 0); return; }
    CFStringGetCharacters(m, CFRangeMake(0, l), (UniChar*)ARG(c, 3));
    CFRelease(m);
    RET(c, (uint32_t)l);
}
static void h_IsNormalizedString(y0_ctx* c) {
    const uint16_t* s = (const uint16_t*)c->rdx;
    int n = (int32_t)c->r8;
    uint32_t form = (uint32_t)c->rcx;
    if (!s || (form != 1 && form != 2 && form != 5 && form != 6)) { SETERR(87); RET(c, 0); return; }
    if (n < 0) n = (int)k32_wlen(s);
    CFMutableStringRef m = CFStringCreateMutable(NULL, 0);
    CFStringAppendCharacters(m, (const UniChar*)s, n);
    CFStringNormalize(m, form == 1 ? kCFStringNormalizationFormC : form == 2 ? kCFStringNormalizationFormD : form == 5 ? kCFStringNormalizationFormKC : kCFStringNormalizationFormKD);
    CFIndex l = CFStringGetLength(m);
    int same = l == n;
    for (CFIndex i = 0; same && i < l; i++) same = CFStringGetCharacterAtIndex(m, i) == s[i];
    CFRelease(m);
    SETERR(0);
    RET(c, same);
}

static int days_in(int y, int m) {
    static const int d[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return m == 2 && ((y % 4 == 0 && y % 100) || y % 400 == 0) ? 29 : d[m - 1];
}
static int dow_of(int y, int m, int d) {
    static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    if (m < 3) y--;
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}
int k32_st_valid(const uint16_t* st) {
    return st[0] >= 1601 && st[0] <= 30827 && st[1] >= 1 && st[1] <= 12 && st[3] >= 1 && st[3] <= days_in(st[0], st[1]) && st[4] < 24 && st[5] < 60 && st[6] < 60 && st[7] < 1000;
}
void k32_local_st(uint16_t* st) {
    time_t t = time(NULL);
    struct tm tm;
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    t = ts.tv_sec;
    localtime_r(&t, &tm);
    st[0] = (uint16_t)(tm.tm_year + 1900); st[1] = (uint16_t)(tm.tm_mon + 1); st[2] = (uint16_t)tm.tm_wday; st[3] = (uint16_t)tm.tm_mday;
    st[4] = (uint16_t)tm.tm_hour; st[5] = (uint16_t)tm.tm_min; st[6] = (uint16_t)tm.tm_sec; st[7] = (uint16_t)(ts.tv_nsec / 1000000);
}

static int fmt_picture(const char* pic, const uint16_t* st, int date, uint32_t tflags, char* out, size_t cap) {
    size_t o = 0;
    out[0] = 0;
    for (const char* p = pic; *p && o + 64 < cap;) {
        char ch = *p;
        if (ch == '\'') {
            p++;
            while (*p && o + 2 < cap) {
                if (*p == '\'') { if (p[1] == '\'') { out[o++] = '\''; p += 2; continue; } p++; break; }
                out[o++] = *p++;
            }
            continue;
        }
        int n = 1;
        while (p[n] == ch) n++;
        char tmp[64] = "";
        int handled = 1;
        if (date && ch == 'd') {
            if (n == 1) snprintf(tmp, sizeof tmp, "%u", st[3]);
            else if (n == 2) snprintf(tmp, sizeof tmp, "%02u", st[3]);
            else if (n == 3) snprintf(tmp, sizeof tmp, "%.3s", days[dow_of(st[0], st[1], st[3])]);
            else snprintf(tmp, sizeof tmp, "%s", days[dow_of(st[0], st[1], st[3])]);
        } else if (date && ch == 'M') {
            if (n == 1) snprintf(tmp, sizeof tmp, "%u", st[1]);
            else if (n == 2) snprintf(tmp, sizeof tmp, "%02u", st[1]);
            else if (n == 3) snprintf(tmp, sizeof tmp, "%.3s", months[st[1] - 1]);
            else snprintf(tmp, sizeof tmp, "%s", months[st[1] - 1]);
        } else if (date && ch == 'y') {
            if (n <= 2) snprintf(tmp, sizeof tmp, n == 1 ? "%u" : "%02u", st[0] % 100);
            else snprintf(tmp, sizeof tmp, "%u", st[0]);
        } else if (date && ch == 'g') snprintf(tmp, sizeof tmp, "A.D.");
        else if (!date && (ch == 'h' || ch == 'H')) {
            if (tflags & 1) { p += n; while (*p && *p != 'h' && *p != 'H' && *p != 't' && *p != '\'' && !(*p >= 'a' && *p <= 'z')) p++; continue; }
            unsigned h = st[4];
            if (ch == 'h' && !(tflags & 8)) { h %= 12; if (!h) h = 12; }
            snprintf(tmp, sizeof tmp, n == 1 ? "%u" : "%02u", h);
        } else if (!date && (ch == 'm' || ch == 's')) {
            if ((tflags & 1) || (ch == 's' && (tflags & 2))) {
                while (o && (out[o - 1] == ':' || out[o - 1] == '.')) o--;
                p += n;
                continue;
            }
            snprintf(tmp, sizeof tmp, n == 1 ? "%u" : "%02u", ch == 'm' ? st[5] : st[6]);
        } else if (!date && ch == 't') {
            if (tflags & 4 || tflags & 8) { while (o && out[o - 1] == ' ') o--; p += n; continue; }
            snprintf(tmp, sizeof tmp, "%.*s", n == 1 ? 1 : 2, st[4] < 12 ? "AM" : "PM");
        } else handled = 0;
        if (handled) { size_t l = strlen(tmp); memcpy(out + o, tmp, l); o += l; p += n; }
        else { for (int i = 0; i < n && o + 2 < cap; i++) out[o++] = ch; p += n; }
    }
    while (o && out[o - 1] == ' ') o--;
    out[o] = 0;
    return (int)o;
}
static int date_fmt(const locdef* L, uint32_t flags, const uint16_t* st_in, const char* pic, void* out, int cap, int wide, int date) {
    if (!L) { SETERR(87); return 0; }
    uint16_t st[8];
    if (st_in) {
        memcpy(st, st_in, 16);
        if (date ? !(st[0] >= 1601 && st[1] >= 1 && st[1] <= 12 && st[3] >= 1 && st[3] <= days_in(st[0], st[1])) : !(st[4] < 24 && st[5] < 60 && st[6] < 60 && st[7] < 1000)) { SETERR(87); return 0; }
    } else k32_local_st(st);
    const char* p = pic;
    if (!p) p = date ? ((flags & 2) ? L->ldate : (flags & 8) ? "MMMM yyyy" : L->sdate) : L->tfmt;
    char buf[512];
    fmt_picture(p, st, date, date ? 0 : flags, buf, sizeof buf);
    if (wide) {
        uint16_t w[512];
        int n = (int)k32_u2w(buf, w, 512) + 1;
        if (!cap) return n;
        if (n > cap) { SETERR(122); return 0; }
        memcpy(out, w, (size_t)n * 2);
        return n;
    }
    uint16_t w[512];
    k32_u2w(buf, w, 512);
    char a[1024];
    int used;
    int n = wc2mb(L->ansi, 0, w, -1, (uint8_t*)a, sizeof a, NULL, &used);
    if (!cap) return n;
    if (n > cap) { SETERR(122); return 0; }
    memcpy(out, a, (size_t)n);
    return n;
}
static void h_GetDateFormatA(y0_ctx* c) { RET(c, (uint32_t)date_fmt(loc_by_lcid((uint32_t)c->rcx), (uint32_t)c->rdx, (const uint16_t*)c->r8, (const char*)c->r9, (void*)ARG(c, 4), (int32_t)ARG(c, 5), 0, 1)); }
static void h_GetTimeFormatA(y0_ctx* c) { RET(c, (uint32_t)date_fmt(loc_by_lcid((uint32_t)c->rcx), (uint32_t)c->rdx, (const uint16_t*)c->r8, (const char*)c->r9, (void*)ARG(c, 4), (int32_t)ARG(c, 5), 0, 0)); }
static void wpic(y0_ctx* c, uint64_t pw, char* buf, const char** p) { if (pw) { k32_w2u((const uint16_t*)pw, buf, 512); *p = buf; } else *p = NULL; (void)c; }
static void h_GetDateFormatW(y0_ctx* c) { char b[512]; const char* p; wpic(c, c->r9, b, &p); RET(c, (uint32_t)date_fmt(loc_by_lcid((uint32_t)c->rcx), (uint32_t)c->rdx, (const uint16_t*)c->r8, p, (void*)ARG(c, 4), (int32_t)ARG(c, 5), 1, 1)); }
static void h_GetTimeFormatW(y0_ctx* c) { char b[512]; const char* p; wpic(c, c->r9, b, &p); RET(c, (uint32_t)date_fmt(loc_by_lcid((uint32_t)c->rcx), (uint32_t)c->rdx, (const uint16_t*)c->r8, p, (void*)ARG(c, 4), (int32_t)ARG(c, 5), 1, 0)); }
static void h_GetDateFormatEx(y0_ctx* c) { char b[512]; const char* p; wpic(c, c->r9, b, &p); RET(c, (uint32_t)date_fmt(loc_by_name((const uint16_t*)c->rcx), (uint32_t)c->rdx, (const uint16_t*)c->r8, p, (void*)ARG(c, 4), (int32_t)ARG(c, 5), 1, 1)); }
static void h_GetTimeFormatEx(y0_ctx* c) { char b[512]; const char* p; wpic(c, c->r9, b, &p); RET(c, (uint32_t)date_fmt(loc_by_name((const uint16_t*)c->rcx), (uint32_t)c->rdx, (const uint16_t*)c->r8, p, (void*)ARG(c, 4), (int32_t)ARG(c, 5), 1, 0)); }

static int num_fmt(const locdef* L, const char* val, const uint8_t* nf, char* out, size_t cap, int currency) {
    if (!L) { SETERR(87); return -1; }
    const char* s = val;
    int neg = 0;
    if (*s == '-') { neg = 1; s++; }
    char ip[128] = "", fp[128] = "";
    size_t ni = 0, nfp = 0;
    while (*s >= '0' && *s <= '9' && ni < 120) ip[ni++] = *s++;
    if (*s == '.') { s++; while (*s >= '0' && *s <= '9' && nfp < 120) fp[nfp++] = *s++; }
    if (*s || (!ni && !nfp)) { SETERR(87); return -1; }
    uint32_t digits = 2, lead = 1, grouping = 3, order = currency ? 0 : 1;
    const char *dec = L->dec, *thou = L->thou;
    char decb[16], thoub[16];
    if (nf) {
        digits = *(uint32_t*)nf;
        lead = *(uint32_t*)(nf + 4);
        grouping = *(uint32_t*)(nf + 8);
        k32_w2u(*(const uint16_t**)(nf + 16), decb, sizeof decb);
        k32_w2u(*(const uint16_t**)(nf + 24), thoub, sizeof thoub);
        dec = decb;
        thou = thoub;
        order = *(uint32_t*)(nf + 32);
    }
    char digs[260];
    snprintf(digs, sizeof digs, "%s%s", ip, fp);
    size_t total = ni + nfp;
    while (nfp < digits) { digs[total++] = '0'; digs[total] = 0; nfp++; }
    if (nfp > digits) {
        size_t keep = ni + digits;
        int up = digs[keep] >= '5';
        digs[keep] = 0;
        if (up) {
            long k = (long)keep - 1;
            while (k >= 0 && digs[k] == '9') digs[k--] = '0';
            if (k >= 0) digs[k]++;
            else { memmove(digs + 1, digs, keep + 1); digs[0] = '1'; ni++; }
        }
        nfp = digits;
    }
    char ipart[256] = "";
    size_t o = 0;
    size_t start = 0;
    while (start + 1 < ni && digs[start] == '0') start++;
    if (ni == 0 || (ni == 1 && digs[0] == '0' && !lead)) { if (lead) ipart[o++] = '0'; }
    else {
        size_t len = ni - start;
        for (size_t i = 0; i < len; i++) {
            ipart[o++] = digs[start + i];
            size_t rem = len - i - 1;
            if (grouping && rem && rem % grouping == 0) { size_t l = strlen(thou); memcpy(ipart + o, thou, l); o += l; }
        }
    }
    ipart[o] = 0;
    char body[300];
    if (digits) snprintf(body, sizeof body, "%s%s%.*s", ipart, dec, (int)digits, digs + ni);
    else snprintf(body, sizeof body, "%s", ipart);
    int allzero = 1;
    for (const char* q = digs; *q; q++) if (*q != '0') allzero = 0;
    if (allzero) neg = 0;
    if (currency) {
        if (neg) snprintf(out, cap, "(%s%s)", L->cur, body); else snprintf(out, cap, "%s%s", L->cur, body);
    } else if (neg) {
        if (order == 0) snprintf(out, cap, "(%s)", body);
        else if (order == 2) snprintf(out, cap, "- %s", body);
        else if (order == 3) snprintf(out, cap, "%s-", body);
        else if (order == 4) snprintf(out, cap, "%s -", body);
        else snprintf(out, cap, "-%s", body);
    } else snprintf(out, cap, "%s", body);
    return (int)strlen(out);
}
static int put_out(const char* s, void* out, int cap, int wide) {
    if (wide) {
        uint16_t w[512];
        int n = (int)k32_u2w(s, w, 512) + 1;
        if (!cap) return n;
        if (n > cap) { SETERR(122); return 0; }
        memcpy(out, w, (size_t)n * 2);
        return n;
    }
    int n = (int)strlen(s) + 1;
    if (!cap) return n;
    if (n > cap) { SETERR(122); return 0; }
    memcpy(out, s, (size_t)n);
    return n;
}
static void h_GetNumberFormatA(y0_ctx* c) {
    char b[512];
    if (num_fmt(loc_by_lcid((uint32_t)c->rcx), (const char*)c->r8, NULL, b, sizeof b, 0) < 0) { RET(c, 0); return; }
    RET(c, (uint32_t)put_out(b, (void*)ARG(c, 4), (int32_t)ARG(c, 5), 0));
}
static void num_w(y0_ctx* c, const locdef* L, int cur) {
    W2U(c->r8, v);
    char b[512];
    if (num_fmt(L, v, (const uint8_t*)c->r9, b, sizeof b, cur) < 0) { RET(c, 0); return; }
    RET(c, (uint32_t)put_out(b, (void*)ARG(c, 4), (int32_t)ARG(c, 5), 1));
}
static void h_GetNumberFormatW(y0_ctx* c) { num_w(c, loc_by_lcid((uint32_t)c->rcx), 0); }
static void h_GetNumberFormatEx(y0_ctx* c) { num_w(c, loc_by_name((const uint16_t*)c->rcx), 0); }
static void h_GetCurrencyFormatW(y0_ctx* c) { c->r9 = 0; num_w(c, loc_by_lcid((uint32_t)c->rcx), 1); }
static void h_GetCurrencyFormatEx(y0_ctx* c) { c->r9 = 0; num_w(c, loc_by_name((const uint16_t*)c->rcx), 1); }

static const struct { uint32_t code; const char* msg; } sysmsg[] = {
    { 0, "The operation completed successfully." }, { 1, "Incorrect function." }, { 2, "The system cannot find the file specified." },
    { 3, "The system cannot find the path specified." }, { 4, "The system cannot open the file." }, { 5, "Access is denied." },
    { 6, "The handle is invalid." }, { 8, "Not enough memory resources are available to process this command." }, { 13, "The data is invalid." },
    { 14, "Not enough memory resources are available to complete this operation." }, { 15, "The system cannot find the drive specified." },
    { 18, "There are no more files." }, { 32, "The process cannot access the file because it is being used by another process." },
    { 38, "Reached the end of the file." }, { 50, "The request is not supported." }, { 80, "The file exists." }, { 87, "The parameter is incorrect." },
    { 109, "The pipe has been ended." }, { 112, "There is not enough space on the disk." }, { 122, "The data area passed to a system call is too small." },
    { 123, "The filename, directory name, or volume label syntax is incorrect." }, { 126, "The specified module could not be found." },
    { 127, "The specified procedure could not be found." }, { 145, "The directory is not empty." },
    { 183, "Cannot create a file when that file already exists." }, { 203, "The system could not find the environment option that was entered." },
    { 258, "The wait operation timed out." }, { 259, "No more data is available." }, { 487, "Attempt to access invalid address." },
    { 995, "The I/O operation has been aborted because of either a thread exit or an application request." },
    { 996, "Overlapped I/O event is not in a signaled state." }, { 997, "Overlapped I/O operation is in progress." },
    { 998, "Invalid access to memory location." }, { 1004, "Invalid flags." },
    { 1113, "No mapping for the Unicode character exists in the target multi-byte code page." }, { 1168, "Element not found." },
    { 1460, "This operation returned because the timeout period expired." },
    { 10054, "An existing connection was forcibly closed by the remote host." },
    { 10060, "A connection attempt failed because the connected party did not properly respond after a period of time, or established connection failed because connected host has failed to respond." },
    { 10061, "No connection could be made because the target machine actively refused it." },
};

static int format_message(uint32_t flags, const char* src, uint32_t id, char* out, size_t cap, uint64_t args, int wide) {
    char tmpl[2048];
    if (flags & 0x400) snprintf(tmpl, sizeof tmpl, "%s", src);
    else if (flags & 0x1000) {
        const char* m = NULL;
        for (size_t i = 0; i < sizeof sysmsg / sizeof *sysmsg; i++) if (sysmsg[i].code == id) m = sysmsg[i].msg;
        if (!m) { SETERR(317); return -1; }
        snprintf(tmpl, sizeof tmpl, "%s%%n", m);
    } else { SETERR(317); return -1; }
    int ignore = (flags & 0x200) != 0, arr = (flags & 0x2000) != 0;
    const uint64_t* av = !args ? NULL : arr ? (const uint64_t*)args : *(const uint64_t**)args;
    size_t o = 0;
    for (const char* p = tmpl; *p && o + 8 < cap;) {
        if (*p != '%') {
            if ((flags & 0xff) == 0xff && (*p == '\r' || *p == '\n')) { p++; continue; }
            out[o++] = *p++;
            continue;
        }
        p++;
        if (!*p) break;
        if (*p == 'n') { out[o++] = '\r'; out[o++] = '\n'; p++; continue; }
        if (*p == '0') break;
        if (*p == 'r') { out[o++] = '\r'; p++; continue; }
        if (*p == 't') { out[o++] = '\t'; p++; continue; }
        if (*p < '1' || *p > '9') { out[o++] = *p++; continue; }
        const char* start = p - 1;
        int n = *p++ - '0';
        if (*p >= '0' && *p <= '9') n = n * 10 + (*p++ - '0');
        char fmt[32] = "s";
        if (*p == '!') {
            const char* e = strchr(p + 1, '!');
            if (e) { snprintf(fmt, sizeof fmt, "%.*s", (int)(e - p - 1), p + 1); p = e + 1; }
        }
        if (ignore || !av) { size_t l = (size_t)(p - start); if (o + l < cap) { memcpy(out + o, start, l); o += l; } continue; }
        uint64_t v = av[n - 1];
        char piece[1024];
        char cf[40];
        size_t fl = strlen(fmt);
        char conv = fmt[fl - 1];
        int is_wide_str = (conv == 's' && wide) || (conv == 'S' && !wide) || strstr(fmt, "ls") || strstr(fmt, "ws");
        if (conv == 's' || conv == 'S') {
            char sv[1024];
            if (!v) snprintf(sv, sizeof sv, "(null)");
            else if (is_wide_str) k32_w2u((const uint16_t*)v, sv, sizeof sv);
            else snprintf(sv, sizeof sv, "%s", (const char*)v);
            snprintf(cf, sizeof cf, "%%%.*ss", (int)(fl - 1), fmt);
            char* q = strstr(cf, "l");
            if (q && q[1] == 's') memmove(q, q + 1, strlen(q));
            snprintf(piece, sizeof piece, cf, sv);
        } else {
            char f2[40];
            size_t k = 0;
            for (size_t i = 0; i + 1 < fl && k < 30; i++) {
                if (!strncmp(fmt + i, "I64", 3)) { f2[k++] = 'l'; f2[k++] = 'l'; i += 2; continue; }
                if (fmt[i] == 'I' || fmt[i] == 'h' || fmt[i] == 'l' || fmt[i] == 'w') continue;
                f2[k++] = fmt[i];
            }
            f2[k] = 0;
            int ll = strstr(fmt, "I64") != NULL;
            if (conv == 'c' || conv == 'C') { snprintf(cf, sizeof cf, "%%%sc", f2); snprintf(piece, sizeof piece, cf, (int)(uint8_t)v); }
            else if (ll || conv == 'p') { snprintf(cf, sizeof cf, "%%%sll%c", f2, conv == 'p' ? 'X' : conv); snprintf(piece, sizeof piece, cf, (unsigned long long)v); }
            else if (conv == 'd' || conv == 'i') { snprintf(cf, sizeof cf, "%%%sd", f2); snprintf(piece, sizeof piece, cf, (int)(uint32_t)v); }
            else { snprintf(cf, sizeof cf, "%%%s%c", f2, conv); snprintf(piece, sizeof piece, cf, (unsigned)(uint32_t)v); }
        }
        size_t l = strlen(piece);
        if (o + l >= cap) l = cap - o - 1;
        memcpy(out + o, piece, l);
        o += l;
    }
    out[o] = 0;
    return (int)o;
}
static void fmt_msg(y0_ctx* c, int wide) {
    uint32_t flags = (uint32_t)c->rcx;
    char src[2048] = "";
    if ((flags & 0x400) && c->rdx) { if (wide) k32_w2u((const uint16_t*)c->rdx, src, sizeof src); else snprintf(src, sizeof src, "%s", (const char*)c->rdx); }
    char out[8192];
    int n = format_message(flags, src, (uint32_t)c->r8, out, sizeof out, ARG(c, 6), wide);
    if (n < 0) { RET(c, 0); return; }
    uint32_t sz = (uint32_t)ARG(c, 5);
    uint64_t buf = ARG(c, 4);
    if (wide) {
        uint16_t* w = malloc(((size_t)n + 1) * 2 + 2);
        size_t wn = k32_u2w(out, w, (size_t)n + 2);
        if (flags & 0x100) {
            size_t need = wn + 1 > sz ? wn + 1 : sz;
            uint16_t* p = k32_alloc(0x100000, need * 2, 0);
            memcpy(p, w, (wn + 1) * 2);
            *(uint64_t*)buf = (uint64_t)p;
        } else {
            if (wn + 1 > sz) { free(w); SETERR(122); RET(c, 0); return; }
            memcpy((void*)buf, w, (wn + 1) * 2);
        }
        free(w);
        RET(c, wn);
        return;
    }
    uint16_t w[8192];
    k32_u2w(out, w, 8192);
    char a[8192];
    int used;
    int an = wc2mb(0, 0, w, -1, (uint8_t*)a, sizeof a, NULL, &used) - 1;
    if (flags & 0x100) {
        size_t need = (size_t)an + 1 > sz ? (size_t)an + 1 : sz;
        char* p = k32_alloc(0x100000, need, 0);
        memcpy(p, a, (size_t)an + 1);
        *(uint64_t*)buf = (uint64_t)p;
    } else {
        if ((uint32_t)an + 1 > sz) { SETERR(122); RET(c, 0); return; }
        memcpy((void*)buf, a, (size_t)an + 1);
    }
    RET(c, (uint32_t)an);
}
static void h_FormatMessageA(y0_ctx* c) { fmt_msg(c, 0); }
static void h_FormatMessageW(y0_ctx* c) { fmt_msg(c, 1); }

static int wsprintf_impl(char* out, int wide_out, const void* fmtp, const uint64_t* args, int va) {
    char fmt[2048];
    if (wide_out) k32_w2u((const uint16_t*)fmtp, fmt, sizeof fmt); else snprintf(fmt, sizeof fmt, "%s", (const char*)fmtp);
    size_t o = 0;
    int ai = 0;
    (void)va;
    for (const char* p = fmt; *p && o < 1023;) {
        if (*p != '%') { out[o++] = *p++; continue; }
        const char* st = p++;
        if (*p == '%') { out[o++] = '%'; p++; continue; }
        char spec[32];
        size_t k = 0;
        spec[k++] = '%';
        while ((*p == '-' || *p == '#' || *p == '0') && k < 20) spec[k++] = *p++;
        while (*p >= '0' && *p <= '9' && k < 20) spec[k++] = *p++;
        if (*p == '.') { spec[k++] = *p++; while (*p >= '0' && *p <= '9' && k < 26) spec[k++] = *p++; }
        int l64 = 0, wide = 0, nar = 0;
        if (*p == 'l') { p++; wide = 1; }
        else if (*p == 'h') { p++; nar = 1; }
        else if (!strncmp(p, "I64", 3)) { p += 3; l64 = 1; }
        char conv = *p++;
        char piece[1024] = "";
        uint64_t v = args[ai++];
        switch (conv) {
        case 'd': case 'i': if (l64) { spec[k++] = 'l'; spec[k++] = 'l'; } spec[k++] = 'd'; spec[k] = 0; if (l64) snprintf(piece, sizeof piece, spec, (long long)v); else snprintf(piece, sizeof piece, spec, (int)(uint32_t)v); break;
        case 'u': case 'x': case 'X': if (l64) { spec[k++] = 'l'; spec[k++] = 'l'; } spec[k++] = conv; spec[k] = 0; if (l64) snprintf(piece, sizeof piece, spec, (unsigned long long)v); else snprintf(piece, sizeof piece, spec, (unsigned)(uint32_t)v); break;
        case 'p': snprintf(piece, sizeof piece, "%016llX", (unsigned long long)v); break;
        case 'c': case 'C': snprintf(piece, sizeof piece, "%c", (int)(uint8_t)v); break;
        case 's': case 'S': {
            int ws = (conv == 'S') ^ wide_out ^ 0;
            if (wide) ws = 1;
            if (nar) ws = 0;
            char sv[1024];
            if (!v) snprintf(sv, sizeof sv, "(null)");
            else if (ws) k32_w2u((const uint16_t*)v, sv, sizeof sv);
            else snprintf(sv, sizeof sv, "%s", (const char*)v);
            spec[k++] = 's';
            spec[k] = 0;
            snprintf(piece, sizeof piece, spec, sv);
            break;
        }
        default: snprintf(piece, sizeof piece, "%.*s", (int)(p - st), st); ai--; break;
        }
        size_t l = strlen(piece);
        if (o + l > 1023) l = 1023 - o;
        memcpy(out + o, piece, l);
        o += l;
    }
    out[o] = 0;
    return (int)o;
}
static void wsprintf_ret(y0_ctx* c, const char* s, int n, int wide) {
    if (wide) { size_t wn = k32_u2w(s, (uint16_t*)c->rcx, 1025); RET(c, wn); return; }
    memcpy((char*)c->rcx, s, (size_t)n + 1);
    RET(c, n);
}
static void h_wsprintfA(y0_ctx* c) {
    uint64_t a[64];
    a[0] = c->r8; a[1] = c->r9;
    for (int i = 2; i < 64; i++) a[i] = *(uint64_t*)(c->rsp + 8 + 8 * (i + 2));
    char out[1100];
    int n = wsprintf_impl(out, 0, (const void*)c->rdx, a, 0);
    wsprintf_ret(c, out, n, 0);
}
static void h_wsprintfW(y0_ctx* c) {
    uint64_t a[64];
    a[0] = c->r8; a[1] = c->r9;
    for (int i = 2; i < 64; i++) a[i] = *(uint64_t*)(c->rsp + 8 + 8 * (i + 2));
    char out[1100];
    int n = wsprintf_impl(out, 1, (const void*)c->rdx, a, 0);
    wsprintf_ret(c, out, n, 1);
}
static void h_wvsprintfA(y0_ctx* c) { char out[1100]; int n = wsprintf_impl(out, 0, (const void*)c->rdx, (const uint64_t*)c->r8, 1); wsprintf_ret(c, out, n, 0); }
static void h_wvsprintfW(y0_ctx* c) { char out[1100]; int n = wsprintf_impl(out, 1, (const void*)c->rdx, (const uint64_t*)c->r8, 1); wsprintf_ret(c, out, n, 1); }

#define X(n) { "kernel32", #n, h_##n },
#define U(n) { "user32", #n, h_##n },
const y0_export y0_k32nls_exports[] = {
    X(MultiByteToWideChar) X(WideCharToMultiByte) X(GetACP) X(GetOEMCP) X(IsValidCodePage) X(GetCPInfo) X(GetCPInfoExA) X(GetCPInfoExW)
    X(IsDBCSLeadByte) X(IsDBCSLeadByteEx) X(CompareStringW) X(CompareStringEx) X(CompareStringA) X(CompareStringOrdinal) X(lstrcmpW)
    X(lstrcmpiW) X(lstrcmpA) X(lstrcmpiA) X(lstrlenA) X(lstrlenW) X(lstrcpyA) X(lstrcpyW) X(lstrcpynA) X(lstrcpynW) X(lstrcatA) X(lstrcatW)
    X(LCMapStringW) X(LCMapStringEx) X(LCMapStringA) X(GetStringTypeW) X(GetStringTypeExW) X(GetStringTypeA) X(GetStringTypeExA)
    X(FoldStringW) X(GetLocaleInfoW) X(GetLocaleInfoA) X(GetLocaleInfoEx) X(GetUserDefaultLCID) X(GetSystemDefaultLCID)
    X(GetUserDefaultLangID) X(GetSystemDefaultLangID) X(GetUserDefaultUILanguage) X(GetSystemDefaultUILanguage) X(GetThreadLocale)
    X(SetThreadLocale) X(GetThreadUILanguage) X(SetThreadUILanguage) X(GetUserDefaultLocaleName) X(GetSystemDefaultLocaleName)
    X(LCIDToLocaleName) X(LocaleNameToLCID) X(IsValidLocale) X(IsValidLocaleName) X(ResolveLocaleName) X(EnumSystemLocalesA)
    X(EnumSystemLocalesW) X(EnumSystemLocalesEx) X(GetUserPreferredUILanguages) X(GetThreadPreferredUILanguages)
    X(GetProcessPreferredUILanguages) X(GetSystemPreferredUILanguages) X(SetProcessPreferredUILanguages) X(SetThreadPreferredUILanguages)
    X(GetUserGeoID) X(GetUserDefaultGeoName) X(GetGeoInfoW) X(IsValidLanguageGroup) X(NormalizeString) X(IsNormalizedString) X(GetDateFormatA) X(GetTimeFormatA)
    X(GetDateFormatW) X(GetTimeFormatW) X(GetDateFormatEx) X(GetTimeFormatEx) X(GetNumberFormatA) X(GetNumberFormatW) X(GetNumberFormatEx)
    X(GetCurrencyFormatW) X(GetCurrencyFormatEx) X(FormatMessageA) X(FormatMessageW) X(VerLanguageNameW) X(VerLanguageNameA)
    { "version", "VerLanguageNameW", h_VerLanguageNameW }, { "version", "VerLanguageNameA", h_VerLanguageNameA },
    U(CharUpperA) U(CharLowerA) U(CharUpperW) U(CharLowerW) U(CharUpperBuffA) U(CharLowerBuffA) U(CharUpperBuffW) U(CharLowerBuffW)
    U(CharNextA) U(CharNextW) U(CharPrevA) U(CharPrevW) U(IsCharAlphaW) U(IsCharAlphaA) U(IsCharAlphaNumericW) U(IsCharAlphaNumericA)
    U(IsCharUpperW) U(IsCharUpperA) U(IsCharLowerW) U(IsCharLowerA) U(wsprintfA) U(wsprintfW) U(wvsprintfA) U(wvsprintfW)
};
const size_t y0_k32nls_nexports = sizeof y0_k32nls_exports / sizeof y0_k32nls_exports[0];

int k32_a2w(const char* s, int n, uint16_t* out, int cap) { return n ? mb2wc(0, 0, (const uint8_t*)s, n, out, cap) : 0; }
int k32_w2a(const uint16_t* s, int n, char* out, int cap) { return n ? wc2mb(0, 0, s, n, (uint8_t*)out, cap, NULL, NULL) : 0; }
