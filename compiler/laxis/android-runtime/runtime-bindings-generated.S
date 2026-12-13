.text
.p2align 2
.global laxis_reader_bindings_in_range
.type laxis_reader_bindings_in_range,%function
laxis_reader_bindings_in_range:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_bindings_in_range_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_in_range_f
    movz x0, #0
    b .Llaxis_reader_bindings_in_range_body_return
.Llaxis_reader_bindings_in_range_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_bindings_in_range_body_return
.Llaxis_reader_bindings_in_range_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_in_range, .-laxis_reader_bindings_in_range
.p2align 2
.global laxis_reader_bindings_begin
.type laxis_reader_bindings_begin,%function
laxis_reader_bindings_begin:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_bindings_begin_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    cbz x0, .Llaxis_reader_bindings_begin_f
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_begin_body_return
.Llaxis_reader_bindings_begin_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_transaction
    add sp, sp, #32
    b .Llaxis_reader_bindings_begin_body_return
.Llaxis_reader_bindings_begin_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_begin, .-laxis_reader_bindings_begin
.p2align 2
.global laxis_reader_bindings_commit
.type laxis_reader_bindings_commit,%function
laxis_reader_bindings_commit:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_bindings_commit_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    cbz x0, .Llaxis_reader_bindings_commit_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_transaction
    add sp, sp, #32
    b .Llaxis_reader_bindings_commit_body_return
.Llaxis_reader_bindings_commit_f:
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_commit_body_return
.Llaxis_reader_bindings_commit_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_commit, .-laxis_reader_bindings_commit
.p2align 2
.global laxis_reader_bindings_rollback_rows
.type laxis_reader_bindings_rollback_rows,%function
laxis_reader_bindings_rollback_rows:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_bindings_rollback_rows_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_rollback_rows_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_transaction
    add sp, sp, #32
    b .Llaxis_reader_bindings_rollback_rows_body_return
.Llaxis_reader_bindings_rollback_rows_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_restore_row
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_rollback_rows_elf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_bindings_rollback_rows_body_return
.Llaxis_reader_bindings_rollback_rows_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_bindings_rollback_rows_body
.Llaxis_reader_bindings_rollback_rows_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_rollback_rows, .-laxis_reader_bindings_rollback_rows
.p2align 2
.global laxis_reader_bindings_rollback
.type laxis_reader_bindings_rollback,%function
laxis_reader_bindings_rollback:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_bindings_rollback_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    cbz x0, .Llaxis_reader_bindings_rollback_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_bindings_rollback_rows
    add sp, sp, #48
    b .Llaxis_reader_bindings_rollback_body_return
.Llaxis_reader_bindings_rollback_f:
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_rollback_body_return
.Llaxis_reader_bindings_rollback_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_rollback, .-laxis_reader_bindings_rollback
.p2align 2
.global laxis_reader_bindings_new_frame
.type laxis_reader_bindings_new_frame,%function
laxis_reader_bindings_new_frame:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_bindings_new_frame_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    cbz x0, .Llaxis_reader_bindings_new_frame_f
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
    bl laxis_binding_control
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_bindings_in_range
    add sp, sp, #32
    cbz x0, .Llaxis_reader_bindings_new_frame_tf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_new_frame_ttf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_append_frame
    add sp, sp, #32
    b .Llaxis_reader_bindings_new_frame_body_return
.Llaxis_reader_bindings_new_frame_ttf:
    movz x0, #65532
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_new_frame_body_return
.Llaxis_reader_bindings_new_frame_tf:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_new_frame_body_return
.Llaxis_reader_bindings_new_frame_f:
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_new_frame_body_return
.Llaxis_reader_bindings_new_frame_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_new_frame, .-laxis_reader_bindings_new_frame
.p2align 2
.global laxis_reader_bindings_find_symbol
.type laxis_reader_bindings_find_symbol,%function
laxis_reader_bindings_find_symbol:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_bindings_find_symbol_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_find_symbol_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_find_symbol_body_return
.Llaxis_reader_bindings_find_symbol_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_binding_symbol_equal
    add sp, sp, #64
    cbz x0, .Llaxis_reader_bindings_find_symbol_ef
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_bindings_find_symbol_body_return
.Llaxis_reader_bindings_find_symbol_ef:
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
    ldr x9, [sp], #16
    sub x0, x9, x0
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
    b .Llaxis_reader_bindings_find_symbol_body
.Llaxis_reader_bindings_find_symbol_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_find_symbol, .-laxis_reader_bindings_find_symbol
.p2align 2
.global laxis_reader_bindings_intern
.type laxis_reader_bindings_intern,%function
laxis_reader_bindings_intern:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_bindings_intern_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bindings_intern_qf
    movz x0, #1
    b .Llaxis_reader_bindings_intern_qj
.Llaxis_reader_bindings_intern_qf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_intern_qef
    movz x0, #1
    b .Llaxis_reader_bindings_intern_qej
.Llaxis_reader_bindings_intern_qef:
    movz x0, #0
    movk x0, #16, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_bindings_intern_qej:
.Llaxis_reader_bindings_intern_qj:
    cbz x0, .Llaxis_reader_bindings_intern_f
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_intern_body_return
.Llaxis_reader_bindings_intern_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    cbz x0, .Llaxis_reader_bindings_intern_ef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_binding_symbol_slot_count
    add sp, sp, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_bindings_find_symbol
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_intern_etlf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_binding_symbol_allocate
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_intern_etltlf
    movz x0, #65532
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_intern_body_return
.Llaxis_reader_bindings_intern_etltlf:
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_bindings_intern_body_return
.Llaxis_reader_bindings_intern_etlf:
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_bindings_intern_body_return
.Llaxis_reader_bindings_intern_ef:
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_intern_body_return
.Llaxis_reader_bindings_intern_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_intern, .-laxis_reader_bindings_intern
.p2align 2
.global laxis_reader_bindings_canonical_name
.type laxis_reader_bindings_canonical_name,%function
laxis_reader_bindings_canonical_name:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_bindings_canonical_name_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_value_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bindings_canonical_name_lf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_bindings_canonical_name_body_return
.Llaxis_reader_bindings_canonical_name_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bindings_canonical_name_lef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_name_address
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_name_length
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_bindings_intern
    add sp, sp, #48
    b .Llaxis_reader_bindings_canonical_name_body_return
.Llaxis_reader_bindings_canonical_name_lef:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_canonical_name_body_return
.Llaxis_reader_bindings_canonical_name_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_canonical_name, .-laxis_reader_bindings_canonical_name
.p2align 2
.global laxis_reader_bindings_name_valid
.type laxis_reader_bindings_name_valid,%function
laxis_reader_bindings_name_valid:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_bindings_name_valid_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_value_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bindings_name_valid_lf
    movz x0, #1
    b .Llaxis_reader_bindings_name_valid_body_return
.Llaxis_reader_bindings_name_valid_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bindings_name_valid_lef
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_name_length
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_bindings_name_valid_body_return
.Llaxis_reader_bindings_name_valid_lef:
    movz x0, #0
    b .Llaxis_reader_bindings_name_valid_body_return
.Llaxis_reader_bindings_name_valid_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_name_valid, .-laxis_reader_bindings_name_valid
.p2align 2
.global laxis_reader_bindings_define
.type laxis_reader_bindings_define,%function
laxis_reader_bindings_define:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_bindings_define_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    cbz x0, .Llaxis_reader_bindings_define_f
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
    bl laxis_binding_control
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_bindings_in_range
    add sp, sp, #32
    cbz x0, .Llaxis_reader_bindings_define_tqf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_bindings_name_valid
    add sp, sp, #32
    cbz x0, .Llaxis_reader_bindings_define_tqtf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_value_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_define_tqttf
    movz x0, #0
    b .Llaxis_reader_bindings_define_tqttj
.Llaxis_reader_bindings_define_tqttf:
    movz x0, #1
.Llaxis_reader_bindings_define_tqttj:
    b .Llaxis_reader_bindings_define_tqtj
.Llaxis_reader_bindings_define_tqtf:
    movz x0, #0
.Llaxis_reader_bindings_define_tqtj:
    b .Llaxis_reader_bindings_define_tqj
.Llaxis_reader_bindings_define_tqf:
    movz x0, #0
.Llaxis_reader_bindings_define_tqj:
    cbz x0, .Llaxis_reader_bindings_define_tf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_define_ttf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_bindings_canonical_name
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_define_tttlf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_bindings_define_body_return
.Llaxis_reader_bindings_define_tttlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_binding_append_row
    add sp, sp, #64
    b .Llaxis_reader_bindings_define_body_return
.Llaxis_reader_bindings_define_ttf:
    movz x0, #65532
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_define_body_return
.Llaxis_reader_bindings_define_tf:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_define_body_return
.Llaxis_reader_bindings_define_f:
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_define_body_return
.Llaxis_reader_bindings_define_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_define, .-laxis_reader_bindings_define
.p2align 2
.global laxis_reader_bindings_find_row
.type laxis_reader_bindings_find_row,%function
laxis_reader_bindings_find_row:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_bindings_find_row_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_find_row_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_find_row_body_return
.Llaxis_reader_bindings_find_row_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_find_row_eqf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_binding_name_equal
    add sp, sp, #64
    b .Llaxis_reader_bindings_find_row_eqj
.Llaxis_reader_bindings_find_row_eqf:
    movz x0, #0
.Llaxis_reader_bindings_find_row_eqj:
    cbz x0, .Llaxis_reader_bindings_find_row_ef
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_bindings_find_row_body_return
.Llaxis_reader_bindings_find_row_ef:
    sub x9, x29, #16
    ldr x0, [x9]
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
    bl laxis_binding_row
    add sp, sp, #48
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
    b .Llaxis_reader_bindings_find_row_body
.Llaxis_reader_bindings_find_row_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_find_row, .-laxis_reader_bindings_find_row
.p2align 2
.global laxis_reader_bindings_scan_frame
.type laxis_reader_bindings_scan_frame,%function
laxis_reader_bindings_scan_frame:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_bindings_scan_frame_body:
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
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_bindings_find_row
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_scan_frame_lf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_bindings_scan_frame_body_return
.Llaxis_reader_bindings_scan_frame_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_binding_row
    add sp, sp, #48
    b .Llaxis_reader_bindings_scan_frame_body_return
.Llaxis_reader_bindings_scan_frame_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_scan_frame, .-laxis_reader_bindings_scan_frame
.p2align 2
.global laxis_reader_bindings_assign_root
.type laxis_reader_bindings_assign_root,%function
laxis_reader_bindings_assign_root:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_bindings_assign_root_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    cbz x0, .Llaxis_reader_bindings_assign_root_f
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_assign_root_body_return
.Llaxis_reader_bindings_assign_root_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bindings_assign_root_eqf
    movz x0, #1
    b .Llaxis_reader_bindings_assign_root_eqj
.Llaxis_reader_bindings_assign_root_eqf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_assign_root_eqef
    movz x0, #1
    b .Llaxis_reader_bindings_assign_root_eqej
.Llaxis_reader_bindings_assign_root_eqef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_value_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_bindings_assign_root_eqej:
.Llaxis_reader_bindings_assign_root_eqj:
    cbz x0, .Llaxis_reader_bindings_assign_root_ef
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_assign_root_body_return
.Llaxis_reader_bindings_assign_root_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_binding_frame
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_bindings_find_row
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_assign_root_eelf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_bindings_assign_root_body_return
.Llaxis_reader_bindings_assign_root_eelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_binding_store_row_value
    add sp, sp, #48
    b .Llaxis_reader_bindings_assign_root_body_return
.Llaxis_reader_bindings_assign_root_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_assign_root, .-laxis_reader_bindings_assign_root
.p2align 2
.global laxis_reader_bindings_scan_scope
.type laxis_reader_bindings_scan_scope,%function
laxis_reader_bindings_scan_scope:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_bindings_scan_scope_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_scan_scope_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_scan_scope_body_return
.Llaxis_reader_bindings_scan_scope_f:
    sub x9, x29, #16
    ldr x0, [x9]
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
    bl laxis_binding_frame
    add sp, sp, #48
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
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_bindings_scan_frame
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bindings_scan_scope_elf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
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
    bl laxis_binding_frame
    add sp, sp, #48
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
    b .Llaxis_reader_bindings_scan_scope_body
.Llaxis_reader_bindings_scan_scope_elf:
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_bindings_scan_scope_body_return
.Llaxis_reader_bindings_scan_scope_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_scan_scope, .-laxis_reader_bindings_scan_scope
.p2align 2
.global laxis_reader_bindings_lookup
.type laxis_reader_bindings_lookup,%function
laxis_reader_bindings_lookup:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_bindings_lookup_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bindings_lookup_qf
    movz x0, #1
    b .Llaxis_reader_bindings_lookup_qj
.Llaxis_reader_bindings_lookup_qf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_bindings_lookup_qj:
    cbz x0, .Llaxis_reader_bindings_lookup_f
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_lookup_body_return
.Llaxis_reader_bindings_lookup_f:
    sub x9, x29, #80
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_bindings_lookup_eqf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    cbz x0, .Llaxis_reader_bindings_lookup_eqtf
    movz x0, #0
    b .Llaxis_reader_bindings_lookup_eqtj
.Llaxis_reader_bindings_lookup_eqtf:
    movz x0, #1
.Llaxis_reader_bindings_lookup_eqtj:
    b .Llaxis_reader_bindings_lookup_eqj
.Llaxis_reader_bindings_lookup_eqf:
    movz x0, #0
.Llaxis_reader_bindings_lookup_eqj:
    cbz x0, .Llaxis_reader_bindings_lookup_ef
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_lookup_body_return
.Llaxis_reader_bindings_lookup_ef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_bindings_lookup_eeqcbacbaf
    movz x0, #0
    b .Llaxis_reader_bindings_lookup_eeqcbacbaj
.Llaxis_reader_bindings_lookup_eeqcbacbaf:
    movz x0, #1
.Llaxis_reader_bindings_lookup_eeqcbacbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_bindings_in_range
    add sp, sp, #32
    cbz x0, .Llaxis_reader_bindings_lookup_eef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_bindings_lookup_eetcbbacbaf
    movz x0, #2
    b .Llaxis_reader_bindings_lookup_eetcbbacbaj
.Llaxis_reader_bindings_lookup_eetcbbacbaf:
    movz x0, #3
.Llaxis_reader_bindings_lookup_eetcbbacbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_bindings_scan_scope
    add sp, sp, #80
    b .Llaxis_reader_bindings_lookup_body_return
.Llaxis_reader_bindings_lookup_eef:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bindings_lookup_body_return
.Llaxis_reader_bindings_lookup_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bindings_lookup, .-laxis_reader_bindings_lookup
.section .note.GNU-stack,"",%progbits

.text
.p2align 2
.global laxis_reader_binding_address
.type laxis_reader_binding_address,%function
laxis_reader_binding_address:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_binding_address_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_binding_address_body_return
.Llaxis_reader_binding_address_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_binding_address, .-laxis_reader_binding_address
.p2align 2
.global laxis_reader_binding_get
.type laxis_reader_binding_get,%function
laxis_reader_binding_get:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_binding_get_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_address
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_binding_storage_load
    add sp, sp, #16
    b .Llaxis_reader_binding_get_body_return
.Llaxis_reader_binding_get_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_binding_get, .-laxis_reader_binding_get
.p2align 2
.global laxis_reader_binding_put
.type laxis_reader_binding_put,%function
laxis_reader_binding_put:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_binding_put_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_address
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_storage_store
    add sp, sp, #32
    b .Llaxis_reader_binding_put_body_return
.Llaxis_reader_binding_put_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_binding_put, .-laxis_reader_binding_put
.p2align 2
.global laxis_reader_binding_faddr
.type laxis_reader_binding_faddr,%function
laxis_reader_binding_faddr:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_binding_faddr_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_binding_faddr_body_return
.Llaxis_reader_binding_faddr_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_binding_faddr, .-laxis_reader_binding_faddr
.p2align 2
.global laxis_reader_binding_raddr
.type laxis_reader_binding_raddr,%function
laxis_reader_binding_raddr:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_binding_raddr_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_binding_raddr_body_return
.Llaxis_reader_binding_raddr_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_binding_raddr, .-laxis_reader_binding_raddr
.p2align 2
.global laxis_reader_binding_ready
.type laxis_reader_binding_ready,%function
laxis_reader_binding_ready:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_binding_ready_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_binding_ready_f
    movz x0, #0
    b .Llaxis_reader_binding_ready_body_return
.Llaxis_reader_binding_ready_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_binding_ready_body_return
.Llaxis_reader_binding_ready_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_binding_ready, .-laxis_reader_binding_ready
.p2align 2
.global laxis_reader_binding_capacity
.type laxis_reader_binding_capacity,%function
laxis_reader_binding_capacity:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_binding_capacity_body:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_binding_capacity_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_binding_capacity_body_return
.Llaxis_reader_binding_capacity_f:
    movz x0, #0
    b .Llaxis_reader_binding_capacity_body_return
.Llaxis_reader_binding_capacity_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_binding_capacity, .-laxis_reader_binding_capacity
.p2align 2
.global laxis_reader_environment_init
.type laxis_reader_environment_init,%function
laxis_reader_environment_init:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_environment_init_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_environment_init_qf
    movz x0, #0
    b .Llaxis_reader_environment_init_qj
.Llaxis_reader_environment_init_qf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_environment_init_qef
    movz x0, #0
    b .Llaxis_reader_environment_init_qej
.Llaxis_reader_environment_init_qef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_environment_init_qeef
    movz x0, #0
    b .Llaxis_reader_environment_init_qeej
.Llaxis_reader_environment_init_qeef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_environment_init_qeeef
    movz x0, #0
    b .Llaxis_reader_environment_init_qeeej
.Llaxis_reader_environment_init_qeeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #1, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_capacity
    add sp, sp, #32
    cbz x0, .Llaxis_reader_environment_init_qeeeef
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #16, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_capacity
    add sp, sp, #32
    b .Llaxis_reader_environment_init_qeeeej
.Llaxis_reader_environment_init_qeeeef:
    movz x0, #0
.Llaxis_reader_environment_init_qeeeej:
.Llaxis_reader_environment_init_qeeej:
.Llaxis_reader_environment_init_qeej:
.Llaxis_reader_environment_init_qej:
.Llaxis_reader_environment_init_qj:
    cbz x0, .Llaxis_reader_environment_init_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #18488
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl memset
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    b .Llaxis_reader_environment_init_body_return
.Llaxis_reader_environment_init_f:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_environment_init_body_return
.Llaxis_reader_environment_init_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_environment_init, .-laxis_reader_environment_init
.p2align 2
.global laxis_reader_storage_control
.type laxis_reader_storage_control,%function
laxis_reader_storage_control:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_storage_control_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_storage_control_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    b .Llaxis_reader_storage_control_body_return
.Llaxis_reader_storage_control_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_storage_control_ef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    b .Llaxis_reader_storage_control_body_return
.Llaxis_reader_storage_control_ef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_storage_control_eef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    b .Llaxis_reader_storage_control_body_return
.Llaxis_reader_storage_control_eef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_storage_control_eeef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    b .Llaxis_reader_storage_control_body_return
.Llaxis_reader_storage_control_eeef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_storage_control_eeeef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    b .Llaxis_reader_storage_control_body_return
.Llaxis_reader_storage_control_eeeef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_storage_control_eeeeef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    b .Llaxis_reader_storage_control_body_return
.Llaxis_reader_storage_control_eeeeef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_storage_control_eeeeeef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    b .Llaxis_reader_storage_control_body_return
.Llaxis_reader_storage_control_eeeeeef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_storage_control_body_return
.Llaxis_reader_storage_control_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_storage_control, .-laxis_reader_storage_control
.p2align 2
.global laxis_reader_storage_transaction
.type laxis_reader_storage_transaction,%function
laxis_reader_storage_transaction:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_storage_transaction_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_storage_transaction_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #11
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    b .Llaxis_reader_storage_transaction_body_return
.Llaxis_reader_storage_transaction_lf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_storage_transaction_lef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    b .Llaxis_reader_storage_transaction_body_return
.Llaxis_reader_storage_transaction_lef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_storage_transaction_leef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #11
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    b .Llaxis_reader_storage_transaction_body_return
.Llaxis_reader_storage_transaction_leef:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_storage_transaction_body_return
.Llaxis_reader_storage_transaction_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_storage_transaction, .-laxis_reader_storage_transaction
.p2align 2
.global laxis_reader_storage_restore_row
.type laxis_reader_storage_restore_row,%function
laxis_reader_storage_restore_row:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_storage_restore_row_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_raddr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_faddr
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    b .Llaxis_reader_storage_restore_row_body_return
.Llaxis_reader_storage_restore_row_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_storage_restore_row, .-laxis_reader_storage_restore_row
.p2align 2
.global laxis_reader_storage_append_frame
.type laxis_reader_storage_append_frame,%function
laxis_reader_storage_append_frame:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_storage_append_frame_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_faddr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_storage_append_frame_body_return
.Llaxis_reader_storage_append_frame_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_storage_append_frame, .-laxis_reader_storage_append_frame
.p2align 2
.global laxis_reader_storage_append_row
.type laxis_reader_storage_append_row,%function
laxis_reader_storage_append_row:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_storage_append_row_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_faddr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_raddr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    b .Llaxis_reader_storage_append_row_body_return
.Llaxis_reader_storage_append_row_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_storage_append_row, .-laxis_reader_storage_append_row
.p2align 2
.global laxis_reader_storage_frame
.type laxis_reader_storage_frame,%function
laxis_reader_storage_frame:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_storage_frame_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_faddr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_storage_frame_cbaf
    movz x0, #0
    b .Llaxis_reader_storage_frame_cbaj
.Llaxis_reader_storage_frame_cbaf:
    movz x0, #1
.Llaxis_reader_storage_frame_cbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    b .Llaxis_reader_storage_frame_body_return
.Llaxis_reader_storage_frame_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_storage_frame, .-laxis_reader_storage_frame
.p2align 2
.global laxis_reader_storage_row
.type laxis_reader_storage_row,%function
laxis_reader_storage_row:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_storage_row_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_raddr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_storage_row_cbaf
    movz x0, #2
    b .Llaxis_reader_storage_row_cbaj
.Llaxis_reader_storage_row_cbaf:
    movz x0, #3
.Llaxis_reader_storage_row_cbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    b .Llaxis_reader_storage_row_body_return
.Llaxis_reader_storage_row_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_storage_row, .-laxis_reader_storage_row
.p2align 2
.global laxis_reader_storage_store_row_value
.type laxis_reader_storage_store_row_value,%function
laxis_reader_storage_store_row_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_storage_store_row_value_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_raddr
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_binding_put
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_storage_store_row_value_body_return
.Llaxis_reader_storage_store_row_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_storage_store_row_value, .-laxis_reader_storage_store_row_value
.p2align 2
.global laxis_reader_storage_value_kind
.type laxis_reader_storage_value_kind,%function
laxis_reader_storage_value_kind:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_storage_value_kind_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    b .Llaxis_reader_storage_value_kind_body_return
.Llaxis_reader_storage_value_kind_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_storage_value_kind, .-laxis_reader_storage_value_kind
.p2align 2
.global laxis_reader_storage_name_length
.type laxis_reader_storage_name_length,%function
laxis_reader_storage_name_length:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_storage_name_length_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_storage_text_length
    add sp, sp, #32
    b .Llaxis_reader_storage_name_length_body_return
.Llaxis_reader_storage_name_length_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_storage_name_length, .-laxis_reader_storage_name_length
.p2align 2
.global laxis_reader_storage_name_address
.type laxis_reader_storage_name_address,%function
laxis_reader_storage_name_address:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_storage_name_address_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_text_view
    add sp, sp, #32
    b .Llaxis_reader_storage_name_address_body_return
.Llaxis_reader_storage_name_address_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_storage_name_address, .-laxis_reader_storage_name_address
.p2align 2
.global laxis_reader_storage_symbol_slot_count
.type laxis_reader_storage_symbol_slot_count,%function
laxis_reader_storage_symbol_slot_count:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_storage_symbol_slot_count_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    b .Llaxis_reader_storage_symbol_slot_count_body_return
.Llaxis_reader_storage_symbol_slot_count_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_storage_symbol_slot_count, .-laxis_reader_storage_symbol_slot_count
.p2align 2
.global laxis_reader_storage_symbol_allocate
.type laxis_reader_storage_symbol_allocate,%function
laxis_reader_storage_symbol_allocate:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_storage_symbol_allocate_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_arena_symbol_allocate
    add sp, sp, #48
    b .Llaxis_reader_storage_symbol_allocate_body_return
.Llaxis_reader_storage_symbol_allocate_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_storage_symbol_allocate, .-laxis_reader_storage_symbol_allocate
.p2align 2
.global laxis_reader_storage_symbol_equal
.type laxis_reader_storage_symbol_equal,%function
laxis_reader_storage_symbol_equal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_storage_symbol_equal_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_symbol_scope_data
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_storage_symbol_equal_lf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_storage_symbol_length
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_storage_symbol_equal_ltf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_symbol_view
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_storage_symbol_equal_lttlf
    movz x0, #0
    b .Llaxis_reader_storage_symbol_equal_body_return
.Llaxis_reader_storage_symbol_equal_lttlf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl memcmp
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_storage_symbol_equal_body_return
.Llaxis_reader_storage_symbol_equal_ltf:
    movz x0, #0
    b .Llaxis_reader_storage_symbol_equal_body_return
.Llaxis_reader_storage_symbol_equal_lf:
    movz x0, #0
    b .Llaxis_reader_storage_symbol_equal_body_return
.Llaxis_reader_storage_symbol_equal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_storage_symbol_equal, .-laxis_reader_storage_symbol_equal
.p2align 2
.global laxis_reader_storage_name_equal
.type laxis_reader_storage_name_equal,%function
laxis_reader_storage_name_equal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_storage_name_equal_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_raddr
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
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
    bl laxis_reader_storage_symbol_equal
    add sp, sp, #64
    b .Llaxis_reader_storage_name_equal_body_return
.Llaxis_reader_storage_name_equal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_storage_name_equal, .-laxis_reader_storage_name_equal
.p2align 2
.global laxis_reader_environment_intern
.type laxis_reader_environment_intern,%function
laxis_reader_environment_intern:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_environment_intern_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_binding_ready
    add sp, sp, #16
    cbz x0, .Llaxis_reader_environment_intern_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_bindings_intern
    add sp, sp, #48
    b .Llaxis_reader_environment_intern_body_return
.Llaxis_reader_environment_intern_f:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_environment_intern_body_return
.Llaxis_reader_environment_intern_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_environment_intern, .-laxis_reader_environment_intern
.p2align 2
.global laxis_reader_environment_begin
.type laxis_reader_environment_begin,%function
laxis_reader_environment_begin:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_environment_begin_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_binding_ready
    add sp, sp, #16
    cbz x0, .Llaxis_reader_environment_begin_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_bindings_begin
    add sp, sp, #16
    b .Llaxis_reader_environment_begin_body_return
.Llaxis_reader_environment_begin_f:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_environment_begin_body_return
.Llaxis_reader_environment_begin_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_environment_begin, .-laxis_reader_environment_begin
.p2align 2
.global laxis_reader_environment_commit
.type laxis_reader_environment_commit,%function
laxis_reader_environment_commit:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_environment_commit_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_binding_ready
    add sp, sp, #16
    cbz x0, .Llaxis_reader_environment_commit_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_bindings_commit
    add sp, sp, #16
    b .Llaxis_reader_environment_commit_body_return
.Llaxis_reader_environment_commit_f:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_environment_commit_body_return
.Llaxis_reader_environment_commit_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_environment_commit, .-laxis_reader_environment_commit
.p2align 2
.global laxis_reader_environment_rollback
.type laxis_reader_environment_rollback,%function
laxis_reader_environment_rollback:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_environment_rollback_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_binding_ready
    add sp, sp, #16
    cbz x0, .Llaxis_reader_environment_rollback_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_bindings_rollback
    add sp, sp, #16
    b .Llaxis_reader_environment_rollback_body_return
.Llaxis_reader_environment_rollback_f:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_environment_rollback_body_return
.Llaxis_reader_environment_rollback_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_environment_rollback, .-laxis_reader_environment_rollback
.p2align 2
.global laxis_reader_environment_new_frame
.type laxis_reader_environment_new_frame,%function
laxis_reader_environment_new_frame:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_environment_new_frame_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_binding_ready
    add sp, sp, #16
    cbz x0, .Llaxis_reader_environment_new_frame_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_bindings_new_frame
    add sp, sp, #32
    b .Llaxis_reader_environment_new_frame_body_return
.Llaxis_reader_environment_new_frame_f:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_environment_new_frame_body_return
.Llaxis_reader_environment_new_frame_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_environment_new_frame, .-laxis_reader_environment_new_frame
.p2align 2
.global laxis_reader_environment_define
.type laxis_reader_environment_define,%function
laxis_reader_environment_define:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_environment_define_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_binding_ready
    add sp, sp, #16
    cbz x0, .Llaxis_reader_environment_define_f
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_bindings_define
    add sp, sp, #64
    b .Llaxis_reader_environment_define_body_return
.Llaxis_reader_environment_define_f:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_environment_define_body_return
.Llaxis_reader_environment_define_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_environment_define, .-laxis_reader_environment_define
.p2align 2
.global laxis_reader_environment_lookup
.type laxis_reader_environment_lookup,%function
laxis_reader_environment_lookup:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_environment_lookup_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_binding_ready
    add sp, sp, #16
    cbz x0, .Llaxis_reader_environment_lookup_qf
    movz x0, #0
    movk x0, #16, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_environment_lookup_qj
.Llaxis_reader_environment_lookup_qf:
    movz x0, #0
.Llaxis_reader_environment_lookup_qj:
    cbz x0, .Llaxis_reader_environment_lookup_f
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
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_bindings_lookup
    add sp, sp, #80
    b .Llaxis_reader_environment_lookup_body_return
.Llaxis_reader_environment_lookup_f:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_environment_lookup_body_return
.Llaxis_reader_environment_lookup_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_environment_lookup, .-laxis_reader_environment_lookup
.p2align 2
.global laxis_reader_environment_assign_root
.type laxis_reader_environment_assign_root,%function
laxis_reader_environment_assign_root:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_environment_assign_root_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_binding_ready
    add sp, sp, #16
    cbz x0, .Llaxis_reader_environment_assign_root_qf
    movz x0, #0
    movk x0, #16, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_environment_assign_root_qj
.Llaxis_reader_environment_assign_root_qf:
    movz x0, #0
.Llaxis_reader_environment_assign_root_qj:
    cbz x0, .Llaxis_reader_environment_assign_root_f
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_bindings_assign_root
    add sp, sp, #64
    b .Llaxis_reader_environment_assign_root_body_return
.Llaxis_reader_environment_assign_root_f:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_environment_assign_root_body_return
.Llaxis_reader_environment_assign_root_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_environment_assign_root, .-laxis_reader_environment_assign_root
.p2align 2
.global laxis_reader_native_intern_build_symbol
.type laxis_reader_native_intern_build_symbol,%function
laxis_reader_native_intern_build_symbol:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_intern_build_symbol_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_binding_ready
    add sp, sp, #16
    cbz x0, .Llaxis_reader_native_intern_build_symbol_qf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_intern_build_symbol_qtf
    movz x0, #0
    b .Llaxis_reader_native_intern_build_symbol_qtj
.Llaxis_reader_native_intern_build_symbol_qtf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #128
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_capacity
    add sp, sp, #32
.Llaxis_reader_native_intern_build_symbol_qtj:
    b .Llaxis_reader_native_intern_build_symbol_qj
.Llaxis_reader_native_intern_build_symbol_qf:
    movz x0, #0
.Llaxis_reader_native_intern_build_symbol_qj:
    cbz x0, .Llaxis_reader_native_intern_build_symbol_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_binding_get
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_intern_build_symbol_tf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_environment_begin
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_intern_build_symbol_ttlf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_intern_build_symbol_body_return
.Llaxis_reader_native_intern_build_symbol_ttlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_environment_intern
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_intern_build_symbol_ttlelvf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_intern_build_symbol_ttlelvj
.Llaxis_reader_native_intern_build_symbol_ttlelvf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_environment_commit
    add sp, sp, #16
.Llaxis_reader_native_intern_build_symbol_ttlelvj:
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_intern_build_symbol_ttlellf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_environment_rollback
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_intern_build_symbol_body_return
.Llaxis_reader_native_intern_build_symbol_ttlellf:
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_intern_build_symbol_body_return
.Llaxis_reader_native_intern_build_symbol_tf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_environment_intern
    add sp, sp, #48
    b .Llaxis_reader_native_intern_build_symbol_body_return
.Llaxis_reader_native_intern_build_symbol_f:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_intern_build_symbol_body_return
.Llaxis_reader_native_intern_build_symbol_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_intern_build_symbol, .-laxis_reader_native_intern_build_symbol
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.hidden laxis_binding_storage_load
laxis_binding_storage_load:
    ldr x0, [x0]
    ret
.hidden laxis_binding_storage_store
laxis_binding_storage_store:
    str x1, [x0]
    mov x0, xzr
    ret
.hidden laxis_binding_storage_text_length
laxis_binding_storage_text_length:
    str x30, [sp, #-16]!
    bl laxis_arena_text_view
    mov x0, x1
    ldr x30, [sp], #16
    ret
.hidden laxis_binding_storage_symbol_length
laxis_binding_storage_symbol_length:
    str x30, [sp, #-16]!
    bl laxis_arena_symbol_view
    mov x0, x1
    ldr x30, [sp], #16
    ret
.global laxis_environment_init
.hidden laxis_environment_init
.set laxis_environment_init,laxis_reader_environment_init
.hidden laxis_reader_environment_init
.global laxis_environment_intern
.hidden laxis_environment_intern
.set laxis_environment_intern,laxis_reader_environment_intern
.hidden laxis_reader_environment_intern
.global laxis_environment_begin
.hidden laxis_environment_begin
.set laxis_environment_begin,laxis_reader_environment_begin
.hidden laxis_reader_environment_begin
.global laxis_environment_commit
.hidden laxis_environment_commit
.set laxis_environment_commit,laxis_reader_environment_commit
.hidden laxis_reader_environment_commit
.global laxis_environment_rollback
.hidden laxis_environment_rollback
.set laxis_environment_rollback,laxis_reader_environment_rollback
.hidden laxis_reader_environment_rollback
.global laxis_environment_new_frame
.hidden laxis_environment_new_frame
.set laxis_environment_new_frame,laxis_reader_environment_new_frame
.hidden laxis_reader_environment_new_frame
.global laxis_environment_define
.hidden laxis_environment_define
.set laxis_environment_define,laxis_reader_environment_define
.hidden laxis_reader_environment_define
.global laxis_environment_lookup
.hidden laxis_environment_lookup
.set laxis_environment_lookup,laxis_reader_environment_lookup
.hidden laxis_reader_environment_lookup
.global laxis_environment_assign_root
.hidden laxis_environment_assign_root
.set laxis_environment_assign_root,laxis_reader_environment_assign_root
.hidden laxis_reader_environment_assign_root
.global laxis_native_intern_build_symbol
.hidden laxis_native_intern_build_symbol
.set laxis_native_intern_build_symbol,laxis_reader_native_intern_build_symbol
.hidden laxis_reader_native_intern_build_symbol
.global laxis_binding_control
.hidden laxis_binding_control
.set laxis_binding_control,laxis_reader_storage_control
.hidden laxis_reader_storage_control
.global laxis_binding_transaction
.hidden laxis_binding_transaction
.set laxis_binding_transaction,laxis_reader_storage_transaction
.hidden laxis_reader_storage_transaction
.global laxis_binding_restore_row
.hidden laxis_binding_restore_row
.set laxis_binding_restore_row,laxis_reader_storage_restore_row
.hidden laxis_reader_storage_restore_row
.global laxis_binding_append_frame
.hidden laxis_binding_append_frame
.set laxis_binding_append_frame,laxis_reader_storage_append_frame
.hidden laxis_reader_storage_append_frame
.global laxis_binding_append_row
.hidden laxis_binding_append_row
.set laxis_binding_append_row,laxis_reader_storage_append_row
.hidden laxis_reader_storage_append_row
.global laxis_binding_frame
.hidden laxis_binding_frame
.set laxis_binding_frame,laxis_reader_storage_frame
.hidden laxis_reader_storage_frame
.global laxis_binding_row
.hidden laxis_binding_row
.set laxis_binding_row,laxis_reader_storage_row
.hidden laxis_reader_storage_row
.global laxis_binding_store_row_value
.hidden laxis_binding_store_row_value
.set laxis_binding_store_row_value,laxis_reader_storage_store_row_value
.hidden laxis_reader_storage_store_row_value
.global laxis_binding_value_kind
.hidden laxis_binding_value_kind
.set laxis_binding_value_kind,laxis_reader_storage_value_kind
.hidden laxis_reader_storage_value_kind
.global laxis_binding_name_length
.hidden laxis_binding_name_length
.set laxis_binding_name_length,laxis_reader_storage_name_length
.hidden laxis_reader_storage_name_length
.global laxis_binding_name_address
.hidden laxis_binding_name_address
.set laxis_binding_name_address,laxis_reader_storage_name_address
.hidden laxis_reader_storage_name_address
.global laxis_binding_symbol_slot_count
.hidden laxis_binding_symbol_slot_count
.set laxis_binding_symbol_slot_count,laxis_reader_storage_symbol_slot_count
.hidden laxis_reader_storage_symbol_slot_count
.global laxis_binding_symbol_allocate
.hidden laxis_binding_symbol_allocate
.set laxis_binding_symbol_allocate,laxis_reader_storage_symbol_allocate
.hidden laxis_reader_storage_symbol_allocate
.global laxis_binding_symbol_equal
.hidden laxis_binding_symbol_equal
.set laxis_binding_symbol_equal,laxis_reader_storage_symbol_equal
.hidden laxis_reader_storage_symbol_equal
.global laxis_binding_name_equal
.hidden laxis_binding_name_equal
.set laxis_binding_name_equal,laxis_reader_storage_name_equal
.hidden laxis_reader_storage_name_equal
