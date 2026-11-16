#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3dcompiler.h>

void* memset(void* d, int c, size_t n) { unsigned char* p = d; while (n--) *p++ = (unsigned char)c; return d; }

static HANDLE out;
static void say(const char* s) { DWORD n; WriteFile(out, s, lstrlenA(s), &n, NULL); }

static char* read_all(const char* path, DWORD* len) {
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return NULL;
    DWORD size = GetFileSize(f, NULL), n;
    char* b = HeapAlloc(GetProcessHeap(), 0, size + 1);
    ReadFile(f, b, size, &n, NULL);
    CloseHandle(f);
    b[n] = 0;
    *len = n;
    return b;
}

void start(void) {
    out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD slen, llen;
    char* src = read_all("shaders.hlsl", &slen);
    char* list = read_all("entries.txt", &llen);
    if (!src || !list) { say("missing shaders.hlsl or entries.txt\r\n"); ExitProcess(2); }
    int fails = 0;
    for (char* p = list; *p;) {
        char* line = p;
        while (*p && *p != '\n') p++;
        if (*p) *p++ = 0;
        char* colon = line;
        while (*colon && *colon != ':') colon++;
        if (!*colon) continue;
        *colon = 0;
        char* prof = colon + 1;
        for (char* q = prof; *q; q++) if (*q == '\r' || *q == ' ') *q = 0;
        ID3DBlob* code = NULL;
        ID3DBlob* err = NULL;
        HRESULT hr = D3DCompile(src, slen, "shaders.hlsl", NULL, NULL, line, prof, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &err);
        if (FAILED(hr)) {
            say("FAIL "); say(line); say("\r\n");
            if (err) { say((const char*)err->lpVtbl->GetBufferPointer(err)); say("\r\n"); }
            fails++;
            continue;
        }
        char path[128];
        lstrcpyA(path, line);
        lstrcatA(path, ".dxbc");
        HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        DWORD n;
        WriteFile(f, code->lpVtbl->GetBufferPointer(code), (DWORD)code->lpVtbl->GetBufferSize(code), &n, NULL);
        CloseHandle(f);
        code->lpVtbl->Release(code);
    }
    say(fails ? "some shaders failed\r\n" : "ok\r\n");
    ExitProcess(fails ? 1 : 0);
}
