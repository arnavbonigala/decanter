#include "host.h"
#include <string.h>
#include <math.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <sys/mman.h>
#include <AudioToolbox/AudioToolbox.h>

#define OUT_RATE 48000
#define CHUNK 480
#define RING (OUT_RATE / 4)
#define MAXV 256
#define MAXQ 64

typedef struct { uint32_t flags, bytes; uint64_t data; uint32_t play_begin, play_len, loop_begin, loop_len, loop_count; uint32_t pad; uint64_t ctx; } xbuf;

typedef struct voice {
    uint64_t vtbl;
    uint32_t cflags, in_ch, in_rate;
    float chvol[8];
    int nsends;
    struct voice* sends[8];
    int mat_set[8], mat_src[8], mat_dst[8];
    float mat[8][64];
    float* sbuf;
    int kind;
    int alive;
    uint16_t fmt_tag, channels, bits, block;
    uint32_t rate;
    float ratio, volume;
    uint64_t callback;
    int running;
    xbuf q[MAXQ];
    int qh, qt;
    double pos;
    uint64_t played;
    int started_cur;
    int loops_done;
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

typedef struct { voice* dest; int dch; float m[64]; } route;

static int prep_routes(voice* v, int sch, route* rt) {
    int n = 0;
    for (int k = 0; k < v->nsends; k++) {
        voice* d = v->sends[k] ? v->sends[k] : master_voice;
        if (!d || !d->alive || !d->sbuf) continue;
        route* r = &rt[n++];
        r->dest = d;
        r->dch = (int)d->in_ch;
        if (v->mat_set[k] && v->mat_src[k] == sch && v->mat_dst[k] == r->dch) memcpy(r->m, v->mat[k], sizeof r->m);
        else def_matrix(sch, r->dch, r->m);
    }
    return n;
}

static void emit(const route* rt, int n, const float* in, int sch, int i) {
    for (int k = 0; k < n; k++) {
        float* o = rt[k].dest->sbuf + i * rt[k].dch;
        for (int d = 0; d < rt[k].dch; d++) {
            float a = 0;
            for (int c = 0; c < sch; c++) a += rt[k].m[d * sch + c] * in[c];
            o[d] += a;
        }
    }
}

static void mix_voice(voice* v, int frames) {
    if (!v->running) return;
    int sch = v->channels < 8 ? v->channels : 8;
    if (sch < 1) return;
    route rt[8];
    int nrt = prep_routes(v, sch, rt);
    double step = (double)v->rate * v->ratio / OUT_RATE;
    for (int i = 0; i < frames; i++) {
        if (v->qh == v->qt) return;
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
            v->qh = (v->qh + 1) % MAXQ;
            v->pos = 0;
            v->started_cur = 0;
            v->loops_done = 0;
            i--;
            continue;
        }
        float in[8];
        for (int c = 0; c < sch; c++) in[c] = sample_at(v, b, f, c) * v->volume * v->chvol[c];
        emit(rt, nrt, in, sch, i);
        uint64_t before = (uint64_t)v->pos;
        v->pos += step;
        v->played += (uint64_t)v->pos - before;
    }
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
    route rt[8];
    pthread_mutex_lock(&v->lk);
    int nrt = prep_routes(v, ch, rt);
    for (int i = 0; i < frames; i++) {
        float in[8];
        for (int c = 0; c < ch; c++) in[c] = v->sbuf[i * ch + c] * v->volume * v->chvol[c];
        emit(rt, nrt, in, ch, i);
    }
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
    int ch = (int)m->in_ch;
    float mm[64];
    def_matrix(ch, 2, mm);
    for (int i = 0; i < frames; i++)
        for (int d = 0; d < 2; d++) {
            float a = 0;
            for (int c = 0; c < ch; c++) a += mm[d * ch + c] * m->sbuf[i * ch + c] * m->chvol[c];
            buf[2 * i + d] = a;
        }
}

static void* engine_thread(void* arg) {
    audiolog = getenv("Y0_AUDIOLOG") != NULL;
    (void)arg;
    size_t ssz = 1 << 20;
    uint8_t* stack = mmap(NULL, ssz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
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

static voice* new_voice(int kind, uint64_t* vt) {
    voice* v = calloc(1, sizeof *v);
    v->vtbl = (uint64_t)vt;
    v->kind = kind;
    v->alive = 1;
    v->ratio = 1;
    v->volume = 1;
    for (int i = 0; i < 8; i++) v->chvol[i] = 1;
    v->nsends = 1;
    pthread_mutex_init(&v->lk, NULL);
    pthread_mutex_lock(&vlk);
    for (int i = 0; i < MAXV; i++) if (!voices[i]) { voices[i] = v; break; }
    pthread_mutex_unlock(&vlk);
    return v;
}

static void apply_sends(voice* v, const uint8_t* list) {
    memset(v->mat_set, 0, sizeof v->mat_set);
    if (!list) { v->nsends = 1; v->sends[0] = NULL; return; }
    uint32_t n = *(const uint32_t*)list;
    const uint8_t* p = (const uint8_t*)*(const uint64_t*)(list + 8);
    if (n > 8) n = 8;
    v->nsends = (int)n;
    for (uint32_t i = 0; i < n; i++) v->sends[i] = (voice*)*(const uint64_t*)(p + 16 * i + 8);
}

static void init_bus(voice* v, uint32_t ch, uint32_t rate, uint32_t flags) {
    v->in_ch = ch ? (ch > 8 ? 8 : ch) : 2;
    v->in_rate = rate ? rate : OUT_RATE;
    v->cflags = flags;
    v->sbuf = calloc((size_t)CHUNK * 8, sizeof(float));
}

static void e_QueryInterface(y0_ctx* c) { *(uint64_t*)c->r8 = c->rcx; RET(c, 0); }
static void e_AddRef(y0_ctx* c) { RET(c, 1); }
static void e_Release(y0_ctx* c) { RET(c, 0); }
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
static void e_CreateSourceVoice(y0_ctx* c) {
    const uint8_t* wf = (const uint8_t*)c->r8;
    voice* v = new_voice(1, vt_source);
    memcpy(&v->fmt_tag, wf, 2);
    memcpy(&v->channels, wf + 2, 2);
    memcpy(&v->rate, wf + 4, 4);
    memcpy(&v->block, wf + 12, 2);
    memcpy(&v->bits, wf + 14, 2);
    if (v->fmt_tag == 0xfffe) {
        uint16_t sub;
        memcpy(&sub, wf + 24, 2);
        v->fmt_tag = sub;
    }
    v->callback = ARG(c, 5);
    v->cflags = (uint32_t)c->r9;
    apply_sends(v, (const uint8_t*)ARG(c, 6));
    *(uint64_t*)c->rdx = (uint64_t)v;
    y0_log("XAudio2 source voice tag %u ch %u rate %u bits %u", v->fmt_tag, v->channels, v->rate, v->bits);
    RET(c, 0);
}
static void e_CreateSubmixVoice(y0_ctx* c) {
    voice* v = new_voice(2, vt_master);
    init_bus(v, (uint32_t)c->r8, (uint32_t)c->r9, (uint32_t)ARG(c, 4));
    apply_sends(v, (const uint8_t*)ARG(c, 6));
    *(uint64_t*)c->rdx = (uint64_t)v;
    RET(c, 0);
}
static void e_CreateMasteringVoice(y0_ctx* c) {
    start_output();
    voice* v = new_voice(0, vt_master);
    init_bus(v, (uint32_t)c->r8, (uint32_t)c->r9, (uint32_t)ARG(c, 4));
    master_voice = v;
    *(uint64_t*)c->rdx = (uint64_t)v;
    RET(c, 0);
}
static void e_StartEngine(y0_ctx* c) { start_output(); engine_running = 1; RET(c, 0); }
static void e_StopEngine(y0_ctx* c) { engine_running = 0; }
static void e_CommitChanges(y0_ctx* c) { RET(c, 0); }
static void e_GetPerformanceData(y0_ctx* c) { memset((void*)c->rdx, 0, 64); }
static void e_SetDebugConfiguration(y0_ctx* c) { }

static void v_GetVoiceDetails(y0_ctx* c) {
    voice* v = V(c);
    uint32_t d[3] = { v->cflags, v->kind == 1 ? v->channels : v->in_ch, v->kind == 1 ? v->rate : v->in_rate };
    memcpy((void*)c->rdx, d, 12);
}
static void v_ok(y0_ctx* c) { RET(c, 0); }
static void v_void(y0_ctx* c) { }
static void v_SetVolume(y0_ctx* c) {
    voice* v = V(c);
    float vol;
    memcpy(&vol, &c->xmm[1].f[0], 4);
    if (v->kind == 0) master_volume = vol; else v->volume = vol;
    RET(c, 0);
}
static void v_GetVolume(y0_ctx* c) { voice* v = V(c); *(float*)c->rdx = v->kind == 0 ? master_volume : v->volume; }
static void v_SetOutputVoices(y0_ctx* c) {
    voice* v = V(c);
    pthread_mutex_lock(&v->lk);
    apply_sends(v, (const uint8_t*)c->rdx);
    pthread_mutex_unlock(&v->lk);
    RET(c, 0);
}
static void v_SetChannelVolumes(y0_ctx* c) {
    voice* v = V(c);
    uint32_t n = (uint32_t)c->rdx;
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
    uint32_t have = v->kind == 1 ? v->channels : v->in_ch;
    voice* d = k < 0 ? NULL : (v->sends[k] ? v->sends[k] : master_voice);
    if (k < 0 || !d || !m || sc != have || (d->kind != 1 && dc != d->in_ch) || sc > 8 || dc > 8) { pthread_mutex_unlock(&v->lk); RET(c, 0x88960001u); return; }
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
static void v_GetEffectState(y0_ctx* c) { *(uint32_t*)c->r8 = 0; }
static void v_DestroyVoice(y0_ctx* c) {
    voice* v = V(c);
    pthread_mutex_lock(&vlk);
    for (int i = 0; i < MAXV; i++) if (voices[i] == v) voices[i] = NULL;
    pthread_mutex_unlock(&vlk);
    v->alive = 0;
}
static void s_Start(y0_ctx* c) { V(c)->running = 1; RET(c, 0); }
static void s_Stop(y0_ctx* c) { V(c)->running = 0; RET(c, 0); }
static void s_SubmitSourceBuffer(y0_ctx* c) {
    voice* v = V(c);
    pthread_mutex_lock(&v->lk);
    int next = (v->qt + 1) % MAXQ;
    if (next == v->qh) { pthread_mutex_unlock(&v->lk); RET(c, 0x88960001u); return; }
    memcpy(&v->q[v->qt], (void*)c->rdx, sizeof(xbuf));
    v->qt = next;
    pthread_mutex_unlock(&v->lk);
    RET(c, 0);
}
static void s_FlushSourceBuffers(y0_ctx* c) {
    voice* v = V(c);
    pthread_mutex_lock(&v->lk);
    int keep = v->running && v->qh != v->qt && (v->started_cur || v->pos > 0);
    int k = keep ? (v->qh + 1) % MAXQ : v->qh;
    for (int j = k; j != v->qt; j = (j + 1) % MAXQ) queue_cb(v, 4, v->q[j].ctx);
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
    memcpy(s + 16, &v->played, 8);
    pthread_mutex_unlock(&v->lk);
}
static void s_SetFrequencyRatio(y0_ctx* c) { float r; memcpy(&r, &c->xmm[1].f[0], 4); V(c)->ratio = r; RET(c, 0); }
static void s_GetFrequencyRatio(y0_ctx* c) { *(float*)c->rdx = V(c)->ratio; }
static void s_SetSourceSampleRate(y0_ctx* c) { V(c)->rate = (uint32_t)c->rdx; RET(c, 0); }

static void fill_voice_vt(uint64_t* vt) {
    y0_hostfn f[19] = { v_GetVoiceDetails, v_SetOutputVoices, v_ok, v_ok, v_ok, v_GetEffectState, v_ok, v_ok, v_ok, v_void, v_ok, v_void,
                        v_SetVolume, v_GetVolume, v_SetChannelVolumes, v_GetChannelVolumes, v_SetOutputMatrix, v_GetOutputMatrix, v_DestroyVoice };
    for (int i = 0; i < 19; i++) vt[i] = y0_thunk_new("xaudio2", "IXAudio2Voice", f[i]);
}

uint64_t y0_xaudio2_create(void) {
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
static void v_GetVoiceDetails28(y0_ctx* c) {
    voice* v = V(c);
    uint32_t d[4] = { v->cflags, 0, v->kind == 1 ? v->channels : v->in_ch, v->kind == 1 ? v->rate : v->in_rate };
    memcpy((void*)c->rdx, d, 16);
}
static void m_GetChannelMask(y0_ctx* c) { if (c->rdx) *(uint32_t*)c->rdx = V(c)->in_ch == 1 ? 4 : V(c)->in_ch >= 6 ? 0x3f : 3; RET(c, 0); }
static void e28_CreateSourceVoice(y0_ctx* c) { uint64_t* out = (uint64_t*)c->rdx; e_CreateSourceVoice(c); if (out && *out) ((voice*)*out)->vtbl = (uint64_t)vt_source28; }
static void e28_CreateSubmixVoice(y0_ctx* c) { uint64_t* out = (uint64_t*)c->rdx; e_CreateSubmixVoice(c); if (out && *out) ((voice*)*out)->vtbl = (uint64_t)vt_master28; }
static void e28_CreateMasteringVoice(y0_ctx* c) { uint64_t* out = (uint64_t*)c->rdx; e_CreateMasteringVoice(c); if (out && *out) ((voice*)*out)->vtbl = (uint64_t)vt_master28; }

uint64_t y0_xaudio28_create(void) {
    if (engine_obj28[0]) return (uint64_t)engine_obj28;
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
static void h_CreateAudioVolumeMeter(y0_ctx* c) { RET(c, 0x80004001u); }
static void h_CreateAudioReverb(y0_ctx* c) { RET(c, 0x80004001u); }
const y0_export y0_xaudio_exports[] = {
    { "xaudio2_9", "XAudio2Create", h_XAudio2Create }, { "xaudio2_8", "XAudio2Create", h_XAudio2Create },
    { "xaudio2_9redist", "XAudio2Create", h_XAudio2Create }, { "xaudio2_9", "XAudio2CreateWithVersionInfo", h_XAudio2CreateWithVersionInfo },
    { "xaudio2_9redist", "XAudio2CreateWithVersionInfo", h_XAudio2CreateWithVersionInfo }, { "xaudio2_9", "CreateAudioVolumeMeter", h_CreateAudioVolumeMeter },
    { "xaudio2_9", "CreateAudioReverb", h_CreateAudioReverb }, { "xaudio2_8", "CreateAudioVolumeMeter", h_CreateAudioVolumeMeter },
    { "xaudio2_8", "CreateAudioReverb", h_CreateAudioReverb },
};
const size_t y0_xaudio_nexports = sizeof y0_xaudio_exports / sizeof y0_xaudio_exports[0];
