#include "k32.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <sys/attr.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/xattr.h>
#include <sys/socket.h>
#include <poll.h>
#include <ctype.h>
#include <dispatch/dispatch.h>

static char game_root[1024], user_root[1024];
static char cwd_win[1024];
const char* k32_cwd(void) { return cwd_win; }
static pthread_mutex_t file_m = PTHREAD_MUTEX_INITIALIZER;
static hobj* open_files;

size_t k32_wlen(const uint16_t* s) { size_t n = 0; while (s[n]) n++; return n; }

void k32_w2u(const uint16_t* w, char* out, size_t cap) {
    size_t o = 0;
    for (size_t i = 0; w && w[i] && o + 4 < cap; i++) {
        uint32_t cp = w[i];
        if (cp >= 0xd800 && cp < 0xdc00 && w[i + 1] >= 0xdc00 && w[i + 1] < 0xe000) { cp = 0x10000 + ((cp - 0xd800) << 10) + (w[i + 1] - 0xdc00); i++; }
        if (cp < 0x80) out[o++] = (char)cp;
        else if (cp < 0x800) { out[o++] = (char)(0xc0 | cp >> 6); out[o++] = (char)(0x80 | (cp & 63)); }
        else if (cp < 0x10000) { out[o++] = (char)(0xe0 | cp >> 12); out[o++] = (char)(0x80 | ((cp >> 6) & 63)); out[o++] = (char)(0x80 | (cp & 63)); }
        else { out[o++] = (char)(0xf0 | cp >> 18); out[o++] = (char)(0x80 | ((cp >> 12) & 63)); out[o++] = (char)(0x80 | ((cp >> 6) & 63)); out[o++] = (char)(0x80 | (cp & 63)); }
    }
    out[o] = 0;
}

size_t k32_u2w(const char* s, uint16_t* out, size_t cap) {
    size_t o = 0;
    const uint8_t* p = (const uint8_t*)s;
    while (*p && o + 1 < cap) {
        uint32_t cp;
        if (*p < 0x80) cp = *p++;
        else if ((*p & 0xe0) == 0xc0 && p[1]) { cp = (*p & 31) << 6 | (p[1] & 63); p += 2; }
        else if ((*p & 0xf0) == 0xe0 && p[1] && p[2]) { cp = (*p & 15) << 12 | (p[1] & 63) << 6 | (p[2] & 63); p += 3; }
        else if ((*p & 0xf8) == 0xf0 && p[1] && p[2] && p[3]) { cp = (*p & 7) << 18 | (p[1] & 63) << 12 | (p[2] & 63) << 6 | (p[3] & 63); p += 4; }
        else { cp = *p++; }
        if (cp >= 0x10000) { if (o + 2 >= cap) break; cp -= 0x10000; out[o++] = (uint16_t)(0xd800 + (cp >> 10)); out[o++] = (uint16_t)(0xdc00 + (cp & 0x3ff)); }
        else out[o++] = (uint16_t)cp;
    }
    out[o] = 0;
    return o;
}

uint32_t k32_errno(int e) {
    switch (e) {
    case ENOENT: return 2;
    case ENOTDIR: return 3;
    case EACCES: case EPERM: case EISDIR: return 5;
    case EEXIST: return 183;
    case ENOTEMPTY: return 145;
    case ENOSPC: return 112;
    case EBADF: return 6;
    case EMFILE: case ENFILE: return 4;
    case ENAMETOOLONG: return 206;
    case EXDEV: return 17;
    case EROFS: return 19;
    case EBUSY: return 32;
    case EINVAL: return 87;
    default: return 31;
    }
}

uint64_t k32_filetime_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return ((uint64_t)ts.tv_sec + 11644473600ull) * 10000000ull + (uint64_t)ts.tv_nsec / 100;
}
static uint64_t ts_to_ft(struct timespec t) { return ((uint64_t)t.tv_sec + 11644473600ull) * 10000000ull + (uint64_t)t.tv_nsec / 100; }
static struct timespec ft_to_ts(uint64_t ft) {
    struct timespec t;
    t.tv_sec = (time_t)(ft / 10000000ull) - 11644473600ll;
    t.tv_nsec = (long)(ft % 10000000ull) * 100;
    return t;
}

void k32_file_init(const char* groot, const char* uroot) {
    snprintf(game_root, sizeof game_root, "%s", groot);
    snprintf(user_root, sizeof user_root, "%s", uroot);
    snprintf(cwd_win, sizeof cwd_win, "C:\\%s", y0_game_name);
}
void k32_set_cwd_from_exe(const char* exe_win_path) {
    const char* sl = strrchr(exe_win_path, '\\');
    if (sl && sl - exe_win_path > 2) snprintf(cwd_win, sizeof cwd_win, "%.*s", (int)(sl - exe_win_path), exe_win_path);
}

static int bad_name_char(char ch) { return ch == '<' || ch == '>' || ch == '"' || ch == '|' || ch == '?' || ch == '*' || (ch > 0 && ch < 32); }

static size_t full_path(const char* in, char* out, size_t cap, int* invalid) {
    char tmp[2048], buf[2048];
    if (invalid) *invalid = 0;
    snprintf(tmp, sizeof tmp, "%s", in);
    for (char* p = tmp; *p; p++) if (*p == '/') *p = '\\';
    const char* s = tmp;
    if (!strncmp(s, "\\\\?\\", 4) || !strncmp(s, "\\\\.\\", 4)) s += 4;
    if (s[0] == '\\')
        for (const char* q = s + 1; *q; q++)
            if (q[-1] == '\\' && ((q[0] | 32) >= 'a' && (q[0] | 32) <= 'z') && q[1] == ':' && q[2] == '\\') { s = q; break; }
    if (!strcasecmp(s, "nul") || !strcasecmp(s, "con")) { snprintf(out, cap, "\\\\.\\%s", s); return strlen(out); }
    if (((s[0] | 32) >= 'a' && (s[0] | 32) <= 'z') && s[1] == ':') {
        if (s[2] == '\\') snprintf(buf, sizeof buf, "%c:%s", s[0] & ~32, s + 2);
        else snprintf(buf, sizeof buf, "%s\\%s", cwd_win, s + 2);
    } else if (s[0] == '\\') snprintf(buf, sizeof buf, "%.2s%s", cwd_win, s);
    else snprintf(buf, sizeof buf, "%s\\%s", cwd_win, s);
    char* comp[256];
    int n = 0;
    char* save = NULL;
    char* rest = buf + 3;
    char drive = buf[0];
    int trailing = buf[strlen(buf) - 1] == '\\' && strlen(buf) > 3;
    for (char* t = strtok_r(rest, "\\", &save); t; t = strtok_r(NULL, "\\", &save)) {
        size_t l = strlen(t);
        if (!strcmp(t, ".")) continue;
        if (!strcmp(t, "..")) { if (n) n--; continue; }
        while (l && (t[l - 1] == '.' || t[l - 1] == ' ')) t[--l] = 0;
        if (!l) continue;
        for (char* q = t; *q; q++) if (bad_name_char(*q) || *q == ':') { if (invalid) *invalid = 1; }
        if (n < 256) comp[n++] = t;
    }
    size_t o = (size_t)snprintf(out, cap, "%c:\\", drive);
    for (int i = 0; i < n && o < cap; i++) o += (size_t)snprintf(out + o, cap - o, "%s%s", i ? "\\" : "", comp[i]);
    if (trailing && n && o + 1 < cap) { out[o++] = '\\'; out[o] = 0; }
    return o;
}

void k32_winpath(const char* in, char* out, size_t cap) {
    char full[2048];
    full_path(in, full, sizeof full, NULL);
    if (!strncmp(full, "\\\\.\\", 4)) { snprintf(out, cap, "/dev/null"); return; }
    for (char* p = full; *p; p++) if (*p == '\\') *p = '/';
    const char* s = full + 2;
    size_t gl = strlen(y0_game_name);
    if (s[0] == '/' && !strncasecmp(s + 1, y0_game_name, gl) && (s[gl + 1] == '/' || !s[gl + 1])) snprintf(out, cap, "%s%s", game_root, s + gl + 1);
    else if (!strncasecmp(s, "/users/player", 13) && (s[13] == '/' || !s[13])) snprintf(out, cap, "%s/home%s", user_root, s + 13);
    else snprintf(out, cap, "%s/c%s", user_root, s);
    size_t l = strlen(out);
    if (l > 1 && out[l - 1] == '/') out[l - 1] = 0;
}

static void ci_resolve(char* p) {
    struct stat st;
    if (!lstat(p, &st)) return;
    char out[2048] = "";
    char tmp[2048];
    snprintf(tmp, sizeof tmp, "%s", p);
    char* save = NULL;
    size_t o = 0;
    int missing = 0;
    for (char* t = strtok_r(tmp, "/", &save); t; t = strtok_r(NULL, "/", &save)) {
        char cand[2048];
        snprintf(cand, sizeof cand, "%s/%s", out, t);
        if (!missing && lstat(cand, &st)) {
            DIR* d = opendir(o ? out : "/");
            struct dirent* e;
            int found = 0;
            while (d && (e = readdir(d)))
                if (!strcasecmp(e->d_name, t)) { snprintf(cand, sizeof cand, "%s/%s", out, e->d_name); found = 1; break; }
            if (d) closedir(d);
            if (!found) missing = 1;
        }
        snprintf(out, sizeof out, "%s", cand);
        o = strlen(out);
    }
    snprintf(p, 1024, "%s", out);
}

static int to_host(const char* in, char* hp) {
    int invalid = 0;
    char full[2048];
    full_path(in, full, sizeof full, &invalid);
    if (invalid) { SETERR(123); return 0; }
    k32_winpath(in, hp, 1024);
    ci_resolve(hp);
    return 1;
}

int k32_to_host(const char* in, char* hp) { return to_host(in, hp); }
static uint32_t missing_err(const char* hp) {
    char d[1024];
    snprintf(d, sizeof d, "%s", hp);
    char* sl = strrchr(d, '/');
    if (!sl) return 2;
    *sl = 0;
    struct stat st;
    if (stat(d[0] ? d : "/", &st) || !S_ISDIR(st.st_mode)) return 3;
    return 2;
}

#define ATTR_XA "com.y0.attrs"
static uint32_t attrs_of(const char* hp, const struct stat* st) {
    uint32_t a = 0;
    int dir = S_ISDIR(st->st_mode), ro = !(st->st_mode & S_IWUSR);
    if (getxattr(hp, ATTR_XA, &a, 4, 0, 0) == 4) {
        a &= ~0x11u;
        a |= (dir ? 0x10u : 0) | (ro ? 1u : 0);
        if (!a) a = 0x80;
        if (a != 0x80) a &= ~0x80u;
        return a;
    }
    return (dir ? 0x10u : 0x20u) | (ro && !dir ? 1u : 0);
}
static int set_attrs(const char* hp, uint32_t a) {
    struct stat st;
    if (stat(hp, &st)) { SETERR(k32_errno(errno)); return 0; }
    uint32_t keep = a & ~0x10u;
    if (keep == 0x80) keep = 0;
    setxattr(hp, ATTR_XA, &keep, 4, 0, 0);
    mode_t m = st.st_mode & 07777;
    if (!S_ISDIR(st.st_mode)) m = (a & 1) ? (m & ~(mode_t)0222) : (m | S_IWUSR);
    chmod(hp, m);
    return 1;
}

static uint32_t want_access(uint32_t a) {
    uint32_t r = 0;
    if (a & 0x80000000u) r |= 1;
    if (a & 0x40000000u) r |= 2;
    if (a & 0x10000000u) r |= 3 | 4;
    if (a & 0x20000000u) r |= 1;
    if (a & 0x0001) r |= 1;
    if (a & 0x0006) r |= 2;
    if (a & 0x10000) r |= 4;
    return r;
}

static int share_conflict(uint64_t dev, uint64_t ino, uint32_t acc, uint32_t share) {
    for (hobj* o = open_files; o; o = o->next_open) {
        if (o->dev != dev || o->ino != ino) continue;
        uint32_t oa = want_access(o->access);
        if ((acc & 1) && !(o->share & 1)) return 1;
        if ((acc & 2) && !(o->share & 2)) return 1;
        if ((acc & 4) && !(o->share & 4)) return 1;
        if ((oa & 1) && !(share & 1)) return 1;
        if ((oa & 2) && !(share & 2)) return 1;
        if ((oa & 4) && !(share & 4)) return 1;
    }
    return 0;
}
static int open_without_share(uint64_t dev, uint64_t ino, uint32_t need) {
    for (hobj* o = open_files; o; o = o->next_open)
        if (o->dev == dev && o->ino == ino && !(o->share & need)) return 1;
    return 0;
}


uint64_t (*k32_device_open)(const char* path, uint32_t access, uint32_t share, uint32_t flags);
y0_hostfn y0_host_impl(const char* dll, const char* name);
typedef struct npinst {
    struct npinst* next;
    char name[256];
    uint32_t omode, pmode, maxinst, outsz, insz, timeout;
    int state, srv_closed, cli_open, disconnected;
    int sfd, cfd;
    hobj* srv;
    uint64_t conn_ov;
} npinst;
typedef struct { npinst* p; int server, fd, nowait, readmsg, wake[2]; uint32_t left; } npend;
static npinst* npipes;
static pthread_mutex_t np_m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t np_cv = PTHREAD_COND_INITIALIZER;
enum { NP_LISTEN, NP_CONNECTED, NP_CLOSING };
static int np_name(const char* path, char* out) {
    const char* p = path;
    if (strncmp(p, "\\\\.\\", 4) && strncmp(p, "\\\\?\\", 4)) return 0;
    p += 4;
    if (strncasecmp(p, "pipe\\", 5)) return 0;
    p += 5;
    if (!*p) return 0;
    size_t i = 0;
    for (; p[i] && i < 255; i++) out[i] = (char)tolower((unsigned char)p[i]);
    out[i] = 0;
    return 1;
}
static int np_count(const char* name) { int n = 0; for (npinst* q = npipes; q; q = q->next) if (!strcmp(q->name, name) && !q->srv_closed) n++; return n; }
static uint32_t np_err_eof(npend* e) {
    npinst* p = e->p;
    if (e->server) return p->state == NP_LISTEN ? 536 : 109;
    return p->disconnected ? 233 : 109;
}
static int np_wait_fd(npend* e, int fd, int wr) {
    struct pollfd pf[2] = { { fd, (short)(wr ? POLLOUT : POLLIN), 0 }, { e->wake[0], POLLIN, 0 } };
    for (;;) {
        int r = poll(pf, 2, -1);
        if (r < 0 && errno == EINTR) continue;
        if (pf[1].revents) { char b[16]; while (read(e->wake[0], b, sizeof b) > 0) {} return -1; }
        return 0;
    }
}
static ssize_t np_recv_all(npend* e, int fd, void* b, size_t n, int block) {
    size_t got = 0;
    while (got < n) {
        ssize_t r = recv(fd, (char*)b + got, n - got, block ? 0 : MSG_DONTWAIT);
        if (r > 0) { got += (size_t)r; continue; }
        if (r == 0) return got ? (ssize_t)got : 0;
        if (errno == EINTR) continue;
        if (errno == EAGAIN && block) { if (np_wait_fd(e, fd, 0)) return -2; continue; }
        return got ? (ssize_t)got : -1;
    }
    return (ssize_t)got;
}
static int np_avail(int fd) { int n = 0; ioctl(fd, FIONREAD, &n); return n; }
static ssize_t np_recv_some(npend* e, int fd, void* b, size_t n, int block) {
    for (;;) {
        ssize_t r = recv(fd, b, n, MSG_DONTWAIT);
        if (r >= 0) return r;
        if (errno == EINTR) continue;
        if (errno == EAGAIN && block) { if (np_wait_fd(e, fd, 0)) return -2; continue; }
        return -1;
    }
}
static uint32_t np_do_read(npend* e, uint8_t* buf, uint32_t n, uint32_t* got, int block) {
    npinst* p = e->p;
    int msg = (p->pmode & 4) != 0;
    *got = 0;
    pthread_mutex_lock(&np_m);
    int fd = e->fd;
    uint32_t pre = (e->server && p->state == NP_LISTEN) ? 536 : (!e->server && p->disconnected) ? 233 : 0;
    pthread_mutex_unlock(&np_m);
    if (pre) return pre;
    if (fd < 0) return np_err_eof(e);
    if (!block && !np_avail(fd)) return 232;
    for (;;) {
        if (msg && !e->left) {
            uint32_t len;
            ssize_t r = np_recv_all(e, fd, &len, 4, 1);
            if (r == -2) return 995;
            if (r != 4) return *got ? 0 : np_err_eof(e);
            e->left = len;
            if (!len && e->readmsg) return 0;
        }
        uint32_t want = n - *got;
        if (msg && want > e->left) want = e->left;
        if (!want) {
            if (msg && e->readmsg && e->left) return 234;
            return 0;
        }
        ssize_t r = msg ? np_recv_all(e, fd, buf + *got, want, 1) : np_recv_some(e, fd, buf + *got, want, *got == 0);
        if (r == -2) return 995;
        if (r <= 0) return *got ? 0 : np_err_eof(e);
        *got += (uint32_t)r;
        if (msg) e->left -= (uint32_t)r;
        if (msg && e->readmsg) return e->left ? 234 : 0;
        if (!msg || *got == n || !np_avail(fd)) return 0;
    }
}
static uint32_t np_do_write(npend* e, const uint8_t* buf, uint32_t n, uint32_t* put) {
    npinst* p = e->p;
    *put = 0;
    pthread_mutex_lock(&np_m);
    int fd = e->fd;
    uint32_t pre = (e->server && p->state == NP_LISTEN) ? 536 : (!e->server && p->disconnected) ? 233 : 0;
    pthread_mutex_unlock(&np_m);
    if (pre) return pre;
    if (fd < 0) return 232;
    if (p->pmode & 4) {
        uint32_t len = n;
        if (send(fd, &len, 4, 0) != 4) return 232;
    }
    size_t done = 0;
    while (done < n) {
        ssize_t r = send(fd, buf + done, n - done, 0);
        if (r < 0 && errno == EINTR) continue;
        if (r < 0 && errno == EAGAIN) { if (np_wait_fd(e, fd, 1)) return 995; continue; }
        if (r <= 0) return 232;
        done += (size_t)r;
    }
    *put = n;
    return 0;
}
typedef struct { hobj* o; npend* e; uint8_t* buf; uint32_t n; uint64_t ov; int wr; } np_job;
static void np_run(void* a) {
    np_job* j = a;
    uint32_t got = 0, e = j->wr ? np_do_write(j->e, j->buf, j->n, &got) : np_do_read(j->e, j->buf, j->n, &got, 1);
    static const struct { uint32_t w, s; } st[] = { { 109, 0xC000014B }, { 232, 0xC00000B1 }, { 233, 0xC00000B0 }, { 234, 0x80000005 }, { 536, 0xC00000AD }, { 995, 0xC0000120 } };
    uint32_t status = 0;
    for (size_t i = 0; e && i < sizeof st / sizeof st[0]; i++) if (st[i].w == e) status = st[i].s;
    if (e && !status) status = 0xC0000001;
    k32_ov_complete(j->o, j->ov, got, status);
    free(j);
}
static int np_rw(hobj* o, void* rb, const void* wb, uint32_t n, uint32_t* got, uint64_t ov) {
    npend* e = o->data;
    uint32_t done = 0;
    if (ov && o->async) {
        if (!wb && e->fd >= 0 && np_avail(e->fd) == 0 && !(e->server && e->p->state == NP_LISTEN) && !e->nowait) {
            np_job* j = malloc(sizeof *j);
            *j = (np_job){ o, e, rb, n, ov, 0 };
            *(uint64_t*)ov = 0x103;
            dispatch_async_f(dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0), j, np_run);
            SETERR(997);
            return 0;
        }
    }
    uint32_t err = wb ? np_do_write(e, wb, n, &done) : np_do_read(e, rb, n, &done, !e->nowait);
    if (got) *got = done;
    if (ov) {
        uint32_t status = err == 234 ? 0x80000005u : err ? 0xC0000001u : 0;
        *(uint64_t*)ov = status;
        *(uint64_t*)(ov + 8) = done;
        if (!err || err == 234) k32_ov_complete(o, ov, done, err == 234 ? 0x80000005u : 0);
    }
    if (err) { SETERR(err); return 0; }
    return 1;
}
static int np_read_op(hobj* o, void* b, uint32_t n, uint32_t* g, uint64_t ov) { return np_rw(o, b, NULL, n, g, ov); }
static int np_write_op(hobj* o, const void* b, uint32_t n, uint32_t* p, uint64_t ov) { return np_rw(o, NULL, b, n, p, ov); }
static void np_cancel_op(hobj* o) { npend* e = o->data; if (write(e->wake[1], "x", 1) < 0) {} }
static void np_free_inst(npinst* p) {
    for (npinst** q = &npipes; *q; q = &(*q)->next) if (*q == p) { *q = p->next; break; }
    free(p);
}
static void np_close_op(hobj* o) {
    npend* e = o->data;
    pthread_mutex_lock(&np_m);
    npinst* p = e->p;
    if (e->fd >= 0) { shutdown(e->fd, SHUT_RDWR); close(e->fd); }
    if (e->server) { p->srv_closed = 1; p->sfd = -1; }
    else { p->cli_open = 0; p->cfd = -1; if (p->state == NP_CONNECTED) p->state = NP_CLOSING; }
    if (p->srv_closed && !p->cli_open) np_free_inst(p);
    pthread_cond_broadcast(&np_cv);
    pthread_mutex_unlock(&np_m);
    close(e->wake[0]);
    close(e->wake[1]);
    free(e);
    o->data = NULL;
}
static const k32_devops np_ops = { np_read_op, np_write_op, np_cancel_op, np_close_op };
static npend* np_of(uint64_t h) {
    hobj* o = k32_hget(h);
    return o && o->type == H_DEVICE && o->ops == &np_ops ? o->data : NULL;
}
static hobj* np_end(npinst* p, int server, int fd, uint32_t fa) {
    hobj* o = k32_obj_new(H_DEVICE);
    npend* e = calloc(1, sizeof *e);
    e->p = p;
    e->server = server;
    e->fd = fd;
    e->readmsg = server && (p->pmode & 2);
    e->nowait = server && (p->pmode & 1);
    if (pipe(e->wake) == 0) { fcntl(e->wake[0], F_SETFL, O_NONBLOCK); fcntl(e->wake[1], F_SETFL, O_NONBLOCK); }
    o->ops = &np_ops;
    o->data = e;
    o->async = (fa & 0x40000000u) != 0;
    o->fd = -1;
    return o;
}
static uint64_t create_npipe(const char* path, uint32_t om, uint32_t pm, uint32_t maxi, uint32_t outsz, uint32_t insz, uint32_t to) {
    char name[256];
    if (!np_name(path, name)) { SETERR(3); return INVALID_HANDLE; }
    if (!maxi || maxi > 255 || (om & 3) == 0 || (om & ~0xC10C0003u) || (pm & ~0xfu) || ((pm & 2) && !(pm & 4))) { SETERR(87); return INVALID_HANDLE; }
    pthread_mutex_lock(&np_m);
    int n = 0;
    npinst* first = NULL;
    for (npinst* q = npipes; q; q = q->next) if (!strcmp(q->name, name) && !q->srv_closed) { n++; if (!first) first = q; }
    if (first && n >= (int)first->maxinst && first->maxinst != 255) { pthread_mutex_unlock(&np_m); SETERR(231); return INVALID_HANDLE; }
    if ((om & 0x00080000u) && n) { pthread_mutex_unlock(&np_m); SETERR(5); return INVALID_HANDLE; }
    if (first && (first->maxinst != maxi || (first->pmode & 4) != (pm & 4))) { pthread_mutex_unlock(&np_m); SETERR(87); return INVALID_HANDLE; }
    npinst* p = calloc(1, sizeof *p);
    snprintf(p->name, sizeof p->name, "%s", name);
    p->omode = om;
    p->pmode = pm;
    p->maxinst = maxi;
    p->outsz = outsz;
    p->insz = insz;
    p->timeout = to ? to : 50;
    p->sfd = p->cfd = -1;
    p->next = npipes;
    npipes = p;
    hobj* o = np_end(p, 1, -1, om);
    p->srv = o;
    pthread_mutex_unlock(&np_m);
    SETERR(0);
    return k32_handle_add(o);
}
static uint64_t open_npipe(const char* path, uint32_t access, uint32_t fa) {
    char name[256];
    if (!np_name(path, name)) return 0;
    pthread_mutex_lock(&np_m);
    npinst* p = NULL;
    int any = 0;
    for (npinst* q = npipes; q; q = q->next) {
        if (strcmp(q->name, name) || q->srv_closed) continue;
        any = 1;
        if (q->state == NP_LISTEN && !q->cli_open && !p) p = q;
    }
    if (!p) { pthread_mutex_unlock(&np_m); SETERR(any ? 231 : 2); return INVALID_HANDLE; }
    int in = (p->omode & 3) == 1, out = (p->omode & 3) == 2;
    if ((in && (access & 0x80000000u)) || (out && (access & 0x40000000u))) { pthread_mutex_unlock(&np_m); SETERR(5); return INVALID_HANDLE; }
    int sv[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv)) { pthread_mutex_unlock(&np_m); SETERR(k32_errno(errno)); return INVALID_HANDLE; }
    int one = 1;
    setsockopt(sv[0], SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
    setsockopt(sv[1], SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
    p->sfd = sv[0];
    p->cfd = sv[1];
    p->state = NP_CONNECTED;
    p->cli_open = 1;
    p->disconnected = 0;
    npend* se = p->srv->data;
    se->fd = sv[0];
    se->left = 0;
    hobj* o = np_end(p, 0, sv[1], fa);
    uint64_t cov = p->conn_ov;
    p->conn_ov = 0;
    hobj* srv = p->srv;
    pthread_cond_broadcast(&np_cv);
    pthread_mutex_unlock(&np_m);
    if (cov) k32_ov_complete(srv, cov, 0, 0);
    SETERR(0);
    return k32_handle_add(o);
}
static void h_CreateNamedPipeW(y0_ctx* c) {
    char p[1024] = "";
    if (c->rcx) k32_w2u((const uint16_t*)c->rcx, p, sizeof p);
    RET(c, create_npipe(p, (uint32_t)c->rdx, (uint32_t)c->r8, (uint32_t)c->r9, (uint32_t)ARG(c, 4), (uint32_t)ARG(c, 5), (uint32_t)ARG(c, 6)));
}
static void h_CreateNamedPipeA(y0_ctx* c) { RET(c, create_npipe(c->rcx ? (const char*)c->rcx : "", (uint32_t)c->rdx, (uint32_t)c->r8, (uint32_t)c->r9, (uint32_t)ARG(c, 4), (uint32_t)ARG(c, 5), (uint32_t)ARG(c, 6))); }
static void h_ConnectNamedPipe(y0_ctx* c) {
    npend* e = np_of(c->rcx);
    uint64_t ov = c->rdx;
    if (!e || !e->server) { SETERR(e ? 1 : 6); RET(c, 0); return; }
    hobj* o = k32_hget(c->rcx);
    pthread_mutex_lock(&np_m);
    npinst* p = e->p;
    if (p->state == NP_CONNECTED) { pthread_mutex_unlock(&np_m); SETERR(535); RET(c, 0); return; }
    if (p->state == NP_CLOSING) { pthread_mutex_unlock(&np_m); SETERR(232); RET(c, 0); return; }
    if (e->nowait) { pthread_mutex_unlock(&np_m); SETERR(536); RET(c, 0); return; }
    if (ov && o->async) {
        p->conn_ov = ov;
        *(uint64_t*)ov = 0x103;
        pthread_mutex_unlock(&np_m);
        SETERR(997);
        RET(c, 0);
        return;
    }
    while (p->state == NP_LISTEN && !p->srv_closed) pthread_cond_wait(&np_cv, &np_m);
    pthread_mutex_unlock(&np_m);
    if (ov) k32_ov_complete(o, ov, 0, 0);
    RET(c, 1);
}
static void h_DisconnectNamedPipe(y0_ctx* c) {
    npend* e = np_of(c->rcx);
    if (!e || !e->server) { SETERR(e ? 1 : 6); RET(c, 0); return; }
    pthread_mutex_lock(&np_m);
    npinst* p = e->p;
    if (p->state == NP_LISTEN) { pthread_mutex_unlock(&np_m); SETERR(p->disconnected ? 233 : 536); RET(c, 0); return; }
    if (e->fd >= 0) { shutdown(e->fd, SHUT_RDWR); close(e->fd); }
    e->fd = -1;
    p->sfd = -1;
    p->state = NP_LISTEN;
    p->disconnected = 1;
    if (p->cli_open) p->cli_open = 0;
    pthread_cond_broadcast(&np_cv);
    pthread_mutex_unlock(&np_m);
    RET(c, 1);
}
static int wait_npipe(const char* path, uint32_t to) {
    char name[256];
    if (!np_name(path, name)) { SETERR(161); return 0; }
    pthread_mutex_lock(&np_m);
    int forever = to == 0xffffffffu, have_dl = 0;
    struct timespec dl;
    for (;;) {
        int any = 0, free_ = 0;
        uint32_t deft = 50;
        for (npinst* q = npipes; q; q = q->next) if (!strcmp(q->name, name) && !q->srv_closed) { any = 1; deft = q->timeout; if (q->state == NP_LISTEN && !q->cli_open) free_ = 1; }
        if (!any) { pthread_mutex_unlock(&np_m); SETERR(2); return 0; }
        if (free_) { pthread_mutex_unlock(&np_m); return 1; }
        if (!forever && !have_dl) {
            uint32_t ms = to ? to : deft;
            clock_gettime(CLOCK_REALTIME, &dl);
            dl.tv_sec += ms / 1000;
            dl.tv_nsec += (long)(ms % 1000) * 1000000L;
            if (dl.tv_nsec >= 1000000000L) { dl.tv_sec++; dl.tv_nsec -= 1000000000L; }
            have_dl = 1;
        }
        int r = forever ? pthread_cond_wait(&np_cv, &np_m) : pthread_cond_timedwait(&np_cv, &np_m, &dl);
        if (r == ETIMEDOUT) { pthread_mutex_unlock(&np_m); SETERR(121); return 0; }
    }
}
static void h_WaitNamedPipeW(y0_ctx* c) { char p[1024] = ""; if (c->rcx) k32_w2u((const uint16_t*)c->rcx, p, sizeof p); RET(c, wait_npipe(p, (uint32_t)c->rdx)); }
static void h_WaitNamedPipeA(y0_ctx* c) { RET(c, wait_npipe(c->rcx ? (const char*)c->rcx : "", (uint32_t)c->rdx)); }
static void h_SetNamedPipeHandleState(y0_ctx* c) {
    npend* e = np_of(c->rcx);
    if (!e) { SETERR(6); RET(c, 0); return; }
    if (c->rdx) {
        uint32_t m = *(const uint32_t*)c->rdx;
        if ((m & ~3u) || ((m & 2) && !(e->p->pmode & 4))) { SETERR(87); RET(c, 0); return; }
        e->readmsg = (m & 2) != 0;
        e->nowait = m & 1;
    }
    if ((c->r8 || c->r9) && e->server) { SETERR(87); RET(c, 0); return; }
    RET(c, 1);
}
static void h_GetNamedPipeInfo(y0_ctx* c) {
    npend* e = np_of(c->rcx);
    if (!e) { SETERR(6); RET(c, 0); return; }
    if (c->rdx) *(uint32_t*)c->rdx = (e->server ? 1u : 0u) | (e->p->pmode & 4);
    if (c->r8) *(uint32_t*)c->r8 = e->p->outsz;
    if (c->r9) *(uint32_t*)c->r9 = e->p->insz;
    if (ARG(c, 4)) *(uint32_t*)ARG(c, 4) = e->p->maxinst;
    RET(c, 1);
}
static void h_GetNamedPipeHandleStateW(y0_ctx* c) {
    npend* e = np_of(c->rcx);
    if (!e) { SETERR(6); RET(c, 0); return; }
    if (c->rdx) *(uint32_t*)c->rdx = (uint32_t)(e->nowait ? 1 : 0) | (e->readmsg ? 2u : 0u);
    pthread_mutex_lock(&np_m);
    if (c->r8) *(uint32_t*)c->r8 = (uint32_t)np_count(e->p->name);
    pthread_mutex_unlock(&np_m);
    if ((ARG(c, 5) || ARG(c, 6)) && e->server) { SETERR(87); RET(c, 0); return; }
    if (ARG(c, 5) && ARG(c, 6)) { char u[128]; snprintf(u, sizeof u, "%s", getenv("USER") ? getenv("USER") : "user"); for (uint32_t i = 0; i < (uint32_t)ARG(c, 6); i++) { ((uint16_t*)ARG(c, 5))[i] = (uint8_t)u[i]; if (!u[i]) break; } }
    RET(c, 1);
}
static void h_GetNamedPipeHandleStateA(y0_ctx* c) { h_GetNamedPipeHandleStateW(c); }
static int np_peek(uint64_t h, void* buf, uint32_t n, uint32_t* rd, uint32_t* avail, uint32_t* left) {
    npend* e = np_of(h);
    if (!e) return -1;
    pthread_mutex_lock(&np_m);
    int fd = e->fd;
    int listen = e->server && e->p->state == NP_LISTEN;
    pthread_mutex_unlock(&np_m);
    if (listen) { SETERR(536); return 0; }
    if (fd < 0) { SETERR(e->server ? 109 : e->p->disconnected ? 233 : 109); return 0; }
    int tot = np_avail(fd);
    uint8_t* tmp = malloc((size_t)tot + 1);
    ssize_t r = tot ? recv(fd, tmp, (size_t)tot, MSG_PEEK | MSG_DONTWAIT) : 0;
    if (r < 0) r = 0;
    if (r == 0 && tot == 0) {
        char x;
        ssize_t z = recv(fd, &x, 1, MSG_PEEK | MSG_DONTWAIT);
        if (z == 0) { free(tmp); SETERR(109); return 0; }
    }
    uint32_t data = 0, first = 0, copied = 0;
    size_t i = 0;
    uint32_t msgleft = e->left;
    if (e->p->pmode & 4) {
        int firstmsg = 1;
        while (i < (size_t)r) {
            uint32_t chunk;
            if (msgleft) chunk = msgleft;
            else { if (i + 4 > (size_t)r) break; memcpy(&chunk, tmp + i, 4); i += 4; }
            uint32_t have = (uint32_t)((size_t)r - i) < chunk ? (uint32_t)((size_t)r - i) : chunk;
            if (firstmsg) { first = chunk; if (buf) { uint32_t k = have < n ? have : n; memcpy(buf, tmp + i, k); copied = k; } firstmsg = 0; }
            data += have;
            i += have;
            msgleft = 0;
        }
    } else {
        data = (uint32_t)r;
        if (buf) { copied = (uint32_t)r < n ? (uint32_t)r : n; memcpy(buf, tmp, copied); }
    }
    free(tmp);
    if (rd) *rd = copied;
    if (avail) *avail = data;
    if (left) *left = (e->p->pmode & 4) && first > copied ? first - copied : 0;
    return 1;
}
static void h_TransactNamedPipe(y0_ctx* c) {
    npend* e = np_of(c->rcx);
    if (!e) { SETERR(6); RET(c, 0); return; }
    if (!(e->p->pmode & 4) || !e->readmsg) { SETERR(230); RET(c, 0); return; }
    uint32_t put = 0, got = 0;
    uint32_t err = np_do_write(e, (const uint8_t*)c->rdx, (uint32_t)c->r8, &put);
    if (!err) err = np_do_read(e, (uint8_t*)c->r9, (uint32_t)ARG(c, 4), &got, 1);
    if (ARG(c, 5)) *(uint32_t*)ARG(c, 5) = got;
    if (ARG(c, 6)) { hobj* o = k32_hget(c->rcx); k32_ov_complete(o, ARG(c, 6), got, err == 234 ? 0x80000005u : err ? 0xC0000001u : 0); }
    if (err) { SETERR(err); RET(c, 0); return; }
    RET(c, 1);
}
static void call_npipe(y0_ctx* c, const char* path) {
    if (!wait_npipe(path, (uint32_t)ARG(c, 6))) { RET(c, 0); return; }
    uint64_t h = open_npipe(path, 0xC0000000u, 0);
    if (h == INVALID_HANDLE || !h) { RET(c, 0); return; }
    npend* e = np_of(h);
    e->readmsg = 1;
    uint32_t put = 0, got = 0;
    uint32_t err = (e->p->pmode & 4) ? np_do_write(e, (const uint8_t*)c->rdx, (uint32_t)c->r8, &put) : 230;
    if (!err) err = np_do_read(e, (uint8_t*)c->r9, (uint32_t)ARG(c, 4), &got, 1);
    if (ARG(c, 5)) *(uint32_t*)ARG(c, 5) = got;
    y0_ctx t = *c;
    t.rcx = h;
    y0_host_impl("kernel32", "CloseHandle")(&t);
    if (err) { SETERR(err); RET(c, 0); return; }
    RET(c, 1);
}
static void h_CallNamedPipeW(y0_ctx* c) { char p[1024] = ""; if (c->rcx) k32_w2u((const uint16_t*)c->rcx, p, sizeof p); call_npipe(c, p); }
static void h_CallNamedPipeA(y0_ctx* c) { call_npipe(c, c->rcx ? (const char*)c->rcx : ""); }
static void h_GetNamedPipeClientProcessId(y0_ctx* c) { if (!np_of(c->rcx)) { SETERR(6); RET(c, 0); return; } if (c->rdx) *(uint32_t*)c->rdx = (uint32_t)getpid(); RET(c, 1); }
static void h_GetNamedPipeServerProcessId(y0_ctx* c) { h_GetNamedPipeClientProcessId(c); }
static void h_ImpersonateNamedPipeClient(y0_ctx* c) { if (!np_of(c->rcx)) { SETERR(6); RET(c, 0); return; } RET(c, 1); }
static uint64_t open_file(const char* path, uint32_t access, uint32_t share, uint32_t disp, uint32_t fa) {
    char hp[1024];
    if (path && (!strncmp(path, "\\\\?\\", 4) || !strncmp(path, "\\\\.\\", 4))) {
        uint64_t p = open_npipe(path, access, fa);
        if (p) return p;
    }
    if (k32_device_open && path && (!strncmp(path, "\\\\?\\", 4) || !strncmp(path, "\\\\.\\", 4))) {
        uint64_t h = k32_device_open(path, access, share, fa);
        if (h) return h;
    }
    if (!to_host(path, hp)) return INVALID_HANDLE;
    if (!strcmp(hp, "/dev/null")) {
        hobj* o = k32_obj_new(H_FILE);
        o->fd = open("/dev/null", O_RDWR);
        SETERR(0);
        return k32_handle_add(o);
    }
    if (disp < 1 || disp > 5) { SETERR(87); return INVALID_HANDLE; }
    struct stat st;
    int existed = stat(hp, &st) == 0;
    uint32_t acc = want_access(access);
    if (existed && S_ISDIR(st.st_mode)) {
        if (!(fa & 0x02000000u) || disp == 1 || disp == 2) { SETERR(disp == 1 ? 80 : 5); return INVALID_HANDLE; }
        int fd = open(hp, O_RDONLY);
        if (fd < 0) { SETERR(k32_errno(errno)); return INVALID_HANDLE; }
        hobj* o = k32_obj_new(H_FILE);
        o->fd = fd;
        o->is_dir = 1;
        o->access = access;
        o->share = 7;
        o->dev = (uint64_t)st.st_dev;
        o->ino = st.st_ino;
        snprintf(o->path, sizeof o->path, "%s", hp);
        SETERR(0);
        return k32_handle_add(o);
    }
    if (existed && disp == 1) { SETERR(80); return INVALID_HANDLE; }
    if (!existed && (disp == 3 || disp == 5)) { SETERR(missing_err(hp)); return INVALID_HANDLE; }
    if (disp == 5 && !(acc & 2)) { SETERR(87); return INVALID_HANDLE; }
    if (existed && !(st.st_mode & S_IWUSR) && ((acc & 2) || disp == 2 || disp == 5)) { SETERR(5); return INVALID_HANDLE; }
    pthread_mutex_lock(&file_m);
    if (existed && share_conflict((uint64_t)st.st_dev, st.st_ino, acc, share & 7)) { pthread_mutex_unlock(&file_m); SETERR(32); return INVALID_HANDLE; }
    int fl = (acc & 3) == 3 ? O_RDWR : (acc & 2) ? O_WRONLY : O_RDONLY;
    if ((access & 4) && !(access & 2) && !(access & 0x50000000u)) fl |= O_APPEND;
    if (disp == 1) fl |= O_CREAT | O_EXCL;
    if (disp == 2) fl |= O_CREAT | O_TRUNC;
    if (disp == 4) fl |= O_CREAT;
    if (disp == 5) fl |= O_TRUNC;
    int fd = open(hp, fl, 0644);
    if (fd < 0 && (fl & O_ACCMODE) == O_RDONLY && errno == EACCES) fd = open(hp, O_EVTONLY);
    if (fd < 0) {
        int e = errno;
        pthread_mutex_unlock(&file_m);
        SETERR(e == ENOENT ? missing_err(hp) : e == EEXIST ? 80 : k32_errno(e));
        if (getenv("Y0_FILES")) fprintf(stderr, "[y0 file] open %s failed errno %d\n", hp, e);
        return INVALID_HANDLE;
    }
    fstat(fd, &st);
    hobj* o = k32_obj_new(H_FILE);
    o->fd = fd;
    o->access = access;
    o->share = share & 7;
    o->flags = fa;
    o->dev = (uint64_t)st.st_dev;
    o->ino = st.st_ino;
    o->delete_on_close = (fa & 0x04000000u) != 0;
    o->async = (fa & 0x40000000u) != 0;
    o->append = (fl & O_APPEND) != 0;
    snprintf(o->path, sizeof o->path, "%s", hp);
    o->next_open = open_files;
    open_files = o;
    pthread_mutex_unlock(&file_m);
    if (!existed) {
        uint32_t a = (fa & 0x7fa7 & ~0x80u) | 0x20;
        if (a != 0x20) set_attrs(hp, a);
    } else if (disp == 2 && (fa & 0x7fa7)) set_attrs(hp, (fa & 0x7fa7) | 0x20);
    SETERR(existed && (disp == 2 || disp == 4) ? 183 : 0);
    if (getenv("Y0_FILES")) fprintf(stderr, "[y0 file] open %s\n", hp);
    return k32_handle_add(o);
}

void k32_file_destroy(hobj* o) {
    if (o->type == H_FILE) {
        pthread_mutex_lock(&file_m);
        for (hobj** p = &open_files; *p; p = &(*p)->next_open) if (*p == o) { *p = o->next_open; break; }
        pthread_mutex_unlock(&file_m);
        if (o->delete_on_close && o->path[0]) unlink(o->path);
    }
    if (o->type == H_FIND) free(o->data);
    if (o->type == H_DEVICE && o->ops && o->ops->close) o->ops->close(o);
    if (o->fd >= 0) close(o->fd);
    o->fd = -1;
}

static void h_CreateFileA(y0_ctx* c) { RET(c, open_file((const char*)c->rcx, (uint32_t)c->rdx, (uint32_t)c->r8, (uint32_t)ARG(c, 4), (uint32_t)ARG(c, 5))); }
static void h_CreateFileW(y0_ctx* c) { W2U(c->rcx, b); RET(c, open_file(b, (uint32_t)c->rdx, (uint32_t)c->r8, (uint32_t)ARG(c, 4), (uint32_t)ARG(c, 5))); }
static void h_CreateFile2(y0_ctx* c) {
    W2U(c->rcx, b);
    uint32_t fa = 0;
    if (ARG(c, 4)) fa = *(uint32_t*)(ARG(c, 4) + 4) | *(uint32_t*)(ARG(c, 4) + 8);
    RET(c, open_file(b, (uint32_t)c->rdx, (uint32_t)c->r8, (uint32_t)c->r9, fa));
}
static void h__lopen(y0_ctx* c) {
    uint64_t h = open_file((const char*)c->rcx, (uint32_t)c->rdx & 3 ? 0xc0000000u : 0x80000000u, 3, 3, 0);
    RET(c, h == INVALID_HANDLE ? (uint64_t)-1 : h);
}
static void h__lclose(y0_ctx* c) { k32_close(c->rcx); RET(c, 0); }

static uint64_t std_h[3] = { 0xfffffffffffffff6ull, 0xfffffffffffffff5ull, 0xfffffffffffffff4ull };
static int fd_of(uint64_t h, hobj** po) {
    if (po) *po = NULL;
    if (h >= 0xfffffffffffffff4ull && h <= 0xfffffffffffffff6ull) return h == 0xfffffffffffffff6ull ? 0 : h == 0xfffffffffffffff5ull ? 1 : 2;
    hobj* o = k32_hget(h);
    if (!o || (o->type != H_FILE && o->type != H_PIPE)) return -1;
    if (po) *po = o;
    return o->fd;
}

static void post_completion(hobj* o, uint64_t ov, uint32_t bytes) {
    hobj* port = o ? o->port : NULL;
    if (!port || !ov || o->skip_port) return;
    uint64_t* pk = calloc(1, 32);
    pk[0] = o->key;
    pk[1] = ov;
    pk[2] = bytes;
    pthread_mutex_lock(&port->m);
    uint64_t** q = (uint64_t**)&port->data;
    while (*q) q = (uint64_t**)&(*q)[3];
    *q = pk;
    pthread_cond_signal(&port->cv);
    pthread_mutex_unlock(&port->m);
}

static void ov_complete(uint64_t ov, uint64_t done, uint32_t status) {
    if (!ov) return;
    *(uint64_t*)ov = status;
    *(uint64_t*)(ov + 8) = done;
    uint64_t ev = *(uint64_t*)(ov + 24) & ~1ull;
    if (!ev) return;
    pthread_mutex_lock(&k32_dlk);
    hobj* e = k32_hget(ev);
    if (e && e->type == H_EVENT) { e->signaled = 1; k32_signal(e); }
    pthread_mutex_unlock(&k32_dlk);
}

void k32_ov_complete(hobj* o, uint64_t ov, uint64_t done, uint32_t status) {
    ov_complete(ov, done, status);
    if (!status) post_completion(o, ov, (uint32_t)done);
}
static hobj* device_of(uint64_t h) {
    if (h >= 0xfffffffffffffff4ull) return NULL;
    hobj* o = k32_hget(h);
    return o && o->type == H_DEVICE && o->ops ? o : NULL;
}
static int do_read(uint64_t h, void* buf, uint32_t want, uint32_t* got, uint64_t ov) {
    hobj* d = device_of(h);
    if (d) { if (got) *got = 0; return d->ops->read(d, buf, want, got, ov); }
    hobj* o;
    int fd = fd_of(h, &o);
    if (got) *got = 0;
    if (fd < 0) { SETERR(6); return 0; }
    if (o && !(want_access(o->access) & 1) && o->type == H_FILE) { SETERR(5); return 0; }
    size_t done = 0;
    if (ov && (!o || o->type == H_FILE)) {
        off_t off = (off_t)(*(uint32_t*)(ov + 16) | (uint64_t)*(uint32_t*)(ov + 20) << 32);
        while (done < want) {
            ssize_t r = pread(fd, (char*)buf + done, want - done, off + (off_t)done);
            if (r <= 0) break;
            done += (size_t)r;
        }
        if (o && !o->async) lseek(fd, off + (off_t)done, SEEK_SET);
        if (!done && want) { ov_complete(ov, 0, 0xC0000011u); SETERR(38); return 0; }
        ov_complete(ov, done, 0);
        if (got) *got = (uint32_t)done;
        post_completion(o, ov, (uint32_t)done);
        return 1;
    }
    int pipe = o && o->type == H_PIPE;
    while (done < want) {
        ssize_t r = read(fd, (char*)buf + done, want - done);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) break;
        done += (size_t)r;
        if (pipe || isatty(fd)) break;
    }
    if (got) *got = (uint32_t)done;
    if (pipe && !done && want) { SETERR(109); return 0; }
    if (ov) { ov_complete(ov, done, 0); post_completion(o, ov, (uint32_t)done); }
    return 1;
}

static int do_write(uint64_t h, const void* buf, uint32_t n, uint32_t* put, uint64_t ov) {
    hobj* d = device_of(h);
    if (d) { if (put) *put = 0; return d->ops->write(d, buf, n, put, ov); }
    hobj* o;
    int fd = fd_of(h, &o);
    if (put) *put = 0;
    if (fd < 0) { SETERR(6); return 0; }
    if (o && o->type == H_FILE && !(want_access(o->access) & 2) && !(o->access & 4)) { SETERR(5); return 0; }
    ssize_t r;
    if (ov && o && o->type == H_FILE && !o->append) {
        uint32_t lo = *(uint32_t*)(ov + 16), hi = *(uint32_t*)(ov + 20);
        if (lo == 0xffffffffu && hi == 0xffffffffu) r = write(fd, buf, n);
        else {
            off_t off = (off_t)(lo | (uint64_t)hi << 32);
            r = pwrite(fd, buf, n, off);
            if (r >= 0 && !o->async) lseek(fd, off + r, SEEK_SET);
        }
    } else r = write(fd, buf, n);
    if (r < 0) { SETERR(k32_errno(errno)); return 0; }
    if (put) *put = (uint32_t)r;
    if (ov) { ov_complete(ov, (uint64_t)r, 0); post_completion(o, ov, (uint32_t)r); }
    return 1;
}

static void h_ReadFile(y0_ctx* c) { RET(c, do_read(c->rcx, (void*)c->rdx, (uint32_t)c->r8, (uint32_t*)c->r9, ARG(c, 4))); }
static void h_WriteFile(y0_ctx* c) { RET(c, do_write(c->rcx, (const void*)c->rdx, (uint32_t)c->r8, (uint32_t*)c->r9, ARG(c, 4))); }
static void h_ReadFileEx(y0_ctx* c) {
    uint32_t got = 0;
    int ok = do_read(c->rcx, (void*)c->rdx, (uint32_t)c->r8, &got, c->r9);
    if (ok) k32_queue_apc(k32_self(), ARG(c, 4), 0, got, c->r9);
    RET(c, ok);
}
static void h_WriteFileEx(y0_ctx* c) {
    uint32_t put = 0;
    int ok = do_write(c->rcx, (const void*)c->rdx, (uint32_t)c->r8, &put, c->r9);
    if (ok) k32_queue_apc(k32_self(), ARG(c, 4), 0, put, c->r9);
    RET(c, ok);
}
uint32_t k32_status_error(uint32_t st) {
    switch (st) {
    case 0: return 0;
    case 0x103: return 996;
    case 0xC0000011u: return 38;
    case 0xC0000120u: return 995;
    case 0xC000020Du: return 64;
    case 0xC0000236u: return 1225;
    case 0xC0000241u: return 1236;
    case 0xC000023Cu: return 1231;
    case 0xC000023Du: return 1232;
    case 0xC00000B5u: return 121;
    case 0xC000020Au: return 52;
    case 0x80000005u: return 234;
    case 0xC000000Du: return 87;
    case 0xC0000008u: return 6;
    case 0xC00000B0u: return 109;
    case 0xC000014Bu: return 109;
    default: return 31;
    }
}
static void h_GetOverlappedResult(y0_ctx* c) {
    uint64_t ov = c->rdx;
    uint32_t st = (uint32_t)*(uint64_t*)ov;
    if (st == 0x103 && c->r9) {
        uint64_t ev = *(uint64_t*)(ov + 24) & ~1ull;
        if (ev) k32_wait(1, &ev, 0, 0xffffffffu, 0);
        st = (uint32_t)*(uint64_t*)ov;
    }
    if (c->r8) *(uint32_t*)c->r8 = (uint32_t)*(uint64_t*)(ov + 8);
    if (st == 0x103) { SETERR(996); RET(c, 0); return; }
    if (st) { SETERR(k32_status_error(st)); RET(c, 0); return; }
    RET(c, 1);
}
static void h_GetOverlappedResultEx(y0_ctx* c) { c->r9 = 1; h_GetOverlappedResult(c); }
static void h_CancelIo(y0_ctx* c) { hobj* d = device_of(c->rcx); if (d && d->ops->cancel) d->ops->cancel(d); RET(c, 1); }
static void h_CancelIoEx(y0_ctx* c) {
    hobj* d = device_of(c->rcx);
    if (d && d->ops->cancel) { d->ops->cancel(d); RET(c, 1); return; }
    SETERR(1168);
    RET(c, 0);
}
static void h_CancelSynchronousIo(y0_ctx* c) { SETERR(1168); RET(c, 0); }
static void h_HasOverlappedIoCompleted(y0_ctx* c) { RET(c, *(uint64_t*)c->rcx != 0x103); }

static void h_CreateIoCompletionPort(y0_ctx* c) {
    uint64_t fh = c->rcx, port = c->rdx;
    hobj* p;
    uint64_t ph = port;
    if (!port) {
        p = k32_obj_new(H_IOCP);
        ph = k32_handle_add(p);
    } else {
        p = k32_hget_type(port, H_IOCP);
        if (!p) { SETERR(87); RET(c, 0); return; }
        pthread_mutex_lock(&k32_dlk);
        p->refs++;
        pthread_mutex_unlock(&k32_dlk);
        ph = k32_handle_add(p);
    }
    if (fh != INVALID_HANDLE) {
        hobj* f = k32_hget(fh);
        if (!f) { SETERR(6); RET(c, 0); return; }
        f->port = p;
        f->key = c->r8;
    }
    RET(c, port ? port : ph);
}
static int iocp_pop(hobj* p, uint32_t ms, uint64_t* out) {
    pthread_mutex_lock(&p->m);
    struct timespec rel = { ms / 1000, (long)(ms % 1000) * 1000000 };
    uint64_t start = clock_gettime_nsec_np(CLOCK_MONOTONIC);
    while (!p->data) {
        if (ms == 0) { pthread_mutex_unlock(&p->m); return 0; }
        if (ms == 0xffffffffu) pthread_cond_wait(&p->cv, &p->m);
        else {
            uint64_t el = clock_gettime_nsec_np(CLOCK_MONOTONIC) - start;
            if (el >= (uint64_t)ms * 1000000ull) { pthread_mutex_unlock(&p->m); return 0; }
            uint64_t left = (uint64_t)ms * 1000000ull - el;
            rel.tv_sec = (time_t)(left / 1000000000ull);
            rel.tv_nsec = (long)(left % 1000000000ull);
            pthread_cond_timedwait_relative_np(&p->cv, &p->m, &rel);
        }
    }
    uint64_t* pk = p->data;
    p->data = (void*)pk[3];
    pthread_mutex_unlock(&p->m);
    memcpy(out, pk, 24);
    free(pk);
    return 1;
}
static void h_GetQueuedCompletionStatus(y0_ctx* c) {
    hobj* p = k32_hget_type(c->rcx, H_IOCP);
    if (!p) { SETERR(6); RET(c, 0); return; }
    uint64_t pk[3];
    k32_drain_pool();
    if (!iocp_pop(p, (uint32_t)ARG(c, 4), pk)) { *(uint64_t*)c->r9 = 0; SETERR(258); RET(c, 0); return; }
    *(uint32_t*)c->rdx = (uint32_t)pk[2];
    *(uint64_t*)c->r8 = pk[0];
    *(uint64_t*)c->r9 = pk[1];
    uint32_t st = pk[1] && (pk[2] >> 32) ? (uint32_t)*(uint64_t*)pk[1] : 0;
    if (st) { SETERR(k32_status_error(st)); RET(c, 0); return; }
    RET(c, 1);
}
static void h_GetQueuedCompletionStatusEx(y0_ctx* c) {
    hobj* p = k32_hget_type(c->rcx, H_IOCP);
    if (!p) { SETERR(6); RET(c, 0); return; }
    uint8_t* ents = (uint8_t*)c->rdx;
    uint32_t cap = (uint32_t)c->r8, n = 0;
    uint64_t pk[3];
    if (!iocp_pop(p, (uint32_t)ARG(c, 4), pk)) { SETERR(258); RET(c, 0); return; }
    do {
        uint64_t* e = (uint64_t*)(ents + 32 * n);
        e[0] = pk[0];
        e[1] = pk[1];
        e[2] = 0;
        *(uint32_t*)&e[3] = (uint32_t)pk[2];
        n++;
    } while (n < cap && iocp_pop(p, 0, pk));
    *(uint32_t*)c->r9 = n;
    RET(c, 1);
}
static void h_PostQueuedCompletionStatus(y0_ctx* c) {
    hobj* p = k32_hget_type(c->rcx, H_IOCP);
    if (!p) { SETERR(6); RET(c, 0); return; }
    hobj tmp = { 0 };
    tmp.port = p;
    tmp.key = c->r8;
    uint64_t* pk = calloc(1, 32);
    pk[0] = c->r8;
    pk[1] = c->r9;
    pk[2] = (uint32_t)c->rdx;
    pthread_mutex_lock(&p->m);
    uint64_t** q = (uint64_t**)&p->data;
    while (*q) q = (uint64_t**)&(*q)[3];
    *q = pk;
    pthread_cond_signal(&p->cv);
    pthread_mutex_unlock(&p->m);
    RET(c, 1);
}
static void h_SetFileCompletionNotificationModes(y0_ctx* c) {
    hobj* o = k32_hget(c->rcx);
    if (!o) { SETERR(6); RET(c, 0); return; }
    o->skip_port = (c->rdx & 1) != 0;
    RET(c, 1);
}

static void h_GetFileSize(y0_ctx* c) {
    struct stat st;
    int fd = fd_of(c->rcx, NULL);
    if (fd < 0 || fstat(fd, &st)) { SETERR(6); RET(c, 0xffffffffu); return; }
    SETERR(0);
    if (c->rdx) *(uint32_t*)c->rdx = (uint32_t)((uint64_t)st.st_size >> 32);
    RET(c, (uint32_t)st.st_size);
}
static void h_GetFileSizeEx(y0_ctx* c) {
    struct stat st;
    int fd = fd_of(c->rcx, NULL);
    if (fd < 0 || fstat(fd, &st)) { SETERR(6); RET(c, 0); return; }
    *(int64_t*)c->rdx = st.st_size;
    RET(c, 1);
}
static void h_SetFilePointer(y0_ctx* c) {
    int fd = fd_of(c->rcx, NULL);
    if (fd < 0) { SETERR(6); RET(c, 0xffffffffu); return; }
    int64_t off = (int32_t)c->rdx;
    if (c->r8) off = (int64_t)((uint64_t)*(uint32_t*)c->r8 << 32 | (uint32_t)c->rdx);
    if ((uint32_t)c->r9 > 2) { SETERR(87); RET(c, 0xffffffffu); return; }
    off_t r = lseek(fd, off, (int)c->r9);
    if (r < 0) { SETERR(131); RET(c, 0xffffffffu); return; }
    if (c->r8) *(int32_t*)c->r8 = (int32_t)(r >> 32);
    SETERR(0);
    RET(c, (uint32_t)r);
}
static void h_SetFilePointerEx(y0_ctx* c) {
    int fd = fd_of(c->rcx, NULL);
    if (fd < 0) { SETERR(6); RET(c, 0); return; }
    if ((uint32_t)c->r9 > 2) { SETERR(87); RET(c, 0); return; }
    off_t r = lseek(fd, (off_t)c->rdx, (int)c->r9);
    if (r < 0) { SETERR(131); RET(c, 0); return; }
    if (c->r8) *(int64_t*)c->r8 = r;
    RET(c, 1);
}
static void h_SetEndOfFile(y0_ctx* c) {
    int fd = fd_of(c->rcx, NULL);
    if (fd < 0) { SETERR(6); RET(c, 0); return; }
    if (ftruncate(fd, lseek(fd, 0, SEEK_CUR))) { SETERR(k32_errno(errno)); RET(c, 0); return; }
    RET(c, 1);
}
static void h_SetFileValidData(y0_ctx* c) { RET(c, 1); }
static void h_FlushFileBuffers(y0_ctx* c) {
    int fd = fd_of(c->rcx, NULL);
    if (fd < 0) { SETERR(6); RET(c, 0); return; }
    fsync(fd);
    RET(c, 1);
}
static void h_LockFile(y0_ctx* c) { RET(c, 1); }
static void h_UnlockFile(y0_ctx* c) { RET(c, 1); }
static void h_LockFileEx(y0_ctx* c) { RET(c, 1); }
static void h_UnlockFileEx(y0_ctx* c) { RET(c, 1); }
static void h_GetFileType(y0_ctx* c) {
    hobj* o;
    int fd = fd_of(c->rcx, &o);
    if (fd < 0) { SETERR(6); RET(c, 0); return; }
    if (o && o->type == H_PIPE) { RET(c, 3); return; }
    struct stat st;
    fstat(fd, &st);
    SETERR(0);
    RET(c, S_ISCHR(st.st_mode) ? 2 : (S_ISFIFO(st.st_mode) || S_ISSOCK(st.st_mode)) ? 3 : 1);
}

static void fill_times(const struct stat* st, uint8_t* p) {
    uint64_t cr = ts_to_ft(st->st_birthtimespec), ac = ts_to_ft(st->st_atimespec), wr = ts_to_ft(st->st_mtimespec);
    memcpy(p, &cr, 8);
    memcpy(p + 8, &ac, 8);
    memcpy(p + 16, &wr, 8);
}
static void fill_attr_data(const char* hp, const struct stat* st, uint8_t* out) {
    uint32_t a = attrs_of(hp, st);
    memcpy(out, &a, 4);
    fill_times(st, out + 4);
    uint32_t hi = S_ISDIR(st->st_mode) ? 0 : (uint32_t)((uint64_t)st->st_size >> 32), lo = S_ISDIR(st->st_mode) ? 0 : (uint32_t)st->st_size;
    memcpy(out + 28, &hi, 4);
    memcpy(out + 32, &lo, 4);
}

static void h_GetFileInformationByHandle(y0_ctx* c) {
    hobj* o;
    int fd = fd_of(c->rcx, &o);
    struct stat st;
    if (fd < 0 || fstat(fd, &st)) { SETERR(6); RET(c, 0); return; }
    uint8_t* p = (uint8_t*)c->rdx;
    memset(p, 0, 52);
    fill_attr_data(o ? o->path : "", &st, p);
    uint32_t links = (uint32_t)st.st_nlink, serial = (uint32_t)st.st_dev, idhi = (uint32_t)(st.st_ino >> 32), idlo = (uint32_t)st.st_ino;
    memcpy(p + 32, p + 28, 8);
    memcpy(p + 28, &serial, 4);
    memcpy(p + 40, &links, 4);
    memcpy(p + 44, &idhi, 4);
    memcpy(p + 48, &idlo, 4);
    RET(c, 1);
}
static void h_GetFileInformationByHandleEx(y0_ctx* c) {
    hobj* o;
    int fd = fd_of(c->rcx, &o);
    struct stat st;
    if (fd < 0 || fstat(fd, &st)) { SETERR(6); RET(c, 0); return; }
    uint32_t cls = (uint32_t)c->rdx;
    uint8_t* p = (uint8_t*)c->r8;
    uint32_t cap = (uint32_t)c->r9;
    if (cls == 0) {
        if (cap < 40) { SETERR(24); RET(c, 0); return; }
        memset(p, 0, 40);
        uint64_t cr = ts_to_ft(st.st_birthtimespec), ac = ts_to_ft(st.st_atimespec), wr = ts_to_ft(st.st_mtimespec);
        memcpy(p, &cr, 8); memcpy(p + 8, &ac, 8); memcpy(p + 16, &wr, 8); memcpy(p + 24, &wr, 8);
        *(uint32_t*)(p + 32) = attrs_of(o ? o->path : "", &st);
    } else if (cls == 1) {
        if (cap < 24) { SETERR(24); RET(c, 0); return; }
        memset(p, 0, 24);
        *(int64_t*)p = (int64_t)st.st_blocks * 512;
        *(int64_t*)(p + 8) = S_ISDIR(st.st_mode) ? 0 : st.st_size;
        *(uint32_t*)(p + 16) = (uint32_t)st.st_nlink;
        p[20] = o && o->delete_on_close;
        p[21] = S_ISDIR(st.st_mode);
    } else if (cls == 9) {
        *(uint32_t*)p = attrs_of(o ? o->path : "", &st);
        *(uint32_t*)(p + 4) = 0;
    } else if (cls == 18) {
        memset(p, 0, 24);
        *(uint64_t*)p = (uint64_t)st.st_dev;
        *(uint64_t*)(p + 8) = st.st_ino;
    } else if (cls == 2) {
        uint16_t w[1024];
        const char* tail = o && o->path[0] ? o->path : "";
        size_t n = k32_u2w(tail, w, 1024);
        for (size_t i = 0; i < n; i++) if (w[i] == '/') w[i] = '\\';
        *(uint32_t*)p = (uint32_t)(n * 2);
        memcpy(p + 4, w, n * 2 < cap - 4 ? n * 2 : cap - 4);
    } else { SETERR(87); RET(c, 0); return; }
    RET(c, 1);
}
static void h_SetFileInformationByHandle(y0_ctx* c) {
    hobj* o;
    int fd = fd_of(c->rcx, &o);
    if (fd < 0 || !o) { SETERR(6); RET(c, 0); return; }
    uint32_t cls = (uint32_t)c->rdx;
    uint8_t* p = (uint8_t*)c->r8;
    if (cls == 4) o->delete_on_close = p[0] != 0;
    else if (cls == 6 || cls == 5) { if (cls == 6 && ftruncate(fd, *(int64_t*)p)) { SETERR(k32_errno(errno)); RET(c, 0); return; } }
    else if (cls == 0) {
        struct timespec t[2];
        int64_t ac = *(int64_t*)(p + 8), wr = *(int64_t*)(p + 16);
        t[0] = ac > 0 ? ft_to_ts((uint64_t)ac) : (struct timespec){ 0, UTIME_OMIT };
        t[1] = wr > 0 ? ft_to_ts((uint64_t)wr) : (struct timespec){ 0, UTIME_OMIT };
        futimens(fd, t);
        if (*(uint32_t*)(p + 32)) set_attrs(o->path, *(uint32_t*)(p + 32));
    } else if (cls == 21) o->delete_on_close = (*(uint32_t*)p & 1) != 0;
    RET(c, 1);
}

static void h_GetFileTime(y0_ctx* c) {
    int fd = fd_of(c->rcx, NULL);
    struct stat st;
    if (fd < 0 || fstat(fd, &st)) { SETERR(6); RET(c, 0); return; }
    uint8_t t[24];
    fill_times(&st, t);
    if (c->rdx) memcpy((void*)c->rdx, t, 8);
    if (c->r8) memcpy((void*)c->r8, t + 8, 8);
    if (c->r9) memcpy((void*)c->r9, t + 16, 8);
    RET(c, 1);
}
static void h_SetFileTime(y0_ctx* c) {
    hobj* o;
    int fd = fd_of(c->rcx, &o);
    if (fd < 0) { SETERR(6); RET(c, 0); return; }
    struct timespec t[2] = { { 0, UTIME_OMIT }, { 0, UTIME_OMIT } };
    uint64_t v;
    if (c->r8 && (v = *(uint64_t*)c->r8) && v != ~0ull) t[0] = ft_to_ts(v);
    if (c->r9 && (v = *(uint64_t*)c->r9) && v != ~0ull) t[1] = ft_to_ts(v);
    futimens(fd, t);
    if (c->rdx && (v = *(uint64_t*)c->rdx) && v != ~0ull && o) {
        struct attrlist al = { ATTR_BIT_MAP_COUNT, 0, ATTR_CMN_CRTIME, 0, 0, 0, 0 };
        struct timespec cr = ft_to_ts(v);
        fsetattrlist(fd, &al, &cr, sizeof cr, 0);
    }
    RET(c, 1);
}

static uint32_t file_attrs(const char* path) {
    char hp[1024];
    if (!to_host(path, hp)) return 0xffffffffu;
    struct stat st;
    if (stat(hp, &st)) { SETERR(errno == ENOENT ? missing_err(hp) : k32_errno(errno)); return 0xffffffffu; }
    return attrs_of(hp, &st);
}
uint32_t y0_file_attrs_w(const uint16_t* w) { W2U(w, b); return file_attrs(b); }
static void h_GetFileAttributesA(y0_ctx* c) { RET(c, file_attrs((const char*)c->rcx)); }
static void h_GetFileAttributesW(y0_ctx* c) { W2U(c->rcx, b); RET(c, file_attrs(b)); }
static int attr_ex(const char* path, uint8_t* out) {
    char hp[1024];
    if (!to_host(path, hp)) return 0;
    struct stat st;
    if (stat(hp, &st)) { SETERR(errno == ENOENT ? missing_err(hp) : k32_errno(errno)); return 0; }
    memset(out, 0, 36);
    fill_attr_data(hp, &st, out);
    return 1;
}
static void h_GetFileAttributesExA(y0_ctx* c) { RET(c, attr_ex((const char*)c->rcx, (uint8_t*)c->r8)); }
static void h_GetFileAttributesExW(y0_ctx* c) { W2U(c->rcx, b); RET(c, attr_ex(b, (uint8_t*)c->r8)); }
static int set_attr_path(const char* path, uint32_t a) {
    char hp[1024];
    if (!to_host(path, hp)) return 0;
    return set_attrs(hp, a);
}
static void h_SetFileAttributesA(y0_ctx* c) { RET(c, set_attr_path((const char*)c->rcx, (uint32_t)c->rdx)); }
static void h_SetFileAttributesW(y0_ctx* c) { W2U(c->rcx, b); RET(c, set_attr_path(b, (uint32_t)c->rdx)); }

static int do_mkdir(const char* path) {
    char hp[1024];
    if (!to_host(path, hp)) return 0;
    if (mkdir(hp, 0755)) { SETERR(errno == ENOENT ? 3 : k32_errno(errno)); return 0; }
    return 1;
}
static void h_CreateDirectoryA(y0_ctx* c) { RET(c, do_mkdir((const char*)c->rcx)); }
static void h_CreateDirectoryW(y0_ctx* c) { W2U(c->rcx, b); RET(c, do_mkdir(b)); }
static void h_CreateDirectoryExW(y0_ctx* c) { W2U(c->rdx, b); RET(c, do_mkdir(b)); }
static int do_rmdir(const char* path) {
    char hp[1024];
    if (!to_host(path, hp)) return 0;
    if (rmdir(hp)) { SETERR(errno == ENOENT ? missing_err(hp) : k32_errno(errno)); return 0; }
    return 1;
}
static void h_RemoveDirectoryA(y0_ctx* c) { RET(c, do_rmdir((const char*)c->rcx)); }
static void h_RemoveDirectoryW(y0_ctx* c) { W2U(c->rcx, b); RET(c, do_rmdir(b)); }
static int do_unlink(const char* path) {
    char hp[1024];
    if (!to_host(path, hp)) return 0;
    struct stat st;
    if (stat(hp, &st)) { SETERR(errno == ENOENT ? missing_err(hp) : k32_errno(errno)); return 0; }
    if (S_ISDIR(st.st_mode) || !(st.st_mode & S_IWUSR)) { SETERR(5); return 0; }
    pthread_mutex_lock(&file_m);
    int busy = open_without_share((uint64_t)st.st_dev, st.st_ino, 4);
    pthread_mutex_unlock(&file_m);
    if (busy) { SETERR(32); return 0; }
    if (unlink(hp)) { SETERR(k32_errno(errno)); return 0; }
    return 1;
}
static void h_DeleteFileA(y0_ctx* c) { RET(c, do_unlink((const char*)c->rcx)); }
static void h_DeleteFileW(y0_ctx* c) { W2U(c->rcx, b); RET(c, do_unlink(b)); }

static int copy_file(const char* from, const char* to, int fail_exists) {
    char a[1024], b[1024];
    if (!to_host(from, a) || !to_host(to, b)) return 0;
    struct stat st, dst;
    if (stat(a, &st)) { SETERR(errno == ENOENT ? missing_err(a) : k32_errno(errno)); return 0; }
    if (S_ISDIR(st.st_mode)) { SETERR(5); return 0; }
    int exists = stat(b, &dst) == 0;
    if (exists && fail_exists) { SETERR(80); return 0; }
    if (exists && !(dst.st_mode & S_IWUSR)) { SETERR(5); return 0; }
    int in = open(a, O_RDONLY);
    if (in < 0) { SETERR(k32_errno(errno)); return 0; }
    int out = open(b, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out < 0) { int e = errno; close(in); SETERR(e == ENOENT ? missing_err(b) : k32_errno(e)); return 0; }
    char buf[65536];
    ssize_t r;
    while ((r = read(in, buf, sizeof buf)) > 0) if (write(out, buf, (size_t)r) != r) break;
    struct timespec t[2] = { st.st_atimespec, st.st_mtimespec }, cr = dst.st_birthtimespec;
    if (!exists) clock_gettime(CLOCK_REALTIME, &cr);
    futimens(out, t);
    struct attrlist al = { ATTR_BIT_MAP_COUNT, 0, ATTR_CMN_CRTIME, 0, 0, 0, 0 };
    fsetattrlist(out, &al, &cr, sizeof cr, 0);
    close(in);
    close(out);
    uint32_t xa;
    if (getxattr(a, ATTR_XA, &xa, 4, 0, 0) == 4) setxattr(b, ATTR_XA, &xa, 4, 0, 0);
    if (!(st.st_mode & S_IWUSR)) chmod(b, st.st_mode & 0555);
    return 1;
}
static void h_CopyFileA(y0_ctx* c) { RET(c, copy_file((const char*)c->rcx, (const char*)c->rdx, (int)(uint32_t)c->r8)); }
static void h_CopyFileW(y0_ctx* c) { W2U(c->rcx, a); W2U(c->rdx, b); RET(c, copy_file(a, b, (int)(uint32_t)c->r8)); }
static void h_CopyFileExW(y0_ctx* c) { W2U(c->rcx, a); W2U(c->rdx, b); RET(c, copy_file(a, b, (int)(*(uint32_t*)ARG(c, 4) != 0 ? 0 : (uint32_t)ARG(c, 5) & 1))); }
static void h_CopyFile2(y0_ctx* c) { W2U(c->rcx, a); W2U(c->rdx, b); RET(c, copy_file(a, b, c->r8 ? (*(uint32_t*)(c->r8 + 4) & 1) : 0) ? 0 : 0x80070000u | k32_last_error); }
static int move_file(const char* from, const char* to, uint32_t flags) {
    char a[1024], b[1024];
    if (!to_host(from, a)) return 0;
    if (!to) {
        if (!(flags & 4)) { SETERR(87); return 0; }
        return do_unlink(from) || do_rmdir(from);
    }
    if (!to_host(to, b)) return 0;
    struct stat st, dst;
    if (stat(a, &st)) { SETERR(errno == ENOENT ? missing_err(a) : k32_errno(errno)); return 0; }
    int exists = stat(b, &dst) == 0;
    int same = exists && dst.st_ino == st.st_ino && dst.st_dev == st.st_dev;
    if (exists && !same) {
        if (!(flags & 1) || S_ISDIR(dst.st_mode)) { SETERR(183); return 0; }
        if (!(dst.st_mode & S_IWUSR)) { SETERR(5); return 0; }
    }
    pthread_mutex_lock(&file_m);
    int busy = open_without_share((uint64_t)st.st_dev, st.st_ino, 4);
    pthread_mutex_unlock(&file_m);
    if (busy) { SETERR(32); return 0; }
    if (rename(a, b)) {
        if (errno == EXDEV && (flags & 2) && !S_ISDIR(st.st_mode)) return copy_file(from, to, 0) && !unlink(a);
        SETERR(errno == ENOENT ? missing_err(b) : k32_errno(errno));
        return 0;
    }
    return 1;
}
static void h_MoveFileA(y0_ctx* c) { RET(c, move_file((const char*)c->rcx, (const char*)c->rdx, 2)); }
static void h_MoveFileW(y0_ctx* c) { W2U(c->rcx, a); W2U(c->rdx, b); RET(c, move_file(a, b, 2)); }
static void h_MoveFileExA(y0_ctx* c) { RET(c, move_file((const char*)c->rcx, (const char*)c->rdx, (uint32_t)c->r8)); }
static void h_MoveFileExW(y0_ctx* c) {
    W2U(c->rcx, a);
    if (!c->rdx) { RET(c, move_file(a, NULL, (uint32_t)c->r8)); return; }
    W2U(c->rdx, b);
    RET(c, move_file(a, b, (uint32_t)c->r8));
}
static void h_ReplaceFileW(y0_ctx* c) {
    W2U(c->rcx, a);
    W2U(c->rdx, b);
    if (c->r8) { W2U(c->r8, bk); copy_file(a, bk, 0); }
    RET(c, move_file(b, a, 1));
}

typedef struct { char name[256]; struct stat st; uint32_t attrs; } fentry;
static int upcase_cmp(const void* x, const void* y) {
    const char* a = ((const fentry*)x)->name;
    const char* b = ((const fentry*)y)->name;
    uint16_t wa[256], wb[256];
    size_t na = k32_u2w(a, wa, 256), nb = k32_u2w(b, wb, 256);
    for (size_t i = 0; i < na && i < nb; i++) {
        uint16_t ca = wa[i], cb = wb[i];
        if (ca >= 'a' && ca <= 'z') ca -= 32;
        if (cb >= 'a' && cb <= 'z') cb -= 32;
        if (ca >= 0xe0 && ca <= 0xfe && ca != 0xf7) ca -= 32;
        if (cb >= 0xe0 && cb <= 0xfe && cb != 0xf7) cb -= 32;
        if (ca != cb) return ca < cb ? -1 : 1;
    }
    return na < nb ? -1 : na > nb;
}

static int wild_match(const char* p, const char* s) {
    if (!strcmp(p, "*") || !strcmp(p, "*.*")) return 1;
    while (*p) {
        if (*p == '*') {
            p++;
            if (!*p) return 1;
            for (const char* t = s; ; t++) { if (wild_match(p, t)) return 1; if (!*t) return 0; }
        }
        if (*p == '?') { if (!*s) { p++; continue; } p++; s++; continue; }
        if (*p == '.' && !*s && (!p[1] || !strcmp(p + 1, "*"))) return 1;
        uint8_t a = (uint8_t)*p, b = (uint8_t)*s;
        if (a < 0x80 && b < 0x80 ? (a | (a >= 'A' && a <= 'Z' ? 32 : 0)) != (b | (b >= 'A' && b <= 'Z' ? 32 : 0)) : a != b) return 0;
        p++;
        s++;
    }
    return !*s;
}

static uint64_t find_first(const char* path, uint8_t* out, int wide) {
    char full[2048];
    full_path(path, full, sizeof full, NULL);
    char* bs = strrchr(full, '\\');
    char pat[256];
    snprintf(pat, sizeof pat, "%s", bs ? bs + 1 : full);
    if (bs) bs[1] = 0;
    char hp[1024];
    to_host(full, hp);
    int is_root = strlen(full) <= 3;
    struct stat dst;
    if (stat(hp, &dst) || !S_ISDIR(dst.st_mode)) { SETERR(3); return INVALID_HANDLE; }
    if (!pat[0]) { SETERR(2); return INVALID_HANDLE; }
    DIR* d = opendir(hp);
    if (!d) { SETERR(3); return INVALID_HANDLE; }
    int cap = 64, n = 0;
    fentry* ents = malloc(sizeof *ents * (size_t)cap);
    struct dirent* e;
    while ((e = readdir(d))) {
        if (is_root && (!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))) continue;
        if (!strcmp(e->d_name, ".DS_Store")) continue;
        if (!wild_match(pat, e->d_name)) continue;
        if (n == cap) { cap *= 2; ents = realloc(ents, sizeof *ents * (size_t)cap); }
        char fp[2048];
        snprintf(fp, sizeof fp, "%s/%s", hp, e->d_name);
        if (stat(fp, &ents[n].st)) continue;
        snprintf(ents[n].name, sizeof ents[n].name, "%s", e->d_name);
        ents[n].attrs = attrs_of(fp, &ents[n].st);
        n++;
    }
    closedir(d);
    if (!n) { free(ents); SETERR(2); return INVALID_HANDLE; }
    qsort(ents, (size_t)n, sizeof *ents, upcase_cmp);
    hobj* o = k32_obj_new(H_FIND);
    o->data = ents;
    o->dir_count = n;
    o->dir_pos = 0;
    o->wide = wide;
    uint64_t h = k32_handle_add(o);
    (void)out;
    return h;
}
static int find_emit(hobj* o, uint8_t* out) {
    if (o->dir_pos >= o->dir_count) { SETERR(18); return 0; }
    fentry* f = &((fentry*)o->data)[o->dir_pos++];
    memset(out, 0, o->wide ? 592 : 320);
    memcpy(out, &f->attrs, 4);
    fill_times(&f->st, out + 4);
    uint32_t hi = S_ISDIR(f->st.st_mode) ? 0 : (uint32_t)((uint64_t)f->st.st_size >> 32), lo = S_ISDIR(f->st.st_mode) ? 0 : (uint32_t)f->st.st_size;
    memcpy(out + 28, &hi, 4);
    memcpy(out + 32, &lo, 4);
    if (o->wide) k32_u2w(f->name, (uint16_t*)(out + 44), 260);
    else {
        uint16_t w[260];
        k32_u2w(f->name, w, 260);
        int bad = 0;
        size_t i = 0;
        for (; w[i] && i < 259; i++) { uint8_t ch; extern int k32_w_to_acp(uint16_t, uint8_t*); if (!k32_w_to_acp(w[i], &ch)) { ch = '?'; bad = 1; } out[44 + i] = ch; }
        out[44 + i] = 0;
        (void)bad;
    }
    return 1;
}
static void find_start(y0_ctx* c, const char* path, int wide, uint8_t* out) {
    uint64_t h = find_first(path, out, wide);
    if (h == INVALID_HANDLE) { RET(c, h); return; }
    find_emit(k32_hget(h), out);
    RET(c, h);
}
static void h_FindFirstFileA(y0_ctx* c) { find_start(c, (const char*)c->rcx, 0, (uint8_t*)c->rdx); }
static void h_FindFirstFileW(y0_ctx* c) { W2U(c->rcx, b); find_start(c, b, 1, (uint8_t*)c->rdx); }
static void h_FindFirstFileExA(y0_ctx* c) { find_start(c, (const char*)c->rcx, 0, (uint8_t*)c->r8); }
static void h_FindFirstFileExW(y0_ctx* c) { W2U(c->rcx, b); find_start(c, b, 1, (uint8_t*)c->r8); }
static void h_FindNextFileA(y0_ctx* c) { hobj* o = k32_hget_type(c->rcx, H_FIND); if (!o) { SETERR(6); RET(c, 0); return; } RET(c, find_emit(o, (uint8_t*)c->rdx)); }
static void h_FindNextFileW(y0_ctx* c) { h_FindNextFileA(c); }
static void h_FindClose(y0_ctx* c) {
    if (!k32_hget_type(c->rcx, H_FIND)) { SETERR(6); RET(c, 0); return; }
    RET(c, k32_close(c->rcx));
}

static size_t win_full(const char* in, char* out, size_t cap) {
    char tmp[2048];
    size_t n = full_path(in, tmp, sizeof tmp, NULL);
    snprintf(out, cap, "%s", tmp);
    return n;
}
static void h_GetFullPathNameA(y0_ctx* c) {
    char full[2048];
    size_t n = win_full((const char*)c->rcx, full, sizeof full);
    uint32_t cap = (uint32_t)c->rdx;
    char* out = (char*)c->r8;
    if (n + 1 > cap) { RET(c, n + 1); return; }
    memcpy(out, full, n + 1);
    if (c->r9) {
        char* bs = strrchr(out, '\\');
        *(uint64_t*)c->r9 = bs && bs[1] ? (uint64_t)(bs + 1) : 0;
    }
    RET(c, n);
}
static void h_GetFullPathNameW(y0_ctx* c) {
    W2U(c->rcx, in);
    char full[2048];
    win_full(in, full, sizeof full);
    uint16_t w[1024];
    size_t n = k32_u2w(full, w, 1024);
    uint32_t cap = (uint32_t)c->rdx;
    uint16_t* out = (uint16_t*)c->r8;
    if (n + 1 > cap) { RET(c, n + 1); return; }
    memcpy(out, w, (n + 1) * 2);
    if (c->r9) {
        uint16_t* last = NULL;
        for (size_t i = 0; i < n; i++) if (out[i] == '\\') last = &out[i];
        *(uint64_t*)c->r9 = last && last[1] ? (uint64_t)(last + 1) : 0;
    }
    RET(c, n);
}
static void h_GetLongPathNameA(y0_ctx* c) { size_t n = strlen((const char*)c->rcx); if (n + 1 > (uint32_t)c->r8) { RET(c, n + 1); return; } memmove((char*)c->rdx, (const char*)c->rcx, n + 1); RET(c, n); }
static void h_GetLongPathNameW(y0_ctx* c) { size_t n = k32_wlen((const uint16_t*)c->rcx); if (n + 1 > (uint32_t)c->r8) { RET(c, n + 1); return; } memmove((void*)c->rdx, (const void*)c->rcx, (n + 1) * 2); RET(c, n); }
static void h_GetShortPathNameA(y0_ctx* c) { h_GetLongPathNameA(c); }
static void h_GetShortPathNameW(y0_ctx* c) { h_GetLongPathNameW(c); }

static void h_GetCurrentDirectoryA(y0_ctx* c) {
    size_t n = strlen(cwd_win);
    if (n + 1 > (uint32_t)c->rcx) { RET(c, n + 1); return; }
    memcpy((char*)c->rdx, cwd_win, n + 1);
    RET(c, n);
}
static void h_GetCurrentDirectoryW(y0_ctx* c) {
    uint16_t w[1024];
    size_t n = k32_u2w(cwd_win, w, 1024);
    if (n + 1 > (uint32_t)c->rcx) { RET(c, n + 1); return; }
    memcpy((void*)c->rdx, w, (n + 1) * 2);
    RET(c, n);
}
static int set_cwd(const char* p) {
    char full[2048], hp[1024];
    win_full(p, full, sizeof full);
    if (!to_host(full, hp)) return 0;
    struct stat st;
    if (stat(hp, &st)) { SETERR(errno == ENOENT ? missing_err(hp) : k32_errno(errno)); return 0; }
    if (!S_ISDIR(st.st_mode)) { SETERR(267); return 0; }
    size_t l = strlen(full);
    if (l > 3 && full[l - 1] == '\\') full[l - 1] = 0;
    snprintf(cwd_win, sizeof cwd_win, "%s", full);
    return 1;
}
static void h_SetCurrentDirectoryA(y0_ctx* c) { RET(c, set_cwd((const char*)c->rcx)); }
static void h_SetCurrentDirectoryW(y0_ctx* c) { W2U(c->rcx, b); RET(c, set_cwd(b)); }

static void temp_path(char* out, size_t cap) { snprintf(out, cap, "C:\\Users\\Player\\AppData\\Local\\Temp\\"); }
static void h_GetTempPathA(y0_ctx* c) {
    char t[256];
    temp_path(t, sizeof t);
    size_t n = strlen(t);
    if (n + 1 > (uint32_t)c->rcx) { RET(c, n + 1); return; }
    memcpy((char*)c->rdx, t, n + 1);
    RET(c, n);
}
static void h_GetTempPathW(y0_ctx* c) {
    char t[256];
    temp_path(t, sizeof t);
    uint16_t w[256];
    size_t n = k32_u2w(t, w, 256);
    if (n + 1 > (uint32_t)c->rcx) { RET(c, n + 1); return; }
    memcpy((void*)c->rdx, w, (n + 1) * 2);
    RET(c, n);
}
static void h_GetTempPath2W(y0_ctx* c) { h_GetTempPathW(c); }
static uint32_t temp_name(const char* dir, const char* prefix, uint32_t unique, char* out) {
    char d[1024];
    snprintf(d, sizeof d, "%s", dir);
    size_t l = strlen(d);
    if (l && d[l - 1] != '\\' && d[l - 1] != '/') strcat(d, "\\");
    char pre[4] = { 0 };
    snprintf(pre, sizeof pre, "%s", prefix ? prefix : "");
    if (unique) { sprintf(out, "%s%s%X.tmp", d, pre, unique & 0xffff); return unique; }
    for (uint32_t u = (uint32_t)(clock_gettime_nsec_np(CLOCK_MONOTONIC) & 0xffff) | 1, k = 0; k < 65535; k++, u = (u + 1) & 0xffff) {
        if (!u) continue;
        sprintf(out, "%s%s%X.tmp", d, pre, u);
        uint64_t h = open_file(out, 0x40000000u, 0, 1, 0);
        if (h != INVALID_HANDLE) { k32_close(h); return u; }
        if (k32_last_error != 80) return 0;
    }
    return 0;
}
static void h_GetTempFileNameA(y0_ctx* c) { RET(c, temp_name((const char*)c->rcx, (const char*)c->rdx, (uint32_t)c->r8, (char*)c->r9)); }
static void h_GetTempFileNameW(y0_ctx* c) {
    W2U(c->rcx, d);
    W2U(c->rdx, p);
    char out[1100];
    uint32_t r = temp_name(d, p, (uint32_t)c->r8, out);
    k32_u2w(out, (uint16_t*)c->r9, 260);
    RET(c, r);
}

static void h_GetDriveTypeA(y0_ctx* c) {
    const char* p = (const char*)c->rcx;
    RET(c, !p || (p[0] | 32) == 'c' ? 3 : 1);
}
static void h_GetDriveTypeW(y0_ctx* c) {
    const uint16_t* p = (const uint16_t*)c->rcx;
    RET(c, !p || (p[0] | 32) == 'c' ? 3 : 1);
}
static void h_GetLogicalDrives(y0_ctx* c) { RET(c, 4); }
static void h_GetLogicalDriveStringsA(y0_ctx* c) { if ((uint32_t)c->rcx >= 5) memcpy((void*)c->rdx, "C:\\\0", 5); RET(c, 4); }
static void h_GetLogicalDriveStringsW(y0_ctx* c) { static const uint16_t s[] = { 'C', ':', '\\', 0, 0 }; if ((uint32_t)c->rcx >= 5) memcpy((void*)c->rdx, s, 10); RET(c, 4); }
static void disk_space(uint64_t* avail, uint64_t* total, uint64_t* freeb) {
    struct statfs s;
    if (statfs(user_root, &s)) { *avail = *total = *freeb = 0; return; }
    *avail = (uint64_t)s.f_bavail * s.f_bsize;
    *total = (uint64_t)s.f_blocks * s.f_bsize;
    *freeb = (uint64_t)s.f_bfree * s.f_bsize;
}
static void h_GetDiskFreeSpaceExA(y0_ctx* c) {
    uint64_t a, t, f;
    disk_space(&a, &t, &f);
    if (c->rdx) *(uint64_t*)c->rdx = a;
    if (c->r8) *(uint64_t*)c->r8 = t;
    if (c->r9) *(uint64_t*)c->r9 = f;
    RET(c, 1);
}
static void h_GetDiskFreeSpaceExW(y0_ctx* c) { h_GetDiskFreeSpaceExA(c); }
static void h_GetDiskFreeSpaceA(y0_ctx* c) {
    uint64_t a, t, f;
    disk_space(&a, &t, &f);
    if (c->rdx) *(uint32_t*)c->rdx = 8;
    if (c->r8) *(uint32_t*)c->r8 = 512;
    uint64_t cl = 4096;
    if (c->r9) *(uint32_t*)c->r9 = (uint32_t)(f / cl > 0xffffffffu ? 0xffffffffu : f / cl);
    if (ARG(c, 4)) *(uint32_t*)ARG(c, 4) = (uint32_t)(t / cl > 0xffffffffu ? 0xffffffffu : t / cl);
    RET(c, 1);
}
static void h_GetDiskFreeSpaceW(y0_ctx* c) { h_GetDiskFreeSpaceA(c); }
static void vol_info(y0_ctx* c, int wide) {
    if (c->rdx && (uint32_t)c->r8) { if (wide) *(uint16_t*)c->rdx = 0; else *(char*)c->rdx = 0; }
    if (c->r9) *(uint32_t*)c->r9 = 0x5930a1c3;
    if (ARG(c, 4)) *(uint32_t*)ARG(c, 4) = 255;
    if (ARG(c, 5)) *(uint32_t*)ARG(c, 5) = 0x3e706ff;
    uint64_t fs = ARG(c, 6);
    if (fs && (uint32_t)ARG(c, 7) >= 5) {
        if (wide) { static const uint16_t n[] = { 'N', 'T', 'F', 'S', 0 }; memcpy((void*)fs, n, 10); }
        else memcpy((void*)fs, "NTFS", 5);
    }
    RET(c, 1);
}
static void h_GetVolumeInformationA(y0_ctx* c) { vol_info(c, 0); }
static void h_GetVolumeInformationW(y0_ctx* c) { vol_info(c, 1); }
static void h_GetVolumeInformationByHandleW(y0_ctx* c) { vol_info(c, 1); }
static void h_GetVolumePathNameW(y0_ctx* c) { static const uint16_t r[] = { 'C', ':', '\\', 0 }; if ((uint32_t)c->r8 >= 4) memcpy((void*)c->rdx, r, 8); RET(c, 1); }

static void h_CreatePipe(y0_ctx* c) {
    int fds[2];
    if (pipe(fds)) { SETERR(k32_errno(errno)); RET(c, 0); return; }
    hobj* r = k32_obj_new(H_PIPE);
    hobj* w = k32_obj_new(H_PIPE);
    r->fd = fds[0];
    w->fd = fds[1];
    r->access = 0x80000000u;
    w->access = 0x40000000u;
    *(uint64_t*)c->rcx = k32_handle_add(r);
    *(uint64_t*)c->rdx = k32_handle_add(w);
    RET(c, 1);
}
static void h_PeekNamedPipe(y0_ctx* c) {
    uint32_t prd = 0, pav = 0, plf = 0;
    int pr = np_peek(c->rcx, (void*)c->rdx, (uint32_t)c->r8, &prd, &pav, &plf);
    if (pr >= 0) {
        if (pr) { if (c->r9) *(uint32_t*)c->r9 = prd; if (ARG(c, 4)) *(uint32_t*)ARG(c, 4) = pav; if (ARG(c, 5)) *(uint32_t*)ARG(c, 5) = plf; }
        RET(c, pr);
        return;
    }
    hobj* o;
    int fd = fd_of(c->rcx, &o);
    if (fd < 0) { SETERR(6); RET(c, 0); return; }
    int n = 0;
    ioctl(fd, FIONREAD, &n);
    if (c->rdx && (uint32_t)c->r8 && n) {
        uint32_t want = (uint32_t)c->r8 < (uint32_t)n ? (uint32_t)c->r8 : (uint32_t)n;
        ssize_t r = recv(fd, (void*)c->rdx, want, MSG_PEEK);
        if (c->r9) *(uint32_t*)c->r9 = r > 0 ? (uint32_t)r : 0;
    } else if (c->r9) *(uint32_t*)c->r9 = 0;
    if (ARG(c, 4)) *(uint32_t*)ARG(c, 4) = (uint32_t)n;
    if (ARG(c, 5)) *(uint32_t*)ARG(c, 5) = 0;
    RET(c, 1);
}

typedef struct mview { struct mview* next; uint64_t addr, size; } mview;
static mview* views;
static pthread_mutex_t view_m = PTHREAD_MUTEX_INITIALIZER;
static int shm_counter;

static uint64_t create_mapping(uint64_t fh, uint32_t prot, uint64_t size, const char* name, int wide) {
    hobj* o = k32_obj_new(H_MAPPING);
    o->flags = prot;
    if (fh == INVALID_HANDLE) {
        if (!size) { free(o); SETERR(87); return 0; }
        char nm[64];
        snprintf(nm, sizeof nm, "/y0m.%d.%d", getpid(), __atomic_fetch_add(&shm_counter, 1, __ATOMIC_RELAXED));
        int fd = shm_open(nm, O_RDWR | O_CREAT | O_EXCL, 0600);
        shm_unlink(nm);
        if (fd < 0 || ftruncate(fd, (off_t)size)) { if (fd >= 0) close(fd); free(o); SETERR(8); return 0; }
        o->fd = fd;
        o->map_size = size;
    } else {
        hobj* f;
        int fd = fd_of(fh, &f);
        if (fd < 0) { free(o); SETERR(6); return 0; }
        struct stat st;
        fstat(fd, &st);
        if (!size && !st.st_size) { free(o); SETERR(1006); return 0; }
        if (size > (uint64_t)st.st_size) {
            if ((prot & 0xff) != 0x04 && (prot & 0xff) != 0x40) { free(o); SETERR(8); return 0; }
            if (ftruncate(fd, (off_t)size)) { free(o); SETERR(k32_errno(errno)); return 0; }
        }
        o->fd = dup(fd);
        o->map_size = size ? size : (uint64_t)st.st_size;
        o->access = f ? f->access : 0xc0000000u;
    }
    uint64_t h = name ? k32_create_named(H_MAPPING, name, wide, o) : k32_handle_add(o);
    if (!name) SETERR(0);
    return h;
}
static void h_CreateFileMappingA(y0_ctx* c) { RET(c, create_mapping(c->rcx, (uint32_t)c->r8, (uint64_t)(uint32_t)c->r9 << 32 | (uint32_t)ARG(c, 4), (const char*)ARG(c, 5), 0)); }
static void h_CreateFileMappingW(y0_ctx* c) { RET(c, create_mapping(c->rcx, (uint32_t)c->r8, (uint64_t)(uint32_t)c->r9 << 32 | (uint32_t)ARG(c, 4), (const char*)ARG(c, 5), 1)); }
static void h_CreateFileMappingFromApp(y0_ctx* c) { RET(c, create_mapping(c->rcx, (uint32_t)c->r8, c->r9, (const char*)ARG(c, 4), 1)); }
static void h_OpenFileMappingA(y0_ctx* c) { RET(c, k32_open_named(H_MAPPING, (const char*)c->r8, 0)); }
static void h_OpenFileMappingW(y0_ctx* c) { RET(c, k32_open_named(H_MAPPING, (const char*)c->r8, 1)); }

static uint64_t map_view(uint64_t h, uint32_t access, uint64_t off, uint64_t n, uint64_t base) {
    hobj* o = k32_hget_type(h, H_MAPPING);
    if (!o) { SETERR(6); return 0; }
    if (off & 0xffff) { SETERR(1132); return 0; }
    if (off > o->map_size) { SETERR(8); return 0; }
    if (!n) n = o->map_size - off;
    if (off + n > o->map_size) { SETERR(8); return 0; }
    int write = (access & 2) || access == 0xf001f;
    int copy = (access & 1) && access != 0xf001f;
    int ro_map = (o->flags & 0xff) == 0x02 || (o->flags & 0xff) == 0x20;
    if (write && ro_map && !copy) { SETERR(5); return 0; }
    int prot = PROT_READ | (write || copy ? PROT_WRITE : 0) | (access & 0x20 ? PROT_EXEC : 0);
    void* p = mmap((void*)base, n, prot, (copy ? MAP_PRIVATE : MAP_SHARED), o->fd, (off_t)off);
    if (p == MAP_FAILED && copy && errno == EINVAL) {
        void* src = mmap(NULL, n, PROT_READ, MAP_SHARED, o->fd, (off_t)off);
        if (src != MAP_FAILED) {
            p = mmap((void*)base, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
            if (p != MAP_FAILED) memcpy(p, src, n);
            munmap(src, n);
        }
    }
    if (p == MAP_FAILED) { SETERR(8); return 0; }
    if (base && (uint64_t)p != base) { munmap(p, n); SETERR(487); return 0; }
    mview* v = malloc(sizeof *v);
    v->addr = (uint64_t)p;
    v->size = n;
    pthread_mutex_lock(&view_m);
    v->next = views;
    views = v;
    pthread_mutex_unlock(&view_m);
    return (uint64_t)p;
}
static void h_MapViewOfFile(y0_ctx* c) { RET(c, map_view(c->rcx, (uint32_t)c->rdx, (uint64_t)(uint32_t)c->r8 << 32 | (uint32_t)c->r9, ARG(c, 4), 0)); }
static void h_MapViewOfFileEx(y0_ctx* c) { RET(c, map_view(c->rcx, (uint32_t)c->rdx, (uint64_t)(uint32_t)c->r8 << 32 | (uint32_t)c->r9, ARG(c, 4), ARG(c, 5))); }
static void h_MapViewOfFileFromApp(y0_ctx* c) { RET(c, map_view(c->rcx, (uint32_t)c->rdx, c->r8, c->r9, 0)); }
static void h_UnmapViewOfFile(y0_ctx* c) {
    pthread_mutex_lock(&view_m);
    for (mview** p = &views; *p; p = &(*p)->next)
        if ((*p)->addr == c->rcx) {
            mview* v = *p;
            *p = v->next;
            pthread_mutex_unlock(&view_m);
            munmap((void*)v->addr, v->size);
            free(v);
            RET(c, 1);
            return;
        }
    pthread_mutex_unlock(&view_m);
    SETERR(487);
    RET(c, 0);
}
static void h_UnmapViewOfFileEx(y0_ctx* c) { h_UnmapViewOfFile(c); }
static void h_FlushViewOfFile(y0_ctx* c) {
    uint64_t a = c->rcx & ~0x3fffull;
    uint64_t n = c->rdx ? c->rdx + (c->rcx - a) : 0;
    pthread_mutex_lock(&view_m);
    for (mview* v = views; v; v = v->next)
        if (c->rcx >= v->addr && c->rcx < v->addr + v->size) { if (!n) n = v->addr + v->size - a; break; }
    pthread_mutex_unlock(&view_m);
    if (n) msync((void*)a, n, MS_SYNC);
    RET(c, 1);
}

static void h_GetStdHandle(y0_ctx* c) {
    uint32_t w = (uint32_t)c->rcx;
    RET(c, w == 0xfffffff6u ? std_h[0] : w == 0xfffffff5u ? std_h[1] : w == 0xfffffff4u ? std_h[2] : INVALID_HANDLE);
}
static void h_SetStdHandle(y0_ctx* c) {
    uint32_t w = (uint32_t)c->rcx;
    int i = w == 0xfffffff6u ? 0 : w == 0xfffffff5u ? 1 : w == 0xfffffff4u ? 2 : -1;
    if (i < 0) { SETERR(6); RET(c, 0); return; }
    std_h[i] = c->rdx;
    RET(c, 1);
}
static void h_GetConsoleMode(y0_ctx* c) {
    int fd = fd_of(c->rcx, NULL);
    if (fd < 0 || !isatty(fd)) { SETERR(6); RET(c, 0); return; }
    *(uint32_t*)c->rdx = 3;
    RET(c, 1);
}
static void h_SetConsoleMode(y0_ctx* c) { h_GetConsoleMode(&(y0_ctx){ .rcx = c->rcx, .rdx = (uint64_t)&(uint32_t){ 0 } }); RET(c, 1); }
static void h_GetConsoleCP(y0_ctx* c) { RET(c, 437); }
static void h_GetConsoleOutputCP(y0_ctx* c) { RET(c, 437); }
static void h_SetConsoleCP(y0_ctx* c) { RET(c, 1); }
static void h_SetConsoleOutputCP(y0_ctx* c) { RET(c, 1); }
static void h_SetConsoleCtrlHandler(y0_ctx* c) { RET(c, 1); }
static void h_AllocConsole(y0_ctx* c) { RET(c, 1); }
static void h_FreeConsole(y0_ctx* c) { RET(c, 1); }
static void h_AttachConsole(y0_ctx* c) { SETERR(6); RET(c, 0); }
static void h_GetConsoleWindow(y0_ctx* c) { RET(c, 0); }
static void h_GetConsoleProcessList(y0_ctx* c) { SETERR(6); RET(c, 0); }
static void h_SetConsoleTitleA(y0_ctx* c) { RET(c, 1); }
static void h_SetConsoleTitleW(y0_ctx* c) { RET(c, 1); }
static void h_SetConsoleTextAttribute(y0_ctx* c) { RET(c, 1); }
static void h_GetConsoleScreenBufferInfo(y0_ctx* c) { SETERR(6); RET(c, 0); }
static void h_FlushConsoleInputBuffer(y0_ctx* c) { RET(c, 1); }
static void h_GetNumberOfConsoleInputEvents(y0_ctx* c) { *(uint32_t*)c->rdx = 0; RET(c, 1); }
static void console_input(y0_ctx* c, int peek) {
    int fd = fd_of(c->rcx, NULL);
    if (fd < 0 || !isatty(fd)) { SETERR(peek ? 6 : 87); RET(c, 0); return; }
    uint32_t* got = (uint32_t*)c->r9;
    *got = 0;
    if (peek || !(uint32_t)c->r8) { RET(c, 1); return; }
    uint8_t ch;
    if (read(fd, &ch, 1) != 1) { SETERR(6); RET(c, 0); return; }
    uint8_t* r = (uint8_t*)c->rdx;
    memset(r, 0, 20);
    *(uint16_t*)r = 1;
    *(uint32_t*)(r + 4) = 1;
    *(uint16_t*)(r + 8) = 1;
    if (ch == '\n') ch = '\r';
    *(uint16_t*)(r + 10) = ch >= 'a' && ch <= 'z' ? ch - 32 : ch == '\r' ? 13 : ch;
    *(uint16_t*)(r + 14) = ch;
    *got = 1;
    RET(c, 1);
}
static void h_PeekConsoleInputA(y0_ctx* c) { console_input(c, 1); }
static void h_PeekConsoleInputW(y0_ctx* c) { console_input(c, 1); }
static void h_ReadConsoleInputA(y0_ctx* c) { console_input(c, 0); }
static void h_ReadConsoleInputW(y0_ctx* c) { console_input(c, 0); }
static void link_file(y0_ctx* c, const char* to, const char* from) {
    char a[1024], b[1024];
    if (!to_host(from, a) || !to_host(to, b)) { RET(c, 0); return; }
    if (link(a, b)) { SETERR(errno == EEXIST ? 183 : errno == ENOENT ? missing_err(a) : k32_errno(errno)); RET(c, 0); return; }
    RET(c, 1);
}
static void h_CreateHardLinkW(y0_ctx* c) { W2U(c->rcx, to); W2U(c->rdx, from); link_file(c, to, from); }
static void h_CreateHardLinkA(y0_ctx* c) { link_file(c, (const char*)c->rcx, (const char*)c->rdx); }
static void h_ReadConsoleW(y0_ctx* c) { if (c->r9) *(uint32_t*)c->r9 = 0; RET(c, 1); }
static void h_ReadConsoleA(y0_ctx* c) { if (c->r9) *(uint32_t*)c->r9 = 0; RET(c, 1); }
static void h_WriteConsoleW(y0_ctx* c) {
    uint32_t n = (uint32_t)c->r8;
    uint16_t* tmp = malloc((n + 1) * 2);
    memcpy(tmp, (void*)c->rdx, n * 2);
    tmp[n] = 0;
    char* b = malloc(n * 4 + 4);
    k32_w2u(tmp, b, n * 4 + 4);
    int fd = fd_of(c->rcx, NULL);
    if (write(fd < 0 ? 2 : fd, b, strlen(b)) < 0) {}
    free(tmp);
    free(b);
    if (c->r9) *(uint32_t*)c->r9 = n;
    RET(c, 1);
}
static void h_WriteConsoleA(y0_ctx* c) {
    int fd = fd_of(c->rcx, NULL);
    if (write(fd < 0 ? 2 : fd, (void*)c->rdx, (uint32_t)c->r8) < 0) {}
    if (c->r9) *(uint32_t*)c->r9 = (uint32_t)c->r8;
    RET(c, 1);
}
static void h_GetFinalPathNameByHandleW(y0_ctx* c) {
    hobj* o = k32_hget(c->rcx);
    if (!o) { SETERR(6); RET(c, 0); return; }
    char win[1100];
    size_t gl = strlen(game_root);
    if (!strncmp(o->path, game_root, gl)) snprintf(win, sizeof win, "\\\\?\\C:\\%s%s", y0_game_name, o->path + gl);
    else snprintf(win, sizeof win, "\\\\?\\C:%s", o->path);
    for (char* p = win; *p; p++) if (*p == '/') *p = '\\';
    uint16_t w[1100];
    size_t n = k32_u2w(win, w, 1100);
    if (n + 1 > (uint32_t)c->r8) { RET(c, n + 1); return; }
    memcpy((void*)c->rdx, w, (n + 1) * 2);
    RET(c, n);
}
static void h_SearchPathA(y0_ctx* c) {
    const char* name = (const char*)c->rdx;
    char cand[1100];
    snprintf(cand, sizeof cand, "%s%s", name, c->r8 && !strchr(name, '.') ? (const char*)c->r8 : "");
    if (file_attrs(cand) == 0xffffffffu) { SETERR(2); RET(c, 0); return; }
    char full[2048];
    size_t n = win_full(cand, full, sizeof full);
    if (n + 1 > (uint32_t)c->r9) { RET(c, n + 1); return; }
    memcpy((char*)ARG(c, 4), full, n + 1);
    if (ARG(c, 5)) *(uint64_t*)ARG(c, 5) = ARG(c, 4) + (uint64_t)(strrchr(full, '\\') - full) + 1;
    RET(c, n);
}
static void h_AreFileApisANSI(y0_ctx* c) { RET(c, 1); }
static void h_SetFileApisToANSI(y0_ctx* c) { (void)c; }
static void h_SetFileApisToOEM(y0_ctx* c) { (void)c; }
static void h_FindFirstChangeNotificationW(y0_ctx* c) { RET(c, k32_handle_add(k32_obj_new(H_EVENT))); }
static void h_FindNextChangeNotification(y0_ctx* c) { RET(c, 1); }
static void h_FindCloseChangeNotification(y0_ctx* c) { RET(c, k32_close(c->rcx)); }
static void h_ReadDirectoryChangesW(y0_ctx* c) { SETERR(50); RET(c, 0); }
static void h_DeviceIoControl(y0_ctx* c) { SETERR(50); RET(c, 0); }
static void h_Wow64DisableWow64FsRedirection(y0_ctx* c) { if (c->rcx) *(uint64_t*)c->rcx = 0; RET(c, 1); }
static void h_Wow64RevertWow64FsRedirection(y0_ctx* c) { RET(c, 1); }

#define X(n) { "kernel32", #n, h_##n },
const y0_export y0_k32file_exports[] = {
    X(CreateFileA) X(CreateFileW) X(CreateFile2) X(_lopen) X(_lclose) X(ReadFile) X(WriteFile) X(ReadFileEx) X(WriteFileEx)
    X(GetOverlappedResult) X(GetOverlappedResultEx) X(CancelIo) X(CancelIoEx) X(CancelSynchronousIo) X(HasOverlappedIoCompleted)
    X(CreateIoCompletionPort) X(GetQueuedCompletionStatus) X(GetQueuedCompletionStatusEx) X(PostQueuedCompletionStatus)
    X(SetFileCompletionNotificationModes) X(GetFileSize) X(GetFileSizeEx) X(SetFilePointer) X(SetFilePointerEx) X(SetEndOfFile)
    X(SetFileValidData) X(FlushFileBuffers) X(LockFile) X(UnlockFile) X(LockFileEx) X(UnlockFileEx) X(GetFileType)
    X(GetFileInformationByHandle) X(GetFileInformationByHandleEx) X(SetFileInformationByHandle) X(GetFileTime) X(SetFileTime)
    X(GetFileAttributesA) X(GetFileAttributesW) X(GetFileAttributesExA) X(GetFileAttributesExW) X(SetFileAttributesA)
    X(SetFileAttributesW) X(CreateDirectoryA) X(CreateDirectoryW) X(CreateDirectoryExW) X(RemoveDirectoryA) X(RemoveDirectoryW)
    X(DeleteFileA) X(DeleteFileW) X(CopyFileA) X(CopyFileW) X(CopyFileExW) X(CopyFile2) X(MoveFileA) X(MoveFileW) X(MoveFileExA)
    X(MoveFileExW) X(ReplaceFileW) X(FindFirstFileA) X(FindFirstFileW) X(FindFirstFileExA) X(FindFirstFileExW) X(FindNextFileA)
    X(FindNextFileW) X(FindClose) X(GetFullPathNameA) X(GetFullPathNameW) X(GetLongPathNameA) X(GetLongPathNameW)
    X(GetShortPathNameA) X(GetShortPathNameW) X(GetCurrentDirectoryA) X(GetCurrentDirectoryW) X(SetCurrentDirectoryA)
    X(SetCurrentDirectoryW) X(GetTempPathA) X(GetTempPathW) X(GetTempPath2W) X(GetTempFileNameA) X(GetTempFileNameW)
    X(GetDriveTypeA) X(GetDriveTypeW) X(GetLogicalDrives) X(GetLogicalDriveStringsA) X(GetLogicalDriveStringsW)
    X(GetDiskFreeSpaceExA) X(GetDiskFreeSpaceExW) X(GetDiskFreeSpaceA) X(GetDiskFreeSpaceW) X(GetVolumeInformationA)
    X(GetVolumeInformationW) X(GetVolumeInformationByHandleW) X(GetVolumePathNameW) X(CreatePipe) X(PeekNamedPipe) X(CreateNamedPipeW) X(CreateNamedPipeA) X(ConnectNamedPipe) X(DisconnectNamedPipe) X(WaitNamedPipeW) X(WaitNamedPipeA) X(SetNamedPipeHandleState) X(GetNamedPipeInfo) X(GetNamedPipeHandleStateW) X(GetNamedPipeHandleStateA) X(TransactNamedPipe) X(CallNamedPipeW) X(CallNamedPipeA) X(GetNamedPipeClientProcessId) X(GetNamedPipeServerProcessId) { "advapi32", "ImpersonateNamedPipeClient", h_ImpersonateNamedPipeClient },
    X(CreateFileMappingA) X(CreateFileMappingW) X(CreateFileMappingFromApp) X(OpenFileMappingA) X(OpenFileMappingW)
    X(MapViewOfFile) X(MapViewOfFileEx) X(MapViewOfFileFromApp) X(UnmapViewOfFile) X(UnmapViewOfFileEx) X(FlushViewOfFile)
    X(PeekConsoleInputA) X(PeekConsoleInputW) X(ReadConsoleInputA) X(ReadConsoleInputW) X(CreateHardLinkW) X(CreateHardLinkA)
    X(GetStdHandle) X(SetStdHandle) X(GetConsoleMode) X(SetConsoleMode) X(GetConsoleCP) X(GetConsoleOutputCP) X(SetConsoleCP)
    X(SetConsoleOutputCP) X(SetConsoleCtrlHandler) X(AllocConsole) X(FreeConsole) X(AttachConsole) X(GetConsoleWindow) X(GetConsoleProcessList)
    X(SetConsoleTitleA) X(SetConsoleTitleW) X(SetConsoleTextAttribute) X(GetConsoleScreenBufferInfo) X(FlushConsoleInputBuffer)
    X(GetNumberOfConsoleInputEvents) X(ReadConsoleW) X(ReadConsoleA) X(WriteConsoleW) X(WriteConsoleA)
    X(GetFinalPathNameByHandleW) X(SearchPathA) X(AreFileApisANSI) X(SetFileApisToANSI) X(SetFileApisToOEM)
    X(FindFirstChangeNotificationW) X(FindNextChangeNotification) X(FindCloseChangeNotification) X(ReadDirectoryChangesW)
    X(DeviceIoControl) X(Wow64DisableWow64FsRedirection) X(Wow64RevertWow64FsRedirection)
};
const size_t y0_k32file_nexports = sizeof y0_k32file_exports / sizeof y0_k32file_exports[0];
