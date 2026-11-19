#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#if __has_include("y0ctx.h")
#include "y0ctx.h"
#else
typedef union { uint8_t b[16]; uint16_t w[8]; uint32_t d[4]; uint64_t q[2]; float f[4]; double g[2]; } y0_xmm;
typedef struct y0_ctx {
    uint64_t rax, rcx, rdx, rbx, rsp, rbp, rsi, rdi, r8, r9, r10, r11, r12, r13, r14, r15;
    y0_xmm xmm[16];
    uint32_t mxcsr;
    uint64_t gs_base;
} y0_ctx;
void y0_dispatch(y0_ctx* c, uint64_t va);
#endif

#define Y0_THUNK_BASE 0x7f0000000000ull
#define Y0_THUNK_MAX 16384

typedef void (*y0_hostfn)(y0_ctx* c);

typedef struct { const char* dll; const char* name; y0_hostfn fn; } y0_export;

typedef struct {
    uint8_t* base;
    uint64_t image_base;
    uint32_t size;
    uint32_t entry_rva;
    uint32_t pdata_rva, pdata_size;
    uint32_t tls_index_va_rva;
    uint64_t tls_start, tls_end, tls_callbacks;
    uint32_t tls_zero_fill;
    uint32_t import_rva;
} y0_image;

extern y0_image y0_main;

int y0_load_image(const char* path, y0_image* img);
const y0_image* y0_image_for(uint64_t pc);
uint64_t y0_image_base_of(uint64_t pc);
uint64_t y0_thunk_for(const char* dll, const char* name);
const char* y0_thunk_name(uint64_t va);
int y0_is_thunk(uint64_t va);
int y0_thunk_implemented(uint64_t va);
int y0_thunk_count(int* implemented);
void y0_thunk_dump_missing(FILE* f);
void y0_call_thunk(y0_ctx* c, uint64_t va);
extern char y0_game_name[64];

uint64_t y0_new_teb(uint64_t stack_base, uint64_t stack_limit);
void* y0_stack_alloc(size_t ssz);
void y0_thread_tls_init(uint64_t teb);

#define ARG(c, i) ((i) == 0 ? (c)->rcx : (i) == 1 ? (c)->rdx : (i) == 2 ? (c)->r8 : (i) == 3 ? (c)->r9 : *(uint64_t*)((c)->rsp + 8 + 8 * (i)))
#define RET(c, v) do { (c)->rax = (uint64_t)(v); } while (0)

_Noreturn void y0_fatal(const char* fmt, ...);
void y0_log(const char* fmt, ...);

const y0_export* y0_exports(size_t* n);
uint64_t y0_guest_call(y0_ctx* c, uint64_t va, int n, const uint64_t* args);
extern __thread y0_ctx* y0_tls_ctx;
void y0_gc_stack(y0_ctx* c, void* lo, size_t size);
uint64_t y0_thunk_new(const char* dll, const char* name, y0_hostfn fn);
