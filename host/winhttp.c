#include "k32.h"
#include <Network/Network.h>
#include <dispatch/dispatch.h>
#include <stdatomic.h>
#include <string.h>
#include <strings.h>
#include <errno.h>

#define ERR_TIMEOUT 12002
#define ERR_INTERNAL 12004
#define ERR_BAD_URL 12005
#define ERR_SCHEME 12006
#define ERR_NAME 12007
#define ERR_OPTION 12009
#define ERR_SHUTDOWN 12012
#define ERR_HANDLE_TYPE 12018
#define ERR_STATE 12019
#define ERR_CONNECT 12029
#define ERR_CONNECTION 12030
#define ERR_HEADER 12150
#define ERR_RESPONSE 12152
#define ERR_REDIRECTS 12156
#define ERR_SECURE 12175
#define ERR_AUTODETECT 12180
#define CB_SENT 0x00400000u
#define CB_HEADERS 0x00020000u
#define CB_DATA 0x00040000u
#define CB_READ 0x00080000u
#define CB_WRITE 0x00100000u
#define CB_ERROR 0x00200000u
#define CB_CLOSING 0x00000800u

typedef struct hdr { struct hdr* next; char* name; char* value; } hdr;
typedef struct job { struct job* next; int op; uint64_t a, b, c; } job;
typedef struct wh {
    uint32_t magic;
    int type;
    struct wh* parent;
    uint64_t cb, ctx;
    uint32_t cbflags;
    int async;
    int to[5];
    uint32_t disable, redirect_policy, max_redirects;
    char agent[256];
    char host[256];
    uint16_t port;
    char verb[32];
    char path[2048];
    int secure;
    hdr* req_hdrs;
    uint8_t* body;
    size_t body_len, total_len, sent_len;
    int state;
    nw_connection_t conn;
    dispatch_queue_t q;
    uint8_t* in;
    size_t in_cap, in_pos, in_len;
    int eof, broken;
    int status;
    char version[16];
    char reason[128];
    hdr* resp_hdrs;
    int framing;
    uint64_t remain;
    int chunk_state;
    uint64_t chunk_left;
    int body_done;
    pthread_mutex_t jm;
    pthread_cond_t jc;
    job* jobs;
    int worker, closing;
} wh;

enum { T_SESSION = 1, T_CONNECT, T_REQUEST };
enum { F_NONE, F_LENGTH, F_CHUNKED, F_CLOSE };
enum { J_SEND = 1, J_RECEIVE, J_QDA, J_READ, J_WRITE };

static wh* live[1024];
static pthread_mutex_t live_lk = PTHREAD_MUTEX_INITIALIZER;
static wh* reg(wh* h) {
    pthread_mutex_lock(&live_lk);
    for (int i = 0; i < 1024; i++) if (!live[i]) { live[i] = h; break; }
    pthread_mutex_unlock(&live_lk);
    return h;
}
static wh* HW(uint64_t v, int type) {
    wh* r = NULL;
    pthread_mutex_lock(&live_lk);
    for (int i = 0; i < 1024; i++) if (live[i] == (wh*)v && v) { r = live[i]; break; }
    pthread_mutex_unlock(&live_lk);
    if (r && type && r->type != type) return NULL;
    return r;
}
static void unreg(wh* h) {
    pthread_mutex_lock(&live_lk);
    for (int i = 0; i < 1024; i++) if (live[i] == h) live[i] = NULL;
    pthread_mutex_unlock(&live_lk);
}
static wh* new_handle(int type, wh* parent) {
    wh* h = calloc(1, sizeof *h);
    h->magic = 0x57485450;
    h->type = type;
    h->parent = parent;
    if (parent) {
        h->cb = parent->cb;
        h->cbflags = parent->cbflags;
        h->async = parent->async;
        memcpy(h->to, parent->to, sizeof h->to);
        h->disable = parent->disable;
        h->redirect_policy = parent->redirect_policy;
        h->max_redirects = parent->max_redirects;
        memcpy(h->agent, parent->agent, sizeof h->agent);
        if (type == T_REQUEST) { memcpy(h->host, parent->host, sizeof h->host); h->port = parent->port; }
    } else {
        int d[5] = { 0, 60000, 30000, 30000, 90000 };
        memcpy(h->to, d, sizeof d);
        h->redirect_policy = 1;
        h->max_redirects = 10;
    }
    pthread_mutex_init(&h->jm, NULL);
    pthread_cond_init(&h->jc, NULL);
    return reg(h);
}

static size_t wlen(const uint16_t* s) { size_t n = 0; while (s && s[n]) n++; return n; }
static void w2u(const uint16_t* w, size_t n, char* out, size_t cap) {
    size_t o = 0;
    for (size_t i = 0; i < n && o + 4 < cap; i++) {
        uint32_t c = w[i];
        if (c >= 0xd800 && c < 0xdc00 && i + 1 < n) { c = 0x10000 + ((c - 0xd800) << 10) + (w[i + 1] - 0xdc00); i++; }
        if (c < 0x80) out[o++] = (char)c;
        else if (c < 0x800) { out[o++] = (char)(0xc0 | c >> 6); out[o++] = (char)(0x80 | (c & 63)); }
        else if (c < 0x10000) { out[o++] = (char)(0xe0 | c >> 12); out[o++] = (char)(0x80 | ((c >> 6) & 63)); out[o++] = (char)(0x80 | (c & 63)); }
        else { out[o++] = (char)(0xf0 | c >> 18); out[o++] = (char)(0x80 | ((c >> 12) & 63)); out[o++] = (char)(0x80 | ((c >> 6) & 63)); out[o++] = (char)(0x80 | (c & 63)); }
    }
    out[o] = 0;
}
static size_t u2w(const char* s, uint16_t* out, size_t cap) {
    size_t o = 0;
    const uint8_t* p = (const uint8_t*)s;
    while (*p) {
        uint32_t c = *p++;
        if (c >= 0xf0 && p[0] && p[1] && p[2]) { c = ((c & 7) << 18) | ((p[0] & 63u) << 12) | ((p[1] & 63u) << 6) | (p[2] & 63u); p += 3; }
        else if (c >= 0xe0 && p[0] && p[1]) { c = ((c & 15) << 12) | ((p[0] & 63u) << 6) | (p[1] & 63u); p += 2; }
        else if (c >= 0xc0 && p[0]) { c = ((c & 31) << 6) | (p[0] & 63u); p += 1; }
        if (c >= 0x10000) { if (out && o + 1 < cap) { out[o] = (uint16_t)(0xd800 + ((c - 0x10000) >> 10)); out[o + 1] = (uint16_t)(0xdc00 + ((c - 0x10000) & 0x3ff)); } o += 2; }
        else { if (out && o < cap) out[o] = (uint16_t)c; o++; }
    }
    if (out && o < cap) out[o] = 0;
    return o;
}

static void hdr_free(hdr** l) { while (*l) { hdr* h = *l; *l = h->next; free(h->name); free(h->value); free(h); } }
static void hdr_add(hdr** l, const char* name, size_t nl, const char* value, size_t vl) {
    hdr* h = calloc(1, sizeof *h);
    h->name = strndup(name, nl);
    h->value = strndup(value, vl);
    while (*l) l = &(*l)->next;
    *l = h;
}
static hdr* hdr_find(hdr* l, const char* name, int index) {
    for (; l; l = l->next) if (!strcasecmp(l->name, name) && index-- == 0) return l;
    return NULL;
}
static void hdr_del(hdr** l, const char* name) {
    while (*l) { if (!strcasecmp((*l)->name, name)) { hdr* h = *l; *l = h->next; free(h->name); free(h->value); free(h); } else l = &(*l)->next; }
}
static int add_headers(wh* r, const char* text, uint32_t mods) {
    const char* p = text;
    while (*p) {
        const char* e = p;
        while (*e && *e != '\r' && *e != '\n') e++;
        const char* colon = memchr(p, ':', (size_t)(e - p));
        if (colon) {
            const char* v = colon + 1;
            while (v < e && *v == ' ') v++;
            char name[256];
            snprintf(name, sizeof name, "%.*s", (int)(colon - p), p);
            int exists = hdr_find(r->req_hdrs, name, 0) != NULL;
            if (mods & 0x80000000u) hdr_del(&r->req_hdrs, name);
            if (!((mods & 0x10000000u) && exists) && (v < e || !(mods & 0x80000000u))) hdr_add(&r->req_hdrs, p, (size_t)(colon - p), v, (size_t)(e - v));
        } else if (e > p) return 0;
        p = e;
        while (*p == '\r' || *p == '\n') p++;
    }
    return 1;
}

static uint32_t map_nw(nw_error_t e) {
    if (!e) return ERR_CONNECT;
    nw_error_domain_t d = nw_error_get_error_domain(e);
    int code = nw_error_get_error_code(e);
    if (d == nw_error_domain_dns) return ERR_NAME;
    if (d == nw_error_domain_tls) return ERR_SECURE;
    if (code == ETIMEDOUT) return ERR_TIMEOUT;
    if (code == ECONNRESET || code == EPIPE) return ERR_CONNECTION;
    return ERR_CONNECT;
}
static void net_close(wh* r) {
    if (r->conn) { nw_connection_cancel(r->conn); nw_release(r->conn); r->conn = NULL; }
    if (r->q) { dispatch_release(r->q); r->q = NULL; }
    r->in_pos = r->in_len = 0;
    r->eof = r->broken = 0;
}
static uint32_t net_open(wh* r) {
    net_close(r);
    char port[8];
    snprintf(port, sizeof port, "%u", r->port ? r->port : (r->secure ? 443 : 80));
    nw_endpoint_t ep = nw_endpoint_create_host(r->host, port);
    nw_parameters_t p = nw_parameters_create_secure_tcp(r->secure ? NW_PARAMETERS_DEFAULT_CONFIGURATION : NW_PARAMETERS_DISABLE_PROTOCOL, NW_PARAMETERS_DEFAULT_CONFIGURATION);
    r->conn = nw_connection_create(ep, p);
    nw_release(ep);
    nw_release(p);
    r->q = dispatch_queue_create("y0.winhttp", NULL);
    nw_connection_set_queue(r->conn, r->q);
    __block _Atomic uint32_t result = 0;
    dispatch_semaphore_t s = dispatch_semaphore_create(0);
    dispatch_retain(s);
    nw_connection_set_state_changed_handler(r->conn, ^(nw_connection_state_t st, nw_error_t err) {
        uint32_t v = st == nw_connection_state_ready ? 1 : (st == nw_connection_state_failed || st == nw_connection_state_waiting) ? map_nw(err) : 0;
        uint32_t zero = 0;
        if (v && atomic_compare_exchange_strong(&result, &zero, v)) dispatch_semaphore_signal(s);
    });
    nw_connection_start(r->conn);
    int ms = r->to[1] > 0 ? r->to[1] : 60000;
    long timed = dispatch_semaphore_wait(s, dispatch_time(DISPATCH_TIME_NOW, (int64_t)ms * 1000000));
    dispatch_release(s);
    uint32_t v = timed ? ERR_TIMEOUT : atomic_load(&result);
    if (v != 1) { nw_connection_set_state_changed_handler(r->conn, NULL); net_close(r); return v; }
    return 0;
}
static uint32_t net_send(wh* r, const void* data, size_t n) {
    if (!r->conn) return ERR_CONNECTION;
    dispatch_data_t d = dispatch_data_create(data, n, NULL, DISPATCH_DATA_DESTRUCTOR_DEFAULT);
    __block uint32_t err = 0;
    dispatch_semaphore_t s = dispatch_semaphore_create(0);
    nw_connection_send(r->conn, d, NW_CONNECTION_DEFAULT_MESSAGE_CONTEXT, false, ^(nw_error_t e) { if (e) err = ERR_CONNECTION; dispatch_semaphore_signal(s); });
    int ms = r->to[2] > 0 ? r->to[2] : 30000;
    long timed = dispatch_semaphore_wait(s, dispatch_time(DISPATCH_TIME_NOW, (int64_t)ms * 1000000));
    dispatch_release(d);
    if (timed) { r->broken = 1; return ERR_TIMEOUT; }
    dispatch_release(s);
    return err;
}
typedef struct { _Atomic int refs; uint8_t* buf; size_t got; int state; dispatch_semaphore_t s; } rx;
static void rx_put(rx* x) { if (atomic_fetch_sub(&x->refs, 1) == 1) { free(x->buf); dispatch_release(x->s); free(x); } }
static int net_fill(wh* r, int ms) {
    if (r->eof) return 0;
    if (!r->conn || r->broken) return -1;
    if (r->in_pos == r->in_len) r->in_pos = r->in_len = 0;
    if (r->in_cap - r->in_len < 65536) {
        if (r->in_pos) { memmove(r->in, r->in + r->in_pos, r->in_len - r->in_pos); r->in_len -= r->in_pos; r->in_pos = 0; }
        if (r->in_cap - r->in_len < 65536) { r->in_cap = r->in_len + 131072; r->in = realloc(r->in, r->in_cap); }
    }
    rx* x = calloc(1, sizeof *x);
    x->refs = 2;
    x->buf = malloc(65536);
    x->s = dispatch_semaphore_create(0);
    nw_connection_receive(r->conn, 1, 65536, ^(dispatch_data_t content, nw_content_context_t ctx, bool complete, nw_error_t err) {
        if (content) {
            dispatch_data_apply(content, ^bool(dispatch_data_t region, size_t off, const void* p, size_t n) {
                if (off + n <= 65536) memcpy(x->buf + off, p, n);
                x->got = off + n;
                return true;
            });
            x->state = 1;
        } else x->state = err ? -1 : 0;
        if (!content && complete) x->state = 0;
        dispatch_semaphore_signal(x->s);
        rx_put(x);
    });
    long timed = dispatch_semaphore_wait(x->s, ms > 0 ? dispatch_time(DISPATCH_TIME_NOW, (int64_t)ms * 1000000) : DISPATCH_TIME_FOREVER);
    if (timed) { r->broken = 1; rx_put(x); return -2; }
    int st = x->state;
    if (st == 1) { memcpy(r->in + r->in_len, x->buf, x->got); r->in_len += x->got; }
    size_t got = x->got;
    rx_put(x);
    if (st == 0 && !got) { r->eof = 1; return 0; }
    if (st < 0) { r->broken = 1; return -1; }
    return (int)got;
}
static int read_line(wh* r, char* out, size_t cap, int ms) {
    for (;;) {
        for (size_t i = r->in_pos; i < r->in_len; i++) {
            if (r->in[i] == '\n') {
                size_t n = i - r->in_pos;
                if (n && r->in[r->in_pos + n - 1] == '\r') n--;
                if (n >= cap) n = cap - 1;
                memcpy(out, r->in + r->in_pos, n);
                out[n] = 0;
                r->in_pos = i + 1;
                return 1;
            }
        }
        int f = net_fill(r, ms);
        if (f <= 0) return f == -2 ? -2 : -1;
    }
}

static void set_async_err(wh* r, uint32_t api, uint32_t err);
static uint32_t send_head(wh* r) {
    size_t cap = 4096 + strlen(r->path);
    for (hdr* h = r->req_hdrs; h; h = h->next) cap += strlen(h->name) + strlen(h->value) + 4;
    char* b = malloc(cap);
    int defport = !r->port || r->port == (r->secure ? 443 : 80);
    int n = snprintf(b, cap, "%s %s HTTP/1.1\r\n", r->verb, r->path);
    for (hdr* h = r->req_hdrs; h; h = h->next) n += snprintf(b + n, cap - (size_t)n, "%s: %s\r\n", h->name, h->value);
    if (r->agent[0] && !hdr_find(r->req_hdrs, "User-Agent", 0)) n += snprintf(b + n, cap - (size_t)n, "User-Agent: %s\r\n", r->agent);
    if (!hdr_find(r->req_hdrs, "Host", 0)) n += defport ? snprintf(b + n, cap - (size_t)n, "Host: %s\r\n", r->host) : snprintf(b + n, cap - (size_t)n, "Host: %s:%u\r\n", r->host, r->port);
    if (r->total_len && !hdr_find(r->req_hdrs, "Content-Length", 0)) n += snprintf(b + n, cap - (size_t)n, "Content-Length: %zu\r\n", r->total_len);
    else if (!r->total_len && (!strcmp(r->verb, "POST") || !strcmp(r->verb, "PUT")) && !hdr_find(r->req_hdrs, "Content-Length", 0)) n += snprintf(b + n, cap - (size_t)n, "Content-Length: 0\r\n");
    if (!hdr_find(r->req_hdrs, "Connection", 0)) n += snprintf(b + n, cap - (size_t)n, "Connection: Keep-Alive\r\n");
    n += snprintf(b + n, cap - (size_t)n, "\r\n");
    uint32_t e = net_send(r, b, (size_t)n);
    free(b);
    if (!e && r->body_len) e = net_send(r, r->body, r->body_len);
    r->sent_len = r->body_len;
    return e;
}
static uint32_t do_send(wh* r) {
    hdr_free(&r->resp_hdrs);
    r->status = 0;
    r->body_done = 0;
    uint32_t e = net_open(r);
    if (!e) e = send_head(r);
    if (e) { net_close(r); r->state = 0; return e; }
    r->state = 1;
    return 0;
}
static uint32_t read_response(wh* r) {
    char line[8192];
    for (;;) {
        hdr_free(&r->resp_hdrs);
        int rl = read_line(r, line, sizeof line, r->to[4]);
        if (rl == -2) return ERR_TIMEOUT;
        if (rl < 0) return ERR_RESPONSE;
        if (strncmp(line, "HTTP/", 5)) return ERR_RESPONSE;
        char* sp = strchr(line, ' ');
        if (!sp) return ERR_RESPONSE;
        snprintf(r->version, sizeof r->version, "%.*s", (int)(sp - line), line);
        r->status = atoi(sp + 1);
        char* rs = strchr(sp + 1, ' ');
        snprintf(r->reason, sizeof r->reason, "%s", rs ? rs + 1 : "");
        for (;;) {
            rl = read_line(r, line, sizeof line, r->to[3]);
            if (rl < 0) return rl == -2 ? ERR_TIMEOUT : ERR_RESPONSE;
            if (!line[0]) break;
            char* colon = strchr(line, ':');
            if (!colon) continue;
            char* v = colon + 1;
            while (*v == ' ' || *v == '\t') v++;
            size_t vl = strlen(v);
            while (vl && (v[vl - 1] == ' ' || v[vl - 1] == '\t')) vl--;
            hdr_add(&r->resp_hdrs, line, (size_t)(colon - line), v, vl);
        }
        if (r->status >= 100 && r->status < 200) continue;
        break;
    }
    hdr* te = hdr_find(r->resp_hdrs, "Transfer-Encoding", 0);
    hdr* cl = hdr_find(r->resp_hdrs, "Content-Length", 0);
    if (!strcmp(r->verb, "HEAD") || r->status == 204 || r->status == 304) r->framing = F_NONE;
    else if (te && strcasestr(te->value, "chunked")) { r->framing = F_CHUNKED; r->chunk_state = 0; r->chunk_left = 0; }
    else if (cl) { r->framing = F_LENGTH; r->remain = strtoull(cl->value, NULL, 10); }
    else r->framing = F_CLOSE;
    r->body_done = r->framing == F_NONE || (r->framing == F_LENGTH && !r->remain);
    r->state = 2;
    return 0;
}
static int64_t body_avail(wh* r, int fill) {
    for (;;) {
        if (r->body_done) return 0;
        size_t have = r->in_len - r->in_pos;
        if (r->framing == F_LENGTH) {
            if (have) return (int64_t)(have < r->remain ? have : r->remain);
        } else if (r->framing == F_CLOSE) {
            if (have) return (int64_t)have;
            if (r->eof) { r->body_done = 1; return 0; }
        } else if (r->framing == F_CHUNKED) {
            if (r->chunk_state == 1) {
                if (have) return (int64_t)(have < r->chunk_left ? have : r->chunk_left);
            } else {
                char line[256];
                size_t save = r->in_pos;
                int got_line = 0;
                for (size_t i = r->in_pos; i < r->in_len; i++) if (r->in[i] == '\n') { got_line = 1; break; }
                if (got_line) {
                    read_line(r, line, sizeof line, 0);
                    if (r->chunk_state == 2) { r->chunk_state = 0; continue; }
                    if (r->chunk_state == 3) { if (!line[0]) { r->body_done = 1; return 0; } continue; }
                    r->chunk_left = strtoull(line, NULL, 16);
                    if (!r->chunk_left) { r->chunk_state = 3; continue; }
                    r->chunk_state = 1;
                    continue;
                }
                r->in_pos = save;
            }
        }
        if (!fill) return 0;
        int f = net_fill(r, r->to[3]);
        if (f == -2) return -ERR_TIMEOUT;
        if (f < 0) return -ERR_CONNECTION;
        if (f == 0) {
            if (r->framing == F_CLOSE) { r->body_done = 1; return 0; }
            return -ERR_CONNECTION;
        }
    }
}
static size_t body_take(wh* r, uint8_t* out, size_t n) {
    size_t have = r->in_len - r->in_pos;
    if (n > have) n = have;
    if (r->framing == F_LENGTH && n > r->remain) n = (size_t)r->remain;
    if (r->framing == F_CHUNKED && n > r->chunk_left) n = (size_t)r->chunk_left;
    memcpy(out, r->in + r->in_pos, n);
    r->in_pos += n;
    if (r->framing == F_LENGTH) { r->remain -= n; if (!r->remain) r->body_done = 1; }
    if (r->framing == F_CHUNKED) { r->chunk_left -= n; if (!r->chunk_left) r->chunk_state = 2; }
    return n;
}
static uint32_t drain(wh* r) {
    uint8_t tmp[4096];
    for (;;) {
        int64_t a = body_avail(r, 1);
        if (a < 0) return (uint32_t)-a;
        if (!a) return 0;
        body_take(r, tmp, sizeof tmp);
    }
}
static uint32_t receive(wh* r) {
    if (r->state != 1) return ERR_STATE;
    if (r->sent_len < r->total_len) return ERR_STATE;
    for (uint32_t hops = 0;; hops++) {
        uint32_t e = read_response(r);
        if (e) { net_close(r); r->state = 0; return e; }
        int redir = r->status == 301 || r->status == 302 || r->status == 303 || r->status == 307 || r->status == 308;
        hdr* loc = hdr_find(r->resp_hdrs, "Location", 0);
        if (!redir || !loc || (r->disable & 2) || r->redirect_policy == 0) return 0;
        if (hops >= r->max_redirects) return ERR_REDIRECTS;
        char target[2048];
        snprintf(target, sizeof target, "%s", loc->value);
        drain(r);
        if (!strncasecmp(target, "http://", 7) || !strncasecmp(target, "https://", 8)) {
            int sec = target[4] == 's' || target[4] == 'S';
            if (r->secure && !sec && r->redirect_policy == 1) return 0;
            const char* h = target + (sec ? 8 : 7);
            const char* slash = strchr(h, '/');
            size_t hl = slash ? (size_t)(slash - h) : strlen(h);
            const char* colon = memchr(h, ':', hl);
            snprintf(r->host, sizeof r->host, "%.*s", (int)(colon ? (size_t)(colon - h) : hl), h);
            r->port = colon ? (uint16_t)atoi(colon + 1) : (sec ? 443 : 80);
            r->secure = sec;
            snprintf(r->path, sizeof r->path, "%s", slash ? slash : "/");
        } else if (target[0] == '/') snprintf(r->path, sizeof r->path, "%s", target);
        else {
            char* last = strrchr(r->path, '/');
            if (last) last[1] = 0;
            strlcat(r->path, target, sizeof r->path);
        }
        if (r->status == 303 || ((r->status == 301 || r->status == 302) && !strcmp(r->verb, "POST"))) {
            snprintf(r->verb, sizeof r->verb, "GET");
            free(r->body);
            r->body = NULL;
            r->body_len = r->total_len = 0;
            hdr_del(&r->req_hdrs, "Content-Length");
            hdr_del(&r->req_hdrs, "Content-Type");
        }
        e = do_send(r);
        if (e) return e;
    }
}

static __thread wh* on_worker;
static __thread y0_ctx* cur_ctx;
static void notify(wh* r, uint32_t code, void* info, uint32_t len) {
    if (!r->cb || r->cb == (uint64_t)-1 || !(r->cbflags & code)) return;
    uint64_t a[5] = { (uint64_t)r, r->ctx, code, (uint64_t)info, len };
    y0_guest_call(cur_ctx ? cur_ctx : y0_tls_ctx, r->cb, 5, a);
}
static void set_async_err(wh* r, uint32_t api, uint32_t err) {
    uint64_t res[2] = { api, err };
    notify(r, CB_ERROR, res, 16);
}
static void run_job(wh* r, job* j) {
    switch (j->op) {
    case J_SEND: {
        uint32_t e = do_send(r);
        if (e) set_async_err(r, 5, e);
        else notify(r, CB_SENT, NULL, 0);
        break;
    }
    case J_RECEIVE: {
        uint32_t e = receive(r);
        if (e) set_async_err(r, 1, e);
        else notify(r, CB_HEADERS, NULL, 0);
        break;
    }
    case J_QDA: {
        int64_t a = body_avail(r, 1);
        if (a < 0) { set_async_err(r, 2, (uint32_t)-a); break; }
        uint32_t n = (uint32_t)a;
        notify(r, CB_DATA, &n, 4);
        break;
    }
    case J_READ: {
        uint8_t* buf = (uint8_t*)j->a;
        size_t want = (size_t)j->b, got = 0;
        int64_t a = body_avail(r, 1);
        if (a < 0) { set_async_err(r, 3, (uint32_t)-a); break; }
        while (got < want) {
            if (got) { a = body_avail(r, 0); if (a <= 0) break; }
            size_t t = body_take(r, buf + got, want - got);
            if (!t) break;
            got += t;
        }
        notify(r, CB_READ, buf, (uint32_t)got);
        break;
    }
    case J_WRITE: {
        uint32_t e = net_send(r, (const void*)j->a, (size_t)j->b);
        free((void*)j->a);
        if (e) { set_async_err(r, 4, e); break; }
        r->sent_len += (size_t)j->b;
        uint32_t n = (uint32_t)j->b;
        notify(r, CB_WRITE, &n, 4);
        break;
    }
    }
}
static void worker(void* p) {
    wh* r = p;
    on_worker = r;
    pthread_mutex_lock(&r->jm);
    for (;;) {
        while (!r->jobs && !r->closing) pthread_cond_wait(&r->jc, &r->jm);
        if (!r->jobs && r->closing) break;
        job* j = r->jobs;
        r->jobs = j->next;
        pthread_mutex_unlock(&r->jm);
        run_job(r, j);
        free(j);
        pthread_mutex_lock(&r->jm);
    }
    r->worker = 2;
    pthread_cond_broadcast(&r->jc);
    pthread_mutex_unlock(&r->jm);
}
static void enqueue(y0_ctx* c, wh* r, int op, uint64_t a, uint64_t b, int inline_ok) {
    job* j = calloc(1, sizeof *j);
    j->op = op;
    j->a = a;
    j->b = b;
    if (inline_ok && on_worker == r) {
        y0_ctx* saved = cur_ctx;
        cur_ctx = c;
        run_job(r, j);
        cur_ctx = saved;
        free(j);
        return;
    }
    pthread_mutex_lock(&r->jm);
    job** t = &r->jobs;
    while (*t) t = &(*t)->next;
    *t = j;
    if (!r->worker) { r->worker = 1; k32_start_host_thread(worker, r); }
    pthread_cond_signal(&r->jc);
    pthread_mutex_unlock(&r->jm);
}

static void h_WinHttpOpen(y0_ctx* c) {
    wh* s = new_handle(T_SESSION, NULL);
    if (c->rcx) w2u((const uint16_t*)c->rcx, wlen((const uint16_t*)c->rcx), s->agent, sizeof s->agent);
    s->async = ((uint32_t)ARG(c, 4) & 0x10000000u) != 0;
    SETERR(0);
    RET(c, s);
}
static void h_WinHttpConnect(y0_ctx* c) {
    wh* s = HW(c->rcx, 0);
    if (!s) { SETERR(6); RET(c, 0); return; }
    if (s->type != T_SESSION) { SETERR(ERR_HANDLE_TYPE); RET(c, 0); return; }
    if (!c->rdx) { SETERR(87); RET(c, 0); return; }
    wh* k = new_handle(T_CONNECT, s);
    w2u((const uint16_t*)c->rdx, wlen((const uint16_t*)c->rdx), k->host, sizeof k->host);
    k->port = (uint16_t)c->r8;
    SETERR(0);
    RET(c, k);
}
static void h_WinHttpOpenRequest(y0_ctx* c) {
    wh* k = HW(c->rcx, 0);
    if (!k) { SETERR(6); RET(c, 0); return; }
    if (k->type != T_CONNECT) { SETERR(ERR_HANDLE_TYPE); RET(c, 0); return; }
    wh* r = new_handle(T_REQUEST, k);
    if (c->rdx) w2u((const uint16_t*)c->rdx, wlen((const uint16_t*)c->rdx), r->verb, sizeof r->verb);
    else snprintf(r->verb, sizeof r->verb, "GET");
    if (c->r8 && *(const uint16_t*)c->r8) {
        char p[2048];
        w2u((const uint16_t*)c->r8, wlen((const uint16_t*)c->r8), p, sizeof p);
        snprintf(r->path, sizeof r->path, "%s%s", p[0] == '/' || !strncasecmp(p, "http", 4) ? "" : "/", p);
    } else snprintf(r->path, sizeof r->path, "/");
    if (ARG(c, 4)) {
        const char* ref = NULL;
        char tmp[1024];
        w2u((const uint16_t*)ARG(c, 4), wlen((const uint16_t*)ARG(c, 4)), tmp, sizeof tmp);
        ref = tmp;
        hdr_add(&r->req_hdrs, "Referer", 7, ref, strlen(ref));
    }
    const uint64_t* acc = (const uint64_t*)ARG(c, 5);
    if (acc) {
        char all[1024] = "";
        for (int i = 0; acc[i]; i++) {
            char t[256];
            w2u((const uint16_t*)acc[i], wlen((const uint16_t*)acc[i]), t, sizeof t);
            if (all[0]) strlcat(all, ", ", sizeof all);
            strlcat(all, t, sizeof all);
        }
        if (all[0]) hdr_add(&r->req_hdrs, "Accept", 6, all, strlen(all));
    }
    r->secure = ((uint32_t)ARG(c, 6) & 0x00800000u) != 0;
    SETERR(0);
    RET(c, r);
}
static int text_arg(uint64_t p, uint32_t len, char* out, size_t cap) {
    if (!p) { out[0] = 0; return 0; }
    size_t n = len == 0xffffffffu ? wlen((const uint16_t*)p) : len;
    w2u((const uint16_t*)p, n, out, cap);
    return 1;
}
static void h_WinHttpAddRequestHeaders(y0_ctx* c) {
    wh* r = HW(c->rcx, T_REQUEST);
    if (!r) { SETERR(6); RET(c, 0); return; }
    char t[8192];
    if (!text_arg(c->rdx, (uint32_t)c->r8, t, sizeof t)) { SETERR(87); RET(c, 0); return; }
    if (!add_headers(r, t, (uint32_t)c->r9 ? (uint32_t)c->r9 : 0x20000000u)) { SETERR(ERR_HEADER + 3); RET(c, 0); return; }
    RET(c, 1);
}
static void h_WinHttpSendRequest(y0_ctx* c) {
    wh* r = HW(c->rcx, T_REQUEST);
    if (!r) { SETERR(6); RET(c, 0); return; }
    char t[8192];
    if (text_arg(c->rdx, (uint32_t)c->r8, t, sizeof t)) add_headers(r, t, 0x20000000u);
    uint64_t opt = c->r9;
    uint32_t optlen = (uint32_t)ARG(c, 4), total = (uint32_t)ARG(c, 5);
    free(r->body);
    r->body = NULL;
    r->body_len = 0;
    if (opt && optlen) { r->body = malloc(optlen); memcpy(r->body, (const void*)opt, optlen); r->body_len = optlen; }
    r->total_len = total > optlen ? total : optlen;
    r->ctx = ARG(c, 6);
    r->sent_len = 0;
    if (r->async) { enqueue(c, r, J_SEND, 0, 0, 0); SETERR(0); RET(c, 1); return; }
    uint32_t e = do_send(r);
    if (e) { SETERR(e); RET(c, 0); return; }
    SETERR(0);
    RET(c, 1);
}
static void h_WinHttpWriteData(y0_ctx* c) {
    wh* r = HW(c->rcx, T_REQUEST);
    uint32_t* wrote = (uint32_t*)c->r9;
    if (!r) { SETERR(6); RET(c, 0); return; }
    if (r->state != 1) { SETERR(ERR_STATE); RET(c, 0); return; }
    uint32_t n = (uint32_t)c->r8;
    if (r->async) {
        void* copy = malloc(n ? n : 1);
        memcpy(copy, (const void*)c->rdx, n);
        enqueue(c, r, J_WRITE, (uint64_t)copy, n, 0);
        RET(c, 1);
        return;
    }
    uint32_t e = net_send(r, (const void*)c->rdx, n);
    if (e) { SETERR(e); RET(c, 0); return; }
    r->sent_len += n;
    if (wrote) *wrote = n;
    RET(c, 1);
}
static void h_WinHttpReceiveResponse(y0_ctx* c) {
    wh* r = HW(c->rcx, T_REQUEST);
    if (!r) { SETERR(6); RET(c, 0); return; }
    if (r->async) {
        if (r->state == 0) { SETERR(ERR_STATE); RET(c, 0); return; }
        enqueue(c, r, J_RECEIVE, 0, 0, 1);
        RET(c, 1);
        return;
    }
    uint32_t e = receive(r);
    if (e) { SETERR(e); RET(c, 0); return; }
    SETERR(0);
    RET(c, 1);
}
static void h_WinHttpQueryDataAvailable(y0_ctx* c) {
    wh* r = HW(c->rcx, T_REQUEST);
    if (!r) { SETERR(6); RET(c, 0); return; }
    if (r->state != 2) { SETERR(ERR_STATE); RET(c, 0); return; }
    if (r->async) { enqueue(c, r, J_QDA, 0, 0, 1); RET(c, 1); return; }
    int64_t a = body_avail(r, 1);
    if (a < 0) { SETERR((uint32_t)-a); RET(c, 0); return; }
    if (c->rdx) *(uint32_t*)c->rdx = (uint32_t)a;
    RET(c, 1);
}
static void h_WinHttpReadData(y0_ctx* c) {
    wh* r = HW(c->rcx, T_REQUEST);
    uint8_t* buf = (uint8_t*)c->rdx;
    uint32_t want = (uint32_t)c->r8;
    uint32_t* got = (uint32_t*)c->r9;
    if (!r) { SETERR(6); RET(c, 0); return; }
    if (r->state != 2) { SETERR(ERR_STATE); RET(c, 0); return; }
    if (r->async) { enqueue(c, r, J_READ, (uint64_t)buf, want, 0); RET(c, 1); return; }
    size_t n = 0;
    while (n < want) {
        int64_t a = body_avail(r, n == 0);
        if (a < 0) { SETERR((uint32_t)-a); RET(c, 0); return; }
        if (!a) break;
        n += body_take(r, buf + n, want - n);
    }
    if (got) *got = (uint32_t)n;
    RET(c, 1);
}

static const struct { uint32_t level; const char* name; } named[] = {
    { 1, "Content-Type" }, { 2, "Content-Transfer-Encoding" }, { 3, "Content-ID" }, { 4, "Content-Description" }, { 5, "Content-Length" },
    { 6, "Content-Language" }, { 7, "Allow" }, { 8, "Public" }, { 9, "Date" }, { 10, "Expires" }, { 11, "Last-Modified" }, { 17, "Pragma" },
    { 23, "Connection" }, { 24, "Accept" }, { 29, "Content-Encoding" }, { 33, "Location" }, { 35, "Referer" }, { 36, "Retry-After" },
    { 37, "Server" }, { 39, "User-Agent" }, { 40, "WWW-Authenticate" }, { 41, "Proxy-Authenticate" }, { 42, "Accept-Ranges" },
    { 43, "Set-Cookie" }, { 44, "Cookie" }, { 48, "Age" }, { 49, "Cache-Control" }, { 52, "Upgrade" }, { 54, "ETag" }, { 55, "Host" },
    { 59, "Vary" }, { 60, "Via" }, { 61, "Warning" }, { 63, "Transfer-Encoding" }, { 64, "Accept-Encoding" }, { 68, "Content-Range" },
};
static int out_wide(y0_ctx* c, const char* s, uint16_t* buf, uint32_t* len) {
    size_t n = u2w(s, NULL, 0);
    uint32_t need = (uint32_t)(n + 1) * 2;
    if (!buf || *len < need) { *len = need; SETERR(122); RET(c, 0); return 0; }
    u2w(s, buf, n + 1);
    *len = (uint32_t)n * 2;
    RET(c, 1);
    return 1;
}
static void h_WinHttpQueryHeaders(y0_ctx* c) {
    wh* r = HW(c->rcx, T_REQUEST);
    uint32_t level = (uint32_t)c->rdx, info = level & 0xffff;
    uint16_t* buf = (uint16_t*)c->r9;
    uint32_t* len = (uint32_t*)ARG(c, 4);
    uint32_t* index = (uint32_t*)ARG(c, 5);
    if (!r) { SETERR(6); RET(c, 0); return; }
    int reqh = (level & 0x80000000u) != 0;
    if (!reqh && r->state < 2) { SETERR(ERR_STATE); RET(c, 0); return; }
    if (!len) { SETERR(87); RET(c, 0); return; }
    hdr* list = reqh ? r->req_hdrs : r->resp_hdrs;
    char val[16384];
    const char* name = NULL;
    if (info == 19) snprintf(val, sizeof val, "%d", r->status);
    else if (info == 20) snprintf(val, sizeof val, "%s", r->reason);
    else if (info == 18) snprintf(val, sizeof val, "%s", r->version);
    else if (info == 21 || info == 22) {
        const char* sep = info == 22 ? "\r\n" : "\n";
        size_t o = reqh ? (size_t)snprintf(val, sizeof val, "%s %s HTTP/1.1%s", r->verb, r->path, sep) : (size_t)snprintf(val, sizeof val, "%s %d %s%s", r->version, r->status, r->reason, sep);
        for (hdr* h = list; h && o < sizeof val; h = h->next) o += (size_t)snprintf(val + o, sizeof val - o, "%s: %s%s", h->name, h->value, sep);
        if (o < sizeof val) snprintf(val + o, sizeof val - o, "%s", sep);
        if (info == 21) {
            size_t n = u2w(val, NULL, 0);
            uint32_t need = (uint32_t)(n + 1) * 2;
            if (!buf || *len < need) { *len = need; SETERR(122); RET(c, 0); return; }
            u2w(val, buf, n + 1);
            for (size_t i = 0; i < n; i++) if (buf[i] == '\n') buf[i] = 0;
            *len = (uint32_t)n * 2;
            RET(c, 1);
            return;
        }
    } else {
        char custom[256];
        if (info == 0xffff) { w2u((const uint16_t*)c->r8, wlen((const uint16_t*)c->r8), custom, sizeof custom); name = custom; }
        for (size_t i = 0; !name && i < sizeof named / sizeof named[0]; i++) if (named[i].level == info) name = named[i].name;
        if (!name) { SETERR(ERR_HEADER); RET(c, 0); return; }
        hdr* h = hdr_find(list, name, index ? (int)*index : 0);
        if (!h) { SETERR(ERR_HEADER); RET(c, 0); return; }
        snprintf(val, sizeof val, "%s", h->value);
        if (index) (*index)++;
    }
    if (level & 0x20000000u) {
        if (*len < 4 || !buf) { *len = 4; SETERR(122); RET(c, 0); return; }
        *(uint32_t*)buf = (uint32_t)strtoul(val, NULL, 10);
        *len = 4;
        RET(c, 1);
        return;
    }
    out_wide(c, val, buf, len);
}

static int timeout_index(uint32_t opt) { return opt == 2 ? 0 : opt == 3 ? 1 : opt == 5 ? 2 : opt == 6 ? 3 : opt == 7 ? 4 : -1; }
static void h_WinHttpSetOption(y0_ctx* c) {
    wh* h = c->rcx ? HW(c->rcx, 0) : NULL;
    uint32_t opt = (uint32_t)c->rdx, n = (uint32_t)c->r9;
    const void* v = (const void*)c->r8;
    if (c->rcx && !h) { SETERR(6); RET(c, 0); return; }
    if (!h) { RET(c, 1); return; }
    uint32_t d = v && n >= 4 ? *(const uint32_t*)v : 0;
    int ti = timeout_index(opt);
    if (ti >= 0) h->to[ti] = (int)d;
    else if (opt == 63) h->disable |= d;
    else if (opt == 79) h->disable &= ~d;
    else if (opt == 88) h->redirect_policy = d;
    else if (opt == 89) h->max_redirects = d;
    else if (opt == 45) h->ctx = v && n >= 8 ? *(const uint64_t*)v : d;
    else if (opt == 41) text_arg((uint64_t)v, n, h->agent, sizeof h->agent);
    RET(c, 1);
}
static void h_WinHttpQueryOption(y0_ctx* c) {
    wh* h = HW(c->rcx, 0);
    uint32_t opt = (uint32_t)c->rdx;
    uint32_t* len = (uint32_t*)c->r9;
    void* out = (void*)c->r8;
    if (!h) { SETERR(6); RET(c, 0); return; }
    if (!len) { SETERR(87); RET(c, 0); return; }
    int ti = timeout_index(opt);
    uint64_t v;
    uint32_t size = 4;
    if (ti >= 0) v = (uint32_t)h->to[ti];
    else if (opt == 88) v = h->redirect_policy;
    else if (opt == 89) v = h->max_redirects;
    else if (opt == 45) { v = h->ctx; size = 8; }
    else if (opt == 9) v = h->type;
    else if (opt == 134) v = 0;
    else if (opt == 34 && h->type == T_REQUEST) {
        char url[4096];
        snprintf(url, sizeof url, "%s://%s%s", h->secure ? "https" : "http", h->host, h->path);
        out_wide(c, url, out, len);
        return;
    } else { SETERR(ERR_OPTION); RET(c, 0); return; }
    if (!out || *len < size) { *len = size; SETERR(122); RET(c, 0); return; }
    memcpy(out, &v, size);
    *len = size;
    RET(c, 1);
}
static void h_WinHttpSetTimeouts(y0_ctx* c) {
    wh* h = HW(c->rcx, 0);
    if (!h) { SETERR(6); RET(c, 0); return; }
    int v[4] = { (int)c->rdx, (int)c->r8, (int)c->r9, (int)ARG(c, 4) };
    for (int i = 0; i < 4; i++) if (v[i] < -1) { SETERR(87); RET(c, 0); return; }
    memcpy(h->to, v, sizeof v);
    RET(c, 1);
}
static void h_WinHttpSetStatusCallback(y0_ctx* c) {
    wh* h = HW(c->rcx, 0);
    if (!h) { SETERR(6); RET(c, -1); return; }
    uint64_t old = h->cb;
    h->cb = c->rdx;
    h->cbflags = (uint32_t)c->r8;
    RET(c, old);
}
static void h_WinHttpCloseHandle(y0_ctx* c) {
    wh* h = HW(c->rcx, 0);
    if (!h) { SETERR(6); RET(c, 0); return; }
    unreg(h);
    if (h->type == T_REQUEST && h->worker) {
        pthread_mutex_lock(&h->jm);
        h->closing = 1;
        pthread_cond_broadcast(&h->jc);
        if (on_worker != h) while (h->worker != 2) pthread_cond_wait(&h->jc, &h->jm);
        pthread_mutex_unlock(&h->jm);
        if (on_worker == h) { notify(h, CB_CLOSING, &h, 8); RET(c, 1); return; }
    }
    if (h->async) notify(h, CB_CLOSING, &h, 8);
    net_close(h);
    hdr_free(&h->req_hdrs);
    hdr_free(&h->resp_hdrs);
    free(h->body);
    free(h->in);
    h->magic = 0;
    free(h);
    RET(c, 1);
}

static void comp(uint8_t* uc, int ptr_off, int len_off, const uint16_t* start, size_t n, int* err) {
    uint16_t** pp = (uint16_t**)(uc + ptr_off);
    uint32_t* pl = (uint32_t*)(uc + len_off);
    if (!*pl && !*pp) return;
    if (*pp) {
        if (*pl <= n) { *pl = (uint32_t)n + 1; *err = 122; return; }
        memcpy(*pp, start, n * 2);
        (*pp)[n] = 0;
        *pl = (uint32_t)n;
    } else {
        *pp = n ? (uint16_t*)start : NULL;
        *pl = (uint32_t)n;
    }
}
static void h_WinHttpCrackUrl(y0_ctx* c) {
    const uint16_t* u = (const uint16_t*)c->rcx;
    uint32_t ulen = (uint32_t)c->rdx;
    uint8_t* uc = (uint8_t*)c->r9;
    if (!u || !uc || *(uint32_t*)uc != 104) { SETERR(87); RET(c, 0); return; }
    size_t n = ulen ? ulen : wlen(u);
    size_t i = 0;
    while (i < n && u[i] != ':') i++;
    if (i + 2 >= n || u[i + 1] != '/' || u[i + 2] != '/') { SETERR(ERR_SCHEME); RET(c, 0); return; }
    char scheme[16] = "";
    w2u(u, i < 15 ? i : 15, scheme, sizeof scheme);
    int sch = !strcasecmp(scheme, "http") ? 1 : !strcasecmp(scheme, "https") ? 2 : 0;
    if (!sch) { SETERR(ERR_SCHEME); RET(c, 0); return; }
    int err = 0;
    comp(uc, 8, 16, u, i, &err);
    *(uint32_t*)(uc + 20) = (uint32_t)sch;
    size_t a = i + 3, e = a;
    while (e < n && u[e] != '/' && u[e] != '?' && u[e] != '#') e++;
    size_t at = e;
    for (size_t k = a; k < e; k++) if (u[k] == '@') at = k;
    size_t hs = a;
    if (at < e) {
        size_t colon = a;
        while (colon < at && u[colon] != ':') colon++;
        comp(uc, 40, 48, u + a, colon - a, &err);
        comp(uc, 56, 64, u + (colon < at ? colon + 1 : at), colon < at ? at - colon - 1 : 0, &err);
        hs = at + 1;
    } else { comp(uc, 40, 48, u, 0, &err); comp(uc, 56, 64, u, 0, &err); }
    size_t he = hs;
    while (he < e && u[he] != ':') he++;
    if (he == hs) { SETERR(ERR_BAD_URL); RET(c, 0); return; }
    comp(uc, 24, 32, u + hs, he - hs, &err);
    uint32_t port = sch == 2 ? 443 : 80;
    if (he < e) { port = 0; for (size_t k = he + 1; k < e; k++) { if (u[k] < '0' || u[k] > '9') { SETERR(ERR_BAD_URL); RET(c, 0); return; } port = port * 10 + (u[k] - '0'); } }
    *(uint16_t*)(uc + 36) = (uint16_t)port;
    size_t ps = e, pe = e;
    while (pe < n && u[pe] != '?' && u[pe] != '#') pe++;
    comp(uc, 72, 80, u + ps, pe - ps, &err);
    comp(uc, 88, 96, u + pe, n - pe, &err);
    if (err) { SETERR(err); RET(c, 0); return; }
    SETERR(0);
    RET(c, 1);
}
static void h_WinHttpCreateUrl(y0_ctx* c) {
    uint8_t* uc = (uint8_t*)c->rcx;
    uint16_t* out = (uint16_t*)c->r9 ? (uint16_t*)c->r8 : NULL;
    uint32_t* len = (uint32_t*)c->r9;
    if (!uc || !len || *(uint32_t*)uc != 104) { SETERR(87); RET(c, 0); return; }
    char host[512] = "", path[4096] = "", extra[2048] = "", user[256] = "", pw[256] = "";
    const uint16_t* hp = *(const uint16_t**)(uc + 24);
    if (!hp) { SETERR(87); RET(c, 0); return; }
    w2u(hp, *(uint32_t*)(uc + 32) ? *(uint32_t*)(uc + 32) : wlen(hp), host, sizeof host);
    const uint16_t* pp = *(const uint16_t**)(uc + 72);
    if (pp) w2u(pp, *(uint32_t*)(uc + 80) ? *(uint32_t*)(uc + 80) : wlen(pp), path, sizeof path);
    const uint16_t* xp = *(const uint16_t**)(uc + 88);
    if (xp) w2u(xp, *(uint32_t*)(uc + 96) ? *(uint32_t*)(uc + 96) : wlen(xp), extra, sizeof extra);
    const uint16_t* up = *(const uint16_t**)(uc + 40);
    if (up) w2u(up, *(uint32_t*)(uc + 48) ? *(uint32_t*)(uc + 48) : wlen(up), user, sizeof user);
    const uint16_t* wp = *(const uint16_t**)(uc + 56);
    if (wp) w2u(wp, *(uint32_t*)(uc + 64) ? *(uint32_t*)(uc + 64) : wlen(wp), pw, sizeof pw);
    uint32_t sch = *(uint32_t*)(uc + 20);
    uint16_t port = *(uint16_t*)(uc + 36);
    const char* sn = sch == 2 ? "https" : "http";
    char url[8192];
    int o = snprintf(url, sizeof url, "%s://", sn);
    if (user[0]) o += snprintf(url + o, sizeof url - (size_t)o, pw[0] ? "%s:%s@" : "%s@", user, pw);
    o += snprintf(url + o, sizeof url - (size_t)o, "%s", host);
    if (port && port != (sch == 2 ? 443 : 80)) o += snprintf(url + o, sizeof url - (size_t)o, ":%u", port);
    if (path[0] && path[0] != '/') o += snprintf(url + o, sizeof url - (size_t)o, "/");
    snprintf(url + o, sizeof url - (size_t)o, "%s%s", path, extra);
    size_t n = u2w(url, NULL, 0);
    if (!out || *len < n + 1) { *len = (uint32_t)n + 1; SETERR(122); RET(c, 0); return; }
    u2w(url, out, n + 1);
    *len = (uint32_t)n;
    RET(c, 1);
}
static void h_WinHttpCheckPlatform(y0_ctx* c) { RET(c, 1); }
static void h_WinHttpGetIEProxyConfigForCurrentUser(y0_ctx* c) {
    if (!c->rcx) { SETERR(87); RET(c, 0); return; }
    memset((void*)c->rcx, 0, 32);
    RET(c, 1);
}
static void h_WinHttpGetDefaultProxyConfiguration(y0_ctx* c) {
    if (!c->rcx) { SETERR(87); RET(c, 0); return; }
    memset((void*)c->rcx, 0, 24);
    *(uint32_t*)c->rcx = 1;
    RET(c, 1);
}
static void h_WinHttpSetDefaultProxyConfiguration(y0_ctx* c) { RET(c, 1); }
static void h_WinHttpGetProxyForUrl(y0_ctx* c) { SETERR(ERR_AUTODETECT); RET(c, 0); }
static void h_WinHttpDetectAutoProxyConfigUrl(y0_ctx* c) { SETERR(ERR_AUTODETECT); RET(c, 0); }
static void h_WinHttpSetCredentials(y0_ctx* c) { RET(c, HW(c->rcx, T_REQUEST) ? 1 : 0); }
static void h_WinHttpQueryAuthSchemes(y0_ctx* c) { SETERR(ERR_HEADER); RET(c, 0); }

#define E(n) { "winhttp", #n, h_##n },
const y0_export y0_winhttp_exports[] = {
    E(WinHttpOpen) E(WinHttpConnect) E(WinHttpOpenRequest) E(WinHttpAddRequestHeaders) E(WinHttpSendRequest) E(WinHttpWriteData)
    E(WinHttpReceiveResponse) E(WinHttpQueryDataAvailable) E(WinHttpReadData) E(WinHttpQueryHeaders) E(WinHttpSetOption)
    E(WinHttpQueryOption) E(WinHttpSetTimeouts) E(WinHttpSetStatusCallback) E(WinHttpCloseHandle) E(WinHttpCrackUrl) E(WinHttpCreateUrl)
    E(WinHttpCheckPlatform) E(WinHttpGetIEProxyConfigForCurrentUser) E(WinHttpGetDefaultProxyConfiguration)
    E(WinHttpSetDefaultProxyConfiguration) E(WinHttpGetProxyForUrl) E(WinHttpDetectAutoProxyConfigUrl) E(WinHttpSetCredentials)
    E(WinHttpQueryAuthSchemes)
};
const size_t y0_winhttp_nexports = sizeof y0_winhttp_exports / sizeof y0_winhttp_exports[0];
