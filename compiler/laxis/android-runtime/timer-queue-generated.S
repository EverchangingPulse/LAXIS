.text
.p2align 2
.global laxis_reader_timer_add
.type laxis_reader_timer_add,%function
laxis_reader_timer_add:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_timer_add_body:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #32767, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_add_f
    movz x0, #65530
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_add_body_return
.Llaxis_reader_timer_add_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_timer_add_body_return
.Llaxis_reader_timer_add_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_add, .-laxis_reader_timer_add
.p2align 2
.global laxis_reader_timer_find
.type laxis_reader_timer_find,%function
laxis_reader_timer_find:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_timer_find_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_find_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_timer_row
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_find_tf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_timer_find_body_return
.Llaxis_reader_timer_find_tf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    sub sp, x29, #64
    b .Llaxis_reader_timer_find_body
.Llaxis_reader_timer_find_f:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_find_body_return
.Llaxis_reader_timer_find_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_find, .-laxis_reader_timer_find
.p2align 2
.global laxis_reader_timer_free_row
.type laxis_reader_timer_free_row,%function
laxis_reader_timer_free_row:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_timer_free_row_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_timer_find
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_free_row_lf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_timer_field
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_free_row_ltf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_timer_free_row_body_return
.Llaxis_reader_timer_free_row_ltf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_free_row_body_return
.Llaxis_reader_timer_free_row_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_timer_free_row_body_return
.Llaxis_reader_timer_free_row_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_free_row, .-laxis_reader_timer_free_row
.p2align 2
.global laxis_reader_timer_record
.type laxis_reader_timer_record,%function
laxis_reader_timer_record:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
    str x7, [sp, #-16]!
.Llaxis_reader_timer_record_body:
    sub x9, x29, #128
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_timer_record_vf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_timer_field
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_timer_box_id
    add sp, sp, #32
    b .Llaxis_reader_timer_record_vj
.Llaxis_reader_timer_record_vf:
    movz x0, #0
.Llaxis_reader_timer_record_vj:
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_record_lf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_timer_record_body_return
.Llaxis_reader_timer_record_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    bl laxis_timer_write
    add sp, sp, #112
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_timer_field
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_record_lelf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_timer_set
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_timer_record_leltlf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_timer_record_body_return
.Llaxis_reader_timer_record_leltlf:
    sub x9, x29, #160
    ldr x0, [x9]
    b .Llaxis_reader_timer_record_body_return
.Llaxis_reader_timer_record_lelf:
    sub x9, x29, #128
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_timer_record_lelef
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_timer_record_body_return
.Llaxis_reader_timer_record_lelef:
    sub x9, x29, #160
    ldr x0, [x9]
    b .Llaxis_reader_timer_record_body_return
.Llaxis_reader_timer_record_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_record, .-laxis_reader_timer_record
.p2align 2
.global laxis_reader_timer_schedule_mode
.type laxis_reader_timer_schedule_mode,%function
laxis_reader_timer_schedule_mode:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_timer_schedule_mode_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_schedule_mode_qf
    movz x0, #1
    b .Llaxis_reader_timer_schedule_mode_qj
.Llaxis_reader_timer_schedule_mode_qf:
    movz x0, #61056
    movk x0, #54, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_timer_schedule_mode_qj:
    cbz x0, .Llaxis_reader_timer_schedule_mode_f
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_schedule_mode_body_return
.Llaxis_reader_timer_schedule_mode_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_timer_field
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #32767, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_schedule_mode_ef
    movz x0, #65528
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_schedule_mode_body_return
.Llaxis_reader_timer_schedule_mode_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_timer_field
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_timer_free_row
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_timer_field
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_timer_add
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_schedule_mode_eelf
    movz x0, #65532
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_schedule_mode_body_return
.Llaxis_reader_timer_schedule_mode_eelf:
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_schedule_mode_eelef
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_timer_schedule_mode_body_return
.Llaxis_reader_timer_schedule_mode_eelef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_timer_schedule_mode_eeleecbbbaf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_timer_schedule_mode_eeleecbbbaj
.Llaxis_reader_timer_schedule_mode_eeleecbbbaf:
    movz x0, #0
.Llaxis_reader_timer_schedule_mode_eeleecbbbaj:
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #112]
    ldr x1, [sp, #96]
    ldr x2, [sp, #80]
    ldr x3, [sp, #64]
    ldr x4, [sp, #48]
    ldr x5, [sp, #32]
    ldr x6, [sp, #16]
    ldr x7, [sp, #0]
    bl laxis_reader_timer_record
    add sp, sp, #128
    b .Llaxis_reader_timer_schedule_mode_body_return
.Llaxis_reader_timer_schedule_mode_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_schedule_mode, .-laxis_reader_timer_schedule_mode
.p2align 2
.global laxis_reader_timer_schedule
.type laxis_reader_timer_schedule,%function
laxis_reader_timer_schedule:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_timer_schedule_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    bl laxis_reader_timer_schedule_mode
    add sp, sp, #112
    b .Llaxis_reader_timer_schedule_body_return
.Llaxis_reader_timer_schedule_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_schedule, .-laxis_reader_timer_schedule
.p2align 2
.global laxis_reader_timer_schedule_value_mode
.type laxis_reader_timer_schedule_value_mode,%function
laxis_reader_timer_schedule_value_mode:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_timer_schedule_value_mode_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_schedule_value_mode_qf
    movz x0, #1
    b .Llaxis_reader_timer_schedule_value_mode_qj
.Llaxis_reader_timer_schedule_value_mode_qf:
    movz x0, #61056
    movk x0, #54, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_timer_schedule_value_mode_qj:
    cbz x0, .Llaxis_reader_timer_schedule_value_mode_f
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_schedule_value_mode_body_return
.Llaxis_reader_timer_schedule_value_mode_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_timer_value_arity
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_schedule_value_mode_elqf
    movz x0, #0
    b .Llaxis_reader_timer_schedule_value_mode_elqj
.Llaxis_reader_timer_schedule_value_mode_elqf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_timer_schedule_value_mode_elqj:
    cbz x0, .Llaxis_reader_timer_schedule_value_mode_elf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_timer_schedule_value_mode_body_return
.Llaxis_reader_timer_schedule_value_mode_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    bl laxis_reader_timer_schedule_mode
    add sp, sp, #112
    b .Llaxis_reader_timer_schedule_value_mode_body_return
.Llaxis_reader_timer_schedule_value_mode_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_schedule_value_mode, .-laxis_reader_timer_schedule_value_mode
.p2align 2
.global laxis_reader_timer_schedule_value
.type laxis_reader_timer_schedule_value,%function
laxis_reader_timer_schedule_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_timer_schedule_value_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_timer_schedule_value_mode
    add sp, sp, #80
    b .Llaxis_reader_timer_schedule_value_body_return
.Llaxis_reader_timer_schedule_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_schedule_value, .-laxis_reader_timer_schedule_value
.p2align 2
.global laxis_reader_timer_schedule_boxed_value
.type laxis_reader_timer_schedule_boxed_value,%function
laxis_reader_timer_schedule_boxed_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_timer_schedule_boxed_value_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_timer_schedule_value_mode
    add sp, sp, #80
    b .Llaxis_reader_timer_schedule_boxed_value_body_return
.Llaxis_reader_timer_schedule_boxed_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_schedule_boxed_value, .-laxis_reader_timer_schedule_boxed_value
.p2align 2
.global laxis_reader_timer_trimmed_end
.type laxis_reader_timer_trimmed_end,%function
laxis_reader_timer_trimmed_end:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_timer_trimmed_end_body:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_trimmed_end_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_timer_row
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_trimmed_end_tlf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    sub sp, x29, #32
    b .Llaxis_reader_timer_trimmed_end_body
.Llaxis_reader_timer_trimmed_end_tlf:
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_timer_trimmed_end_body_return
.Llaxis_reader_timer_trimmed_end_f:
    movz x0, #0
    b .Llaxis_reader_timer_trimmed_end_body_return
.Llaxis_reader_timer_trimmed_end_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_trimmed_end, .-laxis_reader_timer_trimmed_end
.p2align 2
.global laxis_reader_timer_trim
.type laxis_reader_timer_trim,%function
laxis_reader_timer_trim:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_timer_trim_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_timer_field
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_trim_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_timer_trimmed_end
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_timer_set
    add sp, sp, #48
    b .Llaxis_reader_timer_trim_body_return
.Llaxis_reader_timer_trim_lf:
    movz x0, #0
    b .Llaxis_reader_timer_trim_body_return
.Llaxis_reader_timer_trim_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_trim, .-laxis_reader_timer_trim
.p2align 2
.global laxis_reader_timer_cancel
.type laxis_reader_timer_cancel,%function
laxis_reader_timer_cancel:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_timer_cancel_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_cancel_f
    movz x0, #0
    b .Llaxis_reader_timer_cancel_body_return
.Llaxis_reader_timer_cancel_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_timer_field
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_timer_find
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_cancel_elf
    movz x0, #0
    b .Llaxis_reader_timer_cancel_body_return
.Llaxis_reader_timer_cancel_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_timer_reschedule
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_timer_trim
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    b .Llaxis_reader_timer_cancel_body_return
.Llaxis_reader_timer_cancel_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_cancel, .-laxis_reader_timer_cancel
.p2align 2
.global laxis_reader_timer_next
.type laxis_reader_timer_next,%function
laxis_reader_timer_next:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_timer_next_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_next_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_timer_row
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_timer_row
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_next_tlcbbbbaqf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_next_tlcbbbbaqtf
    movz x0, #0
    b .Llaxis_reader_timer_next_tlcbbbbaqtj
.Llaxis_reader_timer_next_tlcbbbbaqtf:
    movz x0, #1
.Llaxis_reader_timer_next_tlcbbbbaqtj:
    b .Llaxis_reader_timer_next_tlcbbbbaqj
.Llaxis_reader_timer_next_tlcbbbbaqf:
    movz x0, #0
.Llaxis_reader_timer_next_tlcbbbbaqj:
    cbz x0, .Llaxis_reader_timer_next_tlcbbbbaf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_next_tlcbbbbatf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_timer_next_tlcbbbbatj
.Llaxis_reader_timer_next_tlcbbbbatf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_timer_row
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_next_tlcbbbbatelqf
    movz x0, #1
    b .Llaxis_reader_timer_next_tlcbbbbatelqj
.Llaxis_reader_timer_next_tlcbbbbatelqf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_next_tlcbbbbatelqef
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_timer_row
    add sp, sp, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_timer_next_tlcbbbbatelqej
.Llaxis_reader_timer_next_tlcbbbbatelqef:
    movz x0, #0
.Llaxis_reader_timer_next_tlcbbbbatelqej:
.Llaxis_reader_timer_next_tlcbbbbatelqj:
    cbz x0, .Llaxis_reader_timer_next_tlcbbbbatelf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_timer_next_tlcbbbbatelj
.Llaxis_reader_timer_next_tlcbbbbatelf:
    sub x9, x29, #80
    ldr x0, [x9]
.Llaxis_reader_timer_next_tlcbbbbatelj:
    add sp, sp, #16
.Llaxis_reader_timer_next_tlcbbbbatj:
    b .Llaxis_reader_timer_next_tlcbbbbaj
.Llaxis_reader_timer_next_tlcbbbbaf:
    sub x9, x29, #80
    ldr x0, [x9]
.Llaxis_reader_timer_next_tlcbbbbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    sub sp, x29, #80
    b .Llaxis_reader_timer_next_body
.Llaxis_reader_timer_next_f:
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_timer_next_body_return
.Llaxis_reader_timer_next_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_next, .-laxis_reader_timer_next
.p2align 2
.global laxis_reader_timer_wait
.type laxis_reader_timer_wait,%function
laxis_reader_timer_wait:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_timer_wait_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_wait_f
    movz x0, #0
    b .Llaxis_reader_timer_wait_body_return
.Llaxis_reader_timer_wait_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_timer_add
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_wait_elf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_timer_wait_body_return
.Llaxis_reader_timer_wait_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_timer_wall_sleep
    add sp, sp, #32
    b .Llaxis_reader_timer_wait_body_return
.Llaxis_reader_timer_wait_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_wait, .-laxis_reader_timer_wait
.p2align 2
.global laxis_reader_timer_drain
.type laxis_reader_timer_drain,%function
laxis_reader_timer_drain:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_timer_drain_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_timer_field
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_timer_next
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_drain_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_timer_wait
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_drain_ltlf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_timer_drain_body_return
.Llaxis_reader_timer_drain_ltlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_timer_set
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_timer_drain_body_return
.Llaxis_reader_timer_drain_lf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #34464
    movk x0, #1, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_drain_lef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_timer_row
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_timer_row
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_drain_letlvf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_drain_letlvj
.Llaxis_reader_timer_drain_letlvf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_timer_add
    add sp, sp, #32
.Llaxis_reader_timer_drain_letlvj:
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_drain_letllf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_timer_drain_body_return
.Llaxis_reader_timer_drain_letllf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_timer_wait
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_drain_letllelf
    sub x9, x29, #160
    ldr x0, [x9]
    b .Llaxis_reader_timer_drain_body_return
.Llaxis_reader_timer_drain_letllelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_timer_invoke
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_drain_letllelevnf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_timer_trim
    add sp, sp, #32
    b .Llaxis_reader_timer_drain_letllelevnj
.Llaxis_reader_timer_drain_letllelevnf:
    movz x0, #0
.Llaxis_reader_timer_drain_letllelevnj:
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_drain_letllelelf
    sub x9, x29, #176
    ldr x0, [x9]
    b .Llaxis_reader_timer_drain_body_return
.Llaxis_reader_timer_drain_letllelelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    sub sp, x29, #80
    b .Llaxis_reader_timer_drain_body
.Llaxis_reader_timer_drain_lef:
    movz x0, #65531
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_drain_body_return
.Llaxis_reader_timer_drain_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_drain, .-laxis_reader_timer_drain
.p2align 2
.global laxis_reader_timer_advance
.type laxis_reader_timer_advance,%function
laxis_reader_timer_advance:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_timer_advance_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_timer_field
    add sp, sp, #32
    cbz x0, .Llaxis_reader_timer_advance_f
    movz x0, #65529
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_advance_body_return
.Llaxis_reader_timer_advance_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_advance_eqf
    movz x0, #1
    b .Llaxis_reader_timer_advance_eqj
.Llaxis_reader_timer_advance_eqf:
    movz x0, #61056
    movk x0, #54, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_timer_advance_eqj:
    cbz x0, .Llaxis_reader_timer_advance_ef
    movz x0, #65524
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_advance_body_return
.Llaxis_reader_timer_advance_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_timer_field
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_timer_advance_eevnf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_timer_wall_now
    add sp, sp, #16
    b .Llaxis_reader_timer_advance_eevnj
.Llaxis_reader_timer_advance_eevnf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
.Llaxis_reader_timer_advance_eevnj:
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_timer_add
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_advance_eellf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_timer_advance_body_return
.Llaxis_reader_timer_advance_eellf:
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_timer_advance_eelleqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_timer_advance_eelleqj
.Llaxis_reader_timer_advance_eelleqf:
    movz x0, #0
.Llaxis_reader_timer_advance_eelleqj:
    cbz x0, .Llaxis_reader_timer_advance_eellef
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_timer_advance_body_return
.Llaxis_reader_timer_advance_eellef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_timer_set
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_timer_drain
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_timer_set
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_timer_advance_body_return
.Llaxis_reader_timer_advance_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_advance, .-laxis_reader_timer_advance
.p2align 2
.global laxis_reader_timer_schedule_reason
.type laxis_reader_timer_schedule_reason,%function
laxis_reader_timer_schedule_reason:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_timer_schedule_reason_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_schedule_reason_f
    movz x0, #0
    b .Llaxis_reader_timer_schedule_reason_body_return
.Llaxis_reader_timer_schedule_reason_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65530
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_schedule_reason_ef
    movz x0, #2
    b .Llaxis_reader_timer_schedule_reason_body_return
.Llaxis_reader_timer_schedule_reason_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65532
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_schedule_reason_eef
    movz x0, #4
    b .Llaxis_reader_timer_schedule_reason_body_return
.Llaxis_reader_timer_schedule_reason_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65528
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_schedule_reason_eeef
    movz x0, #5
    b .Llaxis_reader_timer_schedule_reason_body_return
.Llaxis_reader_timer_schedule_reason_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65486
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_schedule_reason_eeeef
    movz x0, #14
    b .Llaxis_reader_timer_schedule_reason_body_return
.Llaxis_reader_timer_schedule_reason_eeeef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_schedule_reason_body_return
.Llaxis_reader_timer_schedule_reason_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_schedule_reason, .-laxis_reader_timer_schedule_reason
.p2align 2
.global laxis_reader_timer_advance_reason
.type laxis_reader_timer_advance_reason,%function
laxis_reader_timer_advance_reason:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_timer_advance_reason_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65524
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_advance_reason_f
    movz x0, #1
    b .Llaxis_reader_timer_advance_reason_body_return
.Llaxis_reader_timer_advance_reason_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65530
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_advance_reason_ef
    movz x0, #2
    b .Llaxis_reader_timer_advance_reason_body_return
.Llaxis_reader_timer_advance_reason_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65529
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_advance_reason_eef
    movz x0, #3
    b .Llaxis_reader_timer_advance_reason_body_return
.Llaxis_reader_timer_advance_reason_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65531
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_advance_reason_eeef
    movz x0, #7
    b .Llaxis_reader_timer_advance_reason_body_return
.Llaxis_reader_timer_advance_reason_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_advance_reason_eeeef
    movz x0, #16
    b .Llaxis_reader_timer_advance_reason_body_return
.Llaxis_reader_timer_advance_reason_eeeef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_advance_reason_body_return
.Llaxis_reader_timer_advance_reason_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_advance_reason, .-laxis_reader_timer_advance_reason
.p2align 2
.global laxis_reader_timer_event_reason
.type laxis_reader_timer_event_reason,%function
laxis_reader_timer_event_reason:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_timer_event_reason_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_event_reason_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65532
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_event_reason_tf
    movz x0, #6
    b .Llaxis_reader_timer_event_reason_body_return
.Llaxis_reader_timer_event_reason_tf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65486
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_event_reason_tef
    movz x0, #15
    b .Llaxis_reader_timer_event_reason_body_return
.Llaxis_reader_timer_event_reason_tef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_event_reason_body_return
.Llaxis_reader_timer_event_reason_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_event_reason_ef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65531
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_event_reason_etf
    movz x0, #8
    b .Llaxis_reader_timer_event_reason_body_return
.Llaxis_reader_timer_event_reason_etf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_event_reason_etef
    movz x0, #16
    b .Llaxis_reader_timer_event_reason_body_return
.Llaxis_reader_timer_event_reason_etef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_event_reason_body_return
.Llaxis_reader_timer_event_reason_ef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_timer_event_reason_body_return
.Llaxis_reader_timer_event_reason_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_event_reason, .-laxis_reader_timer_event_reason
.p2align 2
.global laxis_reader_timer_condition_reason
.type laxis_reader_timer_condition_reason,%function
laxis_reader_timer_condition_reason:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_timer_condition_reason_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65527
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_condition_reason_f
    movz x0, #9
    b .Llaxis_reader_timer_condition_reason_body_return
.Llaxis_reader_timer_condition_reason_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65526
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_condition_reason_ef
    movz x0, #10
    b .Llaxis_reader_timer_condition_reason_body_return
.Llaxis_reader_timer_condition_reason_ef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65525
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_condition_reason_eef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_condition_reason_eetf
    movz x0, #11
    b .Llaxis_reader_timer_condition_reason_body_return
.Llaxis_reader_timer_condition_reason_eetf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_condition_reason_eetef
    movz x0, #12
    b .Llaxis_reader_timer_condition_reason_body_return
.Llaxis_reader_timer_condition_reason_eetef:
    movz x0, #13
    b .Llaxis_reader_timer_condition_reason_body_return
.Llaxis_reader_timer_condition_reason_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_condition_reason_eeef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_timer_schedule_reason
    add sp, sp, #16
    b .Llaxis_reader_timer_condition_reason_body_return
.Llaxis_reader_timer_condition_reason_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_timer_condition_reason_eeeeqf
    movz x0, #1
    b .Llaxis_reader_timer_condition_reason_eeeeqj
.Llaxis_reader_timer_condition_reason_eeeeqf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_timer_condition_reason_eeeeqj:
    cbz x0, .Llaxis_reader_timer_condition_reason_eeeef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_timer_advance_reason
    add sp, sp, #16
    b .Llaxis_reader_timer_condition_reason_body_return
.Llaxis_reader_timer_condition_reason_eeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_timer_event_reason
    add sp, sp, #32
    b .Llaxis_reader_timer_condition_reason_body_return
.Llaxis_reader_timer_condition_reason_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_condition_reason, .-laxis_reader_timer_condition_reason
.p2align 2
.global laxis_reader_timer_project_status
.type laxis_reader_timer_project_status,%function
laxis_reader_timer_project_status:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_timer_project_status_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_project_status_qf
    movz x0, #1
    b .Llaxis_reader_timer_project_status_qj
.Llaxis_reader_timer_project_status_qf:
    movz x0, #8
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_timer_project_status_qj:
    cbz x0, .Llaxis_reader_timer_project_status_f
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_timer_project_status_body_return
.Llaxis_reader_timer_project_status_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_timer_condition_reason
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_project_status_elf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_timer_project_status_body_return
.Llaxis_reader_timer_project_status_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_timer_condition_message
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_project_status_elelf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_timer_project_status_body_return
.Llaxis_reader_timer_project_status_elelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_timer_condition_type
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_timer_project_status_elelelf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_timer_project_status_body_return
.Llaxis_reader_timer_project_status_elelelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_raise_error_value
    add sp, sp, #48
    b .Llaxis_reader_timer_project_status_body_return
.Llaxis_reader_timer_project_status_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_timer_project_status, .-laxis_reader_timer_project_status
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.hidden laxis_timer_condition_message
laxis_timer_condition_message:
    cmp x1, #0
    b.eq .Ltimer_condition_literal_0
    cmp x1, #1
    b.eq .Ltimer_condition_literal_1
    cmp x1, #2
    b.eq .Ltimer_condition_literal_2
    cmp x1, #3
    b.eq .Ltimer_condition_literal_3
    cmp x1, #4
    b.eq .Ltimer_condition_literal_4
    cmp x1, #5
    b.eq .Ltimer_condition_literal_5
    cmp x1, #6
    b.eq .Ltimer_condition_literal_6
    cmp x1, #7
    b.eq .Ltimer_condition_literal_7
    cmp x1, #8
    b.eq .Ltimer_condition_literal_8
    cmp x1, #9
    b.eq .Ltimer_condition_literal_9
    cmp x1, #10
    b.eq .Ltimer_condition_literal_10
    cmp x1, #11
    b.eq .Ltimer_condition_literal_11
    cmp x1, #12
    b.eq .Ltimer_condition_literal_12
    cmp x1, #13
    b.eq .Ltimer_condition_literal_13
    cmp x1, #14
    b.eq .Ltimer_condition_literal_14
    cmp x1, #15
    b.eq .Ltimer_condition_literal_15
    cmp x1, #16
    b.eq .Ltimer_condition_literal_16
    mov x0, #-52
    ret
.Ltimer_condition_literal_0:
    adrp x1, .Ltimer_condition_literal_0_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_0_bytes
    mov x2, #46
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_0_bytes:
.byte 116
.byte 105
.byte 109
.byte 101
.byte 114
.byte 32
.byte 105
.byte 110
.byte 116
.byte 101
.byte 114
.byte 118
.byte 97
.byte 108
.byte 32
.byte 109
.byte 117
.byte 115
.byte 116
.byte 32
.byte 98
.byte 101
.byte 32
.byte 49
.byte 46
.byte 46
.byte 51
.byte 54
.byte 48
.byte 48
.byte 48
.byte 48
.byte 48
.byte 32
.byte 109
.byte 105
.byte 108
.byte 108
.byte 105
.byte 115
.byte 101
.byte 99
.byte 111
.byte 110
.byte 100
.byte 115
.popsection
.Ltimer_condition_literal_1:
    adrp x1, .Ltimer_condition_literal_1_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_1_bytes
    mov x2, #40
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_1_bytes:
.byte 100
.byte 117
.byte 114
.byte 97
.byte 116
.byte 105
.byte 111
.byte 110
.byte 32
.byte 109
.byte 117
.byte 115
.byte 116
.byte 32
.byte 98
.byte 101
.byte 32
.byte 48
.byte 46
.byte 46
.byte 51
.byte 54
.byte 48
.byte 48
.byte 48
.byte 48
.byte 48
.byte 32
.byte 109
.byte 105
.byte 108
.byte 108
.byte 105
.byte 115
.byte 101
.byte 99
.byte 111
.byte 110
.byte 100
.byte 115
.popsection
.Ltimer_condition_literal_2:
    adrp x1, .Ltimer_condition_literal_2_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_2_bytes
    mov x2, #14
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_2_bytes:
.byte 99
.byte 108
.byte 111
.byte 99
.byte 107
.byte 32
.byte 111
.byte 118
.byte 101
.byte 114
.byte 102
.byte 108
.byte 111
.byte 119
.popsection
.Ltimer_condition_literal_3:
    adrp x1, .Ltimer_condition_literal_3_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_3_bytes
    mov x2, #24
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_3_bytes:
.byte 110
.byte 101
.byte 115
.byte 116
.byte 101
.byte 100
.byte 32
.byte 99
.byte 108
.byte 111
.byte 99
.byte 107
.byte 32
.byte 97
.byte 100
.byte 118
.byte 97
.byte 110
.byte 99
.byte 101
.byte 109
.byte 101
.byte 110
.byte 116
.popsection
.Ltimer_condition_literal_4:
    adrp x1, .Ltimer_condition_literal_4_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_4_bytes
    mov x2, #20
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_4_bytes:
.byte 116
.byte 105
.byte 109
.byte 101
.byte 114
.byte 32
.byte 108
.byte 105
.byte 109
.byte 105
.byte 116
.byte 32
.byte 101
.byte 120
.byte 99
.byte 101
.byte 101
.byte 100
.byte 101
.byte 100
.popsection
.Ltimer_condition_literal_5:
    adrp x1, .Ltimer_condition_literal_5_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_5_bytes
    mov x2, #26
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_5_bytes:
.byte 116
.byte 105
.byte 109
.byte 101
.byte 114
.byte 32
.byte 105
.byte 100
.byte 101
.byte 110
.byte 116
.byte 105
.byte 102
.byte 105
.byte 101
.byte 114
.byte 32
.byte 101
.byte 120
.byte 104
.byte 97
.byte 117
.byte 115
.byte 116
.byte 101
.byte 100
.popsection
.Ltimer_condition_literal_6:
    adrp x1, .Ltimer_condition_literal_6_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_6_bytes
    mov x2, #33
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_6_bytes:
.byte 101
.byte 118
.byte 101
.byte 110
.byte 116
.byte 32
.byte 115
.byte 117
.byte 98
.byte 115
.byte 99
.byte 114
.byte 105
.byte 112
.byte 116
.byte 105
.byte 111
.byte 110
.byte 32
.byte 108
.byte 105
.byte 109
.byte 105
.byte 116
.byte 32
.byte 101
.byte 120
.byte 99
.byte 101
.byte 101
.byte 100
.byte 101
.byte 100
.popsection
.Ltimer_condition_literal_7:
    adrp x1, .Ltimer_condition_literal_7_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_7_bytes
    mov x2, #30
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_7_bytes:
.byte 116
.byte 105
.byte 109
.byte 101
.byte 114
.byte 32
.byte 99
.byte 97
.byte 108
.byte 108
.byte 98
.byte 97
.byte 99
.byte 107
.byte 32
.byte 98
.byte 117
.byte 100
.byte 103
.byte 101
.byte 116
.byte 32
.byte 101
.byte 120
.byte 99
.byte 101
.byte 101
.byte 100
.byte 101
.byte 100
.popsection
.Ltimer_condition_literal_8:
    adrp x1, .Ltimer_condition_literal_8_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_8_bytes
    mov x2, #30
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_8_bytes:
.byte 101
.byte 118
.byte 101
.byte 110
.byte 116
.byte 32
.byte 99
.byte 97
.byte 108
.byte 108
.byte 98
.byte 97
.byte 99
.byte 107
.byte 32
.byte 98
.byte 117
.byte 100
.byte 103
.byte 101
.byte 116
.byte 32
.byte 101
.byte 120
.byte 99
.byte 101
.byte 101
.byte 100
.byte 101
.byte 100
.popsection
.Ltimer_condition_literal_9:
    adrp x1, .Ltimer_condition_literal_9_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_9_bytes
    mov x2, #16
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_9_bytes:
.byte 101
.byte 120
.byte 112
.byte 101
.byte 99
.byte 116
.byte 101
.byte 100
.byte 32
.byte 105
.byte 110
.byte 116
.byte 101
.byte 103
.byte 101
.byte 114
.popsection
.Ltimer_condition_literal_10:
    adrp x1, .Ltimer_condition_literal_10_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_10_bytes
    mov x2, #15
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_10_bytes:
.byte 101
.byte 120
.byte 112
.byte 101
.byte 99
.byte 116
.byte 101
.byte 100
.byte 32
.byte 115
.byte 121
.byte 109
.byte 98
.byte 111
.byte 108
.popsection
.Ltimer_condition_literal_11:
    adrp x1, .Ltimer_condition_literal_11_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_11_bytes
    mov x2, #40
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_11_bytes:
.byte 99
.byte 108
.byte 111
.byte 99
.byte 107
.byte 32
.byte 117
.byte 110
.byte 97
.byte 118
.byte 97
.byte 105
.byte 108
.byte 97
.byte 98
.byte 108
.byte 101
.byte 32
.byte 105
.byte 110
.byte 115
.byte 105
.byte 100
.byte 101
.byte 32
.byte 112
.byte 97
.byte 114
.byte 97
.byte 108
.byte 108
.byte 101
.byte 108
.byte 32
.byte 98
.byte 114
.byte 97
.byte 110
.byte 99
.byte 104
.popsection
.Ltimer_condition_literal_12:
    adrp x1, .Ltimer_condition_literal_12_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_12_bytes
    mov x2, #43
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_12_bytes:
.byte 116
.byte 105
.byte 109
.byte 101
.byte 114
.byte 115
.byte 32
.byte 97
.byte 114
.byte 101
.byte 32
.byte 110
.byte 111
.byte 116
.byte 32
.byte 97
.byte 108
.byte 108
.byte 111
.byte 119
.byte 101
.byte 100
.byte 32
.byte 105
.byte 110
.byte 32
.byte 112
.byte 97
.byte 114
.byte 97
.byte 108
.byte 108
.byte 101
.byte 108
.byte 32
.byte 98
.byte 114
.byte 97
.byte 110
.byte 99
.byte 104
.byte 101
.byte 115
.popsection
.Ltimer_condition_literal_13:
    adrp x1, .Ltimer_condition_literal_13_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_13_bytes
    mov x2, #43
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_13_bytes:
.byte 101
.byte 118
.byte 101
.byte 110
.byte 116
.byte 115
.byte 32
.byte 97
.byte 114
.byte 101
.byte 32
.byte 110
.byte 111
.byte 116
.byte 32
.byte 97
.byte 108
.byte 108
.byte 111
.byte 119
.byte 101
.byte 100
.byte 32
.byte 105
.byte 110
.byte 32
.byte 112
.byte 97
.byte 114
.byte 97
.byte 108
.byte 108
.byte 101
.byte 108
.byte 32
.byte 98
.byte 114
.byte 97
.byte 110
.byte 99
.byte 104
.byte 101
.byte 115
.popsection
.Ltimer_condition_literal_14:
    adrp x1, .Ltimer_condition_literal_14_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_14_bytes
    mov x2, #23
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_14_bytes:
.byte 101
.byte 120
.byte 112
.byte 101
.byte 99
.byte 116
.byte 101
.byte 100
.byte 32
.byte 116
.byte 105
.byte 109
.byte 101
.byte 114
.byte 32
.byte 99
.byte 97
.byte 108
.byte 108
.byte 98
.byte 97
.byte 99
.byte 107
.popsection
.Ltimer_condition_literal_15:
    adrp x1, .Ltimer_condition_literal_15_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_15_bytes
    mov x2, #23
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_15_bytes:
.byte 101
.byte 120
.byte 112
.byte 101
.byte 99
.byte 116
.byte 101
.byte 100
.byte 32
.byte 101
.byte 118
.byte 101
.byte 110
.byte 116
.byte 32
.byte 99
.byte 97
.byte 108
.byte 108
.byte 98
.byte 97
.byte 99
.byte 107
.popsection
.Ltimer_condition_literal_16:
    adrp x1, .Ltimer_condition_literal_16_bytes
    add x1, x1, :lo12:.Ltimer_condition_literal_16_bytes
    mov x2, #24
    b laxis_native_startup_literal_text
.pushsection .rodata
.Ltimer_condition_literal_16_bytes:
.byte 105
.byte 110
.byte 99
.byte 111
.byte 114
.byte 114
.byte 101
.byte 99
.byte 116
.byte 32
.byte 97
.byte 114
.byte 103
.byte 117
.byte 109
.byte 101
.byte 110
.byte 116
.byte 32
.byte 99
.byte 111
.byte 117
.byte 110
.byte 116
.popsection
.p2align 2
.hidden laxis_timer_condition_type
laxis_timer_condition_type:
    adrp x1, laxis_timer_condition_type_bytes
    add x1, x1, :lo12:laxis_timer_condition_type_bytes
    mov x2, #6
    b laxis_native_intern_build_symbol
.pushsection .rodata
laxis_timer_condition_type_bytes:
.byte 58
.byte 101
.byte 114
.byte 114
.byte 111
.byte 114
.popsection
