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
#include <sys/sysctl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <net/if_dl.h>
#include <net/route.h>
#include <unistd.h>
#include <sys/event.h>

int k32_getenv(const char* name, char* out, size_t cap);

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

enum { OP_RECV, OP_SEND, OP_ACCEPT, OP_CONNECT, OP_DISCONNECT };
typedef struct sop {
    struct sop* next;
    int kind;
    uint64_t ov, routine;
    k32_thread* thr;
    struct iovec iov[16];
    int niov;
    uint32_t* flags_out;
    uint32_t flags;
    uint8_t* from;
    int32_t* fromlen;
    struct sockaddr_storage to;
    socklen_t tolen;
    uint64_t accept_sock;
    uint8_t* abuf;
    uint32_t adata, alocal, aremote;
    int accepted_fd;
    uint32_t sent;
} sop;

typedef struct sock {
    hobj* o;
    int fd;
    uint32_t sel_mask, recorded, armed, connecting, closed_sent, listening;
    int errs[10];
    uint64_t sel_event;
    uint64_t hwnd;
    uint32_t wmsg;
    sop* ops;
    uint64_t self;
} sock;

static pthread_mutex_t smx = PTHREAD_MUTEX_INITIALIZER;
static int kq = -1;
static sock* socks[SMAX];
static uint32_t fail(int e) { SETERR(wsa_err(e)); return SOCKET_ERROR; }
static void addr_out(const struct sockaddr_storage* a, socklen_t al, uint8_t* w, int32_t* wl);
static socklen_t addr_in(const uint8_t* w, int wl, struct sockaddr_storage* out);
static void sock_close_op(hobj* o);
static void sock_cancel_op(hobj* o);
static int sock_read_op(hobj* o, void* buf, uint32_t n, uint32_t* got, uint64_t ov);
static int sock_write_op(hobj* o, const void* buf, uint32_t n, uint32_t* put, uint64_t ov);
static const k32_devops sock_ops = { sock_read_op, sock_write_op, sock_cancel_op, sock_close_op };

static sock* sget(uint64_t s) {
    hobj* o = k32_hget(s);
    if (!o || o->type != H_DEVICE || o->ops != &sock_ops) return NULL;
    return (sock*)o->data;
}
static int sfd(uint64_t s) {
    sock* k = sget(s);
    return k ? k->fd : -1;
}
#define FD_OR_FAIL(s, fd) int fd = sfd(s); if (fd < 0) { SETERR(10038); RET(c, SOCKET_ERROR); return; }

static uint32_t errno_status(int e) {
    switch (e) {
    case 0: return 0;
    case ECONNRESET: case EPIPE: return 0xC000020Du;
    case ECONNREFUSED: return 0xC0000236u;
    case ECONNABORTED: return 0xC0000241u;
    case ENETUNREACH: return 0xC000023Cu;
    case EHOSTUNREACH: return 0xC000023Du;
    case ETIMEDOUT: return 0xC00000B5u;
    case ECANCELED: return 0xC0000120u;
    case EADDRINUSE: return 0xC000020Au;
    case ENOTCONN: return 0xC0000236u;
    default: return 0xC000000Du;
    }
}
static uint32_t status_wsa(uint32_t st) {
    switch (st) {
    case 0: return 0;
    case 0x103: return 996;
    case 0xC000020Du: return 10054;
    case 0xC0000236u: return 10061;
    case 0xC0000241u: return 10053;
    case 0xC000023Cu: return 10051;
    case 0xC000023Du: return 10065;
    case 0xC00000B5u: return 10060;
    case 0xC0000120u: return 995;
    case 0xC000020Au: return 10048;
    case 0x80000005u: return 10040;
    default: return 10022;
    }
}

static void poller_start(void);
static void kq_set(int fd, int filt, int on) {
    poller_start();
    struct kevent ev;
    EV_SET(&ev, fd, filt, on ? EV_ADD | EV_ENABLE : EV_ADD | EV_DISABLE, 0, 0, NULL);
    kevent(kq, &ev, 1, NULL, 0, NULL);
}
static void interest(sock* k) {
    int rd = 0, wr = 0;
    for (sop* p = k->ops; p; p = p->next) {
        if (p->kind == OP_RECV || p->kind == OP_ACCEPT || p->kind == OP_DISCONNECT) rd = 1;
        else wr = 1;
    }
    if (k->sel_mask & k->armed & (1 | 4 | 8 | 32)) rd = 1;
    if (k->sel_mask & k->armed & (2 | 16)) wr = 1;
    if (k->connecting) wr = 1;
    kq_set(k->fd, EVFILT_READ, rd);
    kq_set(k->fd, EVFILT_WRITE, wr);
}

y0_hostfn y0_host_impl(const char* dll, const char* name);
static void post_window(uint64_t hwnd, uint32_t msg, uint64_t wp, uint64_t lp) {
    static y0_hostfn pm;
    if (!pm) pm = y0_host_impl("user32", "PostMessageW");
    if (!pm) return;
    y0_ctx t = { 0 };
    t.rcx = hwnd;
    t.rdx = msg;
    t.r8 = wp;
    t.r9 = lp;
    pm(&t);
}
static void set_event_handle(uint64_t ev) {
    pthread_mutex_lock(&k32_dlk);
    hobj* e = k32_hget(ev);
    if (e && e->type == H_EVENT) { e->signaled = 1; k32_signal(e); }
    pthread_mutex_unlock(&k32_dlk);
}
static void record(sock* k, uint32_t ev, int err) {
    if (!(k->sel_mask & ev) || !(k->armed & ev)) return;
    k->armed &= ~ev;
    int bit = __builtin_ctz(ev);
    k->recorded |= ev;
    k->errs[bit] = err;
    if (k->sel_event) set_event_handle(k->sel_event);
    if (k->hwnd) post_window(k->hwnd, k->wmsg, k->self, (uint64_t)ev | ((uint64_t)(uint16_t)err << 16));
}
static void rearm(uint64_t s, uint32_t ev) {
    pthread_mutex_lock(&smx);
    sock* k = sget(s);
    if (k && (k->sel_mask & ev & ~k->armed)) {
        k->armed |= k->sel_mask & ev;
        if (k->hwnd) k->recorded &= ~ev;
        interest(k);
    }
    pthread_mutex_unlock(&smx);
}

static void complete(sock* k, sop* p, uint32_t bytes, int err) {
    uint32_t st = errno_status(err);
    uint64_t ov = p->ov;
    if (ov) {
        *(uint64_t*)ov = st;
        *(uint64_t*)(ov + 8) = bytes;
        uint64_t ev = *(uint64_t*)(ov + 24) & ~1ull;
        if (ev) set_event_handle(ev);
        hobj* port = k->o->port;
        if (port && !p->routine) {
            uint64_t* pk = calloc(1, 32);
            pk[0] = k->o->key;
            pk[1] = ov;
            pk[2] = bytes | (1ull << 32);
            pthread_mutex_lock(&port->m);
            uint64_t** q = (uint64_t**)&port->data;
            while (*q) q = (uint64_t**)&(*q)[3];
            *q = pk;
            pthread_cond_signal(&port->cv);
            pthread_mutex_unlock(&port->m);
        }
    }
    if (p->routine && p->thr) k32_queue_apc(p->thr, p->routine, status_wsa(st), bytes, ov);
    free(p);
}

static int try_op(sock* k, sop* p, uint32_t* bytes) {
    ssize_t r;
    if (p->kind == OP_RECV) {
        struct msghdr m = { 0 };
        struct sockaddr_storage a;
        m.msg_iov = p->iov;
        m.msg_iovlen = p->niov;
        if (p->from) { m.msg_name = &a; m.msg_namelen = sizeof a; }
        r = recvmsg(k->fd, &m, (int)((p->flags & 7) | MSG_DONTWAIT));
        if (r < 0) return errno;
        if (p->flags_out) *p->flags_out = (m.msg_flags & MSG_TRUNC) ? 0x8000 : 0;
        if (p->from && p->fromlen) addr_out(&a, m.msg_namelen, p->from, p->fromlen);
        *bytes = (uint32_t)r;
        return (m.msg_flags & MSG_TRUNC) ? EMSGSIZE : 0;
    }
    if (p->kind == OP_SEND) {
        struct msghdr m = { 0 };
        m.msg_iov = p->iov;
        m.msg_iovlen = p->niov;
        if (p->tolen) { m.msg_name = &p->to; m.msg_namelen = p->tolen; }
        r = sendmsg(k->fd, &m, (int)((p->flags & 7) | MSG_DONTWAIT));
        if (r < 0) return errno;
        *bytes = (uint32_t)r;
        return 0;
    }
    if (p->kind == OP_ACCEPT) {
        if (p->accepted_fd < 0) {
            struct sockaddr_storage a;
            socklen_t al = sizeof a;
            int fl = fcntl(k->fd, F_GETFL);
            fcntl(k->fd, F_SETFL, fl | O_NONBLOCK);
            int n = accept(k->fd, (struct sockaddr*)&a, &al);
            int e = errno;
            fcntl(k->fd, F_SETFL, fl);
            if (n < 0) return e;
            sock* t = sget(p->accept_sock);
            if (!t) { close(n); return EBADF; }
            int one = 1;
            setsockopt(n, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
            dup2(n, t->fd);
            close(n);
            fcntl(t->fd, F_SETFD, FD_CLOEXEC);
            p->accepted_fd = t->fd;
            struct sockaddr_storage la;
            socklen_t ll = sizeof la;
            getsockname(t->fd, (struct sockaddr*)&la, &ll);
            uint8_t* lp = p->abuf + p->adata;
            uint8_t* rp = lp + p->alocal;
            int32_t lw = (int32_t)p->alocal - 4, rw = (int32_t)p->aremote - 4;
            addr_out(&la, ll, lp + 4, &lw);
            addr_out(&a, al, rp + 4, &rw);
            memcpy(lp, &lw, 4);
            memcpy(rp, &rw, 4);
        }
        if (p->adata) {
            r = recv(p->accepted_fd, p->abuf, p->adata, MSG_DONTWAIT);
            if (r < 0 && errno == EAGAIN) {
                struct pollfd pf = { p->accepted_fd, POLLIN, 0 };
                if (poll(&pf, 1, 0) <= 0) return EAGAIN;
                r = recv(p->accepted_fd, p->abuf, p->adata, MSG_DONTWAIT);
            }
            if (r < 0) return errno;
            *bytes = (uint32_t)r;
        }
        return 0;
    }
    if (p->kind == OP_CONNECT) {
        int e = 0;
        socklen_t el = sizeof e;
        struct pollfd pf = { k->fd, POLLOUT, 0 };
        if (poll(&pf, 1, 0) <= 0) return EAGAIN;
        getsockopt(k->fd, SOL_SOCKET, SO_ERROR, &e, &el);
        if (e) return e;
        if (p->niov && p->iov[0].iov_len) {
            r = send(k->fd, p->iov[0].iov_base, p->iov[0].iov_len, MSG_DONTWAIT);
            if (r > 0) *bytes = (uint32_t)r;
        }
        return 0;
    }
    if (p->kind == OP_DISCONNECT) return 0;
    return EINVAL;
}

static void run_ops(sock* k, int readable, int writable) {
    for (sop** pp = &k->ops; *pp;) {
        sop* p = *pp;
        int rd = p->kind == OP_RECV || p->kind == OP_ACCEPT || p->kind == OP_DISCONNECT;
        if ((rd && !readable) || (!rd && !writable)) { pp = &p->next; continue; }
        uint32_t bytes = 0;
        int e = try_op(k, p, &bytes);
        if (e == EAGAIN) { pp = &p->next; continue; }
        *pp = p->next;
        if (p->kind == OP_CONNECT) { k->connecting = 0; if (!e) record(k, 2, 0); }
        complete(k, p, bytes, e);
    }
}

static void* poller(void* arg) {
    (void)arg;
    struct kevent evs[64];
    for (;;) {
        int n = kevent(kq, NULL, 0, evs, 64, NULL);
        if (n < 0) continue;
        pthread_mutex_lock(&smx);
        for (int i = 0; i < n; i++) {
            int fd = (int)evs[i].ident;
            sock* k = fd >= 0 && fd < SMAX ? socks[fd] : NULL;
            if (!k) continue;
            if (evs[i].filter == EVFILT_READ) {
                run_ops(k, 1, 0);
                if (k->listening) record(k, 8, 0);
                else if ((evs[i].flags & EV_EOF) && evs[i].data == 0) {
                    if (!k->closed_sent && (k->sel_mask & 32)) { int err = evs[i].fflags == ECONNRESET ? 10054 : 0; k->armed |= 32; record(k, 32, err); k->closed_sent = 1; }
                    k->armed &= ~1u;
                } else if (evs[i].data > 0) record(k, 1, 0);
            } else {
                if (k->connecting && !k->ops) {
                    int e = 0;
                    socklen_t el = sizeof e;
                    getsockopt(k->fd, SOL_SOCKET, SO_ERROR, &e, &el);
                    k->connecting = 0;
                    record(k, 16, e ? wsa_err(e) : 0);
                    if (!e) record(k, 2, 0);
                } else {
                    run_ops(k, 0, 1);
                    struct sockaddr_storage pa;
                    socklen_t pl = sizeof pa;
                    int type = 0;
                    socklen_t tl = sizeof type;
                    getsockopt(k->fd, SOL_SOCKET, SO_TYPE, &type, &tl);
                    if (type != SOCK_STREAM || !getpeername(k->fd, (struct sockaddr*)&pa, &pl)) record(k, 2, 0);
                }
            }
            interest(k);
        }
        pthread_mutex_unlock(&smx);
    }
    return NULL;
}
static void poller_init(void) {
    kq = kqueue();
    pthread_t t;
    pthread_create(&t, NULL, poller, NULL);
    pthread_detach(t);
}
static void poller_start(void) {
    static pthread_once_t once = PTHREAD_ONCE_INIT;
    pthread_once(&once, poller_init);
}
static int sock_rw(hobj* o, void* rb, const void* wb, uint32_t n, uint32_t* got, uint64_t ov) {
    ssize_t r;
    do r = rb ? recv(o->fd, rb, n, 0) : send(o->fd, wb, n, 0); while (r < 0 && errno == EINTR);
    if (r < 0) { SETERR(k32_errno(errno)); if (ov) k32_ov_complete(o, ov, 0, errno_status(errno)); return 0; }
    if (got) *got = (uint32_t)r;
    if (ov) k32_ov_complete(o, ov, (uint64_t)r, 0);
    return 1;
}
static int sock_read_op(hobj* o, void* buf, uint32_t n, uint32_t* got, uint64_t ov) { return sock_rw(o, buf, NULL, n, got, ov); }
static int sock_write_op(hobj* o, const void* buf, uint32_t n, uint32_t* put, uint64_t ov) { return sock_rw(o, NULL, buf, n, put, ov); }
static void sock_cancel_op(hobj* o) {
    pthread_mutex_lock(&smx);
    sock* k = o->data;
    while (k && k->ops) {
        sop* p = k->ops;
        k->ops = p->next;
        complete(k, p, 0, ECANCELED);
    }
    if (k) interest(k);
    pthread_mutex_unlock(&smx);
}
static void sock_close_op(hobj* o) {
    pthread_mutex_lock(&smx);
    sock* k = o->data;
    if (k) {
        while (k->ops) {
            sop* p = k->ops;
            k->ops = p->next;
            complete(k, p, 0, ECANCELED);
        }
        if (kq >= 0) { kq_set(k->fd, EVFILT_READ, 0); kq_set(k->fd, EVFILT_WRITE, 0); }
        if (socks[k->fd] == k) socks[k->fd] = NULL;
        free(k);
        o->data = NULL;
    }
    pthread_mutex_unlock(&smx);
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

static uint64_t wrap_fd(int fd) {
    sock* k = calloc(1, sizeof *k);
    hobj* o = k32_obj_new(H_DEVICE);
    o->ops = &sock_ops;
    o->data = k;
    o->fd = fd;
    k->o = o;
    k->fd = fd;
    uint64_t h = k32_handle_add(o);
    k->self = h;
    pthread_mutex_lock(&smx);
    socks[fd] = k;
    pthread_mutex_unlock(&smx);
    return h;
}
static uint64_t new_socket(int af, int type, int proto) {
    int fd = socket(af_in(af), type, proto);
    if (fd < 0) { SETERR(wsa_err(errno)); return INVALID_SOCKET; }
    if (fd >= SMAX) { close(fd); SETERR(10024); return INVALID_SOCKET; }
    int one = 1;
    setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
    fcntl(fd, F_SETFD, FD_CLOEXEC);
    sock_nb[fd] = 0;
    return wrap_fd(fd);
}
static void h_socket(y0_ctx* c) { RET(c, new_socket((int)c->rcx, (int)c->rdx, (int)c->r8)); }
static void h_WSASocketW(y0_ctx* c) { RET(c, new_socket((int)c->rcx, (int)c->rdx, (int)c->r8)); }
static void h_WSASocketA(y0_ctx* c) { h_WSASocketW(c); }
static void h_closesocket(y0_ctx* c) {
    if (!sget(c->rcx)) { SETERR(10038); RET(c, SOCKET_ERROR); return; }
    k32_close(c->rcx);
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
    int r = connect(fd, (struct sockaddr*)&a, l);
    int e = errno;
    pthread_mutex_lock(&smx);
    sock* k = sget(c->rcx);
    if (k && (k->sel_mask & 16) && (r == 0 || e == EINPROGRESS)) { k->connecting = 1; k->armed |= 16 | 2; interest(k); }
    pthread_mutex_unlock(&smx);
    RET(c, r ? fail(e) : 0);
}
static void h_WSAConnect(y0_ctx* c) { h_connect(c); }
static void h_listen(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    int bl = (int)c->rdx;
    if (bl == 0x7fffffff || bl < 0) bl = SOMAXCONN;
    if (listen(fd, bl)) { RET(c, fail(errno)); return; }
    pthread_mutex_lock(&smx);
    sock* k = sget(c->rcx);
    if (k) { k->listening = 1; interest(k); }
    pthread_mutex_unlock(&smx);
    RET(c, 0);
}
static void h_accept(y0_ctx* c) {
    int fd = sfd(c->rcx);
    if (fd < 0) { SETERR(10038); RET(c, INVALID_SOCKET); return; }
    struct sockaddr_storage a;
    socklen_t al = sizeof a;
    int n;
    do n = accept(fd, (struct sockaddr*)&a, &al); while (n < 0 && errno == EINTR);
    int e = errno;
    rearm(c->rcx, 8);
    if (n < 0) { SETERR(wsa_err(e)); RET(c, INVALID_SOCKET); return; }
    if (n >= SMAX) { close(n); SETERR(10024); RET(c, INVALID_SOCKET); return; }
    int one = 1;
    setsockopt(n, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
    fcntl(n, F_SETFD, FD_CLOEXEC);
    sock_nb[n] = sock_nb[fd];
    fcntl(n, F_SETFL, sock_nb[fd] ? O_NONBLOCK : 0);
    addr_out(&a, al, (uint8_t*)c->rdx, (int32_t*)c->r8);
    uint64_t h = wrap_fd(n);
    pthread_mutex_lock(&smx);
    sock* L = sget(c->rcx);
    sock* k = sget(h);
    if (L && k && L->sel_mask) {
        k->sel_mask = L->sel_mask;
        k->armed = L->sel_mask;
        k->sel_event = L->sel_event;
        k->hwnd = L->hwnd;
        k->wmsg = L->wmsg;
        interest(k);
    }
    pthread_mutex_unlock(&smx);
    RET(c, h);
}
static void h_WSAAccept(y0_ctx* c) { h_accept(c); }
static int msg_flags(uint32_t f) { return (int)((f & 7) | ((f & 8) ? MSG_WAITALL : 0)); }
static void h_send(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    ssize_t n = send(fd, (const void*)c->rdx, (size_t)(int32_t)c->r8, msg_flags((uint32_t)c->r9));
    if (n < 0 && errno == EAGAIN) rearm(c->rcx, 2);
    RET(c, n < 0 ? fail(errno) : (uint32_t)n);
}
static void h_recv(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    ssize_t n = recv(fd, (void*)c->rdx, (size_t)(int32_t)c->r8, msg_flags((uint32_t)c->r9));
    int e = errno;
    rearm(c->rcx, 1 | 4);
    RET(c, n < 0 ? fail(e) : (uint32_t)n);
}
static void h_sendto(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    struct sockaddr_storage a;
    socklen_t l = ARG(c, 4) ? addr_in((const uint8_t*)ARG(c, 4), (int)ARG(c, 5), &a) : 0;
    ssize_t n = sendto(fd, (const void*)c->rdx, (size_t)(int32_t)c->r8, msg_flags((uint32_t)c->r9), l ? (struct sockaddr*)&a : NULL, l);
    if (n < 0 && errno == EAGAIN) rearm(c->rcx, 2);
    RET(c, n < 0 ? fail(errno) : (uint32_t)n);
}
static void h_recvfrom(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    struct sockaddr_storage a;
    socklen_t al = sizeof a;
    ssize_t n = recvfrom(fd, (void*)c->rdx, (size_t)(int32_t)c->r8, msg_flags((uint32_t)c->r9), (struct sockaddr*)&a, &al);
    int e = errno;
    rearm(c->rcx, 1 | 4);
    if (n < 0) { RET(c, fail(e)); return; }
    if (ARG(c, 4)) addr_out(&a, al, (uint8_t*)ARG(c, 4), (int32_t*)ARG(c, 5));
    RET(c, (uint32_t)n);
}
static int load_bufs(const uint8_t* bufs, uint32_t n, struct iovec* iov, int cap) {
    if ((int)n > cap) n = (uint32_t)cap;
    for (uint32_t i = 0; i < n; i++) {
        uint32_t len;
        uint64_t p;
        memcpy(&len, bufs + 16 * i, 4);
        memcpy(&p, bufs + 16 * i + 8, 8);
        iov[i].iov_len = len;
        iov[i].iov_base = (void*)p;
    }
    return (int)n;
}
static void sock_io(y0_ctx* c, int is_send, uint32_t* done, uint32_t* flagsp, uint32_t flags, const uint8_t* to, int tolen, uint8_t* from, int32_t* fromlen, uint64_t ov, uint64_t routine) {
    sock* k0 = sget(c->rcx);
    if (!k0) { SETERR(10038); RET(c, SOCKET_ERROR); return; }
    sop* p = calloc(1, sizeof *p);
    p->kind = is_send ? OP_SEND : OP_RECV;
    p->niov = load_bufs((const uint8_t*)c->rdx, (uint32_t)c->r8, p->iov, 16);
    p->flags = flags;
    p->flags_out = flagsp;
    p->from = from;
    p->fromlen = fromlen;
    if (to) p->tolen = addr_in(to, tolen, &p->to);
    p->ov = ov;
    p->routine = routine;
    p->thr = k32_self();
    if (!ov && !routine) {
        struct msghdr m = { 0 };
        struct sockaddr_storage a;
        m.msg_iov = p->iov;
        m.msg_iovlen = p->niov;
        ssize_t r;
        if (is_send) {
            if (p->tolen) { m.msg_name = &p->to; m.msg_namelen = p->tolen; }
            r = sendmsg(k0->fd, &m, msg_flags(flags));
        } else {
            if (from) { m.msg_name = &a; m.msg_namelen = sizeof a; }
            r = recvmsg(k0->fd, &m, msg_flags(flags));
            if (r >= 0 && flagsp) *flagsp = (m.msg_flags & MSG_TRUNC) ? 0x8000 : 0;
            if (r >= 0 && from && fromlen) addr_out(&a, m.msg_namelen, from, fromlen);
        }
        int e = errno;
        free(p);
        if (is_send && r < 0 && e == EAGAIN) rearm(c->rcx, 2);
        if (!is_send) rearm(c->rcx, 1 | 4);
        if (r < 0) { RET(c, fail(e)); return; }
        if (done) *done = (uint32_t)r;
        if (!is_send && (m.msg_flags & MSG_TRUNC)) { SETERR(10040); RET(c, SOCKET_ERROR); return; }
        RET(c, 0);
        return;
    }
    pthread_mutex_lock(&smx);
    sock* k = sget(c->rcx);
    uint32_t bytes = 0;
    int e = k ? try_op(k, p, &bytes) : EBADF;
    if (!is_send && k) { if ((k->sel_mask & 1) && !(k->armed & 1)) { k->armed |= 5; interest(k); } }
    if (e == EAGAIN) {
        if (ov) *(uint64_t*)ov = 0x103;
        sop** q = &k->ops;
        while (*q) q = &(*q)->next;
        *q = p;
        interest(k);
        pthread_mutex_unlock(&smx);
        SETERR(997);
        RET(c, SOCKET_ERROR);
        return;
    }
    if (e && e != EMSGSIZE) { pthread_mutex_unlock(&smx); free(p); RET(c, fail(e)); return; }
    if (done) *done = bytes;
    if (k->o->skip_port && !routine) {
        if (ov) { *(uint64_t*)ov = e ? 0x80000005u : 0; *(uint64_t*)(ov + 8) = bytes; uint64_t ev = *(uint64_t*)(ov + 24) & ~1ull; if (ev) set_event_handle(ev); }
        free(p);
    } else complete(k, p, bytes, e);
    pthread_mutex_unlock(&smx);
    if (e == EMSGSIZE) { SETERR(10040); RET(c, SOCKET_ERROR); return; }
    RET(c, 0);
}
static void h_WSASend(y0_ctx* c) { sock_io(c, 1, (uint32_t*)c->r9, NULL, (uint32_t)ARG(c, 4), NULL, 0, NULL, NULL, ARG(c, 5), ARG(c, 6)); }
static void h_WSARecv(y0_ctx* c) {
    uint32_t* fl = (uint32_t*)ARG(c, 4);
    sock_io(c, 0, (uint32_t*)c->r9, fl, fl ? *fl : 0, NULL, 0, NULL, NULL, ARG(c, 5), ARG(c, 6));
}
static void h_shutdown(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    RET(c, shutdown(fd, (int)c->rdx) ? fail(errno) : 0);
}
static void h_ioctlsocket(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    uint32_t cmd = (uint32_t)c->rdx;
    uint32_t* arg = (uint32_t*)c->r8;
    if (cmd == 0x8004667eu) {
        sock* k = sget(c->rcx);
        if (k && (k->sel_mask || k->hwnd) && !(arg && *arg)) { SETERR(10022); RET(c, SOCKET_ERROR); return; }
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
static void h_AcceptEx(y0_ctx* c) {
    uint64_t ov = ARG(c, 7);
    uint32_t dl = (uint32_t)c->r9, ll = (uint32_t)ARG(c, 4), rl = (uint32_t)ARG(c, 5);
    uint32_t* got = (uint32_t*)ARG(c, 6);
    if (!sget(c->rcx) || !sget(c->rdx)) { SETERR(10038); RET(c, 0); return; }
    if (!ov || !c->r8 || ll < 32 || rl < 32) { SETERR(!ov ? 10014 : 10022); RET(c, 0); return; }
    sop* p = calloc(1, sizeof *p);
    p->kind = OP_ACCEPT;
    p->ov = ov;
    p->accept_sock = c->rdx;
    p->abuf = (uint8_t*)c->r8;
    p->adata = dl;
    p->alocal = ll;
    p->aremote = rl;
    p->accepted_fd = -1;
    p->thr = k32_self();
    pthread_mutex_lock(&smx);
    sock* k = sget(c->rcx);
    uint32_t bytes = 0;
    int e = try_op(k, p, &bytes);
    if (e == EAGAIN) {
        *(uint64_t*)ov = 0x103;
        sop** q = &k->ops;
        while (*q) q = &(*q)->next;
        *q = p;
        interest(k);
        pthread_mutex_unlock(&smx);
        SETERR(997);
        RET(c, 0);
        return;
    }
    if (e) { pthread_mutex_unlock(&smx); free(p); SETERR(wsa_err(e)); RET(c, 0); return; }
    if (got) *got = bytes;
    complete(k, p, bytes, 0);
    pthread_mutex_unlock(&smx);
    RET(c, 1);
}
static void h_GetAcceptExSockaddrs(y0_ctx* c) {
    uint8_t* lp = (uint8_t*)c->rcx + (uint32_t)c->rdx;
    uint8_t* rp = lp + (uint32_t)c->r8;
    int32_t ln, rn;
    memcpy(&ln, lp, 4);
    memcpy(&rn, rp, 4);
    if (ARG(c, 4)) *(uint64_t*)ARG(c, 4) = (uint64_t)(lp + 4);
    if (ARG(c, 5)) *(int32_t*)ARG(c, 5) = ln;
    if (ARG(c, 6)) *(uint64_t*)ARG(c, 6) = (uint64_t)(rp + 4);
    if (ARG(c, 7)) *(int32_t*)ARG(c, 7) = rn;
}
static void h_ConnectEx(y0_ctx* c) {
    uint64_t ov = ARG(c, 6);
    sock* k0 = sget(c->rcx);
    if (!k0) { SETERR(10038); RET(c, 0); return; }
    if (!ov) { SETERR(10014); RET(c, 0); return; }
    struct sockaddr_storage la;
    socklen_t lal = sizeof la;
    if (getsockname(k0->fd, (struct sockaddr*)&la, &lal) || (la.ss_family == AF_INET ? ((struct sockaddr_in*)&la)->sin_port == 0 : la.ss_family == AF_INET6 ? ((struct sockaddr_in6*)&la)->sin6_port == 0 : 1)) {
        SETERR(10022);
        RET(c, 0);
        return;
    }
    struct sockaddr_storage a;
    socklen_t l = addr_in((const uint8_t*)c->rdx, (int)c->r8, &a);
    int fl = fcntl(k0->fd, F_GETFL);
    fcntl(k0->fd, F_SETFL, fl | O_NONBLOCK);
    int r = connect(k0->fd, (struct sockaddr*)&a, l);
    int e = errno;
    fcntl(k0->fd, F_SETFL, fl);
    if (r && e != EINPROGRESS) { SETERR(wsa_err(e)); RET(c, 0); return; }
    sop* p = calloc(1, sizeof *p);
    p->kind = OP_CONNECT;
    p->ov = ov;
    p->thr = k32_self();
    if (ARG(c, 3) && (uint32_t)ARG(c, 4)) { p->iov[0].iov_base = (void*)ARG(c, 3); p->iov[0].iov_len = (uint32_t)ARG(c, 4); p->niov = 1; }
    pthread_mutex_lock(&smx);
    sock* k = sget(c->rcx);
    uint32_t bytes = 0;
    e = try_op(k, p, &bytes);
    if (e == EAGAIN) {
        *(uint64_t*)ov = 0x103;
        sop** q = &k->ops;
        while (*q) q = &(*q)->next;
        *q = p;
        interest(k);
        pthread_mutex_unlock(&smx);
        SETERR(997);
        RET(c, 0);
        return;
    }
    if (e) { pthread_mutex_unlock(&smx); free(p); SETERR(wsa_err(e)); RET(c, 0); return; }
    if (ARG(c, 5)) *(uint32_t*)ARG(c, 5) = bytes;
    complete(k, p, bytes, 0);
    pthread_mutex_unlock(&smx);
    RET(c, 1);
}
static void h_DisconnectEx(y0_ctx* c) {
    uint64_t ov = c->rdx;
    uint32_t flags = (uint32_t)c->r8;
    sock* k0 = sget(c->rcx);
    if (!k0) { SETERR(10038); RET(c, 0); return; }
    if (shutdown(k0->fd, SHUT_RDWR) && errno != ENOTCONN) { SETERR(wsa_err(errno)); RET(c, 0); return; }
    if (flags & 2) {
        int type = 0, fam = 0;
        socklen_t tl = sizeof type;
        getsockopt(k0->fd, SOL_SOCKET, SO_TYPE, &type, &tl);
        struct sockaddr_storage la;
        socklen_t lal = sizeof la;
        getsockname(k0->fd, (struct sockaddr*)&la, &lal);
        fam = la.ss_family ? la.ss_family : AF_INET;
        int n = socket(fam, type, 0);
        if (n >= 0) {
            int one = 1;
            setsockopt(n, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
            dup2(n, k0->fd);
            close(n);
            fcntl(k0->fd, F_SETFD, FD_CLOEXEC);
        }
    }
    if (ov) {
        sop* p = calloc(1, sizeof *p);
        p->kind = OP_DISCONNECT;
        p->ov = ov;
        pthread_mutex_lock(&smx);
        complete(k0, p, 0, 0);
        pthread_mutex_unlock(&smx);
    }
    RET(c, 1);
}
static void h_WSAGetOverlappedResult(y0_ctx* c) {
    uint64_t ov = c->rdx;
    if (!sget(c->rcx)) { SETERR(10038); RET(c, 0); return; }
    if (!ov) { SETERR(10014); RET(c, 0); return; }
    uint32_t st = (uint32_t)*(volatile uint64_t*)ov;
    if (st == 0x103 && c->r9) {
        uint64_t ev = *(uint64_t*)(ov + 24) & ~1ull;
        if (ev) k32_wait(1, &ev, 0, 0xffffffffu, 0);
        while ((st = (uint32_t)*(volatile uint64_t*)ov) == 0x103) usleep(1000);
    }
    if (c->r8) *(uint32_t*)c->r8 = (uint32_t)*(uint64_t*)(ov + 8);
    if (ARG(c, 4)) *(uint32_t*)ARG(c, 4) = 0;
    if (st == 0x103) { SETERR(996); RET(c, 0); return; }
    if (st) { SETERR(status_wsa(st)); RET(c, 0); return; }
    RET(c, 1);
}
static int guid_eq(const uint8_t* g, uint32_t d1, uint16_t d2, uint16_t d3, uint64_t d4) {
    uint8_t t[8];
    for (int i = 0; i < 8; i++) t[i] = (uint8_t)(d4 >> (56 - 8 * i));
    return *(const uint32_t*)g == d1 && *(const uint16_t*)(g + 4) == d2 && *(const uint16_t*)(g + 6) == d3 && !memcmp(g + 8, t, 8);
}
static void h_WSAIoctl(y0_ctx* c) {
    uint32_t code = (uint32_t)c->rdx;
    const uint8_t* in = (const uint8_t*)c->r8;
    uint32_t inl = (uint32_t)c->r9;
    uint8_t* out = (uint8_t*)ARG(c, 4);
    uint32_t outl = (uint32_t)ARG(c, 5);
    uint32_t* done = (uint32_t*)ARG(c, 6);
    if (!sget(c->rcx)) { SETERR(10038); RET(c, SOCKET_ERROR); return; }
    if (code == 0xC8000006u) {
        if (!in || inl < 16 || !out || outl < 8) { SETERR(10014); RET(c, SOCKET_ERROR); return; }
        static uint64_t fn[4];
        int which = guid_eq(in, 0xb5367df1, 0xcbac, 0x11cf, 0x95ca00805f48a192ull) ? 0 : guid_eq(in, 0xb5367df2, 0xcbac, 0x11cf, 0x95ca00805f48a192ull) ? 1
                  : guid_eq(in, 0x25a207b9, 0xddf3, 0x4660, 0x8ee976e58c74063eull) ? 2 : guid_eq(in, 0x7fda2e11, 0x8630, 0x436f, 0xa031f536a6eec157ull) ? 3 : -1;
        if (which < 0) {
            fprintf(stderr, "[y0 ws2] WSAIoctl: extension function %08x-%04x-%04x is not provided\n", *(const uint32_t*)in, *(const uint16_t*)(in + 4), *(const uint16_t*)(in + 6));
            SETERR(10022);
            RET(c, SOCKET_ERROR);
            return;
        }
        if (!fn[which]) {
            static const char* names[4] = { "AcceptEx", "GetAcceptExSockaddrs", "ConnectEx", "DisconnectEx" };
            static const y0_hostfn fns[4] = { h_AcceptEx, h_GetAcceptExSockaddrs, h_ConnectEx, h_DisconnectEx };
            fn[which] = y0_thunk_new("mswsock", names[which], fns[which]);
        }
        memcpy(out, &fn[which], 8);
        if (done) *done = 8;
        RET(c, 0);
        return;
    }
    if (code == 0x9800000Cu || code == 0x9800000Fu || code == 0x98000004u) {
        if (done) *done = 0;
        RET(c, 0);
        return;
    }
    if (code == 0x4004667fu) {
        int n = 0;
        if (!out || outl < 4) { SETERR(10014); RET(c, SOCKET_ERROR); return; }
        if (ioctl(sfd(c->rcx), FIONREAD, &n)) { RET(c, fail(errno)); return; }
        memcpy(out, &n, 4);
        if (done) *done = 4;
        RET(c, 0);
        return;
    }
    if (code == 0x8004667eu) {
        if (!in || inl < 4) { SETERR(10014); RET(c, SOCKET_ERROR); return; }
        y0_ctx t = *c;
        t.rdx = code;
        t.r8 = (uint64_t)in;
        h_ioctlsocket(&t);
        if (done) *done = 0;
        RET(c, t.rax);
        return;
    }
    fprintf(stderr, "[y0 ws2] WSAIoctl code %08x is not provided\n", code);
    SETERR(10045);
    RET(c, SOCKET_ERROR);
}
static void sel_common(y0_ctx* c, uint64_t ev, uint64_t hwnd, uint32_t msg, uint32_t mask) {
    sock* k0 = sget(c->rcx);
    if (!k0) { SETERR(10038); RET(c, SOCKET_ERROR); return; }
    if (ev && !k32_hget_type(ev, H_EVENT)) { SETERR(6); RET(c, SOCKET_ERROR); return; }
    int fl = fcntl(k0->fd, F_GETFL);
    fcntl(k0->fd, F_SETFL, fl | O_NONBLOCK);
    sock_nb[k0->fd] = 1;
    poller_start();
    pthread_mutex_lock(&smx);
    sock* k = sget(c->rcx);
    k->sel_mask = mask;
    k->armed = mask;
    k->recorded = 0;
    k->closed_sent = 0;
    k->sel_event = mask ? ev : 0;
    k->hwnd = mask ? hwnd : 0;
    k->wmsg = msg;
    memset(k->errs, 0, sizeof k->errs);
    struct sockaddr_storage pa;
    socklen_t pl = sizeof pa;
    int type = 0;
    socklen_t tl = sizeof type;
    getsockopt(k->fd, SOL_SOCKET, SO_TYPE, &type, &tl);
    if (type == SOCK_STREAM && getpeername(k->fd, (struct sockaddr*)&pa, &pl)) k->armed &= ~2u;
    interest(k);
    pthread_mutex_unlock(&smx);
    RET(c, 0);
}
static void h_WSAEventSelect(y0_ctx* c) { sel_common(c, c->rdx, 0, 0, (uint32_t)c->r8 & 0x3ff); }
static void h_WSAAsyncSelect(y0_ctx* c) { sel_common(c, 0, c->rdx, (uint32_t)c->r8, (uint32_t)c->r9 & 0x3ff); }
static void h_WSAEnumNetworkEvents(y0_ctx* c) {
    uint8_t* out = (uint8_t*)c->r8;
    if (!sget(c->rcx)) { SETERR(10038); RET(c, SOCKET_ERROR); return; }
    if (!out) { SETERR(10014); RET(c, SOCKET_ERROR); return; }
    if (c->rdx && !k32_hget_type(c->rdx, H_EVENT)) { SETERR(6); RET(c, SOCKET_ERROR); return; }
    pthread_mutex_lock(&smx);
    sock* k = sget(c->rcx);
    uint32_t r = k->recorded;
    memcpy(out, &r, 4);
    for (int i = 0; i < 10; i++) { int32_t e = (r >> i & 1) ? k->errs[i] : 0; memcpy(out + 4 + 4 * i, &e, 4); }
    k->recorded = 0;
    pthread_mutex_unlock(&smx);
    if (c->rdx) {
        pthread_mutex_lock(&k32_dlk);
        hobj* e = k32_hget(c->rdx);
        if (e) e->signaled = 0;
        pthread_mutex_unlock(&k32_dlk);
    }
    RET(c, 0);
}
static void h_WSASendDisconnect(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    RET(c, shutdown(fd, SHUT_WR) ? fail(errno) : 0);
}
static void h_WSARecvDisconnect(y0_ctx* c) {
    FD_OR_FAIL(c->rcx, fd);
    RET(c, shutdown(fd, SHUT_RD) ? fail(errno) : 0);
}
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
    if (level == 0xffff && (opt == (int)~4u || opt == (int)~0x80u || opt == 0x700b || opt == 0x7010)) return 0;
    if (level == 0xffff && (opt == 0x1005 || opt == 0x1006)) *mo = opt == 0x1005 ? SO_SNDTIMEO : SO_RCVTIMEO;
    if (level == IPPROTO_IP) {
        if (opt == 14) *mo = IP_DONTFRAG;
        else if (opt == 19) *mo = IP_PKTINFO;
        else if (opt == 21) *mo = IP_RECVTTL;
        else if (opt == 22 || opt == 31) return 0;
    }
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

static int poll_retry(struct pollfd* p, nfds_t n, int ms) {
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (;;) {
        int r = poll(p, n, ms);
        if (r >= 0 || errno != EINTR) return r;
        if (ms > 0) {
            clock_gettime(CLOCK_MONOTONIC, &t1);
            long el = (t1.tv_sec - t0.tv_sec) * 1000 + (t1.tv_nsec - t0.tv_nsec) / 1000000;
            if (el >= ms) return 0;
            ms -= (int)el;
            t0 = t1;
        }
    }
}
static void h_select(y0_ctx* c) {
    uint8_t* sets[3] = { (uint8_t*)c->rdx, (uint8_t*)c->r8, (uint8_t*)c->r9 };
    const int32_t* tv = (const int32_t*)ARG(c, 4);
    struct pollfd p[192];
    int np = 0, nu = 0, which[192], idx[192], slot[192];
    for (int s = 0; s < 3; s++) {
        if (!sets[s]) continue;
        uint32_t n = *(uint32_t*)sets[s];
        if (n > 64) n = 64;
        for (uint32_t i = 0; i < n; i++) {
            int fd = sfd(*(uint64_t*)(sets[s] + 8 + 8 * i));
            if (fd < 0) { SETERR(10038); RET(c, SOCKET_ERROR); return; }
            which[np] = s;
            idx[np] = (int)i;
            slot[np] = -1;
            for (int k = 0; k < nu; k++) if (p[k].fd == fd) slot[np] = k;
            if (slot[np] < 0) { slot[np] = nu; p[nu].fd = fd; p[nu].events = 0; p[nu].revents = 0; nu++; }
            p[slot[np]].events |= (short)(s == 0 ? POLLIN : s == 1 ? POLLOUT : POLLPRI);
            np++;
        }
    }
    if (!np) { SETERR(10022); RET(c, SOCKET_ERROR); return; }
    int ms = tv ? tv[0] * 1000 + tv[1] / 1000 : -1;
    int r = poll_retry(p, (nfds_t)nu, ms);
    if (r < 0) { RET(c, fail(errno)); return; }
    uint64_t keep[3][64];
    uint32_t kn[3] = { 0, 0, 0 };
    int total = 0;
    for (int i = 0; i < np; i++) {
        short ev = p[slot[i]].revents;
        int s = which[i], hit;
        if (s == 0) hit = (ev & (POLLIN | POLLHUP | POLLERR)) != 0;
        else if (s == 1) {
            hit = (ev & POLLOUT) != 0;
            if (ev & (POLLERR | POLLHUP)) { int e = 0; socklen_t el = sizeof e; getsockopt(p[slot[i]].fd, SOL_SOCKET, SO_ERROR, &e, &el); hit = !e; }
        } else {
            hit = (ev & POLLPRI) != 0;
            if (ev & (POLLERR | POLLHUP)) { int e = 0; socklen_t el = sizeof e; getsockopt(p[slot[i]].fd, SOL_SOCKET, SO_ERROR, &e, &el); if (e) hit = 1; }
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
    int r = poll_retry(p, n, (int)c->r8);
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
static void h_WSACreateEvent(y0_ctx* c) {
    uint64_t h = k32_handle_new(H_EVENT);
    k32_hget(h)->manual = 1;
    RET(c, h);
}
static void h_WSACloseEvent(y0_ctx* c) { RET(c, k32_close(c->rcx)); }
y0_hostfn y0_host_impl(const char* dll, const char* name);
static void h_WSASetEvent(y0_ctx* c) { y0_host_impl("kernel32", "SetEvent")(c); }
static void h_WSAResetEvent(y0_ctx* c) { y0_host_impl("kernel32", "ResetEvent")(c); }
static void h_WSAWaitForMultipleEvents(y0_ctx* c) {
    RET(c, k32_wait((int)(uint32_t)c->rcx, (const uint64_t*)c->rdx, (int)(uint32_t)c->r8, (uint32_t)c->r9, (int)(uint32_t)ARG(c, 4)));
}

static const struct { uint16_t port; uint8_t udp; const char* name; } win_services[] = {
    { 7, 3, "echo" }, { 9, 3, "discard" }, { 13, 3, "daytime" }, { 17, 3, "qotd" }, { 19, 3, "chargen" }, { 20, 1, "ftp-data" },
    { 21, 1, "ftp" }, { 22, 1, "ssh" }, { 23, 1, "telnet" }, { 25, 1, "smtp" }, { 37, 3, "time" }, { 53, 3, "domain" },
    { 67, 2, "bootps" }, { 68, 2, "bootpc" }, { 69, 2, "tftp" }, { 70, 1, "gopher" }, { 79, 1, "finger" }, { 80, 1, "http" },
    { 88, 3, "kerberos" }, { 110, 1, "pop3" }, { 111, 3, "sunrpc" }, { 119, 1, "nntp" }, { 123, 2, "ntp" }, { 135, 3, "epmap" },
    { 137, 3, "netbios-ns" }, { 138, 2, "netbios-dgm" }, { 139, 1, "netbios-ssn" }, { 143, 1, "imap" }, { 161, 2, "snmp" },
    { 162, 2, "snmptrap" }, { 179, 1, "bgp" }, { 194, 1, "irc" }, { 389, 3, "ldap" }, { 443, 3, "https" }, { 445, 3, "microsoft-ds" },
};
static int sockaddr_ok(const uint8_t* sa, int len) {
    if (!sa || len < 2) return 0;
    uint16_t f = *(const uint16_t*)sa;
    return (f == 2 && len >= 16) || (f == 23 && len >= 28);
}
static int name_info(y0_ctx* c, char* host, uint32_t hl, char* serv, uint32_t svl) {
    const uint8_t* sa = (const uint8_t*)c->rcx;
    int len = (int)(int32_t)c->rdx;
    uint32_t fl = (uint32_t)ARG(c, 6);
    if (!sockaddr_ok(sa, len)) return 10014;
    if ((!host || !hl) && (!serv || !svl)) return 11001;
    struct sockaddr_storage ss;
    socklen_t sl = addr_in(sa, len, &ss);
    if (host && hl) {
        int e = getnameinfo((struct sockaddr*)&ss, sl, host, hl, NULL, 0, (int)(fl & 7) | NI_NUMERICSCOPE);
        if (e == EAI_OVERFLOW) return 122;
        if (e) return gai_err(e);
    }
    if (serv && svl) {
        uint16_t port = ntohs(*(const uint16_t*)(sa + 2));
        const char* nm = NULL;
        for (size_t i = 0; !(fl & 8) && i < sizeof win_services / sizeof *win_services; i++)
            if (win_services[i].port == port && (win_services[i].udp & ((fl & 16) ? 2 : 1))) nm = win_services[i].name;
        char b[16];
        if (!nm) { snprintf(b, sizeof b, "%u", port); nm = b; }
        if (strlen(nm) + 1 > svl) return 122;
        strcpy(serv, nm);
    }
    return 0;
}
static void h_getnameinfo(y0_ctx* c) {
    int e = name_info(c, (char*)c->r8, (uint32_t)c->r9, (char*)ARG(c, 4), (uint32_t)ARG(c, 5));
    SETERR(e);
    RET(c, (uint32_t)e);
}
static void h_GetNameInfoW(y0_ctx* c) {
    char h[1025], s[64];
    uint16_t* wh = (uint16_t*)c->r8;
    uint16_t* ws = (uint16_t*)ARG(c, 4);
    uint32_t hl = (uint32_t)c->r9, sl = (uint32_t)ARG(c, 5);
    int e = name_info(c, wh && hl ? h : NULL, hl > sizeof h ? sizeof h : hl, ws && sl ? s : NULL, sl > sizeof s ? sizeof s : sl);
    if (!e && wh && hl) k32_u2w(h, wh, hl);
    if (!e && ws && sl) k32_u2w(s, ws, sl);
    SETERR(e);
    RET(c, (uint32_t)e);
}
static int addr_to_string(const uint8_t* sa, int len, char* out) {
    uint16_t f = *(const uint16_t*)sa, port = ntohs(*(const uint16_t*)(sa + 2));
    char ip[64];
    if (f == 2) {
        inet_ntop(AF_INET, sa + 4, ip, sizeof ip);
        return port ? sprintf(out, "%s:%u", ip, port) : sprintf(out, "%s", ip);
    }
    inet_ntop(AF_INET6, sa + 8, ip, sizeof ip);
    uint32_t scope = *(const uint32_t*)(sa + 24);
    char sc[16] = "";
    if (scope) snprintf(sc, sizeof sc, "%%%u", scope);
    return port ? sprintf(out, "[%s%s]:%u", ip, sc, port) : sprintf(out, "%s%s", ip, sc);
}
static void wsa_a2s(y0_ctx* c, int wide) {
    const uint8_t* sa = (const uint8_t*)c->rcx;
    uint32_t* cap = (uint32_t*)ARG(c, 4);
    if (!sockaddr_ok(sa, (int)(uint32_t)c->rdx) || !cap) { SETERR(10014); RET(c, SOCKET_ERROR); return; }
    char s[128];
    uint32_t n = (uint32_t)addr_to_string(sa, (int)(uint32_t)c->rdx, s) + 1;
    if (!c->r9 || *cap < n) { *cap = n; SETERR(10014); RET(c, SOCKET_ERROR); return; }
    if (wide) k32_u2w(s, (uint16_t*)c->r9, n);
    else memcpy((void*)c->r9, s, n);
    *cap = n;
    RET(c, 0);
}
static void h_WSAAddressToStringA(y0_ctx* c) { wsa_a2s(c, 0); }
static void h_WSAAddressToStringW(y0_ctx* c) { wsa_a2s(c, 1); }
static void wsa_s2a(y0_ctx* c, const char* s) {
    int af = (int)(int32_t)c->rdx;
    uint8_t* out = (uint8_t*)c->r9;
    int32_t* len = (int32_t*)ARG(c, 4);
    if (!s || !len || (af != 2 && af != 23)) { SETERR(10022); RET(c, SOCKET_ERROR); return; }
    int need = af == 2 ? 16 : 28;
    if (*len < need) { *len = need; SETERR(10014); RET(c, SOCKET_ERROR); return; }
    uint8_t a[28] = { 0 };
    char b[128];
    snprintf(b, sizeof b, "%s", s);
    unsigned long port = 0;
    int ok;
    if (af == 2) {
        char* colon = strchr(b, ':');
        if (colon) { *colon = 0; port = strtoul(colon + 1, NULL, 10); }
        struct in_addr ia;
        ok = inet_aton(b, &ia) && port < 65536;
        memcpy(a + 4, &ia, 4);
    } else {
        char* h = b;
        if (*h == '[') {
            char* e = strchr(h, ']');
            if (!e) { SETERR(10022); RET(c, SOCKET_ERROR); return; }
            *e = 0;
            if (e[1] == ':') port = strtoul(e + 2, NULL, 10);
            h++;
        }
        char* pct = strchr(h, '%');
        uint32_t scope = 0;
        if (pct) { *pct = 0; scope = (uint32_t)strtoul(pct + 1, NULL, 10); }
        ok = inet_pton(AF_INET6, h, a + 8) == 1 && port < 65536;
        memcpy(a + 24, &scope, 4);
    }
    if (!ok) { SETERR(10022); RET(c, SOCKET_ERROR); return; }
    *(uint16_t*)a = (uint16_t)af;
    *(uint16_t*)(a + 2) = htons((uint16_t)port);
    memcpy(out, a, (size_t)need);
    *len = need;
    RET(c, 0);
}
static void h_WSAStringToAddressA(y0_ctx* c) { wsa_s2a(c, (const char*)c->rcx); }
static void h_WSAStringToAddressW(y0_ctx* c) {
    char s[128];
    if (c->rcx) k32_w2u((const uint16_t*)c->rcx, s, sizeof s);
    wsa_s2a(c, c->rcx ? s : NULL);
}
static void h_WSASendTo(y0_ctx* c) { sock_io(c, 1, (uint32_t*)c->r9, NULL, (uint32_t)ARG(c, 4), (const uint8_t*)ARG(c, 5), (int)(int32_t)ARG(c, 6), NULL, NULL, ARG(c, 7), ARG(c, 8)); }
static void h_WSARecvFrom(y0_ctx* c) {
    uint32_t* fl = (uint32_t*)ARG(c, 4);
    sock_io(c, 0, (uint32_t*)c->r9, fl, fl ? *fl : 0, NULL, 0, (uint8_t*)ARG(c, 5), (int32_t*)ARG(c, 6), ARG(c, 7), ARG(c, 8));
}

typedef struct { char name[IFNAMSIZ]; uint32_t index, flags, mtu, type; uint64_t speed; uint8_t mac[8]; uint32_t maclen; struct sockaddr_storage addr[16], mask[16]; int naddr; uint32_t gw; } nic;
static int nic_list(nic* out, int cap) {
    struct ifaddrs* ifs;
    if (getifaddrs(&ifs)) return 0;
    int n = 0;
    for (struct ifaddrs* i = ifs; i; i = i->ifa_next) {
        if (!i->ifa_addr || i->ifa_addr->sa_family != AF_LINK || n >= cap) continue;
        nic* d = &out[n++];
        memset(d, 0, sizeof *d);
        snprintf(d->name, sizeof d->name, "%s", i->ifa_name);
        d->index = if_nametoindex(i->ifa_name);
        d->flags = i->ifa_flags;
        const struct sockaddr_dl* dl = (const struct sockaddr_dl*)i->ifa_addr;
        d->maclen = dl->sdl_alen <= 8 ? dl->sdl_alen : 0;
        memcpy(d->mac, LLADDR(dl), d->maclen);
        if (i->ifa_data) {
            const struct if_data* id = i->ifa_data;
            d->mtu = id->ifi_mtu;
            d->type = id->ifi_type;
            d->speed = id->ifi_baudrate;
        }
    }
    for (struct ifaddrs* i = ifs; i; i = i->ifa_next) {
        if (!i->ifa_addr || (i->ifa_addr->sa_family != AF_INET && i->ifa_addr->sa_family != AF_INET6)) continue;
        for (int k = 0; k < n; k++) {
            nic* d = &out[k];
            if (strcmp(d->name, i->ifa_name) || d->naddr >= 16) continue;
            if (d->type == 24 && i->ifa_addr->sa_family == AF_INET6 && IN6_IS_ADDR_LINKLOCAL(&((struct sockaddr_in6*)i->ifa_addr)->sin6_addr)) continue;
            memcpy(&d->addr[d->naddr], i->ifa_addr, i->ifa_addr->sa_len);
            if (i->ifa_netmask) memcpy(&d->mask[d->naddr], i->ifa_netmask, i->ifa_netmask->sa_len);
            d->mask[d->naddr].ss_family = i->ifa_addr->sa_family;
            d->naddr++;
        }
    }
    freeifaddrs(ifs);
    for (int k = 0; k < n; k++)
        for (int a = 1; a < out[k].naddr; a++)
            for (int b = a; b > 0 && out[k].addr[b].ss_family == AF_INET6 && out[k].addr[b - 1].ss_family == AF_INET; b--) {
                struct sockaddr_storage t = out[k].addr[b], m = out[k].mask[b];
                out[k].addr[b] = out[k].addr[b - 1]; out[k].mask[b] = out[k].mask[b - 1];
                out[k].addr[b - 1] = t; out[k].mask[b - 1] = m;
            }
    for (int k = 0; k + 1 < n; k++)
        if (out[k].type == 24) { nic t = out[k]; memmove(&out[k], &out[k + 1], sizeof *out * (size_t)(n - k - 1)); out[n - 1] = t; break; }
    int mib[6] = { CTL_NET, PF_ROUTE, 0, AF_INET, NET_RT_FLAGS, RTF_GATEWAY };
    size_t sz = 0;
    if (!sysctl(mib, 6, NULL, &sz, NULL, 0) && sz) {
        char* buf = malloc(sz);
        if (!sysctl(mib, 6, buf, &sz, NULL, 0))
            for (char* p = buf; p < buf + sz; p += ((struct rt_msghdr*)p)->rtm_msglen) {
                struct rt_msghdr* rt = (struct rt_msghdr*)p;
                struct sockaddr* sa = (struct sockaddr*)(rt + 1);
                if (!(rt->rtm_addrs & RTA_DST) || !(rt->rtm_addrs & RTA_GATEWAY) || sa->sa_family != AF_INET || ((struct sockaddr_in*)sa)->sin_addr.s_addr) continue;
                struct sockaddr* g = (struct sockaddr*)((char*)sa + (sa->sa_len ? (sa->sa_len + 3) / 4 * 4 : 4));
                if (g->sa_family != AF_INET) continue;
                for (int k = 0; k < n; k++)
                    if (out[k].index == rt->rtm_index && !out[k].gw) out[k].gw = ((struct sockaddr_in*)g)->sin_addr.s_addr;
            }
        free(buf);
    }
    return n;
}
static int nic_dns(struct sockaddr_storage* out, int cap) {
    FILE* f = fopen("/etc/resolv.conf", "r");
    if (!f) return 0;
    char line[256], ip[128];
    int n = 0;
    while (n < cap && fgets(line, sizeof line, f)) {
        if (sscanf(line, "nameserver %127s", ip) != 1) continue;
        char* pct = strchr(ip, '%');
        if (pct) *pct = 0;
        memset(&out[n], 0, sizeof out[n]);
        struct sockaddr_in* a4 = (struct sockaddr_in*)&out[n];
        struct sockaddr_in6* a6 = (struct sockaddr_in6*)&out[n];
        if (inet_pton(AF_INET, ip, &a4->sin_addr) == 1) { a4->sin_family = AF_INET; a4->sin_len = sizeof *a4; n++; }
        else if (inet_pton(AF_INET6, ip, &a6->sin6_addr) == 1) { a6->sin6_family = AF_INET6; a6->sin6_len = sizeof *a6; n++; }
    }
    fclose(f);
    return n;
}
static int mask_bits(const struct sockaddr_storage* m) {
    const uint8_t* b = m->ss_family == AF_INET ? (const uint8_t*)&((const struct sockaddr_in*)m)->sin_addr : (const uint8_t*)&((const struct sockaddr_in6*)m)->sin6_addr;
    int n = m->ss_family == AF_INET ? 4 : 16, bits = 0;
    for (int i = 0; i < n; i++) for (int k = 7; k >= 0 && (b[i] >> k & 1); k--) bits++;
    return bits;
}
typedef struct { uint8_t* base; size_t off, cap; } bump;
static uint8_t* bump_take(bump* b, size_t n) {
    b->off = (b->off + 7) & ~(size_t)7;
    uint8_t* p = b->base && b->off + n <= b->cap ? b->base + b->off : NULL;
    b->off += n;
    if (p) memset(p, 0, n);
    return p;
}
static uint64_t put_sockaddr(bump* b, uint8_t* sock_address, const struct sockaddr_storage* ss) {
    int32_t wl = ss->ss_family == AF_INET ? 16 : 28;
    uint8_t* sa = bump_take(b, (size_t)wl);
    if (sa) { int32_t l = wl; addr_out(ss, ss->ss_len ? ss->ss_len : (socklen_t)wl, sa, &l); }
    if (sock_address) { *(uint64_t*)sock_address = (uint64_t)sa; *(int32_t*)(sock_address + 8) = wl; }
    return (uint64_t)sa;
}
static uint8_t* put_wstr(bump* b, const char* s) {
    size_t n = strlen(s) + 1;
    uint8_t* p = bump_take(b, n * 2);
    if (p) k32_u2w(s, (uint16_t*)p, n);
    return p;
}
static void nic_guid(const nic* d, char* out) {
    uint32_t h = 2166136261u;
    for (const char* p = d->name; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
    snprintf(out, 40, "{%08X-%04X-%04X-%04X-%012llX}", h, (h >> 7) & 0xffff, 0x4000 | (h & 0xfff), 0x8000 | (d->index & 0x3fff), (unsigned long long)(h * 0x9E3779B97F4A7C15ull) & 0xffffffffffffull);
}
static size_t build_gaa(uint8_t* out, size_t cap, uint32_t fam, uint32_t fl) {
    nic* ns = calloc(64, sizeof *ns);
    int n = nic_list(ns, 64);
    struct sockaddr_storage dns[8];
    int ndns = nic_dns(dns, 8);
    bump b = { out, 0, cap };
    uint8_t** link = NULL;
    for (int k = 0; k < n; k++) {
        nic* d = &ns[k];
        uint8_t* a = bump_take(&b, 448);
        if (link && *link == NULL && a) *link = a;
        if (a) { *(uint32_t*)a = 448; *(uint32_t*)(a + 4) = d->index; }
        if (a) link = (uint8_t**)(a + 8);
        char guid[40];
        nic_guid(d, guid);
        uint8_t* an = bump_take(&b, strlen(guid) + 1);
        if (an) strcpy((char*)an, guid);
        int has4 = 0, has6 = 0;
        uint8_t** ul = a ? (uint8_t**)(a + 24) : NULL;
        for (int i = 0; i < d->naddr; i++) {
            int f = d->addr[i].ss_family;
            has4 |= f == AF_INET;
            has6 |= f == AF_INET6;
            if ((fl & 1) || (fam == 2 && f != AF_INET) || (fam == 23 && f != AF_INET6)) continue;
            uint8_t* u = bump_take(&b, 64);
            if (u) {
                *(uint32_t*)u = 64;
                int loop = d->type == 24, ll = f == AF_INET6 && IN6_IS_ADDR_LINKLOCAL(&((struct sockaddr_in6*)&d->addr[i])->sin6_addr);
                *(uint32_t*)(u + 4) = loop ? 0 : 1;
                *(uint32_t*)(u + 32) = loop ? 2 : f == AF_INET ? 3 : ll ? 2 : 4;
                *(uint32_t*)(u + 36) = loop ? 2 : f == AF_INET ? 3 : ll ? 4 : 5;
                *(uint32_t*)(u + 40) = 4;
                *(uint32_t*)(u + 44) = 0xffffffffu;
                *(uint32_t*)(u + 48) = 0xffffffffu;
                *(uint32_t*)(u + 52) = 0xffffffffu;
                u[56] = (uint8_t)mask_bits(&d->mask[i]);
                *ul = u;
                ul = (uint8_t**)(u + 8);
            }
            put_sockaddr(&b, u ? u + 16 : NULL, &d->addr[i]);
        }
        if (!(fl & 8) && d->type != 24 && (d->flags & IFF_UP) && d->gw) {
            uint8_t** dl = a ? (uint8_t**)(a + 48) : NULL;
            for (int i = 0; i < ndns; i++) {
                if ((fam == 2 && dns[i].ss_family != AF_INET) || (fam == 23 && dns[i].ss_family != AF_INET6)) continue;
                uint8_t* e = bump_take(&b, 32);
                if (e) { *(uint32_t*)e = 32; *dl = e; dl = (uint8_t**)(e + 8); }
                put_sockaddr(&b, e ? e + 16 : NULL, &dns[i]);
            }
        }
        if (fl & 0x10) {
            uint8_t** pl = a ? (uint8_t**)(a + 176) : NULL;
            for (int i = 0; i < d->naddr; i++) {
                int f = d->addr[i].ss_family;
                if ((fam == 2 && f != AF_INET) || (fam == 23 && f != AF_INET6)) continue;
                struct sockaddr_storage net = d->addr[i];
                uint8_t* nb = f == AF_INET ? (uint8_t*)&((struct sockaddr_in*)&net)->sin_addr : (uint8_t*)&((struct sockaddr_in6*)&net)->sin6_addr;
                const uint8_t* mb = f == AF_INET ? (const uint8_t*)&((struct sockaddr_in*)&d->mask[i])->sin_addr : (const uint8_t*)&((struct sockaddr_in6*)&d->mask[i])->sin6_addr;
                for (int j = 0; j < (f == AF_INET ? 4 : 16); j++) nb[j] &= mb[j];
                if (f == AF_INET6) ((struct sockaddr_in6*)&net)->sin6_scope_id = 0;
                uint8_t* p = bump_take(&b, 40);
                if (p) { *(uint32_t*)p = 40; *(uint32_t*)(p + 32) = (uint32_t)mask_bits(&d->mask[i]); *pl = p; pl = (uint8_t**)(p + 8); }
                put_sockaddr(&b, p ? p + 16 : NULL, &net);
            }
        }
        if ((fl & 0x80) && d->gw && fam != 23) {
            uint8_t* g = bump_take(&b, 32);
            struct sockaddr_storage gs = { 0 };
            ((struct sockaddr_in*)&gs)->sin_family = AF_INET;
            ((struct sockaddr_in*)&gs)->sin_len = sizeof(struct sockaddr_in);
            ((struct sockaddr_in*)&gs)->sin_addr.s_addr = d->gw;
            if (g) { *(uint32_t*)g = 32; *(uint64_t*)(a + 208) = (uint64_t)g; }
            put_sockaddr(&b, g ? g + 16 : NULL, &gs);
        }
        uint8_t* suffix = put_wstr(&b, "");
        uint8_t* desc = put_wstr(&b, d->name);
        uint8_t* friendly = (fl & 0x20) ? put_wstr(&b, "") : put_wstr(&b, d->name);
        if (!a) continue;
        *(uint64_t*)(a + 16) = (uint64_t)an;
        *(uint64_t*)(a + 56) = (uint64_t)suffix;
        *(uint64_t*)(a + 64) = (uint64_t)desc;
        *(uint64_t*)(a + 72) = (uint64_t)friendly;
        memcpy(a + 80, d->mac, d->maclen);
        *(uint32_t*)(a + 88) = d->maclen;
        *(uint32_t*)(a + 92) = (has4 ? 0x80 : 0) | (has6 ? 0x100 : 0) | (d->type == 24 ? 0 : 1 | 4);
        *(uint32_t*)(a + 96) = d->type == 24 ? 0xffffffffu : d->mtu;
        *(uint32_t*)(a + 100) = d->type ? d->type : 1;
        *(uint32_t*)(a + 104) = (d->flags & IFF_UP) && (d->flags & IFF_RUNNING) ? 1 : 2;
        *(uint32_t*)(a + 108) = has6 ? d->index : 0;
        for (int z = 1; z < 15; z++) *(uint32_t*)(a + 112 + 4 * z) = z <= 2 ? d->index : 1;
        *(uint64_t*)(a + 184) = d->speed;
        *(uint64_t*)(a + 192) = d->speed;
        *(uint32_t*)(a + 216) = d->type == 24 ? 75 : 25;
        *(uint32_t*)(a + 220) = d->type == 24 ? 75 : 25;
        *(uint64_t*)(a + 224) = (uint64_t)(d->type ? d->type : 1) << 48 | (uint64_t)d->index << 24;
        *(uint32_t*)(a + 248) = 1;
        *(uint32_t*)(a + 268) = 1;
    }
    free(ns);
    return b.off;
}
static void h_GetAdaptersAddresses(y0_ctx* c) {
    uint32_t fam = (uint32_t)c->rcx, fl = (uint32_t)c->rdx;
    uint32_t* cap = (uint32_t*)ARG(c, 4);
    if ((fam != 0 && fam != 2 && fam != 23) || !cap) { RET(c, 87); return; }
    size_t need = build_gaa(NULL, 0, fam, fl);
    if (!need) { RET(c, 232); return; }
    if (!ARG(c, 3) || *cap < need) { *cap = (uint32_t)build_gaa(NULL, 0, 0, 0x90); RET(c, 111); return; }
    build_gaa((uint8_t*)ARG(c, 3), *cap, fam, fl);
    RET(c, 0);
}
static void ip_string(uint8_t* ias, uint32_t ip, uint32_t mask) {
    inet_ntop(AF_INET, &ip, (char*)ias + 8, 16);
    inet_ntop(AF_INET, &mask, (char*)ias + 24, 16);
}
static void h_GetAdaptersInfo(y0_ctx* c) {
    uint32_t* cap = (uint32_t*)c->rdx;
    if (!cap) { RET(c, 87); return; }
    nic* ns = calloc(64, sizeof *ns);
    int n = nic_list(ns, 64), m = 0;
    for (int k = 0; k < n; k++) if (ns[k].type != 24) m++;
    if (!m) { free(ns); RET(c, 232); return; }
    if (!c->rcx || *cap < 704u * m) { *cap = 704u * m; free(ns); RET(c, 111); return; }
    uint8_t* out = (uint8_t*)c->rcx;
    memset(out, 0, 704u * m);
    int j = 0;
    for (int k = 0; k < n; k++) {
        nic* d = &ns[k];
        if (d->type == 24) continue;
        uint8_t* a = out + 704 * j;
        if (j + 1 < m) *(uint64_t*)a = (uint64_t)(a + 704);
        *(uint32_t*)(a + 8) = d->index;
        nic_guid(d, (char*)a + 12);
        snprintf((char*)a + 272, 132, "%s", d->name);
        *(uint32_t*)(a + 404) = d->maclen;
        memcpy(a + 408, d->mac, d->maclen);
        *(uint32_t*)(a + 416) = d->index;
        *(uint32_t*)(a + 420) = d->type == 6 ? 6 : d->type == 71 ? 71 : 1;
        *(uint32_t*)(a + 424) = 1;
        uint32_t ip = 0, mask = 0;
        for (int i = 0; i < d->naddr; i++)
            if (d->addr[i].ss_family == AF_INET) { ip = ((struct sockaddr_in*)&d->addr[i])->sin_addr.s_addr; mask = ((struct sockaddr_in*)&d->mask[i])->sin_addr.s_addr; break; }
        ip_string(a + 440, ip, mask);
        ip_string(a + 488, d->gw, 0);
        ip_string(a + 536, 0, 0);
        ip_string(a + 592, 0, 0);
        ip_string(a + 640, 0, 0);
        j++;
    }
    free(ns);
    RET(c, 0);
}
static void h_GetIfEntry(y0_ctx* c) { RET(c, 50); }
static void h_GetNetworkParams(y0_ctx* c) {
    uint32_t* cap = (uint32_t*)c->rdx;
    if (!cap) { RET(c, 87); return; }
    struct sockaddr_storage dns[8];
    int nd = 0, n = nic_dns(dns, 8);
    for (int i = 0; i < n; i++) if (dns[i].ss_family == AF_INET) dns[nd++] = dns[i];
    uint32_t need = 600 + (nd > 1 ? (uint32_t)(nd - 1) * 48 : 0);
    if (!c->rcx || *cap < need) { *cap = need; RET(c, 111); return; }
    uint8_t* f = (uint8_t*)c->rcx;
    memset(f, 0, need);
    char host[256];
    if (k32_getenv("COMPUTERNAME", host, sizeof host) < 0) snprintf(host, sizeof host, "DESKTOP-Y0");
    snprintf((char*)f, 132, "%s", host);
    uint8_t* prev = f + 272;
    for (int i = 0; i < nd; i++) {
        uint8_t* e = i ? f + 600 + 48 * (i - 1) : f + 272;
        if (i) *(uint64_t*)prev = (uint64_t)e;
        ip_string(e, ((struct sockaddr_in*)&dns[i])->sin_addr.s_addr, 0);
        memset(e + 24, 0, 16);
        prev = e;
    }
    *(uint32_t*)(f + 320) = 8;
    *(uint32_t*)(f + 592) = 1;
    RET(c, 0);
}
static void h_if_nametoindex(y0_ctx* c) {
    char guid[40];
    nic* ns = calloc(64, sizeof *ns);
    int n = nic_list(ns, 64);
    uint32_t r = 0;
    for (int k = 0; k < n && !r; k++) { nic_guid(&ns[k], guid); if (!strcasecmp(guid, (const char*)c->rcx) || !strcmp(ns[k].name, (const char*)c->rcx)) r = ns[k].index; }
    free(ns);
    RET(c, r);
}
#define W(n) { "ws2_32", #n, h_##n },
#define O(o, n) { "ws2_32", "#" #o, h_##n },
const y0_export y0_ws2_exports[] = {
    W(WSAStartup) W(WSACleanup) W(WSAGetLastError) W(WSASetLastError) W(socket) W(WSASocketW) W(WSASocketA) W(closesocket) W(bind)
    W(connect) W(WSAConnect) W(listen) W(accept) W(WSAAccept) W(send) W(recv) W(sendto) W(recvfrom) W(WSASend) W(WSARecv) W(shutdown)
    W(ioctlsocket) W(WSAIoctl) W(getsockname) W(getpeername) W(setsockopt) W(getsockopt) W(select) W(__WSAFDIsSet) W(WSAPoll)
    W(getaddrinfo) W(GetAddrInfoW) W(freeaddrinfo) W(FreeAddrInfoW) W(gethostbyname) W(gethostname) W(GetHostNameW) W(inet_pton)
    W(InetPtonW) W(inet_ntop) W(InetNtopW) W(inet_addr) W(inet_ntoa) W(htonl) W(ntohl) W(htons) W(ntohs) W(getservbyname)
    W(gethostbyaddr) W(WSACreateEvent) W(WSACloseEvent) W(WSASetEvent) W(WSAResetEvent) W(WSAWaitForMultipleEvents) W(getnameinfo)
    { "iphlpapi", "GetAdaptersAddresses", h_GetAdaptersAddresses }, { "iphlpapi", "GetAdaptersInfo", h_GetAdaptersInfo },
    { "iphlpapi", "GetIfEntry", h_GetIfEntry }, { "iphlpapi", "GetNetworkParams", h_GetNetworkParams }, { "iphlpapi", "if_nametoindex", h_if_nametoindex },
    W(WSAEventSelect) W(WSAEnumNetworkEvents) W(WSAAsyncSelect) W(WSAGetOverlappedResult) W(WSASendDisconnect) W(WSARecvDisconnect)
    { "mswsock", "AcceptEx", h_AcceptEx }, { "mswsock", "GetAcceptExSockaddrs", h_GetAcceptExSockaddrs }, { "ws2_32", "#101", h_WSAAsyncSelect },
    W(GetNameInfoW) W(WSAAddressToStringA) W(WSAAddressToStringW) W(WSAStringToAddressA) W(WSAStringToAddressW) W(WSASendTo) W(WSARecvFrom)
    O(1, accept) O(2, bind) O(3, closesocket) O(4, connect) O(5, getpeername) O(6, getsockname) O(7, getsockopt) O(8, htonl)
    O(9, htons) O(10, ioctlsocket) O(11, inet_addr) O(12, inet_ntoa) O(13, listen) O(14, ntohl) O(15, ntohs) O(16, recv)
    O(17, recvfrom) O(18, select) O(19, send) O(20, sendto) O(21, setsockopt) O(22, shutdown) O(23, socket) O(51, gethostbyaddr)
    O(52, gethostbyname) O(55, getservbyname) O(57, gethostname) O(111, WSAGetLastError) O(112, WSASetLastError) O(115, WSAStartup)
    O(116, WSACleanup) O(151, __WSAFDIsSet)
};
const size_t y0_ws2_nexports = sizeof y0_ws2_exports / sizeof y0_ws2_exports[0];
