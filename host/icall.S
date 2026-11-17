    .text
    .p2align 4
    .globl _y0_icall_stubs
_y0_icall_stubs:
    .set i, 0
    .rept 8192
    mov w9, #i
    b icall_common
    .set i, i + 1
    .endr

    .p2align 4
icall_common:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    sub sp, sp, #144
    stp x0, x1, [sp, #0]
    stp x2, x3, [sp, #16]
    stp x4, x5, [sp, #32]
    stp x6, x7, [sp, #48]
    stp d0, d1, [sp, #64]
    stp d2, d3, [sp, #80]
    stp d4, d5, [sp, #96]
    stp d6, d7, [sp, #112]
    str x8, [sp, #128]
    mov x0, sp
    mov w1, w9
    add x2, x29, #16
    bl _y0_icall_dispatch
    ldp x0, x1, [sp, #0]
    ldp d0, d1, [sp, #64]
    ldp d2, d3, [sp, #80]
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
