#include <windows.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static FILE* lg;
#define L(...) (fprintf(lg, __VA_ARGS__), fputc('\n', lg))

static const char* S(const char* s) { return s ? s : "(null)"; }

static void test_setlocale(void) {
    L("query %s", S(setlocale(LC_ALL, NULL)));
    L("cp C %u max %d", ___lc_codepage_func(), (int)MB_CUR_MAX);
    wchar_t w = 0;
    L("C mbtowc 80 %d %x", mbtowc(&w, "\x80", 1), w);
    L("C wctomb 100 %d", wctomb((char[8]){ 0 }, 0x100));
    L("empty %s", S(setlocale(LC_ALL, "")));
    L("cp empty %u max %d", ___lc_codepage_func(), (int)MB_CUR_MAX);
    L("utf8 %s", S(setlocale(LC_ALL, ".utf8")));
    L("cp utf8 %u max %d", ___lc_codepage_func(), (int)MB_CUR_MAX);
    L("utf8 mblen %d %d", mblen("\xc3\xa9", 2), mblen("\xc3", 1));
    w = 0;
    L("utf8 mbtowc %d %x", mbtowc(&w, "\xe2\x82\xac", 3), w);
    wchar_t ws[8] = { 0 };
    L("utf8 mbstowcs %d %x %x", (int)mbstowcs(ws, "a\xc3\xa9", 8), ws[0], ws[1]);
    char mb[8] = { 0 };
    L("utf8 wcstombs %d %02x %02x", (int)wcstombs(mb, L"\xe9", 8), (unsigned char)mb[0], (unsigned char)mb[1]);
    L("UTF-8 upper %s", S(setlocale(LC_ALL, ".UTF-8")));
    L("de-DE %s", S(setlocale(LC_ALL, "de-DE")));
    char b[64];
    snprintf(b, sizeof b, "%.2f %g", 1.5, 2.25);
    L("de printf %s", b);
    char* e;
    double v = strtod("2,5x", &e);
    L("de strtod %d rest %s", (int)(v * 10), e);
    v = strtod("3.5", &e);
    L("de strtod dot %d rest %s", (int)(v * 10), e);
    L("de atof %d", (int)(atof("7,25") * 100));
    struct lconv* lc = localeconv();
    L("de lconv dec %s thou %s grouping %d", lc->decimal_point, lc->thousands_sep, lc->grouping[0]);
    L("numeric C %s", S(setlocale(LC_NUMERIC, "C")));
    L("all mixed %s", S(setlocale(LC_ALL, NULL)));
    snprintf(b, sizeof b, "%.1f", 0.5);
    L("mixed printf %s", b);
    L("ctype %s", S(setlocale(LC_CTYPE, NULL)));
    L("German_Germany %s", S(setlocale(LC_ALL, "German_Germany")));
    L("German %s", S(setlocale(LC_ALL, "German")));
    L("french utf8 %s", S(setlocale(LC_ALL, "fr-FR.UTF-8")));
    L("bogus %s", S(setlocale(LC_ALL, "xx-YY")));
    L("after bogus %s", S(setlocale(LC_ALL, NULL)));
    L("japan %s", S(setlocale(LC_ALL, "Japanese_Japan.932")));
    L("cp japan %u max %d", ___lc_codepage_func(), (int)MB_CUR_MAX);
    L("sjis mblen %d %d", mblen("\x82\xa0", 2), mblen("a", 1));
    w = 0;
    L("sjis mbtowc %d %x", mbtowc(&w, "\x82\xa0", 2), w);
    L("ja-JP %s", S(setlocale(LC_ALL, "ja-JP")));
    L("dot1252 %s", S(setlocale(LC_ALL, ".1252")));
    L("bad cp %s", S(setlocale(LC_ALL, ".1200")));
    L("bad cat %s", S(setlocale(77, "C")));
    L("C %s", S(setlocale(LC_ALL, "C")));
    wchar_t* wl = _wsetlocale(LC_ALL, L"en-US");
    L("wsetlocale %ls", wl ? wl : L"(null)");
    setlocale(LC_ALL, "C");
}

static void test_nls(void) {
    wchar_t b[200];
    L("user locale %d %ls", GetUserDefaultLocaleName(b, 200), b);
    L("lcid %x lang %x ui %x thread %x", (unsigned)GetUserDefaultLCID(), GetUserDefaultLangID(), GetUserDefaultUILanguage(), (unsigned)GetThreadLocale());
    L("set thread de %d now %x", SetThreadLocale(0x407), (unsigned)GetThreadLocale());
    SetLastError(0);
    L("set thread bogus %d err %lu", SetThreadLocale(0x12345), GetLastError());
    SetThreadLocale(GetUserDefaultLCID());
    L("set ui de %x get %x", SetThreadUILanguage(0x407), GetThreadUILanguage());
    L("set ui 0 %x", SetThreadUILanguage(0));
    ULONG n = 0, len = 0;
    L("ui langs size %d", GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &n, NULL, &len));
    L("ui langs n %lu len %lu", n, len);
    ULONG cap = 200;
    L("ui langs %d %ls", GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &n, b, &cap), b);
    cap = 200;
    L("ui ids %d %ls", GetUserPreferredUILanguages(MUI_LANGUAGE_ID, &n, b, &cap), b);
    cap = 1;
    SetLastError(0);
    L("ui small %d err %lu need %lu", GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &n, b, &cap), GetLastError(), cap);
    cap = 200;
    L("process ui none %d n %lu len %lu", GetProcessPreferredUILanguages(MUI_LANGUAGE_NAME, &n, b, &cap), n, cap);
    ULONG set = 0;
    L("set process ui %d n %lu", SetProcessPreferredUILanguages(MUI_LANGUAGE_NAME, L"de-DE\0", &set), set);
    cap = 200;
    L("process ui %d n %lu %ls", GetProcessPreferredUILanguages(MUI_LANGUAGE_NAME, &n, b, &cap), n, b);
    SetProcessPreferredUILanguages(MUI_LANGUAGE_NAME, NULL, NULL);
    GEOID g = GetUserGeoID(GEOCLASS_NATION);
    L("geo %ld", (long)g);
    L("geo iso2 %d %ls", GetGeoInfoW(g, GEO_ISO2, b, 200, 0), b);
    L("geo iso3 %d %ls", GetGeoInfoW(g, GEO_ISO3, b, 200, 0), b);
    L("geo de iso2 %d %ls", GetGeoInfoW(94, GEO_ISO2, b, 200, 0), b);
    L("geo nation %d %ls", GetGeoInfoW(94, GEO_NATION, b, 200, 0), b);
    L("norm nfc %d", IsNormalizedString(NormalizationC, L"e\x301", -1));
    L("norm nfd %d", IsNormalizedString(NormalizationD, L"e\x301", -1));
    L("norm plain %d", IsNormalizedString(NormalizationC, L"abc", 3));
}

int main(void) {
    lg = fopen("y32.log", "w");
    L("== setlocale");
    test_setlocale();
    L("== nls");
    test_nls();
    L("== done");
    fclose(lg);
    return 0;
}
