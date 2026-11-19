#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#define INITGUID
#include <winsock2.h>
#include <mswsock.h>
#include <windows.h>
#include <xaudio2.h>
#include <x3daudio.h>
#include <xaudio2fx.h>
#include <mmreg.h>
#include <xinput.h>
#include <shellapi.h>
#include <bcrypt.h>
#include <imm.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
int WINAPI MessageBoxTimeoutA(HWND, LPCSTR, LPCSTR, UINT, WORD, DWORD);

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

static SOCKET tcp_listener(struct sockaddr_in* a) {
    SOCKET l = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in sa = { AF_INET };
    sa.sin_addr.s_addr = htonl(0x7f000001);
    bind(l, (struct sockaddr*)&sa, sizeof sa);
    listen(l, 4);
    int al = sizeof *a;
    getsockname(l, (struct sockaddr*)a, &al);
    return l;
}

static DWORD wait_net(SOCKET s, HANDLE ev, long want, WSANETWORKEVENTS* ne) {
    long got = 0;
    DWORD t0 = GetTickCount();
    memset(ne, 0, sizeof *ne);
    while ((got & want) != want && GetTickCount() - t0 < 3000) {
        WaitForSingleObject(ev, 200);
        WSANETWORKEVENTS n;
        if (WSAEnumNetworkEvents(s, ev, &n)) return WSAGetLastError();
        for (int i = 0; i < FD_MAX_EVENTS; i++) if (n.lNetworkEvents & (1 << i)) ne->iErrorCode[i] = n.iErrorCode[i];
        got |= n.lNetworkEvents;
    }
    ne->lNetworkEvents = got;
    return 0;
}

static void test_eventselect(void) {
    struct sockaddr_in a;
    SOCKET l = tcp_listener(&a);
    HANDLE le = WSACreateEvent(), ce = WSACreateEvent();
    L("ws size %d", (int)sizeof(WSANETWORKEVENTS));
    L("select listener %d", WSAEventSelect(l, le, FD_ACCEPT | FD_CLOSE));
    u_long off = 0;
    L("blocking after select %d err %d", ioctlsocket(l, FIONBIO, &off), WSAGetLastError());
    SOCKET cl = socket(AF_INET, SOCK_STREAM, 0);
    L("select client %d", WSAEventSelect(cl, ce, FD_CONNECT | FD_WRITE | FD_READ | FD_CLOSE));
    int r = connect(cl, (struct sockaddr*)&a, sizeof a);
    L("connect nonblocking %d err %d", r, r ? WSAGetLastError() : 0);
    WSANETWORKEVENTS ne;
    wait_net(cl, ce, FD_CONNECT | FD_WRITE, &ne);
    L("client events %lx connect err %d", ne.lNetworkEvents, ne.iErrorCode[FD_CONNECT_BIT]);
    wait_net(l, le, FD_ACCEPT, &ne);
    L("listener events %lx", ne.lNetworkEvents);
    SOCKET sv = accept(l, NULL, NULL);
    L("accepted %d", sv != INVALID_SOCKET);
    send(sv, "abc", 3, 0);
    wait_net(cl, ce, FD_READ, &ne);
    L("client read event %lx", ne.lNetworkEvents);
    WSANETWORKEVENTS again;
    WSAEnumNetworkEvents(cl, NULL, &again);
    L("no repeat before recv %lx", again.lNetworkEvents);
    char b[16];
    L("recv %d", recv(cl, b, 2, 0));
    wait_net(cl, ce, FD_READ, &ne);
    L("read rearmed %lx", ne.lNetworkEvents);
    L("recv rest %d", recv(cl, b, 16, 0));
    r = recv(cl, b, 16, 0);
    L("recv empty %d err %d", r, WSAGetLastError());
    closesocket(sv);
    wait_net(cl, ce, FD_CLOSE, &ne);
    L("close event %lx err %d", ne.lNetworkEvents & FD_CLOSE, ne.iErrorCode[FD_CLOSE_BIT]);
    closesocket(cl);
    closesocket(l);
    WSACloseEvent(le);
    WSACloseEvent(ce);
}

static void test_acceptex(void) {
    struct sockaddr_in a;
    SOCKET l = tcp_listener(&a);
    GUID ga = WSAID_ACCEPTEX, gc = WSAID_CONNECTEX, gs = WSAID_GETACCEPTEXSOCKADDRS, bogus = { 1, 2, 3, { 4 } };
    LPFN_ACCEPTEX acceptex = NULL;
    LPFN_CONNECTEX connectex = NULL;
    LPFN_GETACCEPTEXSOCKADDRS sockaddrs = NULL;
    DWORD n = 0;
    L("get acceptex %d n %lu", WSAIoctl(l, SIO_GET_EXTENSION_FUNCTION_POINTER, &ga, sizeof ga, &acceptex, sizeof acceptex, &n, NULL, NULL), n);
    WSAIoctl(l, SIO_GET_EXTENSION_FUNCTION_POINTER, &gc, sizeof gc, &connectex, sizeof connectex, &n, NULL, NULL);
    WSAIoctl(l, SIO_GET_EXTENSION_FUNCTION_POINTER, &gs, sizeof gs, &sockaddrs, sizeof sockaddrs, &n, NULL, NULL);
    void* dummy = NULL;
    int r = WSAIoctl(l, SIO_GET_EXTENSION_FUNCTION_POINTER, &bogus, sizeof bogus, &dummy, sizeof dummy, &n, NULL, NULL);
    L("bogus guid %d err %d", r, WSAGetLastError());
    L("have all %d", acceptex && connectex && sockaddrs);
    if (!acceptex || !connectex || !sockaddrs) return;
    HANDLE port = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
    L("assoc listener %d", CreateIoCompletionPort((HANDLE)l, port, 1, 0) == port);
    SOCKET as = socket(AF_INET, SOCK_STREAM, 0);
    CreateIoCompletionPort((HANDLE)as, port, 2, 0);
    static char abuf[256];
    OVERLAPPED aov = { 0 };
    DWORD got = 0;
    BOOL ok = acceptex(l, as, abuf, 0, sizeof(struct sockaddr_in) + 16, sizeof(struct sockaddr_in) + 16, &got, &aov);
    L("acceptex pending %d err %d", ok, ok ? 0 : WSAGetLastError());
    SOCKET cs = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in any = { AF_INET };
    OVERLAPPED cov = { 0 };
    ok = connectex(cs, (struct sockaddr*)&a, sizeof a, "hello", 5, &got, &cov);
    L("connectex unbound %d err %d", ok, WSAGetLastError());
    bind(cs, (struct sockaddr*)&any, sizeof any);
    CreateIoCompletionPort((HANDLE)cs, port, 3, 0);
    ok = connectex(cs, (struct sockaddr*)&a, sizeof a, "hello", 5, &got, &cov);
    int e = ok ? 0 : WSAGetLastError();
    L("connectex %d", ok || e == ERROR_IO_PENDING);
    int seen = 0;
    for (int i = 0; i < 2; i++) {
        DWORD bytes = 0;
        ULONG_PTR key = 0;
        OVERLAPPED* o = NULL;
        BOOL g = GetQueuedCompletionStatus(port, &bytes, &key, &o, 3000);
        if (g && key == 1 && o == &aov) seen |= 1;
        if (g && key == 3 && o == &cov && bytes == 5) seen |= 2;
    }
    L("completions %d", seen);
    setsockopt(as, SOL_SOCKET, SO_UPDATE_ACCEPT_CONTEXT, (char*)&l, sizeof l);
    setsockopt(cs, SOL_SOCKET, SO_UPDATE_CONNECT_CONTEXT, NULL, 0);
    struct sockaddr *la = NULL, *ra = NULL;
    int lal = 0, ral = 0;
    sockaddrs(abuf, 0, sizeof(struct sockaddr_in) + 16, sizeof(struct sockaddr_in) + 16, &la, &lal, &ra, &ral);
    L("sockaddrs local %d %d remote %d %08lx", lal, la ? la->sa_family : -1, ral, ra ? (unsigned long)ntohl(((struct sockaddr_in*)ra)->sin_addr.s_addr) : 0);
    L("local port matches %d", la && ((struct sockaddr_in*)la)->sin_port == a.sin_port);
    char b[16] = { 0 };
    WSABUF wb = { sizeof b, b };
    DWORD fl = 0, rb = 0;
    OVERLAPPED rov = { 0 };
    r = WSARecv(as, &wb, 1, &rb, &fl, &rov, NULL);
    L("recv immediate %d bytes %lu %s", r, rb, b);
    DWORD bytes = 0;
    ULONG_PTR key = 0;
    OVERLAPPED* o = NULL;
    BOOL g = GetQueuedCompletionStatus(port, &bytes, &key, &o, 2000);
    L("immediate completion queued %d key %d bytes %lu", g, (int)key, bytes);
    memset(&rov, 0, sizeof rov);
    r = WSARecv(as, &wb, 1, &rb, &fl, &rov, NULL);
    L("recv pending %d err %d", r, r ? WSAGetLastError() : 0);
    send(cs, "xyz", 3, 0);
    g = GetQueuedCompletionStatus(port, &bytes, &key, &o, 2000);
    L("pending completion %d key %d bytes %lu same %d", g, (int)key, bytes, o == &rov);
    DWORD tb = 0, tf = 0;
    L("overlapped result %d bytes %lu", WSAGetOverlappedResult(as, &rov, &tb, FALSE, &tf), tb);
    memset(&rov, 0, sizeof rov);
    WSARecv(as, &wb, 1, &rb, &fl, &rov, NULL);
    L("cancel %d", CancelIoEx((HANDLE)as, &rov));
    g = GetQueuedCompletionStatus(port, &bytes, &key, &o, 2000);
    L("cancel completion %d err %lu", g, g ? 0 : GetLastError());
    HANDLE ev = WSACreateEvent();
    memset(&rov, 0, sizeof rov);
    rov.hEvent = ev;
    r = WSARecv(as, &wb, 1, &rb, &fl, &rov, NULL);
    closesocket(cs);
    DWORD w = WaitForSingleObject(ev, 2000);
    L("eof via event wait %lu", w);
    L("eof result %d bytes %lu", WSAGetOverlappedResult(as, &rov, &tb, TRUE, &tf), tb);
    GetQueuedCompletionStatus(port, &bytes, &key, &o, 500);
    WSACloseEvent(ev);
    closesocket(as);
    closesocket(l);
    CloseHandle(port);
}

static LRESULT CALLBACK net_wnd(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcA(h, m, w, l); }
static void test_asyncselect(void) {
    WNDCLASSA wc = { 0 };
    wc.lpfnWndProc = net_wnd;
    wc.lpszClassName = "z32net";
    RegisterClassA(&wc);
    HWND h = CreateWindowA("z32net", "", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, NULL, NULL);
    struct sockaddr_in a;
    SOCKET l = tcp_listener(&a);
    L("async select %d", WSAAsyncSelect(l, h, WM_USER + 5, FD_ACCEPT));
    SOCKET cl = socket(AF_INET, SOCK_STREAM, 0);
    connect(cl, (struct sockaddr*)&a, sizeof a);
    MSG m;
    int got = 0;
    DWORD t0 = GetTickCount();
    while (!got && GetTickCount() - t0 < 3000) {
        while (PeekMessageA(&m, h, 0, 0, PM_REMOVE)) if (m.message == WM_USER + 5) got = (int)WSAGETSELECTEVENT(m.lParam) | (m.wParam == l ? 0x100 : 0);
        Sleep(10);
    }
    L("async message %x", got);
    closesocket(cl);
    closesocket(l);
    DestroyWindow(h);
}

static void test_net(void) {
    WSADATA wd;
    WSAStartup(MAKEWORD(2, 2), &wd);
    test_eventselect();
    test_acceptex();
    test_asyncselect();
    WSACleanup();
}

static void test_shell_ui(void) {
    DWORD t0 = GetTickCount();
    int r = MessageBoxTimeoutA(NULL, "z32 timeout test", "z32", MB_YESNO | MB_ICONQUESTION, 0, 400);
    DWORD dt = GetTickCount() - t0;
    L("msgbox timeout %d waited %d", r, dt >= 300 && dt < 3000);
    SetLastError(0);
    L("msgbox bad style %d err %lu", MessageBoxA(NULL, "x", "y", 0xf), GetLastError());
    L("shellexec missing %d", (int)(INT_PTR)ShellExecuteA(NULL, "open", "C:\\no_such_dir_z32\\file.txt", NULL, NULL, SW_SHOW));
    L("shellexec missing file %d", (int)(INT_PTR)ShellExecuteA(NULL, "open", "C:\\Windows\\no_such_file_z32.txt", NULL, NULL, SW_SHOW));
    SHELLEXECUTEINFOA si = { sizeof si };
    si.fMask = SEE_MASK_FLAG_NO_UI;
    si.lpVerb = "open";
    si.lpFile = "C:\\Windows\\no_such_file_z32.txt";
    SetLastError(0);
    BOOL ok = ShellExecuteExA(&si);
    L("shellexecex size %d ok %d err %lu inst %d", (int)sizeof si, ok, GetLastError(), (int)(INT_PTR)si.hInstApp);
    SHELLEXECUTEINFOA bad = { 7, SEE_MASK_FLAG_NO_UI };
    SetLastError(0);
    L("shellexecex bad size %d err %lu", ShellExecuteExA(&bad), GetLastError());
}

static DWORD WINAPI clip_thread(LPVOID p) {
    SetLastError(0);
    BOOL ok = OpenClipboard(NULL);
    *(DWORD*)p = ok ? 0 : GetLastError();
    if (ok) CloseClipboard();
    return 0;
}
static HGLOBAL make_text(const wchar_t* t) {
    size_t n = 0;
    while (t[n]) n++;
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (n + 1) * 2);
    wchar_t* p = GlobalLock(h);
    for (size_t i = 0; i <= n; i++) p[i] = t[i];
    GlobalUnlock(h);
    return h;
}
static void test_clipboard(void) {
    static wchar_t saved[4096];
    int have_saved = 0;
    if (OpenClipboard(NULL)) {
        HANDLE h = GetClipboardData(CF_UNICODETEXT);
        const wchar_t* p = h ? GlobalLock(h) : NULL;
        if (p) { int i = 0; for (; p[i] && i < 4095; i++) saved[i] = p[i]; saved[i] = 0; have_saved = 1; GlobalUnlock(h); }
        CloseClipboard();
    }
    SetLastError(0);
    L("empty closed %d err %lu", EmptyClipboard(), GetLastError());
    SetLastError(0);
    L("set closed %d err %lu", SetClipboardData(CF_UNICODETEXT, NULL) != NULL, GetLastError());
    DWORD seq0 = GetClipboardSequenceNumber();
    L("open %d", OpenClipboard(NULL));
    DWORD terr = 99;
    HANDLE th = CreateThread(NULL, 0, clip_thread, &terr, 0, NULL);
    WaitForSingleObject(th, 2000);
    CloseHandle(th);
    L("other thread open err %lu", terr);
    SetLastError(0);
    L("closed by other thread empty %d err %lu", EmptyClipboard(), GetLastError());
    L("reopen %d", OpenClipboard(NULL));
    L("empty %d", EmptyClipboard());
    HGLOBAL h = make_text(L"z32 clip \x00fc");
    L("set text same %d", SetClipboardData(CF_UNICODETEXT, h) == h);
    UINT f = RegisterClipboardFormatA("z32 private");
    L("register %d again %d", f >= 0xc000, RegisterClipboardFormatA("Z32 PRIVATE") == f);
    char nm[64] = "";
    L("format name %d %s", GetClipboardFormatNameA(f, nm, sizeof nm), nm);
    HGLOBAL ph = GlobalAlloc(GMEM_MOVEABLE, 4);
    *(DWORD*)GlobalLock(ph) = 0x12345678;
    GlobalUnlock(ph);
    L("set private %d", SetClipboardData(f, ph) == ph);
    L("close %d", CloseClipboard());
    L("close again %d err %lu", CloseClipboard(), GetLastError());
    L("seq advanced %d", GetClipboardSequenceNumber() != seq0);
    L("avail text %d unicode %d private %d bitmap %d", IsClipboardFormatAvailable(CF_TEXT), IsClipboardFormatAvailable(CF_UNICODETEXT), IsClipboardFormatAvailable(f), IsClipboardFormatAvailable(CF_BITMAP));
    OpenClipboard(NULL);
    HANDLE a = GetClipboardData(CF_TEXT);
    const char* at = a ? GlobalLock(a) : NULL;
    L("ansi %s", at ? at : "(none)");
    if (a) GlobalUnlock(a);
    HANDLE w = GetClipboardData(CF_UNICODETEXT);
    const wchar_t* wt = w ? GlobalLock(w) : NULL;
    L("unicode last %x", wt ? wt[9] : 0);
    if (w) GlobalUnlock(w);
    HANDLE pv = GetClipboardData(f);
    L("private %lx", pv ? *(DWORD*)GlobalLock(pv) : 0);
    if (pv) GlobalUnlock(pv);
    char order[200];
    int n = 0;
    UINT e = 0;
    while ((e = EnumClipboardFormats(e))) n += wsprintfA(order + n, " %s", e == f ? "priv" : (char[8]){ 0 }), (e != f ? n += wsprintfA(order + n, "%u", e) : 0);
    order[n] = 0;
    L("enum%s", order);
    L("count %d", CountClipboardFormats());
    UINT pri[2] = { CF_BITMAP, CF_TEXT };
    L("priority %d", GetPriorityClipboardFormat(pri, 2));
    CloseClipboard();
    if (OpenClipboard(NULL)) {
        EmptyClipboard();
        if (have_saved) SetClipboardData(CF_UNICODETEXT, make_text(saved));
        CloseClipboard();
    }
}

static void test_cursor(void) {
    HCURSOR arrow = LoadCursorA(NULL, (LPCSTR)IDC_ARROW), beam = LoadCursorA(NULL, (LPCSTR)IDC_IBEAM);
    L("load arrow %d same %d beam %d", arrow != NULL, LoadCursorW(NULL, (LPCWSTR)IDC_ARROW) == arrow, beam != NULL && beam != arrow);
    SetLastError(0);
    L("load bogus %d err %lu", LoadCursorA(NULL, (LPCSTR)12345) != NULL, GetLastError());
    L("icon app %d", LoadIconA(NULL, (LPCSTR)IDI_APPLICATION) != NULL);
    HCURSOR prev = SetCursor(beam);
    L("set returns prev %d get %d", SetCursor(arrow) == beam, GetCursor() == arrow);
    CURSORINFO ci = { sizeof ci };
    L("cursorinfo %d size %d", GetCursorInfo(&ci), (int)sizeof ci);
    CURSORINFO bad = { 3 };
    SetLastError(0);
    L("cursorinfo bad %d err %lu", GetCursorInfo(&bad), GetLastError());
    BYTE andm[128], xorm[128];
    for (int i = 0; i < 128; i++) { andm[i] = (BYTE)(i < 64 ? 0xff : 0); xorm[i] = (BYTE)(i % 4 ? 0 : 0xf0); }
    HCURSOR cc = CreateCursor(GetModuleHandleA(NULL), 3, 5, 32, 32, andm, xorm);
    ICONINFO ii = { 0 };
    BOOL gi = GetIconInfo(cc, &ii);
    BITMAP bm = { 0 };
    GetObjectA(ii.hbmMask, sizeof bm, &bm);
    L("createcursor %d info %d icon %d hot %lu %lu mask %d %d color %d", cc != NULL, gi, ii.fIcon, ii.xHotspot, ii.yHotspot, (int)bm.bmWidth, (int)bm.bmHeight, ii.hbmColor != NULL);
    if (ii.hbmMask) DeleteObject(ii.hbmMask);
    if (ii.hbmColor) DeleteObject(ii.hbmColor);
    BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), 16, -16, 1, 32 } };
    void* bits = NULL;
    HBITMAP col = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    for (int i = 0; i < 256; i++) ((DWORD*)bits)[i] = i < 128 ? 0xff0000ffu : 0;
    HBITMAP msk = CreateBitmap(16, 16, 1, 1, NULL);
    ICONINFO mk = { FALSE, 7, 9, msk, col };
    HICON ic = CreateIconIndirect(&mk);
    ICONINFO back = { 0 };
    L("indirect %d info %d hot %lu %lu color %d", ic != NULL, GetIconInfo(ic, &back), back.xHotspot, back.yHotspot, back.hbmColor != NULL);
    BITMAPINFO q = { { sizeof(BITMAPINFOHEADER), 16, -16, 1, 32 } };
    DWORD px[256] = { 0 };
    HDC sdc = GetDC(NULL);
    GetDIBits(sdc, back.hbmColor, 0, 16, px, &q, DIB_RGB_COLORS);
    ReleaseDC(NULL, sdc);
    L("indirect pixels %lx %lx", px[0], px[200]);
    DeleteObject(back.hbmMask);
    DeleteObject(back.hbmColor);
    HDC mdc = CreateCompatibleDC(NULL);
    BITMAPINFO tb = { { sizeof(BITMAPINFOHEADER), 16, -16, 1, 32 } };
    void* tbits = NULL;
    HBITMAP tgt = CreateDIBSection(NULL, &tb, DIB_RGB_COLORS, &tbits, NULL, 0);
    HGDIOBJ old = SelectObject(mdc, tgt);
    for (int i = 0; i < 256; i++) ((DWORD*)tbits)[i] = 0x00102030;
    L("drawiconex %d", DrawIconEx(mdc, 0, 0, ic, 16, 16, 0, NULL, DI_NORMAL));
    GdiFlush();
    L("drawn %lx %lx", ((DWORD*)tbits)[0] & 0xffffff, ((DWORD*)tbits)[200] & 0xffffff);
    SelectObject(mdc, old);
    DeleteObject(tgt);
    DeleteDC(mdc);
    HICON cp = CopyIcon(ic);
    L("copy %d distinct %d", cp != NULL, cp != ic);
    L("destroy %d %d %d", DestroyIcon(cp), DestroyIcon(ic), DestroyCursor(cc));
    SetLastError(0);
    L("destroy again %d err %lu", DestroyIcon(ic), GetLastError());
    L("destroy shared %d", DestroyCursor(beam));
    SetCursor(prev);
    DeleteObject(col);
    DeleteObject(msk);
}

static void test_rawinput(void) {
    UINT n = 0;
    L("devlist count %d", GetRawInputDeviceList(NULL, &n, sizeof(RAWINPUTDEVICELIST)));
    L("devlist has mouse and keyboard %d", n >= 2);
    UINT small = 1;
    RAWINPUTDEVICELIST one[1];
    SetLastError(0);
    L("devlist small %d err %lu grew %d", (int)GetRawInputDeviceList(one, &small, sizeof one[0]), GetLastError(), small == n);
    SetLastError(0);
    L("devlist bad size %d err %lu", (int)GetRawInputDeviceList(NULL, &n, 8), GetLastError());
    static RAWINPUTDEVICELIST l[256];
    if (n > 256) n = 256;
    UINT got = GetRawInputDeviceList(l, &n, sizeof *l);
    int mouse = -1, kbd = -1;
    for (UINT i = 0; i < got; i++) { if (l[i].dwType == RIM_TYPEMOUSE && mouse < 0) mouse = (int)i; if (l[i].dwType == RIM_TYPEKEYBOARD && kbd < 0) kbd = (int)i; }
    L("devlist got all %d kbd %d", got == n, kbd >= 0);
    (void)mouse;
    if (kbd >= 0) {
        int mouse = kbd;
        RID_DEVICE_INFO di = { sizeof di };
        UINT sz = sizeof di;
        L("info first %d type %lu size %d", (int)GetRawInputDeviceInfoA(l[mouse].hDevice, RIDI_DEVICEINFO, &di, &sz), di.dwType, (int)sizeof di);
        UINT need = 0;
        L("name query %d nonzero %d", (int)GetRawInputDeviceInfoW(l[mouse].hDevice, RIDI_DEVICENAME, NULL, &need), need > 4);
        wchar_t nm[512];
        UINT cap = 512;
        UINT r = GetRawInputDeviceInfoW(l[mouse].hDevice, RIDI_DEVICENAME, nm, &cap);
        L("name ret matches %d prefix %d", r == need, nm[0] == '\\' && nm[1] == '\\' && nm[2] == '?');
        UINT tiny = 2;
        SetLastError(0);
        L("name small %d err %lu", (int)GetRawInputDeviceInfoW(l[mouse].hDevice, RIDI_DEVICENAME, nm, &tiny), GetLastError());
        RID_DEVICE_INFO bad = { 5 };
        sz = sizeof bad;
        SetLastError(0);
        L("info bad cbsize %d err %lu", (int)GetRawInputDeviceInfoA(l[mouse].hDevice, RIDI_DEVICEINFO, &bad, &sz), GetLastError());
    }
    if (kbd >= 0) {
        RID_DEVICE_INFO di = { sizeof di };
        UINT sz = sizeof di;
        L("info kbd %d type %lu", (int)GetRawInputDeviceInfoA(l[kbd].hDevice, RIDI_DEVICEINFO, &di, &sz), di.dwType);
    }
    UINT sz = 0;
    SetLastError(0);
    L("info bad handle %d err %lu", (int)GetRawInputDeviceInfoA((HANDLE)0x1234, RIDI_DEVICEINFO, NULL, &sz), GetLastError());

    HWND w = CreateWindowExA(0, "STATIC", "raw", 0, 0, 0, 10, 10, NULL, NULL, NULL, NULL);
    RAWINPUTDEVICE rd[2] = { { 1, 2, 0, w }, { 1, 6, RIDEV_INPUTSINK, NULL } };
    SetLastError(0);
    L("register sink without hwnd %d err %lu", RegisterRawInputDevices(&rd[1], 1, sizeof rd[1]), GetLastError());
    SetLastError(0);
    L("register bad size %d err %lu", RegisterRawInputDevices(rd, 1, 8), GetLastError());
    L("register %d", RegisterRawInputDevices(rd, 1, sizeof rd[0]));
    RAWINPUTDEVICE back[4];
    UINT bn = 4;
    L("registered %d page %d usage %d target %d", (int)GetRegisteredRawInputDevices(back, &bn, sizeof back[0]), back[0].usUsagePage, back[0].usUsage, back[0].hwndTarget == w);
    RAWINPUTDEVICE rm = { 1, 2, RIDEV_REMOVE, w };
    SetLastError(0);
    L("remove with hwnd %d err %lu", RegisterRawInputDevices(&rm, 1, sizeof rm), GetLastError());
    rm.hwndTarget = NULL;
    L("remove %d", RegisterRawInputDevices(&rm, 1, sizeof rm));
    bn = 4;
    L("registered after %d", (int)GetRegisteredRawInputDevices(back, &bn, sizeof back[0]));
    UINT dsz = 0;
    SetLastError(0);
    L("data bad handle %d err %lu", (int)GetRawInputData((HRAWINPUT)0x1234, RID_INPUT, NULL, &dsz, sizeof(RAWINPUTHEADER)), GetLastError());
    SetLastError(0);
    L("data bad header %d err %lu", (int)GetRawInputData((HRAWINPUT)0x1234, RID_INPUT, NULL, &dsz, 8), GetLastError());
    UINT bsz = 0;
    L("buffer empty %d size %u", (int)GetRawInputBuffer(NULL, &bsz, sizeof(RAWINPUTHEADER)), bsz);
    L("sizes header %d mouse %d kbd %d", (int)sizeof(RAWINPUTHEADER), (int)(sizeof(RAWINPUTHEADER) + sizeof(RAWMOUSE)), (int)(sizeof(RAWINPUTHEADER) + sizeof(RAWKEYBOARD)));
    DestroyWindow(w);
}

static int di_count;
static BOOL CALLBACK di_enum_dev(LPCDIDEVICEINSTANCEW i, LPVOID r) { if (GET_DIDEVICE_TYPE(i->dwDevType) == DI8DEVTYPE_KEYBOARD || GET_DIDEVICE_TYPE(i->dwDevType) == DI8DEVTYPE_MOUSE) ++*(int*)r; di_count++; return DIENUM_CONTINUE; }
static int di_axes, di_buttons, di_first_ofs = -1;
static BOOL CALLBACK di_enum_obj(LPCDIDEVICEOBJECTINSTANCEW o, LPVOID r) {
    if (o->dwType & DIDFT_AXIS) di_axes++;
    if (o->dwType & DIDFT_BUTTON) di_buttons++;
    if (di_first_ofs < 0) di_first_ofs = (int)o->dwOfs;
    return DIENUM_CONTINUE;
}
static void test_dinput(void) {
    IDirectInput8W* di = NULL;
    L("create old %lx", (unsigned long)DirectInput8Create(GetModuleHandleA(NULL), 0x700, &IID_IDirectInput8W, (void**)&di, NULL));
    L("create new %lx", (unsigned long)DirectInput8Create(GetModuleHandleA(NULL), 0x900, &IID_IDirectInput8W, (void**)&di, NULL));
    L("create bad iid %lx", (unsigned long)DirectInput8Create(GetModuleHandleA(NULL), 0x800, &GUID_SysMouse, (void**)&di, NULL));
    L("create null hinst %lx", (unsigned long)DirectInput8Create(NULL, 0x800, &IID_IDirectInput8W, (void**)&di, NULL));
    L("create %lx", (unsigned long)DirectInput8Create(GetModuleHandleA(NULL), 0x800, &IID_IDirectInput8W, (void**)&di, NULL));
    if (!di) return;
    int sys = 0;
    di_count = 0;
    L("enum bad class %lx", (unsigned long)IDirectInput8_EnumDevices(di, 99, di_enum_dev, &sys, 0));
    L("enum keyboards %lx found %d", (unsigned long)IDirectInput8_EnumDevices(di, DI8DEVCLASS_KEYBOARD, di_enum_dev, &sys, DIEDFL_ATTACHEDONLY), sys >= 1);
    L("status kbd %lx bogus %lx", (unsigned long)IDirectInput8_GetDeviceStatus(di, &GUID_SysKeyboard), (unsigned long)IDirectInput8_GetDeviceStatus(di, &IID_IDirectInput8W));
    IDirectInputDevice8W* kb = NULL, *bad = (IDirectInputDevice8W*)1;
    L("create bogus %lx out null %d", (unsigned long)IDirectInput8_CreateDevice(di, &IID_IDirectInput8W, &bad, NULL), bad == NULL);
    L("create kbd %lx", (unsigned long)IDirectInput8_CreateDevice(di, &GUID_SysKeyboard, &kb, NULL));
    BYTE keys[256];
    L("state no format %lx", (unsigned long)IDirectInputDevice8_GetDeviceState(kb, 256, keys));
    L("acquire no format %lx", (unsigned long)IDirectInputDevice8_Acquire(kb));
    L("coop bad %lx", (unsigned long)IDirectInputDevice8_SetCooperativeLevel(kb, NULL, DISCL_EXCLUSIVE | DISCL_NONEXCLUSIVE | DISCL_BACKGROUND));
    L("coop kbd excl bg %lx", (unsigned long)IDirectInputDevice8_SetCooperativeLevel(kb, GetDesktopWindow(), DISCL_EXCLUSIVE | DISCL_BACKGROUND));
    L("coop ok %lx", (unsigned long)IDirectInputDevice8_SetCooperativeLevel(kb, NULL, DISCL_NONEXCLUSIVE | DISCL_BACKGROUND));
    L("format kbd %lx", (unsigned long)IDirectInputDevice8_SetDataFormat(kb, &c_dfDIKeyboard));
    DIPROPDWORD pd = { { sizeof pd, sizeof pd.diph, 0, DIPH_DEVICE }, 0 };
    L("get buffer %lx %lu", (unsigned long)IDirectInputDevice8_GetProperty(kb, DIPROP_BUFFERSIZE, &pd.diph), pd.dwData);
    pd.dwData = 32;
    L("set buffer %lx", (unsigned long)IDirectInputDevice8_SetProperty(kb, DIPROP_BUFFERSIZE, &pd.diph));
    DIPROPDWORD badh = { { sizeof badh, 8, 0, DIPH_DEVICE }, 0 };
    L("prop bad header %lx", (unsigned long)IDirectInputDevice8_GetProperty(kb, DIPROP_BUFFERSIZE, &badh.diph));
    HANDLE ev = CreateEventA(NULL, FALSE, FALSE, NULL);
    L("event %lx", (unsigned long)IDirectInputDevice8_SetEventNotification(kb, ev));
    L("acquire %lx again %lx", (unsigned long)IDirectInputDevice8_Acquire(kb), (unsigned long)IDirectInputDevice8_Acquire(kb));
    L("event while acquired %lx", (unsigned long)IDirectInputDevice8_SetEventNotification(kb, NULL));
    L("buffer while acquired %lx", (unsigned long)IDirectInputDevice8_SetProperty(kb, DIPROP_BUFFERSIZE, &pd.diph));
    L("state wrong size %lx", (unsigned long)IDirectInputDevice8_GetDeviceState(kb, 100, keys));
    L("state %lx", (unsigned long)IDirectInputDevice8_GetDeviceState(kb, 256, keys));
    L("poll %lx", (unsigned long)IDirectInputDevice8_Poll(kb));
    DIDEVICEOBJECTDATA od[8];
    DWORD n = 8;
    L("data %lx n %lu", (unsigned long)IDirectInputDevice8_GetDeviceData(kb, sizeof od[0], od, &n, 0), n);
    n = 8;
    L("data bad size %lx", (unsigned long)IDirectInputDevice8_GetDeviceData(kb, 7, od, &n, 0));
    di_axes = di_buttons = 0;
    di_first_ofs = -1;
    L("enum kbd buttons %lx", (unsigned long)IDirectInputDevice8_EnumObjects(kb, di_enum_obj, NULL, DIDFT_BUTTON));
    L("kbd axes %d has keys %d first ofs %d", di_axes, di_buttons > 80, di_first_ofs);
    DIDEVCAPS kc = { sizeof kc };
    L("caps kbd %lx flags %lx type %lx axes %lu", (unsigned long)IDirectInputDevice8_GetCapabilities(kb, &kc), kc.dwFlags, kc.dwDevType, kc.dwAxes);
    DIDEVCAPS badc = { 12 };
    L("caps bad %lx", (unsigned long)IDirectInputDevice8_GetCapabilities(kb, &badc));
    DIDEVICEOBJECTINSTANCEW oi = { sizeof oi };
    L("objinfo esc %lx ofs %lu type %lx", (unsigned long)IDirectInputDevice8_GetObjectInfo(kb, &oi, DIK_ESCAPE, DIPH_BYOFFSET), oi.dwOfs, oi.dwType & 0xff);
    L("objinfo bogus %lx", (unsigned long)IDirectInputDevice8_GetObjectInfo(kb, &oi, 999, DIPH_BYOFFSET));
    DIPROPRANGE rg = { { sizeof rg, sizeof rg.diph, DIK_A, DIPH_BYOFFSET }, 0, 0 };
    L("key range %lx", (unsigned long)IDirectInputDevice8_GetProperty(kb, DIPROP_RANGE, &rg.diph));
    DIDEVICEINSTANCEW dvi = { sizeof dvi };
    L("devinfo %lx type %lx size %d", (unsigned long)IDirectInputDevice8_GetDeviceInfo(kb, &dvi), dvi.dwDevType, (int)sizeof dvi);
    DIEFFECT eff = { sizeof eff };
    LPDIRECTINPUTEFFECT fx = (LPDIRECTINPUTEFFECT)1;
    L("kbd effect %lx out null %d", (unsigned long)IDirectInputDevice8_CreateEffect(kb, &GUID_ConstantForce, &eff, &fx, NULL), fx == NULL);
    L("unacquire %lx again %lx", (unsigned long)IDirectInputDevice8_Unacquire(kb), (unsigned long)IDirectInputDevice8_Unacquire(kb));
    L("poll unacquired %lx", (unsigned long)IDirectInputDevice8_Poll(kb));
    IDirectInputDevice8_Release(kb);
    IDirectInput8_Release(di);
    CloseHandle(ev);
}

static void test_ime(void) {
    HWND w = CreateWindowExW(0, L"STATIC", L"ime", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, NULL, NULL, NULL, NULL);
    HIMC h = ImmGetContext(w);
    L("context %d", h != NULL);
    L("comp len %ld result len %ld cursor %ld", ImmGetCompositionStringW(h, GCS_COMPSTR, NULL, 0), ImmGetCompositionStringW(h, GCS_RESULTSTR, NULL, 0), ImmGetCompositionStringW(h, GCS_CURSORPOS, NULL, 0));
    L("comp attr %ld clause %ld", ImmGetCompositionStringW(h, GCS_COMPATTR, NULL, 0), ImmGetCompositionStringW(h, GCS_COMPCLAUSE, NULL, 0));
    L("comp bogus index %ld", ImmGetCompositionStringW(h, 0x4000, NULL, 0));
    L("comp null himc %ld", ImmGetCompositionStringW(NULL, GCS_COMPSTR, NULL, 0));
    L("comp ansi %ld", ImmGetCompositionStringA(h, GCS_COMPSTR, NULL, 0));
    L("release %d", ImmReleaseContext(w, h));
    HIMC old = ImmAssociateContext(w, NULL);
    L("disassociate old same %d now null %d", old == h, ImmGetContext(w) == NULL);
    L("reassociate returns null %d now same %d", ImmAssociateContext(w, old) == NULL, ImmGetContext(w) == old);
    HIMC nc = ImmCreateContext();
    L("create %d assoc %d get %d", nc != NULL, ImmAssociateContext(w, nc) == old, ImmGetContext(w) == nc);
    ImmAssociateContext(w, old);
    L("destroy %d", ImmDestroyContext(nc));
    L("assoc ex default %d same %d", ImmAssociateContextEx(w, NULL, IACE_DEFAULT), ImmGetContext(w) == old);
    L("open set %d get %d", ImmSetOpenStatus(h, TRUE), ImmGetOpenStatus(h));
    DWORD cm = 99, sm = 99;
    L("conversion %d", ImmGetConversionStatus(h, &cm, &sm));
    COMPOSITIONFORM cf = { CFS_POINT, { 10, 20 } }, cb = { 0 };
    L("compwin set %d get %d pt %ld %ld style %lu", ImmSetCompositionWindow(h, &cf), ImmGetCompositionWindow(h, &cb), cb.ptCurrentPos.x, cb.ptCurrentPos.y, cb.dwStyle);
    CANDIDATEFORM cand = { 0, CFS_CANDIDATEPOS, { 30, 40 } }, cand2 = { 0 };
    L("candwin set %d get %d pt %ld %ld", ImmSetCandidateWindow(h, &cand), ImmGetCandidateWindow(h, 0, &cand2), cand2.ptCurrentPos.x, cand2.ptCurrentPos.y);
    L("candlist %lu", ImmGetCandidateListW(h, 0, NULL, 0));
    L("notify cancel %d", ImmNotifyIME(h, NI_COMPOSITIONSTR, CPS_CANCEL, 0));
    MSG m;
    while (PeekMessageW(&m, w, 0, 0, PM_REMOVE)) {}
    DefWindowProcW(w, WM_IME_CHAR, 'x', 1);
    int got = 0;
    while (PeekMessageW(&m, w, 0, 0, PM_REMOVE)) if (m.message == WM_CHAR && m.wParam == 'x') got = 1;
    L("ime char posts char %d", got);
    ImmReleaseContext(w, h);
    DestroyWindow(w);
}

static void test_npipe(void) {
    const char* nm = "\\\\.\\pipe\\z32test";
    SetLastError(0);
    HANDLE bad = CreateNamedPipeA("\\\\.\\nopipe\\x", PIPE_ACCESS_DUPLEX, 0, 1, 0, 0, 0, NULL);
    L("bad name %d err %lu", bad == INVALID_HANDLE_VALUE, GetLastError());
    SetLastError(0);
    L("readmode msg on byte pipe %d err %lu", CreateNamedPipeA(nm, PIPE_ACCESS_DUPLEX, PIPE_READMODE_MESSAGE, 1, 0, 0, 0, NULL) == INVALID_HANDLE_VALUE, GetLastError());
    HANDLE s = CreateNamedPipeA(nm, PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED, PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT, 1, 4096, 4096, 0, NULL);
    L("server %d", s != INVALID_HANDLE_VALUE);
    SetLastError(0);
    L("first instance again %d err %lu", CreateNamedPipeA(nm, PIPE_ACCESS_DUPLEX | FILE_FLAG_FIRST_PIPE_INSTANCE, PIPE_TYPE_MESSAGE, 1, 0, 0, 0, NULL) == INVALID_HANDLE_VALUE, GetLastError());
    SetLastError(0);
    L("too many instances %d err %lu", CreateNamedPipeA(nm, PIPE_ACCESS_DUPLEX, PIPE_TYPE_MESSAGE, 1, 0, 0, 0, NULL) == INVALID_HANDLE_VALUE, GetLastError());
    OVERLAPPED ov = { 0 };
    ov.hEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
    char buf[64];
    DWORD n = 0;
    SetLastError(0);
    L("read listening %d err %lu", ReadFile(s, buf, sizeof buf, &n, &ov), GetLastError());
    L("wait available %d", WaitNamedPipeA(nm, 100));
    SetLastError(0);
    L("wait missing %d err %lu", WaitNamedPipeA("\\\\.\\pipe\\z32none", 100), GetLastError());
    ResetEvent(ov.hEvent);
    SetLastError(0);
    L("connect pending %d err %lu", ConnectNamedPipe(s, &ov), GetLastError());
    HANDLE cl = CreateFileA(nm, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    L("client %d", cl != INVALID_HANDLE_VALUE);
    L("connect signaled %lu result %d", WaitForSingleObject(ov.hEvent, 1000), GetOverlappedResult(s, &ov, &n, FALSE));
    SetLastError(0);
    L("second client %d err %lu", CreateFileA(nm, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL) == INVALID_HANDLE_VALUE, GetLastError());
    SetLastError(0);
    L("wait busy %d err %lu", WaitNamedPipeA(nm, 50), GetLastError());
    DWORD mode = PIPE_READMODE_MESSAGE;
    L("client msg mode %d", SetNamedPipeHandleState(cl, &mode, NULL, NULL));
    DWORD w1 = 0, w2 = 0;
    L("client writes %d %d %lu %lu", WriteFile(cl, "hello", 5, &w1, NULL), WriteFile(cl, "world!", 6, &w2, NULL), w1, w2);
    ResetEvent(ov.hEvent);
    n = 0;
    SetLastError(0);
    BOOL r = ReadFile(s, buf, 3, &n, &ov);
    DWORD e = GetLastError();
    DWORD on = 0;
    BOOL gr = GetOverlappedResult(s, &ov, &on, TRUE);
    L("partial read %d err %lu ov %d %lu err %lu", r, e, gr, on, GetLastError());
    ResetEvent(ov.hEvent);
    r = ReadFile(s, buf + 3, 10, &n, &ov);
    GetOverlappedResult(s, &ov, &on, TRUE);
    buf[3 + on] = 0;
    L("rest read %d got %lu %s", r, on, buf);
    DWORD rd = 0, av = 0, left = 0;
    char pk[4];
    L("peek %d rd %lu avail %lu left %lu", PeekNamedPipe(s, pk, sizeof pk, &rd, &av, &left), rd, av, left);
    ResetEvent(ov.hEvent);
    ReadFile(s, buf, sizeof buf, &n, &ov);
    GetOverlappedResult(s, &ov, &on, TRUE);
    buf[on] = 0;
    L("second message %lu %s", on, buf);
    DWORD fl = 0, mi = 0;
    GetNamedPipeInfo(s, &fl, NULL, NULL, &mi);
    DWORD cfl = 0;
    GetNamedPipeInfo(cl, &cfl, NULL, NULL, NULL);
    L("info server %lx max %lu client %lx", fl, mi, cfl);
    ResetEvent(ov.hEvent);
    WriteFile(s, "pong", 4, &n, &ov);
    GetOverlappedResult(s, &ov, &on, TRUE);
    n = 0;
    L("client read %d %lu", ReadFile(cl, buf, sizeof buf, &n, NULL), n);
    ResetEvent(ov.hEvent);
    SetLastError(0);
    L("connect connected %d err %lu", ConnectNamedPipe(s, &ov), GetLastError());
    L("disconnect %d", DisconnectNamedPipe(s));
    SetLastError(0);
    L("client read after disconnect %d err %lu", ReadFile(cl, buf, sizeof buf, &n, NULL), GetLastError());
    SetLastError(0);
    L("client write after disconnect %d err %lu", WriteFile(cl, "x", 1, &n, NULL), GetLastError());
    SetLastError(0);
    L("disconnect again %d err %lu", DisconnectNamedPipe(s), GetLastError());
    CloseHandle(cl);
    CloseHandle(s);
    const char* bn = "\\\\.\\pipe\\z32byte";
    HANDLE b = CreateNamedPipeA(bn, PIPE_ACCESS_DUPLEX, PIPE_TYPE_BYTE | PIPE_WAIT, 1, 4096, 4096, 0, NULL);
    HANDLE bc = CreateFileA(bn, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    SetLastError(0);
    L("byte early client %d connect %d err %lu", bc != INVALID_HANDLE_VALUE, ConnectNamedPipe(b, NULL), GetLastError());
    SetLastError(0);
    L("byte msg mode %d err %lu", SetNamedPipeHandleState(bc, &mode, NULL, NULL), GetLastError());
    WriteFile(bc, "abc", 3, &n, NULL);
    WriteFile(bc, "def", 3, &n, NULL);
    n = 0;
    L("byte read %d got %lu", ReadFile(b, buf, 10, &n, NULL), n);
    CloseHandle(bc);
    SetLastError(0);
    L("byte read after close %d err %lu", ReadFile(b, buf, 10, &n, NULL), GetLastError());
    SetLastError(0);
    L("byte connect after close %d err %lu", ConnectNamedPipe(b, NULL), GetLastError());
    L("byte disconnect %d", DisconnectNamedPipe(b));
    CloseHandle(b);
    CloseHandle(ov.hEvent);
}

static int same(const BYTE* a, const BYTE* b, int n) { for (int i = 0; i < n; i++) if (a[i] != b[i]) return 0; return 1; }
static void hexl(const char* tag, const BYTE* b, int n) {
    char s[200];
    int k = 0;
    for (int i = 0; i < n && k < 190; i++) k += wsprintfA(s + k, "%02x", b[i]);
    s[k] = 0;
    L("%s %s", tag, s);
}
static void test_bcrypt(void) {
    BCRYPT_ALG_HANDLE a = NULL;
    L("open aes %lx", (unsigned long)BCryptOpenAlgorithmProvider(&a, BCRYPT_AES_ALGORITHM, NULL, 0));
    L("set gcm %lx", (unsigned long)BCryptSetProperty(a, BCRYPT_CHAINING_MODE, (PUCHAR)BCRYPT_CHAIN_MODE_GCM, sizeof(BCRYPT_CHAIN_MODE_GCM), 0));
    BCRYPT_AUTH_TAG_LENGTHS_STRUCT tl = { 0 };
    ULONG got = 0;
    L("tag lengths %lx %lu %lu %lu", (unsigned long)BCryptGetProperty(a, BCRYPT_AUTH_TAG_LENGTH, (PUCHAR)&tl, sizeof tl, &got, 0), tl.dwMinLength, tl.dwMaxLength, tl.dwIncrement);
    BYTE key[16], nonce[12], aad[20], pt[37], ct[64], tag[16], back[64];
    for (int i = 0; i < 16; i++) key[i] = (BYTE)(i * 7 + 1);
    for (int i = 0; i < 12; i++) nonce[i] = (BYTE)(0xa0 + i);
    for (int i = 0; i < 20; i++) aad[i] = (BYTE)(i ^ 0x5a);
    for (int i = 0; i < 37; i++) pt[i] = (BYTE)(i * 3);
    BCRYPT_KEY_HANDLE k = NULL;
    L("key %lx", (unsigned long)BCryptGenerateSymmetricKey(a, &k, NULL, 0, key, 16, 0));
    BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO ai;
    BCRYPT_INIT_AUTH_MODE_INFO(ai);
    ai.pbNonce = nonce; ai.cbNonce = 12; ai.pbAuthData = aad; ai.cbAuthData = 20; ai.pbTag = tag; ai.cbTag = 16;
    L("info size %d", (int)sizeof ai);
    ULONG n = 0;
    L("gcm encrypt %lx n %lu", (unsigned long)BCryptEncrypt(k, pt, 37, &ai, NULL, 0, ct, sizeof ct, &n, 0), n);
    hexl("gcm ct", ct, 37);
    hexl("gcm tag", tag, 16);
    L("gcm decrypt %lx n %lu", (unsigned long)BCryptDecrypt(k, ct, 37, &ai, NULL, 0, back, sizeof back, &n, 0), n);
    L("gcm roundtrip %d", same(back, pt, 37));
    tag[0] ^= 1;
    L("gcm bad tag %lx", (unsigned long)BCryptDecrypt(k, ct, 37, &ai, NULL, 0, back, sizeof back, &n, 0));
    ai.cbNonce = 8;
    L("gcm bad nonce %lx", (unsigned long)BCryptEncrypt(k, pt, 37, &ai, NULL, 0, ct, sizeof ct, &n, 0));
    BCryptDestroyKey(k);
    BCryptSetProperty(a, BCRYPT_CHAINING_MODE, (PUCHAR)BCRYPT_CHAIN_MODE_CFB, sizeof(BCRYPT_CHAIN_MODE_CFB), 0);
    BCryptGenerateSymmetricKey(a, &k, NULL, 0, key, 16, 0);
    BYTE iv[16], iv2[16];
    for (int i = 0; i < 16; i++) iv[i] = iv2[i] = (BYTE)(0x30 + i);
    L("cfb encrypt %lx n %lu", (unsigned long)BCryptEncrypt(k, pt, 32, NULL, iv, 16, ct, sizeof ct, &n, 0), n);
    hexl("cfb ct", ct, 32);
    L("cfb decrypt %lx", (unsigned long)BCryptDecrypt(k, ct, 32, NULL, iv2, 16, back, sizeof back, &n, 0));
    L("cfb roundtrip %d", same(back, pt, 32));
    BCryptDestroyKey(k);
    BCryptCloseAlgorithmProvider(a, 0);
}

int main(void) {
    lg = CreateFileA("z32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    L("== x3daudio");
    test_x3daudio();
    L("== xaudio2");
    test_xaudio();
    L("== xinput");
    test_xinput();
    L("== winsock");
    test_net();
    L("== shell");
    test_shell_ui();
    L("== clipboard");
    test_clipboard();
    L("== cursor");
    test_cursor();
    L("== rawinput");
    test_rawinput();
    L("== dinput");
    test_dinput();
    L("== ime");
    test_ime();
    L("== npipe");
    test_npipe();
    L("== bcrypt");
    test_bcrypt();
    L("== done");
    CloseHandle(lg);
    return 0;
}
