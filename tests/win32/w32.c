#define COBJMACROS
#include <windows.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <audiopolicy.h>
#include <functiondiscoverykeys_devpkey.h>
#include <stdarg.h>

#ifdef _MSC_VER
DEFINE_GUID(CLSID_MMDeviceEnumerator, 0xbcde0395, 0xe52f, 0x467c, 0x8e, 0x3d, 0xc4, 0x57, 0x92, 0x91, 0x69, 0x2e);
DEFINE_GUID(IID_IMMDeviceEnumerator, 0xa95664d2, 0x9614, 0x4f35, 0xa7, 0x46, 0xde, 0x8d, 0xb6, 0x36, 0x17, 0xe6);
DEFINE_GUID(IID_IMMDevice, 0xd666063f, 0x1587, 0x4e43, 0x81, 0xf1, 0xb9, 0x48, 0xe8, 0x07, 0x36, 0x3f);
DEFINE_GUID(IID_IAudioClient, 0x1cb9ad4c, 0xdbfa, 0x4c32, 0xb1, 0x78, 0xc2, 0xf5, 0x68, 0xa7, 0x03, 0xb2);
DEFINE_GUID(IID_IAudioRenderClient, 0xf294acfc, 0x3146, 0x4483, 0xa7, 0xbf, 0xad, 0xdc, 0xa7, 0xc2, 0x60, 0xe2);
DEFINE_GUID(IID_IAudioClock, 0xcd63314f, 0x3fba, 0x4a1b, 0x81, 0x2c, 0xef, 0x96, 0x35, 0x87, 0x28, 0xe7);
DEFINE_GUID(IID_ISimpleAudioVolume, 0x87ce5498, 0x68d6, 0x44e5, 0x92, 0x15, 0x6d, 0xa4, 0x7e, 0xf8, 0x83, 0xd8);
DEFINE_GUID(IID_IAudioStreamVolume, 0x93014887, 0x242d, 0x4068, 0x8a, 0x15, 0xcf, 0x5e, 0x93, 0xb9, 0x0f, 0xe3);
DEFINE_GUID(IID_IAudioSessionControl, 0xf4b1a599, 0x7266, 0x4319, 0xa8, 0xca, 0xe7, 0x0a, 0xcb, 0x11, 0xe8, 0xcd);
#endif

#ifdef __MINGW32__
void* memset(void* d, int v, size_t n) { volatile unsigned char* p = d; while (n--) *p++ = (unsigned char)v; return d; }
void* memcpy(void* d, const void* s, size_t n) { volatile unsigned char* p = d; const unsigned char* q = s; while (n--) *p++ = *q++; return d; }
void __main(void) {}
int main(void);
void mainCRTStartup(void) { ExitProcess((UINT)main()); }
int _fltused;
#endif

static HANDLE lg;
static void L(const char* fmt, ...) {
    char b[512];
    va_list ap;
    va_start(ap, fmt);
    int n = wvsprintfA(b, fmt, ap);
    va_end(ap);
    b[n++] = '\n';
    DWORD w;
    WriteFile(lg, b, (DWORD)n, &w, NULL);
}
static unsigned long H(HRESULT h) { return (unsigned long)h; }

static int streams(IMMDevice* d) {
    IAudioClient* c = NULL;
    WAVEFORMATEX* m = NULL;
    REFERENCE_TIME lat = 0;
    int ok = IMMDevice_Activate(d, &IID_IAudioClient, CLSCTX_ALL, NULL, (void**)&c) == S_OK && IAudioClient_GetMixFormat(c, &m) == S_OK &&
             IAudioClient_Initialize(c, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK, 0, 0, m, NULL) == S_OK &&
             IAudioClient_GetStreamLatency(c, &lat) == S_OK && IAudioClient_SetEventHandle(c, CreateEventA(NULL, FALSE, FALSE, NULL)) == S_OK;
    if (m) CoTaskMemFree(m);
    if (c) IAudioClient_Release(c);
    return ok;
}
static IMMDevice* usable(IMMDeviceEnumerator* en, IMMDevice* def) {
    if (streams(def)) return def;
    IMMDeviceCollection* col = NULL;
    IMMDeviceEnumerator_EnumAudioEndpoints(en, eRender, DEVICE_STATE_ACTIVE, &col);
    UINT n = 0;
    IMMDeviceCollection_GetCount(col, &n);
    for (UINT i = 0; i < n; i++) {
        IMMDevice* d = NULL;
        IMMDeviceCollection_Item(col, i, &d);
        if (streams(d)) { IMMDeviceCollection_Release(col); return d; }
        IMMDevice_Release(d);
    }
    IMMDeviceCollection_Release(col);
    return def;
}

static void timer_client(IMMDevice* dev, const WAVEFORMATEX* mix) {
    IAudioClient* ac = NULL;
    L("timer activate %lx", H(IMMDevice_Activate(dev, &IID_IAudioClient, CLSCTX_ALL, NULL, (void**)&ac)));
    L("timer init %lx", H(IAudioClient_Initialize(ac, AUDCLNT_SHAREMODE_SHARED, 0, 1000000, 0, mix, NULL)));
    UINT32 frames = 0;
    IAudioClient_GetBufferSize(ac, &frames);
    L("timer buffer is 100ms %d", frames >= mix->nSamplesPerSec / 10 && frames <= mix->nSamplesPerSec / 10 + mix->nSamplesPerSec / 100);
    L("set event without flag %lx", H(IAudioClient_SetEventHandle(ac, CreateEventA(NULL, FALSE, FALSE, NULL))));
    L("init again %lx", H(IAudioClient_Initialize(ac, AUDCLNT_SHAREMODE_SHARED, 0, 1000000, 0, mix, NULL)));
    REFERENCE_TIME lat = 0;
    L("latency after second init %lx", H(IAudioClient_GetStreamLatency(ac, &lat)));
    IAudioClient_Release(ac);
}

static void convert_client(IMMDevice* dev) {
    IAudioClient* ac = NULL;
    IMMDevice_Activate(dev, &IID_IAudioClient, CLSCTX_ALL, NULL, (void**)&ac);
    WAVEFORMATEX f = { WAVE_FORMAT_PCM, 2, 44100, 44100 * 4, 4, 16, 0 };
    WAVEFORMATEX* closest = NULL;
    HRESULT h = IAudioClient_IsFormatSupported(ac, AUDCLNT_SHAREMODE_SHARED, &f, &closest);
    L("pcm16 44k supported %d closest %d", h == S_OK, closest != NULL);
    if (closest) CoTaskMemFree(closest);
    L("pcm16 44k exclusive query %lx", H(IAudioClient_IsFormatSupported(ac, AUDCLNT_SHAREMODE_EXCLUSIVE, &f, NULL)));
    L("pcm16 44k autoconvert init %lx", H(IAudioClient_Initialize(ac, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 500000, 0, &f, NULL)));
    UINT32 frames = 0;
    IAudioClient_GetBufferSize(ac, &frames);
    L("autoconvert buffer is 50ms of 44.1k %d", frames >= 2205 && frames <= 2205 + 441);
    IAudioRenderClient* rc = NULL;
    IAudioClient_GetService(ac, &IID_IAudioRenderClient, (void**)&rc);
    BYTE* p = NULL;
    L("autoconvert get buffer %lx", H(IAudioRenderClient_GetBuffer(rc, 441, &p)));
    for (int i = 0; i < 441 * 2; i++) ((short*)p)[i] = 0;
    L("autoconvert release %lx", H(IAudioRenderClient_ReleaseBuffer(rc, 441, 0)));
    UINT32 pad = 0;
    IAudioClient_GetCurrentPadding(ac, &pad);
    L("autoconvert padding %d", pad);
    IAudioRenderClient_Release(rc);
    IAudioClient_Release(ac);
}

int main(void) {
    lg = CreateFileA("w32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    L("== enumerate");
    L("coinit %lx", H(CoInitializeEx(NULL, COINIT_MULTITHREADED)));
    IMMDeviceEnumerator* en = NULL;
    L("enumerator %lx", H(CoCreateInstance(&CLSID_MMDeviceEnumerator, NULL, CLSCTX_ALL, &IID_IMMDeviceEnumerator, (void**)&en)));
    IMMDeviceCollection* col = NULL;
    L("enum render %lx", H(IMMDeviceEnumerator_EnumAudioEndpoints(en, eRender, DEVICE_STATE_ACTIVE, &col)));
    UINT n = 0;
    IMMDeviceCollection_GetCount(col, &n);
    L("render devices >= 1 %d", n >= 1);
    IMMDevice* first = NULL;
    L("item 0 %lx", H(IMMDeviceCollection_Item(col, 0, &first)));
    L("item out of range %lx", H(IMMDeviceCollection_Item(col, n, &first)));
    IMMDeviceCollection_Release(col);
    IMMDevice* dev = NULL;
    L("default render %lx", H(IMMDeviceEnumerator_GetDefaultAudioEndpoint(en, eRender, eConsole, &dev)));
    L("bad flow %lx", H(IMMDeviceEnumerator_GetDefaultAudioEndpoint(en, 7, eConsole, &first)));
    DWORD st = 0;
    IMMDevice_GetState(dev, &st);
    L("state active %d", st == DEVICE_STATE_ACTIVE);
    LPWSTR id = NULL;
    L("get id %lx", H(IMMDevice_GetId(dev, &id)));
    L("id nonempty %d", id && id[0]);
    IMMDevice* again = NULL;
    L("get device by id %lx", H(IMMDeviceEnumerator_GetDevice(en, id, &again)));
    if (again) IMMDevice_Release(again);
    CoTaskMemFree(id);
    IPropertyStore* ps = NULL;
    L("open props %lx", H(IMMDevice_OpenPropertyStore(dev, STGM_READ, &ps)));
    PROPVARIANT v;
    PropVariantInit(&v);
    L("friendly name %lx", H(IPropertyStore_GetValue(ps, &PKEY_Device_FriendlyName, &v)));
    L("name is string %d nonempty %d", v.vt == VT_LPWSTR, v.vt == VT_LPWSTR && v.pwszVal[0]);
    PropVariantClear(&v);
    IPropertyStore_Release(ps);

    dev = usable(en, dev);
    L("== format");
    IAudioClient* ac = NULL;
    L("activate %lx", H(IMMDevice_Activate(dev, &IID_IAudioClient, CLSCTX_ALL, NULL, (void**)&ac)));
    IUnknown* bogus = NULL;
    L("activate bad iid %lx", H(IMMDevice_Activate(dev, &IID_IMMDevice, CLSCTX_ALL, NULL, (void**)&bogus)));
    WAVEFORMATEX* mix = NULL;
    L("mix format %lx", H(IAudioClient_GetMixFormat(ac, &mix)));
    WAVEFORMATEXTENSIBLE* mx = (WAVEFORMATEXTENSIBLE*)mix;
    L("tag %x bits %d cb %d", mix->wFormatTag, mix->wBitsPerSample, mix->cbSize);
    L("float %d", mx->SubFormat.Data1 == 3 && mx->SubFormat.Data2 == 0 && mx->SubFormat.Data4[0] == 0x80);
    L("channels >= 2 %d rate >= 44100 %d", mix->nChannels >= 2, mix->nSamplesPerSec >= 44100);
    L("block align %d avg %d", mix->nBlockAlign == mix->nChannels * 4, mix->nAvgBytesPerSec == mix->nSamplesPerSec * mix->nBlockAlign);
    L("valid bits %d", mx->Samples.wValidBitsPerSample);
    REFERENCE_TIME def = 0, mn = 0;
    L("period %lx", H(IAudioClient_GetDevicePeriod(ac, &def, &mn)));
    L("default period %d min <= default %d", (int)def, mn > 0 && mn <= def);
    WAVEFORMATEX* closest = NULL;
    L("mix supported %lx", H(IAudioClient_IsFormatSupported(ac, AUDCLNT_SHAREMODE_SHARED, mix, &closest)));
    L("not initialized padding %lx", H(IAudioClient_GetCurrentPadding(ac, (UINT32*)&st)));
    L("not initialized start %lx", H(IAudioClient_Start(ac)));

    L("== stream");
    HANDLE ev = CreateEventA(NULL, FALSE, FALSE, NULL);
    L("init event %lx", H(IAudioClient_Initialize(ac, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK, 0, 0, mix, NULL)));
    UINT32 frames = 0;
    L("buffer size %lx", H(IAudioClient_GetBufferSize(ac, &frames)));
    UINT32 period_frames = (UINT32)(mix->nSamplesPerSec * def / 10000000);
    L("buffer holds a period %d", frames >= period_frames && frames <= period_frames * 4);
    REFERENCE_TIME lat = 0;
    L("latency %lx", H(IAudioClient_GetStreamLatency(ac, &lat)));
    L("start without event %lx", H(IAudioClient_Start(ac)));
    L("set event %lx", H(IAudioClient_SetEventHandle(ac, ev)));
    IAudioRenderClient* rc = NULL;
    L("render client %lx", H(IAudioClient_GetService(ac, &IID_IAudioRenderClient, (void**)&rc)));
    IAudioClock* clk = NULL;
    L("clock %lx", H(IAudioClient_GetService(ac, &IID_IAudioClock, (void**)&clk)));
    ISimpleAudioVolume* vol = NULL;
    L("volume %lx", H(IAudioClient_GetService(ac, &IID_ISimpleAudioVolume, (void**)&vol)));
    IAudioStreamVolume* svol = NULL;
    L("stream volume %lx", H(IAudioClient_GetService(ac, &IID_IAudioStreamVolume, (void**)&svol)));
    IAudioSessionControl* sess = NULL;
    L("session control %lx", H(IAudioClient_GetService(ac, &IID_IAudioSessionControl, (void**)&sess)));
    IUnknown* none = NULL;
    L("bad service %lx", H(IAudioClient_GetService(ac, &IID_IMMDevice, (void**)&none)));
    UINT32 pad = 1;
    IAudioClient_GetCurrentPadding(ac, &pad);
    L("initial padding %d", pad);
    BYTE* p = NULL;
    L("buffer too large %lx", H(IAudioRenderClient_GetBuffer(rc, frames + 1, &p)));
    L("get full buffer %lx", H(IAudioRenderClient_GetBuffer(rc, frames, &p)));
    L("release silent %lx", H(IAudioRenderClient_ReleaseBuffer(rc, frames, AUDCLNT_BUFFERFLAGS_SILENT)));
    IAudioClient_GetCurrentPadding(ac, &pad);
    L("padding full %d", pad == frames);
    L("get when full %lx", H(IAudioRenderClient_GetBuffer(rc, 1, &p)));
    L("release without get %lx", H(IAudioRenderClient_ReleaseBuffer(rc, 1, 0)));
    UINT64 freq = 0, pos0 = 0, pos1 = 0, qpc = 0;
    L("clock freq %lx positive %d", H(IAudioClock_GetFrequency(clk, &freq)), freq > 0);
    IAudioClock_GetPosition(clk, &pos0, &qpc);
    L("position before start %d", (int)pos0);
    L("start %lx", H(IAudioClient_Start(ac)));
    L("start again %lx", H(IAudioClient_Start(ac)));
    DWORD t0 = GetTickCount();
    int events = 0, timeouts = 0;
    UINT64 written = 0;
    for (int i = 0; i < 100; i++) {
        if (WaitForSingleObject(ev, 2000) != WAIT_OBJECT_0) { timeouts++; break; }
        events++;
        IAudioClient_GetCurrentPadding(ac, &pad);
        UINT32 avail = frames - pad;
        if (!avail) continue;
        if (IAudioRenderClient_GetBuffer(rc, avail, &p) == S_OK) {
            for (UINT32 k = 0; k < avail * mix->nChannels; k++) ((float*)p)[k] = 0.0f;
            IAudioRenderClient_ReleaseBuffer(rc, avail, 0);
            written += avail;
        }
    }
    DWORD ms = GetTickCount() - t0;
    L("events %d timeouts %d", events, timeouts);
    L("events paced near the period %d", ms >= (DWORD)(def / 10000) * 60 && ms <= (DWORD)(def / 10000) * 200);
    L("wrote about the elapsed time %d", written >= (UINT64)mix->nSamplesPerSec * ms / 1000 * 7 / 10 && written <= (UINT64)mix->nSamplesPerSec * ms / 1000 * 13 / 10 + frames);
    IAudioClock_GetPosition(clk, &pos1, &qpc);
    UINT64 played_ms = (pos1 - pos0) * 1000 / freq;
    L("clock advanced with playback %d", played_ms >= ms * 7 / 10 && played_ms <= ms * 13 / 10);
    L("stop %lx", H(IAudioClient_Stop(ac)));
    L("stop again %lx", H(IAudioClient_Stop(ac)));
    IAudioClock_GetPosition(clk, &pos0, &qpc);
    Sleep(50);
    IAudioClock_GetPosition(clk, &pos1, &qpc);
    L("clock holds while stopped %d", pos0 == pos1);
    L("reset %lx", H(IAudioClient_Reset(ac)));
    IAudioClient_GetCurrentPadding(ac, &pad);
    L("padding after reset %d", pad);
    IAudioClock_GetPosition(clk, &pos0, &qpc);
    L("position after reset %d", (int)pos0);

    L("== volume");
    float fv = 0;
    L("set master %lx", H(ISimpleAudioVolume_SetMasterVolume(vol, 0.5f, NULL)));
    ISimpleAudioVolume_GetMasterVolume(vol, &fv);
    L("master %d", (int)(fv * 100 + 0.5f));
    L("master out of range %lx", H(ISimpleAudioVolume_SetMasterVolume(vol, 1.5f, NULL)));
    BOOL mute = 0;
    ISimpleAudioVolume_SetMute(vol, TRUE, NULL);
    ISimpleAudioVolume_GetMute(vol, &mute);
    L("mute %d", mute);
    ISimpleAudioVolume_SetMute(vol, FALSE, NULL);
    ISimpleAudioVolume_SetMasterVolume(vol, 1.0f, NULL);
    UINT32 nch = 0;
    IAudioStreamVolume_GetChannelCount(svol, &nch);
    L("stream channels match %d", nch == mix->nChannels);
    L("set channel %lx", H(IAudioStreamVolume_SetChannelVolume(svol, 1, 0.25f)));
    IAudioStreamVolume_GetChannelVolume(svol, 1, &fv);
    L("channel 1 %d", (int)(fv * 100 + 0.5f));
    L("channel out of range %lx", H(IAudioStreamVolume_SetChannelVolume(svol, nch, 0.5f)));
    AudioSessionState ss = 7;
    L("session state %lx %d", H(IAudioSessionControl_GetState(sess, &ss)), ss);

    L("== other clients");
    timer_client(dev, mix);
    convert_client(dev);

    IAudioSessionControl_Release(sess);
    IAudioStreamVolume_Release(svol);
    ISimpleAudioVolume_Release(vol);
    IAudioClock_Release(clk);
    IAudioRenderClient_Release(rc);
    IAudioClient_Release(ac);
    CoTaskMemFree(mix);
    IMMDevice_Release(dev);
    IMMDeviceEnumerator_Release(en);
    CoUninitialize();
    L("== done");
    CloseHandle(lg);
    return 0;
}
