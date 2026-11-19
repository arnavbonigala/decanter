#include <windows.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <float.h>
#include <fenv.h>
#include <math.h>
#include <signal.h>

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

static int sig_seen, fpe_code;
static void on_int(int s) { sig_seen = s; }
static void on_fpe(int s, int code) { sig_seen = s; fpe_code = code; }
typedef int (*fe_i)(int);
typedef int (*fe_v)(void);
typedef int (*fe_p)(fenv_t*);
typedef int (*fe_cp)(const fenv_t*);
static fe_i p_fesetround, p_fetestexcept, p_feclearexcept;
static fe_v p_fegetround;
static fe_p p_fegetenv;
static fe_cp p_fesetenv;
#undef FE_UPWARD
#undef FE_DOWNWARD
#undef FE_TONEAREST
#undef FE_DIVBYZERO
#undef FE_ALL_EXCEPT
#define FE_UPWARD 0x200
#define FE_DOWNWARD 0x100
#define FE_TONEAREST 0
#define FE_DIVBYZERO 0x8
#define FE_ALL_EXCEPT 0x1f
#define fesetround p_fesetround
#define fetestexcept p_fetestexcept
#define feclearexcept p_feclearexcept
#define fegetround p_fegetround
#define fegetenv p_fegetenv
#define fesetenv p_fesetenv
static void test_fp(void) {
    HMODULE u = GetModuleHandleA("ucrtbase.dll");
    if (!u) u = LoadLibraryA("ucrtbase.dll");
    p_fesetround = (fe_i)GetProcAddress(u, "fesetround");
    p_fetestexcept = (fe_i)GetProcAddress(u, "fetestexcept");
    p_feclearexcept = (fe_i)GetProcAddress(u, "feclearexcept");
    p_fegetround = (fe_v)GetProcAddress(u, "fegetround");
    p_fegetenv = (fe_p)GetProcAddress(u, "fegetenv");
    p_fesetenv = (fe_cp)GetProcAddress(u, "fesetenv");
    L("controlfp default %x", _controlfp(0, 0));
    L("chop %x", _controlfp(_RC_CHOP, _MCW_RC) & _MCW_RC);
    L("round down %x", _controlfp(_RC_DOWN, _MCW_RC) & _MCW_RC);
    volatile double x = 2.5, y = -2.5;
    L("rint down %d %d", (int)rint(x), (int)rint(y));
    _controlfp(_RC_NEAR, _MCW_RC);
    L("fegetround %x", fegetround());
    L("fesetround up %d now %x", fesetround(FE_UPWARD), fegetround());
    L("rint up %d %d", (int)rint(x), (int)rint(y));
    L("fesetround bad %d", fesetround(12345));
    fesetround(FE_TONEAREST);
    L("rint near %d", (int)rint(x));
    volatile double tiny = 1e-310, one = 1.0;
    L("denormal kept %d", tiny * one != 0);
    L("flush %x", _controlfp(_DN_FLUSH, _MCW_DN) & _MCW_DN);
    L("denormal flushed %d", tiny * one == 0);
    _controlfp(_DN_SAVE, _MCW_DN);
    unsigned int cw = 0;
    L("controlfp_s pc %d", _controlfp_s(&cw, _PC_24, _MCW_PC));
    L("controlfp_s ok %d cw %x", _controlfp_s(&cw, 0, 0), cw);
    _clearfp();
    volatile double three = 3.0;
    volatile double q = one / three;
    (void)q;
    L("status inexact %d", (_statusfp() & _SW_INEXACT) != 0);
    L("clearfp had inexact %d", (_clearfp() & _SW_INEXACT) != 0);
    L("status clear %x", _statusfp() & 0x1f);
    L("fetest %x", fetestexcept(FE_ALL_EXCEPT));
    volatile double zero = 0.0;
    volatile double inf = one / zero;
    (void)inf;
    L("raised %x", fetestexcept(FE_ALL_EXCEPT));
    feclearexcept(FE_ALL_EXCEPT);
    fenv_t env;
    fegetenv(&env);
    fesetround(FE_DOWNWARD);
    fesetenv(&env);
    L("fesetenv restored %x", fegetround());
    _fpreset();
    L("after fpreset %x", _controlfp(0, 0));
}
static void test_signal(void) {
    L("signal old %d", (int)(INT_PTR)signal(SIGINT, on_int));
    L("raise %d seen %d", raise(SIGINT), sig_seen);
    L("handler reset %d", signal(SIGINT, SIG_DFL) == SIG_DFL);
    errno = 0;
    L("bad signal %d errno %d", signal(99, on_int) == SIG_ERR, errno);
    L("bad raise %d", raise(99));
    signal(SIGFPE, (void (*)(int))on_fpe);
    sig_seen = 0;
    L("raise fpe %d seen %d code %x", raise(SIGFPE), sig_seen, fpe_code);
    L("fpe stays %d", signal(SIGFPE, SIG_DFL) == (void (*)(int))on_fpe);
    signal(SIGTERM, SIG_IGN);
    L("ignored raise %d", raise(SIGTERM));
}
static void test_sched(void) {
    HANDLE t = GetCurrentThread();
    L("prio highest %d get %d", SetThreadPriority(t, THREAD_PRIORITY_HIGHEST), GetThreadPriority(t));
    SetLastError(0);
    L("prio bad %d err %lu", SetThreadPriority(t, 7), GetLastError());
    L("bg begin %d", SetThreadPriority(t, THREAD_MODE_BACKGROUND_BEGIN));
    SetLastError(0);
    L("bg again %d err %lu", SetThreadPriority(t, THREAD_MODE_BACKGROUND_BEGIN), GetLastError());
    L("bg end %d", SetThreadPriority(t, THREAD_MODE_BACKGROUND_END));
    SetLastError(0);
    L("bg end again %d err %lu", SetThreadPriority(t, THREAD_MODE_BACKGROUND_END), GetLastError());
    SetThreadPriority(t, THREAD_PRIORITY_NORMAL);
    L("class high %d get %lx", SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS), GetPriorityClass(GetCurrentProcess()));
    SetLastError(0);
    L("class bad %d err %lu", SetPriorityClass(GetCurrentProcess(), 0x12), GetLastError());
    SetPriorityClass(GetCurrentProcess(), NORMAL_PRIORITY_CLASS);
    L("exec display %lx", SetThreadExecutionState(ES_CONTINUOUS | ES_DISPLAY_REQUIRED));
    L("exec clear %lx", SetThreadExecutionState(ES_CONTINUOUS));
    L("exec bad %lx", SetThreadExecutionState(0x1000));
}

int main(void) {
    lg = fopen("y32.log", "w");
    setvbuf(lg, NULL, _IONBF, 0);
    L("== setlocale");
    test_setlocale();
    L("== nls");
    test_nls();
    L("== fp");
    test_fp();
    L("== signal");
    test_signal();
    L("== sched");
    test_sched();
    L("== done");
    fclose(lg);
    return 0;
}
