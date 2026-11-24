#include "k32.h"
#include <AudioToolbox/AudioToolbox.h>
#include <string.h>
#include <time.h>

void y0_post_message(uint64_t hwnd, uint32_t msg, uint64_t wp, uint64_t lp);

static uint32_t mm_now(void) { return (uint32_t)(clock_gettime_nsec_np(CLOCK_MONOTONIC) / 1000000ull); }
static void h_timeGetTime(y0_ctx* c) { RET(c, mm_now()); }
static void h_timeGetSystemTime(y0_ctx* c) {
    uint8_t* t = (uint8_t*)c->rcx;
    if (!t || (uint32_t)c->rdx < 8) { RET(c, 11); return; }
    *(uint32_t*)t = 1;
    *(uint32_t*)(t + 4) = mm_now();
    RET(c, 0);
}
static void h_timeGetDevCaps(y0_ctx* c) {
    uint32_t* t = (uint32_t*)c->rcx;
    if (!t || (uint32_t)c->rdx < 8) { RET(c, 97); return; }
    t[0] = 1;
    t[1] = 1000000;
    RET(c, 0);
}
static _Atomic int periods;
static void h_timeBeginPeriod(y0_ctx* c) { uint32_t p = (uint32_t)c->rcx; if (p < 1 || p > 1000000) { RET(c, 97); return; } periods++; RET(c, 0); }
static void h_timeEndPeriod(y0_ctx* c) {
    uint32_t p = (uint32_t)c->rcx;
    if (p < 1 || p > 1000000 || periods <= 0) { RET(c, 97); return; }
    periods--;
    RET(c, 0);
}

typedef struct { uint32_t id, delay, flags; uint64_t cb, user; double due; int alive; } mmtimer;
static mmtimer mmt[64];
static uint32_t mmt_next = 1;
static pthread_mutex_t mmt_m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t mmt_cv = PTHREAD_COND_INITIALIZER;
static int mmt_thread, mmt_busy;
static uint32_t mmt_running;
static double sec_now(void) { return clock_gettime_nsec_np(CLOCK_MONOTONIC) / 1e9; }
static void mmt_main(void* arg) {
    (void)arg;
    pthread_mutex_lock(&mmt_m);
    for (;;) {
        double now = sec_now(), next = now + 1;
        int fired = 0;
        for (int i = 0; i < 64; i++) {
            mmtimer* t = &mmt[i];
            if (!t->alive) continue;
            if (t->due <= now) {
                mmtimer copy = *t;
                if (t->flags & 1) t->due += t->delay / 1000.0;
                else t->alive = 0;
                if (t->due < now) t->due = now + t->delay / 1000.0;
                mmt_busy = 1;
                mmt_running = copy.id;
                pthread_mutex_unlock(&mmt_m);
                if (copy.flags & 0x30) {
                    hobj* o = k32_hget(copy.cb);
                    if (o) k32_signal(o);
                } else {
                    uint64_t a[5] = { copy.id, 0, copy.user, 0, 0 };
                    y0_guest_call(y0_tls_ctx, copy.cb, 5, a);
                }
                pthread_mutex_lock(&mmt_m);
                mmt_busy = 0;
                mmt_running = 0;
                pthread_cond_broadcast(&mmt_cv);
                fired = 1;
                break;
            }
            if (t->due < next) next = t->due;
        }
        if (fired) continue;
        double w = next - sec_now();
        if (w > 0) {
            struct timespec ts;
            clock_gettime(CLOCK_REALTIME, &ts);
            uint64_t ns = (uint64_t)ts.tv_nsec + (uint64_t)(w * 1e9);
            ts.tv_sec += (time_t)(ns / 1000000000ull);
            ts.tv_nsec = (long)(ns % 1000000000ull);
            pthread_cond_timedwait(&mmt_cv, &mmt_m, &ts);
        }
    }
}
static void h_timeSetEvent(y0_ctx* c) {
    uint32_t delay = (uint32_t)c->rcx, flags = (uint32_t)ARG(c, 4);
    if (delay < 1 || delay > 1000000) { RET(c, 0); return; }
    pthread_mutex_lock(&mmt_m);
    mmtimer* t = NULL;
    for (int i = 0; i < 64; i++) if (!mmt[i].alive) { t = &mmt[i]; break; }
    if (!t) { pthread_mutex_unlock(&mmt_m); RET(c, 0); return; }
    t->id = mmt_next++;
    t->delay = delay;
    t->flags = flags;
    t->cb = c->r8;
    t->user = c->r9;
    t->due = sec_now() + delay / 1000.0;
    t->alive = 1;
    uint32_t id = t->id;
    if (!mmt_thread) { mmt_thread = 1; k32_start_host_thread(mmt_main, NULL); }
    pthread_cond_broadcast(&mmt_cv);
    pthread_mutex_unlock(&mmt_m);
    RET(c, id);
}
static void h_timeKillEvent(y0_ctx* c) {
    uint32_t id = (uint32_t)c->rcx;
    pthread_mutex_lock(&mmt_m);
    int ok = 0;
    for (int i = 0; i < 64; i++) if (mmt[i].alive && mmt[i].id == id) { mmt[i].alive = 0; ok = 1; }
    if (ok && y0_tls_ctx) while (mmt_busy && mmt_running == id) pthread_cond_wait(&mmt_cv, &mmt_m);
    pthread_cond_broadcast(&mmt_cv);
    pthread_mutex_unlock(&mmt_m);
    RET(c, ok ? 0 : 11);
}

enum { WHDR_DONE = 1, WHDR_PREPARED = 2, WHDR_BEGINLOOP = 4, WHDR_ENDLOOP = 8, WHDR_INQUEUE = 0x10 };
typedef struct wdone { struct wdone* next; uint64_t hdr; } wdone;
typedef struct {
    AudioQueueRef q;
    uint32_t cbtype;
    uint64_t cb, inst;
    int started, paused, closing, pending;
    uint64_t bytes_done;
    uint32_t block, rate;
    uint32_t volume;
    pthread_mutex_t m;
    pthread_cond_t cv;
    wdone *head, **tail;
} waveout;

static void wo_notify_main(void* arg) {
    waveout* w = arg;
    pthread_mutex_lock(&w->m);
    for (;;) {
        while (!w->head && !w->closing) pthread_cond_wait(&w->cv, &w->m);
        if (!w->head && w->closing) break;
        wdone* d = w->head;
        w->head = d->next;
        if (!w->head) w->tail = &w->head;
        pthread_mutex_unlock(&w->m);
        uint64_t a[5] = { (uint64_t)w, 0x3bd, w->inst, d->hdr, 0 };
        if (w->cbtype == 3) y0_guest_call(y0_tls_ctx, w->cb, 5, a);
        free(d);
        pthread_mutex_lock(&w->m);
    }
    w->closing = 2;
    pthread_cond_broadcast(&w->cv);
    pthread_mutex_unlock(&w->m);
}
static void wo_done(waveout* w, uint64_t hdr) {
    uint32_t* fl = (uint32_t*)(hdr + 24);
    *fl = (*fl & ~(uint32_t)WHDR_INQUEUE) | WHDR_DONE;
    if (w->cbtype == 5) { hobj* o = k32_hget(w->cb); if (o) k32_signal(o); }
    else if (w->cbtype == 1) y0_post_message(w->cb, 0x3bd, (uint64_t)w, hdr);
    else if (w->cbtype == 2) y0_post_message(0, 0x3bd, (uint64_t)w, hdr);
    else if (w->cbtype == 3) {
        wdone* d = malloc(sizeof *d);
        d->next = NULL;
        d->hdr = hdr;
        pthread_mutex_lock(&w->m);
        *w->tail = d;
        w->tail = &d->next;
        pthread_cond_signal(&w->cv);
        pthread_mutex_unlock(&w->m);
    }
}
static void wo_aq_cb(void* user, AudioQueueRef q, AudioQueueBufferRef b) {
    waveout* w = user;
    uint64_t hdr = (uint64_t)b->mUserData;
    pthread_mutex_lock(&w->m);
    w->bytes_done += b->mAudioDataByteSize;
    w->pending--;
    pthread_mutex_unlock(&w->m);
    AudioQueueFreeBuffer(q, b);
    if (hdr) wo_done(w, hdr);
}
static int fmt_ok(const uint8_t* f, AudioStreamBasicDescription* d) {
    if (!f) return 0;
    uint16_t tag = *(const uint16_t*)f, ch = *(const uint16_t*)(f + 2), bits = *(const uint16_t*)(f + 14);
    uint32_t rate = *(const uint32_t*)(f + 4);
    if (tag == 0xfffe && *(const uint16_t*)(f + 16) >= 22) tag = *(const uint16_t*)(f + 24);
    if (ch < 1 || ch > 8 || rate < 1000 || rate > 384000) return 0;
    memset(d, 0, sizeof *d);
    d->mSampleRate = rate;
    d->mFormatID = kAudioFormatLinearPCM;
    d->mChannelsPerFrame = ch;
    d->mFramesPerPacket = 1;
    d->mBitsPerChannel = bits;
    d->mBytesPerFrame = d->mBytesPerPacket = ch * bits / 8;
    if (tag == 1 && (bits == 8 || bits == 16 || bits == 24 || bits == 32)) d->mFormatFlags = kAudioFormatFlagIsPacked | (bits > 8 ? kAudioFormatFlagIsSignedInteger : 0);
    else if (tag == 3 && bits == 32) d->mFormatFlags = kAudioFormatFlagIsPacked | kAudioFormatFlagIsFloat;
    else return 0;
    return 1;
}
static void h_waveOutGetNumDevs(y0_ctx* c) { RET(c, 1); }
static void h_midiOutGetNumDevs(y0_ctx* c) { RET(c, 0); }
static void h_midiInGetNumDevs(y0_ctx* c) { RET(c, 0); }
static void wave_caps(y0_ctx* c, int ansi) {
    uint8_t* p = (uint8_t*)c->rdx;
    uint32_t id = (uint32_t)c->rcx, sz = (uint32_t)c->r8;
    if (id != 0 && id != 0xffffffffu) { RET(c, 2); return; }
    if (!p) { RET(c, 11); return; }
    uint8_t tmp[84] = { 0 };
    *(uint16_t*)tmp = 1;
    *(uint16_t*)(tmp + 2) = 100;
    *(uint32_t*)(tmp + 4) = 0x0a00;
    const char* nm = "Speakers";
    int name_end = ansi ? 40 : 72;
    if (ansi) memcpy(tmp + 8, nm, strlen(nm));
    else for (size_t i = 0; nm[i]; i++) ((uint16_t*)(tmp + 8))[i] = (uint8_t)nm[i];
    *(uint32_t*)(tmp + name_end) = 0xfffff;
    *(uint16_t*)(tmp + name_end + 4) = 2;
    *(uint32_t*)(tmp + name_end + 8) = 0x2c;
    uint32_t full = (uint32_t)name_end + 12;
    memcpy(p, tmp, sz < full ? sz : full);
    RET(c, 0);
}
static void h_waveOutGetDevCapsA(y0_ctx* c) { wave_caps(c, 1); }
static void h_waveOutGetDevCapsW(y0_ctx* c) { wave_caps(c, 0); }
static waveout* wo_get(uint64_t h) { return (waveout*)h; }
static void h_waveOutOpen(y0_ctx* c) {
    uint32_t id = (uint32_t)c->rdx, flags = (uint32_t)ARG(c, 5);
    if (id != 0 && id != 0xffffffffu) { RET(c, 2); return; }
    AudioStreamBasicDescription d;
    if (!fmt_ok((const uint8_t*)c->r8, &d)) { RET(c, 32); return; }
    if (flags & 1) { RET(c, 0); return; }
    if (!c->rcx) { RET(c, 11); return; }
    waveout* w = calloc(1, sizeof *w);
    w->cbtype = (flags >> 16) & 7;
    w->cb = c->r9;
    w->inst = ARG(c, 4);
    w->block = d.mBytesPerFrame;
    w->rate = (uint32_t)d.mSampleRate;
    w->volume = 0xffffffffu;
    pthread_mutex_init(&w->m, NULL);
    pthread_cond_init(&w->cv, NULL);
    w->tail = &w->head;
    if (AudioQueueNewOutput(&d, wo_aq_cb, w, NULL, kCFRunLoopCommonModes, 0, &w->q)) { free(w); RET(c, 1); return; }
    if (getenv("Y0_MUTE")) AudioQueueSetParameter(w->q, kAudioQueueParam_Volume, 0);
    if (w->cbtype == 3) k32_start_host_thread(wo_notify_main, w);
    *(uint64_t*)c->rcx = (uint64_t)w;
    if (w->cbtype == 1) y0_post_message(w->cb, 0x3bb, (uint64_t)w, 0);
    else if (w->cbtype == 2) y0_post_message(0, 0x3bb, (uint64_t)w, 0);
    else if (w->cbtype == 5) { hobj* o = k32_hget(w->cb); if (o) k32_signal(o); }
    else if (w->cbtype == 3) { uint64_t a[5] = { (uint64_t)w, 0x3bb, w->inst, 0, 0 }; y0_guest_call(c, w->cb, 5, a); }
    RET(c, 0);
}
static void h_waveOutPrepareHeader(y0_ctx* c) {
    uint8_t* h = (uint8_t*)c->rdx;
    if (!wo_get(c->rcx) || !h) { RET(c, 11); return; }
    uint32_t* fl = (uint32_t*)(h + 24);
    *fl = (*fl & ~(uint32_t)WHDR_DONE) | WHDR_PREPARED;
    RET(c, 0);
}
static void h_waveOutUnprepareHeader(y0_ctx* c) {
    uint8_t* h = (uint8_t*)c->rdx;
    if (!wo_get(c->rcx) || !h) { RET(c, 11); return; }
    uint32_t* fl = (uint32_t*)(h + 24);
    if (*fl & WHDR_INQUEUE) { RET(c, 33); return; }
    *fl &= ~(uint32_t)WHDR_PREPARED;
    RET(c, 0);
}
static void h_waveOutWrite(y0_ctx* c) {
    waveout* w = wo_get(c->rcx);
    uint8_t* h = (uint8_t*)c->rdx;
    if (!w || !h) { RET(c, 11); return; }
    uint32_t* fl = (uint32_t*)(h + 24);
    if (!(*fl & WHDR_PREPARED)) { RET(c, 34); return; }
    if (*fl & WHDR_INQUEUE) { RET(c, 33); return; }
    uint32_t n = *(uint32_t*)(h + 8);
    *fl = (*fl & ~(uint32_t)WHDR_DONE) | WHDR_INQUEUE;
    AudioQueueBufferRef b;
    if (!n || AudioQueueAllocateBuffer(w->q, n, &b)) { wo_done(w, (uint64_t)h); RET(c, 0); return; }
    memcpy(b->mAudioData, *(void**)h, n);
    b->mAudioDataByteSize = n;
    b->mUserData = h;
    pthread_mutex_lock(&w->m);
    w->pending++;
    pthread_mutex_unlock(&w->m);
    AudioQueueEnqueueBuffer(w->q, b, 0, NULL);
    if (!w->started && !w->paused) { w->started = 1; AudioQueueStart(w->q, NULL); }
    RET(c, 0);
}
static void h_waveOutReset(y0_ctx* c) {
    waveout* w = wo_get(c->rcx);
    if (!w) { RET(c, 5); return; }
    AudioQueueReset(w->q);
    AudioQueueStop(w->q, true);
    w->started = 0;
    RET(c, 0);
}
static void h_waveOutPause(y0_ctx* c) { waveout* w = wo_get(c->rcx); if (!w) { RET(c, 5); return; } w->paused = 1; if (w->started) AudioQueuePause(w->q); RET(c, 0); }
static void h_waveOutRestart(y0_ctx* c) { waveout* w = wo_get(c->rcx); if (!w) { RET(c, 5); return; } w->paused = 0; if (w->started) AudioQueueStart(w->q, NULL); RET(c, 0); }
static void h_waveOutClose(y0_ctx* c) {
    waveout* w = wo_get(c->rcx);
    if (!w) { RET(c, 5); return; }
    pthread_mutex_lock(&w->m);
    int busy = w->pending > 0;
    pthread_mutex_unlock(&w->m);
    if (busy) { RET(c, 33); return; }
    AudioQueueDispose(w->q, true);
    if (w->cbtype == 1) y0_post_message(w->cb, 0x3bc, (uint64_t)w, 0);
    else if (w->cbtype == 3) { uint64_t a[5] = { (uint64_t)w, 0x3bc, w->inst, 0, 0 }; y0_guest_call(c, w->cb, 5, a); }
    pthread_mutex_lock(&w->m);
    w->closing = 1;
    pthread_cond_broadcast(&w->cv);
    if (w->cbtype == 3) while (w->closing != 2) pthread_cond_wait(&w->cv, &w->m);
    pthread_mutex_unlock(&w->m);
    RET(c, 0);
}
static void h_waveOutGetPosition(y0_ctx* c) {
    waveout* w = wo_get(c->rcx);
    uint8_t* t = (uint8_t*)c->rdx;
    if (!w || !t) { RET(c, 11); return; }
    uint64_t bytes = w->bytes_done;
    AudioTimeStamp ts;
    if (w->started && !AudioQueueGetCurrentTime(w->q, NULL, &ts, NULL) && (ts.mFlags & kAudioTimeStampSampleTimeValid)) bytes = (uint64_t)ts.mSampleTime * w->block;
    uint32_t type = *(uint32_t*)t;
    if (type == 2) *(uint32_t*)(t + 4) = (uint32_t)(bytes / w->block);
    else if (type == 1) *(uint32_t*)(t + 4) = (uint32_t)(bytes * 1000 / ((uint64_t)w->block * w->rate));
    else { *(uint32_t*)t = 4; *(uint32_t*)(t + 4) = (uint32_t)bytes; }
    RET(c, 0);
}
static void h_waveOutGetVolume(y0_ctx* c) { waveout* w = wo_get(c->rcx); if (c->rdx) *(uint32_t*)c->rdx = w ? w->volume : 0xffffffffu; RET(c, 0); }
static void h_waveOutSetVolume(y0_ctx* c) {
    waveout* w = wo_get(c->rcx);
    if (w) { w->volume = (uint32_t)c->rdx; AudioQueueSetParameter(w->q, kAudioQueueParam_Volume, (float)(w->volume & 0xffff) / 65535.0f); }
    RET(c, 0);
}
static void h_waveOutGetID(y0_ctx* c) { if (c->rdx) *(uint32_t*)c->rdx = 0; RET(c, 0); }
static void h_waveOutMessage(y0_ctx* c) { RET(c, 8); }
static void h_waveInGetNumDevs(y0_ctx* c) { RET(c, 0); }
static void h_joyGetNumDevs(y0_ctx* c) { RET(c, 16); }
static void h_joyGetPosEx(y0_ctx* c) { RET(c, (uint32_t)c->rcx > 15 ? 165 : 167); }
static void h_joyGetPos(y0_ctx* c) { RET(c, (uint32_t)c->rcx > 15 ? 165 : 167); }
static void h_joyGetDevCapsA(y0_ctx* c) { RET(c, (uint64_t)c->rcx > 15 && c->rcx != (uint64_t)-1 ? 165 : 167); }
static void h_joyGetDevCapsW(y0_ctx* c) { h_joyGetDevCapsA(c); }
static void h_PlaySoundA(y0_ctx* c) { RET(c, 1); }
static void h_PlaySoundW(y0_ctx* c) { RET(c, 1); }
static void h_sndPlaySoundA(y0_ctx* c) { RET(c, 1); }
static void h_sndPlaySoundW(y0_ctx* c) { RET(c, 1); }
static void h_mciSendStringA(y0_ctx* c) { if (c->rdx && (uint32_t)c->r8) *(char*)c->rdx = 0; RET(c, 0); }
static void h_mciSendStringW(y0_ctx* c) { if (c->rdx && (uint32_t)c->r8) *(uint16_t*)c->rdx = 0; RET(c, 0); }

#define M(n) { "winmm", #n, h_##n },
const y0_export y0_winmm_exports[] = {
    M(timeGetTime) M(timeGetSystemTime) M(timeGetDevCaps) M(timeBeginPeriod) M(timeEndPeriod) M(timeSetEvent) M(timeKillEvent)
    M(waveOutGetNumDevs) M(midiOutGetNumDevs) M(midiInGetNumDevs) M(waveOutGetDevCapsA) M(waveOutGetDevCapsW) M(waveOutOpen) M(waveOutPrepareHeader) M(waveOutUnprepareHeader)
    M(waveOutWrite) M(waveOutReset) M(waveOutPause) M(waveOutRestart) M(waveOutClose) M(waveOutGetPosition) M(waveOutGetVolume)
    M(waveOutSetVolume) M(waveOutGetID) M(waveOutMessage) M(waveInGetNumDevs) M(joyGetNumDevs) M(joyGetPosEx) M(joyGetPos)
    M(joyGetDevCapsA) M(joyGetDevCapsW) M(PlaySoundA) M(PlaySoundW) M(sndPlaySoundA) M(sndPlaySoundW) M(mciSendStringA) M(mciSendStringW)
};
const size_t y0_winmm_nexports = sizeof y0_winmm_exports / sizeof y0_winmm_exports[0];
