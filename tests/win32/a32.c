#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <mmsystem.h>
#include <xinput.h>
#include <dxgi.h>
#include <xaudio2.h>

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

static volatile LONG mm_ticks;
static void CALLBACK mm_cb(UINT id, UINT msg, DWORD_PTR user, DWORD_PTR a, DWORD_PTR b) { InterlockedIncrement(&mm_ticks); }

static void test_winmm(void) {
    TIMECAPS tc;
    L("devcaps %u min %u", timeGetDevCaps(&tc, sizeof tc), tc.wPeriodMin);
    L("begin period %u", timeBeginPeriod(1));
    DWORD t0 = timeGetTime();
    Sleep(50);
    DWORD dt = timeGetTime() - t0;
    L("timegettime advances %d", dt >= 40 && dt < 500);
    L("end period %u", timeEndPeriod(1));
    L("end period unbalanced %u", timeEndPeriod(1));
    MMTIME mt = { TIME_MS };
    L("systemtime %u type %u", timeGetSystemTime(&mt, sizeof mt), mt.wType);
    UINT id = timeSetEvent(10, 1, mm_cb, 0, TIME_PERIODIC | TIME_CALLBACK_FUNCTION);
    L("set event %d", id != 0);
    Sleep(200);
    L("kill event %u", timeKillEvent(id));
    LONG n = mm_ticks;
    L("periodic ticks %d", n >= 5 && n <= 40);
    Sleep(50);
    L("stopped %d", mm_ticks == n);
    L("kill bogus %u", timeKillEvent(12345));
    L("wave devs %d", waveOutGetNumDevs() >= 1);
    WAVEOUTCAPSA wc;
    L("wave caps %u channels %u", waveOutGetDevCapsA(0, &wc, sizeof wc), wc.wChannels);
    WAVEFORMATEX wf = { WAVE_FORMAT_PCM, 2, 44100, 44100 * 4, 4, 16, 0 };
    HWAVEOUT wo;
    L("wave query %u", waveOutOpen(NULL, WAVE_MAPPER, &wf, 0, 0, WAVE_FORMAT_QUERY));
    HANDLE ev = CreateEventA(NULL, FALSE, FALSE, NULL);
    L("wave open %u", waveOutOpen(&wo, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT));
    static short pcm[4410 * 2];
    WAVEHDR wh = { (LPSTR)pcm, sizeof pcm };
    L("prepare %u flags %lx", waveOutPrepareHeader(wo, &wh, sizeof wh), wh.dwFlags & WHDR_PREPARED);
    L("write %u", waveOutWrite(wo, &wh, sizeof wh));
    DWORD t1 = GetTickCount();
    while (!(wh.dwFlags & WHDR_DONE) && GetTickCount() - t1 < 3000) WaitForSingleObject(ev, 100);
    L("done %d", (wh.dwFlags & WHDR_DONE) != 0);
    L("unprepare %u", waveOutUnprepareHeader(wo, &wh, sizeof wh));
    L("reset %u close %u", waveOutReset(wo), waveOutClose(wo));
    CloseHandle(ev);
    L("joy devs ok %d", joyGetNumDevs() >= 0);
    JOYINFOEX ji = { sizeof ji, JOY_RETURNALL };
    MMRESULT jr = joyGetPosEx(15, &ji);
    L("joy 15 %d", jr == JOYERR_UNPLUGGED || jr == JOYERR_PARMS);
}

static void test_xinput(void) {
    XINPUT_STATE st;
    DWORD r = XInputGetState(0, &st);
    L("getstate 0 valid %d", r == ERROR_SUCCESS || r == ERROR_DEVICE_NOT_CONNECTED);
    L("getstate 4 %lu", XInputGetState(4, &st));
    XINPUT_CAPABILITIES cap;
    r = XInputGetCapabilities(0, XINPUT_FLAG_GAMEPAD, &cap);
    L("caps 0 valid %d", r == ERROR_SUCCESS || r == ERROR_DEVICE_NOT_CONNECTED);
    if (r == ERROR_SUCCESS) L("caps type %u", cap.Type);
    else L("caps type %u", XINPUT_DEVTYPE_GAMEPAD);
    XINPUT_VIBRATION v = { 0, 0 };
    r = XInputSetState(0, &v);
    L("setstate valid %d", r == ERROR_SUCCESS || r == ERROR_DEVICE_NOT_CONNECTED);
    L("setstate 9 %lu", XInputSetState(9, &v));
    XINPUT_BATTERY_INFORMATION bi;
    r = XInputGetBatteryInformation(0, BATTERY_DEVTYPE_GAMEPAD, &bi);
    L("battery valid %d", r == ERROR_SUCCESS || r == ERROR_DEVICE_NOT_CONNECTED);
    XINPUT_KEYSTROKE ks;
    r = XInputGetKeystroke(0, 0, &ks);
    L("keystroke valid %d", r == ERROR_EMPTY || r == ERROR_DEVICE_NOT_CONNECTED || r == ERROR_SUCCESS);
    XInputEnable(TRUE);
    L("enable ok 1");
}

static void test_dxgi(void) {
    IDXGIFactory1* f = NULL;
    L("factory %lx", (unsigned long)CreateDXGIFactory1(&IID_IDXGIFactory1, (void**)&f));
    if (!f) return;
    IDXGIAdapter1* a = NULL;
    L("adapter 0 %lx", (unsigned long)IDXGIFactory1_EnumAdapters1(f, 0, &a));
    int na = 1;
    IDXGIAdapter1* t;
    while (IDXGIFactory1_EnumAdapters1(f, na, &t) == S_OK) { IDXGIAdapter1_Release(t); na++; }
    L("adapters end %lx count ok %d", (unsigned long)IDXGIFactory1_EnumAdapters1(f, na, &t), na >= 1);
    DXGI_ADAPTER_DESC1 d;
    IDXGIAdapter1_GetDesc1(a, &d);
    L("desc vram nonzero %d luid set %d", d.DedicatedVideoMemory > 0 || d.SharedSystemMemory > 0, d.AdapterLuid.LowPart != 0 || d.AdapterLuid.HighPart != 0);
    IDXGIOutput* o = NULL;
    L("output 0 %lx", (unsigned long)IDXGIAdapter1_EnumOutputs(a, 0, &o));
    if (o) {
        DXGI_OUTPUT_DESC od;
        IDXGIOutput_GetDesc(o, &od);
        L("output attached %d sane %d", od.AttachedToDesktop, od.DesktopCoordinates.right > od.DesktopCoordinates.left);
        UINT n = 0;
        L("modes %lx some %d", (unsigned long)IDXGIOutput_GetDisplayModeList(o, DXGI_FORMAT_R8G8B8A8_UNORM, 0, &n, NULL), n > 0);
        DXGI_MODE_DESC* m = HeapAlloc(GetProcessHeap(), 0, sizeof *m * (n ? n : 1));
        UINT n2 = n;
        L("modes fill %lx same %d", (unsigned long)IDXGIOutput_GetDisplayModeList(o, DXGI_FORMAT_R8G8B8A8_UNORM, 0, &n2, m), n2 == n);
        int sorted = 1;
        for (UINT i = 1; i < n2; i++) if (m[i].Width < m[i - 1].Width) sorted = 0;
        L("modes ascending %d", sorted);
        UINT small = 1;
        L("modes small %lx", (unsigned long)IDXGIOutput_GetDisplayModeList(o, DXGI_FORMAT_R8G8B8A8_UNORM, 0, &small, m));
        DXGI_MODE_DESC want = { 1280, 720, { 60, 1 }, DXGI_FORMAT_R8G8B8A8_UNORM }, got;
        L("closest %lx", (unsigned long)IDXGIOutput_FindClosestMatchingMode(o, &want, &got, NULL));
        HeapFree(GetProcessHeap(), 0, m);
        IDXGIOutput_Release(o);
    }
    IDXGIAdapter1_Release(a);
    IDXGIFactory1_Release(f);
}

static void test_xaudio(void) {
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
    IXAudio2* x = NULL;
    L("xaudio2 create %lx", (unsigned long)XAudio2Create(&x, 0, XAUDIO2_DEFAULT_PROCESSOR));
    if (!x) return;
    IXAudio2MasteringVoice* mv = NULL;
    L("mastering %lx", (unsigned long)IXAudio2_CreateMasteringVoice(x, &mv, 2, 48000, 0, NULL, NULL, AudioCategory_GameEffects));
    WAVEFORMATEX wf = { WAVE_FORMAT_PCM, 1, 48000, 96000, 2, 16, 0 };
    IXAudio2SourceVoice* sv = NULL;
    L("source %lx", (unsigned long)IXAudio2_CreateSourceVoice(x, &sv, &wf, 0, 2.0f, NULL, NULL, NULL));
    static short pcm[4800];
    XAUDIO2_BUFFER b = { XAUDIO2_END_OF_STREAM, sizeof pcm, (const BYTE*)pcm };
    L("submit %lx", (unsigned long)IXAudio2SourceVoice_SubmitSourceBuffer(sv, &b, NULL));
    XAUDIO2_VOICE_STATE vs;
    IXAudio2SourceVoice_GetState(sv, &vs, 0);
    L("queued %u", vs.BuffersQueued);
    L("start %lx", (unsigned long)IXAudio2SourceVoice_Start(sv, 0, XAUDIO2_COMMIT_NOW));
    DWORD t0 = GetTickCount();
    do { Sleep(10); IXAudio2SourceVoice_GetState(sv, &vs, 0); } while (vs.BuffersQueued && GetTickCount() - t0 < 3000);
    L("played all %d samples %d", vs.BuffersQueued == 0, vs.SamplesPlayed >= 4800);
    L("volume set %lx", (unsigned long)IXAudio2SourceVoice_SetVolume(sv, 0.5f, XAUDIO2_COMMIT_NOW));
    float vol = 0;
    IXAudio2SourceVoice_GetVolume(sv, &vol);
    L("volume get %d", (int)(vol * 100));
    L("freq ratio %lx", (unsigned long)IXAudio2SourceVoice_SetFrequencyRatio(sv, 1.5f, XAUDIO2_COMMIT_NOW));
    float fr = 0;
    IXAudio2SourceVoice_GetFrequencyRatio(sv, &fr);
    L("freq get %d", (int)(fr * 100));
    IXAudio2SourceVoice_DestroyVoice(sv);
    IXAudio2MasteringVoice_DestroyVoice(mv);
    IXAudio2_Release(x);
    CoUninitialize();
}

int main(void) {
    lg = CreateFileA("a32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    L("== winmm");
    test_winmm();
    L("== xinput");
    test_xinput();
    L("== dxgi");
    test_dxgi();
    L("== xaudio2");
    test_xaudio();
    L("== done");
    CloseHandle(lg);
    return 0;
}
