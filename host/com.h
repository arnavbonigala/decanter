#pragma once
#include <pthread.h>
#include "host.h"

enum { COM_HR, COM_VOID, COM_VAL };

typedef struct { const char* name; y0_hostfn fn; } com_method;
typedef struct { const char* name; const com_method* m; int n; const char* base; uint8_t iid[16]; int has_iid; } com_iface;
typedef struct { const char* name; const char* base; uint8_t iid[16]; } com_iid;
extern const com_iid com_iids[];
extern const int com_niids;
const char* com_iid_name(const void* iid);

extern const com_iface com_ifaces[];
extern const int com_nifaces;

struct com_obj;
typedef struct com_class {
    const char* name;
    const char* iface;
    const com_method* impl;
    void (*destroy)(void* host);
    void (*fallback)(y0_ctx* c, const char* meth, int kind);
    int nopool;
    pthread_mutex_t* lock;
    _Atomic int* lock_on;
    int (*query)(struct com_obj* o, y0_ctx* c);
} com_class;

typedef struct com_obj {
    uint64_t vtbl;
    const com_class* cls;
    void* host;
    int64_t refs;
    struct com_obj* primary;
    struct com_obj* tears;
    uint8_t private_data[0];
} com_obj;
com_obj* com_tearoff(com_obj* o, const char* iface, const com_class* cls);
int com_is_a(const com_class* cls, const void* iid);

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
