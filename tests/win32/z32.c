/* ref/z32.log is documented-not-recorded: expected values follow the Win32 documentation and must be re-recorded on Windows with ref.sh. */
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <xaudio2.h>
#include <x3daudio.h>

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

int main(void) {
    lg = CreateFileA("z32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    L("== x3daudio");
    test_x3daudio();
    L("== done");
    CloseHandle(lg);
    return 0;
}
