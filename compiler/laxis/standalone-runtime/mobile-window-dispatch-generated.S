.text
.p2align 2
.global laxis_reader_mobile_is_open
.type laxis_reader_mobile_is_open,%function
laxis_reader_mobile_is_open:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_mobile_is_open_body:
    sub x9, x29, #16
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_mobile_is_open_f
    movz x0, #0
    b .Llaxis_reader_mobile_is_open_body_return
.Llaxis_reader_mobile_is_open_f:
    movz x0, #1
    b .Llaxis_reader_mobile_is_open_body_return
.Llaxis_reader_mobile_is_open_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_mobile_is_open, .-laxis_reader_mobile_is_open
.p2align 2
.global laxis_reader_mobile_hit_rectangle
.type laxis_reader_mobile_hit_rectangle,%function
laxis_reader_mobile_hit_rectangle:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_mobile_hit_rectangle_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_mobile_hit_rectangle_f
    movz x0, #0
    b .Llaxis_reader_mobile_hit_rectangle_body_return
.Llaxis_reader_mobile_hit_rectangle_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_mobile_hit_rectangle_ef
    movz x0, #0
    b .Llaxis_reader_mobile_hit_rectangle_body_return
.Llaxis_reader_mobile_hit_rectangle_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_mobile_hit_rectangle_eef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_mobile_hit_rectangle_body_return
.Llaxis_reader_mobile_hit_rectangle_eef:
    movz x0, #0
    b .Llaxis_reader_mobile_hit_rectangle_body_return
.Llaxis_reader_mobile_hit_rectangle_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_mobile_hit_rectangle, .-laxis_reader_mobile_hit_rectangle
.p2align 2
.global laxis_reader_mobile_touch_needs_hit
.type laxis_reader_mobile_touch_needs_hit,%function
laxis_reader_mobile_touch_needs_hit:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_mobile_touch_needs_hit_body:
    sub x9, x29, #16
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_mobile_touch_needs_hit_f
    movz x0, #0
    b .Llaxis_reader_mobile_touch_needs_hit_body_return
.Llaxis_reader_mobile_touch_needs_hit_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_mobile_touch_needs_hit_ef
    movz x0, #1
    b .Llaxis_reader_mobile_touch_needs_hit_body_return
.Llaxis_reader_mobile_touch_needs_hit_ef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_mobile_touch_needs_hit_body_return
.Llaxis_reader_mobile_touch_needs_hit_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_mobile_touch_needs_hit, .-laxis_reader_mobile_touch_needs_hit
.p2align 2
.global laxis_reader_mobile_touch_mode
.type laxis_reader_mobile_touch_mode,%function
laxis_reader_mobile_touch_mode:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_mobile_touch_mode_body:
    sub x9, x29, #16
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_mobile_touch_mode_f
    movz x0, #0
    b .Llaxis_reader_mobile_touch_mode_body_return
.Llaxis_reader_mobile_touch_mode_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_mobile_touch_mode_ef
    movz x0, #1
    b .Llaxis_reader_mobile_touch_mode_body_return
.Llaxis_reader_mobile_touch_mode_ef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_mobile_touch_mode_eef
    movz x0, #2
    b .Llaxis_reader_mobile_touch_mode_body_return
.Llaxis_reader_mobile_touch_mode_eef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_mobile_touch_mode_eeef
    movz x0, #3
    b .Llaxis_reader_mobile_touch_mode_body_return
.Llaxis_reader_mobile_touch_mode_eeef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_mobile_touch_mode_eeeef
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_mobile_touch_mode_eeeetf
    movz x0, #4
    b .Llaxis_reader_mobile_touch_mode_body_return
.Llaxis_reader_mobile_touch_mode_eeeetf:
    movz x0, #5
    b .Llaxis_reader_mobile_touch_mode_body_return
.Llaxis_reader_mobile_touch_mode_eeeef:
    movz x0, #0
    b .Llaxis_reader_mobile_touch_mode_body_return
.Llaxis_reader_mobile_touch_mode_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_mobile_touch_mode, .-laxis_reader_mobile_touch_mode
.p2align 2
.global laxis_reader_mobile_event_mode
.type laxis_reader_mobile_event_mode,%function
laxis_reader_mobile_event_mode:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_mobile_event_mode_body:
    sub x9, x29, #16
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_mobile_event_mode_f
    movz x0, #0
    b .Llaxis_reader_mobile_event_mode_body_return
.Llaxis_reader_mobile_event_mode_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_mobile_event_mode_ef
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_mobile_event_mode_etf
    movz x0, #3
    b .Llaxis_reader_mobile_event_mode_body_return
.Llaxis_reader_mobile_event_mode_etf:
    movz x0, #2
    b .Llaxis_reader_mobile_event_mode_body_return
.Llaxis_reader_mobile_event_mode_ef:
    movz x0, #1
    b .Llaxis_reader_mobile_event_mode_body_return
.Llaxis_reader_mobile_event_mode_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_mobile_event_mode, .-laxis_reader_mobile_event_mode
.p2align 2
.global laxis_reader_mobile_drop_event
.type laxis_reader_mobile_drop_event,%function
laxis_reader_mobile_drop_event:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_mobile_drop_event_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #256
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_mobile_drop_event_f
    movz x0, #0
    b .Llaxis_reader_mobile_drop_event_body_return
.Llaxis_reader_mobile_drop_event_f:
    movz x0, #1
    b .Llaxis_reader_mobile_drop_event_body_return
.Llaxis_reader_mobile_drop_event_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_mobile_drop_event, .-laxis_reader_mobile_drop_event
.p2align 2
.global laxis_reader_mobile_key_mode
.type laxis_reader_mobile_key_mode,%function
laxis_reader_mobile_key_mode:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_mobile_key_mode_body:
    sub x9, x29, #16
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_mobile_key_mode_f
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_mobile_key_mode_body_return
.Llaxis_reader_mobile_key_mode_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_mobile_key_mode_eqf
    movz x0, #1
    b .Llaxis_reader_mobile_key_mode_eqj
.Llaxis_reader_mobile_key_mode_eqf:
    movz x0, #256
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_mobile_key_mode_eqj:
    cbz x0, .Llaxis_reader_mobile_key_mode_ef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_mobile_key_mode_body_return
.Llaxis_reader_mobile_key_mode_ef:
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_mobile_key_mode_eef
    movz x0, #1
    b .Llaxis_reader_mobile_key_mode_body_return
.Llaxis_reader_mobile_key_mode_eef:
    movz x0, #0
    b .Llaxis_reader_mobile_key_mode_body_return
.Llaxis_reader_mobile_key_mode_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_mobile_key_mode, .-laxis_reader_mobile_key_mode
.section .note.GNU-stack,"",%progbits
