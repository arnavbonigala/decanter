#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <cfgmgr32.h>
#include <stdarg.h>

#ifdef __MINGW32__
void* memset(void* d, int v, size_t n) { volatile unsigned char* p = d; while (n--) *p++ = (unsigned char)v; return d; }
void* memcpy(void* d, const void* s, size_t n) { volatile unsigned char* p = d; const unsigned char* q = s; while (n--) *p++ = *q++; return d; }
int memcmp(const void* a, const void* b, size_t n) { const unsigned char *p = a, *q = b; for (; n; n--, p++, q++) if (*p != *q) return *p - *q; return 0; }
void __main(void) {}
int main(void);
void mainCRTStartup(void) { ExitProcess((UINT)main()); }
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
static DWORD E(void) { return GetLastError(); }

int main(void) {
    lg = CreateFileA("h32.log", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);
    L("== guids");
    GUID g;
    HidD_GetHidGuid(&g);
    L("hid guid %08lx-%04x-%04x-%02x%02x", g.Data1, g.Data2, g.Data3, g.Data4[0], g.Data4[1]);

    L("== enumerate");
    HDEVINFO set = SetupDiGetClassDevsW(&g, NULL, NULL, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    L("class devs valid %d", set != INVALID_HANDLE_VALUE);
    SP_DEVICE_INTERFACE_DATA ifd;
    ifd.cbSize = 0;
    L("bad cbsize %d err %lu", SetupDiEnumDeviceInterfaces(set, NULL, &g, 0, &ifd), E());
    ifd.cbSize = sizeof ifd;
    L("interface data size %d", (int)sizeof ifd);
    DWORD n = 0;
    int paths_ok = 1, open_ok = 1, attr_ok = 1, pp_ok = 1, caps_ok = 1, devinfo_ok = 1, hwid_ok = 1, inst_ok = 1, parent_ok = 1;
    int need_ok = 1, small_ok = 1, cb_ok = 1, free_ok = 1, devid_ok = 1, nodes_ok = 1;
    while (SetupDiEnumDeviceInterfaces(set, NULL, &g, n, &ifd)) {
        n++;
        DWORD need = 0;
        BOOL r = SetupDiGetDeviceInterfaceDetailW(set, &ifd, NULL, 0, &need, NULL);
        need_ok &= !r && E() == ERROR_INSUFFICIENT_BUFFER && need > 8;
        static BYTE buf[2048];
        SP_DEVICE_INTERFACE_DETAIL_DATA_W* det = (SP_DEVICE_INTERFACE_DETAIL_DATA_W*)buf;
        det->cbSize = 6;
        cb_ok &= !SetupDiGetDeviceInterfaceDetailW(set, &ifd, det, sizeof buf, NULL, NULL) && E() == ERROR_INVALID_USER_BUFFER;
        det->cbSize = sizeof *det;
        small_ok &= !SetupDiGetDeviceInterfaceDetailW(set, &ifd, det, need - 1, NULL, NULL) && E() == ERROR_INSUFFICIENT_BUFFER;
        SP_DEVINFO_DATA di;
        di.cbSize = sizeof di;
        if (!SetupDiGetDeviceInterfaceDetailW(set, &ifd, det, sizeof buf, NULL, &di)) { devinfo_ok = 0; continue; }
        WCHAR* p = det->DevicePath;
        paths_ok &= p[0] == '\\' && p[1] == '\\' && p[2] == '?' && p[3] == '\\' && (p[4] | 0x20) == 'h' && (p[5] | 0x20) == 'i' && (p[6] | 0x20) == 'd';

        static BYTE prop[2048];
        DWORD type = 0, psz = 0;
        hwid_ok &= SetupDiGetDeviceRegistryPropertyW(set, &di, SPDRP_HARDWAREID, &type, prop, sizeof prop, &psz) && type == REG_MULTI_SZ &&
                   ((WCHAR*)prop)[0] == 'H' && ((WCHAR*)prop)[1] == 'I' && ((WCHAR*)prop)[2] == 'D';
        static WCHAR inst[512];
        inst_ok &= SetupDiGetDeviceInstanceIdW(set, &di, inst, 512, NULL) && inst[0] == 'H' && inst[3] == '\\';
        DEVINST parent = 0;
        parent_ok &= CM_Get_Parent(&parent, di.DevInst, 0) == CR_SUCCESS && parent != di.DevInst;
        static WCHAR pid[512];
        devid_ok &= CM_Get_Device_IDW(parent, pid, 512, 0) == CR_SUCCESS && pid[0];
        HANDLE h = CreateFileW(p, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
        if (h == INVALID_HANDLE_VALUE) { open_ok = 0; continue; }
        HIDD_ATTRIBUTES a;
        a.Size = sizeof a;
        attr_ok &= HidD_GetAttributes(h, &a) && a.Size == sizeof a;
        PHIDP_PREPARSED_DATA pp = NULL;
        if (HidD_GetPreparsedData(h, &pp)) {
            HIDP_CAPS caps;
            caps_ok &= HidP_GetCaps(pp, &caps) == HIDP_STATUS_SUCCESS && caps.UsagePage != 0 && caps.NumberLinkCollectionNodes >= 1;
            static HIDP_LINK_COLLECTION_NODE nodes[64];
            ULONG nn = 64;
            nodes_ok &= HidP_GetLinkCollectionNodes(nodes, &nn, pp) == HIDP_STATUS_SUCCESS && nn == caps.NumberLinkCollectionNodes && nodes[0].LinkUsagePage == caps.UsagePage;
            free_ok &= HidD_FreePreparsedData(pp);
        } else pp_ok = 0;
        CloseHandle(h);
    }
    L("enumeration ends with no more items %d", E() == ERROR_NO_MORE_ITEMS);
    L("size query %d small buffer %d bad detail cbsize %d", need_ok, small_ok, cb_ok);
    L("paths %d devinfo %d", paths_ok, devinfo_ok);
    L("hardware ids %d instance ids %d parents %d parent ids %d", hwid_ok, inst_ok, parent_ok, devid_ok);
    L("open with no access %d attributes %d", open_ok, attr_ok);
    L("preparsed %d caps %d link nodes %d freed %d", pp_ok, caps_ok, nodes_ok, free_ok);
    SP_DEVINFO_DATA di;
    di.cbSize = sizeof di;
    DWORD k = 0;
    while (SetupDiEnumDeviceInfo(set, k, &di)) k++;
    L("device infos match interfaces %d end %lu", k == n, E());
    L("destroy %d", SetupDiDestroyDeviceInfoList(set));

    L("== errors");
    L("class devs no guid %d err %lu", SetupDiGetClassDevsW(NULL, NULL, NULL, DIGCF_PRESENT) == INVALID_HANDLE_VALUE, E());
    GUID none = { 0x12345678, 0x1234, 0x1234, { 1, 2, 3, 4, 5, 6, 7, 8 } };
    HDEVINFO empty = SetupDiGetClassDevsW(&none, NULL, NULL, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    L("unknown class valid %d", empty != INVALID_HANDLE_VALUE);
    L("unknown class empty %d err %lu", SetupDiEnumDeviceInterfaces(empty, NULL, &none, 0, &ifd), E());
    SetupDiDestroyDeviceInfoList(empty);
    HIDD_ATTRIBUTES a;
    a.Size = sizeof a;
    L("attributes bad handle %d err %lu", HidD_GetAttributes(INVALID_HANDLE_VALUE, &a), E());
    HIDP_CAPS caps;
    BYTE junk[64] = { 0 };
    L("caps bad preparsed %lx", (unsigned long)HidP_GetCaps((PHIDP_PREPARSED_DATA)junk, &caps));
    HANDLE h = CreateFileW(L"\\\\?\\hid#vid_0000&pid_0000#0&00000000&0&0000#{4d1e55b2-f16f-11cf-88cb-001111000030}", 0, 3, NULL, OPEN_EXISTING, 0, NULL);
    L("open missing device %d err %lu", h == INVALID_HANDLE_VALUE, E());
    ULONG sz = 0;
    L("interface list size %lu", (unsigned long)CM_Get_Device_Interface_List_SizeW(&sz, &g, NULL, CM_GET_DEVICE_INTERFACE_LIST_PRESENT));
    L("interface list size counts devices %d", sz >= 1 + n);
    L("== done");
    CloseHandle(lg);
    return 0;
}
