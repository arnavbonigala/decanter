#include "k32.h"
#include <AudioToolbox/AudioToolbox.h>
#include <CoreAudio/CoreAudio.h>
#include <stdatomic.h>
#include <string.h>
#include <mach/mach_time.h>
#include <unistd.h>

y0_hostfn y0_host_impl(const char* dll, const char* name);

#define S_FALSE 1u
#define E_NOINTERFACE 0x80004002u
#define E_POINTER 0x80004003u
#define E_INVALIDARG 0x80070057u
#define E_NOTFOUND 0x80070490u
#define NOT_INITIALIZED 0x88890001u
#define ALREADY_INITIALIZED 0x88890002u
#define DEVICE_INVALIDATED 0x88890004u
#define NOT_STOPPED 0x88890005u
#define BUFFER_TOO_LARGE 0x88890006u
#define OUT_OF_ORDER 0x88890007u
#define UNSUPPORTED_FORMAT 0x88890008u
#define INVALID_SIZE 0x88890009u
#define EXCLUSIVE_NOT_ALLOWED 0x8889000eu
#define EVENTHANDLE_NOT_EXPECTED 0x88890011u
#define EVENTHANDLE_NOT_SET 0x88890014u
#define FLAG_EVENT 0x40000u
#define FLAG_AUTOCONVERT 0x80000000u
#define MIX_RATE 48000
#define MIX_CH 2
#define PERIOD 100000

typedef struct { uint32_t d1; uint16_t d2, d3; uint8_t d4[8]; } guid;
static const guid IID_IUnknown_ = { 0x00000000, 0x0000, 0x0000, { 0xc0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const guid IID_Enumerator = { 0xa95664d2, 0x9614, 0x4f35, { 0xa7, 0x46, 0xde, 0x8d, 0xb6, 0x36, 0x17, 0xe6 } };
static const guid IID_Device = { 0xd666063f, 0x1587, 0x4e43, { 0x81, 0xf1, 0xb9, 0x48, 0xe8, 0x07, 0x36, 0x3f } };
static const guid IID_Endpoint = { 0x1be09788, 0x6894, 0x4089, { 0x85, 0x86, 0x9a, 0x2a, 0x6c, 0x26, 0x5a, 0xc5 } };
static const guid IID_Collection = { 0x0bd7a1be, 0x7a1a, 0x44db, { 0x83, 0x97, 0xcc, 0x53, 0x92, 0x38, 0x7b, 0x5e } };
static const guid IID_PropStore = { 0x886d8eeb, 0x8cf2, 0x4446, { 0x8d, 0x02, 0xcd, 0xba, 0x1d, 0xbd, 0xcf, 0x99 } };
static const guid IID_Client = { 0x1cb9ad4c, 0xdbfa, 0x4c32, { 0xb1, 0x78, 0xc2, 0xf5, 0x68, 0xa7, 0x03, 0xb2 } };
static const guid IID_Client2 = { 0x726778cd, 0xf60a, 0x4eda, { 0x82, 0xde, 0xe4, 0x76, 0x10, 0xcd, 0x78, 0xaa } };
static const guid IID_Client3 = { 0x7ed4ee07, 0x8e67, 0x4cd4, { 0x8c, 0x1a, 0x2b, 0x7a, 0x59, 0x87, 0xad, 0x42 } };
static const guid IID_Render = { 0xf294acfc, 0x3146, 0x4483, { 0xa7, 0xbf, 0xad, 0xdc, 0xa7, 0xc2, 0x60, 0xe2 } };
static const guid IID_Clock = { 0xcd63314f, 0x3fba, 0x4a1b, { 0x81, 0x2c, 0xef, 0x96, 0x35, 0x87, 0x28, 0xe7 } };
static const guid IID_SimpleVol = { 0x87ce5498, 0x68d6, 0x44e5, { 0x92, 0x15, 0x6d, 0xa4, 0x7e, 0xf8, 0x83, 0xd8 } };
static const guid IID_StreamVol = { 0x93014887, 0x242d, 0x4068, { 0x8a, 0x15, 0xcf, 0x5e, 0x93, 0xb9, 0x0f, 0xe3 } };
static const guid IID_Session = { 0xf4b1a599, 0x7266, 0x4319, { 0xa8, 0xca, 0xe7, 0x0a, 0xcb, 0x11, 0xe8, 0xcd } };
static const guid IID_Session2 = { 0xbfb7ff88, 0x7239, 0x4fc9, { 0x8f, 0xa2, 0x07, 0xc9, 0x50, 0xbe, 0x9c, 0x6d } };
static const guid KEY_DevFriendly = { 0xa45c254e, 0xdf1c, 0x4efd, { 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0 } };
static const guid KEY_IfFriendly = { 0x026e516e, 0xb814, 0x414b, { 0x83, 0xcd, 0x85, 0x6d, 0x6f, 0xef, 0x48, 0x22 } };
static const guid KEY_EngineFormat = { 0xf19f064d, 0x082c, 0x4e27, { 0xbc, 0x73, 0x68, 0x82, 0xa1, 0xbb, 0x8e, 0x4c } };
static const guid SUB_PCM = { 0x00000001, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };
static const guid SUB_FLOAT = { 0x00000003, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };

static int is(const void* a, const guid* b) { return a && !memcmp(a, b, 16); }

#pragma pack(push, 1)
typedef struct {
    uint16_t tag, ch;
    uint32_t rate, avg;
    uint16_t align, bits, cb;
    uint16_t valid;
    uint32_t mask;
    guid sub;
} wfx;
#pragma pack(pop)

static void mix_format(wfx* f) {
    memset(f, 0, sizeof *f);
    f->tag = 0xfffe;
    f->ch = MIX_CH;
    f->rate = MIX_RATE;
    f->align = MIX_CH * 4;
    f->avg = MIX_RATE * MIX_CH * 4;
    f->bits = 32;
    f->cb = 22;
    f->valid = 32;
    f->mask = 3;
    f->sub = SUB_FLOAT;
}
static void* dup_mix(void) {
    wfx* f = malloc(sizeof *f);
    mix_format(f);
    return f;
}

enum { K_FLOAT, K_S16, K_S24, K_S32, K_U8 };
static int fmt_kind(const wfx* f) {
    int ext = f->tag == 0xfffe && f->cb >= 22;
    int flt = f->tag == 3 || (ext && is(&f->sub, &SUB_FLOAT));
    int pcm = f->tag == 1 || (ext && is(&f->sub, &SUB_PCM));
    if (!f->ch || f->ch > 8 || f->rate < 8000 || f->rate > 384000 || f->align != f->ch * (f->bits / 8)) return -1;
    if (flt && f->bits == 32) return K_FLOAT;
    if (pcm && f->bits == 16) return K_S16;
    if (pcm && f->bits == 24) return K_S24;
    if (pcm && f->bits == 32) return K_S32;
    if (pcm && f->bits == 8) return K_U8;
    return -1;
}
static int engine_rate(const wfx* f) { return fmt_kind(f) >= 0 && f->rate == MIX_RATE && f->ch == MIX_CH; }

static uint64_t vt_enum[8], vt_coll[5], vt_dev[7], vt_endp[4], vt_props[8];
static uint64_t vt_client[21], vt_render[5], vt_clock[6], vt_svol[7], vt_stvol[8], vt_sess[17];

typedef struct { uint64_t vtbl; } dev_obj;
static dev_obj the_dev = { (uint64_t)vt_dev }, the_endp = { (uint64_t)vt_endp }, the_enum = { (uint64_t)vt_enum };
typedef struct { uint64_t vtbl; int count; atomic_int refs; } coll_obj;

static const uint16_t dev_id[] = u"{0.0.0.00000000}.{9f3a6c1e-0b5d-4e2a-8c47-7d1e5b2a9f60}";
static uint16_t* wdup(const uint16_t* s) {
    size_t n = 0;
    while (s[n]) n++;
    uint16_t* d = malloc((n + 1) * 2);
    memcpy(d, s, (n + 1) * 2);
    return d;
}
static uint16_t* device_name(void) {
    AudioObjectID dev = 0;
    UInt32 sz = sizeof dev;
    AudioObjectPropertyAddress a = { kAudioHardwarePropertyDefaultOutputDevice, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
    CFStringRef name = NULL;
    if (!AudioObjectGetPropertyData(kAudioObjectSystemObject, &a, 0, NULL, &sz, &dev) && dev) {
        a.mSelector = kAudioObjectPropertyName;
        sz = sizeof name;
        if (AudioObjectGetPropertyData(dev, &a, 0, NULL, &sz, &name)) name = NULL;
    }
    if (!name) return wdup(u"Speakers");
    CFIndex n = CFStringGetLength(name);
    if (n > 200) n = 200;
    uint16_t* w = malloc((size_t)(n + 1) * 2);
    CFStringGetCharacters(name, CFRangeMake(0, n), w);
    w[n] = 0;
    CFRelease(name);
    return w;
}

static void unk_AddRef(y0_ctx* c) { RET(c, 2); }
static void unk_Release(y0_ctx* c) { RET(c, 1); }
static int qi_out(y0_ctx* c, uint64_t obj) { if (!c->r8) { RET(c, E_POINTER); return 1; } *(uint64_t*)c->r8 = obj; RET(c, obj ? 0 : E_NOINTERFACE); return 1; }

static void en_QueryInterface(y0_ctx* c) { qi_out(c, is((void*)c->rdx, &IID_IUnknown_) || is((void*)c->rdx, &IID_Enumerator) ? c->rcx : 0); }
static void en_EnumAudioEndpoints(y0_ctx* c) {
    uint32_t flow = (uint32_t)c->rdx, mask = (uint32_t)c->r8;
    uint64_t* out = (uint64_t*)c->r9;
    if (!out) { RET(c, E_POINTER); return; }
    if (flow > 2 || !mask || mask > 15) { *out = 0; RET(c, E_INVALIDARG); return; }
    coll_obj* o = calloc(1, sizeof *o);
    o->vtbl = (uint64_t)vt_coll;
    o->count = flow != 1 && (mask & 1);
    o->refs = 1;
    *out = (uint64_t)o;
    RET(c, 0);
}
static void en_GetDefaultAudioEndpoint(y0_ctx* c) {
    uint32_t flow = (uint32_t)c->rdx, role = (uint32_t)c->r8;
    uint64_t* out = (uint64_t*)c->r9;
    if (!out) { RET(c, E_POINTER); return; }
    *out = 0;
    if (flow > 1 || role > 2) { RET(c, E_INVALIDARG); return; }
    if (flow == 1) { RET(c, E_NOTFOUND); return; }
    *out = (uint64_t)&the_dev;
    RET(c, 0);
}
static void en_GetDevice(y0_ctx* c) {
    const uint16_t* id = (const uint16_t*)c->rdx;
    uint64_t* out = (uint64_t*)c->r8;
    if (!out || !id) { RET(c, E_POINTER); return; }
    size_t i = 0;
    while (id[i] && id[i] == dev_id[i]) i++;
    int ok = id[i] == dev_id[i];
    *out = ok ? (uint64_t)&the_dev : 0;
    RET(c, ok ? 0 : E_NOTFOUND);
}
static void en_Notify(y0_ctx* c) { RET(c, c->rdx ? 0 : E_POINTER); }

static void co_QueryInterface(y0_ctx* c) { qi_out(c, is((void*)c->rdx, &IID_IUnknown_) || is((void*)c->rdx, &IID_Collection) ? c->rcx : 0); }
static void co_AddRef(y0_ctx* c) { RET(c, (uint32_t)++((coll_obj*)c->rcx)->refs); }
static void co_Release(y0_ctx* c) {
    coll_obj* o = (coll_obj*)c->rcx;
    int r = --o->refs;
    if (!r) free(o);
    RET(c, (uint32_t)r);
}
static void co_GetCount(y0_ctx* c) { if (!c->rdx) { RET(c, E_POINTER); return; } *(uint32_t*)c->rdx = (uint32_t)((coll_obj*)c->rcx)->count; RET(c, 0); }
static void co_Item(y0_ctx* c) {
    uint64_t* out = (uint64_t*)c->r8;
    if (!out) { RET(c, E_POINTER); return; }
    if ((uint32_t)c->rdx >= (uint32_t)((coll_obj*)c->rcx)->count) { *out = 0; RET(c, E_INVALIDARG); return; }
    *out = (uint64_t)&the_dev;
    RET(c, 0);
}

static uint64_t client_new(void);
static void dv_QueryInterface(y0_ctx* c) {
    const void* g = (void*)c->rdx;
    qi_out(c, is(g, &IID_IUnknown_) || is(g, &IID_Device) ? c->rcx : is(g, &IID_Endpoint) ? (uint64_t)&the_endp : 0);
}
static void dv_Activate(y0_ctx* c) {
    const void* g = (void*)c->rdx;
    uint64_t* out = (uint64_t*)ARG(c, 4);
    if (!out) { RET(c, E_POINTER); return; }
    *out = 0;
    if (is(g, &IID_Client) || is(g, &IID_Client2) || is(g, &IID_Client3)) { *out = client_new(); RET(c, 0); return; }
    RET(c, E_NOINTERFACE);
}
static void dv_OpenPropertyStore(y0_ctx* c) {
    uint64_t* out = (uint64_t*)c->r8;
    if (!out) { RET(c, E_POINTER); return; }
    static dev_obj props = { (uint64_t)vt_props };
    *out = (uint64_t)&props;
    RET(c, 0);
}
static void dv_GetId(y0_ctx* c) { if (!c->rdx) { RET(c, E_POINTER); return; } *(uint64_t*)c->rdx = (uint64_t)wdup(dev_id); RET(c, 0); }
static void dv_GetState(y0_ctx* c) { if (!c->rdx) { RET(c, E_POINTER); return; } *(uint32_t*)c->rdx = 1; RET(c, 0); }
static void ep_QueryInterface(y0_ctx* c) { qi_out(c, is((void*)c->rdx, &IID_IUnknown_) || is((void*)c->rdx, &IID_Endpoint) ? c->rcx : 0); }
static void ep_GetDataFlow(y0_ctx* c) { if (!c->rdx) { RET(c, E_POINTER); return; } *(uint32_t*)c->rdx = 0; RET(c, 0); }

static void ps_QueryInterface(y0_ctx* c) { qi_out(c, is((void*)c->rdx, &IID_IUnknown_) || is((void*)c->rdx, &IID_PropStore) ? c->rcx : 0); }
static void ps_GetCount(y0_ctx* c) { if (!c->rdx) { RET(c, E_POINTER); return; } *(uint32_t*)c->rdx = 3; RET(c, 0); }
static void ps_GetAt(y0_ctx* c) {
    uint8_t* k = (uint8_t*)c->r8;
    if (!k) { RET(c, E_POINTER); return; }
    uint32_t i = (uint32_t)c->rdx;
    if (i >= 3) { RET(c, E_INVALIDARG); return; }
    const guid* g = i == 0 ? &KEY_DevFriendly : i == 1 ? &KEY_IfFriendly : &KEY_EngineFormat;
    uint32_t pid = i == 0 ? 14 : i == 1 ? 2 : 0;
    memcpy(k, g, 16);
    memcpy(k + 16, &pid, 4);
    RET(c, 0);
}
static void ps_GetValue(y0_ctx* c) {
    const uint8_t* k = (const uint8_t*)c->rdx;
    uint8_t* v = (uint8_t*)c->r8;
    if (!k || !v) { RET(c, E_POINTER); return; }
    memset(v, 0, 24);
    uint32_t pid = *(const uint32_t*)(k + 16);
    if ((is(k, &KEY_DevFriendly) && (pid == 14 || pid == 2)) || (is(k, &KEY_IfFriendly) && pid == 2)) {
        *(uint16_t*)v = 31;
        *(uint64_t*)(v + 8) = (uint64_t)device_name();
    } else if (is(k, &KEY_EngineFormat) && pid == 0) {
        *(uint16_t*)v = 65;
        *(uint32_t*)(v + 8) = sizeof(wfx);
        *(uint64_t*)(v + 16) = (uint64_t)dup_mix();
    }
    RET(c, 0);
}
static void ps_SetValue(y0_ctx* c) { RET(c, 0x80030005u); }

typedef struct client client;
typedef struct { uint64_t vtbl; client* owner; } sub_obj;
struct client {
    uint64_t vtbl;
    sub_obj render, clock, svol, stvol, sess;
    atomic_int refs;
    pthread_mutex_t lk;
    int inited, broken, running, kind;
    uint32_t flags;
    wfx f;
    uint32_t bpf, frames;
    uint8_t* ring;
    uint8_t* stage;
    uint32_t rd, wr, pending;
    atomic_uint pad;
    _Atomic uint64_t played;
    uint64_t event;
    AudioUnit unit;
    float master, chvol[8];
    int mute;
};
#define CL(c) ((client*)(c)->rcx)
#define SUB(c) (((sub_obj*)(c)->rcx)->owner)

static void signal_event(uint64_t h) {
    y0_ctx t = { 0 };
    t.rcx = h;
    y0_host_impl("kernel32", "SetEvent")(&t);
}

static void scale(client* k, uint8_t* p, uint32_t n) {
    float g = k->mute ? 0.0f : k->master;
    int ch = k->f.ch;
    int unity = g == 1.0f;
    for (int i = 0; i < ch && i < 8; i++) unity &= k->chvol[i] == 1.0f;
    if (unity) return;
    for (uint32_t i = 0; i < n * ch; i++) {
        float v = g * (i % ch < 8 ? k->chvol[i % ch] : 1.0f);
        switch (k->kind) {
        case K_FLOAT: ((float*)p)[i] *= v; break;
        case K_S16: ((int16_t*)p)[i] = (int16_t)(((int16_t*)p)[i] * v); break;
        case K_S32: ((int32_t*)p)[i] = (int32_t)(((int32_t*)p)[i] * (double)v); break;
        case K_U8: p[i] = (uint8_t)((p[i] - 128) * v + 128); break;
        default: if (!v) memset(p + i * 3, 0, 3); break;
        }
    }
}

static OSStatus pull(void* ref, AudioUnitRenderActionFlags* fl, const AudioTimeStamp* ts, UInt32 bus, UInt32 n, AudioBufferList* io) {
    client* k = ref;
    uint8_t* out = io->mBuffers[0].mData;
    uint32_t avail = atomic_load(&k->pad), take = n < avail ? n : avail;
    uint32_t first = take < k->frames - k->rd ? take : k->frames - k->rd;
    memcpy(out, k->ring + (size_t)k->rd * k->bpf, (size_t)first * k->bpf);
    memcpy(out + (size_t)first * k->bpf, k->ring, (size_t)(take - first) * k->bpf);
    scale(k, out, take);
    uint8_t z = k->kind == K_U8 ? 128 : 0;
    memset(out + (size_t)take * k->bpf, z, (size_t)(n - take) * k->bpf);
    k->rd = (k->rd + take) % k->frames;
    atomic_fetch_sub(&k->pad, take);
    atomic_fetch_add(&k->played, take);
    static int mute = -1;
    if (mute < 0) mute = getenv("Y0_MUTE") != NULL;
    if (mute) memset(out, z, (size_t)n * k->bpf);
    if (k->event) signal_event(k->event);
    return 0;
}

static int open_unit(client* k) {
    AudioComponentDescription d = { kAudioUnitType_Output, kAudioUnitSubType_DefaultOutput, kAudioUnitManufacturer_Apple, 0, 0 };
    AudioComponent comp = AudioComponentFindNext(NULL, &d);
    if (!comp || AudioComponentInstanceNew(comp, &k->unit)) { k->unit = NULL; return 0; }
    AudioStreamBasicDescription s = { 0 };
    s.mSampleRate = k->f.rate;
    s.mFormatID = kAudioFormatLinearPCM;
    s.mFormatFlags = k->kind == K_FLOAT ? kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked
                     : k->kind == K_U8   ? kAudioFormatFlagIsPacked
                                         : kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked;
    s.mChannelsPerFrame = k->f.ch;
    s.mBitsPerChannel = k->f.bits;
    s.mBytesPerFrame = s.mBytesPerPacket = k->bpf;
    s.mFramesPerPacket = 1;
    AudioUnitSetProperty(k->unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &s, sizeof s);
    AURenderCallbackStruct cb = { pull, k };
    AudioUnitSetProperty(k->unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb, sizeof cb);
    return !AudioUnitInitialize(k->unit);
}

static uint64_t client_new(void) {
    client* k = calloc(1, sizeof *k);
    k->vtbl = (uint64_t)vt_client;
    k->render = (sub_obj){ (uint64_t)vt_render, k };
    k->clock = (sub_obj){ (uint64_t)vt_clock, k };
    k->svol = (sub_obj){ (uint64_t)vt_svol, k };
    k->stvol = (sub_obj){ (uint64_t)vt_stvol, k };
    k->sess = (sub_obj){ (uint64_t)vt_sess, k };
    k->refs = 1;
    k->master = 1.0f;
    for (int i = 0; i < 8; i++) k->chvol[i] = 1.0f;
    pthread_mutex_init(&k->lk, NULL);
    return (uint64_t)k;
}
static uint32_t client_addref(client* k) { return (uint32_t)++k->refs; }
static uint32_t client_release(client* k) {
    int r = --k->refs;
    if (r) return (uint32_t)r;
    if (k->unit) { AudioOutputUnitStop(k->unit); AudioUnitUninitialize(k->unit); AudioComponentInstanceDispose(k->unit); }
    free(k->ring);
    free(k->stage);
    pthread_mutex_destroy(&k->lk);
    free(k);
    return 0;
}

#define CHECK(k) do { if ((k)->broken) { RET(c, DEVICE_INVALIDATED); return; } if (!(k)->inited) { RET(c, NOT_INITIALIZED); return; } } while (0)

static void ac_QueryInterface(y0_ctx* c) {
    const void* g = (void*)c->rdx;
    int ok = is(g, &IID_IUnknown_) || is(g, &IID_Client) || is(g, &IID_Client2) || is(g, &IID_Client3);
    if (ok) client_addref(CL(c));
    qi_out(c, ok ? c->rcx : 0);
}
static void ac_AddRef(y0_ctx* c) { RET(c, client_addref(CL(c))); }
static void ac_Release(y0_ctx* c) { RET(c, client_release(CL(c))); }
static void init_stream(y0_ctx* c, client* k, uint32_t mode, uint32_t flags, int64_t dur, const wfx* f) {
    if (k->broken) { RET(c, DEVICE_INVALIDATED); return; }
    if (k->inited) { k->broken = 1; RET(c, ALREADY_INITIALIZED); return; }
    if (!f) { RET(c, E_POINTER); return; }
    if (mode == 1) { RET(c, EXCLUSIVE_NOT_ALLOWED); return; }
    if (mode != 0) { RET(c, E_INVALIDARG); return; }
    int kind = fmt_kind(f);
    if (kind < 0 || (!engine_rate(f) && !(flags & FLAG_AUTOCONVERT))) { RET(c, UNSUPPORTED_FORMAT); return; }
    memset(&k->f, 0, sizeof k->f);
    memcpy(&k->f, f, f->tag == 0xfffe ? sizeof k->f : 18);
    k->kind = kind;
    k->flags = flags;
    k->bpf = f->align;
    int64_t want = (int64_t)f->rate * (dur > 0 ? dur : 0) / 10000000;
    int64_t floor_frames = (int64_t)f->rate * 220000 / 10000000;
    k->frames = (uint32_t)(want > floor_frames ? want : floor_frames);
    k->ring = calloc(k->frames, k->bpf);
    k->stage = calloc(k->frames, k->bpf);
    if (!open_unit(k)) { RET(c, DEVICE_INVALIDATED); return; }
    k->inited = 1;
    RET(c, 0);
}
static void ac_Initialize(y0_ctx* c) {
    client* k = CL(c);
    pthread_mutex_lock(&k->lk);
    init_stream(c, k, (uint32_t)c->rdx, (uint32_t)c->r8, (int64_t)c->r9, (const wfx*)ARG(c, 5));
    pthread_mutex_unlock(&k->lk);
}
static void ac_GetBufferSize(y0_ctx* c) { client* k = CL(c); CHECK(k); if (!c->rdx) { RET(c, E_POINTER); return; } *(uint32_t*)c->rdx = k->frames; RET(c, 0); }
static void ac_GetStreamLatency(y0_ctx* c) { client* k = CL(c); CHECK(k); if (!c->rdx) { RET(c, E_POINTER); return; } *(int64_t*)c->rdx = 0; RET(c, 0); }
static void ac_GetCurrentPadding(y0_ctx* c) { client* k = CL(c); CHECK(k); if (!c->rdx) { RET(c, E_POINTER); return; } *(uint32_t*)c->rdx = atomic_load(&k->pad); RET(c, 0); }
static void ac_IsFormatSupported(y0_ctx* c) {
    uint32_t mode = (uint32_t)c->rdx;
    const wfx* f = (const wfx*)c->r8;
    uint64_t* closest = (uint64_t*)c->r9;
    if (!f) { RET(c, E_POINTER); return; }
    if (closest) *closest = 0;
    if (mode == 1) { RET(c, EXCLUSIVE_NOT_ALLOWED); return; }
    if (mode != 0) { RET(c, E_INVALIDARG); return; }
    if (engine_rate(f)) { RET(c, 0); return; }
    if (fmt_kind(f) < 0 || !closest) { RET(c, UNSUPPORTED_FORMAT); return; }
    *closest = (uint64_t)dup_mix();
    RET(c, S_FALSE);
}
static void ac_GetMixFormat(y0_ctx* c) { if (!c->rdx) { RET(c, E_POINTER); return; } *(uint64_t*)c->rdx = (uint64_t)dup_mix(); RET(c, 0); }
static void ac_GetDevicePeriod(y0_ctx* c) {
    if (!c->rdx && !c->r8) { RET(c, E_POINTER); return; }
    if (c->rdx) *(int64_t*)c->rdx = PERIOD;
    if (c->r8) *(int64_t*)c->r8 = 30000;
    RET(c, 0);
}
static void ac_Start(y0_ctx* c) {
    client* k = CL(c);
    CHECK(k);
    if ((k->flags & FLAG_EVENT) && !k->event) { RET(c, EVENTHANDLE_NOT_SET); return; }
    if (k->running) { RET(c, NOT_STOPPED); return; }
    k->running = 1;
    AudioOutputUnitStart(k->unit);
    RET(c, 0);
}
static void ac_Stop(y0_ctx* c) {
    client* k = CL(c);
    CHECK(k);
    if (!k->running) { RET(c, S_FALSE); return; }
    AudioOutputUnitStop(k->unit);
    k->running = 0;
    RET(c, 0);
}
static void ac_Reset(y0_ctx* c) {
    client* k = CL(c);
    CHECK(k);
    if (k->running) { RET(c, NOT_STOPPED); return; }
    if (k->pending) { RET(c, 0x8889000bu); return; }
    atomic_store(&k->pad, 0);
    atomic_store(&k->played, 0);
    k->rd = k->wr = 0;
    RET(c, 0);
}
static void ac_SetEventHandle(y0_ctx* c) {
    client* k = CL(c);
    CHECK(k);
    if (!(k->flags & FLAG_EVENT)) { RET(c, EVENTHANDLE_NOT_EXPECTED); return; }
    if (!c->rdx || !k32_hget_type(c->rdx, H_EVENT)) { RET(c, E_INVALIDARG); return; }
    k->event = c->rdx;
    RET(c, 0);
}
static void ac_GetService(y0_ctx* c) {
    client* k = CL(c);
    uint64_t* out = (uint64_t*)c->r8;
    if (!out) { RET(c, E_POINTER); return; }
    *out = 0;
    CHECK(k);
    const void* g = (void*)c->rdx;
    sub_obj* s = is(g, &IID_Render) ? &k->render : is(g, &IID_Clock) ? &k->clock : is(g, &IID_SimpleVol) ? &k->svol
               : is(g, &IID_StreamVol) ? &k->stvol : is(g, &IID_Session) || is(g, &IID_Session2) ? &k->sess : NULL;
    if (!s) { RET(c, E_NOINTERFACE); return; }
    client_addref(k);
    *out = (uint64_t)s;
    RET(c, 0);
}
static void ac_IsOffloadCapable(y0_ctx* c) { if (c->r8) *(int32_t*)c->r8 = 0; RET(c, c->r8 ? 0 : E_POINTER); }
static void ac_SetClientProperties(y0_ctx* c) { RET(c, c->rdx ? 0 : E_POINTER); }
static void ac_GetBufferSizeLimits(y0_ctx* c) {
    if (c->r9) *(int64_t*)c->r9 = 30000;
    if (ARG(c, 4)) *(int64_t*)ARG(c, 4) = 20000000;
    RET(c, 0);
}
static void ac_GetSharedModeEnginePeriod(y0_ctx* c) {
    const wfx* f = (const wfx*)c->rdx;
    uint32_t p = f ? f->rate / 100 : MIX_RATE / 100;
    for (int i = 0; i < 4; i++) { uint32_t* o = (uint32_t*)ARG(c, 1 + i); if (o) *o = p; }
    RET(c, 0);
}
static void ac_GetCurrentSharedModeEnginePeriod(y0_ctx* c) {
    if (c->rdx) *(uint64_t*)c->rdx = (uint64_t)dup_mix();
    if (c->r8) *(uint32_t*)c->r8 = MIX_RATE / 100;
    RET(c, 0);
}
static void ac_InitializeSharedAudioStream(y0_ctx* c) {
    client* k = CL(c);
    const wfx* f = (const wfx*)c->r9;
    uint32_t period = (uint32_t)c->r8;
    pthread_mutex_lock(&k->lk);
    init_stream(c, k, 0, (uint32_t)c->rdx, f && f->rate ? (int64_t)period * 10000000 / f->rate : 0, f);
    pthread_mutex_unlock(&k->lk);
}

static void sub_AddRef(y0_ctx* c) { RET(c, client_addref(SUB(c))); }
static void sub_Release(y0_ctx* c) { RET(c, client_release(SUB(c))); }
static void sub_qi(y0_ctx* c, const guid* own) {
    int ok = is((void*)c->rdx, &IID_IUnknown_) || is((void*)c->rdx, own);
    if (ok) client_addref(SUB(c));
    qi_out(c, ok ? c->rcx : 0);
}
static void rc_QueryInterface(y0_ctx* c) { sub_qi(c, &IID_Render); }
static void rc_GetBuffer(y0_ctx* c) {
    client* k = SUB(c);
    uint32_t n = (uint32_t)c->rdx;
    uint64_t* out = (uint64_t*)c->r8;
    if (!out) { RET(c, E_POINTER); return; }
    *out = 0;
    if (k->broken) { RET(c, DEVICE_INVALIDATED); return; }
    if (k->pending) { RET(c, OUT_OF_ORDER); return; }
    if (n > k->frames - atomic_load(&k->pad)) { RET(c, BUFFER_TOO_LARGE); return; }
    k->pending = n ? n : 0;
    *out = n ? (uint64_t)k->stage : 0;
    RET(c, 0);
}
static void rc_ReleaseBuffer(y0_ctx* c) {
    client* k = SUB(c);
    uint32_t n = (uint32_t)c->rdx, flags = (uint32_t)c->r8;
    if (k->broken) { RET(c, DEVICE_INVALIDATED); return; }
    if (!k->pending) { RET(c, n ? OUT_OF_ORDER : 0); return; }
    if (n > k->pending) { RET(c, INVALID_SIZE); return; }
    if (flags & 2) memset(k->stage, k->kind == K_U8 ? 128 : 0, (size_t)n * k->bpf);
    uint32_t first = n < k->frames - k->wr ? n : k->frames - k->wr;
    memcpy(k->ring + (size_t)k->wr * k->bpf, k->stage, (size_t)first * k->bpf);
    memcpy(k->ring, k->stage + (size_t)first * k->bpf, (size_t)(n - first) * k->bpf);
    k->wr = (k->wr + n) % k->frames;
    atomic_fetch_add(&k->pad, n);
    k->pending = 0;
    RET(c, 0);
}

static uint64_t qpc100(void) {
    static mach_timebase_info_data_t tb;
    if (!tb.denom) mach_timebase_info(&tb);
    return mach_absolute_time() * tb.numer / tb.denom / 100;
}
static void ck_QueryInterface(y0_ctx* c) { sub_qi(c, &IID_Clock); }
static void ck_GetFrequency(y0_ctx* c) { if (!c->rdx) { RET(c, E_POINTER); return; } *(uint64_t*)c->rdx = SUB(c)->f.avg; RET(c, 0); }
static void ck_GetPosition(y0_ctx* c) {
    client* k = SUB(c);
    if (!c->rdx) { RET(c, E_POINTER); return; }
    *(uint64_t*)c->rdx = atomic_load(&k->played) * k->bpf;
    if (c->r8) *(uint64_t*)c->r8 = qpc100();
    RET(c, 0);
}
static void ck_GetCharacteristics(y0_ctx* c) { if (c->rdx) *(uint32_t*)c->rdx = 1; RET(c, c->rdx ? 0 : E_POINTER); }

static void sv_QueryInterface(y0_ctx* c) { sub_qi(c, &IID_SimpleVol); }
static void sv_SetMasterVolume(y0_ctx* c) {
    float v;
    memcpy(&v, &c->xmm[1].f[0], 4);
    if (!(v >= 0.0f && v <= 1.0f)) { RET(c, E_INVALIDARG); return; }
    SUB(c)->master = v;
    RET(c, 0);
}
static void sv_GetMasterVolume(y0_ctx* c) { if (!c->rdx) { RET(c, E_POINTER); return; } *(float*)c->rdx = SUB(c)->master; RET(c, 0); }
static void sv_SetMute(y0_ctx* c) { SUB(c)->mute = (int32_t)c->rdx != 0; RET(c, 0); }
static void sv_GetMute(y0_ctx* c) { if (!c->rdx) { RET(c, E_POINTER); return; } *(int32_t*)c->rdx = SUB(c)->mute; RET(c, 0); }

static void st_QueryInterface(y0_ctx* c) { sub_qi(c, &IID_StreamVol); }
static void st_GetChannelCount(y0_ctx* c) { if (!c->rdx) { RET(c, E_POINTER); return; } *(uint32_t*)c->rdx = SUB(c)->f.ch; RET(c, 0); }
static void st_SetChannelVolume(y0_ctx* c) {
    client* k = SUB(c);
    uint32_t i = (uint32_t)c->rdx;
    float v;
    memcpy(&v, &c->xmm[2].f[0], 4);
    if (i >= k->f.ch || i >= 8 || !(v >= 0.0f && v <= 1.0f)) { RET(c, E_INVALIDARG); return; }
    k->chvol[i] = v;
    RET(c, 0);
}
static void st_GetChannelVolume(y0_ctx* c) {
    client* k = SUB(c);
    uint32_t i = (uint32_t)c->rdx;
    if (!c->r8) { RET(c, E_POINTER); return; }
    if (i >= k->f.ch || i >= 8) { RET(c, E_INVALIDARG); return; }
    *(float*)c->r8 = k->chvol[i];
    RET(c, 0);
}
static void st_SetAllVolumes(y0_ctx* c) {
    client* k = SUB(c);
    const float* v = (const float*)c->r8;
    if (!v) { RET(c, E_POINTER); return; }
    if ((uint32_t)c->rdx != k->f.ch) { RET(c, E_INVALIDARG); return; }
    for (uint32_t i = 0; i < k->f.ch && i < 8; i++) if (!(v[i] >= 0.0f && v[i] <= 1.0f)) { RET(c, E_INVALIDARG); return; }
    for (uint32_t i = 0; i < k->f.ch && i < 8; i++) k->chvol[i] = v[i];
    RET(c, 0);
}
static void st_GetAllVolumes(y0_ctx* c) {
    client* k = SUB(c);
    float* v = (float*)c->r8;
    if (!v) { RET(c, E_POINTER); return; }
    if ((uint32_t)c->rdx != k->f.ch) { RET(c, E_INVALIDARG); return; }
    for (uint32_t i = 0; i < k->f.ch; i++) v[i] = i < 8 ? k->chvol[i] : 1.0f;
    RET(c, 0);
}

static void se_QueryInterface(y0_ctx* c) {
    int ok = is((void*)c->rdx, &IID_IUnknown_) || is((void*)c->rdx, &IID_Session) || is((void*)c->rdx, &IID_Session2);
    if (ok) client_addref(SUB(c));
    qi_out(c, ok ? c->rcx : 0);
}
static void se_GetState(y0_ctx* c) { if (!c->rdx) { RET(c, E_POINTER); return; } *(uint32_t*)c->rdx = SUB(c)->running ? 1 : 0; RET(c, 0); }
static void se_GetString(y0_ctx* c) { if (!c->rdx) { RET(c, E_POINTER); return; } *(uint64_t*)c->rdx = (uint64_t)wdup(u""); RET(c, 0); }
static void se_GetGrouping(y0_ctx* c) { if (!c->rdx) { RET(c, E_POINTER); return; } memset((void*)c->rdx, 0, 16); RET(c, 0); }
static void se_Ok(y0_ctx* c) { RET(c, 0); }
static void se_GetProcessId(y0_ctx* c) { if (c->rdx) *(uint32_t*)c->rdx = (uint32_t)getpid(); RET(c, c->rdx ? 0 : E_POINTER); }
static void se_IsSystemSoundsSession(y0_ctx* c) { RET(c, S_FALSE); }

static void fill(uint64_t* vt, const char* name, const y0_hostfn* f, int n) {
    for (int i = 0; i < n; i++) vt[i] = y0_thunk_new("mmdevapi", name, f[i]);
}
static pthread_once_t once = PTHREAD_ONCE_INIT;
static void build(void) {
    fill(vt_enum, "IMMDeviceEnumerator", (y0_hostfn[]){ en_QueryInterface, unk_AddRef, unk_Release, en_EnumAudioEndpoints, en_GetDefaultAudioEndpoint, en_GetDevice, en_Notify, en_Notify }, 8);
    fill(vt_coll, "IMMDeviceCollection", (y0_hostfn[]){ co_QueryInterface, co_AddRef, co_Release, co_GetCount, co_Item }, 5);
    fill(vt_dev, "IMMDevice", (y0_hostfn[]){ dv_QueryInterface, unk_AddRef, unk_Release, dv_Activate, dv_OpenPropertyStore, dv_GetId, dv_GetState }, 7);
    fill(vt_endp, "IMMEndpoint", (y0_hostfn[]){ ep_QueryInterface, unk_AddRef, unk_Release, ep_GetDataFlow }, 4);
    fill(vt_props, "IPropertyStore", (y0_hostfn[]){ ps_QueryInterface, unk_AddRef, unk_Release, ps_GetCount, ps_GetAt, ps_GetValue, ps_SetValue, ps_SetValue }, 8);
    fill(vt_client, "IAudioClient", (y0_hostfn[]){ ac_QueryInterface, ac_AddRef, ac_Release, ac_Initialize, ac_GetBufferSize, ac_GetStreamLatency,
                                                   ac_GetCurrentPadding, ac_IsFormatSupported, ac_GetMixFormat, ac_GetDevicePeriod, ac_Start, ac_Stop,
                                                   ac_Reset, ac_SetEventHandle, ac_GetService, ac_IsOffloadCapable, ac_SetClientProperties,
                                                   ac_GetBufferSizeLimits, ac_GetSharedModeEnginePeriod, ac_GetCurrentSharedModeEnginePeriod,
                                                   ac_InitializeSharedAudioStream }, 21);
    fill(vt_render, "IAudioRenderClient", (y0_hostfn[]){ rc_QueryInterface, sub_AddRef, sub_Release, rc_GetBuffer, rc_ReleaseBuffer }, 5);
    fill(vt_clock, "IAudioClock", (y0_hostfn[]){ ck_QueryInterface, sub_AddRef, sub_Release, ck_GetFrequency, ck_GetPosition, ck_GetCharacteristics }, 6);
    fill(vt_svol, "ISimpleAudioVolume", (y0_hostfn[]){ sv_QueryInterface, sub_AddRef, sub_Release, sv_SetMasterVolume, sv_GetMasterVolume, sv_SetMute, sv_GetMute }, 7);
    fill(vt_stvol, "IAudioStreamVolume", (y0_hostfn[]){ st_QueryInterface, sub_AddRef, sub_Release, st_GetChannelCount, st_SetChannelVolume, st_GetChannelVolume,
                                                        st_SetAllVolumes, st_GetAllVolumes }, 8);
    fill(vt_sess, "IAudioSessionControl", (y0_hostfn[]){ se_QueryInterface, sub_AddRef, sub_Release, se_GetState, se_GetString, se_Ok, se_GetString, se_Ok,
                                                         se_GetGrouping, se_Ok, se_Ok, se_Ok, se_GetString, se_GetString, se_GetProcessId,
                                                         se_IsSystemSoundsSession, se_Ok }, 17);
}
uint32_t y0_mmdev_create(const void* iid, uint64_t* out) {
    pthread_once(&once, build);
    int ok = is(iid, &IID_IUnknown_) || is(iid, &IID_Enumerator);
    *out = ok ? (uint64_t)&the_enum : 0;
    return ok ? 0 : E_NOINTERFACE;
}
