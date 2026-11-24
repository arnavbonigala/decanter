#include "host.h"
#include <string.h>
#include <math.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <dlfcn.h>
#include <sys/mman.h>
#include <AudioToolbox/AudioToolbox.h>

#define OUT_RATE 48000
#define CHUNK 480
#define RING (OUT_RATE / 4)
#define MAXV 256
#define MAXQ 64
#define MAXFX 8

#pragma pack(push, 1)
typedef struct { uint32_t flags, bytes; uint64_t data; uint32_t play_begin, play_len, loop_begin, loop_len, loop_count; uint64_t ctx; } xbuf;
#pragma pack(pop)
_Static_assert(sizeof(xbuf) == 44, "XAUDIO2_BUFFER is packed");

typedef struct { int type; float freq, q; float st[8][2]; } vfilter;

struct hostfx;
typedef struct { uint64_t obj, params; int enabled, out_ch, in_ch, locked; struct hostfx* host; uint8_t fmt_in[40], fmt_out[40]; } fxslot;

typedef struct voice {
    uint64_t vtbl;
    uint32_t cflags, in_ch, in_rate;
    float chvol[8];
    int nsends;
    struct voice* sends[8];
    uint32_t send_flags[8];
    vfilter sfilt[8];
    int mat_set[8], mat_src[8], mat_dst[8];
    float mat[8][64];
    float* sbuf;
    int kind;
    int alive;
    uint16_t fmt_tag, channels, bits, block;
    uint32_t rate;
    float ratio, volume, max_ratio;
    uint64_t callback;
    int running, tails;
    vfilter filt, filt_pending;
    int filt_dirty;
    fxslot fx[MAXFX];
    int nfx;
    xbuf q[MAXQ];
    void* dec[MAXQ];
    int qh, qt;
    double pos;
    uint64_t played;
    int started_cur;
    int loops_done;
    uint16_t src_tag, src_block, adpcm_spb, adpcm_ncoef;
    int16_t adpcm_coef[32][2];
    void* wma;
    pthread_mutex_t lk;
} voice;

static voice* voices[MAXV];
static voice* master_voice;
static pthread_mutex_t vlk = PTHREAD_MUTEX_INITIALIZER;
static uint64_t vt_engine[16], vt_source[29], vt_master[19];
static uint64_t engine_obj[2];
static int engine_running;
static int audiolog = -1;
static uint64_t engine_cb;
static float ring[RING * 2];
static volatile uint64_t ring_w, ring_r;
static AudioUnit unit;
static y0_ctx* ectx;
static float master_volume = 1.0f;

typedef struct { voice* v; int which; uint64_t arg; } pending_cb;
static pending_cb cbs[4096], run_cbs[4096];
static int ncbs;
static pthread_mutex_t cblk = PTHREAD_MUTEX_INITIALIZER;

static void queue_cb(voice* v, int which, uint64_t arg) {
    if (!v->callback) return;
    pthread_mutex_lock(&cblk);
    if (ncbs < 4096) cbs[ncbs++] = (pending_cb){ v, which, arg };
    pthread_mutex_unlock(&cblk);
}

static uint32_t bytes_queued(voice* v) {
    uint64_t frames = 0;
    for (int k = v->qh; k != v->qt; k = (k + 1) % MAXQ) {
        xbuf* b = &v->q[k];
        uint64_t total = b->bytes / (v->block ? v->block : 1);
        uint64_t len = b->play_len ? b->play_len : total - b->play_begin;
        if (k == v->qh) len = len > (uint64_t)v->pos ? len - (uint64_t)v->pos : 0;
        frames += len;
    }
    return (uint32_t)(frames * v->block);
}

static float sample_at(voice* v, const xbuf* b, uint64_t frame, int ch) {
    const uint8_t* p = (const uint8_t*)b->data + frame * v->block;
    int c = ch < v->channels ? ch : v->channels - 1;
    if (v->bits == 16) return ((const int16_t*)p)[c] / 32768.0f;
    if (v->bits == 32 && v->fmt_tag != 1) return ((const float*)p)[c];
    if (v->bits == 32) return ((const int32_t*)p)[c] / 2147483648.0f;
    if (v->bits == 8) return (p[c] - 128) / 128.0f;
    if (v->bits == 24) { int32_t s = p[3 * c] | p[3 * c + 1] << 8 | (int8_t)p[3 * c + 2] << 16; return s / 8388608.0f; }
    return 0;
}

static void def_matrix(int s, int d, float* m) {
    for (int i = 0; i < s * d; i++) m[i] = 0;
    if (s == d) { for (int i = 0; i < s; i++) m[i * s + i] = 1; return; }
    if (s == 1) { for (int i = 0; i < d && i < 2; i++) m[i] = 1; return; }
    if (d == 1) { for (int i = 0; i < s; i++) m[i] = 1.0f / s; return; }
    if (d == 2 && s >= 4) {
        m[0] = 1; m[s + 1] = 1;
        if (s == 4) { m[2] = 0.7071f; m[s + 3] = 0.7071f; }
        else if (s >= 6) {
            float b = s == 8 ? 0.5f : 0.7071f;
            m[2] = m[s + 2] = 0.7071f;
            m[4] = b; m[s + 5] = b;
            if (s == 8) { m[6] = b; m[s + 7] = b; }
        }
        return;
    }
    for (int i = 0; i < s && i < d; i++) m[i * s + i] = 1;
}

static void filter_reset(vfilter* f) { f->type = 0; f->freq = 1; f->q = 1; memset(f->st, 0, sizeof f->st); }
static void filter_default28(vfilter* f) { f->type = 4; }

static void run_filter(vfilter* f, float* buf, int frames, int ch) {
    if (f->type == 0 && f->freq >= 1.0f && f->q == 1.0f) return;
    for (int i = 0; i < frames; i++)
        for (int c = 0; c < ch; c++) {
            float x = buf[i * ch + c], *s = f->st[c];
            if (f->type >= 4) {
                s[0] += f->freq * (x - s[0]);
                buf[i * ch + c] = f->type == 4 ? s[0] : x - s[0];
                continue;
            }
            float low = s[0] + f->freq * s[1];
            float high = x - low - f->q * s[1];
            float band = f->freq * high + s[1];
            s[0] = low;
            s[1] = band;
            buf[i * ch + c] = f->type == 0 ? low : f->type == 1 ? band : f->type == 2 ? high : high + low;
        }
}

static int out_channels(voice* v) {
    int ch = v->kind == 1 ? v->channels : (int)v->in_ch;
    for (int k = 0; k < v->nfx; k++) if (v->fx[k].out_ch) ch = v->fx[k].out_ch;
    return ch > 8 ? 8 : ch;
}

static void hostfx_process(struct hostfx* h, const float* in, float* out, int frames, int ich, int och, int enabled);

static int run_fx(voice* v, float* buf, int frames, int ch) {
    static __thread float tmp[CHUNK * 8];
    for (int k = 0; k < v->nfx; k++) {
        fxslot* f = &v->fx[k];
        int oc = f->out_ch ? f->out_ch : ch;
        float* out = oc == ch ? buf : tmp;
        if (f->host) hostfx_process(f->host, buf, out, frames, ch, oc, f->enabled);
        else if (ectx && f->locked) {
            uint32_t in_p[4], out_p[4];
            uint64_t ib = (uint64_t)buf, ob = (uint64_t)out;
            memcpy(in_p, &ib, 8); in_p[2] = 1; in_p[3] = (uint32_t)frames;
            memcpy(out_p, &ob, 8); out_p[2] = 1; out_p[3] = (uint32_t)frames;
            uint64_t a[6] = { f->obj, 1, (uint64_t)in_p, 1, (uint64_t)out_p, (uint64_t)f->enabled };
            y0_guest_call(ectx, ((uint64_t*)*(uint64_t*)f->obj)[10], 6, a);
            if (out_p[2] == 0) memset(out, 0, sizeof(float) * (size_t)(frames * oc));
        }
        if (out != buf) memcpy(buf, out, sizeof(float) * (size_t)(frames * oc));
        ch = oc;
    }
    return ch;
}

static void emit_block(voice* v, float* buf, int frames, int sch) {
    static __thread float fb[CHUNK * 8];
    for (int k = 0; k < v->nsends; k++) {
        voice* d = v->sends[k] ? v->sends[k] : master_voice;
        if (!d || !d->alive || !d->sbuf) continue;
        int dch = (int)d->in_ch;
        float m[64];
        if (v->mat_set[k] && v->mat_src[k] == sch && v->mat_dst[k] == dch) memcpy(m, v->mat[k], sizeof m);
        else def_matrix(sch, dch, m);
        const float* src = buf;
        if (v->send_flags[k] & 0x80) {
            memcpy(fb, buf, sizeof(float) * (size_t)(frames * sch));
            run_filter(&v->sfilt[k], fb, frames, sch);
            src = fb;
        }
        for (int i = 0; i < frames; i++) {
            float* o = d->sbuf + i * dch;
            for (int dd = 0; dd < dch; dd++) {
                float a = 0;
                for (int c = 0; c < sch; c++) a += m[dd * sch + c] * src[i * sch + c];
                o[dd] += a;
            }
        }
    }
}

static int post_process(voice* v, float* buf, int frames, int ch) {
    if (v->filt_dirty) { v->filt.type = v->filt_pending.type; v->filt.freq = v->filt_pending.freq; v->filt.q = v->filt_pending.q; v->filt_dirty = 0; }
    if (v->cflags & 8) run_filter(&v->filt, buf, frames, ch);
    ch = run_fx(v, buf, frames, ch);
    float vol = v->kind == 0 ? 1.0f : v->volume;
    for (int i = 0; i < frames; i++)
        for (int c = 0; c < ch; c++) buf[i * ch + c] *= vol * v->chvol[c];
    return ch;
}

static void free_dec(voice* v, int k) { free(v->dec[k]); v->dec[k] = NULL; }

static void mix_voice(voice* v, int frames) {
    if (!v->running && !v->tails) return;
    int sch = v->channels < 8 ? v->channels : 8;
    if (sch < 1) return;
    static __thread float vb[CHUNK * 8];
    memset(vb, 0, sizeof(float) * (size_t)(frames * 8));
    double step = (double)v->rate * v->ratio / OUT_RATE;
    for (int i = 0; v->running && i < frames; i++) {
        if (v->qh == v->qt) break;
        xbuf* b = &v->q[v->qh];
        if (!v->started_cur) { v->started_cur = 1; queue_cb(v, 3, b->ctx); }
        uint64_t total = b->bytes / (v->block ? v->block : 1);
        uint64_t begin = b->play_begin, end = b->play_len ? begin + b->play_len : total;
        uint64_t lend = b->loop_len ? b->loop_begin + b->loop_len : end;
        uint64_t f = begin + (uint64_t)v->pos;
        int looping = b->loop_count && (b->loop_count == 255 || v->loops_done < (int)b->loop_count);
        uint64_t limit = looping ? lend : end;
        if (f >= limit) {
            if (looping) { v->pos = (double)(b->loop_begin - begin); v->loops_done++; queue_cb(v, 5, b->ctx); i--; continue; }
            queue_cb(v, 4, b->ctx);
            if (b->flags & 0x40) { queue_cb(v, 2, 0); v->played = 0; }
            free_dec(v, v->qh);
            v->qh = (v->qh + 1) % MAXQ;
            v->pos = 0;
            v->started_cur = 0;
            v->loops_done = 0;
            i--;
            continue;
        }
        for (int c = 0; c < sch; c++) vb[i * sch + c] = sample_at(v, b, f, c);
        uint64_t before = (uint64_t)v->pos;
        v->pos += step;
        v->played += (uint64_t)v->pos - before;
    }
    int och = post_process(v, vb, frames, sch);
    if (!v->running && v->tails) {
        float peak = 0;
        for (int i = 0; i < frames * och; i++) peak = fmaxf(peak, fabsf(vb[i]));
        if (peak < 1e-5f) v->tails = 0;
    }
    emit_block(v, vb, frames, och);
}

static int send_level(voice* v, int depth) {
    if (v->kind != 2 || depth > 8) return 0;
    int l = 1;
    for (int k = 0; k < v->nsends; k++) {
        voice* d = v->sends[k];
        if (d && d->kind == 2) { int x = send_level(d, depth + 1) + 1; if (x > l) l = x; }
    }
    return l;
}

static void flush_submix(voice* v, int frames) {
    int ch = (int)v->in_ch;
    static __thread float vb[CHUNK * 8];
    pthread_mutex_lock(&v->lk);
    memcpy(vb, v->sbuf, sizeof(float) * (size_t)(frames * ch));
    int och = post_process(v, vb, frames, ch);
    emit_block(v, vb, frames, och);
    pthread_mutex_unlock(&v->lk);
}

static void mix_all(float* buf, int frames) {
    int lv[MAXV];
    for (int i = 0; i < MAXV; i++) {
        voice* v = voices[i];
        lv[i] = 0;
        if (v && v->alive && v->sbuf) { memset(v->sbuf, 0, sizeof(float) * (size_t)frames * 8); lv[i] = send_level(v, 0); }
    }
    for (int i = 0; i < MAXV; i++) {
        voice* v = voices[i];
        if (!v || !v->alive || v->kind != 1) continue;
        pthread_mutex_lock(&v->lk);
        if (v->callback && v->running) {
            uint32_t need = (uint32_t)(frames * ((double)v->rate * v->ratio / OUT_RATE) + 1) * v->block, have = bytes_queued(v);
            queue_cb(v, 0, have >= need ? 0 : need - have);
        }
        mix_voice(v, frames);
        if (v->callback && v->running) queue_cb(v, 1, 0);
        pthread_mutex_unlock(&v->lk);
    }
    for (int l = 8; l >= 1; l--)
        for (int i = 0; i < MAXV; i++) if (lv[i] == l && voices[i] && voices[i]->alive) flush_submix(voices[i], frames);
    voice* m = master_voice;
    if (!m || !m->alive || !m->sbuf) return;
    pthread_mutex_lock(&m->lk);
    static float mb[CHUNK * 8];
    int ch = (int)m->in_ch;
    memcpy(mb, m->sbuf, sizeof(float) * (size_t)(frames * ch));
    ch = post_process(m, mb, frames, ch);
    pthread_mutex_unlock(&m->lk);
    float mm[64];
    def_matrix(ch, 2, mm);
    for (int i = 0; i < frames; i++)
        for (int d = 0; d < 2; d++) {
            float a = 0;
            for (int c = 0; c < ch; c++) a += mm[d * ch + c] * mb[i * ch + c];
            buf[2 * i + d] = a;
        }
}

static void* engine_thread(void* arg) {
    audiolog = getenv("Y0_AUDIOLOG") != NULL;
    (void)arg;
    size_t ssz = 1 << 20;
    uint8_t* stack = y0_stack_alloc(ssz);
    ectx = calloc(1, sizeof *ectx);
    ectx->mxcsr = 0x1f80;
    ectx->gs_base = y0_new_teb((uint64_t)stack + ssz, (uint64_t)stack);
    y0_gc_stack(ectx, stack, ssz);
    y0_thread_tls_init(ectx->gs_base);
    ectx->rsp = ((uint64_t)stack + ssz - 64) & ~0xfull;
    float buf[CHUNK * 2];
    uint64_t last_r = 0, last_t = 0, drain_t = 0;
    for (;;) {
        if (!engine_running) { usleep(2000); continue; }
        if (ring_w - ring_r > RING - CHUNK) {
            uint64_t r = ring_r, t = clock_gettime_nsec_np(CLOCK_MONOTONIC);
            if (r != last_r) { last_r = r; last_t = t; drain_t = t; }
            else if (!unit || t - last_t > 50000000ull) {
                if (t - drain_t > 50000000ull) drain_t = t;
                if (t - drain_t >= (uint64_t)CHUNK * 1000000000ull / OUT_RATE) {
                    __atomic_fetch_add(&ring_r, CHUNK, __ATOMIC_RELAXED);
                    drain_t += (uint64_t)CHUNK * 1000000000ull / OUT_RATE;
                    last_r = ring_r;
                }
            }
            usleep(2000);
            continue;
        }
        memset(buf, 0, sizeof buf);
        uint64_t ecb = engine_cb;
        if (ecb) { uint64_t a[1] = { ecb }; y0_guest_call(ectx, ((uint64_t*)*(uint64_t*)ecb)[0], 1, a); }
        pthread_mutex_lock(&vlk);
        mix_all(buf, CHUNK);
        pthread_mutex_unlock(&vlk);
        pthread_mutex_lock(&cblk);
        int nrun = ncbs;
        memcpy(run_cbs, cbs, sizeof(pending_cb) * (size_t)nrun);
        ncbs = 0;
        pthread_mutex_unlock(&cblk);
        for (int i = 0; i < nrun; i++) {
            if (!run_cbs[i].v->alive) continue;
            uint64_t cbo = run_cbs[i].v->callback;
            uint64_t fn = ((uint64_t*)*(uint64_t*)cbo)[run_cbs[i].which];
            uint64_t a[3] = { cbo, run_cbs[i].arg, 0 };
            y0_guest_call(ectx, fn, run_cbs[i].which == 1 || run_cbs[i].which == 2 ? 1 : 2, a);
        }
        if (ecb) { uint64_t a[1] = { ecb }; y0_guest_call(ectx, ((uint64_t*)*(uint64_t*)ecb)[1], 1, a); }
        for (int i = 0; i < CHUNK; i++) {
            uint64_t w = (ring_w + (uint64_t)i) % RING;
            ring[2 * w] = fmaxf(-1, fminf(1, buf[2 * i] * master_volume));
            ring[2 * w + 1] = fmaxf(-1, fminf(1, buf[2 * i + 1] * master_volume));
        }
        if (audiolog) {
            static float peak;
            static uint64_t chunks;
            for (int i = 0; i < CHUNK * 2; i++) peak = fmaxf(peak, fabsf(buf[i]));
            if (++chunks % 500 == 0) { fprintf(stderr, "[y0 audio] peak %.3f over last 5s\n", peak); peak = 0; }
        }
        __atomic_store_n(&ring_w, ring_w + CHUNK, __ATOMIC_RELEASE);
    }
    return NULL;
}

static OSStatus render(void* ref, AudioUnitRenderActionFlags* fl, const AudioTimeStamp* ts, UInt32 bus, UInt32 frames, AudioBufferList* io) {
    float* out = io->mBuffers[0].mData;
    uint64_t w = __atomic_load_n(&ring_w, __ATOMIC_ACQUIRE);
    for (UInt32 i = 0; i < frames; i++) {
        if (ring_r < w) { uint64_t r = ring_r % RING; out[2 * i] = ring[2 * r]; out[2 * i + 1] = ring[2 * r + 1]; ring_r++; }
        else out[2 * i] = out[2 * i + 1] = 0;
    }
    static int mute = -1;
    if (mute < 0) mute = getenv("Y0_MUTE") != NULL;
    if (mute) memset(out, 0, (size_t)frames * 2 * sizeof *out);
    return noErr;
}

static void start_output(void) {
    static int started;
    if (started) return;
    started = 1;
    AudioComponentDescription d = { kAudioUnitType_Output, kAudioUnitSubType_DefaultOutput, kAudioUnitManufacturer_Apple, 0, 0 };
    AudioComponent comp = AudioComponentFindNext(NULL, &d);
    if (!comp || AudioComponentInstanceNew(comp, &unit)) { unit = NULL; fprintf(stderr, "[y0 audio] no output device\n"); }
    if (unit) {
        AudioStreamBasicDescription f = { OUT_RATE, kAudioFormatLinearPCM, kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked, 8, 1, 8, 2, 32, 0 };
        AudioUnitSetProperty(unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &f, sizeof f);
        AURenderCallbackStruct cb = { render, NULL };
        AudioUnitSetProperty(unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb, sizeof cb);
        AudioUnitInitialize(unit);
        AudioOutputUnitStart(unit);
    }
    pthread_t t;
    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setstacksize(&at, 16 << 20);
    pthread_create(&t, &at, engine_thread, NULL);
    pthread_detach(t);
    fprintf(stderr, "[y0 audio] CoreAudio output started at %d Hz\n", OUT_RATE);
}

static voice* V(y0_ctx* c) { return (voice*)c->rcx; }

#define XA_INVALID 0x88960001u
#define XA_XWMA_ERROR 0x88960002u

static int iid_is(const void* iid, uint32_t d1, uint16_t d2, uint16_t d3, uint64_t d4be) {
    const uint8_t* g = iid;
    uint8_t tail[8];
    for (int i = 0; i < 8; i++) tail[i] = (uint8_t)(d4be >> (56 - 8 * i));
    return g && *(const uint32_t*)g == d1 && *(const uint16_t*)(g + 4) == d2 && *(const uint16_t*)(g + 6) == d3 && !memcmp(g + 8, tail, 8);
}
static int iid_unknown(const void* iid) { return iid_is(iid, 0, 0, 0, 0xc000000000000046ull); }

static voice* new_voice(int kind, uint64_t* vt) {
    voice* v = calloc(1, sizeof *v);
    v->vtbl = (uint64_t)vt;
    v->kind = kind;
    v->alive = 1;
    v->ratio = 1;
    v->volume = 1;
    v->max_ratio = 2;
    for (int i = 0; i < 8; i++) { v->chvol[i] = 1; filter_reset(&v->sfilt[i]); }
    filter_reset(&v->filt);
    v->nsends = 1;
    pthread_mutex_init(&v->lk, NULL);
    pthread_mutex_lock(&vlk);
    for (int i = 0; i < MAXV; i++) if (!voices[i]) { voices[i] = v; break; }
    pthread_mutex_unlock(&vlk);
    return v;
}

static void apply_sends(voice* v, const uint8_t* list) {
    memset(v->mat_set, 0, sizeof v->mat_set);
    for (int i = 0; i < 8; i++) filter_reset(&v->sfilt[i]);
    if (!list) { v->nsends = 1; v->sends[0] = NULL; v->send_flags[0] = 0; return; }
    uint32_t n;
    uint64_t pp;
    memcpy(&n, list, 4);
    memcpy(&pp, list + 4, 8);
    const uint8_t* p = (const uint8_t*)pp;
    if (n > 8) n = 8;
    v->nsends = (int)n;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t d;
        memcpy(&v->send_flags[i], p + 12 * i, 4);
        memcpy(&d, p + 12 * i + 4, 8);
        v->sends[i] = (voice*)d;
    }
}

static void init_bus(voice* v, uint32_t ch, uint32_t rate, uint32_t flags) {
    v->in_ch = ch ? (ch > 8 ? 8 : ch) : 2;
    v->in_rate = rate ? rate : OUT_RATE;
    v->cflags = flags;
    v->sbuf = calloc((size_t)CHUNK * 8, sizeof(float));
}

typedef struct hostfx {
    uint64_t vt, vtp;
    int kind, refs, locked, ich, och;
    uint32_t psize;
    uint8_t params[64];
    float peak[8], rms[8];
    float* pre;
    int pre_len, pre_w;
    float* line[8];
    int len[8], w[8];
    float damp[8], room_lp[2], ap_s[4][2048];
    int ap_w[4], ap_len[4];
    float bq[4][8][4];
    float lim_gain;
    float* echo[8];
    int echo_len, echo_w;
} hostfx;

static uint64_t vt_fx[13], vt_fxp[5];

enum { FX_REVERB = 1, FX_METER, FX_EQ, FX_LIMITER, FX_FXREVERB, FX_ECHO };

static float db2lin(float db) { return powf(10.0f, db / 20.0f); }

static void reverb_defaults(uint8_t* p) {
    float wet = 100, rf = 5000, rm = 0, rhf = 0, rg = 0, vg = 0, dt = 1, den = 100, rs = 100;
    uint32_t refl = 5;
    memset(p, 0, 57);
    memcpy(p, &wet, 4);
    memcpy(p + 4, &refl, 4);
    uint8_t b[11] = { 5, 5, 5, 6, 6, 27, 27, 8, 8, 8, 4 };
    memcpy(p + 8, b, 11);
    p[19] = 8;
    p[20] = 4;
    float f[8] = { rf, rm, rhf, rg, vg, dt, den, rs };
    memcpy(p + 21, f, 32);
}

typedef struct { float wet; uint32_t refl; uint8_t rev_delay, rear, side, pl, pr, pml, pmr, early, late, loweq, lowcut, higheq, highcut; float room_freq, room_main, room_hf, refl_gain, rev_gain, decay, density, size; uint32_t no_late; } rvp;

static rvp reverb_params(const hostfx* h) {
    rvp r;
    const uint8_t* p = h->params;
    memcpy(&r.wet, p, 4);
    memcpy(&r.refl, p + 4, 4);
    memcpy(&r.rev_delay, p + 8, 13);
    memcpy(&r.room_freq, p + 21, 32);
    memcpy(&r.no_late, p + 53, 4);
    return r;
}

static void fx_defaults(hostfx* h) {
    if (h->kind == FX_REVERB) { reverb_defaults(h->params); h->psize = 57; }
    else if (h->kind == FX_EQ) {
        float e[12] = { 100, 1, 1, 800, 1, 1, 2000, 1, 1, 10000, 1, 1 };
        memcpy(h->params, e, 48);
        h->psize = 48;
    } else if (h->kind == FX_LIMITER) { uint32_t l[2] = { 6, 1000 }; memcpy(h->params, l, 8); h->psize = 8; }
    else if (h->kind == FX_FXREVERB) { float r[2] = { 0.9f, 0.6f }; memcpy(h->params, r, 8); h->psize = 8; }
    else if (h->kind == FX_ECHO) { float e[3] = { 0.5f, 0.5f, 500 }; memcpy(h->params, e, 12); h->psize = 12; }
    else if (h->kind == FX_METER) h->psize = 20;
}

static void fx_set_params(hostfx* h, const uint8_t* p, uint32_t n) {
    if (!p) return;
    if (h->kind == FX_REVERB) {
        if (n == 52) {
            memcpy(h->params, p, 10);
            h->params[10] = p[9];
            memcpy(h->params + 11, p + 10, 42);
            memset(h->params + 53, 0, 4);
        } else if (n == 57) memcpy(h->params, p, 57);
        else { fprintf(stderr, "[y0 audio] reverb SetParameters: unexpected size %u\n", n); return; }
        return;
    }
    if (h->kind == FX_METER) return;
    if (n != h->psize) { fprintf(stderr, "[y0 audio] XAPO kind %d SetParameters: unexpected size %u\n", h->kind, n); return; }
    memcpy(h->params, p, n);
}

static void fx_get_params(hostfx* h, uint8_t* p, uint32_t n) {
    if (!p) return;
    if (h->kind == FX_METER) {
        uint64_t pk, rm;
        uint32_t ch;
        memcpy(&pk, p, 8);
        memcpy(&rm, p + 8, 8);
        memcpy(&ch, p + 16, 4);
        for (uint32_t i = 0; i < ch && i < 8; i++) {
            if (pk) ((float*)pk)[i] = h->peak[i];
            if (rm) ((float*)rm)[i] = h->rms[i];
        }
        return;
    }
    if (h->kind == FX_REVERB && n == 52) {
        memcpy(p, h->params, 10);
        memcpy(p + 10, h->params + 11, 42);
        return;
    }
    memcpy(p, h->params, n < h->psize ? n : h->psize);
}

static void fx_alloc(hostfx* h) {
    if (h->pre) return;
    h->pre_len = OUT_RATE / 2;
    h->pre = calloc((size_t)h->pre_len, sizeof(float));
    static const int base[8] = { 1557, 1617, 1491, 1422, 1277, 1356, 1188, 1116 };
    for (int i = 0; i < 8; i++) {
        h->len[i] = base[i] * 2 * OUT_RATE / 44100;
        h->line[i] = calloc((size_t)h->len[i], sizeof(float));
    }
    static const int ap[4] = { 556, 441, 341, 225 };
    for (int i = 0; i < 4; i++) h->ap_len[i] = ap[i] * OUT_RATE / 44100;
    h->echo_len = OUT_RATE * 2 + 1;
    for (int i = 0; i < 8; i++) h->echo[i] = calloc((size_t)h->echo_len, sizeof(float));
    h->lim_gain = 1;
}

static void fx_reset_state(hostfx* h) {
    if (!h->pre) return;
    memset(h->pre, 0, sizeof(float) * (size_t)h->pre_len);
    for (int i = 0; i < 8; i++) { memset(h->line[i], 0, sizeof(float) * (size_t)h->len[i]); memset(h->echo[i], 0, sizeof(float) * (size_t)h->echo_len); }
    memset(h->damp, 0, sizeof h->damp);
    memset(h->room_lp, 0, sizeof h->room_lp);
    memset(h->ap_s, 0, sizeof h->ap_s);
    memset(h->bq, 0, sizeof h->bq);
    h->lim_gain = 1;
}

static void map_dry(const float* in, int ich, float* out, int och) {
    if (ich == och) { memcpy(out, in, sizeof(float) * (size_t)och); return; }
    float m = 0;
    for (int c = 0; c < ich; c++) m += in[c];
    m /= (float)ich;
    for (int c = 0; c < och; c++) out[c] = 0;
    if (och == 1) { out[0] = m; return; }
    out[0] = ich >= 2 ? in[0] : m;
    out[1] = ich >= 2 ? in[1] : m;
}

static void reverb_frame(hostfx* h, const rvp* r, float x, float* lr) {
    float a = 1 - expf(-2 * 3.14159265f * fminf(r->room_freq, 20000) / OUT_RATE);
    h->room_lp[0] += a * (x - h->room_lp[0]);
    float in = db2lin(r->room_main) * (h->room_lp[0] + db2lin(r->room_hf) * (x - h->room_lp[0]));
    h->pre[h->pre_w] = in;
    int rd = (int)(fminf((float)r->refl, 300) * OUT_RATE / 1000);
    int ld = rd + r->rev_delay * OUT_RATE / 1000;
    float sz = fmaxf(r->size, 1) / 100;
    float early = 0;
    static const float et[4] = { 0, 7.1f, 13.3f, 19.7f }, eg[4] = { 0.8f, 0.6f, 0.5f, 0.4f };
    for (int k = 0; k < 4; k++) {
        int d = rd + (int)(et[k] * sz * OUT_RATE / 1000);
        early += eg[k] * h->pre[(h->pre_w - d % h->pre_len + h->pre_len) % h->pre_len];
    }
    early *= db2lin(r->refl_gain);
    float late_in = h->pre[(h->pre_w - ld % h->pre_len + h->pre_len) % h->pre_len];
    h->pre_w = (h->pre_w + 1) % h->pre_len;
    float y[8], o[8];
    float scale = 0.35f + 0.65f * sz;
    for (int i = 0; i < 8; i++) {
        int L = (int)(h->len[i] * scale);
        if (L < 1) L = 1;
        y[i] = h->line[i][(h->w[i] - L + h->len[i]) % h->len[i]];
    }
    for (int i = 0; i < 8; i++) {
        float s = 0;
        for (int j = 0; j < 8; j++) s += (__builtin_popcount(i & j) & 1 ? -y[j] : y[j]);
        o[i] = s * 0.35355339f;
    }
    float damp = 0.05f + 0.4f * (1 - fminf(r->density, 100) / 100);
    for (int i = 0; i < 8; i++) {
        int L = (int)(h->len[i] * scale);
        float g = r->decay > 0 ? powf(10.0f, -3.0f * (float)L / (r->decay * OUT_RATE)) : 0;
        h->damp[i] += (1 - damp) * (o[i] - h->damp[i]);
        h->line[i][h->w[i]] = r->no_late ? 0 : late_in + g * h->damp[i];
        h->w[i] = (h->w[i] + 1) % h->len[i];
    }
    float l = (y[0] + y[2] + y[4] + y[6]) * 0.5f, rr = (y[1] + y[3] + y[5] + y[7]) * 0.5f;
    float diff = fminf(r->late, 15) / 15 * 0.7f;
    float* s[2] = { &l, &rr };
    for (int k = 0; k < 4; k++) {
        float* v = s[k & 1];
        float* buf = h->ap_s[k];
        int n = h->ap_len[k];
        float d = buf[(h->ap_w[k] + 1) % n];
        float t = *v + diff * d;
        buf[h->ap_w[k]] = t;
        *v = d - diff * t;
        h->ap_w[k] = (h->ap_w[k] + 1) % n;
    }
    float vg = db2lin(r->rev_gain);
    lr[0] = early + l * vg;
    lr[1] = early + rr * vg;
}

static void biquad_peak(float f0, float gain, float bw, float* co) {
    float A = sqrtf(fmaxf(gain, 1e-4f)), w = 2 * 3.14159265f * fminf(f0, OUT_RATE * 0.49f) / OUT_RATE;
    float al = sinf(w) * sinhf(logf(2.0f) / 2 * bw * w / sinf(w));
    float a0 = 1 + al / A;
    co[0] = (1 + al * A) / a0;
    co[1] = -2 * cosf(w) / a0;
    co[2] = (1 - al * A) / a0;
    co[3] = (1 - al / A) / a0;
}

static void hostfx_process(hostfx* h, const float* in, float* out, int frames, int ich, int och, int enabled) {
    fx_alloc(h);
    if (h->kind == FX_METER) {
        for (int c = 0; c < ich && c < 8; c++) {
            float pk = 0, sq = 0;
            for (int i = 0; i < frames; i++) { float x = in[i * ich + c]; pk = fmaxf(pk, fabsf(x)); sq += x * x; }
            h->peak[c] = enabled ? pk : 0;
            h->rms[c] = enabled ? sqrtf(sq / (float)frames) : 0;
        }
        if (out != in) for (int i = 0; i < frames; i++) map_dry(in + i * ich, ich, out + i * och, och);
        return;
    }
    if (!enabled) {
        if (out != in) for (int i = 0; i < frames; i++) map_dry(in + i * ich, ich, out + i * och, och);
        return;
    }
    if (h->kind == FX_REVERB || h->kind == FX_FXREVERB) {
        rvp r = reverb_params(h);
        if (h->kind == FX_FXREVERB) {
            float p[2];
            memcpy(p, h->params, 8);
            reverb_defaults(h->params + 0);
            r = reverb_params(h);
            memcpy(h->params, p, 8);
            r.wet = 50;
            r.size = fmaxf(p[1], 0.0001f) * 100;
            r.decay = 0.2f + p[1] * 4;
            r.late = (uint8_t)(p[0] * 15);
        }
        float wet = fminf(fmaxf(r.wet, 0), 100) / 100;
        for (int i = 0; i < frames; i++) {
            float x = 0, dry[8], lr[2];
            for (int c = 0; c < ich; c++) x += in[i * ich + c];
            x /= (float)ich;
            map_dry(in + i * ich, ich, dry, och);
            reverb_frame(h, &r, x, lr);
            float* o = out + i * och;
            for (int c = 0; c < och; c++) {
                float w = och == 1 ? (lr[0] + lr[1]) * 0.5f : c == 2 ? (lr[0] + lr[1]) * 0.5f : c == 3 ? 0 : lr[(c == 0 || c == 4 || c == 6) ? 0 : 1];
                o[c] = dry[c] * (1 - wet) + w * wet;
            }
        }
        return;
    }
    if (h->kind == FX_EQ) {
        float p[12], co[4][4];
        memcpy(p, h->params, 48);
        for (int b = 0; b < 4; b++) biquad_peak(p[3 * b], p[3 * b + 1], p[3 * b + 2], co[b]);
        for (int i = 0; i < frames; i++)
            for (int c = 0; c < och && c < 8; c++) {
                float x = in[i * ich + (c < ich ? c : 0)];
                for (int b = 0; b < 4; b++) {
                    float* s = h->bq[b][c];
                    float y = co[b][0] * x + s[0];
                    s[0] = co[b][1] * x - co[b][1] * y + s[1];
                    s[1] = co[b][2] * x - co[b][3] * y;
                    x = y;
                }
                out[i * och + c] = x;
            }
        return;
    }
    if (h->kind == FX_LIMITER) {
        uint32_t p[2];
        memcpy(p, h->params, 8);
        float pre = (float)p[1] / 1000.0f;
        float rel = expf(-1.0f / (fmaxf((float)p[0], 1) * 0.01f * OUT_RATE));
        for (int i = 0; i < frames; i++) {
            float pk = 0, x[8];
            map_dry(in + i * ich, ich, x, och);
            for (int c = 0; c < och; c++) pk = fmaxf(pk, fabsf(x[c] * pre));
            float want = pk > 0.99f ? 0.99f / pk : 1;
            h->lim_gain = want < h->lim_gain ? want : want - (want - h->lim_gain) * rel;
            for (int c = 0; c < och; c++) out[i * och + c] = x[c] * pre * h->lim_gain;
        }
        return;
    }
    if (h->kind == FX_ECHO) {
        float p[3];
        memcpy(p, h->params, 12);
        int d = (int)(fminf(fmaxf(p[2], 1), 2000) * OUT_RATE / 1000);
        for (int i = 0; i < frames; i++) {
            float x[8];
            map_dry(in + i * ich, ich, x, och);
            for (int c = 0; c < och && c < 8; c++) {
                float e = h->echo[c][(h->echo_w - d + h->echo_len) % h->echo_len];
                h->echo[c][h->echo_w] = x[c] + e * p[1];
                out[i * och + c] = x[c] * (1 - p[0]) + e * p[0];
            }
            h->echo_w = (h->echo_w + 1) % h->echo_len;
        }
    }
}

static hostfx* FXH(y0_ctx* c) { return (hostfx*)c->rcx; }
static hostfx* FXP(y0_ctx* c) { return (hostfx*)(c->rcx - 8); }
static int is_iid_xapo(const void* g) { return iid_is(g, 0xa410b984, 0x9839, 0x4819, 0xa0be2856ae6b3adbull) || iid_is(g, 0xa90bc001, 0xe897, 0xe897, 0x55e49e4700000000ull); }
static int is_iid_xapop(const void* g) { return iid_is(g, 0x26d95c66, 0x80f2, 0x499a, 0xad545ae7f01c6d98ull) || iid_is(g, 0xa90bc001, 0xe897, 0xe897, 0x55e49e4700000001ull); }
static void fx_qi(y0_ctx* c, hostfx* h) {
    uint64_t* out = (uint64_t*)c->r8;
    if (!out) { RET(c, 0x80004003u); return; }
    if (iid_unknown((void*)c->rdx) || is_iid_xapo((void*)c->rdx)) *out = (uint64_t)h;
    else if (is_iid_xapop((void*)c->rdx)) *out = (uint64_t)&h->vtp;
    else { *out = 0; RET(c, 0x80004002u); return; }
    __atomic_add_fetch(&h->refs, 1, __ATOMIC_RELAXED);
    RET(c, 0);
}
static int hostfx_unref(hostfx* h) {
    int n = __atomic_sub_fetch(&h->refs, 1, __ATOMIC_ACQ_REL);
    if (n == 0) {
        free(h->pre);
        for (int i = 0; i < 8; i++) { free(h->line[i]); free(h->echo[i]); }
        free(h);
    }
    return n;
}
static void fx_release(y0_ctx* c, hostfx* h) { RET(c, hostfx_unref(h)); }
static void fx_QueryInterface(y0_ctx* c) { fx_qi(c, FXH(c)); }
static void fx_AddRef(y0_ctx* c) { RET(c, __atomic_add_fetch(&FXH(c)->refs, 1, __ATOMIC_RELAXED)); }
static void fx_Release(y0_ctx* c) { fx_release(c, FXH(c)); }
static void fxp_QueryInterface(y0_ctx* c) { fx_qi(c, FXP(c)); }
static void fxp_AddRef(y0_ctx* c) { RET(c, __atomic_add_fetch(&FXP(c)->refs, 1, __ATOMIC_RELAXED)); }
static void fxp_Release(y0_ctx* c) { fx_release(c, FXP(c)); }
static void fxp_SetParameters(y0_ctx* c) { fx_set_params(FXP(c), (const uint8_t*)c->rdx, (uint32_t)c->r8); }
static void fxp_GetParameters(y0_ctx* c) { fx_get_params(FXP(c), (uint8_t*)c->rdx, (uint32_t)c->r8); }
static const char* fx_name(int k) { return k == FX_REVERB ? "AudioReverb" : k == FX_METER ? "AudioVolumeMeter" : k == FX_EQ ? "FXEQ" : k == FX_LIMITER ? "FXMasteringLimiter" : k == FX_FXREVERB ? "FXReverb" : "FXEcho"; }
static void fx_GetRegistrationProperties(y0_ctx* c) {
    hostfx* h = FXH(c);
    uint8_t* p = calloc(1, 1068);
    const char* n = fx_name(h->kind);
    for (int i = 0; n[i]; i++) ((uint16_t*)(p + 16))[i] = (uint16_t)n[i];
    uint32_t tail[7] = { 1, 0, h->kind == FX_REVERB ? 0x16 : 0x1f, 1, 1, 1, 1 };
    memcpy(p + 1040, tail, 28);
    if (c->rdx) *(uint64_t*)c->rdx = (uint64_t)p; else free(p);
    RET(c, c->rdx ? 0 : 0x80004003u);
}
static int fmt_float(const uint8_t* f) {
    uint16_t tag, bits;
    if (!f) return 0;
    memcpy(&tag, f, 2);
    memcpy(&bits, f + 14, 2);
    if (tag == 0xfffe) { uint16_t sub; memcpy(&sub, f + 24, 2); tag = sub; }
    return tag == 3 && bits == 32;
}
static void fx_IsFormatSupported(y0_ctx* c) {
    const uint8_t* want = (const uint8_t*)c->r8;
    uint64_t* sup = (uint64_t*)c->r9;
    if (fmt_float(want)) { if (sup) *sup = 0; RET(c, 0); return; }
    if (sup) {
        uint8_t* f = calloc(1, 40);
        if (want) memcpy(f, want, 18);
        uint16_t tag = 3, bits = 32, cb = 0;
        memcpy(f, &tag, 2);
        memcpy(f + 14, &bits, 2);
        memcpy(f + 16, &cb, 2);
        *sup = (uint64_t)f;
    }
    RET(c, 0x88970001u);
}
static void fx_Initialize(y0_ctx* c) { fx_set_params(FXH(c), (const uint8_t*)c->rdx, (uint32_t)c->r8); RET(c, 0); }
static void fx_Reset(y0_ctx* c) { fx_reset_state(FXH(c)); }
static void fx_LockForProcess(y0_ctx* c) {
    hostfx* h = FXH(c);
    const uint8_t* ip = (const uint8_t*)c->rdx;
    const uint8_t* op = (const uint8_t*)c->r9;
    if (!ip || !op || (uint32_t)c->r8 != 1 || ARG(c, 3) == 0) { RET(c, 0x80070057u); return; }
    uint64_t fi, fo;
    memcpy(&fi, ip, 8);
    memcpy(&fo, (const uint8_t*)ARG(c, 4), 8);
    if (!fmt_float((const uint8_t*)fi) || !fmt_float((const uint8_t*)fo)) { RET(c, 0x88970001u); return; }
    h->ich = *(const uint16_t*)((const uint8_t*)fi + 2);
    h->och = *(const uint16_t*)((const uint8_t*)fo + 2);
    fx_alloc(h);
    h->locked = 1;
    RET(c, 0);
}
static void fx_UnlockForProcess(y0_ctx* c) { FXH(c)->locked = 0; }
static void fx_Process(y0_ctx* c) {
    hostfx* h = FXH(c);
    const uint8_t* ip = (const uint8_t*)c->rdx;
    uint8_t* op = (uint8_t*)c->r9;
    if (!ip || !op) return;
    uint64_t ib, ob;
    uint32_t frames;
    memcpy(&ib, ip, 8);
    memcpy(&ob, op, 8);
    memcpy(&frames, ip + 12, 4);
    hostfx_process(h, (const float*)ib, (float*)ob, (int)frames, h->ich ? h->ich : 2, h->och ? h->och : 2, (int)ARG(c, 5));
    memcpy(op + 8, ip + 8, 8);
}
static void fx_CalcFrames(y0_ctx* c) { RET(c, (uint32_t)c->rdx); }

static uint64_t new_hostfx(int kind) {
    if (!vt_fx[0]) {
        y0_hostfn f[13] = { fx_QueryInterface, fx_AddRef, fx_Release, fx_GetRegistrationProperties, fx_IsFormatSupported, fx_IsFormatSupported,
                            fx_Initialize, fx_Reset, fx_LockForProcess, fx_UnlockForProcess, fx_Process, fx_CalcFrames, fx_CalcFrames };
        for (int i = 0; i < 13; i++) vt_fx[i] = y0_thunk_new("xaudio2", "IXAPO", f[i]);
        y0_hostfn p[5] = { fxp_QueryInterface, fxp_AddRef, fxp_Release, fxp_SetParameters, fxp_GetParameters };
        for (int i = 0; i < 5; i++) vt_fxp[i] = y0_thunk_new("xaudio2", "IXAPOParameters", p[i]);
    }
    hostfx* h = calloc(1, sizeof *h);
    h->vt = (uint64_t)vt_fx;
    h->vtp = (uint64_t)vt_fxp;
    h->kind = kind;
    h->refs = 1;
    fx_defaults(h);
    return (uint64_t)h;
}

uint64_t y0_xaudio_fx_create(const void* clsid) {
    const uint8_t* g = clsid;
    if (!g) return 0;
    uint32_t d1 = *(const uint32_t*)g;
    if (d1 == 0x4fc3b166) return new_hostfx(FX_METER);
    if (d1 == 0x6a93130e) return new_hostfx(FX_REVERB);
    return 0;
}

static uint64_t gcall(y0_ctx* c, uint64_t obj, int slot, int n, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5) {
    uint64_t a[6] = { obj, a1, a2, a3, a4, a5 };
    return y0_guest_call(c, ((uint64_t*)*(uint64_t*)obj)[slot], n, a);
}

static void make_fmt(uint8_t* f, int ch) {
    memset(f, 0, 40);
    uint16_t tag = 0xfffe, nch = (uint16_t)ch, blk = (uint16_t)(4 * ch), bits = 32, cb = 22, valid = 32;
    uint32_t rate = OUT_RATE, avg = OUT_RATE * 4 * (uint32_t)ch;
    uint32_t mask = ch == 1 ? 4 : ch == 2 ? 3 : ch == 4 ? 0x33 : ch == 6 ? 0x3f : ch == 8 ? 0x63f : (1u << ch) - 1;
    static const uint8_t ieee[16] = { 3, 0, 0, 0, 0, 0, 0x10, 0, 0x80, 0, 0, 0xaa, 0, 0x38, 0x9b, 0x71 };
    memcpy(f, &tag, 2); memcpy(f + 2, &nch, 2); memcpy(f + 4, &rate, 4); memcpy(f + 8, &avg, 4);
    memcpy(f + 12, &blk, 2); memcpy(f + 14, &bits, 2); memcpy(f + 16, &cb, 2); memcpy(f + 18, &valid, 2);
    memcpy(f + 20, &mask, 4); memcpy(f + 24, ieee, 16);
}

static void fx_unlock_release(y0_ctx* c, fxslot* f) {
    if (f->host) { f->host->locked = 0; hostfx_unref(f->host); return; }
    if (f->locked) gcall(c, f->obj, 9, 1, 0, 0, 0, 0, 0);
    if (f->params) gcall(c, f->params, 2, 1, 0, 0, 0, 0, 0);
    gcall(c, f->obj, 2, 1, 0, 0, 0, 0, 0);
}

static uint32_t set_chain(y0_ctx* c, voice* v, const uint8_t* chain) {
    fxslot nf[MAXFX];
    int n = 0;
    uint32_t cnt = 0;
    uint64_t pd = 0;
    if (chain) { memcpy(&cnt, chain, 4); memcpy(&pd, chain + 4, 8); }
    if (cnt > MAXFX || (cnt && !pd)) return XA_INVALID;
    int ch = v->kind == 1 ? v->channels : (int)v->in_ch;
    for (uint32_t i = 0; i < cnt; i++) {
        const uint8_t* d = (const uint8_t*)pd + 16 * i;
        fxslot* f = &nf[n];
        memset(f, 0, sizeof *f);
        uint64_t obj;
        uint32_t init, och;
        memcpy(&obj, d, 8);
        memcpy(&init, d + 8, 4);
        memcpy(&och, d + 12, 4);
        if (!obj || och > 8 || och == 0) { for (int k = 0; k < n; k++) fx_unlock_release(c, &nf[k]); return XA_INVALID; }
        f->obj = obj;
        f->enabled = init != 0;
        f->in_ch = ch;
        f->out_ch = (int)och;
        make_fmt(f->fmt_in, ch);
        make_fmt(f->fmt_out, (int)och);
        if (*(uint64_t*)obj == (uint64_t)vt_fx) {
            f->host = (hostfx*)obj;
            __atomic_add_fetch(&f->host->refs, 1, __ATOMIC_RELAXED);
            f->host->ich = ch;
            f->host->och = (int)och;
            fx_alloc(f->host);
            f->host->locked = f->locked = 1;
        } else {
            gcall(c, obj, 1, 1, 0, 0, 0, 0, 0);
            static const uint8_t iid_p[16] = { 0x66, 0x5c, 0xd9, 0x26, 0xf2, 0x80, 0x9a, 0x49, 0xad, 0x54, 0x5a, 0xe7, 0xf0, 0x1c, 0x6d, 0x98 };
            static const uint8_t iid_p27[16] = { 0x01, 0xc0, 0x0b, 0xa9, 0x97, 0xe8, 0x97, 0xe8, 0x55, 0xe4, 0x9e, 0x47, 0, 0, 0, 1 };
            uint64_t p = 0;
            if (gcall(c, obj, 0, 3, (uint64_t)iid_p, (uint64_t)&p, 0, 0, 0) & 0x80000000u) {
                p = 0;
                if (gcall(c, obj, 0, 3, (uint64_t)iid_p27, (uint64_t)&p, 0, 0, 0) & 0x80000000u) p = 0;
            }
            f->params = p;
            uint8_t lin[16], lout[16];
            uint64_t fi = (uint64_t)f->fmt_in, fo = (uint64_t)f->fmt_out;
            uint32_t mx = CHUNK;
            memcpy(lin, &fi, 8); memcpy(lin + 8, &mx, 4); memset(lin + 12, 0, 4);
            memcpy(lout, &fo, 8); memcpy(lout + 8, &mx, 4); memset(lout + 12, 0, 4);
            uint32_t hr = (uint32_t)gcall(c, obj, 8, 5, 1, (uint64_t)lin, 1, (uint64_t)lout, 0);
            if (hr & 0x80000000u) {
                fprintf(stderr, "[y0 audio] XAPO LockForProcess failed %08x\n", hr);
                n++;
                for (int k = 0; k < n; k++) fx_unlock_release(c, &nf[k]);
                return hr;
            }
            f->locked = 1;
        }
        ch = (int)och;
        n++;
    }
    pthread_mutex_lock(&v->lk);
    fxslot old[MAXFX];
    int nold = v->nfx;
    memcpy(old, v->fx, sizeof old);
    memcpy(v->fx, nf, sizeof(fxslot) * (size_t)n);
    v->nfx = n;
    memset(v->mat_set, 0, sizeof v->mat_set);
    pthread_mutex_unlock(&v->lk);
    for (int k = 0; k < nold; k++) fx_unlock_release(c, &old[k]);
    return 0;
}

static void v_SetEffectChain(y0_ctx* c) { RET(c, set_chain(c, V(c), (const uint8_t*)c->rdx)); }
static void v_EnableEffect(y0_ctx* c) {
    voice* v = V(c);
    uint32_t i = (uint32_t)c->rdx;
    if (i >= (uint32_t)v->nfx) { RET(c, XA_INVALID); return; }
    v->fx[i].enabled = 1;
    RET(c, 0);
}
static void v_DisableEffect(y0_ctx* c) {
    voice* v = V(c);
    uint32_t i = (uint32_t)c->rdx;
    if (i >= (uint32_t)v->nfx) { RET(c, XA_INVALID); return; }
    v->fx[i].enabled = 0;
    RET(c, 0);
}
static void v_GetEffectState(y0_ctx* c) {
    voice* v = V(c);
    uint32_t i = (uint32_t)c->rdx;
    if (c->r8 && i < (uint32_t)v->nfx) *(uint32_t*)c->r8 = (uint32_t)v->fx[i].enabled;
}
static void v_SetEffectParameters(y0_ctx* c) {
    voice* v = V(c);
    uint32_t i = (uint32_t)c->rdx;
    if (i >= (uint32_t)v->nfx) { RET(c, XA_INVALID); return; }
    fxslot* f = &v->fx[i];
    if (f->host) { pthread_mutex_lock(&v->lk); fx_set_params(f->host, (const uint8_t*)c->r8, (uint32_t)c->r9); pthread_mutex_unlock(&v->lk); RET(c, 0); return; }
    if (!f->params) { RET(c, XA_INVALID); return; }
    gcall(c, f->params, 3, 3, c->r8, c->r9, 0, 0, 0);
    RET(c, 0);
}
static void v_GetEffectParameters(y0_ctx* c) {
    voice* v = V(c);
    uint32_t i = (uint32_t)c->rdx;
    if (i >= (uint32_t)v->nfx) { RET(c, XA_INVALID); return; }
    fxslot* f = &v->fx[i];
    if (f->host) { pthread_mutex_lock(&v->lk); fx_get_params(f->host, (uint8_t*)c->r8, (uint32_t)c->r9); pthread_mutex_unlock(&v->lk); RET(c, 0); return; }
    if (!f->params) { RET(c, XA_INVALID); return; }
    gcall(c, f->params, 4, 3, c->r8, c->r9, 0, 0, 0);
    RET(c, 0);
}
static int filter_ok(const uint8_t* p, vfilter* out, int v28) {
    int32_t type;
    float freq, q;
    memcpy(&type, p, 4);
    memcpy(&freq, p + 4, 4);
    memcpy(&q, p + 8, 4);
    if (type < 0 || type > (v28 ? 5 : 3) || !(freq >= 0 && freq <= 1) || !(q > 0 && q <= 1.5f)) return 0;
    out->type = type;
    out->freq = freq;
    out->q = q;
    return 1;
}
static int voice_is28(voice* v);
static void v_SetFilterParameters(y0_ctx* c) {
    voice* v = V(c);
    vfilter f;
    if (!c->rdx || !(v->cflags & 8) || !filter_ok((const uint8_t*)c->rdx, &f, voice_is28(v))) { RET(c, XA_INVALID); return; }
    pthread_mutex_lock(&v->lk);
    v->filt_pending = f;
    v->filt_dirty = 1;
    pthread_mutex_unlock(&v->lk);
    RET(c, 0);
}
static void v_GetFilterParameters(y0_ctx* c) {
    voice* v = V(c);
    uint8_t* p = (uint8_t*)c->rdx;
    if (!p || !(v->cflags & 8)) return;
    memcpy(p, &v->filt.type, 4); memcpy(p + 4, &v->filt.freq, 4); memcpy(p + 8, &v->filt.q, 4);
}
static int find_send(voice* v, voice* dest);
static void v_SetOutputFilterParameters(y0_ctx* c) {
    voice* v = V(c);
    vfilter f;
    int k = find_send(v, (voice*)c->rdx);
    if (k < 0 || !c->r8 || !(v->send_flags[k] & 0x80) || !filter_ok((const uint8_t*)c->r8, &f, voice_is28(v))) { RET(c, XA_INVALID); return; }
    pthread_mutex_lock(&v->lk);
    v->sfilt[k].type = f.type; v->sfilt[k].freq = f.freq; v->sfilt[k].q = f.q;
    pthread_mutex_unlock(&v->lk);
    RET(c, 0);
}
static void v_GetOutputFilterParameters(y0_ctx* c) {
    voice* v = V(c);
    int k = find_send(v, (voice*)c->rdx);
    uint8_t* p = (uint8_t*)c->r8;
    if (k < 0 || !p || !(v->send_flags[k] & 0x80)) return;
    memcpy(p, &v->sfilt[k].type, 4); memcpy(p + 4, &v->sfilt[k].freq, 4); memcpy(p + 8, &v->sfilt[k].q, 4);
}

#if __has_include(<libavcodec/avcodec.h>)
#include <libavcodec/avcodec.h>
#include <libavutil/channel_layout.h>
static struct {
    int tried, ok;
    const AVCodec* (*find_decoder)(enum AVCodecID);
    AVCodecContext* (*alloc_context3)(const AVCodec*);
    int (*open2)(AVCodecContext*, const AVCodec*, AVDictionary**);
    int (*send_packet)(AVCodecContext*, const AVPacket*);
    int (*receive_frame)(AVCodecContext*, AVFrame*);
    void (*free_context)(AVCodecContext**);
    AVPacket* (*packet_alloc)(void);
    void (*packet_free)(AVPacket**);
    AVFrame* (*frame_alloc)(void);
    void (*frame_free)(AVFrame**);
    void* (*mallocz)(size_t);
    void (*layout_default)(AVChannelLayout*, int);
} av;
typedef struct { AVCodecContext* ctx; AVPacket* pkt; AVFrame* frm; } wmadec;
static void* av_lib(const char* name, int major) {
    static const char* dirs[] = { "", "/opt/homebrew/lib/", "/usr/local/lib/" };
    char p[256];
    for (int i = 0; i < 3; i++) {
        snprintf(p, sizeof p, "%slib%s.%d.dylib", dirs[i], name, major);
        void* h = dlopen(p, RTLD_NOW | RTLD_LOCAL);
        if (h) return h;
    }
    return NULL;
}
static int av_load(void) {
    if (av.tried) return av.ok;
    av.tried = 1;
    void* c = av_lib("avcodec", LIBAVCODEC_VERSION_MAJOR);
    void* u = av_lib("avutil", LIBAVUTIL_VERSION_MAJOR);
    if (!c || !u) return 0;
    av.find_decoder = dlsym(c, "avcodec_find_decoder");
    av.alloc_context3 = dlsym(c, "avcodec_alloc_context3");
    av.open2 = dlsym(c, "avcodec_open2");
    av.send_packet = dlsym(c, "avcodec_send_packet");
    av.receive_frame = dlsym(c, "avcodec_receive_frame");
    av.free_context = dlsym(c, "avcodec_free_context");
    av.packet_alloc = dlsym(c, "av_packet_alloc");
    av.packet_free = dlsym(c, "av_packet_free");
    av.frame_alloc = dlsym(u, "av_frame_alloc");
    av.frame_free = dlsym(u, "av_frame_free");
    av.mallocz = dlsym(u, "av_mallocz");
    av.layout_default = dlsym(u, "av_channel_layout_default");
    av.ok = av.find_decoder && av.alloc_context3 && av.open2 && av.send_packet && av.receive_frame && av.free_context && av.packet_alloc && av.packet_free &&
            av.frame_alloc && av.frame_free && av.mallocz && av.layout_default;
    return av.ok;
}
static void* wma_open(int tag, int ch, int rate, int block, int avg, int bits) {
    if (!av_load()) { fprintf(stderr, "[y0 audio] xWMA decoding needs FFmpeg's libavcodec.%d and libavutil.%d; install FFmpeg\n", LIBAVCODEC_VERSION_MAJOR, LIBAVUTIL_VERSION_MAJOR); return NULL; }
    const AVCodec* codec = av.find_decoder(tag == 0x161 ? AV_CODEC_ID_WMAV2 : AV_CODEC_ID_WMAPRO);
    if (!codec) { fprintf(stderr, "[y0 audio] FFmpeg has no %s decoder\n", tag == 0x161 ? "wmav2" : "wmapro"); return NULL; }
    wmadec* w = calloc(1, sizeof *w);
    w->ctx = av.alloc_context3(codec);
    w->ctx->sample_rate = rate;
    w->ctx->block_align = block;
    w->ctx->bit_rate = (int64_t)avg * 8;
    w->ctx->bits_per_coded_sample = bits;
    av.layout_default(&w->ctx->ch_layout, ch);
    int n = tag == 0x161 ? 6 : 18;
    w->ctx->extradata = av.mallocz((size_t)n + AV_INPUT_BUFFER_PADDING_SIZE);
    w->ctx->extradata_size = n;
    if (tag == 0x161) w->ctx->extradata[4] = 31;
    else { w->ctx->extradata[0] = 16; w->ctx->extradata[2] = 3; w->ctx->extradata[14] = 224; }
    if (av.open2(w->ctx, codec, NULL) < 0) { av.free_context(&w->ctx); free(w); fprintf(stderr, "[y0 audio] FFmpeg could not open the xWMA decoder\n"); return NULL; }
    w->pkt = av.packet_alloc();
    w->frm = av.frame_alloc();
    return w;
}
static float* wma_decode(void* wp, const uint8_t* data, uint32_t bytes, int block, int ch, uint64_t* frames) {
    wmadec* w = wp;
    size_t cap = 0, n = 0;
    float* out = NULL;
    uint8_t* pk = calloc(1, (size_t)block + AV_INPUT_BUFFER_PADDING_SIZE);
    for (uint32_t off = 0; off + (uint32_t)block <= bytes; off += (uint32_t)block) {
        memcpy(pk, data + off, (size_t)block);
        w->pkt->data = pk;
        w->pkt->size = block;
        if (av.send_packet(w->ctx, w->pkt) < 0) continue;
        while (av.receive_frame(w->ctx, w->frm) == 0) {
            int ns = w->frm->nb_samples, fc = w->frm->ch_layout.nb_channels;
            if (n + (size_t)ns > cap) { cap = (n + (size_t)ns) * 2; out = realloc(out, cap * (size_t)ch * sizeof(float)); }
            for (int i = 0; i < ns; i++)
                for (int c = 0; c < ch; c++) {
                    int sc = c < fc ? c : fc - 1;
                    float s = 0;
                    switch (w->frm->format) {
                    case AV_SAMPLE_FMT_FLTP: s = ((const float*)w->frm->extended_data[sc])[i]; break;
                    case AV_SAMPLE_FMT_FLT: s = ((const float*)w->frm->extended_data[0])[i * fc + sc]; break;
                    case AV_SAMPLE_FMT_S16P: s = ((const int16_t*)w->frm->extended_data[sc])[i] / 32768.0f; break;
                    case AV_SAMPLE_FMT_S16: s = ((const int16_t*)w->frm->extended_data[0])[i * fc + sc] / 32768.0f; break;
                    default: break;
                    }
                    out[(n + (size_t)i) * (size_t)ch + (size_t)c] = s;
                }
            n += (size_t)ns;
        }
    }
    free(pk);
    *frames = n;
    return out;
}
static void wma_close(void* wp) {
    wmadec* w = wp;
    if (!w) return;
    av.packet_free(&w->pkt);
    av.frame_free(&w->frm);
    av.free_context(&w->ctx);
    free(w);
}
#else
static void* wma_open(int tag, int ch, int rate, int block, int avg, int bits) { fprintf(stderr, "[y0 audio] xWMA decoding unavailable: host built without FFmpeg headers\n"); return NULL; }
static float* wma_decode(void* w, const uint8_t* d, uint32_t b, int block, int ch, uint64_t* frames) { *frames = 0; return NULL; }
static void wma_close(void* w) { }
#endif

static const int16_t adpcm_std[7][2] = { { 256, 0 }, { 512, -256 }, { 0, 0 }, { 192, 64 }, { 240, 0 }, { 460, -208 }, { 392, -232 } };
static const int adpcm_adapt[16] = { 230, 230, 230, 230, 307, 409, 512, 614, 768, 614, 512, 409, 307, 230, 230, 230 };

static int16_t* adpcm_decode(voice* v, const uint8_t* data, uint32_t bytes, uint64_t* frames) {
    int ch = v->channels, spb = v->adpcm_spb, blk = v->src_block;
    uint32_t nb = bytes / (uint32_t)blk;
    int16_t* out = malloc((size_t)nb * (size_t)spb * (size_t)ch * 2 + 2);
    for (uint32_t b = 0; b < nb; b++) {
        const uint8_t* p = data + (size_t)b * (size_t)blk;
        int16_t* o = out + (size_t)b * (size_t)spb * (size_t)ch;
        int pred[2], delta[2], s1[2], s2[2];
        for (int c = 0; c < ch; c++) pred[c] = p[c] < v->adpcm_ncoef ? p[c] : 0;
        p += ch;
        for (int c = 0; c < ch; c++, p += 2) delta[c] = (int16_t)(p[0] | p[1] << 8);
        for (int c = 0; c < ch; c++, p += 2) s1[c] = (int16_t)(p[0] | p[1] << 8);
        for (int c = 0; c < ch; c++, p += 2) s2[c] = (int16_t)(p[0] | p[1] << 8);
        for (int c = 0; c < ch; c++) { o[c] = (int16_t)s2[c]; o[ch + c] = (int16_t)s1[c]; }
        int total = (spb - 2) * ch;
        for (int k = 0; k < total; k++) {
            int c = k % ch;
            int nib = k & 1 ? p[k / 2] & 15 : p[k / 2] >> 4;
            int sn = nib >= 8 ? nib - 16 : nib;
            int pr = (s1[c] * v->adpcm_coef[pred[c]][0] + s2[c] * v->adpcm_coef[pred[c]][1]) / 256 + sn * delta[c];
            pr = pr < -32768 ? -32768 : pr > 32767 ? 32767 : pr;
            s2[c] = s1[c];
            s1[c] = pr;
            delta[c] = adpcm_adapt[nib] * delta[c] / 256;
            if (delta[c] < 16) delta[c] = 16;
            o[2 * ch + k] = (int16_t)pr;
        }
    }
    *frames = (uint64_t)nb * (uint64_t)spb;
    return out;
}

static uint32_t setup_format(voice* v, const uint8_t* wf) {
    uint16_t cb = 0;
    memcpy(&v->fmt_tag, wf, 2);
    memcpy(&v->channels, wf + 2, 2);
    memcpy(&v->rate, wf + 4, 4);
    memcpy(&v->block, wf + 12, 2);
    memcpy(&v->bits, wf + 14, 2);
    if (v->fmt_tag != 1) memcpy(&cb, wf + 16, 2);
    uint32_t avg;
    memcpy(&avg, wf + 8, 4);
    if (v->fmt_tag == 0xfffe) {
        uint16_t sub;
        memcpy(&sub, wf + 24, 2);
        v->fmt_tag = sub;
    }
    v->src_tag = v->fmt_tag;
    v->src_block = v->block;
    if (!v->channels || v->channels > 64 || v->rate < 1000 || v->rate > 200000) return XA_INVALID;
    if (v->fmt_tag == 1) return (v->bits == 8 || v->bits == 16 || v->bits == 24 || v->bits == 32) && v->block == v->channels * v->bits / 8 ? 0 : XA_INVALID;
    if (v->fmt_tag == 3) return v->bits == 32 && v->block == v->channels * 4 ? 0 : XA_INVALID;
    if (v->fmt_tag == 2) {
        if (cb < 32 || v->channels > 2 || v->bits != 4) return XA_INVALID;
        memcpy(&v->adpcm_spb, wf + 18, 2);
        memcpy(&v->adpcm_ncoef, wf + 20, 2);
        if (v->adpcm_ncoef < 7 || v->adpcm_ncoef > 32 || v->adpcm_spb < 2) return XA_INVALID;
        if ((int)v->block != (v->adpcm_spb - 2) * v->channels / 2 + 7 * v->channels) return XA_INVALID;
        for (int i = 0; i < v->adpcm_ncoef; i++) { memcpy(&v->adpcm_coef[i][0], wf + 22 + 4 * i, 2); memcpy(&v->adpcm_coef[i][1], wf + 24 + 4 * i, 2); }
        for (int i = 0; i < 7; i++) if (v->adpcm_coef[i][0] != adpcm_std[i][0] || v->adpcm_coef[i][1] != adpcm_std[i][1]) return XA_INVALID;
        v->bits = 16;
        v->block = (uint16_t)(2 * v->channels);
        return 0;
    }
    if (v->fmt_tag == 0x161 || v->fmt_tag == 0x162) {
        v->wma = wma_open(v->fmt_tag, v->channels, (int)v->rate, v->block, (int)avg, v->bits);
        if (!v->wma) return XA_XWMA_ERROR;
        v->bits = 32;
        v->block = (uint16_t)(4 * v->channels);
        return 0;
    }
    fprintf(stderr, "[y0 audio] CreateSourceVoice: unsupported format tag 0x%x (XMA2 and other console formats have no PC decoder)\n", v->fmt_tag);
    return XA_INVALID;
}

static void destroy_voice_mem(voice* v) {
    for (int k = 0; k < MAXQ; k++) free_dec(v, k);
    wma_close(v->wma);
    v->wma = NULL;
}

static uint64_t engine_refs;
static void e_QueryInterface(y0_ctx* c) {
    uint64_t* out = (uint64_t*)c->r8;
    const void* g = (const void*)c->rdx;
    if (!out) { RET(c, 0x80004003u); return; }
    if (iid_unknown(g) || iid_is(g, 0x2b02e3cf, 0x2e0b, 0x4ec3, 0xbe451b2a3fe7210dull) || iid_is(g, 0x60d8dac8, 0x5aa1, 0x4e8e, 0xb5972f5e2883d484ull) ||
        iid_is(g, 0x8bcf1f58, 0x9fe7, 0x4583, 0x8ac6e2adc465c8bbull)) {
        *out = c->rcx;
        __atomic_add_fetch(&engine_refs, 1, __ATOMIC_RELAXED);
        RET(c, 0);
        return;
    }
    *out = 0;
    RET(c, 0x80004002u);
}
static void e_AddRef(y0_ctx* c) { RET(c, __atomic_add_fetch(&engine_refs, 1, __ATOMIC_RELAXED)); }
static void e_Release(y0_ctx* c) {
    uint64_t n = __atomic_sub_fetch(&engine_refs, 1, __ATOMIC_ACQ_REL);
    if (n == 0) {
        engine_running = 0;
        pthread_mutex_lock(&vlk);
        for (int i = 0; i < MAXV; i++) if (voices[i]) { voices[i]->alive = 0; voices[i] = NULL; }
        master_voice = NULL;
        engine_cb = 0;
        pthread_mutex_unlock(&vlk);
    }
    RET(c, n);
}
static void e_GetDeviceCount(y0_ctx* c) { *(uint32_t*)c->rdx = 1; RET(c, 0); }
static void e_GetDeviceDetails(y0_ctx* c) {
    uint8_t* d = (uint8_t*)c->r8;
    memset(d, 0, 256 * 2 * 2 + 4 + 40);
    const char* name = "Default Output";
    for (int i = 0; name[i]; i++) ((uint16_t*)d)[i] = (uint16_t)name[i];
    for (int i = 0; name[i]; i++) ((uint16_t*)(d + 512))[i] = (uint16_t)name[i];
    uint32_t role = 0xf;
    memcpy(d + 1024, &role, 4);
    uint16_t fmt[9] = { 0xfffe, 2, 0, 0, 0, 0, 8, 32, 22 };
    uint32_t rate = OUT_RATE, avg = OUT_RATE * 8;
    memcpy(d + 1028, fmt, 4);
    memcpy(d + 1032, &rate, 4);
    memcpy(d + 1036, &avg, 4);
    memcpy(d + 1040, &fmt[6], 6);
    uint16_t valid = 32;
    uint32_t mask = 3;
    memcpy(d + 1046, &valid, 2);
    memcpy(d + 1048, &mask, 4);
    static const uint8_t ieee[16] = { 3, 0, 0, 0, 0, 0, 0x10, 0, 0x80, 0, 0, 0xaa, 0, 0x38, 0x9b, 0x71 };
    memcpy(d + 1052, ieee, 16);
    RET(c, 0);
}
static void e_Initialize(y0_ctx* c) { start_output(); engine_running = 1; RET(c, 0); }
static void e_RegisterForCallbacks(y0_ctx* c) { pthread_mutex_lock(&vlk); engine_cb = c->rdx; pthread_mutex_unlock(&vlk); RET(c, 0); }
static void e_UnregisterForCallbacks(y0_ctx* c) { pthread_mutex_lock(&vlk); if (engine_cb == c->rdx) engine_cb = 0; pthread_mutex_unlock(&vlk); }
static void drop_voice(voice* v) {
    pthread_mutex_lock(&vlk);
    for (int i = 0; i < MAXV; i++) if (voices[i] == v) voices[i] = NULL;
    pthread_mutex_unlock(&vlk);
    v->alive = 0;
}
static void e_CreateSourceVoice(y0_ctx* c) {
    const uint8_t* wf = (const uint8_t*)c->r8;
    uint64_t* out = (uint64_t*)c->rdx;
    if (!out || !wf) { RET(c, XA_INVALID); return; }
    float maxr;
    uint64_t a4 = ARG(c, 4);
    memcpy(&maxr, &a4, 4);
    voice* v = new_voice(1, vt_source);
    uint32_t hr = setup_format(v, wf);
    if (!hr && !(maxr >= 0.0005f && maxr <= 1024.0f)) hr = XA_INVALID;
    if (hr) { drop_voice(v); destroy_voice_mem(v); RET(c, hr); return; }
    v->max_ratio = maxr;
    v->callback = ARG(c, 5);
    v->cflags = (uint32_t)c->r9;
    apply_sends(v, (const uint8_t*)ARG(c, 6));
    hr = set_chain(c, v, (const uint8_t*)ARG(c, 7));
    if (hr) { drop_voice(v); destroy_voice_mem(v); RET(c, hr); return; }
    *out = (uint64_t)v;
    y0_log("XAudio2 source voice tag %u ch %u rate %u bits %u", v->src_tag, v->channels, v->rate, v->bits);
    RET(c, 0);
}
static void e_CreateSubmixVoice(y0_ctx* c) {
    uint64_t* out = (uint64_t*)c->rdx;
    if (!out || (uint32_t)c->r8 == 0 || (uint32_t)c->r8 > 64 || (uint32_t)c->r9 < 1000 || (uint32_t)c->r9 > 200000) { RET(c, XA_INVALID); return; }
    voice* v = new_voice(2, vt_master);
    init_bus(v, (uint32_t)c->r8, (uint32_t)c->r9, (uint32_t)ARG(c, 4));
    apply_sends(v, (const uint8_t*)ARG(c, 6));
    uint32_t hr = set_chain(c, v, (const uint8_t*)ARG(c, 7));
    if (hr) { drop_voice(v); RET(c, hr); return; }
    *out = (uint64_t)v;
    RET(c, 0);
}
static void e_CreateMasteringVoice(y0_ctx* c) {
    uint64_t* out = (uint64_t*)c->rdx;
    if (!out) { RET(c, XA_INVALID); return; }
    if (master_voice && master_voice->alive) { RET(c, XA_INVALID); return; }
    start_output();
    voice* v = new_voice(0, vt_master);
    init_bus(v, (uint32_t)c->r8, (uint32_t)c->r9, (uint32_t)ARG(c, 4));
    uint32_t hr = set_chain(c, v, (const uint8_t*)ARG(c, 6));
    if (hr) { drop_voice(v); RET(c, hr); return; }
    master_voice = v;
    *out = (uint64_t)v;
    RET(c, 0);
}
static void e_StartEngine(y0_ctx* c) { start_output(); engine_running = 1; RET(c, 0); }
static void e_StopEngine(y0_ctx* c) { engine_running = 0; }
static void e_CommitChanges(y0_ctx* c) { RET(c, 0); }
static void e_GetPerformanceData(y0_ctx* c) {
    uint8_t* p = (uint8_t*)c->rdx;
    if (!p) return;
    memset(p, 0, 64);
    uint32_t active = 0, total = 0;
    pthread_mutex_lock(&vlk);
    for (int i = 0; i < MAXV; i++) if (voices[i] && voices[i]->alive) { total++; if (voices[i]->kind == 1 && voices[i]->running) active++; }
    pthread_mutex_unlock(&vlk);
    uint32_t lat = (uint32_t)(ring_w - ring_r);
    memcpy(p + 28, &lat, 4);
    memcpy(p + 36, &active, 4);
    memcpy(p + 40, &total, 4);
}
static void e_SetDebugConfiguration(y0_ctx* c) { }

static void v_GetVoiceDetails(y0_ctx* c) {
    voice* v = V(c);
    uint32_t d[3] = { v->cflags, v->kind == 1 ? v->channels : v->in_ch, v->kind == 1 ? v->rate : v->in_rate };
    memcpy((void*)c->rdx, d, 12);
}
static void v_SetVolume(y0_ctx* c) {
    voice* v = V(c);
    float vol;
    memcpy(&vol, &c->xmm[1].f[0], 4);
    if (!(fabsf(vol) <= 16777216.0f)) { RET(c, XA_INVALID); return; }
    if (v->kind == 0) master_volume = vol; else v->volume = vol;
    RET(c, 0);
}
static void v_GetVolume(y0_ctx* c) { voice* v = V(c); *(float*)c->rdx = v->kind == 0 ? master_volume : v->volume; }
static void v_SetOutputVoices(y0_ctx* c) {
    voice* v = V(c);
    if (v->kind == 0) { RET(c, XA_INVALID); return; }
    pthread_mutex_lock(&v->lk);
    apply_sends(v, (const uint8_t*)c->rdx);
    pthread_mutex_unlock(&v->lk);
    RET(c, 0);
}
static void v_SetChannelVolumes(y0_ctx* c) {
    voice* v = V(c);
    uint32_t n = (uint32_t)c->rdx;
    if (!c->r8 || n != (uint32_t)out_channels(v)) { RET(c, XA_INVALID); return; }
    pthread_mutex_lock(&v->lk);
    for (uint32_t i = 0; i < n && i < 8; i++) v->chvol[i] = ((const float*)c->r8)[i];
    pthread_mutex_unlock(&v->lk);
    RET(c, 0);
}
static void v_GetChannelVolumes(y0_ctx* c) {
    voice* v = V(c);
    uint32_t n = (uint32_t)c->rdx;
    for (uint32_t i = 0; i < n; i++) ((float*)c->r8)[i] = i < 8 ? v->chvol[i] : 1;
}
static int find_send(voice* v, voice* dest) {
    if (!dest && v->nsends == 1) return 0;
    for (int k = 0; k < v->nsends; k++) if (v->sends[k] == dest || (!v->sends[k] && dest == master_voice)) return k;
    return -1;
}
static void v_SetOutputMatrix(y0_ctx* c) {
    voice* v = V(c);
    uint32_t sc = (uint32_t)c->r8, dc = (uint32_t)c->r9;
    const float* m = (const float*)ARG(c, 4);
    pthread_mutex_lock(&v->lk);
    int k = find_send(v, (voice*)c->rdx);
    uint32_t have = (uint32_t)out_channels(v);
    voice* d = k < 0 ? NULL : (v->sends[k] ? v->sends[k] : master_voice);
    if (k < 0 || !d || !m || sc != have || (d->kind != 1 && dc != d->in_ch) || sc > 8 || dc > 8) { pthread_mutex_unlock(&v->lk); RET(c, XA_INVALID); return; }
    memcpy(v->mat[k], m, sizeof(float) * sc * dc);
    v->mat_src[k] = (int)sc;
    v->mat_dst[k] = (int)dc;
    v->mat_set[k] = 1;
    pthread_mutex_unlock(&v->lk);
    RET(c, 0);
}
static void v_GetOutputMatrix(y0_ctx* c) {
    voice* v = V(c);
    int sc = (int)c->r8, dc = (int)c->r9;
    float* out = (float*)ARG(c, 4);
    pthread_mutex_lock(&v->lk);
    int k = find_send(v, (voice*)c->rdx);
    if (k >= 0 && v->mat_set[k] && v->mat_src[k] == sc && v->mat_dst[k] == dc) memcpy(out, v->mat[k], sizeof(float) * (size_t)(sc * dc));
    else if (sc > 0 && dc > 0 && sc <= 8 && dc <= 8) def_matrix(sc, dc, out);
    pthread_mutex_unlock(&v->lk);
}
static void v_DestroyVoice(y0_ctx* c) {
    voice* v = V(c);
    pthread_mutex_lock(&vlk);
    for (int i = 0; i < MAXV; i++) if (voices[i] == v) voices[i] = NULL;
    if (master_voice == v) master_voice = NULL;
    pthread_mutex_unlock(&vlk);
    pthread_mutex_lock(&v->lk);
    v->alive = 0;
    fxslot old[MAXFX];
    int n = v->nfx;
    memcpy(old, v->fx, sizeof old);
    v->nfx = 0;
    destroy_voice_mem(v);
    pthread_mutex_unlock(&v->lk);
    for (int k = 0; k < n; k++) fx_unlock_release(c, &old[k]);
}
static void s_Start(y0_ctx* c) { V(c)->running = 1; V(c)->tails = 0; RET(c, 0); }
static void s_Stop(y0_ctx* c) {
    voice* v = V(c);
    pthread_mutex_lock(&v->lk);
    v->tails = ((uint32_t)c->rdx & 0x20) && v->nfx > 0;
    v->running = 0;
    pthread_mutex_unlock(&v->lk);
    RET(c, 0);
}
static void s_SubmitSourceBuffer(y0_ctx* c) {
    voice* v = V(c);
    xbuf b;
    if (!c->rdx) { RET(c, XA_INVALID); return; }
    memcpy(&b, (void*)c->rdx, sizeof b);
    if (!b.bytes || !b.data || b.bytes > 0x80000000u) { RET(c, XA_INVALID); return; }
    void* dec = NULL;
    uint64_t frames = 0;
    if (v->src_tag == 2) {
        if (b.bytes % v->src_block) { RET(c, XA_INVALID); return; }
        dec = adpcm_decode(v, (const uint8_t*)b.data, b.bytes, &frames);
    } else if (v->src_tag == 0x161 || v->src_tag == 0x162) {
        if (!c->r8) { RET(c, XA_INVALID); return; }
        pthread_mutex_lock(&v->lk);
        dec = wma_decode(v->wma, (const uint8_t*)b.data, b.bytes, v->src_block, v->channels, &frames);
        pthread_mutex_unlock(&v->lk);
        if (!dec) { RET(c, XA_XWMA_ERROR); return; }
    } else if (b.bytes % v->block) { RET(c, XA_INVALID); return; }
    if (dec) { b.data = (uint64_t)dec; b.bytes = (uint32_t)(frames * v->block); }
    uint64_t total = b.bytes / v->block;
    if ((uint64_t)b.play_begin + b.play_len > total || (b.loop_count && (b.loop_begin < b.play_begin || (uint64_t)b.loop_begin + b.loop_len > (b.play_len ? (uint64_t)b.play_begin + b.play_len : total))) ||
        (b.loop_count > 254 && b.loop_count != 255)) {
        free(dec);
        RET(c, XA_INVALID);
        return;
    }
    pthread_mutex_lock(&v->lk);
    int next = (v->qt + 1) % MAXQ;
    if (next == v->qh) { pthread_mutex_unlock(&v->lk); free(dec); RET(c, XA_INVALID); return; }
    v->q[v->qt] = b;
    v->dec[v->qt] = dec;
    v->qt = next;
    pthread_mutex_unlock(&v->lk);
    RET(c, 0);
}
static void s_FlushSourceBuffers(y0_ctx* c) {
    voice* v = V(c);
    pthread_mutex_lock(&v->lk);
    int keep = v->running && v->qh != v->qt && (v->started_cur || v->pos > 0);
    int k = keep ? (v->qh + 1) % MAXQ : v->qh;
    for (int j = k; j != v->qt; j = (j + 1) % MAXQ) { queue_cb(v, 4, v->q[j].ctx); free_dec(v, j); }
    v->qt = k;
    if (!keep) { v->started_cur = 0; v->pos = 0; v->loops_done = 0; }
    pthread_mutex_unlock(&v->lk);
    RET(c, 0);
}
static void s_Discontinuity(y0_ctx* c) { RET(c, 0); }
static void s_ExitLoop(y0_ctx* c) { voice* v = V(c); if (v->qh != v->qt) v->q[v->qh].loop_count = 0; RET(c, 0); }
static void s_GetState(y0_ctx* c) {
    voice* v = V(c);
    pthread_mutex_lock(&v->lk);
    uint8_t* s = (uint8_t*)c->rdx;
    uint64_t cur = v->qh != v->qt ? v->q[v->qh].ctx : 0;
    uint32_t n = (uint32_t)((v->qt - v->qh + MAXQ) % MAXQ);
    memcpy(s, &cur, 8);
    memcpy(s + 8, &n, 4);
    if (!(voice_is28(v) && ((uint32_t)c->r8 & 0x100))) memcpy(s + 12, &v->played, 8);
    pthread_mutex_unlock(&v->lk);
}
static void s_SetFrequencyRatio(y0_ctx* c) {
    voice* v = V(c);
    float r;
    memcpy(&r, &c->xmm[1].f[0], 4);
    if (!(r >= 0.0005f && r <= 1024.0f)) { RET(c, XA_INVALID); return; }
    if (v->cflags & 2) { RET(c, XA_INVALID); return; }
    v->ratio = r > v->max_ratio ? v->max_ratio : r;
    RET(c, 0);
}
static void s_GetFrequencyRatio(y0_ctx* c) { *(float*)c->rdx = V(c)->ratio; }
static void s_SetSourceSampleRate(y0_ctx* c) {
    voice* v = V(c);
    uint32_t r = (uint32_t)c->rdx;
    if (r < 1000 || r > 200000 || v->qh != v->qt) { RET(c, XA_INVALID); return; }
    v->rate = r;
    RET(c, 0);
}

static void fill_voice_vt(uint64_t* vt) {
    y0_hostfn f[19] = { v_GetVoiceDetails, v_SetOutputVoices, v_SetEffectChain, v_EnableEffect, v_DisableEffect, v_GetEffectState, v_SetEffectParameters,
                        v_GetEffectParameters, v_SetFilterParameters, v_GetFilterParameters, v_SetOutputFilterParameters, v_GetOutputFilterParameters,
                        v_SetVolume, v_GetVolume, v_SetChannelVolumes, v_GetChannelVolumes, v_SetOutputMatrix, v_GetOutputMatrix, v_DestroyVoice };
    for (int i = 0; i < 19; i++) vt[i] = y0_thunk_new("xaudio2", "IXAudio2Voice", f[i]);
}

uint64_t y0_xaudio2_create(void) {
    __atomic_add_fetch(&engine_refs, 1, __ATOMIC_RELAXED);
    if (engine_obj[0]) return (uint64_t)engine_obj;
    y0_hostfn e[16] = { e_QueryInterface, e_AddRef, e_Release, e_GetDeviceCount, e_GetDeviceDetails, e_Initialize,
                        e_RegisterForCallbacks, e_UnregisterForCallbacks, e_CreateSourceVoice, e_CreateSubmixVoice,
                        e_CreateMasteringVoice, e_StartEngine, e_StopEngine, e_CommitChanges, e_GetPerformanceData, e_SetDebugConfiguration };
    for (int i = 0; i < 16; i++) vt_engine[i] = y0_thunk_new("xaudio2", "IXAudio2", e[i]);
    fill_voice_vt(vt_master);
    fill_voice_vt(vt_source);
    y0_hostfn s[10] = { s_Start, s_Stop, s_SubmitSourceBuffer, s_FlushSourceBuffers, s_Discontinuity, s_ExitLoop, s_GetState,
                        s_SetFrequencyRatio, s_GetFrequencyRatio, s_SetSourceSampleRate };
    for (int i = 0; i < 10; i++) vt_source[19 + i] = y0_thunk_new("xaudio2", "IXAudio2SourceVoice", s[i]);
    engine_obj[0] = (uint64_t)vt_engine;
    return (uint64_t)engine_obj;
}

static uint64_t vt_engine28[13], vt_source28[29], vt_master28[20];
static uint64_t engine_obj28[2];
static int voice_is28(voice* v) { return v->vtbl == (uint64_t)vt_source28 || v->vtbl == (uint64_t)vt_master28; }
static void v_GetVoiceDetails28(y0_ctx* c) {
    voice* v = V(c);
    uint32_t d[4] = { v->cflags, 0, v->kind == 1 ? v->channels : v->in_ch, v->kind == 1 ? v->rate : v->in_rate };
    memcpy((void*)c->rdx, d, 16);
}
static void m_GetChannelMask(y0_ctx* c) { if (c->rdx) *(uint32_t*)c->rdx = V(c)->in_ch == 1 ? 4 : V(c)->in_ch >= 6 ? 0x3f : 3; RET(c, 0); }
static void as28(voice* v, uint64_t* vt) {
    v->vtbl = (uint64_t)vt;
    filter_default28(&v->filt);
    for (int i = 0; i < 8; i++) filter_default28(&v->sfilt[i]);
}
static void e28_CreateSourceVoice(y0_ctx* c) { uint64_t* out = (uint64_t*)c->rdx; uint64_t was = out ? *out : 0; e_CreateSourceVoice(c); if (out && *out && *out != was && !c->rax) as28((voice*)*out, vt_source28); }
static void e28_CreateSubmixVoice(y0_ctx* c) { uint64_t* out = (uint64_t*)c->rdx; uint64_t was = out ? *out : 0; e_CreateSubmixVoice(c); if (out && *out && *out != was && !c->rax) as28((voice*)*out, vt_master28); }
static void e28_CreateMasteringVoice(y0_ctx* c) { uint64_t* out = (uint64_t*)c->rdx; e_CreateMasteringVoice(c); if (out && *out) ((voice*)*out)->vtbl = (uint64_t)vt_master28; }

uint64_t y0_xaudio28_create(void) {
    if (engine_obj28[0]) { __atomic_add_fetch(&engine_refs, 1, __ATOMIC_RELAXED); return (uint64_t)engine_obj28; }
    y0_xaudio2_create();
    y0_hostfn e[13] = { e_QueryInterface, e_AddRef, e_Release, e_RegisterForCallbacks, e_UnregisterForCallbacks, e28_CreateSourceVoice,
                        e28_CreateSubmixVoice, e28_CreateMasteringVoice, e_StartEngine, e_StopEngine, e_CommitChanges, e_GetPerformanceData,
                        e_SetDebugConfiguration };
    for (int i = 0; i < 13; i++) vt_engine28[i] = y0_thunk_new("xaudio2_9", "IXAudio2", e[i]);
    memcpy(vt_source28, vt_source, sizeof vt_source);
    memcpy(vt_master28, vt_master, sizeof vt_master);
    vt_source28[0] = vt_master28[0] = y0_thunk_new("xaudio2_9", "IXAudio2Voice", v_GetVoiceDetails28);
    vt_master28[19] = y0_thunk_new("xaudio2_9", "IXAudio2MasteringVoice", m_GetChannelMask);
    engine_obj28[0] = (uint64_t)vt_engine28;
    return (uint64_t)engine_obj28;
}
static void h_XAudio2Create(y0_ctx* c) {
    if (!c->rcx) { RET(c, 0x80004003u); return; }
    *(uint64_t*)c->rcx = y0_xaudio28_create();
    start_output();
    engine_running = 1;
    RET(c, 0);
}
static void h_XAudio2CreateWithVersionInfo(y0_ctx* c) { h_XAudio2Create(c); }
static void h_CreateAudioVolumeMeter(y0_ctx* c) { if (!c->rcx) { RET(c, 0x80004003u); return; } *(uint64_t*)c->rcx = new_hostfx(FX_METER); RET(c, 0); }
static void h_CreateAudioReverb(y0_ctx* c) { if (!c->rcx) { RET(c, 0x80004003u); return; } *(uint64_t*)c->rcx = new_hostfx(FX_REVERB); RET(c, 0); }
static void create_fx(y0_ctx* c, int init) {
    const uint8_t* g = (const uint8_t*)c->rcx;
    uint64_t* out = (uint64_t*)c->rdx;
    if (!out || !g) { RET(c, 0x80004003u); return; }
    *out = 0;
    uint32_t d1 = *(const uint32_t*)g;
    int kind = 0;
    if (d1 == 0xf5e01117 || (d1 == 0xa90bc001 && g[15] == 0)) kind = FX_EQ;
    else if (d1 == 0xc4137916 || (d1 == 0xa90bc001 && g[15] == 1)) kind = FX_LIMITER;
    else if (d1 == 0x7d9aca56 || (d1 == 0xa90bc001 && g[15] == 2)) kind = FX_FXREVERB;
    else if (d1 == 0x5039d740 || (d1 == 0xa90bc001 && g[15] == 3)) kind = FX_ECHO;
    if (!kind) { RET(c, 0x80040154u); return; }
    uint64_t h = new_hostfx(kind);
    if (init && c->r8 && c->r9) fx_set_params((hostfx*)h, (const uint8_t*)c->r8, (uint32_t)c->r9);
    *out = h;
    RET(c, 0);
}
static void h_CreateFX(y0_ctx* c) { create_fx(c, 1); }
static void h_CreateFX27(y0_ctx* c) { create_fx(c, 0); }
typedef struct { float x, y, z; } v3;
typedef struct { float inner_angle, outer_angle, inner_vol, outer_vol, inner_lpf, outer_lpf, inner_rev, outer_rev; } x3cone;
typedef struct { float dist, val; } x3pt;
typedef struct { const x3pt* pts; uint32_t n; } x3curve;
typedef struct { v3 front, top, pos, vel; const x3cone* cone; } x3listener;
typedef struct {
    const x3cone* cone;
    v3 front, top, pos, vel;
    float inner_radius, inner_radius_angle;
    uint32_t nch;
    float ch_radius;
    const float* azimuths;
    const x3curve *vol_curve, *lfe_curve, *lpf_direct_curve, *lpf_reverb_curve, *reverb_curve;
    float curve_scaler, doppler_scaler;
} x3emitter;
typedef struct {
    float* matrix;
    float* delays;
    uint32_t src_ch, dst_ch;
    float lpf_direct, lpf_reverb, reverb, doppler, angle, distance, emitter_vel, listener_vel;
} x3dsp;
typedef struct { uint32_t mask, nspk; int32_t lfe; float speed, speed_eps; } x3handle;

#define X3_PI 3.141592654f
#define X3_2PI 6.283185307f

static v3 v_sub(v3 a, v3 b) { return (v3){ a.x - b.x, a.y - b.y, a.z - b.z }; }
static v3 v_add(v3 a, v3 b) { return (v3){ a.x + b.x, a.y + b.y, a.z + b.z }; }
static v3 v_mul(v3 a, float s) { return (v3){ a.x * s, a.y * s, a.z * s }; }
static float v_dot(v3 a, v3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float v_len(v3 a) { return sqrtf(v_dot(a, a)); }
static v3 v_cross(v3 a, v3 b) { return (v3){ a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }

static float spk_azimuth(uint32_t bit) {
    switch (bit) {
    case 0x1: case 0x1000: return X3_PI * 7 / 4;
    case 0x2: case 0x4000: return X3_PI / 4;
    case 0x10: case 0x8000: return X3_PI * 5 / 4;
    case 0x20: case 0x20000: return X3_PI * 3 / 4;
    case 0x40: return X3_PI * 15 / 8;
    case 0x80: return X3_PI / 8;
    case 0x100: case 0x10000: return X3_PI;
    case 0x200: return X3_PI * 3 / 2;
    case 0x400: return X3_PI / 2;
    }
    return 0;
}

static float x3_curve(const x3curve* c, float d, float y0, float y1) {
    x3pt def[2] = { { 0, y0 }, { 1, y1 } };
    const x3pt* p = c && c->n ? c->pts : def;
    uint32_t n = c && c->n ? c->n : 2;
    if (d <= p[0].dist) return p[0].val;
    for (uint32_t i = 1; i < n; i++)
        if (d <= p[i].dist) {
            float span = p[i].dist - p[i - 1].dist;
            float t = span > 0 ? (d - p[i - 1].dist) / span : 1;
            return p[i - 1].val + t * (p[i].val - p[i - 1].val);
        }
    return p[n - 1].val;
}

static float x3_inverse(const x3curve* c, float d) {
    if (c && c->n) return x3_curve(c, d, 0, 0);
    return d > 1 ? 1 / d : 1;
}

static float x3_cone(const x3cone* k, float dist, float angle, float inner, float outer) {
    if (dist <= 1e-7f) return inner;
    float hi = k->inner_angle / 2, ho = k->outer_angle / 2;
    if (angle <= hi) return inner;
    if (angle < ho && ho > hi) return inner + (cosf(hi) - cosf(angle)) / (cosf(hi) - cosf(ho)) * (outer - inner);
    return outer;
}

static float x3_angle(v3 a, v3 b) {
    float la = v_len(a), lb = v_len(b);
    if (la <= 0 || lb <= 0) return X3_PI / 2;
    float d = v_dot(a, b) / (la * lb);
    return acosf(d > 1 ? 1 : d < -1 ? -1 : d);
}

static float wrap2pi(float a) {
    a = fmodf(a, X3_2PI);
    return a < 0 ? a + X3_2PI : a;
}

static void x3_pan(const float* az, const int* idx, int n, float a, float w, float* g) {
    if (n == 1) { g[idx[0]] += w; return; }
    a = wrap2pi(a);
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        float span = wrap2pi(az[j] - az[i]);
        if (span == 0) span = X3_2PI;
        float off = wrap2pi(a - az[i]);
        if (off > span) continue;
        float far = (1 + tanf(X3_PI / 2 * (off / span) - X3_PI / 4)) / 2;
        g[idx[j]] += w * far;
        g[idx[i]] += w * (1 - far);
        return;
    }
}

static int x3_supported(uint32_t m) {
    return m == 3 || m == 0xb || m == 0x107 || m == 0x33 || m == 0x3b || m == 0x3f || m == 0xff || m == 0x60f || m == 0x63f;
}

static void h_X3DAudioInitialize(y0_ctx* c) {
    uint32_t mask = (uint32_t)c->rcx;
    float speed;
    memcpy(&speed, &c->xmm[1].f[0], 4);
    x3handle* h = (x3handle*)c->r8;
    if (!h || !mask || !(speed >= 1.175494351e-38f)) { RET(c, 0x88960001u); return; }
    memset(h, 0, 20);
    h->mask = mask;
    h->speed = speed;
    h->speed_eps = nextafterf(speed, 0);
    h->nspk = (uint32_t)__builtin_popcount(mask);
    h->lfe = (mask & 8) ? __builtin_popcount(mask & 7) : -1;
    RET(c, 0);
}

static void x3_matrix(const x3handle* h, uint32_t flags, const x3listener* L, const x3emitter* E, const x3dsp* D, v3 e2l, float dist, float nd) {
    uint32_t sc = D->src_ch, dc = D->dst_ch;
    float* m = D->matrix;
    memset(m, 0, sizeof(float) * sc * dc);
    float att = x3_inverse(E->vol_curve, nd);
    float lfe_att = x3_inverse(E->lfe_curve, nd);
    v3 l2e = v_mul(e2l, -1);
    if (E->cone && E->nch == 1) att *= x3_cone(E->cone, dist, x3_angle(E->front, e2l), E->cone->inner_vol, E->cone->outer_vol);
    if (L->cone) att *= x3_cone(L->cone, dist, x3_angle(L->front, l2e), L->cone->inner_vol, L->cone->outer_vol);
    if (!x3_supported(h->mask)) {
        for (uint32_t s = 0; s < sc; s++) m[s] = att;
        return;
    }
    float az[32];
    int idx[32], n = 0, k = 0;
    int stereo = (h->mask & ~8u) == 3;
    for (uint32_t bit = 1; bit && k < (int)dc; bit <<= 1) {
        if (!(h->mask & bit)) continue;
        if (bit != 8 && !(bit == 4 && (flags & 0x10000))) {
            float a = stereo ? (bit == 1 ? X3_PI * 3 / 2 : X3_PI / 2) : spk_azimuth(bit);
            int at = n;
            while (at > 0 && az[at - 1] > a) { az[at] = az[at - 1]; idx[at] = idx[at - 1]; at--; }
            az[at] = a;
            idx[at] = k;
            n++;
        }
        k++;
    }
    v3 lf = L->front, lt = L->top, lr = v_cross(lt, lf);
    v3 ef = E->front, et = E->top, er = v_cross(et, ef);
    int lfe = h->lfe >= 0 && h->lfe < (int)dc ? h->lfe : -1;
    float all = 0, mainw = 1;
    if (E->inner_radius > 0 && dist < E->inner_radius) {
        float r = dist / E->inner_radius;
        all = r < 0.5f ? 1 - 2 * r : 0;
        mainw = (1 + tanf(r * X3_PI / 4)) / 2;
    }
    for (uint32_t s = 0; s < sc && s < E->nch; s++) {
        float caz = E->nch > 1 && E->azimuths ? E->azimuths[s] : 0;
        if (E->nch > 1 && caz == X3_2PI) { if (lfe >= 0) m[lfe * sc + s] = lfe_att; continue; }
        v3 dir = l2e;
        if (E->nch > 1 && E->ch_radius > 0) dir = v_add(l2e, v_mul(v_add(v_mul(ef, cosf(caz)), v_mul(er, sinf(caz))), E->ch_radius));
        float x = v_dot(dir, lr), z = v_dot(dir, lf);
        float g[32] = { 0 };
        if (x * x + z * z <= 0) for (int i = 0; i < n; i++) g[idx[i]] = 1.0f / (float)n;
        else {
            float a = atan2f(x, z);
            if (all > 0) for (int i = 0; i < n; i++) g[idx[i]] += all / (float)n;
            x3_pan(az, idx, n, a, (1 - all) * mainw, g);
            if (mainw < 1) x3_pan(az, idx, n, a + X3_PI, (1 - all) * (1 - mainw), g);
        }
        for (int i = 0; i < n; i++) m[idx[i] * sc + s] = g[idx[i]] * att;
        if ((flags & 0x20000) && lfe >= 0) m[lfe * sc + s] = lfe_att / (float)sc;
    }
}

static void h_X3DAudioCalculate(y0_ctx* c) {
    const x3handle* h = (const x3handle*)c->rcx;
    const x3listener* L = (const x3listener*)c->rdx;
    const x3emitter* E = (const x3emitter*)c->r8;
    uint32_t flags = (uint32_t)c->r9;
    x3dsp* D = (x3dsp*)ARG(c, 4);
    if (!h || !L || !E || !D) { y0_log("X3DAudioCalculate: NULL argument"); return; }
    v3 e2l = v_sub(L->pos, E->pos);
    float dist = v_len(e2l);
    D->distance = dist;
    float nd = dist / E->curve_scaler;
    if ((flags & 1) && D->matrix) x3_matrix(h, flags, L, E, D, e2l, dist, nd);
    v3 l2e = v_mul(e2l, -1);
    int econe = E->cone && E->nch == 1;
    float ang = econe ? x3_angle(E->front, e2l) : 0;
    float lang = L->cone ? x3_angle(L->front, l2e) : 0;
    for (int which = 0; which < 2; which++) {
        if (!(flags & (which ? 8 : 4))) continue;
        float v = which ? x3_curve(E->lpf_reverb_curve, nd, 0.75f, 0.75f) : x3_curve(E->lpf_direct_curve, nd, 1, 0.75f);
        if (econe) v *= x3_cone(E->cone, dist, ang, E->cone->inner_lpf, E->cone->outer_lpf);
        if (L->cone) v -= x3_cone(L->cone, dist, lang, L->cone->inner_lpf, L->cone->outer_lpf);
        v = v < 0 ? 0 : v;
        if (which) D->lpf_reverb = v; else D->lpf_direct = v;
    }
    if (flags & 0x10) {
        float v = x3_curve(E->reverb_curve, nd, 1, 0);
        if (econe) v *= x3_cone(E->cone, dist, ang, E->cone->inner_rev, E->cone->outer_rev);
        if (L->cone) v *= x3_cone(L->cone, dist, lang, L->cone->inner_rev, L->cone->outer_rev);
        D->reverb = v;
    }
    if (flags & 0x40) D->angle = x3_angle(E->front, e2l);
    if (flags & 0x20) {
        float lv = 0, ev = 0;
        if (dist > 0) { v3 u = v_mul(e2l, 1 / dist); lv = v_dot(u, L->vel); ev = v_dot(u, E->vel); }
        D->listener_vel = lv;
        D->emitter_vel = ev;
        D->doppler = 1;
        if (E->doppler_scaler > 0) {
            float ls = E->doppler_scaler * lv, es = E->doppler_scaler * ev;
            ls = ls > h->speed ? h->speed : ls < -h->speed ? -h->speed : ls;
            es = es > h->speed_eps ? h->speed_eps : es < -h->speed ? -h->speed : es;
            D->doppler = (h->speed - ls) / (h->speed - es);
        }
    }
    if ((flags & 2) && D->delays && h->mask == 3) {
        v3 lr = v_cross(L->top, L->front);
        float x = v_dot(l2e, lr), z = v_dot(l2e, L->front);
        float hd = sqrtf(x * x + z * z);
        float s = hd > 0 ? x / hd : 0;
        D->delays[0] = s > 0 ? s : 0;
        D->delays[1] = s < 0 ? -s : 0;
    }
}

const y0_export y0_xaudio_exports[] = {
    { "x3daudio1_7", "X3DAudioInitialize", h_X3DAudioInitialize }, { "x3daudio1_7", "X3DAudioCalculate", h_X3DAudioCalculate },
    { "x3daudio1_6", "X3DAudioInitialize", h_X3DAudioInitialize }, { "x3daudio1_6", "X3DAudioCalculate", h_X3DAudioCalculate },
    { "x3daudio1_5", "X3DAudioInitialize", h_X3DAudioInitialize }, { "x3daudio1_5", "X3DAudioCalculate", h_X3DAudioCalculate },
    { "xaudio2_8", "X3DAudioInitialize", h_X3DAudioInitialize }, { "xaudio2_8", "X3DAudioCalculate", h_X3DAudioCalculate },
    { "xaudio2_9", "X3DAudioInitialize", h_X3DAudioInitialize }, { "xaudio2_9", "X3DAudioCalculate", h_X3DAudioCalculate },
    { "xaudio2_9redist", "X3DAudioInitialize", h_X3DAudioInitialize }, { "xaudio2_9redist", "X3DAudioCalculate", h_X3DAudioCalculate },
    { "xaudio2_9", "XAudio2Create", h_XAudio2Create }, { "xaudio2_8", "XAudio2Create", h_XAudio2Create },
    { "xaudio2_9redist", "XAudio2Create", h_XAudio2Create }, { "xaudio2_9redist", "#1", h_XAudio2Create }, { "xaudio2_9redist", "#2", h_CreateAudioReverb }, { "xaudio2_9redist", "#3", h_CreateAudioVolumeMeter },
    { "xaudio2_9redist", "#4", h_CreateFX }, { "xaudio2_9redist", "#5", h_X3DAudioCalculate }, { "xaudio2_9redist", "#6", h_X3DAudioInitialize }, { "xaudio2_9", "XAudio2CreateWithVersionInfo", h_XAudio2CreateWithVersionInfo },
    { "xaudio2_9redist", "XAudio2CreateWithVersionInfo", h_XAudio2CreateWithVersionInfo }, { "xaudio2_9", "CreateAudioVolumeMeter", h_CreateAudioVolumeMeter },
    { "xaudio2_9", "CreateAudioReverb", h_CreateAudioReverb }, { "xaudio2_8", "CreateAudioVolumeMeter", h_CreateAudioVolumeMeter },
    { "xaudio2_8", "CreateAudioReverb", h_CreateAudioReverb }, { "xaudio2_9redist", "CreateAudioVolumeMeter", h_CreateAudioVolumeMeter },
    { "xaudio2_9redist", "CreateAudioReverb", h_CreateAudioReverb }, { "xaudio2_8", "CreateFX", h_CreateFX }, { "xaudio2_9", "CreateFX", h_CreateFX },
    { "xaudio2_9redist", "CreateFX", h_CreateFX }, { "xapofx1_5", "CreateFX", h_CreateFX27 }, { "xapofx1_4", "CreateFX", h_CreateFX27 },
    { "xapofx1_3", "CreateFX", h_CreateFX27 },
};
const size_t y0_xaudio_nexports = sizeof y0_xaudio_exports / sizeof y0_xaudio_exports[0];
