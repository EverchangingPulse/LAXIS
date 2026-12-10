.text
.hidden laxis_unit_0_timer_clock_deadline
.hidden laxis_unit_0_timer_clock_elapsed
.p2align 2
.global laxis_unit_0_timer_clock_elapsed
.type laxis_unit_0_timer_clock_elapsed,%function
laxis_unit_0_timer_clock_elapsed:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_unit_0_timer_clock_elapsed_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_unit_0_timer_clock_elapsed_f
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_unit_0_timer_clock_elapsed_body_return
.Llaxis_unit_0_timer_clock_elapsed_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_unit_0_timer_clock_elapsed_ef
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_unit_0_timer_clock_elapsed_body_return
.Llaxis_unit_0_timer_clock_elapsed_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_unit_0_timer_clock_elapsed_body_return
.Llaxis_unit_0_timer_clock_elapsed_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_unit_0_timer_clock_elapsed, .-laxis_unit_0_timer_clock_elapsed
.p2align 2
.global laxis_unit_0_timer_clock_deadline
.type laxis_unit_0_timer_clock_deadline,%function
laxis_unit_0_timer_clock_deadline:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_unit_0_timer_clock_deadline_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_unit_0_timer_clock_elapsed
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_unit_0_timer_clock_deadline_lf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_unit_0_timer_clock_deadline_body_return
.Llaxis_unit_0_timer_clock_deadline_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_unit_0_timer_clock_deadline_lef
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_unit_0_timer_clock_deadline_body_return
.Llaxis_unit_0_timer_clock_deadline_lef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_unit_0_timer_clock_deadline_leef
    movz x0, #61056
    movk x0, #54, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_unit_0_timer_clock_deadline_leetf
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_unit_0_timer_clock_deadline_body_return
.Llaxis_unit_0_timer_clock_deadline_leetf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #32767, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_unit_0_timer_clock_deadline_leetef
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_unit_0_timer_clock_deadline_body_return
.Llaxis_unit_0_timer_clock_deadline_leetef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_unit_0_timer_clock_deadline_body_return
.Llaxis_unit_0_timer_clock_deadline_leef:
    sub x9, x29, #16
    ldr x0, [x9]
    b .Llaxis_unit_0_timer_clock_deadline_body_return
.Llaxis_unit_0_timer_clock_deadline_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_unit_0_timer_clock_deadline, .-laxis_unit_0_timer_clock_deadline
.section .note.GNU-stack,"",%progbits
