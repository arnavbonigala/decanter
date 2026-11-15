#ifndef Y0EH_H
#define Y0EH_H

#include "y0ctx.h"
#include <setjmp.h>
#define setjmp(b) _setjmp(b)

typedef struct y0_eh_frame {
    jmp_buf jb;
    y0_ctx *c;
    uint64_t start, end, entry_rsp, resume;
    struct y0_eh_frame *prev;
} y0_eh_frame;

void y0_eh_enter(y0_eh_frame *f, y0_ctx *c, uint32_t start_rva, uint32_t end_rva);
void y0_eh_leave(y0_eh_frame *f);
_Noreturn void y0_resume_at(y0_ctx *c, uint64_t target_va);

#endif
