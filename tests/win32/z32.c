#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <xaudio2.h>
#include <x3daudio.h>
#include <xaudio2fx.h>
#include <mmreg.h>
#include <xinput.h>

#ifdef __MINGW32__
void* memset(void* d, int v, size_t n) { volatile unsigned char* p = d; while (n--) *p++ = (unsigned char)v; return d; }
void* memcpy(void* d, const void* s, size_t n) { volatile unsigned char* p = d; const unsigned char* q = s; while (n--) *p++ = *q++; return d; }
void __main(void) {}
int main(void);
void mainCRTStartup(void) { ExitProcess((UINT)main()); }
#endif

static HANDLE lg;
static void L(const char* fmt, ...) {
    char b[1100];
    va_list ap;
    va_start(ap, fmt);
    int n = wvsprintfA(b, fmt, ap);
    va_end(ap);
    if (n < 0) n = 0;
    b[n++] = '\n';
    DWORD w;
    WriteFile(lg, b, (DWORD)n, &w, NULL);
}
static int R(float v) { return v < 0 ? -(int)(-v * 1000 + 0.5f) : (int)(v * 1000 + 0.5f); }

static void x3d_case(const char* name, X3DAUDIO_HANDLE h, UINT32 dst, X3DAUDIO_EMITTER* e, X3DAUDIO_LISTENER* l, UINT32 flags) {
    float m[16] = { 0 }, delay[8] = { 0 };
    X3DAUDIO_DSP_SETTINGS d = { m, delay, e->ChannelCount, dst };
    X3DAudioCalculate(h, l, e, flags, &d);
    char b[400];
    int n = wsprintfA(b, "%s dist %d", name, R(d.EmitterToListenerDistance));
    for (UINT32 i = 0; i < e->ChannelCount * dst; i++) n += wsprintfA(b + n, " %d", R(m[i]));
    L("%s", b);
    if (flags & X3DAUDIO_CALCULATE_DOPPLER) L("%s doppler %d lv %d ev %d", name, R(d.DopplerFactor), R(d.ListenerVelocityComponent), R(d.EmitterVelocityComponent));
    if (flags & (X3DAUDIO_CALCULATE_LPF_DIRECT | X3DAUDIO_CALCULATE_REVERB)) L("%s lpf %d rlpf %d reverb %d", name, R(d.LPFDirectCoefficient), R(d.LPFReverbCoefficient), R(d.ReverbLevel));
    if (flags & X3DAUDIO_CALCULATE_EMITTER_ANGLE) L("%s angle %d", name, R(d.EmitterToListenerAngle));
}

static void test_x3daudio(void) {
    X3DAUDIO_HANDLE st, s51;
    L("init stereo %lx", (unsigned long)X3DAudioInitialize(SPEAKER_STEREO, X3DAUDIO_SPEED_OF_SOUND, st));
    L("init 5.1 %lx", (unsigned long)X3DAudioInitialize(SPEAKER_5POINT1, X3DAUDIO_SPEED_OF_SOUND, s51));
    X3DAUDIO_LISTENER l = { { 0, 0, 1 }, { 0, 1, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, NULL };
    X3DAUDIO_EMITTER e = { 0 };
    e.OrientFront.z = 1;
    e.OrientTop.y = 1;
    e.ChannelCount = 1;
    e.CurveDistanceScaler = 1;
    e.DopplerScaler = 1;
    e.Position.z = 1;
    x3d_case("front", st, 2, &e, &l, X3DAUDIO_CALCULATE_MATRIX);
    e.Position.z = 0;
    e.Position.x = 4;
    x3d_case("right4", st, 2, &e, &l, X3DAUDIO_CALCULATE_MATRIX | X3DAUDIO_CALCULATE_LPF_DIRECT | X3DAUDIO_CALCULATE_LPF_REVERB | X3DAUDIO_CALCULATE_REVERB);
    e.Position.x = -2;
    x3d_case("left2", st, 2, &e, &l, X3DAUDIO_CALCULATE_MATRIX);
    e.Position.x = 0;
    e.Position.z = 3;
    x3d_case("front51", s51, 6, &e, &l, X3DAUDIO_CALCULATE_MATRIX);
    x3d_case("zerocenter51", s51, 6, &e, &l, X3DAUDIO_CALCULATE_MATRIX | X3DAUDIO_CALCULATE_ZEROCENTER);
    e.Position.z = 0.5f;
    e.Velocity.z = -34.35f;
    x3d_case("approach", st, 2, &e, &l, X3DAUDIO_CALCULATE_DOPPLER | X3DAUDIO_CALCULATE_EMITTER_ANGLE);
    e.Velocity.z = 0;
    l.Velocity.z = -34.35f;
    x3d_case("recede", st, 2, &e, &l, X3DAUDIO_CALCULATE_DOPPLER);
    l.Velocity.z = 0;
    X3DAUDIO_DISTANCE_CURVE_POINT pts[2] = { { 0, 1 }, { 1, 0 } };
    X3DAUDIO_DISTANCE_CURVE lin = { pts, 2 };
    e.pVolumeCurve = &lin;
    e.CurveDistanceScaler = 10;
    e.Position.z = 5;
    x3d_case("curve", st, 2, &e, &l, X3DAUDIO_CALCULATE_MATRIX | X3DAUDIO_CALCULATE_LPF_DIRECT);
}

#pragma pack(push, 1)
typedef struct {
    float WetDryMix;
    UINT32 ReflectionsDelay;
    BYTE ReverbDelay, RearDelay, SideDelay, PositionLeft, PositionRight, PositionMatrixLeft, PositionMatrixRight, EarlyDiffusion, LateDiffusion, LowEQGain, LowEQCutoff, HighEQGain, HighEQCutoff;
    float RoomFilterFreq, RoomFilterMain, RoomFilterHF, ReflectionsGain, ReverbGain, DecayTime, Density, RoomSize;
    BOOL DisableLateField;
} REVERB29;
typedef struct { float* pPeakLevels; float* pRMSLevels; UINT32 ChannelCount; } METERLEVELS;
#pragma pack(pop)

static IXAudio2* xa;
static IXAudio2MasteringVoice* xmv;

static float meter_peak(IXAudio2Voice* v, UINT32 idx, int wait_ms, float* rms) {
    float pk = 0, rm = 0;
    METERLEVELS ml = { &pk, &rm, 1 };
    float best = 0, best_rms = 0;
    DWORD t0 = GetTickCount();
    while (GetTickCount() - t0 < (DWORD)wait_ms) {
        Sleep(10);
        IXAudio2Voice_GetEffectParameters(v, idx, &ml, sizeof ml);
        if (pk > best) { best = pk; best_rms = rm; }
    }
    if (rms) *rms = best_rms;
    return best;
}

static IXAudio2SourceVoice* meter_source(const WAVEFORMATEX* wf, UINT32 flags, IUnknown** meter, HRESULT* hr) {
    IXAudio2SourceVoice* sv = NULL;
    CreateAudioVolumeMeter(meter);
    XAUDIO2_EFFECT_DESCRIPTOR d = { *meter, TRUE, wf->nChannels };
    XAUDIO2_EFFECT_CHAIN ch = { 1, &d };
    *hr = IXAudio2_CreateSourceVoice(xa, &sv, wf, flags, 2.0f, NULL, NULL, &ch);
    return sv;
}

static void test_xaudio_layout(void) {
    WAVEFORMATEX wf = { WAVE_FORMAT_PCM, 1, 48000, 96000, 2, 16, 0 };
    IXAudio2SourceVoice* sv = NULL;
    L("source %lx", (unsigned long)IXAudio2_CreateSourceVoice(xa, &sv, &wf, 0, 2.0f, NULL, NULL, NULL));
    static short pcm[4800];
    XAUDIO2_BUFFER b = { 0, sizeof pcm, (const BYTE*)pcm, 0, 0, 0, 0, 0, (void*)0x12345678 };
    L("buffer size %d", (int)sizeof b);
    L("submit %lx", (unsigned long)IXAudio2SourceVoice_SubmitSourceBuffer(sv, &b, NULL));
    L("submit2 %lx", (unsigned long)IXAudio2SourceVoice_SubmitSourceBuffer(sv, &b, NULL));
    XAUDIO2_VOICE_STATE vs;
    memset(&vs, 0xcc, sizeof vs);
    IXAudio2SourceVoice_GetState(sv, &vs, 0);
    L("state size %d ctx %lx queued %u played %u", (int)sizeof vs, (unsigned long)(ULONG_PTR)vs.pCurrentBufferContext, vs.BuffersQueued, (unsigned)vs.SamplesPlayed);
    XAUDIO2_BUFFER bad = b;
    bad.PlayBegin = 4000;
    bad.PlayLength = 1000;
    L("submit past end %lx", (unsigned long)IXAudio2SourceVoice_SubmitSourceBuffer(sv, &bad, NULL));
    bad = b;
    bad.AudioBytes = 0;
    L("submit empty %lx", (unsigned long)IXAudio2SourceVoice_SubmitSourceBuffer(sv, &bad, NULL));
    float vols[2] = { 1, 1 };
    L("channel volumes wrong count %lx", (unsigned long)IXAudio2SourceVoice_SetChannelVolumes(sv, 2, vols, 0));
    L("channel volumes ok %lx", (unsigned long)IXAudio2SourceVoice_SetChannelVolumes(sv, 1, vols, 0));
    XAUDIO2_FILTER_PARAMETERS fp = { HighPassFilter, 0.5f, 1.0f };
    L("filter without flag %lx", (unsigned long)IXAudio2SourceVoice_SetFilterParameters(sv, &fp, 0));
    BOOL en = 7;
    IXAudio2SourceVoice_GetEffectState(sv, 0, &en);
    L("effect state no chain %d", en);
    L("enable missing %lx", (unsigned long)IXAudio2SourceVoice_EnableEffect(sv, 0, 0));
    IXAudio2SourceVoice_DestroyVoice(sv);
    WAVEFORMATEX xma = { 0x166, 2, 48000, 96000, 2048, 16, 0 };
    sv = (IXAudio2SourceVoice*)1;
    HRESULT hr = IXAudio2_CreateSourceVoice(xa, &sv, &xma, 0, 2.0f, NULL, NULL, NULL);
    L("xma2 %lx null %d", (unsigned long)hr, sv == NULL);
    XAUDIO2_PERFORMANCE_DATA pd;
    memset(&pd, 0xcc, sizeof pd);
    IXAudio2_GetPerformanceData(xa, &pd);
    L("perf size %d total voices %d", (int)sizeof pd, pd.TotalSourceVoiceCount < 100);
}

static void test_xaudio_meter(void) {
    static short dc[48000];
    for (int i = 0; i < 48000; i++) dc[i] = 16384;
    WAVEFORMATEX wf = { WAVE_FORMAT_PCM, 1, 48000, 96000, 2, 16, 0 };
    IUnknown* meter = NULL;
    HRESULT hr;
    IXAudio2SourceVoice* sv = meter_source(&wf, 0, &meter, &hr);
    L("meter source %lx", (unsigned long)hr);
    XAUDIO2_BUFFER b = { XAUDIO2_END_OF_STREAM, sizeof dc, (const BYTE*)dc };
    IXAudio2SourceVoice_SubmitSourceBuffer(sv, &b, NULL);
    IXAudio2SourceVoice_Start(sv, 0, 0);
    float rms;
    float pk = meter_peak((IXAudio2Voice*)sv, 0, 200, &rms);
    L("pcm peak %d rms %d", R(pk), R(rms));
    BOOL en = 0;
    IXAudio2SourceVoice_GetEffectState(sv, 0, &en);
    L("meter enabled %d", en);
    IXAudio2SourceVoice_DestroyVoice(sv);
    IUnknown_Release(meter);

    sv = meter_source(&wf, XAUDIO2_VOICE_USEFILTER, &meter, &hr);
    XAUDIO2_FILTER_PARAMETERS fp = { HighPassFilter, 0.2f, 1.0f }, got = { 0 };
    IXAudio2SourceVoice_GetFilterParameters(sv, &got);
    L("filter default %d %d %d", got.Type, R(got.Frequency), R(got.OneOverQ));
    L("filter set %lx", (unsigned long)IXAudio2SourceVoice_SetFilterParameters(sv, &fp, 0));
    Sleep(50);
    IXAudio2SourceVoice_GetFilterParameters(sv, &got);
    L("filter get %d %d %d", got.Type, R(got.Frequency), R(got.OneOverQ));
    XAUDIO2_FILTER_PARAMETERS badf = { LowPassFilter, 1.5f, 1.0f };
    L("filter bad %lx", (unsigned long)IXAudio2SourceVoice_SetFilterParameters(sv, &badf, 0));
    IXAudio2SourceVoice_SubmitSourceBuffer(sv, &b, NULL);
    IXAudio2SourceVoice_Start(sv, 0, 0);
    Sleep(300);
    pk = meter_peak((IXAudio2Voice*)sv, 0, 60, NULL);
    L("highpass dc removed %d", pk < 0.01f);
    IXAudio2SourceVoice_DestroyVoice(sv);
    IUnknown_Release(meter);
}

static void test_xaudio_adpcm(void) {
    struct { ADPCMWAVEFORMAT f; ADPCMCOEFSET c[7]; } af;
    static const short co[7][2] = { { 256, 0 }, { 512, -256 }, { 0, 0 }, { 192, 64 }, { 240, 0 }, { 460, -208 }, { 392, -232 } };
    memset(&af, 0, sizeof af);
    af.f.wfx.wFormatTag = WAVE_FORMAT_ADPCM;
    af.f.wfx.nChannels = 1;
    af.f.wfx.nSamplesPerSec = 48000;
    af.f.wfx.nBlockAlign = 38;
    af.f.wfx.nAvgBytesPerSec = 48000 / 64 * 38;
    af.f.wfx.wBitsPerSample = 4;
    af.f.wfx.cbSize = 32;
    af.f.wSamplesPerBlock = 64;
    af.f.wNumCoef = 7;
    for (int i = 0; i < 7; i++) { af.c[i].iCoef1 = co[i][0]; af.c[i].iCoef2 = co[i][1]; }
    static BYTE blocks[38 * 750];
    for (int k = 0; k < 750; k++) {
        BYTE* p = blocks + 38 * k;
        p[0] = 0; p[1] = 16; p[2] = 0; p[3] = 0x00; p[4] = 0x40; p[5] = 0x00; p[6] = 0x40;
    }
    IUnknown* meter = NULL;
    HRESULT hr;
    IXAudio2SourceVoice* sv = meter_source(&af.f.wfx, 0, &meter, &hr);
    L("adpcm source %lx", (unsigned long)hr);
    XAUDIO2_BUFFER b = { XAUDIO2_END_OF_STREAM, sizeof blocks, blocks };
    XAUDIO2_BUFFER odd = b;
    odd.AudioBytes = 37;
    L("adpcm partial block %lx", (unsigned long)IXAudio2SourceVoice_SubmitSourceBuffer(sv, &odd, NULL));
    L("adpcm submit %lx", (unsigned long)IXAudio2SourceVoice_SubmitSourceBuffer(sv, &b, NULL));
    IXAudio2SourceVoice_Start(sv, 0, 0);
    float pk = meter_peak((IXAudio2Voice*)sv, 0, 200, NULL);
    L("adpcm peak %d", R(pk));
    XAUDIO2_VOICE_STATE vs;
    DWORD t0 = GetTickCount();
    do { Sleep(20); IXAudio2SourceVoice_GetState(sv, &vs, 0); } while (vs.BuffersQueued && GetTickCount() - t0 < 3000);
    L("adpcm played %u", (unsigned)vs.SamplesPlayed);
    IXAudio2SourceVoice_DestroyVoice(sv);
    IUnknown_Release(meter);
    af.f.wfx.nBlockAlign = 40;
    sv = NULL;
    L("adpcm bad align %lx", (unsigned long)IXAudio2_CreateSourceVoice(xa, &sv, &af.f.wfx, 0, 2.0f, NULL, NULL, NULL));
}

static void test_xaudio_reverb(void) {
    IUnknown* rv = NULL;
    IUnknown* meter = NULL;
    L("create reverb %lx", (unsigned long)CreateAudioReverb(&rv));
    CreateAudioVolumeMeter(&meter);
    XAUDIO2_EFFECT_DESCRIPTOR d[2] = { { rv, TRUE, 2 }, { meter, TRUE, 2 } };
    XAUDIO2_EFFECT_CHAIN ch = { 2, d };
    IXAudio2SubmixVoice* sm = NULL;
    L("submix %lx", (unsigned long)IXAudio2_CreateSubmixVoice(xa, &sm, 1, 48000, 0, 0, NULL, &ch));
    REVERB29 p, q;
    memset(&p, 0, sizeof p);
    p.WetDryMix = 100; p.ReflectionsDelay = 5; p.ReverbDelay = 5; p.RearDelay = 5; p.SideDelay = 5; p.PositionLeft = 6; p.PositionRight = 6;
    p.PositionMatrixLeft = 27; p.PositionMatrixRight = 27; p.EarlyDiffusion = 8; p.LateDiffusion = 8; p.LowEQGain = 8; p.LowEQCutoff = 4;
    p.HighEQGain = 8; p.HighEQCutoff = 4; p.RoomFilterFreq = 5000; p.RoomFilterMain = 0; p.RoomFilterHF = 0; p.ReflectionsGain = 0;
    p.ReverbGain = 0; p.DecayTime = 2.5f; p.Density = 100; p.RoomSize = 100;
    L("reverb params size %d", (int)sizeof p);
    L("set params %lx", (unsigned long)IXAudio2SubmixVoice_SetEffectParameters(sm, 0, &p, sizeof p, 0));
    memset(&q, 0, sizeof q);
    Sleep(50);
    L("get params %lx", (unsigned long)IXAudio2SubmixVoice_GetEffectParameters(sm, 0, &q, sizeof q));
    L("params decay %d wet %d size %d", R(q.DecayTime), R(q.WetDryMix), R(q.RoomSize));
    static short click[4800];
    for (int i = 0; i < 480; i++) click[i] = (short)(i & 1 ? 20000 : -20000);
    WAVEFORMATEX wf = { WAVE_FORMAT_PCM, 1, 48000, 96000, 2, 16, 0 };
    XAUDIO2_SEND_DESCRIPTOR sd = { 0, (IXAudio2Voice*)sm };
    XAUDIO2_VOICE_SENDS sends = { 1, &sd };
    IXAudio2SourceVoice* sv = NULL;
    L("send to submix %lx", (unsigned long)IXAudio2_CreateSourceVoice(xa, &sv, &wf, 0, 2.0f, NULL, &sends, NULL));
    XAUDIO2_BUFFER b = { XAUDIO2_END_OF_STREAM, sizeof click, (const BYTE*)click };
    IXAudio2SourceVoice_SubmitSourceBuffer(sv, &b, NULL);
    IXAudio2SourceVoice_Start(sv, 0, 0);
    Sleep(400);
    float pk = meter_peak((IXAudio2Voice*)sm, 1, 60, NULL);
    L("reverb tail audible %d", pk > 0.0005f);
    L("disable %lx", (unsigned long)IXAudio2SubmixVoice_DisableEffect(sm, 0, 0));
    BOOL en = 1;
    Sleep(50);
    IXAudio2SubmixVoice_GetEffectState(sm, 0, &en);
    L("reverb enabled %d", en);
    IXAudio2SourceVoice_DestroyVoice(sv);
    IXAudio2SubmixVoice_DestroyVoice(sm);
    L("release reverb %lu", IUnknown_Release(rv));
    IUnknown_Release(meter);
}

static void test_xaudio(void) {
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
    L("create %lx", (unsigned long)XAudio2Create(&xa, 0, XAUDIO2_DEFAULT_PROCESSOR));
    if (!xa) return;
    L("mastering %lx", (unsigned long)IXAudio2_CreateMasteringVoice(xa, &xmv, 2, 48000, 0, NULL, NULL, AudioCategory_GameEffects));
    IXAudio2MasteringVoice* m2 = NULL;
    L("second mastering %lx", (unsigned long)IXAudio2_CreateMasteringVoice(xa, &m2, 2, 48000, 0, NULL, NULL, AudioCategory_GameEffects));
    void* q = NULL;
    static const GUID bogus = { 0x12345678, 0x1234, 0x1234, { 1, 2, 3, 4, 5, 6, 7, 8 } };
    L("qi bogus %lx", (unsigned long)IXAudio2_QueryInterface(xa, &bogus, &q));
    L("qi unknown %lx", (unsigned long)IXAudio2_QueryInterface(xa, &IID_IUnknown, &q));
    if (q) IUnknown_Release((IUnknown*)q);
    test_xaudio_layout();
    test_xaudio_meter();
    test_xaudio_adpcm();
    test_xaudio_reverb();
    IXAudio2MasteringVoice_DestroyVoice(xmv);
    L("release %lu", IXAudio2_Release(xa));
    CoUninitialize();
}

static void test_xinput(void) {
    XINPUT_KEYSTROKE ks;
    memset(&ks, 0xcc, sizeof ks);
    DWORD any = XInputGetKeystroke(XUSER_INDEX_ANY, 0, &ks);
    L("keystroke any valid %d", any == ERROR_EMPTY || any == ERROR_DEVICE_NOT_CONNECTED || any == ERROR_SUCCESS);
    L("keystroke 7 %lu", XInputGetKeystroke(7, 0, &ks));
    XINPUT_CAPABILITIES cap;
    L("caps bad flags %lu", XInputGetCapabilities(0, 2, &cap));
    XINPUT_VIBRATION v = { 30000, 30000 };
    DWORD r = XInputSetState(0, &v);
    L("rumble valid %d", r == ERROR_SUCCESS || r == ERROR_DEVICE_NOT_CONNECTED);
    v.wLeftMotorSpeed = v.wRightMotorSpeed = 0;
    XInputSetState(0, &v);
    XINPUT_BATTERY_INFORMATION bi = { 9, 9 };
    r = XInputGetBatteryInformation(0, BATTERY_DEVTYPE_HEADSET, &bi);
    L("headset battery valid %d", r == ERROR_DEVICE_NOT_CONNECTED || (r == 0 && bi.BatteryType == 0));
    L("battery 9 %lu", XInputGetBatteryInformation(9, 0, &bi));
}

int main(void) {
    lg = CreateFileA("z32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    L("== x3daudio");
    test_x3daudio();
    L("== xaudio2");
    test_xaudio();
    L("== xinput");
    test_xinput();
    L("== done");
    CloseHandle(lg);
    return 0;
}
