#include "k32.h"
#include <sys/resource.h>
#include <sched.h>
#include <errno.h>
#include <signal.h>
#include <setjmp.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include <sched.h>
#include <sys/mman.h>
#include <mach/mach_time.h>

pthread_mutex_t k32_dlk = PTHREAD_MUTEX_INITIALIZER;
__thread uint32_t k32_last_error;

#define HMAX 65536
static hobj* handles[HMAX];
static hobj* named;

static hobj* obj_new(int type) {
    hobj* o = calloc(1, sizeof *o);
    o->type = type;
    o->fd = -1;
    o->refs = 1;
    pthread_mutex_init(&o->m, NULL);
    pthread_cond_init(&o->cv, NULL);
    return o;
}

hobj* k32_obj_new(int type) { return obj_new(type); }

uint64_t k32_handle_add(hobj* o) {
    pthread_mutex_lock(&k32_dlk);
    for (int i = 1; i < HMAX; i++)
        if (!handles[i]) {
            handles[i] = o;
            pthread_mutex_unlock(&k32_dlk);
            return (uint64_t)i * 4;
        }
    pthread_mutex_unlock(&k32_dlk);
    y0_fatal("handle table full");
}

uint64_t k32_handle_new(int type) { return k32_handle_add(obj_new(type)); }

hobj* k32_hget(uint64_t h) {
    if (h & 3 || h / 4 >= HMAX || !h) return NULL;
    return handles[h / 4];
}

hobj* k32_hget_type(uint64_t h, int type) {
    hobj* o = k32_hget(h);
    return o && o->type == type ? o : NULL;
}

void k32_file_destroy(hobj* o);

static void timer_remove(hobj* o);
static void obj_release(hobj* o) {
    if (--o->refs > 0) return;
    if (o->type == H_TIMER) timer_remove(o);
    if (o->name[0]) {
        for (hobj** p = &named; *p; p = &(*p)->next_obj)
            if (*p == o) { *p = o->next_obj; break; }
    }
    if (o->type == H_FILE || o->type == H_FIND || o->type == H_MAPPING || o->type == H_PIPE || o->type == H_IOCP || o->type == H_DEVICE) {
        pthread_mutex_unlock(&k32_dlk);
        k32_file_destroy(o);
        pthread_mutex_lock(&k32_dlk);
    }
    if (o->type == H_THREAD) return;
    free(o);
}

int k32_close(uint64_t h) {
    if (h == (uint64_t)-1 || h == (uint64_t)-2) return 1;
    pthread_mutex_lock(&k32_dlk);
    hobj* o = k32_hget(h);
    if (!o) { pthread_mutex_unlock(&k32_dlk); SETERR(6); return 0; }
    handles[h / 4] = NULL;
    obj_release(o);
    pthread_mutex_unlock(&k32_dlk);
    return 1;
}
static void h_CloseHandle(y0_ctx* c) { RET(c, k32_close(c->rcx)); }

static hobj* process_obj(void) {
    static hobj* p;
    if (!p) { p = obj_new(H_PROCESS); p->refs = 1 << 30; }
    return p;
}

static __thread k32_thread* me;
static k32_thread* threads;
static uint32_t next_tid = 0x1000;

static k32_thread* thread_new(void) {
    k32_thread* t = calloc(1, sizeof *t);
    pthread_cond_init(&t->cv, NULL);
    t->obj = obj_new(H_THREAD);
    t->obj->thr = t;
    t->obj->exit_code = 259;
    t->obj->refs = 1;
    pthread_mutex_lock(&k32_dlk);
    t->tid = next_tid;
    next_tid += 4;
    t->next = threads;
    threads = t;
    pthread_mutex_unlock(&k32_dlk);
    return t;
}

k32_thread* k32_self(void) {
    if (!me) {
        me = thread_new();
        me->pt = pthread_self();
        me->started = 1;
        if (y0_tls_ctx && y0_tls_ctx->gs_base) { me->teb = y0_tls_ctx->gs_base; *(uint64_t*)(me->teb + 0x48) = me->tid; }
    }
    return me;
}

static hobj* resolve(uint64_t h) {
    if (h == (uint64_t)-2) return k32_self()->obj;
    if (h == (uint64_t)-1) return process_obj();
    return k32_hget(h);
}

void k32_signal(hobj* o) {
    for (k32_wnode* w = o->waiters; w; w = w->next) pthread_cond_signal(&w->t->cv);
}

static int satisfied(hobj* o, k32_thread* t) {
    switch (o->type) {
    case H_EVENT: case H_TIMER: case H_THREAD: return o->signaled;
    case H_SEM: return o->count > 0;
    case H_MUTEX: return !o->owner || o->owner == t;
    case H_PROCESS: return 0;
    default: return 1;
    }
}

static int acquire(hobj* o, k32_thread* t) {
    switch (o->type) {
    case H_EVENT: case H_TIMER: if (!o->manual) o->signaled = 0; break;
    case H_SEM: o->count--; break;
    case H_MUTEX:
        if (o->owner == t) o->recursion++;
        else {
            o->owner = t;
            o->recursion = 1;
            o->refs++;
            if (t->nowned < 64) t->owned[t->nowned++] = o;
        }
        if (o->abandoned) { o->abandoned = 0; return 1; }
        break;
    }
    return 0;
}

static void abs_deadline(struct timespec* ts, uint32_t ms) {
    clock_gettime(CLOCK_MONOTONIC, ts);
    ts->tv_sec += ms / 1000;
    ts->tv_nsec += (long)(ms % 1000) * 1000000;
    if (ts->tv_nsec >= 1000000000) { ts->tv_sec++; ts->tv_nsec -= 1000000000; }
}

static int remaining(const struct timespec* dl, struct timespec* rel) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    rel->tv_sec = dl->tv_sec - now.tv_sec;
    rel->tv_nsec = dl->tv_nsec - now.tv_nsec;
    if (rel->tv_nsec < 0) { rel->tv_sec--; rel->tv_nsec += 1000000000; }
    return rel->tv_sec > 0 || (rel->tv_sec == 0 && rel->tv_nsec > 0);
}

void k32_queue_apc(k32_thread* t, uint64_t fn, uint64_t a, uint64_t b, uint64_t c) {
    k32_apc* ap = calloc(1, sizeof *ap);
    ap->fn = fn; ap->arg = a; ap->arg2 = b; ap->arg3 = c;
    pthread_mutex_lock(&k32_dlk);
    k32_apc** q = &t->apcs;
    while (*q) q = &(*q)->next;
    *q = ap;
    pthread_cond_signal(&t->cv);
    pthread_mutex_unlock(&k32_dlk);
}
void k32_run_apcs(void) {
    k32_thread* t = k32_self();
    for (;;) {
        pthread_mutex_lock(&k32_dlk);
        k32_apc* a = t->apcs;
        if (a) t->apcs = a->next;
        pthread_mutex_unlock(&k32_dlk);
        if (!a) return;
        uint64_t args[3] = { a->arg, a->arg2, a->arg3 };
        y0_guest_call(y0_tls_ctx, a->fn, 3, args);
        free(a);
    }
}

uint32_t k32_wait(int n, const uint64_t* hs, int all, uint32_t ms, int alertable) {
    k32_drain_pool();
    k32_thread* t = k32_self();
    if (n > 64) { SETERR(87); return 0xffffffffu; }
    hobj* objs[64];
    pthread_mutex_lock(&k32_dlk);
    for (int i = 0; i < n; i++) {
        objs[i] = resolve(hs[i]);
        if (!objs[i]) { pthread_mutex_unlock(&k32_dlk); SETERR(6); return 0xffffffffu; }
    }
    struct timespec dl;
    if (ms != 0xffffffffu) abs_deadline(&dl, ms);
    k32_wnode nodes[64];
    for (;;) {
        if (alertable && t->apcs) {
            pthread_mutex_unlock(&k32_dlk);
            k32_run_apcs();
            return 0xc0;
        }
        if (n) {
            if (all) {
                int ok = 1;
                for (int i = 0; i < n && ok; i++) ok = satisfied(objs[i], t);
                if (ok) {
                    int ab = -1;
                    for (int i = 0; i < n; i++) if (acquire(objs[i], t) && ab < 0) ab = i;
                    pthread_mutex_unlock(&k32_dlk);
                    return ab >= 0 ? 0x80u + (uint32_t)ab : 0;
                }
            } else {
                for (int i = 0; i < n; i++)
                    if (satisfied(objs[i], t)) {
                        int ab = acquire(objs[i], t);
                        pthread_mutex_unlock(&k32_dlk);
                        return (ab ? 0x80u : 0) + (uint32_t)i;
                    }
            }
        }
        struct timespec rel;
        if (ms != 0xffffffffu && !remaining(&dl, &rel)) { pthread_mutex_unlock(&k32_dlk); return n ? 0x102 : 0; }
        for (int i = 0; i < n; i++) { nodes[i].t = t; nodes[i].next = objs[i]->waiters; objs[i]->waiters = &nodes[i]; }
        if (ms == 0xffffffffu) pthread_cond_wait(&t->cv, &k32_dlk);
        else pthread_cond_timedwait_relative_np(&t->cv, &k32_dlk, &rel);
        for (int i = 0; i < n; i++)
            for (k32_wnode** p = &objs[i]->waiters; *p; p = &(*p)->next)
                if (*p == &nodes[i]) { *p = nodes[i].next; break; }
    }
}

static void h_WaitForSingleObject(y0_ctx* c) { RET(c, k32_wait(1, &c->rcx, 0, (uint32_t)c->rdx, 0)); }
static void h_WaitForSingleObjectEx(y0_ctx* c) { RET(c, k32_wait(1, &c->rcx, 0, (uint32_t)c->rdx, (int)(uint32_t)c->r8)); }
static void h_WaitForMultipleObjects(y0_ctx* c) { RET(c, k32_wait((int)(uint32_t)c->rcx, (const uint64_t*)c->rdx, (int)(uint32_t)c->r8, (uint32_t)c->r9, 0)); }
static void h_WaitForMultipleObjectsEx(y0_ctx* c) { RET(c, k32_wait((int)(uint32_t)c->rcx, (const uint64_t*)c->rdx, (int)(uint32_t)c->r8, (uint32_t)c->r9, (int)(uint32_t)ARG(c, 4))); }
static void h_SignalObjectAndWait(y0_ctx* c) {
    pthread_mutex_lock(&k32_dlk);
    hobj* o = k32_hget(c->rcx);
    if (o && o->type == H_EVENT) { o->signaled = 1; k32_signal(o); }
    else if (o && o->type == H_SEM) { o->count++; k32_signal(o); }
    else if (o && o->type == H_MUTEX && o->owner == k32_self() && --o->recursion == 0) { o->owner = NULL; k32_signal(o); }
    pthread_mutex_unlock(&k32_dlk);
    RET(c, k32_wait(1, &c->rdx, 0, (uint32_t)c->r8, (int)(uint32_t)c->r9));
}
static void h_Sleep(y0_ctx* c) {
    uint32_t ms = (uint32_t)c->rcx;
    if (!ms) { k32_drain_pool(); sched_yield(); return; }
    k32_wait(0, NULL, 0, ms, 0);
}
static void h_SleepEx(y0_ctx* c) {
    uint32_t ms = (uint32_t)c->rcx;
    int alert = (int)(uint32_t)c->rdx;
    if (!ms && !(alert && k32_self()->apcs)) { sched_yield(); RET(c, 0); return; }
    RET(c, k32_wait(0, NULL, 0, ms, alert) == 0xc0 ? 0xc0 : 0);
}
static void h_SwitchToThread(y0_ctx* c) { sched_yield(); RET(c, 1); }

static void name_of(const char* src, int wide, char* out, size_t cap) {
    out[0] = 0;
    if (!src) return;
    char tmp[256];
    if (wide) k32_w2u((const uint16_t*)src, tmp, sizeof tmp); else snprintf(tmp, sizeof tmp, "%s", src);
    const char* s = tmp;
    if (!strncasecmp(s, "Local\\", 6)) s += 6;
    else if (!strncasecmp(s, "Global\\", 7)) s += 7;
    snprintf(out, cap, "%s", s);
}

uint64_t k32_create_named(int type, const char* nm, int wide, hobj* init) {
    char name[128];
    name_of(nm, wide, name, sizeof name);
    pthread_mutex_lock(&k32_dlk);
    if (name[0])
        for (hobj* o = named; o; o = o->next_obj)
            if (!strcmp(o->name, name)) {
                if (o->type != type) { pthread_mutex_unlock(&k32_dlk); free(init); SETERR(6); return 0; }
                o->refs++;
                pthread_mutex_unlock(&k32_dlk);
                free(init);
                SETERR(183);
                return k32_handle_add(o);
            }
    if (name[0]) { snprintf(init->name, sizeof init->name, "%s", name); init->next_obj = named; named = init; }
    pthread_mutex_unlock(&k32_dlk);
    SETERR(0);
    return k32_handle_add(init);
}

uint64_t k32_open_named(int type, const char* nm, int wide) {
    char name[128];
    name_of(nm, wide, name, sizeof name);
    pthread_mutex_lock(&k32_dlk);
    for (hobj* o = named; o; o = o->next_obj)
        if (!strcmp(o->name, name)) {
            if (o->type != type) { pthread_mutex_unlock(&k32_dlk); SETERR(6); return 0; }
            o->refs++;
            pthread_mutex_unlock(&k32_dlk);
            return k32_handle_add(o);
        }
    pthread_mutex_unlock(&k32_dlk);
    SETERR(2);
    return 0;
}

static uint64_t make_event(int manual, int initial, const char* nm, int wide) {
    hobj* o = obj_new(H_EVENT);
    o->manual = manual;
    o->signaled = initial;
    return k32_create_named(H_EVENT, nm, wide, o);
}
static void h_CreateEventA(y0_ctx* c) { RET(c, make_event((int)(uint32_t)c->rdx, (int)(uint32_t)c->r8, (const char*)c->r9, 0)); }
static void h_CreateEventW(y0_ctx* c) { RET(c, make_event((int)(uint32_t)c->rdx, (int)(uint32_t)c->r8, (const char*)c->r9, 1)); }
static void h_CreateEventExA(y0_ctx* c) { uint32_t f = (uint32_t)c->r8; RET(c, make_event(f & 1, (f >> 1) & 1, (const char*)c->rdx, 0)); }
static void h_CreateEventExW(y0_ctx* c) { uint32_t f = (uint32_t)c->r8; RET(c, make_event(f & 1, (f >> 1) & 1, (const char*)c->rdx, 1)); }
static void h_OpenEventA(y0_ctx* c) { RET(c, k32_open_named(H_EVENT, (const char*)c->r8, 0)); }
static void h_OpenEventW(y0_ctx* c) { RET(c, k32_open_named(H_EVENT, (const char*)c->r8, 1)); }

static int event_op(uint64_t h, int op) {
    pthread_mutex_lock(&k32_dlk);
    hobj* o = k32_hget(h);
    if (!o || o->type != H_EVENT) { pthread_mutex_unlock(&k32_dlk); SETERR(6); return 0; }
    if (op == 0) o->signaled = 0;
    else {
        o->signaled = 1;
        k32_signal(o);
        if (op == 2) {
            pthread_mutex_unlock(&k32_dlk);
            sched_yield();
            pthread_mutex_lock(&k32_dlk);
            o->signaled = 0;
        }
    }
    pthread_mutex_unlock(&k32_dlk);
    return 1;
}
static void h_SetEvent(y0_ctx* c) { RET(c, event_op(c->rcx, 1)); }
static void h_ResetEvent(y0_ctx* c) { RET(c, event_op(c->rcx, 0)); }
static void h_PulseEvent(y0_ctx* c) { RET(c, event_op(c->rcx, 2)); }

static uint64_t make_sem(long init, long max, const char* nm, int wide) {
    if (max <= 0 || init < 0 || init > max) { SETERR(87); return 0; }
    hobj* o = obj_new(H_SEM);
    o->count = init;
    o->max = max;
    return k32_create_named(H_SEM, nm, wide, o);
}
static void h_CreateSemaphoreA(y0_ctx* c) { RET(c, make_sem((int32_t)c->rdx, (int32_t)c->r8, (const char*)c->r9, 0)); }
static void h_CreateSemaphoreW(y0_ctx* c) { RET(c, make_sem((int32_t)c->rdx, (int32_t)c->r8, (const char*)c->r9, 1)); }
static void h_CreateSemaphoreExW(y0_ctx* c) { RET(c, make_sem((int32_t)c->rdx, (int32_t)c->r8, (const char*)c->r9, 1)); }
static void h_OpenSemaphoreW(y0_ctx* c) { RET(c, k32_open_named(H_SEM, (const char*)c->r8, 1)); }
static void h_ReleaseSemaphore(y0_ctx* c) {
    pthread_mutex_lock(&k32_dlk);
    hobj* o = k32_hget(c->rcx);
    long add = (int32_t)c->rdx;
    if (!o || o->type != H_SEM) { pthread_mutex_unlock(&k32_dlk); SETERR(6); RET(c, 0); return; }
    if (add <= 0 || o->count + add > o->max) { pthread_mutex_unlock(&k32_dlk); SETERR(298); RET(c, 0); return; }
    long prev = o->count;
    o->count += add;
    k32_signal(o);
    pthread_mutex_unlock(&k32_dlk);
    if (c->r8) *(int32_t*)c->r8 = (int32_t)prev;
    RET(c, 1);
}

static uint64_t make_mutex(int own, const char* nm, int wide) {
    hobj* o = obj_new(H_MUTEX);
    uint64_t h = k32_create_named(H_MUTEX, nm, wide, o);
    if (h && own && k32_last_error != 183) {
        pthread_mutex_lock(&k32_dlk);
        acquire(k32_hget(h), k32_self());
        pthread_mutex_unlock(&k32_dlk);
    }
    return h;
}
static void h_CreateMutexA(y0_ctx* c) { RET(c, make_mutex((int)(uint32_t)c->rdx, (const char*)c->r8, 0)); }
static void h_CreateMutexW(y0_ctx* c) { RET(c, make_mutex((int)(uint32_t)c->rdx, (const char*)c->r8, 1)); }
static void h_CreateMutexExW(y0_ctx* c) { RET(c, make_mutex((int)((uint32_t)c->r8 & 1), (const char*)c->rdx, 1)); }
static void h_OpenMutexW(y0_ctx* c) { RET(c, k32_open_named(H_MUTEX, (const char*)c->r8, 1)); }
static void mutex_drop(hobj* o, k32_thread* t) {
    for (int i = 0; i < t->nowned; i++)
        if (t->owned[i] == o) { t->owned[i] = t->owned[--t->nowned]; break; }
    o->owner = NULL;
    k32_signal(o);
    obj_release(o);
}
static void h_ReleaseMutex(y0_ctx* c) {
    pthread_mutex_lock(&k32_dlk);
    hobj* o = k32_hget(c->rcx);
    k32_thread* t = k32_self();
    if (!o || o->type != H_MUTEX) { pthread_mutex_unlock(&k32_dlk); SETERR(6); RET(c, 0); return; }
    if (o->owner != t) { pthread_mutex_unlock(&k32_dlk); SETERR(288); RET(c, 0); return; }
    if (--o->recursion == 0) mutex_drop(o, t);
    pthread_mutex_unlock(&k32_dlk);
    RET(c, 1);
}

typedef struct ktimer { struct ktimer* next; uint64_t due_ns; int64_t period_ms; hobj* obj; void (*fire)(struct ktimer*); void* arg; k32_thread* apc_thread; } ktimer;
static ktimer* timers;
static pthread_cond_t timer_cv = PTHREAD_COND_INITIALIZER;
static int timer_thread_up;

static uint64_t mono_ns(void) { return clock_gettime_nsec_np(CLOCK_MONOTONIC); }

static void* timer_main(void* arg) {
    (void)arg;
    pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
    pthread_mutex_lock(&k32_dlk);
    for (;;) {
        uint64_t now = mono_ns();
        ktimer* due = NULL;
        for (ktimer** p = &timers; *p;) {
            if ((*p)->due_ns <= now) { ktimer* t = *p; *p = t->next; t->next = due; due = t; }
            else p = &(*p)->next;
        }
        while (due) {
            ktimer* t = due;
            due = t->next;
            if (t->period_ms > 0) { t->due_ns += (uint64_t)t->period_ms * 1000000ull; if (t->due_ns < now) t->due_ns = now + (uint64_t)t->period_ms * 1000000ull; t->next = timers; timers = t; }
            if (t->obj) {
                t->obj->signaled = 1;
                k32_signal(t->obj);
                if (t->obj->apc_fn && t->apc_thread) {
                    k32_apc* a = calloc(1, sizeof *a);
                    a->fn = t->obj->apc_fn;
                    a->arg = t->obj->apc_arg;
                    k32_apc** q = &t->apc_thread->apcs;
                    while (*q) q = &(*q)->next;
                    *q = a;
                    pthread_cond_signal(&t->apc_thread->cv);
                }
                if (t->period_ms <= 0) t->obj->due = 0;
            }
            if (t->fire) { pthread_mutex_unlock(&k32_dlk); t->fire(t); pthread_mutex_lock(&k32_dlk); }
            if (t->period_ms <= 0 && !t->obj && !t->fire) free(t);
        }
        uint64_t next = UINT64_MAX;
        for (ktimer* t = timers; t; t = t->next) if (t->due_ns < next) next = t->due_ns;
        if (next == UINT64_MAX) pthread_cond_wait(&timer_cv, &k32_dlk);
        else {
            uint64_t d = next > mono_ns() ? next - mono_ns() : 0;
            struct timespec rel = { (time_t)(d / 1000000000ull), (long)(d % 1000000000ull) };
            pthread_cond_timedwait_relative_np(&timer_cv, &k32_dlk, &rel);
        }
    }
    return NULL;
}

static void timer_arm(ktimer* t) {
    if (!timer_thread_up) {
        timer_thread_up = 1;
        pthread_t th;
        pthread_create(&th, NULL, timer_main, NULL);
        pthread_detach(th);
    }
    t->next = timers;
    timers = t;
    pthread_cond_signal(&timer_cv);
}

static void timer_unlink(ktimer* t) {
    for (ktimer** p = &timers; *p; p = &(*p)->next)
        if (*p == t) { *p = t->next; return; }
}

static void timer_remove(hobj* o) {
    for (ktimer** p = &timers; *p;) {
        if ((*p)->obj == o) { ktimer* t = *p; *p = t->next; free(t); }
        else p = &(*p)->next;
    }
}

static uint64_t make_timer(int manual, const char* nm, int wide) {
    hobj* o = obj_new(H_TIMER);
    o->manual = manual;
    return k32_create_named(H_TIMER, nm, wide, o);
}
static void h_CreateWaitableTimerA(y0_ctx* c) { RET(c, make_timer((int)(uint32_t)c->rdx, (const char*)c->r8, 0)); }
static void h_CreateWaitableTimerW(y0_ctx* c) { RET(c, make_timer((int)(uint32_t)c->rdx, (const char*)c->r8, 1)); }
static void h_CreateWaitableTimerExW(y0_ctx* c) { RET(c, make_timer((int)((uint32_t)c->r8 & 1), (const char*)c->rdx, 1)); }
static uint64_t due_to_ns(int64_t due) {
    if (due < 0) return mono_ns() + (uint64_t)(-due) * 100ull;
    uint64_t now = k32_filetime_now();
    return mono_ns() + ((uint64_t)due > now ? ((uint64_t)due - now) * 100ull : 0);
}
static void h_SetWaitableTimer(y0_ctx* c) {
    pthread_mutex_lock(&k32_dlk);
    hobj* o = k32_hget(c->rcx);
    if (!o || o->type != H_TIMER) { pthread_mutex_unlock(&k32_dlk); SETERR(6); RET(c, 0); return; }
    timer_remove(o);
    o->signaled = 0;
    o->apc_fn = c->r9;
    o->apc_arg = ARG(c, 4);
    ktimer* t = calloc(1, sizeof *t);
    t->obj = o;
    t->due_ns = due_to_ns(*(int64_t*)c->rdx);
    t->period_ms = (int32_t)c->r8;
    t->apc_thread = c->r9 ? k32_self() : NULL;
    timer_arm(t);
    pthread_mutex_unlock(&k32_dlk);
    SETERR(0);
    RET(c, 1);
}
static void h_SetWaitableTimerEx(y0_ctx* c) { h_SetWaitableTimer(c); }
static void h_CancelWaitableTimer(y0_ctx* c) {
    pthread_mutex_lock(&k32_dlk);
    hobj* o = k32_hget(c->rcx);
    if (o && o->type == H_TIMER) timer_remove(o);
    pthread_mutex_unlock(&k32_dlk);
    RET(c, o != NULL);
}

typedef struct { uint64_t start, param; k32_thread* t; size_t stack; } thread_start;

static y0_ctx* guest_ctx(size_t ssz) {
    uint8_t* stack = y0_stack_alloc(ssz);
    y0_ctx* c = calloc(1, sizeof *c);
    y0_tls_ctx = c;
    c->mxcsr = 0x1f80;
    c->gs_base = y0_new_teb((uint64_t)stack + ssz, (uint64_t)stack);
    y0_gc_stack(c, stack, ssz);
    y0_thread_tls_init(c->gs_base);
    c->rsp = ((uint64_t)stack + ssz - 64) & ~0xfull;
    c->rsp -= 8;
    *(uint64_t*)c->rsp = 0;
    return c;
}

void* objc_autoreleasePoolPush(void);
void objc_autoreleasePoolPop(void* pool);
static __thread void* thread_pool;
y0_ctx* y0_adopt_thread(void) {
    if (y0_tls_ctx) return y0_tls_ctx;
    y0_ctx* c = guest_ctx(2u << 20);
    k32_self()->teb = c->gs_base;
    return c;
}
uint32_t k32_drain_pool(void) {
    if (!thread_pool) return 0;
    objc_autoreleasePoolPop(thread_pool);
    thread_pool = objc_autoreleasePoolPush();
    return 1;
}

static uint32_t fls_used[256];
static uint64_t fls_cb[256];
void y0_dll_thread_notify(int reason);

static void thread_finish(k32_thread* t, uint32_t code) {
    y0_ctx* c = y0_tls_ctx;
    for (int i = 0; i < 256; i++)
        if (fls_used[i] && fls_cb[i] && t->fls[i]) {
            uint64_t a[1] = { t->fls[i] };
            t->fls[i] = 0;
            y0_guest_call(c, fls_cb[i], 1, a);
        }
    pthread_mutex_lock(&k32_dlk);
    while (t->nowned) {
        hobj* o = t->owned[t->nowned - 1];
        o->abandoned = 1;
        o->recursion = 0;
        mutex_drop(o, t);
    }
    t->obj->exit_code = code;
    t->obj->signaled = 1;
    k32_signal(t->obj);
    for (k32_thread** p = &threads; *p; p = &(*p)->next)
        if (*p == t) { *p = t->next; break; }
    if (--t->obj->refs <= 0) free(t->obj);
    pthread_mutex_unlock(&k32_dlk);
}

static void* thread_main(void* arg) {
    thread_start ts = *(thread_start*)arg;
    free(arg);
    k32_thread* t = ts.t;
    me = t;
    y0_ctx* c = guest_ctx(ts.stack);
    t->teb = c->gs_base;
    *(uint64_t*)(c->gs_base + 0x48) = t->tid;
    c->rcx = ts.param;
    pthread_mutex_lock(&k32_dlk);
    while (t->obj->suspended) pthread_cond_wait(&t->cv, &k32_dlk);
    t->pt = pthread_self();
    t->started = 1;
    pthread_mutex_unlock(&k32_dlk);
    thread_pool = objc_autoreleasePoolPush();
    jmp_buf jb;
    t->exit_jb = &jb;
    uint32_t code;
    if (!_setjmp(jb)) {
        y0_dll_thread_notify(2);
        y0_dispatch(c, ts.start);
        code = (uint32_t)c->rax;
    } else code = (uint32_t)t->obj->exit_code;
    y0_dll_thread_notify(3);
    thread_finish(t, code);
    objc_autoreleasePoolPop(thread_pool);
    thread_pool = NULL;
    return NULL;
}

static void h_CreateThread(y0_ctx* c) {
    k32_thread* t = thread_new();
    thread_start* ts = malloc(sizeof *ts);
    ts->start = c->r8;
    ts->param = c->r9;
    ts->t = t;
    size_t want = (size_t)c->rdx;
    ts->stack = want > (8u << 20) ? (want + 0xffff) & ~(size_t)0xffff : 8u << 20;
    uint32_t flags = (uint32_t)ARG(c, 4);
    uint32_t* tid = (uint32_t*)ARG(c, 5);
    t->obj->suspended = (flags & 4) != 0;
    t->obj->refs++;
    uint64_t h = k32_handle_add(t->obj);
    pthread_attr_t a;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, 16 << 20);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    pthread_t th;
    pthread_create(&th, &a, thread_main, ts);
    if (tid) *tid = t->tid;
    RET(c, h);
}
static void h_ExitThread(y0_ctx* c) {
    k32_thread* t = k32_self();
    if (!t->exit_jb) { fflush(NULL); pthread_exit(NULL); }
    t->obj->exit_code = (uint32_t)c->rcx;
    _longjmp(*(jmp_buf*)t->exit_jb, 1);
}
static hobj* thread_obj(uint64_t h) {
    hobj* o = resolve(h);
    return o && o->type == H_THREAD ? o : NULL;
}
static void park(int sig) {
    (void)sig;
    k32_thread* t = me;
    if (!t) return;
    t->ctx = y0_tls_ctx;
    __atomic_store_n(&t->parked, 1, __ATOMIC_RELEASE);
    struct timespec ts = { 0, 20000 };
    while (__atomic_load_n(&t->obj->suspended, __ATOMIC_ACQUIRE) > 0) nanosleep(&ts, NULL);
    __atomic_store_n(&t->parked, 0, __ATOMIC_RELEASE);
}
static void park_init(void) {
    struct sigaction sa = { 0 };
    sa.sa_handler = park;
    sa.sa_flags = SA_RESTART;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGUSR2, &sa, NULL);
}
static void h_ResumeThread(y0_ctx* c) {
    hobj* o = thread_obj(c->rcx);
    if (!o) { SETERR(6); RET(c, 0xffffffffu); return; }
    int prev = __atomic_load_n(&o->suspended, __ATOMIC_ACQUIRE);
    while (prev > 0 && !__atomic_compare_exchange_n(&o->suspended, &prev, prev - 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {}
    if (o->thr && !o->thr->started) {
        pthread_mutex_lock(&k32_dlk);
        pthread_cond_broadcast(&o->thr->cv);
        pthread_mutex_unlock(&k32_dlk);
    }
    RET(c, (uint32_t)(prev > 0 ? prev : 0));
}
static void h_SuspendThread(y0_ctx* c) {
    static pthread_once_t once = PTHREAD_ONCE_INIT;
    pthread_once(&once, park_init);
    hobj* o = thread_obj(c->rcx);
    if (!o) { SETERR(6); RET(c, 0xffffffffu); return; }
    int prev = __atomic_fetch_add(&o->suspended, 1, __ATOMIC_ACQ_REL);
    k32_thread* t = o->thr;
    if (!prev && t && t->started && t != me && !o->signaled) {
        if (pthread_kill(t->pt, SIGUSR2)) { RET(c, (uint32_t)prev); return; }
        struct timespec ts = { 0, 10000 };
        for (int i = 0; i < 200000 && !__atomic_load_n(&t->parked, __ATOMIC_ACQUIRE); i++) nanosleep(&ts, NULL);
    }
    RET(c, (uint32_t)prev);
}
static void h_GetThreadContext(y0_ctx* c) {
    hobj* o = thread_obj(c->rcx);
    k32_thread* t = o ? o->thr : NULL;
    y0_ctx* g = t == me ? y0_tls_ctx : t && __atomic_load_n(&t->parked, __ATOMIC_ACQUIRE) ? t->ctx : NULL;
    uint8_t* p = (uint8_t*)c->rdx;
    if (!g || !p) { SETERR(t ? 5 : 6); RET(c, 0); return; }
    memcpy(p + 0x78, &g->rax, 16 * 8);
    *(uint64_t*)(p + 0xf8) = g->rip;
    *(uint32_t*)(p + 0x44) = (uint32_t)g->rflags;
    *(uint32_t*)(p + 0x34) = g->mxcsr;
    *(uint32_t*)(p + 0x118) = g->mxcsr;
    memcpy(p + 0x1a0, g->xmm, 16 * 16);
    RET(c, 1);
}
static void h_GetExitCodeThread(y0_ctx* c) {
    hobj* o = thread_obj(c->rcx);
    if (!o) { SETERR(6); RET(c, 0); return; }
    *(uint32_t*)c->rdx = (uint32_t)o->exit_code;
    RET(c, 1);
}
static void h_GetThreadId(y0_ctx* c) {
    hobj* o = thread_obj(c->rcx);
    if (!o || !o->thr) { SETERR(6); RET(c, 0); return; }
    RET(c, o->thr->tid);
}
static void h_OpenThread(y0_ctx* c) {
    pthread_mutex_lock(&k32_dlk);
    for (k32_thread* t = threads; t; t = t->next)
        if (t->tid == (uint32_t)c->r8) {
            t->obj->refs++;
            pthread_mutex_unlock(&k32_dlk);
            RET(c, k32_handle_add(t->obj));
            return;
        }
    pthread_mutex_unlock(&k32_dlk);
    SETERR(87);
    RET(c, 0);
}
static void h_GetCurrentThreadId(y0_ctx* c) { RET(c, k32_self()->tid); }
static void h_GetCurrentThread(y0_ctx* c) { RET(c, (uint64_t)-2); }
static void h_GetCurrentProcess(y0_ctx* c) { RET(c, (uint64_t)-1); }
static void h_GetCurrentProcessId(y0_ctx* c) { RET(c, (uint32_t)getpid()); }
static void h_GetProcessId(y0_ctx* c) { RET(c, (uint32_t)getpid()); }
static void h_GetCurrentProcessorNumber(y0_ctx* c) { RET(c, 0); }
static __thread int bg_mode;
static void h_SetThreadPriority(y0_ctx* c) {
    hobj* o = thread_obj(c->rcx);
    if (!o || !o->thr) { SETERR(6); RET(c, 0); return; }
    int32_t p = (int32_t)c->rdx;
    if (p == 0x10000 || p == 0x20000) {
        if (o->thr != k32_self()) { SETERR(87); RET(c, 0); return; }
        if (p == 0x10000 && bg_mode) { SETERR(400); RET(c, 0); return; }
        if (p == 0x20000 && !bg_mode) { SETERR(401); RET(c, 0); return; }
        bg_mode = p == 0x10000;
        setpriority(PRIO_DARWIN_THREAD, 0, bg_mode ? PRIO_DARWIN_BG : 0);
        RET(c, 1);
        return;
    }
    if (p != -15 && p != 15 && (p < -2 || p > 2)) { SETERR(87); RET(c, 0); return; }
    int lo = sched_get_priority_min(SCHED_OTHER), hi = sched_get_priority_max(SCHED_OTHER), mid = (lo + hi) / 2;
    int v = p == -15 ? lo : p == 15 ? hi : mid + p * (hi - mid) / 5;
    struct sched_param sp = { .sched_priority = v };
    int e = pthread_setschedparam(o->thr->pt, SCHED_OTHER, &sp);
    if (e) { SETERR(e == EPERM ? 5 : 87); RET(c, 0); return; }
    o->thr->priority = p;
    RET(c, 1);
}
static void h_GetThreadPriority(y0_ctx* c) {
    hobj* o = thread_obj(c->rcx);
    if (!o || !o->thr) { SETERR(6); RET(c, 0x7fffffff); return; }
    RET(c, (uint32_t)o->thr->priority);
}
static void h_SetThreadPriorityBoost(y0_ctx* c) { RET(c, 1); }
static void h_SetThreadDescription(y0_ctx* c) {
    W2U(c->rdx, b);
    if (c->rcx == (uint64_t)-2) pthread_setname_np(b);
    RET(c, 0);
}
static void h_GetThreadDescription(y0_ctx* c) {
    uint16_t* s = calloc(1, 2);
    *(uint64_t*)c->rdx = (uint64_t)s;
    RET(c, 0);
}
static void h_SetThreadIdealProcessor(y0_ctx* c) { RET(c, 0); }
static void h_SetThreadAffinityMask(y0_ctx* c) { RET(c, (1ull << sysconf(_SC_NPROCESSORS_ONLN)) - 1); }
static void h_SetThreadGroupAffinity(y0_ctx* c) { RET(c, 1); }
static void h_GetThreadGroupAffinity(y0_ctx* c) {
    uint8_t* a = (uint8_t*)c->rdx;
    memset(a, 0, 16);
    *(uint64_t*)a = (1ull << sysconf(_SC_NPROCESSORS_ONLN)) - 1;
    RET(c, 1);
}
static void h_QueueUserAPC(y0_ctx* c) {
    pthread_mutex_lock(&k32_dlk);
    hobj* o = thread_obj(c->rdx);
    if (!o || !o->thr || o->signaled) { pthread_mutex_unlock(&k32_dlk); SETERR(6); RET(c, 0); return; }
    k32_apc* a = calloc(1, sizeof *a);
    a->fn = c->rcx;
    a->arg = c->r8;
    k32_apc** q = &o->thr->apcs;
    while (*q) q = &(*q)->next;
    *q = a;
    pthread_cond_signal(&o->thr->cv);
    pthread_mutex_unlock(&k32_dlk);
    RET(c, 1);
}
static void h_DuplicateHandle(y0_ctx* c) {
    uint64_t src = c->rdx;
    uint64_t* out = (uint64_t*)c->r9;
    uint32_t opts = (uint32_t)ARG(c, 6);
    if (src >= 0xfffffffffffffff4ull && src <= 0xfffffffffffffff6ull) { if (out) *out = src; RET(c, 1); return; }
    pthread_mutex_lock(&k32_dlk);
    hobj* o = resolve(src);
    if (!o) { pthread_mutex_unlock(&k32_dlk); SETERR(6); RET(c, 0); return; }
    o->refs++;
    if (opts & 1) {
        hobj* old = k32_hget(src);
        if (old) { handles[src / 4] = NULL; obj_release(old); }
    }
    pthread_mutex_unlock(&k32_dlk);
    uint64_t h = k32_handle_add(o);
    if (out) *out = h;
    RET(c, 1);
}
static void h_GetHandleInformation(y0_ctx* c) {
    if (!resolve(c->rcx)) { SETERR(6); RET(c, 0); return; }
    if (c->rdx) *(uint32_t*)c->rdx = 0;
    RET(c, 1);
}
static void h_SetHandleInformation(y0_ctx* c) { RET(c, resolve(c->rcx) != NULL); }
static void h_CompareObjectHandles(y0_ctx* c) { RET(c, resolve(c->rcx) && resolve(c->rcx) == resolve(c->rdx)); }

static uint8_t tls_used[1088];
static uint64_t* tls_slot(uint64_t teb, uint32_t i, int create) {
    if (i < 64) return (uint64_t*)(teb + 0x1480 + 8 * i);
    uint64_t* exp = *(uint64_t**)(teb + 0x1780);
    if (!exp) {
        if (!create) return NULL;
        exp = calloc(1024, 8);
        *(uint64_t**)(teb + 0x1780) = exp;
    }
    return &exp[i - 64];
}
static void h_TlsAlloc(y0_ctx* c) {
    pthread_mutex_lock(&k32_dlk);
    for (uint32_t i = 0; i < 1088; i++)
        if (!tls_used[i]) {
            tls_used[i] = 1;
            for (k32_thread* t = threads; t; t = t->next) if (t->teb) { uint64_t* s = tls_slot(t->teb, i, 0); if (s) *s = 0; }
            pthread_mutex_unlock(&k32_dlk);
            RET(c, i);
            return;
        }
    pthread_mutex_unlock(&k32_dlk);
    SETERR(259);
    RET(c, 0xffffffffu);
}
static void h_TlsFree(y0_ctx* c) {
    uint32_t i = (uint32_t)c->rcx;
    if (i >= 1088 || !tls_used[i]) { SETERR(87); RET(c, 0); return; }
    pthread_mutex_lock(&k32_dlk);
    tls_used[i] = 0;
    for (k32_thread* t = threads; t; t = t->next) if (t->teb) { uint64_t* s = tls_slot(t->teb, i, 0); if (s) *s = 0; }
    pthread_mutex_unlock(&k32_dlk);
    RET(c, 1);
}
static void h_TlsGetValue(y0_ctx* c) {
    uint32_t i = (uint32_t)c->rcx;
    if (i >= 1088) { SETERR(87); RET(c, 0); return; }
    uint64_t* s = tls_slot(c->gs_base, i, 0);
    SETERR(0);
    RET(c, s ? *s : 0);
}
static void h_TlsSetValue(y0_ctx* c) {
    uint32_t i = (uint32_t)c->rcx;
    if (i >= 1088) { SETERR(87); RET(c, 0); return; }
    *tls_slot(c->gs_base, i, 1) = c->rdx;
    RET(c, 1);
}

static void h_FlsAlloc(y0_ctx* c) {
    pthread_mutex_lock(&k32_dlk);
    for (int i = 1; i < 256; i++)
        if (!fls_used[i]) {
            fls_used[i] = 1;
            fls_cb[i] = c->rcx;
            for (k32_thread* t = threads; t; t = t->next) t->fls[i] = 0;
            pthread_mutex_unlock(&k32_dlk);
            RET(c, i);
            return;
        }
    pthread_mutex_unlock(&k32_dlk);
    SETERR(259);
    RET(c, 0xffffffffu);
}
static void h_FlsFree(y0_ctx* c) {
    uint32_t i = (uint32_t)c->rcx;
    if (i >= 256 || !fls_used[i]) { SETERR(87); RET(c, 0); return; }
    k32_thread* t = k32_self();
    if (fls_cb[i] && t->fls[i]) { uint64_t a[1] = { t->fls[i] }; t->fls[i] = 0; y0_guest_call(c, fls_cb[i], 1, a); }
    pthread_mutex_lock(&k32_dlk);
    fls_used[i] = 0;
    for (k32_thread* u = threads; u; u = u->next) u->fls[i] = 0;
    pthread_mutex_unlock(&k32_dlk);
    RET(c, 1);
}
static void h_FlsSetValue(y0_ctx* c) {
    uint32_t i = (uint32_t)c->rcx;
    if (i >= 256 || !fls_used[i]) { SETERR(87); RET(c, 0); return; }
    k32_self()->fls[i] = c->rdx;
    RET(c, 1);
}
static void h_FlsGetValue(y0_ctx* c) {
    uint32_t i = (uint32_t)c->rcx;
    if (i >= 256 || !fls_used[i]) { SETERR(87); RET(c, 0); return; }
    SETERR(0);
    RET(c, k32_self()->fls[i]);
}
static void h_IsThreadAFiber(y0_ctx* c) { RET(c, 0); }

typedef struct { pthread_mutex_t m; } cs_impl;
static pthread_mutex_t* cs_mutex(uint64_t cs) {
    pthread_mutex_t** slot = (pthread_mutex_t**)cs;
    pthread_mutex_t* m = __atomic_load_n(slot, __ATOMIC_ACQUIRE);
    if (m && m != (pthread_mutex_t*)-1) return m;
    pthread_mutex_t* nm = malloc(sizeof *nm);
    pthread_mutexattr_t a;
    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(nm, &a);
    if (__atomic_compare_exchange_n(slot, &m, nm, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) return nm;
    pthread_mutex_destroy(nm);
    free(nm);
    return m;
}
static void cs_init(uint64_t cs) {
    memset((void*)cs, 0, 40);
    *(int32_t*)(cs + 8) = -1;
    cs_mutex(cs);
}
static void cs_locked(uint64_t cs) {
    uint64_t tid = k32_self()->tid;
    if (*(uint64_t*)(cs + 16) == tid) (*(int32_t*)(cs + 12))++;
    else { *(uint64_t*)(cs + 16) = tid; *(int32_t*)(cs + 12) = 1; *(int32_t*)(cs + 8) = -2; }
}
static void cs_enter(uint64_t cs) { pthread_mutex_lock(cs_mutex(cs)); cs_locked(cs); }
static void cs_leave(uint64_t cs) {
    if (--*(int32_t*)(cs + 12) <= 0) { *(int32_t*)(cs + 12) = 0; *(uint64_t*)(cs + 16) = 0; *(int32_t*)(cs + 8) = -1; }
    pthread_mutex_unlock(cs_mutex(cs));
}
static void h_InitializeCriticalSection(y0_ctx* c) { cs_init(c->rcx); }
static void h_InitializeCriticalSectionAndSpinCount(y0_ctx* c) { cs_init(c->rcx); RET(c, 1); }
static void h_InitializeCriticalSectionEx(y0_ctx* c) { cs_init(c->rcx); RET(c, 1); }
static void h_SetCriticalSectionSpinCount(y0_ctx* c) { RET(c, 0); }
static void h_DeleteCriticalSection(y0_ctx* c) {
    pthread_mutex_t* m = *(pthread_mutex_t**)c->rcx;
    if (m && m != (pthread_mutex_t*)-1) { pthread_mutex_destroy(m); free(m); }
    memset((void*)c->rcx, 0, 40);
}
static void h_EnterCriticalSection(y0_ctx* c) { cs_enter(c->rcx); }
static void h_LeaveCriticalSection(y0_ctx* c) { cs_leave(c->rcx); }
static void h_TryEnterCriticalSection(y0_ctx* c) {
    if (pthread_mutex_trylock(cs_mutex(c->rcx))) { RET(c, 0); return; }
    cs_locked(c->rcx);
    RET(c, 1);
}

static pthread_rwlock_t* srw(uint64_t p) {
    pthread_rwlock_t** slot = (pthread_rwlock_t**)p;
    pthread_rwlock_t* l = __atomic_load_n(slot, __ATOMIC_ACQUIRE);
    if (l) return l;
    pthread_rwlock_t* n = malloc(sizeof *n);
    pthread_rwlock_init(n, NULL);
    if (__atomic_compare_exchange_n(slot, &l, n, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) return n;
    pthread_rwlock_destroy(n);
    free(n);
    return l;
}
static void h_InitializeSRWLock(y0_ctx* c) { *(uint64_t*)c->rcx = 0; }
static void h_AcquireSRWLockExclusive(y0_ctx* c) { pthread_rwlock_wrlock(srw(c->rcx)); }
static void h_AcquireSRWLockShared(y0_ctx* c) { pthread_rwlock_rdlock(srw(c->rcx)); }
static void h_ReleaseSRWLockExclusive(y0_ctx* c) { pthread_rwlock_unlock(srw(c->rcx)); }
static void h_ReleaseSRWLockShared(y0_ctx* c) { pthread_rwlock_unlock(srw(c->rcx)); }
static void h_TryAcquireSRWLockExclusive(y0_ctx* c) { RET(c, pthread_rwlock_trywrlock(srw(c->rcx)) == 0); }
static void h_TryAcquireSRWLockShared(y0_ctx* c) { RET(c, pthread_rwlock_tryrdlock(srw(c->rcx)) == 0); }

typedef struct { pthread_mutex_t m; pthread_cond_t cv; uint64_t seq; } cv_impl;
static cv_impl* cvp(uint64_t p) {
    cv_impl** slot = (cv_impl**)p;
    cv_impl* v = __atomic_load_n(slot, __ATOMIC_ACQUIRE);
    if (v) return v;
    cv_impl* n = calloc(1, sizeof *n);
    pthread_mutex_init(&n->m, NULL);
    pthread_cond_init(&n->cv, NULL);
    if (__atomic_compare_exchange_n(slot, &v, n, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) return n;
    free(n);
    return v;
}
static int cv_sleep(uint64_t cvaddr, uint32_t ms, void (*unlock)(uint64_t), void (*lock)(uint64_t), uint64_t lk) {
    cv_impl* v = cvp(cvaddr);
    k32_drain_pool();
    pthread_mutex_lock(&v->m);
    uint64_t seq = v->seq;
    unlock(lk);
    int timed_out = 0;
    struct timespec dl, rel;
    if (ms != 0xffffffffu) abs_deadline(&dl, ms);
    while (v->seq == seq) {
        if (ms == 0xffffffffu) pthread_cond_wait(&v->cv, &v->m);
        else {
            if (!remaining(&dl, &rel)) { timed_out = 1; break; }
            pthread_cond_timedwait_relative_np(&v->cv, &v->m, &rel);
        }
    }
    pthread_mutex_unlock(&v->m);
    lock(lk);
    if (timed_out) { SETERR(1460); return 0; }
    return 1;
}
static void srw_unlock(uint64_t l) { pthread_rwlock_unlock(srw(l)); }
static void srw_lock_x(uint64_t l) { pthread_rwlock_wrlock(srw(l)); }
static void srw_lock_s(uint64_t l) { pthread_rwlock_rdlock(srw(l)); }
static void h_InitializeConditionVariable(y0_ctx* c) { *(uint64_t*)c->rcx = 0; }
static void h_SleepConditionVariableCS(y0_ctx* c) { RET(c, cv_sleep(c->rcx, (uint32_t)c->r8, cs_leave, cs_enter, c->rdx)); }
static void h_SleepConditionVariableSRW(y0_ctx* c) { RET(c, cv_sleep(c->rcx, (uint32_t)c->r8, srw_unlock, ((uint32_t)c->r9 & 1) ? srw_lock_s : srw_lock_x, c->rdx)); }
static void cv_wake(uint64_t p, int all) {
    cv_impl* v = cvp(p);
    pthread_mutex_lock(&v->m);
    v->seq++;
    if (all) pthread_cond_broadcast(&v->cv); else pthread_cond_signal(&v->cv);
    pthread_mutex_unlock(&v->m);
}
static void h_WakeConditionVariable(y0_ctx* c) { cv_wake(c->rcx, 0); }
static void h_WakeAllConditionVariable(y0_ctx* c) { cv_wake(c->rcx, 1); }

static pthread_mutex_t once_m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t once_cv = PTHREAD_COND_INITIALIZER;
static void h_InitOnceInitialize(y0_ctx* c) { *(uint64_t*)c->rcx = 0; }
static void h_InitOnceExecuteOnce(y0_ctx* c) {
    uint64_t* once = (uint64_t*)c->rcx;
    pthread_mutex_lock(&once_m);
    while (*once == 1) pthread_cond_wait(&once_cv, &once_m);
    if (*once & 2) {
        pthread_mutex_unlock(&once_m);
        if (c->r9) *(uint64_t*)c->r9 = *once & ~3ull;
        RET(c, 1);
        return;
    }
    *once = 1;
    pthread_mutex_unlock(&once_m);
    uint64_t ctx = 0;
    uint64_t a[3] = { c->rcx, c->r8, (uint64_t)&ctx };
    int ok = (int)(uint32_t)y0_guest_call(c, c->rdx, 3, a);
    pthread_mutex_lock(&once_m);
    *once = ok ? ((ctx & ~3ull) | 2) : 0;
    pthread_cond_broadcast(&once_cv);
    pthread_mutex_unlock(&once_m);
    if (ok && c->r9) *(uint64_t*)c->r9 = ctx & ~3ull;
    RET(c, ok);
}
static void h_InitOnceBeginInitialize(y0_ctx* c) {
    uint64_t* once = (uint64_t*)c->rcx;
    uint32_t flags = (uint32_t)c->rdx;
    pthread_mutex_lock(&once_m);
    if (flags & 2) {
        int done = (*once & 2) != 0;
        pthread_mutex_unlock(&once_m);
        if (!done) { SETERR(31); RET(c, 0); return; }
        *(uint32_t*)c->r8 = 0;
        if (c->r9) *(uint64_t*)c->r9 = *once & ~3ull;
        RET(c, 1);
        return;
    }
    while (*once == 1) pthread_cond_wait(&once_cv, &once_m);
    if (*once & 2) {
        pthread_mutex_unlock(&once_m);
        *(uint32_t*)c->r8 = 0;
        if (c->r9) *(uint64_t*)c->r9 = *once & ~3ull;
        RET(c, 1);
        return;
    }
    *once = 1;
    pthread_mutex_unlock(&once_m);
    *(uint32_t*)c->r8 = 1;
    RET(c, 1);
}
static void h_InitOnceComplete(y0_ctx* c) {
    uint64_t* once = (uint64_t*)c->rcx;
    pthread_mutex_lock(&once_m);
    *once = ((uint32_t)c->rdx & 4) ? 0 : ((c->r8 & ~3ull) | 2);
    pthread_cond_broadcast(&once_cv);
    pthread_mutex_unlock(&once_m);
    RET(c, 1);
}

static struct { pthread_mutex_t m; pthread_cond_t cv; } addr_b[64];
static pthread_once_t addr_once = PTHREAD_ONCE_INIT;
static void addr_init(void) { for (int i = 0; i < 64; i++) { pthread_mutex_init(&addr_b[i].m, NULL); pthread_cond_init(&addr_b[i].cv, NULL); } }
static int addr_bucket(uint64_t a) { pthread_once(&addr_once, addr_init); return (int)((a >> 3) * 0x9E3779B97F4A7C15ull >> 58); }
static void h_WaitOnAddress(y0_ctx* c) {
    uint64_t a = c->rcx, cmp = c->rdx, sz = c->r8;
    uint32_t ms = (uint32_t)c->r9;
    int b = addr_bucket(a);
    pthread_mutex_lock(&addr_b[b].m);
    if (memcmp((void*)a, (void*)cmp, sz)) { pthread_mutex_unlock(&addr_b[b].m); RET(c, 1); return; }
    int r;
    if (ms == 0xffffffffu) r = pthread_cond_wait(&addr_b[b].cv, &addr_b[b].m);
    else { struct timespec rel = { ms / 1000, (long)(ms % 1000) * 1000000 }; r = pthread_cond_timedwait_relative_np(&addr_b[b].cv, &addr_b[b].m, &rel); }
    pthread_mutex_unlock(&addr_b[b].m);
    if (r == ETIMEDOUT) { SETERR(1460); RET(c, 0); return; }
    RET(c, 1);
}
static void wake_addr(uint64_t a) {
    int b = addr_bucket(a);
    pthread_mutex_lock(&addr_b[b].m);
    pthread_cond_broadcast(&addr_b[b].cv);
    pthread_mutex_unlock(&addr_b[b].m);
}
static void h_WakeByAddressSingle(y0_ctx* c) { wake_addr(c->rcx); }
static void h_WakeByAddressAll(y0_ctx* c) { wake_addr(c->rcx); }

static pthread_mutex_t slist_m = PTHREAD_MUTEX_INITIALIZER;
static void h_InitializeSListHead(y0_ctx* c) { memset((void*)c->rcx, 0, 16); }
static void h_InterlockedPushEntrySList(y0_ctx* c) {
    uint64_t* h = (uint64_t*)c->rcx;
    pthread_mutex_lock(&slist_m);
    uint64_t old = h[1];
    *(uint64_t*)c->rdx = old;
    h[1] = c->rdx;
    h[0] = ((h[0] & 0xffff) + 1) | (((h[0] >> 16) + 1) << 16);
    pthread_mutex_unlock(&slist_m);
    RET(c, old);
}
static void h_InterlockedPopEntrySList(y0_ctx* c) {
    uint64_t* h = (uint64_t*)c->rcx;
    pthread_mutex_lock(&slist_m);
    uint64_t top = h[1];
    if (top) { h[1] = *(uint64_t*)top; h[0] = ((h[0] & 0xffff) - 1) | (((h[0] >> 16) + 1) << 16); }
    pthread_mutex_unlock(&slist_m);
    RET(c, top);
}
static void h_InterlockedFlushSList(y0_ctx* c) {
    uint64_t* h = (uint64_t*)c->rcx;
    pthread_mutex_lock(&slist_m);
    uint64_t top = h[1];
    h[1] = 0;
    h[0] &= ~0xffffull;
    pthread_mutex_unlock(&slist_m);
    RET(c, top);
}
static void h_QueryDepthSList(y0_ctx* c) { RET(c, *(uint16_t*)c->rcx); }
static void h_InterlockedPushListSListEx(y0_ctx* c) {
    uint64_t* h = (uint64_t*)c->rcx;
    pthread_mutex_lock(&slist_m);
    uint64_t old = h[1];
    *(uint64_t*)c->r8 = old;
    h[1] = c->rdx;
    h[0] = ((h[0] & 0xffff) + (uint32_t)c->r9) | (((h[0] >> 16) + 1) << 16);
    pthread_mutex_unlock(&slist_m);
    RET(c, old);
}

typedef struct pool_item { struct pool_item* next; void (*fn)(void*); void* arg; } pool_item;
static pool_item* pool_head, ** pool_tail = &pool_head;
static pthread_mutex_t pool_m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t pool_cv = PTHREAD_COND_INITIALIZER;
static int pool_threads, pool_idle;

typedef struct { void (*fn)(void*); void* arg; } host_start;
static void* host_thread_main(void* p) {
    host_start hs = *(host_start*)p;
    free(p);
    guest_ctx(2u << 20);
    k32_self()->teb = y0_tls_ctx->gs_base;
    thread_pool = objc_autoreleasePoolPush();
    hs.fn(hs.arg);
    return NULL;
}
uint64_t k32_start_host_thread(void (*fn)(void*), void* arg) {
    host_start* hs = malloc(sizeof *hs);
    hs->fn = fn;
    hs->arg = arg;
    pthread_attr_t a;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, 8 << 20);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    pthread_t th;
    pthread_create(&th, &a, host_thread_main, hs);
    return 1;
}
static void pool_worker(void* arg) {
    (void)arg;
    for (;;) {
        pthread_mutex_lock(&pool_m);
        pool_idle++;
        while (!pool_head) pthread_cond_wait(&pool_cv, &pool_m);
        pool_idle--;
        pool_item* it = pool_head;
        pool_head = it->next;
        if (!pool_head) pool_tail = &pool_head;
        pthread_mutex_unlock(&pool_m);
        it->fn(it->arg);
        free(it);
        k32_drain_pool();
    }
}
void k32_pool_submit(void (*fn)(void*), void* arg) {
    pool_item* it = calloc(1, sizeof *it);
    it->fn = fn;
    it->arg = arg;
    pthread_mutex_lock(&pool_m);
    *pool_tail = it;
    pool_tail = &it->next;
    int spawn = pool_idle == 0 && pool_threads < 64;
    if (spawn) pool_threads++;
    pthread_cond_signal(&pool_cv);
    pthread_mutex_unlock(&pool_m);
    if (spawn) k32_start_host_thread(pool_worker, NULL);
}

static uint8_t tp_instance[64];
typedef struct { uint64_t fn, ctx; int pending, closed; int kind; uint64_t handle; pthread_mutex_t m; pthread_cond_t cv; ktimer* tm; } tp_obj;
static tp_obj* tp_new(uint64_t fn, uint64_t ctx, int kind) {
    tp_obj* w = calloc(1, sizeof *w);
    w->fn = fn;
    w->ctx = ctx;
    w->kind = kind;
    pthread_mutex_init(&w->m, NULL);
    pthread_cond_init(&w->cv, NULL);
    return w;
}
static void tp_run(void* p) {
    tp_obj* w = p;
    uint64_t a[4] = { (uint64_t)tp_instance, w->ctx, (uint64_t)w, 0 };
    y0_guest_call(y0_tls_ctx, w->fn, w->kind == 2 ? 4 : 3, a);
    pthread_mutex_lock(&w->m);
    w->pending--;
    pthread_cond_broadcast(&w->cv);
    pthread_mutex_unlock(&w->m);
}
static void tp_submit(tp_obj* w) {
    pthread_mutex_lock(&w->m);
    w->pending++;
    pthread_mutex_unlock(&w->m);
    k32_pool_submit(tp_run, w);
}
static void tp_wait(tp_obj* w) {
    pthread_mutex_lock(&w->m);
    while (w->pending) pthread_cond_wait(&w->cv, &w->m);
    pthread_mutex_unlock(&w->m);
}
static void h_CreateThreadpoolWork(y0_ctx* c) { RET(c, tp_new(c->rcx, c->rdx, 0)); }
static void h_SubmitThreadpoolWork(y0_ctx* c) { tp_submit((tp_obj*)c->rcx); }
static void h_WaitForThreadpoolWorkCallbacks(y0_ctx* c) { tp_wait((tp_obj*)c->rcx); }
static void h_CloseThreadpoolWork(y0_ctx* c) { (void)c; }
static void h_TrySubmitThreadpoolCallback(y0_ctx* c) {
    tp_obj* w = tp_new(c->rcx, c->rdx, 1);
    pthread_mutex_lock(&w->m);
    w->pending++;
    pthread_mutex_unlock(&w->m);
    k32_pool_submit(tp_run, w);
    RET(c, 1);
}
static void tp_timer_fire(ktimer* t) { tp_submit((tp_obj*)t->arg); }
static void h_CreateThreadpoolTimer(y0_ctx* c) { RET(c, tp_new(c->rcx, c->rdx, 0)); }
static void h_SetThreadpoolTimer(y0_ctx* c) {
    tp_obj* w = (tp_obj*)c->rcx;
    pthread_mutex_lock(&k32_dlk);
    if (w->tm) { timer_unlink(w->tm); free(w->tm); w->tm = NULL; }
    if (c->rdx) {
        ktimer* t = calloc(1, sizeof *t);
        t->due_ns = due_to_ns(*(int64_t*)c->rdx);
        t->period_ms = (int32_t)c->r8;
        t->fire = tp_timer_fire;
        t->arg = w;
        w->tm = t;
        timer_arm(t);
    }
    pthread_mutex_unlock(&k32_dlk);
}
static void h_IsThreadpoolTimerSet(y0_ctx* c) { RET(c, ((tp_obj*)c->rcx)->tm != NULL); }
static void h_WaitForThreadpoolTimerCallbacks(y0_ctx* c) { tp_wait((tp_obj*)c->rcx); }
static void h_CloseThreadpoolTimer(y0_ctx* c) {
    tp_obj* w = (tp_obj*)c->rcx;
    pthread_mutex_lock(&k32_dlk);
    if (w->tm) { timer_unlink(w->tm); free(w->tm); w->tm = NULL; }
    pthread_mutex_unlock(&k32_dlk);
}
typedef struct { tp_obj* w; uint64_t h; uint32_t ms; } tp_waitjob;
static void tp_wait_thread(void* p) {
    tp_waitjob* j = p;
    uint32_t r = k32_wait(1, &j->h, 0, j->ms, 0);
    uint64_t a[4] = { (uint64_t)tp_instance, j->w->ctx, (uint64_t)j->w, r == 0x102 ? 0x102 : 0 };
    y0_guest_call(y0_tls_ctx, j->w->fn, 4, a);
    pthread_mutex_lock(&j->w->m);
    j->w->pending--;
    pthread_cond_broadcast(&j->w->cv);
    pthread_mutex_unlock(&j->w->m);
    free(j);
}
static void h_CreateThreadpoolWait(y0_ctx* c) { RET(c, tp_new(c->rcx, c->rdx, 2)); }
static void h_SetThreadpoolWait(y0_ctx* c) {
    if (!c->rdx) return;
    tp_waitjob* j = calloc(1, sizeof *j);
    j->w = (tp_obj*)c->rcx;
    j->h = c->rdx;
    j->ms = 0xffffffffu;
    if (c->r8) { int64_t d = *(int64_t*)c->r8; j->ms = d < 0 ? (uint32_t)(-d / 10000) : 0; }
    pthread_mutex_lock(&j->w->m);
    j->w->pending++;
    pthread_mutex_unlock(&j->w->m);
    k32_pool_submit(tp_wait_thread, j);
}
static void h_WaitForThreadpoolWaitCallbacks(y0_ctx* c) { (void)c; }
static void h_CloseThreadpoolWait(y0_ctx* c) { (void)c; }
static void h_CreateThreadpool(y0_ctx* c) { RET(c, calloc(1, 64)); }
static void h_SetThreadpoolThreadMaximum(y0_ctx* c) { (void)c; }
static void h_SetThreadpoolThreadMinimum(y0_ctx* c) { RET(c, 1); }
static void h_CloseThreadpool(y0_ctx* c) { (void)c; }
static void h_CreateThreadpoolCleanupGroup(y0_ctx* c) { RET(c, calloc(1, 64)); }
static void h_CloseThreadpoolCleanupGroupMembers(y0_ctx* c) { (void)c; }
static void h_CloseThreadpoolCleanupGroup(y0_ctx* c) { (void)c; }
static void h_CallbackMayRunLong(y0_ctx* c) { RET(c, 1); }
static void h_SetEventWhenCallbackReturns(y0_ctx* c) { event_op(c->rdx, 1); }

typedef struct { uint64_t obj, fn, ctx, cancel, completion; uint32_t ms, flags; int refs, running, finished; } reg_wait;
static pthread_mutex_t rw_m = PTHREAD_MUTEX_INITIALIZER;
static void rw_release(reg_wait* w) {
    if (--w->refs) return;
    k32_close(w->cancel);
    free(w);
}
static void rw_thread(void* p) {
    reg_wait* w = p;
    for (;;) {
        uint64_t hs[2] = { w->cancel, w->obj };
        uint32_t r = k32_wait(2, hs, 0, w->ms, 0);
        if (r != 1 && r != 0x102) break;
        pthread_mutex_lock(&rw_m);
        w->running = 1;
        pthread_mutex_unlock(&rw_m);
        uint64_t a[2] = { w->ctx, r == 0x102 };
        y0_guest_call(y0_tls_ctx, w->fn, 2, a);
        pthread_mutex_lock(&rw_m);
        w->running = 0;
        pthread_mutex_unlock(&rw_m);
        if (w->flags & 8) break;
    }
    pthread_mutex_lock(&rw_m);
    w->finished = 1;
    if (w->completion) event_op(w->completion, 1);
    rw_release(w);
    pthread_mutex_unlock(&rw_m);
}
static void h_RegisterWaitForSingleObject(y0_ctx* c) {
    if (!c->rcx || !k32_hget(c->rdx)) { SETERR(6); RET(c, 0); return; }
    reg_wait* w = calloc(1, sizeof *w);
    w->obj = c->rdx;
    w->fn = c->r8;
    w->ctx = c->r9;
    w->ms = (uint32_t)ARG(c, 4);
    w->flags = (uint32_t)ARG(c, 5);
    w->cancel = make_event(1, 0, NULL, 0);
    w->refs = 2;
    *(uint64_t*)c->rcx = (uint64_t)w;
    k32_start_host_thread(rw_thread, w);
    RET(c, 1);
}
static void unregister_wait(y0_ctx* c, uint64_t h, uint64_t completion) {
    reg_wait* w = (reg_wait*)h;
    if (!w) { SETERR(6); RET(c, 0); return; }
    int blocking = completion == (uint64_t)-1;
    pthread_mutex_lock(&rw_m);
    int busy = w->running;
    if (w->finished) { if (completion && !blocking) event_op(completion, 1); }
    else w->completion = blocking ? 0 : completion;
    event_op(w->cancel, 1);
    if (blocking) {
        w->refs++;
        pthread_mutex_unlock(&rw_m);
        while (!__atomic_load_n(&w->finished, __ATOMIC_ACQUIRE)) usleep(200);
        pthread_mutex_lock(&rw_m);
        rw_release(w);
        busy = 0;
    }
    rw_release(w);
    pthread_mutex_unlock(&rw_m);
    if (busy && !completion) { SETERR(997); RET(c, 0); return; }
    RET(c, 1);
}
static void h_UnregisterWait(y0_ctx* c) { unregister_wait(c, c->rcx, 0); }
static void h_UnregisterWaitEx(y0_ctx* c) { unregister_wait(c, c->rcx, c->rdx); }
static __thread uint32_t stack_guarantee;
static void h_SetThreadStackGuarantee(y0_ctx* c) {
    uint32_t* p = (uint32_t*)c->rcx;
    uint32_t old = stack_guarantee;
    if (*p > stack_guarantee) stack_guarantee = (*p + 0xfff) & ~0xfffu;
    *p = old;
    RET(c, 1);
}
static void h_FlushProcessWriteBuffers(y0_ctx* c) {
    static uint8_t* page;
    static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&m);
    if (!page) page = mmap(NULL, 16384, PROT_NONE, MAP_PRIVATE | MAP_ANON, -1, 0);
    mprotect(page, 16384, PROT_READ | PROT_WRITE);
    __atomic_add_fetch(page, 1, __ATOMIC_SEQ_CST);
    mprotect(page, 16384, PROT_NONE);
    pthread_mutex_unlock(&m);
}
typedef struct { uint64_t fn, arg; } qwi_job;
static void qwi_run(void* p) {
    qwi_job* j = p;
    uint64_t a[1] = { j->arg };
    y0_guest_call(y0_tls_ctx, j->fn, 1, a);
    free(j);
}
static void h_QueueUserWorkItem(y0_ctx* c) {
    qwi_job* j = malloc(sizeof *j);
    j->fn = c->rcx;
    j->arg = c->rdx;
    k32_pool_submit(qwi_run, j);
    RET(c, 1);
}
typedef struct { ktimer* t; uint64_t fn, arg; int running; uint32_t flags; } tq_timer;
static void tq_run(void* p) {
    tq_timer* q = p;
    uint64_t a[2] = { q->arg, 1 };
    y0_guest_call(y0_tls_ctx, q->fn, 2, a);
    __atomic_fetch_sub(&q->running, 1, __ATOMIC_ACQ_REL);
}
static void tq_fire(ktimer* t) {
    tq_timer* q = t->arg;
    __atomic_fetch_add(&q->running, 1, __ATOMIC_ACQ_REL);
    k32_pool_submit(tq_run, q);
}
static void h_CreateTimerQueue(y0_ctx* c) { RET(c, calloc(1, 16)); }
static void h_CreateTimerQueueTimer(y0_ctx* c) {
    tq_timer* q = calloc(1, sizeof *q);
    q->fn = c->r8;
    q->arg = c->r9;
    q->flags = (uint32_t)ARG(c, 6);
    ktimer* t = calloc(1, sizeof *t);
    t->due_ns = mono_ns() + (uint64_t)(uint32_t)ARG(c, 4) * 1000000ull;
    t->period_ms = (uint32_t)ARG(c, 5);
    t->fire = tq_fire;
    t->arg = q;
    q->t = t;
    pthread_mutex_lock(&k32_dlk);
    timer_arm(t);
    pthread_mutex_unlock(&k32_dlk);
    *(uint64_t*)c->rcx = (uint64_t)q;
    RET(c, 1);
}
static void h_ChangeTimerQueueTimer(y0_ctx* c) {
    tq_timer* q = (tq_timer*)c->rdx;
    pthread_mutex_lock(&k32_dlk);
    timer_unlink(q->t);
    q->t->due_ns = mono_ns() + (uint64_t)(uint32_t)c->r8 * 1000000ull;
    q->t->period_ms = (uint32_t)c->r9;
    timer_arm(q->t);
    pthread_mutex_unlock(&k32_dlk);
    RET(c, 1);
}
static void h_DeleteTimerQueueTimer(y0_ctx* c) {
    tq_timer* q = (tq_timer*)c->rdx;
    pthread_mutex_lock(&k32_dlk);
    timer_unlink(q->t);
    pthread_mutex_unlock(&k32_dlk);
    if (c->r8 == INVALID_HANDLE) while (__atomic_load_n(&q->running, __ATOMIC_ACQUIRE)) sched_yield();
    else if (c->r8) event_op(c->r8, 1);
    RET(c, 1);
}
static void h_DeleteTimerQueueEx(y0_ctx* c) { RET(c, 1); }
static void h_DeleteTimerQueue(y0_ctx* c) { RET(c, 1); }

static void h_GetLastError(y0_ctx* c) { RET(c, k32_last_error); }
static void h_SetLastError(y0_ctx* c) { k32_last_error = (uint32_t)c->rcx; }
static void h_RestoreLastError(y0_ctx* c) { k32_last_error = (uint32_t)c->rcx; }

static uint8_t peb[0x1000] __attribute__((aligned(16)));
static uint8_t proc_params[0x400] __attribute__((aligned(16)));
uint64_t y0_k32_peb(void) { return (uint64_t)peb; }

uint64_t y0_new_teb(uint64_t stack_base, uint64_t stack_limit) {
    uint8_t* t = calloc(1, 0x2000);
    uint64_t self = (uint64_t)t, pebp = (uint64_t)peb;
    uint64_t pid = (uint64_t)getpid(), tid = me ? me->tid : 0;
    memcpy(t + 0x08, &stack_base, 8);
    memcpy(t + 0x10, &stack_limit, 8);
    memcpy(t + 0x30, &self, 8);
    memcpy(t + 0x40, &pid, 8);
    memcpy(t + 0x48, &tid, 8);
    memcpy(t + 0x60, &pebp, 8);
    uint64_t base = y0_main.image_base;
    memcpy(peb + 0x10, &base, 8);
    uint64_t heap = 0x100000;
    memcpy(peb + 0x30, &heap, 8);
    uint64_t pp = (uint64_t)proc_params;
    memcpy(peb + 0x20, &pp, 8);
    *(uint32_t*)proc_params = *(uint32_t*)(proc_params + 4) = sizeof proc_params;
    *(uint32_t*)(proc_params + 8) = 1;
    static uint8_t loader_lock[40] = { [8] = 0xff, [9] = 0xff, [10] = 0xff, [11] = 0xff };
    uint64_t llp = (uint64_t)loader_lock;
    memcpy(peb + 0x110, &llp, 8);
    *(uint32_t*)(peb + 0x118) = 10;
    *(uint32_t*)(peb + 0x11c) = 0;
    *(uint16_t*)(peb + 0x120) = 19045;
    *(uint32_t*)(peb + 0xb8) = (uint32_t)sysconf(_SC_NPROCESSORS_ONLN);
    if (me) me->teb = self;
    return self;
}

#define X(n) { "kernel32", #n, h_##n },
const y0_export y0_k32obj_exports[] = {
    X(CloseHandle) X(WaitForSingleObject) X(WaitForSingleObjectEx) X(WaitForMultipleObjects) X(WaitForMultipleObjectsEx)
    X(SignalObjectAndWait) X(Sleep) X(SleepEx) X(SwitchToThread) X(CreateEventA) X(CreateEventW) X(CreateEventExA) X(CreateEventExW)
    X(OpenEventA) X(OpenEventW) X(SetEvent) X(ResetEvent) X(PulseEvent) X(CreateSemaphoreA) X(CreateSemaphoreW) X(CreateSemaphoreExW)
    X(OpenSemaphoreW) X(ReleaseSemaphore) X(CreateMutexA) X(CreateMutexW) X(CreateMutexExW) X(OpenMutexW) X(ReleaseMutex)
    X(CreateWaitableTimerA) X(CreateWaitableTimerW) X(CreateWaitableTimerExW) X(SetWaitableTimer) X(SetWaitableTimerEx)
    X(CancelWaitableTimer) X(CreateThread) X(ExitThread) X(ResumeThread) X(SuspendThread) X(GetThreadContext) X(GetExitCodeThread)
    X(GetThreadId) X(OpenThread) X(GetCurrentThreadId) X(GetCurrentThread) X(GetCurrentProcess) X(GetCurrentProcessId) X(GetProcessId)
    X(GetCurrentProcessorNumber) X(SetThreadPriority) X(GetThreadPriority) X(SetThreadPriorityBoost) X(SetThreadDescription)
    X(GetThreadDescription) X(SetThreadIdealProcessor) X(SetThreadAffinityMask) X(SetThreadGroupAffinity) X(GetThreadGroupAffinity)
    X(QueueUserAPC) X(DuplicateHandle) X(GetHandleInformation) X(SetHandleInformation) X(CompareObjectHandles) X(TlsAlloc) X(TlsFree)
    X(TlsGetValue) X(TlsSetValue) X(FlsAlloc) X(FlsFree) X(FlsSetValue) X(FlsGetValue) X(IsThreadAFiber) X(InitializeCriticalSection)
    X(InitializeCriticalSectionAndSpinCount) X(InitializeCriticalSectionEx) X(SetCriticalSectionSpinCount) X(DeleteCriticalSection)
    X(EnterCriticalSection) X(LeaveCriticalSection) X(TryEnterCriticalSection) X(InitializeSRWLock) X(AcquireSRWLockExclusive)
    X(AcquireSRWLockShared) X(ReleaseSRWLockExclusive) X(ReleaseSRWLockShared) X(TryAcquireSRWLockExclusive) X(TryAcquireSRWLockShared)
    X(InitializeConditionVariable) X(SleepConditionVariableCS) X(SleepConditionVariableSRW) X(WakeConditionVariable)
    X(WakeAllConditionVariable) X(InitOnceInitialize) X(InitOnceExecuteOnce) X(InitOnceBeginInitialize) X(InitOnceComplete)
    X(WaitOnAddress) X(WakeByAddressSingle) X(WakeByAddressAll) X(InitializeSListHead) X(InterlockedPushEntrySList)
    X(InterlockedPopEntrySList) X(InterlockedFlushSList) X(QueryDepthSList) X(InterlockedPushListSListEx) X(CreateThreadpoolWork)
    X(SubmitThreadpoolWork) X(WaitForThreadpoolWorkCallbacks) X(CloseThreadpoolWork) X(TrySubmitThreadpoolCallback)
    X(CreateThreadpoolTimer) X(SetThreadpoolTimer) X(IsThreadpoolTimerSet) X(WaitForThreadpoolTimerCallbacks) X(CloseThreadpoolTimer)
    X(RegisterWaitForSingleObject) X(UnregisterWait) X(UnregisterWaitEx) X(SetThreadStackGuarantee) X(FlushProcessWriteBuffers)
    X(CreateThreadpoolWait) X(SetThreadpoolWait) X(WaitForThreadpoolWaitCallbacks) X(CloseThreadpoolWait) X(CreateThreadpool)
    X(SetThreadpoolThreadMaximum) X(SetThreadpoolThreadMinimum) X(CloseThreadpool) X(CreateThreadpoolCleanupGroup)
    X(CloseThreadpoolCleanupGroupMembers) X(CloseThreadpoolCleanupGroup) X(CallbackMayRunLong) X(SetEventWhenCallbackReturns)
    X(QueueUserWorkItem) X(CreateTimerQueue) X(CreateTimerQueueTimer) X(ChangeTimerQueueTimer) X(DeleteTimerQueueTimer)
    X(DeleteTimerQueueEx) X(DeleteTimerQueue) X(GetLastError) X(SetLastError) X(RestoreLastError)
};
const size_t y0_k32obj_nexports = sizeof y0_k32obj_exports / sizeof y0_k32obj_exports[0];
