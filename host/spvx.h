#pragma once
#include <stdint.h>
#include <stddef.h>

enum {
    Y0_SPVX_VS_OUT = 1100, Y0_SPVX_VS_PARAMS = 1101,
    Y0_SPVX_GS_IN = 1000, Y0_SPVX_GS_OUT = 1001, Y0_SPVX_GS_IDX = 1002, Y0_SPVX_GS_VERTS = 1003, Y0_SPVX_GS_PARAMS = 1004,
    Y0_SPVX_HS_IN = 1200, Y0_SPVX_HS_OUT = 1201, Y0_SPVX_HS_PATCH = 1202, Y0_SPVX_HS_FACTORS = 1203, Y0_SPVX_HS_VERTS = 1204, Y0_SPVX_HS_PARAMS = 1205,
};

typedef struct { int slot, builtin, loc, patch; uint32_t kind, comps; } y0_spvx_slot;

typedef struct {
    int nin, out_topo, maxout, ninst, idx_per_prim;
    int domain, spacing, cw, pstride;
    int stride, nslots;
    y0_spvx_slot slots[40];
} y0_spvx_info;

uint32_t* y0_spvx_vs_capture(const uint32_t* w, size_t n, size_t* outn, y0_spvx_info* info);
uint32_t* y0_spvx_gs_compute(const uint32_t* w, size_t n, size_t* outn, y0_spvx_info* info);
uint32_t* y0_spvx_hs_compute(const uint32_t* w, size_t n, size_t* outn, y0_spvx_info* info);
int y0_spvx_inputs(const uint32_t* w, size_t n, y0_spvx_info* info);
