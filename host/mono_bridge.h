#ifndef Y0_MONO_BRIDGE_H
#define Y0_MONO_BRIDGE_H
#include "host.h"
#include <string.h>
extern void* y0_mono_ptr[];
uint64_t y0_mono_callback(uint64_t guest_fn, const char* sig);
float y0_mono_arg_f(y0_ctx* c, int i);
double y0_mono_arg_d(y0_ctx* c, int i);
y0_ctx* y0_mono_enter(y0_ctx* c);
#endif
