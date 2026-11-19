#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <ctype.h>
#include <math.h>
#include <time.h>
#include <errno.h>
#include <setjmp.h>
#include <locale.h>
#include <stdarg.h>
#include <float.h>
#include <limits.h>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <process.h>
#include <direct.h>

static FILE* lg;
#define L(...) (fprintf(lg, __VA_ARGS__), fputc('\n', lg))

static int cmp_int(const void* a, const void* b) { return *(const int*)a - *(const int*)b; }
static int exits;
static void at_exit_fn(void) { exits++; }
static jmp_buf jb;
static int depth_jump(int d) { if (d == 0) longjmp(jb, 42); return depth_jump(d - 1) + 1; }
static int vsum(int n, ...) { va_list ap; va_start(ap, n); int s = 0; for (int i = 0; i < n; i++) s += va_arg(ap, int); va_end(ap); return s; }
static void vfmt(char* out, size_t cap, const char* f, ...) { va_list ap; va_start(ap, f); vsnprintf(out, cap, f, ap); va_end(ap); }

static void test_printf(void) {
    char b[256];
    snprintf(b, sizeof b, "%d %i %u %x %X %o %c %s %%", -5, 7, 3000000000u, 255, 255, 8, 'z', "str");
    L("ints '%s'", b);
    snprintf(b, sizeof b, "%5d|%-5d|%05d|%+d|% d|%.3d", 42, 42, 42, 42, 42, 7);
    L("widths '%s'", b);
    snprintf(b, sizeof b, "%lld %llu %llx %I64d %zu %p", -1234567890123ll, 18446744073709551615ull, 0xdeadbeefcafeull, 9000000000ll, (size_t)77, (void*)0x1234);
    L("longs '%s'", b);
    snprintf(b, sizeof b, "%f %.2f %e %.3E %g %g %g %a", 3.14159, 2.005, 12345.678, 0.000123, 0.0001, 100000.0, 1e20, 1.0);
    L("floats '%s'", b);
    snprintf(b, sizeof b, "%.0f %.1f %10.4f|%-10.2f|%+.1f", 0.5, 0.25, -3.5, 1.5, 2.0);
    L("float widths '%s'", b);
    snprintf(b, sizeof b, "%f %f %f", INFINITY, -INFINITY, NAN);
    L("specials '%s'", b);
    snprintf(b, sizeof b, "%*d|%-*s|%.*s", 6, 1, 4, "ab", 2, "xyz");
    L("star '%s'", b);
    snprintf(b, sizeof b, "%ls|%hs|%S", L"wide", "narrow", L"cap");
    L("wide args '%s'", b);
    int n = snprintf(b, 4, "abcdefgh");
    L("truncate %d '%s'", n, b);
    L("snprintf null %d", snprintf(NULL, 0, "%d", 12345));
    vfmt(b, sizeof b, "%s-%d-%.1f", "v", 9, 0.5);
    L("vsnprintf '%s'", b);
    wchar_t w[64];
    swprintf(w, 64, L"%d %ls %hs", 5, L"wide", "nar");
    L("swprintf '%ls' len %d", w, (int)wcslen(w));
    L("varargs %d", vsum(4, 1, 2, 3, 4));
}

static void test_scan(void) {
    int a = 0, b = 0;
    char s[32] = "";
    float f = 0;
    double d = 0;
    int n = sscanf("12 34 word 1.5 2.25", "%d %d %31s %f %lf", &a, &b, s, &f, &d);
    L("sscanf %d %d %d '%s' %.2f %.2f", n, a, b, s, f, d);
    unsigned x = 0;
    n = sscanf("ff:rest", "%x:%31s", &x, s);
    L("sscanf hex %d %u '%s'", n, x, s);
    L("sscanf fail %d", sscanf("abc", "%d", &a));
    L("sscanf eof %d", sscanf("", "%d", &a));
    char *e;
    long t1 = strtol("-123xyz", &e, 10);
    L("strtol %ld %ld %ld", t1, strtol("0x1f", NULL, 16), strtol("777", NULL, 8));
    L("strtol end '%s'", e);
    errno = 0;
    long big = strtol("99999999999999999999", NULL, 10);
    L("strtol overflow %d erange %d", big == LONG_MAX, errno == ERANGE);
    L("strtoul %lu", strtoul("4000000000", NULL, 10));
    L("strtoll %lld", strtoll("-9000000000000", NULL, 10));
    double d1 = strtod("3.25abc", &e);
    L("strtod %.4f %.1e", d1, strtod("1e-5", NULL));
    L("strtod end '%s'", e);
    L("atoi %d %d atof %.2f", atoi("  42z"), atoi("-7"), atof("2.75"));
    L("atoll %lld", atoll("123456789012"));
}

static void test_string(void) {
    char b[64];
    strcpy(b, "hello");
    strcat(b, " world");
    L("strcpy/cat '%s' len %d", b, (int)strlen(b));
    L("strcmp %d %d %d", strcmp("a", "b") < 0, strcmp("b", "a") > 0, strcmp("x", "x"));
    L("strncmp %d stricmp %d strnicmp %d", strncmp("abcd", "abcz", 3), _stricmp("HeLLo", "hello"), _strnicmp("ABCx", "abcy", 3));
    L("strchr '%s' strrchr '%s' strstr '%s'", strchr(b, 'o'), strrchr(b, 'o'), strstr(b, "wor"));
    L("strspn %d strcspn %d", (int)strspn("aabbc", "ab"), (int)strcspn("hello", "l"));
    char t[] = "a,b,,c";
    char* tok = strtok(t, ",");
    int nt = 0;
    while (tok) { nt++; tok = strtok(NULL, ","); }
    L("strtok %d", nt);
    char* dup = _strdup("dup");
    L("strdup '%s'", dup);
    free(dup);
    strncpy(b, "abc", 5);
    L("strncpy '%s' %d", b, b[4]);
    memset(b, 'x', 3);
    b[3] = 0;
    L("memset '%s'", b);
    memmove(b + 1, b, 3);
    L("memmove '%.4s'", b);
    L("memcmp %d memchr %d", memcmp("abc", "abd", 3) < 0, (int)((char*)memchr("hello", 'l', 5) - "hello"));
    char u[] = "MiXeD";
    L("upr '%s'", _strupr(u));
    L("lwr '%s'", _strlwr(u));
    L("ctype %d %d %d %d %d %d", isalpha('a') != 0, isdigit('5') != 0, isspace('\t') != 0, isupper('a') != 0, toupper('q'), tolower('Q'));
    wchar_t w[32];
    wcscpy(w, L"wide");
    wcscat(w, L"str");
    L("wcs '%ls' len %d cmp %d", w, (int)wcslen(w), wcscmp(L"a", L"a"));
    L("wcsicmp %d wcschr '%ls' wcsstr '%ls'", _wcsicmp(L"ABC", L"abc"), wcschr(w, L's'), wcsstr(w, L"de"));
    L("wcstol %ld towupper %d", wcstol(L"-55", NULL, 10), (int)towupper(L'a'));
    char mb[32];
    size_t cv = wcstombs(mb, L"conv", sizeof mb);
    L("wcstombs %d '%s'", (int)cv, mb);
    cv = mbstowcs(w, "back", 32);
    L("mbstowcs %d '%ls'", (int)cv, w);
    L("strerror '%s'", strerror(ENOENT));
}

static void test_memory(void) {
    int* p = malloc(100 * sizeof *p);
    for (int i = 0; i < 100; i++) p[i] = 99 - i;
    qsort(p, 100, sizeof *p, cmp_int);
    int sorted = 1;
    for (int i = 1; i < 100; i++) if (p[i] < p[i - 1]) sorted = 0;
    L("qsort %d", sorted);
    int key = 37;
    int* f = bsearch(&key, p, 100, sizeof *p, cmp_int);
    L("bsearch %d", f ? *f : -1);
    p = realloc(p, 1000 * sizeof *p);
    L("realloc keeps %d", p[50] == 50);
    free(p);
    int* z = calloc(10, sizeof *z);
    int allz = 1;
    for (int i = 0; i < 10; i++) if (z[i]) allz = 0;
    L("calloc zero %d", allz);
    L("msize %d", _msize(z) >= 40);
    free(z);
    void* al = _aligned_malloc(100, 64);
    L("aligned %d", ((size_t)al & 63) == 0);
    _aligned_free(al);
    L("free null ok 1");
    free(NULL);
    srand(1);
    int r1 = rand();
    srand(1);
    int r2 = rand();
    L("rand repeat %d range %d first %d", r2 == r1, r1 >= 0 && r1 <= RAND_MAX, r1);
    L("rand max %d", RAND_MAX);
    L("abs %d labs %ld llabs %lld", abs(-3), labs(-4), llabs(-5ll));
    div_t dv = div(17, 5);
    L("div %d %d", dv.quot, dv.rem);
}

static void test_math(void) {
    L("trig %.4f %.4f %.4f %.4f", sin(1.0), cos(1.0), tan(0.5), atan2(1.0, 2.0));
    L("exp %.4f log %.4f log10 %.4f pow %.4f sqrt %.4f", exp(1.5), log(10.0), log10(1000.0), pow(2.0, 0.5), sqrt(2.0));
    L("round %.1f %.1f floor %.1f ceil %.1f trunc %.1f", round(2.5), round(-2.5), floor(-1.5), ceil(-1.5), trunc(-1.7));
    L("fmod %.2f modf %.2f", fmod(7.5, 2.0), modf(3.75, &(double){0}));
    L("float fns %.3f %.3f %.3f", sinf(0.5f), sqrtf(3.0f), powf(2.0f, 3.0f));
    L("hypot %.3f cbrt %.3f", hypot(3.0, 4.0), cbrt(27.0));
    int ex;
    double m = frexp(48.0, &ex);
    L("frexp %.3f %d ldexp %.1f", m, ex, ldexp(0.75, 6));
    L("isnan %d isinf %d", isnan(NAN) != 0, isinf(INFINITY) != 0);
    L("fabs %.1f", fabs(-2.5));
    L("limits %d %d %g", INT_MAX, (int)sizeof(long), DBL_EPSILON);
}

static void test_time(void) {
    time_t now = time(NULL);
    L("time sane %d", now > 1600000000);
    struct tm t = { 0 };
    t.tm_year = 120;
    t.tm_mon = 1;
    t.tm_mday = 29;
    t.tm_hour = 12;
    t.tm_isdst = -1;
    time_t tt = mktime(&t);
    L("mktime wday %d yday %d", t.tm_wday, t.tm_yday);
    struct tm* g = gmtime(&(time_t){ 86400 * 365 });
    L("gmtime %d-%02d-%02d %02d", g->tm_year + 1900, g->tm_mon + 1, g->tm_mday, g->tm_hour);
    char b[64];
    strftime(b, sizeof b, "%Y-%m-%d %H:%M:%S %a %b %j", gmtime(&(time_t){ 1000000000 }));
    L("strftime '%s'", b);
    struct tm* lt = localtime(&tt);
    L("localtime roundtrip %d %d", lt->tm_mday, lt->tm_hour);
    clock_t c0 = clock();
    volatile double acc = 0;
    for (int i = 0; i < 2000000; i++) acc += i * 0.5;
    L("clock advances %d", clock() >= c0);
    L("clocks per sec %ld", (long)CLOCKS_PER_SEC);
    L("difftime %.1f", difftime(100, 40));
}

static void test_files(void) {
    FILE* f = fopen("c32_tmp.txt", "w");
    L("fopen w %d", f != NULL);
    fprintf(f, "line1\nline2 %d\n", 7);
    fputs("line3\n", f);
    L("ftell after write %ld", ftell(f));
    fclose(f);
    f = fopen("c32_tmp.txt", "r");
    char b[64];
    fgets(b, sizeof b, f);
    L("fgets '%.5s' nl %d", b, b[5] == '\n');
    int v = 0;
    int fr = fscanf(f, "line2 %d", &v);
    L("fscanf %d %d", fr, v);
    L("fgetc %d", fgetc(f));
    fseek(f, 0, SEEK_END);
    L("size %ld", ftell(f));
    rewind(f);
    L("rewind getc %c", fgetc(f));
    ungetc('Q', f);
    L("ungetc %c", fgetc(f));
    fseek(f, 0, SEEK_END);
    int e0 = feof(f) != 0, g0 = fgetc(f), e1 = feof(f) != 0;
    L("feof before %d getc %d feof %d", e0, g0, e1);
    fclose(f);
    f = fopen("c32_tmp.bin", "wb");
    int data[4] = { 1, 2, 3, 4 };
    L("fwrite %d", (int)fwrite(data, sizeof *data, 4, f));
    fclose(f);
    f = fopen("c32_tmp.bin", "rb");
    int in[4] = { 0 };
    int nr = (int)fread(in, sizeof *in, 8, f);
    L("fread %d last %d", nr, in[3]);
    fclose(f);
    f = fopen("c32_tmp.txt", "a+");
    fputs("tail\n", f);
    fseek(f, 0, SEEK_SET);
    L("append read %c", fgetc(f));
    fclose(f);
    f = fopen("c32_tmp.bin", "r+b");
    fseek(f, 4, SEEK_SET);
    fputc(9, f);
    fseek(f, 4, SEEK_SET);
    L("update %d", fgetc(f));
    fclose(f);
    struct _stat st;
    int sr = _stat("c32_tmp.bin", &st);
    L("stat %d size %ld", sr, (long)st.st_size);
    int a0 = _access("c32_tmp.bin", 0), a1 = _access("nope.bin", 0);
    L("access %d %d", a0, a1);
    int mf = fopen("no/such/file", "r") == NULL;
    L("missing fopen %d errno %d", mf, errno);
    int fd = _open("c32_tmp.bin", _O_RDONLY | _O_BINARY);
    int rd = _read(fd, in, 8);
    L("open %d read %d", fd >= 0, rd);
    L("lseek %ld", _lseek(fd, 0, SEEK_END));
    _close(fd);
    L("rename %d", rename("c32_tmp.bin", "c32_tmp2.bin"));
    int r0 = remove("c32_tmp2.bin"), r1 = remove("c32_tmp.txt");
    L("remove %d %d", r0, r1);
    int rm = remove("c32_tmp.txt");
    L("remove missing %d errno %d", rm, errno);
    int md = _mkdir("c32_dir"), rdr = _rmdir("c32_dir");
    L("mkdir %d rmdir %d", md, rdr);
    char cwd[260];
    L("getcwd %d", _getcwd(cwd, sizeof cwd) != NULL);
    f = fopen("c32_w.txt", "w");
    fwprintf(f, L"%ls %d\n", L"wide", 3);
    fclose(f);
    f = fopen("c32_w.txt", "r");
    fgets(b, sizeof b, f);
    fclose(f);
    remove("c32_w.txt");
    L("fwprintf '%.6s'", b);
    char sb[16];
    f = fopen("c32_tmp.txt", "w");
    setvbuf(f, sb, _IOFBF, sizeof sb);
    fputs("buffered", f);
    fflush(f);
    fclose(f);
    remove("c32_tmp.txt");
    L("setvbuf ok 1");
}

#ifndef _MSC_VER
static void test_dirs(void) {
    char cwd[512], cwd2[512], full[512];
    _getcwd(cwd, sizeof cwd);
    int m = _mkdir("c32_dir");
    FILE* f = fopen("c32_dir/a.bin", "wb");
    fwrite("12345", 1, 5, f);
    fclose(f);
    int r = _chdir("c32_dir");
    _getcwd(cwd2, sizeof cwd2);
    size_t n = strlen(cwd);
    L("chdir %d mkdir %d sub '%s'", r, m, strncmp(cwd, cwd2, n) ? "?" : cwd2 + n);
    char* p = _fullpath(full, "x\\..\\b.txt", sizeof full);
    L("fullpath %d tail '%s'", p == full, p && !strncmp(full, cwd2, strlen(cwd2)) ? full + strlen(cwd2) : "?");
    struct __finddata64_t fd;
    intptr_t h = _findfirst64("*.bin", &fd);
    L("findfirst %d name '%s' size %lld attr %x", h != -1, h != -1 ? fd.name : "", h != -1 ? (long long)fd.size : -1, h != -1 ? fd.attrib & 0x30 : 0);
    if (h != -1) L("findnext %d close %d", _findnext64(h, &fd), _findclose(h));
    L("findfirst miss %d", _findfirst64("*.none", &fd) == -1);
    _chdir("..");
    remove("c32_dir/a.bin");
    L("rmdir %d", _rmdir("c32_dir"));
}
#endif
static void test_misc(void) {
    L("getenv path %d missing %d", getenv("PATH") != NULL, getenv("NO_SUCH_VAR_XYZ") == NULL);
    L("putenv %d", _putenv("C32_VAR=val"));
    L("getenv set '%s'", getenv("C32_VAR"));
    char buf[32];
    size_t len;
    int gs = getenv_s(&len, buf, sizeof buf, "C32_VAR");
    L("getenv_s %d len %d '%s'", gs, (int)len, buf);
    int r = setjmp(jb);
    if (!r) depth_jump(5);
    L("longjmp %d", r);
    L("atexit %d", atexit(at_exit_fn));
    errno = 0;
    L("errno set %d", (errno = EINVAL) == EINVAL);
    L("setlocale '%s'", setlocale(LC_ALL, NULL));
    L("itoa '%s'", _itoa(255, buf, 16));
    L("ltoa '%s'", _ltoa(-99, buf, 10));
#if !defined(_MSC_VER) && !defined(C32_LOG)
    {
        char pb[64];
        int pn = _sprintf_p(pb, sizeof pb, "%2$s-%1$d-%2$s", 5, "x");
        L("sprintf_p %d '%s'", pn, pb);
    }
#endif
    L("ui64toa '%s'", _ui64toa(12345678901234ull, buf, 10));
    L("getpid %d", _getpid() > 0);
    L("argc ok %d", __argc >= 1);
}

__declspec(dllimport) void* __stdcall LoadLibraryA(const char*);
__declspec(dllimport) void* __stdcall GetProcAddress(void*, const char*);
__declspec(dllimport) void __stdcall EnterCriticalSection(void*);
__declspec(dllimport) void __stdcall LeaveCriticalSection(void*);
__declspec(dllimport) void __stdcall DeleteCriticalSection(void*);
static void test_vcrt(void) {
    void* m = LoadLibraryA("vcruntime140.dll");
    int (*ics)(void*, unsigned long, unsigned long) = (int (*)(void*, unsigned long, unsigned long))GetProcAddress(m, "__vcrt_InitializeCriticalSectionEx");
    void* (*gmh)(const unsigned short*) = (void* (*)(const unsigned short*))GetProcAddress(m, "__vcrt_GetModuleHandleW");
    unsigned long long cs[8] = { 0 };
    L("vcrt module %d ics %d gmh %d", m != 0, ics != 0, gmh != 0);
    if (ics) {
        int r = ics(cs, 4000, 0);
        EnterCriticalSection(cs);
        LeaveCriticalSection(cs);
        DeleteCriticalSection(cs);
        L("vcrt ics ret %d", r);
    }
    if (gmh) L("vcrt gmh self %d", gmh(L"vcruntime140.dll") == m);
}

#ifndef _MSC_VER
static void test_x87(void) {
    double v[4][2] = { { 1, 2 }, { 2, 1 }, { 2, 2 }, { 0, 1 } };
    v[3][0] = v[3][0] / v[3][0];
    for (int i = 0; i < 4; i++) {
        unsigned short sw1, sw2, sw3, sw4;
        unsigned long long fl;
        int k = 2;
        __asm__ volatile("fldl %2; fldl %1; fcomp %%st(1); fnstsw %%ax; fstp %%st(0); mov %%ax, %0" : "=m"(sw1) : "m"(v[i][0]), "m"(v[i][1]) : "ax");
        __asm__ volatile("fldl %2; fldl %1; fucompp; fnstsw %0" : "=m"(sw2) : "m"(v[i][0]), "m"(v[i][1]));
        __asm__ volatile("fldl %1; ftst; fnstsw %0; fstp %%st(0)" : "=m"(sw3) : "m"(v[i][0]));
        __asm__ volatile("fldl %1; ficoml %2; fnstsw %0; fstp %%st(0)" : "=m"(sw4) : "m"(v[i][0]), "m"(k));
        __asm__ volatile("fldl %2; fldl %1; fcomip %%st(1), %%st; fstp %%st(0); pushfq; popq %0" : "=r"(fl) : "m"(v[i][0]), "m"(v[i][1]));
        L("x87 %d com %04x ucompp %04x tst %04x icom %04x comi %03llx", i, sw1 & 0x4500, sw2 & 0x4500, sw3 & 0x4500, sw4 & 0x4500, fl & 0x8d5);
    }
}
#endif
int main(void) {
#ifndef C32_LOG
#define C32_LOG "c32.log"
#endif
    lg = fopen(C32_LOG, "w");
    L("== printf");
    test_printf();
    L("== scan");
    test_scan();
    L("== string");
    test_string();
    L("== memory");
    test_memory();
    L("== math");
    test_math();
    L("== time");
    test_time();
    L("== files");
    test_files();
    L("== misc");
    test_misc();
    L("== vcruntime");
#ifndef _MSC_VER
    test_dirs();
#endif
    test_vcrt();
#ifndef _MSC_VER
    test_x87();
#endif
    L("== done");
    fclose(lg);
    return 0;
}
