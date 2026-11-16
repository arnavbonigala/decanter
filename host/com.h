#pragma once
#include "host.h"

enum { COM_HR, COM_VOID, COM_VAL };

typedef struct { const char* name; y0_hostfn fn; } com_method;
typedef struct { const char* name; const com_method* m; int n; } com_iface;

extern const com_iface com_ifaces[];
extern const int com_nifaces;

typedef struct com_class {
    const char* name;
    const char* iface;
    const com_method* impl;
    void (*destroy)(void* host);
    void (*fallback)(y0_ctx* c, const char* meth, int kind);
    int nopool;
} com_class;

typedef struct com_obj {
    uint64_t vtbl;
    const com_class* cls;
    void* host;
    int64_t refs;
    uint8_t private_data[0];
} com_obj;

void com_call(y0_ctx* c, const char* iface, const char* meth, int kind);
extern void (*com_defer)(void (*fn)(void*), void* arg);
const void* com_memo(const void* a, const void* b, const void* (*compute)(const void* a, const void* b));
com_obj* com_new(const com_class* cls, void* host);
com_obj* com_this(y0_ctx* c);
void com_out(uint64_t slot, com_obj* o);

#define HR_OK 0
#define E_NOTIMPL_ 0x80004001u
#define E_NOINTERFACE_ 0x80004002u
#define E_FAIL_ 0x80004005u
#define E_INVALIDARG_ 0x80070057u
#define DXGI_ERROR_NOT_FOUND_ 0x887a0002u
