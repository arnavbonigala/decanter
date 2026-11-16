#pragma once
#include <stdint.h>
#include <stddef.h>

enum {
    Y0_SPVX_VS_OUT = 1100, Y0_SPVX_VS_PARAMS = 1101,
    Y0_SPVX_GS_IN = 1000, Y0_SPVX_GS_OUT = 1001, Y0_SPVX_GS_IDX = 1002, Y0_SPVX_GS_VERTS = 1003, Y0_SPVX_GS_PARAMS = 1004,
};

typedef struct { int slot, builtin, loc; uint32_t kind, comps; } y0_spvx_slot;

typedef struct {
    int nin, out_topo, maxout, ninst, idx_per_prim;
    int stride, nslots;
    y0_spvx_slot slots[40];
} y0_spvx_info;

uint32_t* y0_spvx_vs_capture(const uint32_t* w, size_t n, size_t* outn, y0_spvx_info* info);
uint32_t* y0_spvx_gs_compute(const uint32_t* w, size_t n, size_t* outn, y0_spvx_info* info);
