#include "k32.h"
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/sysctl.h>
#include <mach/mach.h>
#include <mach/mach_time.h>

int k32_st_valid(const uint16_t* st);
void k32_local_st(uint16_t* st);

static int64_t days_from_civil(int64_t y, unsigned m, unsigned d) {
    y -= m <= 2;
    int64_t era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (int64_t)doe - 719468;
}
static void civil_from_days(int64_t z, int64_t* y, unsigned* m, unsigned* d) {
    z += 719468;
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097);
    unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    *y = (int64_t)yoe + era * 400;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    unsigned mp = (5 * doy + 2) / 153;
    *d = doy - (153 * mp + 2) / 5 + 1;
    *m = mp + (mp < 10 ? 3 : -9);
    *y += *m <= 2;
}
static const int64_t EPOCH_1601 = -134774;

static uint64_t st_to_ft(const uint16_t* st) {
    int64_t days = days_from_civil(st[0], st[1], st[3]) - EPOCH_1601;
    return (uint64_t)((((days * 24 + st[4]) * 60 + st[5]) * 60 + st[6]) * 1000 + st[7]) * 10000ull;
}
static void ft_to_st(uint64_t ft, uint16_t* st) {
    uint64_t ms = ft / 10000;
    int64_t days = (int64_t)(ms / 86400000ull);
    uint64_t rem = ms % 86400000ull;
    int64_t y;
    unsigned m, d;
    civil_from_days(days + EPOCH_1601, &y, &m, &d);
    st[0] = (uint16_t)y; st[1] = (uint16_t)m; st[3] = (uint16_t)d;
    st[2] = (uint16_t)((days + 1) % 7);
    st[4] = (uint16_t)(rem / 3600000); st[5] = (uint16_t)(rem / 60000 % 60); st[6] = (uint16_t)(rem / 1000 % 60); st[7] = (uint16_t)(rem % 1000);
}

static void h_SystemTimeToFileTime(y0_ctx* c) {
    const uint16_t* st = (const uint16_t*)c->rcx;
    if (!k32_st_valid(st)) { SETERR(87); RET(c, 0); return; }
    *(uint64_t*)c->rdx = st_to_ft(st);
    RET(c, 1);
}
static void h_FileTimeToSystemTime(y0_ctx* c) {
    uint64_t ft = *(uint64_t*)c->rcx;
    if (ft >> 63) { SETERR(87); RET(c, 0); return; }
    ft_to_st(ft, (uint16_t*)c->rdx);
    RET(c, 1);
}
static void h_GetSystemTimeAsFileTime(y0_ctx* c) { *(uint64_t*)c->rcx = k32_filetime_now(); }
static void h_GetSystemTimePreciseAsFileTime(y0_ctx* c) { *(uint64_t*)c->rcx = k32_filetime_now(); }
static void h_GetSystemTime(y0_ctx* c) { ft_to_st(k32_filetime_now(), (uint16_t*)c->rcx); }
static void h_GetLocalTime(y0_ctx* c) { k32_local_st((uint16_t*)c->rcx); }
static void h_SetSystemTime(y0_ctx* c) { SETERR(1314); RET(c, 0); }
static void h_SetLocalTime(y0_ctx* c) { SETERR(1314); RET(c, 0); }
static int64_t cur_bias_100ns(void) {
    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);
    return (int64_t)tm.tm_gmtoff * 10000000ll;
}
static void h_FileTimeToLocalFileTime(y0_ctx* c) { *(uint64_t*)c->rdx = (uint64_t)((int64_t)*(uint64_t*)c->rcx + cur_bias_100ns()); RET(c, 1); }
static void h_LocalFileTimeToFileTime(y0_ctx* c) { *(uint64_t*)c->rdx = (uint64_t)((int64_t)*(uint64_t*)c->rcx - cur_bias_100ns()); RET(c, 1); }
static void h_CompareFileTime(y0_ctx* c) {
    uint64_t a = *(uint64_t*)c->rcx, b = *(uint64_t*)c->rdx;
    RET(c, (uint32_t)(a < b ? -1 : a > b));
}
static void h_FileTimeToDosDateTime(y0_ctx* c) {
    uint16_t st[8];
    ft_to_st(*(uint64_t*)c->rcx, st);
    if (st[0] < 1980 || st[0] > 2107) { SETERR(87); RET(c, 0); return; }
    *(uint16_t*)c->rdx = (uint16_t)((st[0] - 1980) << 9 | st[1] << 5 | st[3]);
    *(uint16_t*)c->r8 = (uint16_t)(st[4] << 11 | st[5] << 5 | st[6] / 2);
    RET(c, 1);
}
static void h_DosDateTimeToFileTime(y0_ctx* c) {
    uint16_t d = (uint16_t)c->rcx, t = (uint16_t)c->rdx;
    uint16_t st[8] = { (uint16_t)((d >> 9) + 1980), (uint16_t)((d >> 5) & 15), 0, (uint16_t)(d & 31), (uint16_t)(t >> 11), (uint16_t)((t >> 5) & 63), (uint16_t)((t & 31) * 2), 0 };
    if (!k32_st_valid(st)) { SETERR(87); RET(c, 0); return; }
    *(uint64_t*)c->r8 = st_to_ft(st);
    RET(c, 1);
}

static mach_timebase_info_data_t tb;
static void h_QueryPerformanceFrequency(y0_ctx* c) { *(int64_t*)c->rcx = 10000000; RET(c, 1); }
static uint64_t mono100(void) {
    if (!tb.denom) mach_timebase_info(&tb);
    return mach_absolute_time() * tb.numer / tb.denom / 100;
}
static void h_QueryPerformanceCounter(y0_ctx* c) { *(int64_t*)c->rcx = (int64_t)mono100(); RET(c, 1); }
static uint64_t ms_now(void) { return clock_gettime_nsec_np(CLOCK_MONOTONIC) / 1000000ull; }
static void h_GetTickCount(y0_ctx* c) { RET(c, (uint32_t)ms_now()); }
static void h_MulDiv(y0_ctx* c) {
    int64_t a = (int32_t)c->rcx, b = (int32_t)c->rdx, d = (int32_t)c->r8;
    if (!d) { RET(c, (uint32_t)-1); return; }
    if (d < 0) { a = -a; d = -d; }
    int64_t p = a * b, r = (p < 0 ? p - d / 2 : p + d / 2) / d;
    RET(c, (uint32_t)(r > INT32_MAX || r < INT32_MIN ? -1 : (int32_t)r));
}
static void h_GetTickCount64(y0_ctx* c) { RET(c, ms_now()); }
static void h_QueryUnbiasedInterruptTime(y0_ctx* c) { *(uint64_t*)c->rcx = clock_gettime_nsec_np(CLOCK_UPTIME_RAW) / 100; RET(c, 1); }
static void h_QueryInterruptTime(y0_ctx* c) { *(uint64_t*)c->rcx = clock_gettime_nsec_np(CLOCK_MONOTONIC) / 100; }
static void h_QueryInterruptTimePrecise(y0_ctx* c) { *(uint64_t*)c->rcx = clock_gettime_nsec_np(CLOCK_MONOTONIC) / 100; }
static void h_QueryUnbiasedInterruptTimePrecise(y0_ctx* c) { *(uint64_t*)c->rcx = clock_gettime_nsec_np(CLOCK_UPTIME_RAW) / 100; }
static void h_GetSystemTimeAdjustment(y0_ctx* c) {
    *(uint32_t*)c->rcx = 156250;
    *(uint32_t*)c->rdx = 156250;
    *(uint32_t*)c->r8 = 1;
    RET(c, 1);
}
static void h_GetSystemTimes(y0_ctx* c) {
    host_cpu_load_info_data_t l;
    mach_msg_type_number_t n = HOST_CPU_LOAD_INFO_COUNT;
    host_statistics(mach_host_self(), HOST_CPU_LOAD_INFO, (host_info_t)&l, &n);
    uint64_t tick = 100000;
    uint64_t idle = l.cpu_ticks[CPU_STATE_IDLE] * tick, sys = l.cpu_ticks[CPU_STATE_SYSTEM] * tick + idle, usr = (l.cpu_ticks[CPU_STATE_USER] + l.cpu_ticks[CPU_STATE_NICE]) * tick;
    if (c->rcx) *(uint64_t*)c->rcx = idle;
    if (c->rdx) *(uint64_t*)c->rdx = sys;
    if (c->r8) *(uint64_t*)c->r8 = usr;
    RET(c, 1);
}

typedef struct { const char *iana, *key, *std, *dst; } tzmap;
static const tzmap tzs[] = {
    { "America/New_York", "Eastern Standard Time", "Eastern Standard Time", "Eastern Daylight Time" },
    { "America/Detroit", "Eastern Standard Time", "Eastern Standard Time", "Eastern Daylight Time" },
    { "America/Toronto", "Eastern Standard Time", "Eastern Standard Time", "Eastern Daylight Time" },
    { "America/Chicago", "Central Standard Time", "Central Standard Time", "Central Daylight Time" },
    { "America/Denver", "Mountain Standard Time", "Mountain Standard Time", "Mountain Daylight Time" },
    { "America/Phoenix", "US Mountain Standard Time", "US Mountain Standard Time", "US Mountain Daylight Time" },
    { "America/Los_Angeles", "Pacific Standard Time", "Pacific Standard Time", "Pacific Daylight Time" },
    { "America/Vancouver", "Pacific Standard Time", "Pacific Standard Time", "Pacific Daylight Time" },
    { "America/Anchorage", "Alaskan Standard Time", "Alaskan Standard Time", "Alaskan Daylight Time" },
    { "Pacific/Honolulu", "Hawaiian Standard Time", "Hawaiian Standard Time", "Hawaiian Daylight Time" },
    { "America/Halifax", "Atlantic Standard Time", "Atlantic Standard Time", "Atlantic Daylight Time" },
    { "America/Mexico_City", "Central Standard Time (Mexico)", "Central Standard Time (Mexico)", "Central Daylight Time (Mexico)" },
    { "America/Sao_Paulo", "E. South America Standard Time", "E. South America Standard Time", "E. South America Daylight Time" },
    { "Europe/London", "GMT Standard Time", "GMT Standard Time", "GMT Daylight Time" },
    { "Europe/Dublin", "GMT Standard Time", "GMT Standard Time", "GMT Daylight Time" },
    { "Europe/Lisbon", "GMT Standard Time", "GMT Standard Time", "GMT Daylight Time" },
    { "Europe/Berlin", "W. Europe Standard Time", "W. Europe Standard Time", "W. Europe Daylight Time" },
    { "Europe/Amsterdam", "W. Europe Standard Time", "W. Europe Standard Time", "W. Europe Daylight Time" },
    { "Europe/Rome", "W. Europe Standard Time", "W. Europe Standard Time", "W. Europe Daylight Time" },
    { "Europe/Stockholm", "W. Europe Standard Time", "W. Europe Standard Time", "W. Europe Daylight Time" },
    { "Europe/Zurich", "W. Europe Standard Time", "W. Europe Standard Time", "W. Europe Daylight Time" },
    { "Europe/Vienna", "W. Europe Standard Time", "W. Europe Standard Time", "W. Europe Daylight Time" },
    { "Europe/Paris", "Romance Standard Time", "Romance Standard Time", "Romance Daylight Time" },
    { "Europe/Madrid", "Romance Standard Time", "Romance Standard Time", "Romance Daylight Time" },
    { "Europe/Brussels", "Romance Standard Time", "Romance Standard Time", "Romance Daylight Time" },
    { "Europe/Copenhagen", "Romance Standard Time", "Romance Standard Time", "Romance Daylight Time" },
    { "Europe/Warsaw", "Central European Standard Time", "Central European Standard Time", "Central European Daylight Time" },
    { "Europe/Prague", "Central Europe Standard Time", "Central Europe Standard Time", "Central Europe Daylight Time" },
    { "Europe/Budapest", "Central Europe Standard Time", "Central Europe Standard Time", "Central Europe Daylight Time" },
    { "Europe/Athens", "GTB Standard Time", "GTB Standard Time", "GTB Daylight Time" },
    { "Europe/Helsinki", "FLE Standard Time", "FLE Standard Time", "FLE Daylight Time" },
    { "Europe/Kiev", "FLE Standard Time", "FLE Standard Time", "FLE Daylight Time" },
    { "Europe/Istanbul", "Turkey Standard Time", "Turkey Standard Time", "Turkey Daylight Time" },
    { "Europe/Moscow", "Russian Standard Time", "Russia TZ 2 Standard Time", "Russia TZ 2 Daylight Time" },
    { "Asia/Dubai", "Arabian Standard Time", "Arabian Standard Time", "Arabian Daylight Time" },
    { "Asia/Kolkata", "India Standard Time", "India Standard Time", "India Daylight Time" },
    { "Asia/Calcutta", "India Standard Time", "India Standard Time", "India Daylight Time" },
    { "Asia/Bangkok", "SE Asia Standard Time", "SE Asia Standard Time", "SE Asia Daylight Time" },
    { "Asia/Singapore", "Singapore Standard Time", "Malay Peninsula Standard Time", "Malay Peninsula Daylight Time" },
    { "Asia/Shanghai", "China Standard Time", "China Standard Time", "China Daylight Time" },
    { "Asia/Hong_Kong", "China Standard Time", "China Standard Time", "China Daylight Time" },
    { "Asia/Taipei", "Taipei Standard Time", "Taipei Standard Time", "Taipei Daylight Time" },
    { "Asia/Seoul", "Korea Standard Time", "Korea Standard Time", "Korea Daylight Time" },
    { "Asia/Tokyo", "Tokyo Standard Time", "Tokyo Standard Time", "Tokyo Daylight Time" },
    { "Australia/Perth", "W. Australia Standard Time", "W. Australia Standard Time", "W. Australia Daylight Time" },
    { "Australia/Adelaide", "Cen. Australia Standard Time", "Cen. Australia Standard Time", "Cen. Australia Daylight Time" },
    { "Australia/Brisbane", "E. Australia Standard Time", "E. Australia Standard Time", "E. Australia Daylight Time" },
    { "Australia/Sydney", "AUS Eastern Standard Time", "AUS Eastern Standard Time", "AUS Eastern Daylight Time" },
    { "Australia/Melbourne", "AUS Eastern Standard Time", "AUS Eastern Standard Time", "AUS Eastern Daylight Time" },
    { "Pacific/Auckland", "New Zealand Standard Time", "New Zealand Standard Time", "New Zealand Daylight Time" },
    { "UTC", "UTC", "Coordinated Universal Time", "Coordinated Universal Time" },
    { "Etc/UTC", "UTC", "Coordinated Universal Time", "Coordinated Universal Time" },
    { "GMT", "UTC", "Coordinated Universal Time", "Coordinated Universal Time" },
};

static const tzmap* current_tz(void) {
    char name[256] = "";
    const char* e = getenv("TZ");
    if (e && *e) snprintf(name, sizeof name, "%s", e[0] == ':' ? e + 1 : e);
    else {
        char link[512];
        ssize_t n = readlink("/etc/localtime", link, sizeof link - 1);
        if (n > 0) {
            link[n] = 0;
            const char* z = strstr(link, "zoneinfo/");
            if (z) snprintf(name, sizeof name, "%s", z + 9);
        }
    }
    for (size_t i = 0; i < sizeof tzs / sizeof *tzs; i++) if (!strcmp(tzs[i].iana, name)) return &tzs[i];
    return NULL;
}

typedef struct { int32_t bias, std_bias, dst_bias; uint16_t std_date[8], dst_date[8]; int has_dst; } tzrule;

static void rule_from_transition(time_t t, uint16_t* st) {
    struct tm before;
    time_t b = t - 1;
    localtime_r(&b, &before);
    memset(st, 0, 16);
    st[1] = (uint16_t)(before.tm_mon + 1);
    st[2] = (uint16_t)before.tm_wday;
    int week = (before.tm_mday - 1) / 7 + 1;
    int dim = (int)(days_from_civil(before.tm_year + 1900, (unsigned)before.tm_mon + 2 > 12 ? 1 : (unsigned)before.tm_mon + 2, 1) - days_from_civil(before.tm_year + 1900, (unsigned)before.tm_mon + 1, 1));
    if (before.tm_mon == 11) dim = 31;
    if (before.tm_mday + 7 > dim) week = 5;
    st[3] = (uint16_t)week;
    struct tm after_local;
    localtime_r(&b, &after_local);
    int sec = after_local.tm_hour * 3600 + after_local.tm_min * 60 + after_local.tm_sec + 1;
    st[4] = (uint16_t)(sec / 3600 % 24);
    st[5] = (uint16_t)(sec / 60 % 60);
}

static void tz_rule(int year, tzrule* r) {
    memset(r, 0, sizeof *r);
    struct tm jan = { 0 }, jul = { 0 };
    jan.tm_year = year - 1900; jan.tm_mday = 1; jan.tm_hour = 12; jan.tm_isdst = -1;
    jul = jan;
    jul.tm_mon = 6;
    time_t tj = timegm(&jan), tl = timegm(&jul);
    struct tm a, b;
    localtime_r(&tj, &a);
    localtime_r(&tl, &b);
    long std_off = a.tm_isdst ? b.tm_gmtoff : a.tm_gmtoff;
    long dst_off = a.tm_isdst ? a.tm_gmtoff : b.tm_gmtoff;
    r->bias = (int32_t)(-std_off / 60);
    if (std_off == dst_off) return;
    r->has_dst = 1;
    r->dst_bias = (int32_t)(-(dst_off - std_off) / 60);
    time_t start = timegm(&(struct tm){ .tm_year = year - 1900, .tm_mday = 1 }), end = timegm(&(struct tm){ .tm_year = year - 1900 + 1, .tm_mday = 1 });
    struct tm prev;
    localtime_r(&start, &prev);
    for (time_t t = start + 3600; t <= end; t += 3600) {
        struct tm cur;
        localtime_r(&t, &cur);
        if (cur.tm_isdst != prev.tm_isdst) {
            time_t lo = t - 3600, hi = t;
            while (hi - lo > 1) {
                time_t mid = lo + (hi - lo) / 2;
                struct tm m;
                localtime_r(&mid, &m);
                if (m.tm_isdst == prev.tm_isdst) lo = mid; else hi = mid;
            }
            rule_from_transition(hi, cur.tm_isdst ? r->dst_date : r->std_date);
        }
        prev = cur;
    }
}

static void fill_tzi(uint8_t* o, const tzrule* r, const tzmap* m) {
    memset(o, 0, 172);
    *(int32_t*)o = r->bias;
    char sn[64], dn[64];
    if (m) { snprintf(sn, sizeof sn, "%s", m->std); snprintf(dn, sizeof dn, "%s", m->dst); }
    else {
        time_t t = time(NULL);
        struct tm tm;
        localtime_r(&t, &tm);
        snprintf(sn, sizeof sn, "%s", tzname[0]);
        snprintf(dn, sizeof dn, "%s", tzname[1]);
    }
    k32_u2w(sn, (uint16_t*)(o + 4), 32);
    if (r->has_dst) memcpy(o + 68, r->std_date, 16);
    *(int32_t*)(o + 84) = 0;
    k32_u2w(dn, (uint16_t*)(o + 88), 32);
    if (r->has_dst) memcpy(o + 152, r->dst_date, 16);
    *(int32_t*)(o + 168) = r->has_dst ? r->dst_bias : 0;
}
static uint32_t tz_id(const tzrule* r) {
    if (!r->has_dst) return 0;
    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);
    return tm.tm_isdst ? 2 : 1;
}
static void h_GetTimeZoneInformation(y0_ctx* c) {
    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);
    tzrule r;
    tz_rule(tm.tm_year + 1900, &r);
    fill_tzi((uint8_t*)c->rcx, &r, current_tz());
    RET(c, tz_id(&r));
}
static void h_GetDynamicTimeZoneInformation(y0_ctx* c) {
    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);
    tzrule r;
    tz_rule(tm.tm_year + 1900, &r);
    uint8_t* o = (uint8_t*)c->rcx;
    memset(o, 0, 432);
    const tzmap* m = current_tz();
    fill_tzi(o, &r, m);
    k32_u2w(m ? m->key : "", (uint16_t*)(o + 172), 128);
    RET(c, tz_id(&r));
}
static void h_GetTimeZoneInformationForYear(y0_ctx* c) {
    tzrule r;
    tz_rule((uint16_t)c->rcx, &r);
    fill_tzi((uint8_t*)c->r8, &r, current_tz());
    RET(c, 1);
}

static int64_t rule_moment(int year, const uint16_t* d) {
    if (d[0]) return days_from_civil(d[0], d[1], d[3]) * 86400 + d[4] * 3600 + d[5] * 60;
    int first_dow = (int)((days_from_civil(year, d[1], 1) + 4) % 7);
    if (first_dow < 0) first_dow += 7;
    int day = 1 + (d[2] - first_dow + 7) % 7 + (d[3] - 1) * 7;
    int dim = (int)(days_from_civil(d[1] == 12 ? year + 1 : year, d[1] == 12 ? 1 : d[1] + 1u, 1) - days_from_civil(year, d[1], 1));
    while (day > dim) day -= 7;
    return days_from_civil(year, d[1], (unsigned)day) * 86400 + d[4] * 3600 + d[5] * 60;
}
static int in_dst(const uint8_t* tzi, int year, int64_t local_sec, int local_is_std) {
    const uint16_t* sd = (const uint16_t*)(tzi + 68);
    const uint16_t* dd = (const uint16_t*)(tzi + 152);
    if (!sd[1] || !dd[1]) return 0;
    int32_t dbias = *(int32_t*)(tzi + 168);
    int64_t start = rule_moment(year, dd), end = rule_moment(year, sd);
    int64_t t = local_sec;
    if (local_is_std) end += -(int64_t)dbias * 60;
    if (start < end) return t >= start && t < end;
    return t >= start || t < end;
}
static int64_t st_secs(const uint16_t* st) { return days_from_civil(st[0], st[1], st[3]) * 86400 + st[4] * 3600 + st[5] * 60 + st[6]; }
static void secs_st(int64_t s, uint16_t ms, uint16_t* st) {
    int64_t days = s >= 0 ? s / 86400 : (s - 86399) / 86400;
    int64_t rem = s - days * 86400;
    int64_t y;
    unsigned m, d;
    civil_from_days(days, &y, &m, &d);
    st[0] = (uint16_t)y; st[1] = (uint16_t)m; st[3] = (uint16_t)d;
    st[2] = (uint16_t)(((days + 4) % 7 + 7) % 7);
    st[4] = (uint16_t)(rem / 3600); st[5] = (uint16_t)(rem / 60 % 60); st[6] = (uint16_t)(rem % 60); st[7] = ms;
}
static void h_SystemTimeToTzSpecificLocalTime(y0_ctx* c) {
    const uint16_t* u = (const uint16_t*)c->rdx;
    uint16_t* out = (uint16_t*)c->r8;
    if (!k32_st_valid(u)) { SETERR(87); RET(c, 0); return; }
    if (!c->rcx) {
        time_t t = (time_t)st_secs(u);
        struct tm tm;
        localtime_r(&t, &tm);
        secs_st((int64_t)t + tm.tm_gmtoff, u[7], out);
        RET(c, 1);
        return;
    }
    const uint8_t* tzi = (const uint8_t*)c->rcx;
    int32_t bias = *(int32_t*)tzi, dbias = *(int32_t*)(tzi + 168), sbias = *(int32_t*)(tzi + 84);
    int64_t std_local = st_secs(u) - (int64_t)(bias + sbias) * 60;
    int dst = in_dst(tzi, u[0], std_local, 1);
    secs_st(st_secs(u) - (int64_t)(bias + (dst ? dbias : sbias)) * 60, u[7], out);
    RET(c, 1);
}
static void h_TzSpecificLocalTimeToSystemTime(y0_ctx* c) {
    const uint16_t* l = (const uint16_t*)c->rdx;
    uint16_t* out = (uint16_t*)c->r8;
    if (!k32_st_valid(l)) { SETERR(87); RET(c, 0); return; }
    if (!c->rcx) {
        struct tm tm = { 0 };
        tm.tm_year = l[0] - 1900; tm.tm_mon = l[1] - 1; tm.tm_mday = l[3]; tm.tm_hour = l[4]; tm.tm_min = l[5]; tm.tm_sec = l[6]; tm.tm_isdst = -1;
        time_t t = mktime(&tm);
        secs_st((int64_t)t, l[7], out);
        RET(c, 1);
        return;
    }
    const uint8_t* tzi = (const uint8_t*)c->rcx;
    int32_t bias = *(int32_t*)tzi, dbias = *(int32_t*)(tzi + 168), sbias = *(int32_t*)(tzi + 84);
    int dst = in_dst(tzi, l[0], st_secs(l), 0);
    secs_st(st_secs(l) + (int64_t)(bias + (dst ? dbias : sbias)) * 60, l[7], out);
    RET(c, 1);
}
static void h_SystemTimeToTzSpecificLocalTimeEx(y0_ctx* c) { h_SystemTimeToTzSpecificLocalTime(c); }
static void h_TzSpecificLocalTimeToSystemTimeEx(y0_ctx* c) { h_TzSpecificLocalTimeToSystemTime(c); }
static void h_EnumDynamicTimeZoneInformation(y0_ctx* c) {
    uint32_t i = (uint32_t)c->rcx;
    if (i >= sizeof tzs / sizeof *tzs) { RET(c, 259); return; }
    uint8_t* o = (uint8_t*)c->rdx;
    memset(o, 0, 432);
    k32_u2w(tzs[i].std, (uint16_t*)(o + 4), 32);
    k32_u2w(tzs[i].dst, (uint16_t*)(o + 88), 32);
    k32_u2w(tzs[i].key, (uint16_t*)(o + 172), 128);
    RET(c, 0);
}

#define X(n) { "kernel32", #n, h_##n },
const y0_export y0_k32time_exports[] = {
    X(SystemTimeToFileTime) X(FileTimeToSystemTime) X(GetSystemTimeAsFileTime) X(GetSystemTimePreciseAsFileTime) X(GetSystemTime)
    X(GetLocalTime) X(SetSystemTime) X(SetLocalTime) X(FileTimeToLocalFileTime) X(LocalFileTimeToFileTime) X(CompareFileTime)
    X(FileTimeToDosDateTime) X(DosDateTimeToFileTime) X(QueryPerformanceFrequency) X(QueryPerformanceCounter) X(GetTickCount) X(MulDiv)
    X(GetTickCount64) X(QueryUnbiasedInterruptTime) X(QueryInterruptTime) X(QueryInterruptTimePrecise) X(QueryUnbiasedInterruptTimePrecise)
    X(GetSystemTimeAdjustment) X(GetSystemTimes) X(GetTimeZoneInformation) X(GetDynamicTimeZoneInformation)
    X(GetTimeZoneInformationForYear) X(SystemTimeToTzSpecificLocalTime) X(TzSpecificLocalTimeToSystemTime)
    X(SystemTimeToTzSpecificLocalTimeEx) X(TzSpecificLocalTimeToSystemTimeEx) X(EnumDynamicTimeZoneInformation)
};
const size_t y0_k32time_nexports = sizeof y0_k32time_exports / sizeof y0_k32time_exports[0];
