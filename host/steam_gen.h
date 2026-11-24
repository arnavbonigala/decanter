#pragma once
#include <stdint.h>

typedef struct { uint16_t g, n, len; } y0s_span;
typedef struct { const char* name; uint32_t gsize, nsize; const y0s_span* span; int nspan; } y0s_layout;
typedef struct { int id, layout; } y0s_callback;
typedef struct { const char* cls; const char* ver; int n; const y0_hostfn* vt; int guest_impl; const void* const* proxy_vt; } y0s_iface;
typedef struct { const char* name; y0_hostfn fn; int iface; const char* kind; } y0s_flat;

extern const int y0s_cb_run1, y0s_cb_run3, y0s_cb_size;
extern const uint16_t y0s_cbmsg[2][5];
extern const y0s_layout y0s_layouts[];
extern const int y0s_nlayouts;
extern const y0s_callback y0s_callbacks[];
extern const int y0s_ncallbacks;
extern const y0s_iface y0s_ifaces[];
extern const int y0s_nifaces;
extern const y0s_flat y0s_flats[];
extern const int y0s_nflats;

void* y0s_self(uint64_t guest);
static inline void* y0s_vt(void* self, int k) { return (*(void***)self)[k]; }
uint64_t y0s_wrap(int iface, void* native);
uint64_t y0s_wrap_ver(const char* ver, void* native);
void* y0s_proxy(int iface, uint64_t guest);
void* y0s_in(int layout, uint64_t guest, uint32_t n);
void y0s_out(int layout, uint64_t guest, void* native, uint32_t n);
void y0s_free(void* native);
void y0s_n2g(int layout, void* guest, const void* native);
void y0s_g2n(int layout, void* native, const void* guest);
uint64_t y0s_ret_struct(int layout, const void* native);
_Bool y0s_api_call_result(void* self, int k, uint64_t call, uint64_t buf, int32_t cub, int32_t id, void* failed);
uint64_t y0s_guest_vcall(void* proxy, int slot, int n, uint64_t* args, unsigned fmask);
void y0s_warn(const char* fmt, ...);
void* y0s_fnptr(const char* type, const char* method, uint64_t guest);
