#include "k32.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/uio.h>
#include <unistd.h>

int k32_getenv(const char* name, char* out, size_t cap);

#define SOCK_BASE 0x2000ull
#define SMAX 4096
static uint8_t sock_nb[SMAX];
#define INVALID_SOCKET ~0ull
#define SOCKET_ERROR 0xffffffffu

static int wsa_err(int e) {
    switch (e) {
    case EWOULDBLOCK: return 10035;
    case EINPROGRESS: return 10035;
    case EALREADY: return 10037;
    case ENOTSOCK: case EBADF: return 10038;
    case EDESTADDRREQ: return 10039;
    case EMSGSIZE: return 10040;
    case EPROTOTYPE: return 10041;
    case ENOPROTOOPT: return 10042;
    case EPROTONOSUPPORT: return 10043;
    case EOPNOTSUPP: return 10045;
    case EAFNOSUPPORT: return 10047;
    case EADDRINUSE: return 10048;
    case EADDRNOTAVAIL: return 10049;
    case ENETDOWN: return 10050;
    case ENETUNREACH: return 10051;
    case ENETRESET: return 10052;
    case ECONNABORTED: return 10053;
    case ECONNRESET: case EPIPE: return 10054;
    case ENOBUFS: return 10055;
    case EISCONN: return 10056;
    case ENOTCONN: return 10057;
    case ESHUTDOWN: return 10058;
    case ETIMEDOUT: return 10060;
    case ECONNREFUSED: return 10061;
    case EHOSTDOWN: return 10064;
    case EHOSTUNREACH: return 10065;
    case EACCES: return 10013;
    case EFAULT: return 10014;
    case EINVAL: return 10022;
    case EMFILE: return 10024;
    case EINTR: return 10004;
    default: return 10022;
    }
}
static uint32_t fail(int e) { SETERR(wsa_err(e)); return SOCKET_ERROR; }
static int sfd(uint64_t s) {
    if (s < SOCK_BASE || s >= SOCK_BASE + SMAX) return -1;
    int fd = (int)(s - SOCK_BASE);
    return fcntl(fd, F_GETFD) < 0 ? -1 : fd;
}
#define FD_OR_FAIL(s, fd) int fd = sfd(s); if (fd < 0) { SETERR(10038); RET(c, SOCKET_ERROR); return; }

static int af_in(int a) { return a == 23 ? AF_INET6 : a; }
static int af_out(int a) { return a == AF_INET6 ? 23 : a; }
static socklen_t addr_in(const uint8_t* w, int wl, struct sockaddr_storage* out) {
    memset(out, 0, sizeof *out);
    if (!w || wl < 2) return 0;
    uint16_t fam = *(const uint16_t*)w;
    socklen_t n = (socklen_t)(wl > (int)sizeof *out ? (int)sizeof *out : wl);
    memcpy(out, w, n);
    out->ss_family = (sa_family_t)af_in(fam);
    out->ss_len = (uint8_t)(fam == 2 ? sizeof(struct sockaddr_in) : fam == 23 ? sizeof(struct sockaddr_in6) : n);
    if (fam == 2 && n < sizeof(struct sockaddr_in)) n = sizeof(struct sockaddr_in);
    return fam == 2 ? (socklen_t)sizeof(struct sockaddr_in) : fam == 23 ? (socklen_t)sizeof(struct sockaddr_in6) : n;
}
static void addr_out(const struct sockaddr_storage* a, socklen_t al, uint8_t* w, int32_t* wl) {
    if (!w || !wl) return;
    uint8_t tmp[sizeof *a];
    memcpy(tmp, a, al);
    *(uint16_t*)tmp = (uint16_t)af_out(a->ss_family);
    int32_t n = (int32_t)al;
    if (n > *wl) n = *wl;
    if (n > 0) memcpy(w, tmp, (size_t)n);
    *wl = (int32_t)al;
}

static void h_WSAStartup(y0_ctx* c) {
    uint8_t* d = (uint8_t*)c->rdx;
    uint16_t v = (uint16_t)c->rcx;
    if (!d) { RET(c, 10014); return; }
    memset(d, 0, 408);
    uint16_t use = (v & 0xff) > 2 || ((v & 0xff) == 2 && (v >> 8) > 2) ? 0x0202 : v;
    *(uint16_t*)d = use;
    *(uint16_t*)(d + 2) = 0x0202;
    memcpy(d + 16, "WinSock 2.0", 12);
    memcpy(d + 16 + 257, "Running", 8);
    if ((v & 0xff) < 1) { RET(c, 10092); return; }
    RET(c, 0);
}
static void h_WSACleanup(y0_ctx* c) { RET(c, 0); }
static void h_WSAGetLastError(y0_ctx* c) { RET(c, k32_last_error); }
static void h_WSASetLastError(y0_ctx* c) { SETERR((uint32_t)c->rcx); }

static uint64_t new_socket(int af, int type, int proto) {
    int fd = socket(af_in(af), type, proto);
    if (fd < 0) { SETERR(wsa_err(errno)); return INVALID_SOCKET; }
    if (fd >= SMAX) { close(fd); SETERR(10024); return INVALID_SOCKET; }
    int one = 1;
    setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
    fcntl(fd, F_SETFD, FD_CLOEXEC);
    sock_nb[fd] = 0;
    return SOCK_BASE + (uint64_t)fd;
}
static void h_socket(y0_ctx* c) { RET(c, new_socket((int)c->rcx, (int)c->rdx, (int)c->r8)); }
static void h_WSASocketW(y0_ctx* c) { RET(c, new_socket((int)c->rcx, (int)c->rdx, (int)c->r8)); }
static void h_WSASocketA(y0_ctx* c) { h_WSASocketW(c); }
static void h_closesocket(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    close(fd);
    RET(c, 0);
}
static void h_bind(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    struct sockaddr_storage a;
    socklen_t l = addr_in((const uint8_t*)c->rdx, (int)c->r8, &a);
    RET(c, bind(fd, (struct sockaddr*)&a, l) ? fail(errno) : 0);
}
static void h_connect(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    struct sockaddr_storage a;
    socklen_t l = addr_in((const uint8_t*)c->rdx, (int)c->r8, &a);
    RET(c, connect(fd, (struct sockaddr*)&a, l) ? fail(errno) : 0);
}
static void h_WSAConnect(y0_ctx* c) { h_connect(c); }
static void h_listen(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    int bl = (int)c->rdx;
    if (bl == 0x7fffffff || bl < 0) bl = SOMAXCONN;
    RET(c, listen(fd, bl) ? fail(errno) : 0);
}
static void h_accept(y0_ctx* c) {
    int fd = sfd(c->rcx);
    if (fd < 0) { SETERR(10038); RET(c, INVALID_SOCKET); return; }
    struct sockaddr_storage a;
    socklen_t al = sizeof a;
    int n = accept(fd, (struct sockaddr*)&a, &al);
    if (n < 0) { SETERR(wsa_err(errno)); RET(c, INVALID_SOCKET); return; }
    if (n >= SMAX) { close(n); SETERR(10024); RET(c, INVALID_SOCKET); return; }
    int one = 1;
    setsockopt(n, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
    fcntl(n, F_SETFD, FD_CLOEXEC);
    sock_nb[n] = sock_nb[fd];
    fcntl(n, F_SETFL, sock_nb[fd] ? O_NONBLOCK : 0);
    addr_out(&a, al, (uint8_t*)c->rdx, (int32_t*)c->r8);
    RET(c, SOCK_BASE + (uint64_t)n);
}
static void h_WSAAccept(y0_ctx* c) { h_accept(c); }
static int msg_flags(uint32_t f) { return (int)((f & 7) | ((f & 8) ? MSG_WAITALL : 0)); }
static void h_send(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    ssize_t n = send(fd, (const void*)c->rdx, (size_t)(int32_t)c->r8, msg_flags((uint32_t)c->r9));
    RET(c, n < 0 ? fail(errno) : (uint32_t)n);
}
static void h_recv(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    ssize_t n = recv(fd, (void*)c->rdx, (size_t)(int32_t)c->r8, msg_flags((uint32_t)c->r9));
    RET(c, n < 0 ? fail(errno) : (uint32_t)n);
}
static void h_sendto(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    struct sockaddr_storage a;
    socklen_t l = ARG(c, 4) ? addr_in((const uint8_t*)ARG(c, 4), (int)ARG(c, 5), &a) : 0;
    ssize_t n = sendto(fd, (const void*)c->rdx, (size_t)(int32_t)c->r8, msg_flags((uint32_t)c->r9), l ? (struct sockaddr*)&a : NULL, l);
    RET(c, n < 0 ? fail(errno) : (uint32_t)n);
}
static void h_recvfrom(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    struct sockaddr_storage a;
    socklen_t al = sizeof a;
    ssize_t n = recvfrom(fd, (void*)c->rdx, (size_t)(int32_t)c->r8, msg_flags((uint32_t)c->r9), (struct sockaddr*)&a, &al);
    if (n < 0) { RET(c, fail(errno)); return; }
    if (ARG(c, 4)) addr_out(&a, al, (uint8_t*)ARG(c, 4), (int32_t*)ARG(c, 5));
    RET(c, (uint32_t)n);
}
static void wsa_io(y0_ctx* c, int is_send) {
    FD_OR_FAIL(c->rcx, fd);
    const uint8_t* bufs = (const uint8_t*)c->rdx;
    uint32_t n = (uint32_t)c->r8;
    struct iovec iov[64];
    if (n > 64) n = 64;
    for (uint32_t i = 0; i < n; i++) { iov[i].iov_len = *(const uint32_t*)(bufs + 16 * i); iov[i].iov_base = *(void* const*)(bufs + 16 * i + 8); }
    ssize_t r;
    if (is_send) r = writev(fd, iov, (int)n);
    else {
        struct msghdr m = { 0 };
        m.msg_iov = iov;
        m.msg_iovlen = (int)n;
        uint32_t* fl = (uint32_t*)ARG(c, 4);
        r = recvmsg(fd, &m, fl ? msg_flags(*fl) : 0);
        if (fl && r >= 0) *fl = 0;
    }
    if (r < 0) { RET(c, fail(errno)); return; }
    uint32_t* done = (uint32_t*)c->r9;
    if (done) *done = (uint32_t)r;
    RET(c, 0);
}
static void h_WSASend(y0_ctx* c) { wsa_io(c, 1); }
static void h_WSARecv(y0_ctx* c) { wsa_io(c, 0); }
static void h_shutdown(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    RET(c, shutdown(fd, (int)c->rdx) ? fail(errno) : 0);
}
static void h_ioctlsocket(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    uint32_t cmd = (uint32_t)c->rdx;
    uint32_t* arg = (uint32_t*)c->r8;
    if (cmd == 0x8004667eu) {
        sock_nb[fd] = arg && *arg;
        int fl = fcntl(fd, F_GETFL);
        fcntl(fd, F_SETFL, sock_nb[fd] ? fl | O_NONBLOCK : fl & ~O_NONBLOCK);
        RET(c, 0);
        return;
    }
    if (cmd == 0x4004667fu) {
        int n = 0;
        if (ioctl(fd, FIONREAD, &n)) { RET(c, fail(errno)); return; }
        if (arg) *arg = (uint32_t)n;
        RET(c, 0);
        return;
    }
    if (cmd == 0x40047307u) { if (arg) *arg = 1; RET(c, 0); return; }
    SETERR(10045);
    RET(c, SOCKET_ERROR);
}
static void h_WSAIoctl(y0_ctx* c) { SETERR(10045); RET(c, SOCKET_ERROR); }
static void name_call(y0_ctx* c, int peer) {
    FD_OR_FAIL(c->rcx, fd);
    struct sockaddr_storage a;
    socklen_t al = sizeof a;
    if ((peer ? getpeername : getsockname)(fd, (struct sockaddr*)&a, &al)) { RET(c, fail(errno)); return; }
    int32_t* wl = (int32_t*)c->r8;
    if (!wl || *wl < (int32_t)(a.ss_family == AF_INET ? 16 : al)) { SETERR(10014); RET(c, SOCKET_ERROR); return; }
    addr_out(&a, al, (uint8_t*)c->rdx, wl);
    RET(c, 0);
}
static void h_getsockname(y0_ctx* c) { name_call(c, 0); }
static void h_getpeername(y0_ctx* c) { name_call(c, 1); }
static int opt_map(int level, int opt, int* ml, int* mo) {
    *ml = level == 0xffff ? SOL_SOCKET : level;
    *mo = opt;
    if (level == 0xffff && (opt == (int)~4u || opt == (int)~0x80u)) return 0;
    if (level == 0xffff && (opt == 0x1005 || opt == 0x1006)) *mo = opt == 0x1005 ? SO_SNDTIMEO : SO_RCVTIMEO;
    return 1;
}
static void h_setsockopt(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    int level = (int)c->rdx, opt = (int)c->r8, ml, mo;
    const uint8_t* v = (const uint8_t*)c->r9;
    int len = (int)ARG(c, 4);
    if (!opt_map(level, opt, &ml, &mo)) { RET(c, 0); return; }
    if (ml == SOL_SOCKET && (mo == SO_SNDTIMEO || mo == SO_RCVTIMEO)) {
        uint32_t ms = v && len >= 4 ? *(const uint32_t*)v : 0;
        struct timeval tv = { ms / 1000, (int)(ms % 1000) * 1000 };
        RET(c, setsockopt(fd, ml, mo, &tv, sizeof tv) ? fail(errno) : 0);
        return;
    }
    if (ml == SOL_SOCKET && mo == SO_LINGER) {
        struct linger lg = { v ? *(const uint16_t*)v : 0, v ? *(const uint16_t*)(v + 2) : 0 };
        RET(c, setsockopt(fd, ml, mo, &lg, sizeof lg) ? fail(errno) : 0);
        return;
    }
    int iv = 0;
    if (v && len >= 4) iv = *(const int32_t*)v;
    else if (v && len >= 1) iv = *v;
    if (ml == SOL_SOCKET && mo == SO_REUSEADDR) setsockopt(fd, ml, SO_REUSEPORT, &iv, sizeof iv);
    if (ml == IPPROTO_IP && mo >= 12 && mo <= 13 && v && len >= 8) { RET(c, setsockopt(fd, ml, mo, v, 8) ? fail(errno) : 0); return; }
    RET(c, setsockopt(fd, ml, mo, &iv, sizeof iv) ? fail(errno) : 0);
}
static void h_getsockopt(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    int level = (int)c->rdx, opt = (int)c->r8, ml, mo;
    uint8_t* v = (uint8_t*)c->r9;
    int32_t* len = (int32_t*)ARG(c, 4);
    if (!v || !len || *len < 1) { SETERR(10014); RET(c, SOCKET_ERROR); return; }
    if (!opt_map(level, opt, &ml, &mo)) { memset(v, 0, (size_t)*len); RET(c, 0); return; }
    if (ml == SOL_SOCKET && (mo == SO_SNDTIMEO || mo == SO_RCVTIMEO)) {
        struct timeval tv;
        socklen_t l = sizeof tv;
        if (getsockopt(fd, ml, mo, &tv, &l)) { RET(c, fail(errno)); return; }
        uint32_t ms = (uint32_t)(tv.tv_sec * 1000 + tv.tv_usec / 1000);
        memcpy(v, &ms, 4);
        *len = 4;
        RET(c, 0);
        return;
    }
    if (ml == SOL_SOCKET && mo == SO_LINGER) {
        struct linger lg;
        socklen_t l = sizeof lg;
        if (getsockopt(fd, ml, mo, &lg, &l)) { RET(c, fail(errno)); return; }
        uint16_t o[2] = { (uint16_t)lg.l_onoff, (uint16_t)lg.l_linger };
        memcpy(v, o, 4);
        *len = 4;
        RET(c, 0);
        return;
    }
    int iv = 0;
    socklen_t l = sizeof iv;
    if (getsockopt(fd, ml, mo, &iv, &l)) { RET(c, fail(errno)); return; }
    if (ml == SOL_SOCKET && mo == SO_ERROR && iv) iv = wsa_err(iv);
    if (ml == IPPROTO_TCP && mo == TCP_NODELAY) iv = iv != 0;
    if (*len >= 4) { memcpy(v, &iv, 4); *len = 4; } else { *v = (uint8_t)iv; *len = 1; }
    RET(c, 0);
}

static void h_select(y0_ctx* c) {
    uint8_t* sets[3] = { (uint8_t*)c->rdx, (uint8_t*)c->r8, (uint8_t*)c->r9 };
    const int32_t* tv = (const int32_t*)ARG(c, 4);
    struct pollfd p[192];
    int np = 0, which[192], idx[192];
    for (int s = 0; s < 3; s++) {
        if (!sets[s]) continue;
        uint32_t n = *(uint32_t*)sets[s];
        if (n > 64) n = 64;
        for (uint32_t i = 0; i < n; i++) {
            int fd = sfd(*(uint64_t*)(sets[s] + 8 + 8 * i));
            if (fd < 0) { SETERR(10038); RET(c, SOCKET_ERROR); return; }
            p[np].fd = fd;
            p[np].events = (short)(s == 0 ? POLLIN : s == 1 ? POLLOUT : POLLPRI);
            p[np].revents = 0;
            which[np] = s;
            idx[np] = (int)i;
            np++;
        }
    }
    if (!np) { SETERR(10022); RET(c, SOCKET_ERROR); return; }
    int ms = tv ? tv[0] * 1000 + tv[1] / 1000 : -1;
    int r = poll(p, (nfds_t)np, ms);
    if (r < 0) { RET(c, fail(errno)); return; }
    uint64_t keep[3][64];
    uint32_t kn[3] = { 0, 0, 0 };
    int total = 0;
    for (int i = 0; i < np; i++) {
        short ev = p[i].revents;
        int s = which[i], hit;
        if (s == 0) hit = (ev & (POLLIN | POLLHUP | POLLERR)) != 0;
        else if (s == 1) {
            hit = (ev & POLLOUT) != 0;
            if (ev & (POLLERR | POLLHUP)) { int e = 0; socklen_t el = sizeof e; getsockopt(p[i].fd, SOL_SOCKET, SO_ERROR, &e, &el); hit = !e; }
        } else {
            hit = (ev & POLLPRI) != 0;
            if (ev & (POLLERR | POLLHUP)) { int e = 0; socklen_t el = sizeof e; getsockopt(p[i].fd, SOL_SOCKET, SO_ERROR, &e, &el); if (e) hit = 1; }
        }
        if (hit) { keep[s][kn[s]++] = *(uint64_t*)(sets[s] + 8 + 8 * idx[i]); total++; }
    }
    for (int s = 0; s < 3; s++) {
        if (!sets[s]) continue;
        *(uint32_t*)sets[s] = kn[s];
        memcpy(sets[s] + 8, keep[s], 8 * kn[s]);
    }
    RET(c, (uint32_t)total);
}
static void h___WSAFDIsSet(y0_ctx* c) {
    const uint8_t* s = (const uint8_t*)c->rdx;
    uint32_t n = *(const uint32_t*)s;
    for (uint32_t i = 0; i < n && i < 64; i++) if (*(const uint64_t*)(s + 8 + 8 * i) == c->rcx) { RET(c, 1); return; }
    RET(c, 0);
}
static void h_WSAPoll(y0_ctx* c) {
    uint8_t* f = (uint8_t*)c->rcx;
    uint32_t n = (uint32_t)c->rdx;
    if (n > 256) n = 256;
    struct pollfd p[256];
    for (uint32_t i = 0; i < n; i++) {
        uint8_t* e = f + 16 * i;
        int fd = sfd(*(uint64_t*)e);
        uint16_t w = *(uint16_t*)(e + 8);
        p[i].fd = fd;
        p[i].events = (short)(((w & 0x100) ? POLLRDNORM | POLLIN : 0) | ((w & 0x200) ? POLLRDBAND : 0) | ((w & 0x400) ? POLLPRI : 0) | ((w & 0x10) ? POLLOUT : 0) | ((w & 0x20) ? POLLWRBAND : 0));
        p[i].revents = 0;
    }
    int r = poll(p, n, (int)c->r8);
    if (r < 0) { RET(c, fail(errno)); return; }
    int cnt = 0;
    for (uint32_t i = 0; i < n; i++) {
        short ev = p[i].revents;
        uint16_t w = (uint16_t)(((ev & (POLLIN | POLLRDNORM)) ? 0x100 : 0) | ((ev & POLLRDBAND) ? 0x200 : 0) | ((ev & POLLPRI) ? 0x400 : 0) | ((ev & POLLOUT) ? 0x10 : 0) |
                                ((ev & POLLWRBAND) ? 0x20 : 0) | ((ev & POLLERR) ? 1 : 0) | ((ev & POLLHUP) ? 2 : 0) | ((ev & POLLNVAL) ? 4 : 0));
        uint16_t want = *(uint16_t*)(f + 16 * i + 8);
        w &= (uint16_t)(want | 7);
        *(uint16_t*)(f + 16 * i + 10) = w;
        if (w) cnt++;
    }
    RET(c, (uint32_t)cnt);
}

static int gai_err(int e) {
    switch (e) {
    case EAI_NONAME: return 11001;
    case EAI_AGAIN: return 11002;
    case EAI_FAIL: return 11003;
    case EAI_FAMILY: return 10047;
    case EAI_SERVICE: return 10109;
    case EAI_MEMORY: return 8;
    case EAI_BADFLAGS: return 10022;
    case EAI_SOCKTYPE: return 10044;
    default: return 11001;
    }
}
static int resolve(const char* node, const char* svc, const uint8_t* hints, uint64_t* out, int wide) {
    struct addrinfo h = { 0 }, *res = NULL;
    if (hints) {
        int32_t fl = *(const int32_t*)hints;
        h.ai_flags = (fl & 7) | ((fl & 8) ? AI_NUMERICSERV : 0) | ((fl & 0x800) ? AI_V4MAPPED : 0) | ((fl & 0x100) ? AI_ALL : 0) | ((fl & 0x400) ? AI_ADDRCONFIG : 0);
        h.ai_family = af_in(*(const int32_t*)(hints + 4));
        h.ai_socktype = *(const int32_t*)(hints + 8);
        h.ai_protocol = *(const int32_t*)(hints + 12);
    }
    char host[1024];
    if (node && k32_getenv("COMPUTERNAME", host, sizeof host) >= 0 && !strcasecmp(node, host)) node = "localhost";
    int e = getaddrinfo(node, svc, &h, &res);
    if (e) { *out = 0; return gai_err(e); }
    uint8_t* head = NULL, **link = &head;
    for (struct addrinfo* a = res; a; a = a->ai_next) {
        if (a->ai_family != AF_INET && a->ai_family != AF_INET6) continue;
        uint8_t* w = k32_alloc(0, 48 + 32, 1);
        *(int32_t*)w = a->ai_flags & 7;
        *(int32_t*)(w + 4) = af_out(a->ai_family);
        *(int32_t*)(w + 8) = a->ai_socktype;
        *(int32_t*)(w + 12) = a->ai_protocol;
        uint8_t* sa = w + 48;
        int32_t sl = 32;
        struct sockaddr_storage ss;
        memcpy(&ss, a->ai_addr, a->ai_addrlen);
        addr_out(&ss, a->ai_addrlen, sa, &sl);
        *(uint64_t*)(w + 16) = (uint64_t)sl;
        *(uint64_t*)(w + 32) = (uint64_t)sa;
        if (a->ai_canonname && a == res) {
            size_t n = strlen(a->ai_canonname) + 1;
            if (wide) { uint16_t* cn = k32_alloc(0, n * 2, 0); k32_u2w(a->ai_canonname, cn, n); *(uint64_t*)(w + 24) = (uint64_t)cn; }
            else { char* cn = k32_alloc(0, n, 0); memcpy(cn, a->ai_canonname, n); *(uint64_t*)(w + 24) = (uint64_t)cn; }
        }
        *link = w;
        link = (uint8_t**)(w + 40);
    }
    freeaddrinfo(res);
    *out = (uint64_t)head;
    return head ? 0 : 11004;
}
static void h_getaddrinfo(y0_ctx* c) {
    uint64_t out;
    int e = resolve((const char*)c->rcx, (const char*)c->rdx, (const uint8_t*)c->r8, &out, 0);
    if (c->r9) *(uint64_t*)c->r9 = out;
    SETERR(e);
    RET(c, e);
}
static void h_GetAddrInfoW(y0_ctx* c) {
    char n[1024], s[256];
    if (c->rcx) k32_w2u((const uint16_t*)c->rcx, n, sizeof n);
    if (c->rdx) k32_w2u((const uint16_t*)c->rdx, s, sizeof s);
    uint64_t out;
    int e = resolve(c->rcx ? n : NULL, c->rdx ? s : NULL, (const uint8_t*)c->r8, &out, 1);
    if (c->r9) *(uint64_t*)c->r9 = out;
    SETERR(e);
    RET(c, e);
}
static void h_freeaddrinfo(y0_ctx* c) {
    uint8_t* w = (uint8_t*)c->rcx;
    while (w) {
        uint8_t* nx = *(uint8_t**)(w + 40);
        if (*(void**)(w + 24)) k32_free(*(void**)(w + 24));
        k32_free(w);
        w = nx;
    }
}
static void h_FreeAddrInfoW(y0_ctx* c) { h_freeaddrinfo(c); }

static __thread uint8_t hostent_buf[512];
static void h_gethostbyname(y0_ctx* c) {
    uint64_t lst;
    uint8_t hints[16] = { 0 };
    *(int32_t*)(hints + 4) = 2;
    if (resolve((const char*)c->rcx, NULL, hints, &lst, 0)) { SETERR(11001); RET(c, 0); return; }
    uint8_t* h = hostent_buf;
    memset(h, 0, sizeof hostent_buf);
    char* name = (char*)h + 64;
    snprintf(name, 128, "%s", c->rcx ? (const char*)c->rcx : "");
    uint64_t* addrs = (uint64_t*)(h + 192);
    uint8_t* data = h + 320;
    int n = 0;
    for (uint8_t* w = (uint8_t*)lst; w && n < 16; w = *(uint8_t**)(w + 40)) {
        memcpy(data + 4 * n, *(uint8_t**)(w + 32) + 4, 4);
        addrs[n] = (uint64_t)(data + 4 * n);
        n++;
    }
    addrs[n] = 0;
    *(uint64_t*)h = (uint64_t)name;
    *(uint64_t*)(h + 8) = (uint64_t)(h + 184);
    *(uint16_t*)(h + 16) = 2;
    *(uint16_t*)(h + 18) = 4;
    *(uint64_t*)(h + 24) = (uint64_t)addrs;
    c->rcx = lst;
    h_freeaddrinfo(c);
    RET(c, h);
}
static void h_gethostname(y0_ctx* c) {
    char n[256];
    if (k32_getenv("COMPUTERNAME", n, sizeof n) < 0) snprintf(n, sizeof n, "DESKTOP-Y0");
    size_t l = strlen(n) + 1;
    if (!c->rcx || (int32_t)c->rdx < (int32_t)l) { SETERR(10014); RET(c, SOCKET_ERROR); return; }
    memcpy((void*)c->rcx, n, l);
    RET(c, 0);
}
static void h_GetHostNameW(y0_ctx* c) {
    char n[256];
    if (k32_getenv("COMPUTERNAME", n, sizeof n) < 0) snprintf(n, sizeof n, "DESKTOP-Y0");
    size_t l = strlen(n) + 1;
    if (!c->rcx || (int32_t)c->rdx < (int32_t)l) { SETERR(10014); RET(c, SOCKET_ERROR); return; }
    k32_u2w(n, (uint16_t*)c->rcx, l);
    RET(c, 0);
}
static void h_inet_pton(y0_ctx* c) {
    int r = inet_pton(af_in((int)c->rcx), (const char*)c->rdx, (void*)c->r8);
    if (r < 0) SETERR(10047);
    RET(c, (uint32_t)r);
}
static void h_InetPtonW(y0_ctx* c) { char s[128]; k32_w2u((const uint16_t*)c->rdx, s, sizeof s); c->rdx = (uint64_t)s; h_inet_pton(c); }
static void h_inet_ntop(y0_ctx* c) {
    const char* r = inet_ntop(af_in((int)c->rcx), (const void*)c->rdx, (char*)c->r8, (socklen_t)c->r9);
    if (!r) SETERR(errno == ENOSPC ? 10022 : 10047);
    RET(c, r ? c->r8 : 0);
}
static void h_InetNtopW(y0_ctx* c) {
    char s[128];
    const char* r = inet_ntop(af_in((int)c->rcx), (const void*)c->rdx, s, sizeof s);
    if (!r || strlen(s) + 1 > (size_t)c->r9) { SETERR(10022); RET(c, 0); return; }
    k32_u2w(s, (uint16_t*)c->r8, (size_t)c->r9);
    RET(c, c->r8);
}
static void h_inet_addr(y0_ctx* c) {
    struct in_addr a;
    RET(c, c->rcx && inet_aton((const char*)c->rcx, &a) ? a.s_addr : 0xffffffffu);
}
static __thread char ntoa_buf[32];
static void h_inet_ntoa(y0_ctx* c) {
    struct in_addr a = { (uint32_t)c->rcx };
    snprintf(ntoa_buf, sizeof ntoa_buf, "%s", inet_ntoa(a));
    RET(c, ntoa_buf);
}
static void h_htonl(y0_ctx* c) { RET(c, htonl((uint32_t)c->rcx)); }
static void h_ntohl(y0_ctx* c) { RET(c, ntohl((uint32_t)c->rcx)); }
static void h_htons(y0_ctx* c) { RET(c, htons((uint16_t)c->rcx)); }
static void h_ntohs(y0_ctx* c) { RET(c, ntohs((uint16_t)c->rcx)); }
static void h_getservbyname(y0_ctx* c) { SETERR(11004); RET(c, 0); }
static void h_gethostbyaddr(y0_ctx* c) { SETERR(11004); RET(c, 0); }
static void h_WSACreateEvent(y0_ctx* c) { RET(c, k32_handle_new(H_EVENT)); }
static void h_WSACloseEvent(y0_ctx* c) { RET(c, k32_close(c->rcx)); }

#define W(n) { "ws2_32", #n, h_##n },
#define O(o, n) { "ws2_32", "#" #o, h_##n },
const y0_export y0_ws2_exports[] = {
    W(WSAStartup) W(WSACleanup) W(WSAGetLastError) W(WSASetLastError) W(socket) W(WSASocketW) W(WSASocketA) W(closesocket) W(bind)
    W(connect) W(WSAConnect) W(listen) W(accept) W(WSAAccept) W(send) W(recv) W(sendto) W(recvfrom) W(WSASend) W(WSARecv) W(shutdown)
    W(ioctlsocket) W(WSAIoctl) W(getsockname) W(getpeername) W(setsockopt) W(getsockopt) W(select) W(__WSAFDIsSet) W(WSAPoll)
    W(getaddrinfo) W(GetAddrInfoW) W(freeaddrinfo) W(FreeAddrInfoW) W(gethostbyname) W(gethostname) W(GetHostNameW) W(inet_pton)
    W(InetPtonW) W(inet_ntop) W(InetNtopW) W(inet_addr) W(inet_ntoa) W(htonl) W(ntohl) W(htons) W(ntohs) W(getservbyname)
    W(gethostbyaddr) W(WSACreateEvent) W(WSACloseEvent)
    O(1, accept) O(2, bind) O(3, closesocket) O(4, connect) O(5, getpeername) O(6, getsockname) O(7, getsockopt) O(8, htonl)
    O(9, htons) O(10, ioctlsocket) O(11, inet_addr) O(12, inet_ntoa) O(13, listen) O(14, ntohl) O(15, ntohs) O(16, recv)
    O(17, recvfrom) O(18, select) O(19, send) O(20, sendto) O(21, setsockopt) O(22, shutdown) O(23, socket) O(51, gethostbyaddr)
    O(52, gethostbyname) O(55, getservbyname) O(57, gethostname) O(111, WSAGetLastError) O(112, WSASetLastError) O(115, WSAStartup)
    O(116, WSACleanup) O(151, __WSAFDIsSet)
};
const size_t y0_ws2_nexports = sizeof y0_ws2_exports / sizeof y0_ws2_exports[0];
