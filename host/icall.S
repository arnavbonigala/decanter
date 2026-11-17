    .text
    .p2align 4
    .globl _y0_icall_stubs
_y0_icall_stubs:
    .set i, 0
    .rept 32768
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

    .p2align 4
    .globl _y0_native_call
_y0_native_call:
    stp x29, x30, [sp, #-32]!
    mov x29, sp
    stp x19, x20, [sp, #16]
    mov x19, x0
    mov x20, x1
    add x10, x3, #15
    and x10, x10, #0xfffffffffffffff0
    sub sp, sp, x10
    mov x11, #0
1:
    cmp x11, x3
    b.hs 2f
    ldrb w12, [x2, x11]
    strb w12, [sp, x11]
    add x11, x11, #1
    b 1b
2:
    ldp d0, d1, [x19, #64]
    ldp d2, d3, [x19, #80]
    ldp d4, d5, [x19, #96]
    ldp d6, d7, [x19, #112]
    ldr x8, [x19, #128]
    ldp x0, x1, [x19, #0]
    ldp x2, x3, [x19, #16]
    ldp x4, x5, [x19, #32]
    ldp x6, x7, [x19, #48]
    blr x20
    stp x0, x1, [x19, #0]
    stp d0, d1, [x19, #64]
    stp d2, d3, [x19, #80]
    mov sp, x29
    ldp x19, x20, [sp, #16]
    ldp x29, x30, [sp], #32
    ret
