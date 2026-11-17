#pragma once
#include <stdint.h>
#include <stddef.h>
#include "spvx.h"
#define Y0_MAX_BIND12 96
#define Y0_VB12_FIRST 14
typedef struct { uint8_t type, is_buffer, rtype, dtype; uint32_t space, reg, count, slot, abuf, set; } y0_bind12;
typedef struct { char name[32]; uint32_t index, reg, sysval, mask; } y0_sig12;
typedef struct {
    char* msl;
    char entry[64];
    int stage, nb, nin, nout;
    uint32_t tg[3], nbuf;
    y0_bind12 b[Y0_MAX_BIND12];
    y0_sig12 in[32], out[32];
    y0_spvx_info xi;
} y0_shader12;
int y0_translate_shader12(const void* code, size_t len, y0_shader12* out);
int y0_translate_shader12_ex(const void* code, size_t len, y0_shader12* out, int mode);
