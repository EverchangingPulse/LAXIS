.text
.p2align 2
.weak laxis_reader_studio_sparse_observe_queue
.global laxis_native_sparse_queue_observe
.hidden laxis_native_sparse_queue_observe
.type laxis_native_sparse_queue_observe,%function
laxis_native_sparse_queue_observe:
    adrp x9, :got:laxis_reader_studio_sparse_observe_queue
    ldr x9, [x9, :got_lo12:laxis_reader_studio_sparse_observe_queue]
    cbz x9, 1f
    br x9
1:
    mov x0, #-52
    ret
.size laxis_native_sparse_queue_observe, .-laxis_native_sparse_queue_observe
.text
.p2align 2
.global laxis_reader_native_scan
.type laxis_reader_native_scan,%function
laxis_reader_native_scan:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_scan_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_scan_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_descriptor_arity
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_scan_tlqf
    movz x0, #0
    b .Llaxis_reader_native_scan_tlqj
.Llaxis_reader_native_scan_tlqf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #33
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_scan_tlqj:
    cbz x0, .Llaxis_reader_native_scan_tlf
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_native_scan_body
.Llaxis_reader_native_scan_tlf:
    movz x0, #0
    b .Llaxis_reader_native_scan_body_return
.Llaxis_reader_native_scan_f:
    movz x0, #1
    b .Llaxis_reader_native_scan_body_return
.Llaxis_reader_native_scan_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_scan, .-laxis_reader_native_scan
.p2align 2
.global laxis_reader_native_install
.type laxis_reader_native_install,%function
laxis_reader_native_install:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_install_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_install_qf
    movz x0, #0
    b .Llaxis_reader_native_install_qj
.Llaxis_reader_native_install_qf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_install_qef
    movz x0, #0
    b .Llaxis_reader_native_install_qej
.Llaxis_reader_native_install_qef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    movk x0, #1, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_install_qej:
.Llaxis_reader_native_install_qj:
    cbz x0, .Llaxis_reader_native_install_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_installed
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_install_tqf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_pristine
    add sp, sp, #16
    b .Llaxis_reader_native_install_tqj
.Llaxis_reader_native_install_tqf:
    movz x0, #0
.Llaxis_reader_native_install_tqj:
    cbz x0, .Llaxis_reader_native_install_tf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_scan
    add sp, sp, #48
    cbz x0, .Llaxis_reader_native_install_ttf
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
    bl laxis_native_store_catalogue
    add sp, sp, #48
    b .Llaxis_reader_native_install_body_return
.Llaxis_reader_native_install_ttf:
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_install_body_return
.Llaxis_reader_native_install_tf:
    movz x0, #65486
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_install_body_return
.Llaxis_reader_native_install_f:
    movz x0, #65486
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_install_body_return
.Llaxis_reader_native_install_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_install, .-laxis_reader_native_install
.p2align 2
.global laxis_reader_native_index_valid
.type laxis_reader_native_index_valid,%function
laxis_reader_native_index_valid:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_index_valid_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_index_valid_f
    movz x0, #0
    b .Llaxis_reader_native_index_valid_body_return
.Llaxis_reader_native_index_valid_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_installed
    add sp, sp, #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_native_index_valid_body_return
.Llaxis_reader_native_index_valid_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_index_valid, .-laxis_reader_native_index_valid
.p2align 2
.global laxis_reader_native_callable_arity
.type laxis_reader_native_callable_arity,%function
laxis_reader_native_callable_arity:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_callable_arity_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_slot_index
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
    bl laxis_reader_native_index_valid
    add sp, sp, #32
    cbz x0, .Llaxis_reader_native_callable_arity_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arity
    add sp, sp, #32
    b .Llaxis_reader_native_callable_arity_body_return
.Llaxis_reader_native_callable_arity_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_closure_arity
    add sp, sp, #32
    b .Llaxis_reader_native_callable_arity_body_return
.Llaxis_reader_native_callable_arity_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_callable_arity, .-laxis_reader_native_callable_arity
.p2align 2
.global laxis_reader_native_make
.type laxis_reader_native_make,%function
laxis_reader_native_make:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_make_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_index_valid
    add sp, sp, #32
    cbz x0, .Llaxis_reader_native_make_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_slot_new
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_make_tlf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_make_body_return
.Llaxis_reader_native_make_tlf:
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_native_make_body_return
.Llaxis_reader_native_make_f:
    movz x0, #65486
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_make_body_return
.Llaxis_reader_native_make_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_make, .-laxis_reader_native_make
.p2align 2
.global laxis_reader_native_args_valid
.type laxis_reader_native_args_valid,%function
laxis_reader_native_args_valid:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_args_valid_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_args_valid_f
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
    bl laxis_native_arg_kind
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_args_valid_tf
    movz x0, #0
    b .Llaxis_reader_native_args_valid_body_return
.Llaxis_reader_native_args_valid_tf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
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
    b .Llaxis_reader_native_args_valid_body
.Llaxis_reader_native_args_valid_f:
    movz x0, #1
    b .Llaxis_reader_native_args_valid_body_return
.Llaxis_reader_native_args_valid_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_args_valid, .-laxis_reader_native_args_valid
.p2align 2
.global laxis_reader_native_checked_result
.type laxis_reader_native_checked_result,%function
laxis_reader_native_checked_result:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_checked_result_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_checked_result_f
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_native_checked_result_body_return
.Llaxis_reader_native_checked_result_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_checked_result_ef
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_checked_result_body_return
.Llaxis_reader_native_checked_result_ef:
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_native_checked_result_body_return
.Llaxis_reader_native_checked_result_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_checked_result, .-laxis_reader_native_checked_result
.p2align 2
.global laxis_reader_native_initialize
.type laxis_reader_native_initialize,%function
laxis_reader_native_initialize:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_initialize_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_index_valid
    add sp, sp, #32
    cbz x0, .Llaxis_reader_native_initialize_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arity
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_initialize_tf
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
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_dispatch
    add sp, sp, #64
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_checked_result
    add sp, sp, #32
    b .Llaxis_reader_native_initialize_body_return
.Llaxis_reader_native_initialize_tf:
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_initialize_body_return
.Llaxis_reader_native_initialize_f:
    movz x0, #65486
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_initialize_body_return
.Llaxis_reader_native_initialize_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_initialize, .-laxis_reader_native_initialize
.p2align 2
.global laxis_reader_native_apply_closure
.type laxis_reader_native_apply_closure,%function
laxis_reader_native_apply_closure:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_apply_closure_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_closure_arity
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_apply_closure_lqf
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
    cbz x0, .Llaxis_reader_native_apply_closure_lqtf
    movz x0, #1
    b .Llaxis_reader_native_apply_closure_lqtj
.Llaxis_reader_native_apply_closure_lqtf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_apply_closure_lqtef
    movz x0, #0
    b .Llaxis_reader_native_apply_closure_lqtej
.Llaxis_reader_native_apply_closure_lqtef:
    movz x0, #1
.Llaxis_reader_native_apply_closure_lqtej:
.Llaxis_reader_native_apply_closure_lqtj:
    b .Llaxis_reader_native_apply_closure_lqj
.Llaxis_reader_native_apply_closure_lqf:
    movz x0, #0
.Llaxis_reader_native_apply_closure_lqj:
    cbz x0, .Llaxis_reader_native_apply_closure_lf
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
    cbz x0, .Llaxis_reader_native_apply_closure_ltqqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_apply_closure_ltqqtf
    movz x0, #0
    b .Llaxis_reader_native_apply_closure_ltqqtj
.Llaxis_reader_native_apply_closure_ltqqtf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #33
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_apply_closure_ltqqtj:
    b .Llaxis_reader_native_apply_closure_ltqqj
.Llaxis_reader_native_apply_closure_ltqqf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_apply_closure_ltqqj:
    cbz x0, .Llaxis_reader_native_apply_closure_ltqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_apply_closure_ltqtf
    movz x0, #1
    b .Llaxis_reader_native_apply_closure_ltqtj
.Llaxis_reader_native_apply_closure_ltqtf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_apply_closure_ltqtef
    movz x0, #0
    b .Llaxis_reader_native_apply_closure_ltqtej
.Llaxis_reader_native_apply_closure_ltqtef:
    movz x0, #1
.Llaxis_reader_native_apply_closure_ltqtej:
.Llaxis_reader_native_apply_closure_ltqtj:
    b .Llaxis_reader_native_apply_closure_ltqj
.Llaxis_reader_native_apply_closure_ltqf:
    movz x0, #0
.Llaxis_reader_native_apply_closure_ltqj:
    cbz x0, .Llaxis_reader_native_apply_closure_ltf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_args_valid
    add sp, sp, #64
    cbz x0, .Llaxis_reader_native_apply_closure_lttf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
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
    bl laxis_native_closure_dispatch
    add sp, sp, #64
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_checked_result
    add sp, sp, #32
    b .Llaxis_reader_native_apply_closure_body_return
.Llaxis_reader_native_apply_closure_lttf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_apply_closure_body_return
.Llaxis_reader_native_apply_closure_ltf:
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_apply_closure_body_return
.Llaxis_reader_native_apply_closure_lf:
    movz x0, #65486
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_apply_closure_body_return
.Llaxis_reader_native_apply_closure_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_apply_closure, .-laxis_reader_native_apply_closure
.p2align 2
.global laxis_reader_native_apply
.type laxis_reader_native_apply,%function
laxis_reader_native_apply:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_apply_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_slot_index
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_index_valid
    add sp, sp, #32
    cbz x0, .Llaxis_reader_native_apply_lqf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_apply_lqtf
    movz x0, #1
    b .Llaxis_reader_native_apply_lqtj
.Llaxis_reader_native_apply_lqtf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_apply_lqtj:
    b .Llaxis_reader_native_apply_lqj
.Llaxis_reader_native_apply_lqf:
    movz x0, #0
.Llaxis_reader_native_apply_lqj:
    cbz x0, .Llaxis_reader_native_apply_lf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arity
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_apply_ltqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_apply_ltqtf
    movz x0, #1
    b .Llaxis_reader_native_apply_ltqtj
.Llaxis_reader_native_apply_ltqtf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_apply_ltqtef
    movz x0, #0
    b .Llaxis_reader_native_apply_ltqtej
.Llaxis_reader_native_apply_ltqtef:
    movz x0, #1
.Llaxis_reader_native_apply_ltqtej:
.Llaxis_reader_native_apply_ltqtj:
    b .Llaxis_reader_native_apply_ltqj
.Llaxis_reader_native_apply_ltqf:
    movz x0, #0
.Llaxis_reader_native_apply_ltqj:
    cbz x0, .Llaxis_reader_native_apply_ltf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_args_valid
    add sp, sp, #64
    cbz x0, .Llaxis_reader_native_apply_lttf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    bl laxis_native_dispatch
    add sp, sp, #64
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_checked_result
    add sp, sp, #32
    b .Llaxis_reader_native_apply_body_return
.Llaxis_reader_native_apply_lttf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_apply_body_return
.Llaxis_reader_native_apply_ltf:
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_apply_body_return
.Llaxis_reader_native_apply_lf:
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
    bl laxis_reader_native_apply_closure
    add sp, sp, #80
    b .Llaxis_reader_native_apply_body_return
.Llaxis_reader_native_apply_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_apply, .-laxis_reader_native_apply
.p2align 2
.global laxis_reader_native_value_truth
.type laxis_reader_native_value_truth,%function
laxis_reader_native_value_truth:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_value_truth_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_value_truth_lf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_value_truth_body_return
.Llaxis_reader_native_value_truth_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_value_truth_lef
    movz x0, #0
    b .Llaxis_reader_native_value_truth_body_return
.Llaxis_reader_native_value_truth_lef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_value_truth_leef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_value_truth_leetf
    movz x0, #0
    b .Llaxis_reader_native_value_truth_body_return
.Llaxis_reader_native_value_truth_leetf:
    movz x0, #1
    b .Llaxis_reader_native_value_truth_body_return
.Llaxis_reader_native_value_truth_leef:
    movz x0, #1
    b .Llaxis_reader_native_value_truth_body_return
.Llaxis_reader_native_value_truth_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_value_truth, .-laxis_reader_native_value_truth
.p2align 2
.global laxis_reader_native_not
.type laxis_reader_native_not,%function
laxis_reader_native_not:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_not_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_value_truth
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_not_lf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_native_not_body_return
.Llaxis_reader_native_not_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_not_body_return
.Llaxis_reader_native_not_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_not, .-laxis_reader_native_not
.p2align 2
.global laxis_reader_native_read_car
.type laxis_reader_native_read_car,%function
laxis_reader_native_read_car:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_read_car_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_read_car_lf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_read_car_body_return
.Llaxis_reader_native_read_car_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_native_read_car_body_return
.Llaxis_reader_native_read_car_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_read_car, .-laxis_reader_native_read_car
.p2align 2
.global laxis_reader_native_read_cdr
.type laxis_reader_native_read_cdr,%function
laxis_reader_native_read_cdr:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_read_cdr_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_read_cdr_lf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_read_cdr_body_return
.Llaxis_reader_native_read_cdr_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_native_read_cdr_body_return
.Llaxis_reader_native_read_cdr_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_read_cdr, .-laxis_reader_native_read_cdr
.p2align 2
.global laxis_reader_native_pred_null
.type laxis_reader_native_pred_null,%function
laxis_reader_native_pred_null:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_pred_null_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_pred_null_cbaf
    movz x0, #1
    b .Llaxis_reader_native_pred_null_cbaj
.Llaxis_reader_native_pred_null_cbaf:
    movz x0, #0
.Llaxis_reader_native_pred_null_cbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_pred_null_body_return
.Llaxis_reader_native_pred_null_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_pred_null, .-laxis_reader_native_pred_null
.p2align 2
.global laxis_reader_native_pred_cons
.type laxis_reader_native_pred_cons,%function
laxis_reader_native_pred_cons:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_pred_cons_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_pred_cons_lf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_pred_cons_body_return
.Llaxis_reader_native_pred_cons_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_pred_cons_lecbaf
    movz x0, #1
    b .Llaxis_reader_native_pred_cons_lecbaj
.Llaxis_reader_native_pred_cons_lecbaf:
    movz x0, #0
.Llaxis_reader_native_pred_cons_lecbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_pred_cons_body_return
.Llaxis_reader_native_pred_cons_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_pred_cons, .-laxis_reader_native_pred_cons
.p2align 2
.global laxis_reader_native_identity_equal
.type laxis_reader_native_identity_equal,%function
laxis_reader_native_identity_equal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_identity_equal_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_identity_equal_qf
    movz x0, #1
    b .Llaxis_reader_native_identity_equal_qj
.Llaxis_reader_native_identity_equal_qf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_identity_equal_qj:
    cbz x0, .Llaxis_reader_native_identity_equal_f
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_identity_equal_body_return
.Llaxis_reader_native_identity_equal_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_identity_equal_ef
    movz x0, #1
    b .Llaxis_reader_native_identity_equal_body_return
.Llaxis_reader_native_identity_equal_ef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_identity_equal_eef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_identity_equal_eetf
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
    bl laxis_native_text_equal
    add sp, sp, #48
    b .Llaxis_reader_native_identity_equal_body_return
.Llaxis_reader_native_identity_equal_eetf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_identity_equal_eeteqf
    movz x0, #1
    b .Llaxis_reader_native_identity_equal_eeteqj
.Llaxis_reader_native_identity_equal_eeteqf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_identity_equal_eeteqj:
    cbz x0, .Llaxis_reader_native_identity_equal_eetef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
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
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_identity_equal_body_return
.Llaxis_reader_native_identity_equal_eetef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_identity_equal_eeteef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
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
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_f64_eq
    add sp, sp, #32
    b .Llaxis_reader_native_identity_equal_body_return
.Llaxis_reader_native_identity_equal_eeteef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_identity_equal_eeteeef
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
    bl laxis_native_bigint_equal
    add sp, sp, #48
    b .Llaxis_reader_native_identity_equal_body_return
.Llaxis_reader_native_identity_equal_eeteeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_identity_equal_eeteeeef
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
    bl laxis_reader_native_scoped_symbol_equal
    add sp, sp, #48
    b .Llaxis_reader_native_identity_equal_body_return
.Llaxis_reader_native_identity_equal_eeteeeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #14
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_identity_equal_body_return
.Llaxis_reader_native_identity_equal_eef:
    movz x0, #0
    b .Llaxis_reader_native_identity_equal_body_return
.Llaxis_reader_native_identity_equal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_identity_equal, .-laxis_reader_native_identity_equal
.p2align 2
.global laxis_reader_native_value_eq
.type laxis_reader_native_value_eq,%function
laxis_reader_native_value_eq:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_value_eq_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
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
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_identity_equal
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_value_eq_llf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_value_eq_body_return
.Llaxis_reader_native_value_eq_llf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_value_eq_body_return
.Llaxis_reader_native_value_eq_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_value_eq, .-laxis_reader_native_value_eq
.p2align 2
.global laxis_reader_native_structural_count
.type laxis_reader_native_structural_count,%function
laxis_reader_native_structural_count:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_structural_count_body:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_structural_count_qf
    movz x0, #1
    b .Llaxis_reader_native_structural_count_qj
.Llaxis_reader_native_structural_count_qf:
    movz x0, #256
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_structural_count_qj:
    cbz x0, .Llaxis_reader_native_structural_count_f
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_structural_count_body_return
.Llaxis_reader_native_structural_count_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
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
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_structural_count_elqf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_structural_count_elqtf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_structural_count_elqtj
.Llaxis_reader_native_structural_count_elqtf:
    movz x0, #0
.Llaxis_reader_native_structural_count_elqtj:
    b .Llaxis_reader_native_structural_count_elqj
.Llaxis_reader_native_structural_count_elqf:
    movz x0, #0
.Llaxis_reader_native_structural_count_elqj:
    cbz x0, .Llaxis_reader_native_structural_count_elf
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
    bl laxis_arena_car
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
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_structural_count
    add sp, sp, #80
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_structural_count_eltlf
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
    bl laxis_arena_cdr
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
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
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
    b .Llaxis_reader_native_structural_count_body
.Llaxis_reader_native_structural_count_eltlf:
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_native_structural_count_body_return
.Llaxis_reader_native_structural_count_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_identity_equal
    add sp, sp, #80
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_structural_count_elelf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_native_structural_count_body_return
.Llaxis_reader_native_structural_count_elelf:
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_native_structural_count_body_return
.Llaxis_reader_native_structural_count_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_structural_count, .-laxis_reader_native_structural_count
.p2align 2
.global laxis_reader_native_require_scalar_kind
.type laxis_reader_native_require_scalar_kind,%function
laxis_reader_native_require_scalar_kind:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_require_scalar_kind_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_require_scalar_kind_f
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_native_require_scalar_kind_body_return
.Llaxis_reader_native_require_scalar_kind_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_require_scalar_kind_body_return
.Llaxis_reader_native_require_scalar_kind_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_require_scalar_kind, .-laxis_reader_native_require_scalar_kind
.p2align 2
.global laxis_reader_native_test_equal
.type laxis_reader_native_test_equal,%function
laxis_reader_native_test_equal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_test_equal_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #1
    movk x0, #16, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_structural_count
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_test_equal_lf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_test_equal_body_return
.Llaxis_reader_native_test_equal_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_test_equal_body_return
.Llaxis_reader_native_test_equal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_test_equal, .-laxis_reader_native_test_equal
.p2align 2
.global laxis_reader_native_big_word_digits
.type laxis_reader_native_big_word_digits,%function
laxis_reader_native_big_word_digits:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_big_word_digits_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_big_word_digits_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_bigint_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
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
    bl laxis_native_word_byte
    add sp, sp, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_big_word_digits_tf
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
    add x0, x9, x0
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
    b .Llaxis_reader_native_big_word_digits_body
.Llaxis_reader_native_big_word_digits_tf:
    movz x0, #0
    b .Llaxis_reader_native_big_word_digits_body_return
.Llaxis_reader_native_big_word_digits_f:
    movz x0, #1
    b .Llaxis_reader_native_big_word_digits_body_return
.Llaxis_reader_native_big_word_digits_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_big_word_digits, .-laxis_reader_native_big_word_digits
.p2align 2
.global laxis_reader_native_big_word_equal
.type laxis_reader_native_big_word_equal,%function
laxis_reader_native_big_word_equal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_big_word_equal_body:
    movz x0, #8
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_width
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_big_word_equal_f
    movz x0, #0
    b .Llaxis_reader_native_big_word_equal_body_return
.Llaxis_reader_native_big_word_equal_f:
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_big_word_digits
    add sp, sp, #64
    b .Llaxis_reader_native_big_word_equal_body_return
.Llaxis_reader_native_big_word_equal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_big_word_equal, .-laxis_reader_native_big_word_equal
.p2align 2
.global laxis_reader_native_numeric_equal_raw
.type laxis_reader_native_numeric_equal_raw,%function
laxis_reader_native_numeric_equal_raw:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_numeric_equal_raw_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_numeric_equal_raw_qf
    movz x0, #1
    b .Llaxis_reader_native_numeric_equal_raw_qj
.Llaxis_reader_native_numeric_equal_raw_qf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_numeric_equal_raw_qj:
    cbz x0, .Llaxis_reader_native_numeric_equal_raw_f
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_numeric_equal_raw_body_return
.Llaxis_reader_native_numeric_equal_raw_f:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_numeric_equal_raw_ef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_numeric_equal_raw_etf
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
    movz x0, #1
    movk x0, #16, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_structural_count
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_numeric_equal_raw_ettlf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_numeric_equal_raw_body_return
.Llaxis_reader_native_numeric_equal_raw_ettlf:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_native_numeric_equal_raw_body_return
.Llaxis_reader_native_numeric_equal_raw_etf:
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
    bl laxis_reader_native_identity_equal
    add sp, sp, #80
    b .Llaxis_reader_native_numeric_equal_raw_body_return
.Llaxis_reader_native_numeric_equal_raw_ef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_numeric_equal_raw_eef
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_numeric_equal_raw_eetf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_big_word_equal
    add sp, sp, #48
    b .Llaxis_reader_native_numeric_equal_raw_body_return
.Llaxis_reader_native_numeric_equal_raw_eetf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_numeric_equal_raw_eetef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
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
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_word_float_eq
    add sp, sp, #32
    b .Llaxis_reader_native_numeric_equal_raw_body_return
.Llaxis_reader_native_numeric_equal_raw_eetef:
    movz x0, #0
    b .Llaxis_reader_native_numeric_equal_raw_body_return
.Llaxis_reader_native_numeric_equal_raw_eef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_numeric_equal_raw_eeef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    b .Llaxis_reader_native_numeric_equal_raw_body
.Llaxis_reader_native_numeric_equal_raw_eeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_numeric_equal_raw_eeeeqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_numeric_equal_raw_eeeeqj
.Llaxis_reader_native_numeric_equal_raw_eeeeqf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_numeric_equal_raw_eeeeqef
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_numeric_equal_raw_eeeeqej
.Llaxis_reader_native_numeric_equal_raw_eeeeqef:
    movz x0, #0
.Llaxis_reader_native_numeric_equal_raw_eeeeqej:
.Llaxis_reader_native_numeric_equal_raw_eeeeqj:
    cbz x0, .Llaxis_reader_native_numeric_equal_raw_eeeef
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_numeric_equal_raw_body_return
.Llaxis_reader_native_numeric_equal_raw_eeeef:
    movz x0, #0
    b .Llaxis_reader_native_numeric_equal_raw_body_return
.Llaxis_reader_native_numeric_equal_raw_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_numeric_equal_raw, .-laxis_reader_native_numeric_equal_raw
.p2align 2
.global laxis_reader_native_numeric_equal
.type laxis_reader_native_numeric_equal,%function
laxis_reader_native_numeric_equal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_numeric_equal_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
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
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_numeric_equal_raw
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_numeric_equal_llf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_numeric_equal_body_return
.Llaxis_reader_native_numeric_equal_llf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_numeric_equal_body_return
.Llaxis_reader_native_numeric_equal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_numeric_equal, .-laxis_reader_native_numeric_equal
.p2align 2
.global laxis_reader_native_at_walk
.type laxis_reader_native_at_walk,%function
laxis_reader_native_at_walk:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_native_at_walk_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_at_walk_f
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_at_walk_tf
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_at_walk_ttf
    movz x0, #65478
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_at_walk_body_return
.Llaxis_reader_native_at_walk_ttf:
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_at_walk_body_return
.Llaxis_reader_native_at_walk_tf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_at_walk_body_return
.Llaxis_reader_native_at_walk_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_at_walk_ef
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
    bl laxis_arena_cdr
    add sp, sp, #32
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
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_at_walk_etcbbbbbaf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    b .Llaxis_reader_native_at_walk_etcbbbbbaj
.Llaxis_reader_native_at_walk_etcbbbbbaf:
    sub x9, x29, #96
    ldr x0, [x9]
.Llaxis_reader_native_at_walk_etcbbbbbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    sub sp, x29, #96
    b .Llaxis_reader_native_at_walk_body
.Llaxis_reader_native_at_walk_ef:
    movz x0, #65479
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_at_walk_body_return
.Llaxis_reader_native_at_walk_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_at_walk, .-laxis_reader_native_at_walk
.p2align 2
.global laxis_reader_native_value_at
.type laxis_reader_native_value_at,%function
laxis_reader_native_value_at:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_value_at_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_value_at_llcbbaf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    b .Llaxis_reader_native_value_at_llcbbaj
.Llaxis_reader_native_value_at_llcbbaf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
.Llaxis_reader_native_value_at_llcbbaj:
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_native_at_walk
    add sp, sp, #96
    b .Llaxis_reader_native_value_at_body_return
.Llaxis_reader_native_value_at_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_value_at, .-laxis_reader_native_value_at
.p2align 2
.global laxis_reader_native_big_digit
.type laxis_reader_native_big_digit,%function
laxis_reader_native_big_digit:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_big_digit_body:
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_native_big_digit_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_word_byte
    add sp, sp, #48
    b .Llaxis_reader_native_big_digit_body_return
.Llaxis_reader_native_big_digit_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_bigint_byte
    add sp, sp, #48
    b .Llaxis_reader_native_big_digit_body_return
.Llaxis_reader_native_big_digit_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_big_digit, .-laxis_reader_native_big_digit
.p2align 2
.global laxis_reader_native_big_add_bytes
.type laxis_reader_native_big_add_bytes,%function
laxis_reader_native_big_add_bytes:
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
.Llaxis_reader_native_big_add_bytes_body:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_big_add_bytes_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_big_digit
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_big_digit
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_big_add_bytes_tlqf
    movz x0, #1
    b .Llaxis_reader_native_big_add_bytes_tlqj
.Llaxis_reader_native_big_add_bytes_tlqf:
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_big_add_bytes_tlqj:
    cbz x0, .Llaxis_reader_native_big_add_bytes_tlf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_big_add_bytes_body_return
.Llaxis_reader_native_big_add_bytes_tlf:
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    and x0, x9, x0
    cbz x0, .Llaxis_reader_native_big_add_bytes_tlevlrf
    movz x0, #255
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_native_big_add_bytes_tlevlrj
.Llaxis_reader_native_big_add_bytes_tlevlrf:
    sub x9, x29, #160
    ldr x0, [x9]
.Llaxis_reader_native_big_add_bytes_tlevlrj:
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #256
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_big_add_bytes_tlelvf
    movz x0, #0
    b .Llaxis_reader_native_big_add_bytes_tlelvj
.Llaxis_reader_native_big_add_bytes_tlelvf:
    movz x0, #1
.Llaxis_reader_native_big_add_bytes_tlelvj:
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #256
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_bigint_store
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_big_add_bytes_tlellf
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
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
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
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    stur x6, [x29, #-112]
    stur x7, [x29, #-128]
    sub sp, x29, #128
    b .Llaxis_reader_native_big_add_bytes_body
.Llaxis_reader_native_big_add_bytes_tlellf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_big_add_bytes_body_return
.Llaxis_reader_native_big_add_bytes_f:
    movz x0, #0
    b .Llaxis_reader_native_big_add_bytes_body_return
.Llaxis_reader_native_big_add_bytes_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_big_add_bytes, .-laxis_reader_native_big_add_bytes
.p2align 2
.global laxis_reader_native_big_normal_width
.type laxis_reader_native_big_normal_width,%function
laxis_reader_native_big_normal_width:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_big_normal_width_body:
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_big_normal_width_f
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
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_load
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_load
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_big_normal_width_tlqf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #128
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_native_big_normal_width_tlqj
.Llaxis_reader_native_big_normal_width_tlqf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #255
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_big_normal_width_tlqef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #128
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_big_normal_width_tlqetf
    movz x0, #0
    b .Llaxis_reader_native_big_normal_width_tlqetj
.Llaxis_reader_native_big_normal_width_tlqetf:
    movz x0, #1
.Llaxis_reader_native_big_normal_width_tlqetj:
    b .Llaxis_reader_native_big_normal_width_tlqej
.Llaxis_reader_native_big_normal_width_tlqef:
    movz x0, #0
.Llaxis_reader_native_big_normal_width_tlqej:
.Llaxis_reader_native_big_normal_width_tlqj:
    cbz x0, .Llaxis_reader_native_big_normal_width_tlf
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
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    sub sp, x29, #32
    b .Llaxis_reader_native_big_normal_width_body
.Llaxis_reader_native_big_normal_width_tlf:
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_native_big_normal_width_body_return
.Llaxis_reader_native_big_normal_width_f:
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_native_big_normal_width_body_return
.Llaxis_reader_native_big_normal_width_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_big_normal_width, .-laxis_reader_native_big_normal_width
.p2align 2
.global laxis_reader_native_big_add_or_sub
.type laxis_reader_native_big_add_or_sub,%function
laxis_reader_native_big_add_or_sub:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_native_big_add_or_sub_body:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_big_add_or_sub_vf
    movz x0, #8
    b .Llaxis_reader_native_big_add_or_sub_vj
.Llaxis_reader_native_big_add_or_sub_vf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_width
    add sp, sp, #32
.Llaxis_reader_native_big_add_or_sub_vj:
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_big_add_or_sub_vnf
    movz x0, #8
    b .Llaxis_reader_native_big_add_or_sub_vnj
.Llaxis_reader_native_big_add_or_sub_vnf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_width
    add sp, sp, #32
.Llaxis_reader_native_big_add_or_sub_vnj:
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_big_add_or_sub_lvrf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_native_big_add_or_sub_lvrj
.Llaxis_reader_native_big_add_or_sub_lvrf:
    sub x9, x29, #128
    ldr x0, [x9]
.Llaxis_reader_native_big_add_or_sub_lvrj:
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_bigint_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_big_add_or_sub_lllf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_big_add_or_sub_body_return
.Llaxis_reader_native_big_add_or_sub_lllf:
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
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_big_add_or_sub_lllevcbbballf
    movz x0, #1
    b .Llaxis_reader_native_big_add_or_sub_lllevcbbballj
.Llaxis_reader_native_big_add_or_sub_lllevcbbballf:
    movz x0, #0
.Llaxis_reader_native_big_add_or_sub_lllevcbbballj:
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_big_add_or_sub_lllevcbbbalrf
    movz x0, #2
    b .Llaxis_reader_native_big_add_or_sub_lllevcbbbalrj
.Llaxis_reader_native_big_add_or_sub_lllevcbbbalrf:
    movz x0, #0
.Llaxis_reader_native_big_add_or_sub_lllevcbbbalrj:
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_native_big_add_or_sub_lllevcbbbarf
    movz x0, #4
    b .Llaxis_reader_native_big_add_or_sub_lllevcbbbarj
.Llaxis_reader_native_big_add_or_sub_lllevcbbbarf:
    movz x0, #0
.Llaxis_reader_native_big_add_or_sub_lllevcbbbarj:
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #160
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
    bl laxis_reader_native_big_add_bytes
    add sp, sp, #128
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_big_add_or_sub_lllelcbaf
    sub x9, x29, #192
    ldr x0, [x9]
    b .Llaxis_reader_native_big_add_or_sub_lllelcbaj
.Llaxis_reader_native_big_add_or_sub_lllelcbaf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_big_normal_width
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_box_bigint
    add sp, sp, #48
.Llaxis_reader_native_big_add_or_sub_lllelcbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_release
    add sp, sp, #32
    b .Llaxis_reader_native_big_add_or_sub_body_return
.Llaxis_reader_native_big_add_or_sub_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_big_add_or_sub, .-laxis_reader_native_big_add_or_sub
.p2align 2
.global laxis_reader_native_add_supported
.type laxis_reader_native_add_supported,%function
laxis_reader_native_add_supported:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_native_add_supported_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_add_supported_f
    movz x0, #1
    b .Llaxis_reader_native_add_supported_body_return
.Llaxis_reader_native_add_supported_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_add_supported_body_return
.Llaxis_reader_native_add_supported_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_add_supported, .-laxis_reader_native_add_supported
.p2align 2
.global laxis_reader_native_value_add_or_sub
.type laxis_reader_native_value_add_or_sub,%function
laxis_reader_native_value_add_or_sub:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_value_add_or_sub_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_value_add_or_sub_llqf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_value_add_or_sub_llqtf
    movz x0, #1
    b .Llaxis_reader_native_value_add_or_sub_llqtj
.Llaxis_reader_native_value_add_or_sub_llqtf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_value_add_or_sub_llqtj:
    b .Llaxis_reader_native_value_add_or_sub_llqj
.Llaxis_reader_native_value_add_or_sub_llqf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_value_add_or_sub_llqef
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_value_add_or_sub_llqej
.Llaxis_reader_native_value_add_or_sub_llqef:
    movz x0, #0
.Llaxis_reader_native_value_add_or_sub_llqej:
.Llaxis_reader_native_value_add_or_sub_llqj:
    cbz x0, .Llaxis_reader_native_value_add_or_sub_llf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    bl laxis_reader_native_big_add_or_sub
    add sp, sp, #112
    b .Llaxis_reader_native_value_add_or_sub_body_return
.Llaxis_reader_native_value_add_or_sub_llf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_native_add_supported
    add sp, sp, #16
    cbz x0, .Llaxis_reader_native_value_add_or_sub_lleqf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_native_add_supported
    add sp, sp, #16
    b .Llaxis_reader_native_value_add_or_sub_lleqj
.Llaxis_reader_native_value_add_or_sub_lleqf:
    movz x0, #0
.Llaxis_reader_native_value_add_or_sub_lleqj:
    cbz x0, .Llaxis_reader_native_value_add_or_sub_llef
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_value_add_or_sub_lletlqf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_value_add_or_sub_lletlqj
.Llaxis_reader_native_value_add_or_sub_lletlqf:
    movz x0, #0
.Llaxis_reader_native_value_add_or_sub_lletlqj:
    cbz x0, .Llaxis_reader_native_value_add_or_sub_lletlf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_native_value_add_or_sub_lletltcbaf
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_native_value_add_or_sub_lletltcbaj
.Llaxis_reader_native_value_add_or_sub_lletltcbaf:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
.Llaxis_reader_native_value_add_or_sub_lletltcbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    b .Llaxis_reader_native_value_add_or_sub_body_return
.Llaxis_reader_native_value_add_or_sub_lletlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_native_add_real
    add sp, sp, #96
    b .Llaxis_reader_native_value_add_or_sub_body_return
.Llaxis_reader_native_value_add_or_sub_llef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_value_add_or_sub_body_return
.Llaxis_reader_native_value_add_or_sub_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_value_add_or_sub, .-laxis_reader_native_value_add_or_sub
.p2align 2
.global laxis_reader_native_value_add
.type laxis_reader_native_value_add,%function
laxis_reader_native_value_add:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_value_add_body:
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_value_add_or_sub
    add sp, sp, #64
    b .Llaxis_reader_native_value_add_body_return
.Llaxis_reader_native_value_add_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_value_add, .-laxis_reader_native_value_add
.p2align 2
.global laxis_reader_native_value_sub
.type laxis_reader_native_value_sub,%function
laxis_reader_native_value_sub:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_value_sub_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_value_add_or_sub
    add sp, sp, #64
    b .Llaxis_reader_native_value_sub_body_return
.Llaxis_reader_native_value_sub_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_value_sub, .-laxis_reader_native_value_sub
.p2align 2
.global laxis_reader_native_text_digits
.type laxis_reader_native_text_digits,%function
laxis_reader_native_text_digits:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_text_digits_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_word_div10
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_digits_lvf
    movz x0, #0
    b .Llaxis_reader_native_text_digits_lvj
.Llaxis_reader_native_text_digits_lvf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_text_digits
    add sp, sp, #32
.Llaxis_reader_native_text_digits_lvj:
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_digits_llf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_text_digits_body_return
.Llaxis_reader_native_text_digits_llf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    b .Llaxis_reader_native_text_digits_body_return
.Llaxis_reader_native_text_digits_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_digits, .-laxis_reader_native_text_digits
.p2align 2
.global laxis_reader_native_text_word
.type laxis_reader_native_text_word,%function
laxis_reader_native_text_word:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_text_word_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_word_vf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #45
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    b .Llaxis_reader_native_text_word_vj
.Llaxis_reader_native_text_word_vf:
    movz x0, #0
.Llaxis_reader_native_text_word_vj:
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_word_lf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_native_text_word_body_return
.Llaxis_reader_native_text_word_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_word_lecbaf
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_native_text_word_lecbaj
.Llaxis_reader_native_text_word_lecbaf:
    sub x9, x29, #32
    ldr x0, [x9]
.Llaxis_reader_native_text_word_lecbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_text_digits
    add sp, sp, #32
    b .Llaxis_reader_native_text_word_body_return
.Llaxis_reader_native_text_word_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_word, .-laxis_reader_native_text_word
.p2align 2
.global laxis_reader_native_text_word_list_tail
.type laxis_reader_native_text_word_list_tail,%function
laxis_reader_native_text_word_list_tail:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_text_word_list_tail_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_word_list_tail_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #41
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    b .Llaxis_reader_native_text_word_list_tail_body_return
.Llaxis_reader_native_text_word_list_tail_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_word_list_tail_ef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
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
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_word_list_tail_etlf
    sub x9, x29, #64
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_native_text_word_list_tail_etltvf
    movz x0, #0
    b .Llaxis_reader_native_text_word_list_tail_etltvj
.Llaxis_reader_native_text_word_list_tail_etltvf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
.Llaxis_reader_native_text_word_list_tail_etltvj:
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_word_list_tail_etltlf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_text_word_list_tail_body_return
.Llaxis_reader_native_text_word_list_tail_etltlf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_text_word
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_word_list_tail_etltlelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_native_text_word_list_tail_body_return
.Llaxis_reader_native_text_word_list_tail_etltlelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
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
    b .Llaxis_reader_native_text_word_list_tail_body
.Llaxis_reader_native_text_word_list_tail_etlf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_word_list_tail_body_return
.Llaxis_reader_native_text_word_list_tail_ef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_word_list_tail_body_return
.Llaxis_reader_native_text_word_list_tail_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_word_list_tail, .-laxis_reader_native_text_word_list_tail
.p2align 2
.global laxis_reader_native_text_word_list
.type laxis_reader_native_text_word_list,%function
laxis_reader_native_text_word_list:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_text_word_list_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #40
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_word_list_lf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_text_word_list_body_return
.Llaxis_reader_native_text_word_list_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_text_word_list_tail
    add sp, sp, #64
    b .Llaxis_reader_native_text_word_list_body_return
.Llaxis_reader_native_text_word_list_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_word_list, .-laxis_reader_native_text_word_list
.p2align 2
.global laxis_reader_native_text_append_value
.type laxis_reader_native_text_append_value,%function
laxis_reader_native_text_append_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_text_append_value_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_append_value_lf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_text_word
    add sp, sp, #32
    b .Llaxis_reader_native_text_append_value_body_return
.Llaxis_reader_native_text_append_value_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_append_value_leqf
    movz x0, #1
    b .Llaxis_reader_native_text_append_value_leqj
.Llaxis_reader_native_text_append_value_leqf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_text_append_value_leqj:
    cbz x0, .Llaxis_reader_native_text_append_value_lef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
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
    bl laxis_native_text_sink_value
    add sp, sp, #64
    b .Llaxis_reader_native_text_append_value_body_return
.Llaxis_reader_native_text_append_value_lef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_append_value_leeqf
    movz x0, #1
    b .Llaxis_reader_native_text_append_value_leeqj
.Llaxis_reader_native_text_append_value_leeqf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_text_append_value_leeqj:
    cbz x0, .Llaxis_reader_native_text_append_value_leef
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
    bl laxis_reader_native_text_word_list
    add sp, sp, #48
    b .Llaxis_reader_native_text_append_value_body_return
.Llaxis_reader_native_text_append_value_leef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_append_value_body_return
.Llaxis_reader_native_text_append_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_append_value, .-laxis_reader_native_text_append_value
.p2align 2
.global laxis_reader_native_text_append_values
.type laxis_reader_native_text_append_values,%function
laxis_reader_native_text_append_values:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_text_append_values_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_append_values_f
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
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_text_append_value
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_append_values_tlf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_text_append_values_body_return
.Llaxis_reader_native_text_append_values_tlf:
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
    add x0, x9, x0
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
    b .Llaxis_reader_native_text_append_values_body
.Llaxis_reader_native_text_append_values_f:
    movz x0, #0
    b .Llaxis_reader_native_text_append_values_body_return
.Llaxis_reader_native_text_append_values_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_append_values, .-laxis_reader_native_text_append_values
.p2align 2
.global laxis_reader_native_text_concat
.type laxis_reader_native_text_concat,%function
laxis_reader_native_text_concat:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_text_concat_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_concat_qf
    movz x0, #1
    b .Llaxis_reader_native_text_concat_qj
.Llaxis_reader_native_text_concat_qf:
    movz x0, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_concat_qef
    movz x0, #1
    b .Llaxis_reader_native_text_concat_qej
.Llaxis_reader_native_text_concat_qef:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_concat_qeef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_text_concat_qeej
.Llaxis_reader_native_text_concat_qeef:
    movz x0, #0
.Llaxis_reader_native_text_concat_qeej:
.Llaxis_reader_native_text_concat_qej:
.Llaxis_reader_native_text_concat_qj:
    cbz x0, .Llaxis_reader_native_text_concat_f
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_concat_body_return
.Llaxis_reader_native_text_concat_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_concat_elqf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_text_concat_elqj
.Llaxis_reader_native_text_concat_elqf:
    movz x0, #0
.Llaxis_reader_native_text_concat_elqj:
    cbz x0, .Llaxis_reader_native_text_concat_elf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    b .Llaxis_reader_native_text_concat_body_return
.Llaxis_reader_native_text_concat_elf:
    bl laxis_native_text_sink_new
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_concat_elelf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_concat_body_return
.Llaxis_reader_native_text_concat_elelf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_text_append_values
    add sp, sp, #80
    str x0, [sp, #-16]!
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
    bl laxis_native_text_sink_done
    add sp, sp, #48
    b .Llaxis_reader_native_text_concat_body_return
.Llaxis_reader_native_text_concat_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_concat, .-laxis_reader_native_text_concat
.p2align 2
.global laxis_reader_native_line_scan
.type laxis_reader_native_line_scan,%function
laxis_reader_native_line_scan:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_native_line_scan_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_line_scan_f
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_text_next_lf
    add sp, sp, #48
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_line_scan_tlvf
    movz x0, #0
    b .Llaxis_reader_native_line_scan_tlvj
.Llaxis_reader_native_line_scan_tlvf:
    sub x9, x29, #96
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
    bl laxis_native_line_store
    add sp, sp, #48
.Llaxis_reader_native_line_scan_tlvj:
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_line_scan_tllf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_native_line_scan_body_return
.Llaxis_reader_native_line_scan_tllf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    sub sp, x29, #96
    b .Llaxis_reader_native_line_scan_body
.Llaxis_reader_native_line_scan_f:
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_line_scan_body_return
.Llaxis_reader_native_line_scan_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_line_scan, .-laxis_reader_native_line_scan
.p2align 2
.global laxis_reader_native_text_line_index
.type laxis_reader_native_text_line_index,%function
laxis_reader_native_text_line_index:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_text_line_index_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_size
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_line_index_llf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_text_line_index_body_return
.Llaxis_reader_native_text_line_index_llf:
    movz x0, #0
    movk x0, #16, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_line_index_llef
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_line_index_body_return
.Llaxis_reader_native_text_line_index_llef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_native_line_scan
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_line_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_line_index_lleellf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_line_index_body_return
.Llaxis_reader_native_text_line_index_lleellf:
    sub x9, x29, #96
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
    bl laxis_native_line_store
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_native_line_scan
    add sp, sp, #96
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_line_finish
    add sp, sp, #48
    b .Llaxis_reader_native_text_line_index_body_return
.Llaxis_reader_native_text_line_index_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_line_index, .-laxis_reader_native_text_line_index
.p2align 2
.global laxis_reader_native_text_line_index_p
.type laxis_reader_native_text_line_index_p,%function
laxis_reader_native_text_line_index_p:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_text_line_index_p_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #15
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_text_line_index_p_body_return
.Llaxis_reader_native_text_line_index_p_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_line_index_p, .-laxis_reader_native_text_line_index_p
.p2align 2
.global laxis_reader_native_text_line_count
.type laxis_reader_native_text_line_count,%function
laxis_reader_native_text_line_count:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_text_line_count_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_line_words
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_line_count_lf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_native_text_line_count_body_return
.Llaxis_reader_native_text_line_count_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    b .Llaxis_reader_native_text_line_count_body_return
.Llaxis_reader_native_text_line_count_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_line_count, .-laxis_reader_native_text_line_count
.p2align 2
.global laxis_reader_native_line_trim
.type laxis_reader_native_line_trim,%function
laxis_reader_native_line_trim:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_line_trim_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_line_trim_qf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_text_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_line_trim_qj
.Llaxis_reader_native_line_trim_qf:
    movz x0, #0
.Llaxis_reader_native_line_trim_qj:
    cbz x0, .Llaxis_reader_native_line_trim_f
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_native_line_trim_body_return
.Llaxis_reader_native_line_trim_f:
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_line_trim_body_return
.Llaxis_reader_native_line_trim_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_line_trim, .-laxis_reader_native_line_trim
.p2align 2
.global laxis_reader_native_text_line_at
.type laxis_reader_native_text_line_at,%function
laxis_reader_native_text_line_at:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_text_line_at_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_line_at_lf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_line_words
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_line_at_ltlqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_native_text_line_at_ltlqj
.Llaxis_reader_native_text_line_at_ltlqf:
    movz x0, #0
.Llaxis_reader_native_text_line_at_ltlqj:
    cbz x0, .Llaxis_reader_native_text_line_at_ltlf
    sub x9, x29, #64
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
    bl laxis_native_line_load
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_line_load
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_line_at_ltltlvf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_line_load
    add sp, sp, #48
    b .Llaxis_reader_native_text_line_at_ltltlvj
.Llaxis_reader_native_text_line_at_ltltlvf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_size
    add sp, sp, #32
.Llaxis_reader_native_text_line_at_ltltlvj:
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_line_trim
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #13
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_line_trim
    add sp, sp, #80
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_text_copy_slice
    add sp, sp, #64
    b .Llaxis_reader_native_text_line_at_body_return
.Llaxis_reader_native_text_line_at_ltlf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_line_at_body_return
.Llaxis_reader_native_text_line_at_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_line_at_body_return
.Llaxis_reader_native_text_line_at_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_line_at, .-laxis_reader_native_text_line_at
.p2align 2
.global laxis_reader_native_text_slice
.type laxis_reader_native_text_slice,%function
laxis_reader_native_text_slice:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_text_slice_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_slice_lqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_text_slice_lqj
.Llaxis_reader_native_text_slice_lqf:
    movz x0, #0
.Llaxis_reader_native_text_slice_lqj:
    cbz x0, .Llaxis_reader_native_text_slice_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_text_copy_slice
    add sp, sp, #64
    b .Llaxis_reader_native_text_slice_body_return
.Llaxis_reader_native_text_slice_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_slice_body_return
.Llaxis_reader_native_text_slice_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_slice, .-laxis_reader_native_text_slice
.p2align 2
.global laxis_reader_native_word_range_tail
.type laxis_reader_native_word_range_tail,%function
laxis_reader_native_word_range_tail:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_word_range_tail_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_word_range_tail_f
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_native_word_range_tail_body_return
.Llaxis_reader_native_word_range_tail_f:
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
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_word_range_tail_elf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_word_range_tail_body_return
.Llaxis_reader_native_word_range_tail_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_pair
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_word_range_tail_elelf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_word_range_tail_body_return
.Llaxis_reader_native_word_range_tail_elelf:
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
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_native_word_range_tail_body
.Llaxis_reader_native_word_range_tail_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_word_range_tail, .-laxis_reader_native_word_range_tail
.p2align 2
.global laxis_reader_native_word_range
.type laxis_reader_native_word_range,%function
laxis_reader_native_word_range:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_word_range_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_word_range_lf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #16960
    movk x0, #15, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_word_range_ltlf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_word_range_body_return
.Llaxis_reader_native_word_range_ltlf:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_word_range_ltlef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_word_range_tail
    add sp, sp, #48
    b .Llaxis_reader_native_word_range_body_return
.Llaxis_reader_native_word_range_ltlef:
    movz x0, #0
    b .Llaxis_reader_native_word_range_body_return
.Llaxis_reader_native_word_range_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_word_range_body_return
.Llaxis_reader_native_word_range_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_word_range, .-laxis_reader_native_word_range
.p2align 2
.global laxis_reader_native_map_list_size
.type laxis_reader_native_map_list_size,%function
laxis_reader_native_map_list_size:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_map_list_size_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_map_list_size_f
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_native_map_list_size_body_return
.Llaxis_reader_native_map_list_size_f:
    movz x0, #65535
    movk x0, #15, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_map_list_size_ef
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_map_list_size_body_return
.Llaxis_reader_native_map_list_size_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_map_list_size_eef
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
    bl laxis_arena_cdr
    add sp, sp, #32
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
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_native_map_list_size_body
.Llaxis_reader_native_map_list_size_eef:
    movz x0, #65479
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_map_list_size_body_return
.Llaxis_reader_native_map_list_size_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_map_list_size, .-laxis_reader_native_map_list_size
.p2align 2
.global laxis_reader_native_text_append_list
.type laxis_reader_native_text_append_list,%function
laxis_reader_native_text_append_list:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_text_append_list_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_append_list_f
    movz x0, #0
    b .Llaxis_reader_native_text_append_list_body_return
.Llaxis_reader_native_text_append_list_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_text_append_value
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_append_list_elf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_text_append_list_body_return
.Llaxis_reader_native_text_append_list_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_native_text_append_list_body
.Llaxis_reader_native_text_append_list_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_append_list, .-laxis_reader_native_text_append_list
.p2align 2
.global laxis_reader_native_text_concat_list
.type laxis_reader_native_text_concat_list,%function
laxis_reader_native_text_concat_list:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_text_concat_list_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_concat_list_llf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_text_concat_list_body_return
.Llaxis_reader_native_text_concat_list_llf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_concat_list_lleqf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_text_concat_list_lleqj
.Llaxis_reader_native_text_concat_list_lleqf:
    movz x0, #0
.Llaxis_reader_native_text_concat_list_lleqj:
    cbz x0, .Llaxis_reader_native_text_concat_list_llef
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    b .Llaxis_reader_native_text_concat_list_body_return
.Llaxis_reader_native_text_concat_list_llef:
    bl laxis_native_text_sink_new
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_concat_list_lleelf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_concat_list_body_return
.Llaxis_reader_native_text_concat_list_lleelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_text_append_list
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_text_sink_done
    add sp, sp, #48
    b .Llaxis_reader_native_text_concat_list_body_return
.Llaxis_reader_native_text_concat_list_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_concat_list, .-laxis_reader_native_text_concat_list
.p2align 2
.global laxis_reader_native_require_values
.type laxis_reader_native_require_values,%function
laxis_reader_native_require_values:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_require_values_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_require_values_lf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_require_values_body_return
.Llaxis_reader_native_require_values_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_require_values_lef
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_native_require_values_body_return
.Llaxis_reader_native_require_values_lef:
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_require_values_body_return
.Llaxis_reader_native_require_values_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_require_values, .-laxis_reader_native_require_values
.p2align 2
.global laxis_reader_native_map_values
.type laxis_reader_native_map_values,%function
laxis_reader_native_map_values:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_native_map_values_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_map_values_f
    movz x0, #0
    b .Llaxis_reader_native_map_values_body_return
.Llaxis_reader_native_map_values_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_map_unary_call
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_map_values_elf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_native_map_values_body_return
.Llaxis_reader_native_map_values_elf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_map_store
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_map_values_elelf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_native_map_values_body_return
.Llaxis_reader_native_map_values_elelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    sub sp, x29, #96
    b .Llaxis_reader_native_map_values_body
.Llaxis_reader_native_map_values_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_map_values, .-laxis_reader_native_map_values
.p2align 2
.global laxis_reader_native_map_cons_results
.type laxis_reader_native_map_cons_results,%function
laxis_reader_native_map_cons_results:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_map_cons_results_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_map_cons_results_f
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_map_cons_results_body_return
.Llaxis_reader_native_map_cons_results_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_pair
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_map_cons_results_ellf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_map_cons_results_body_return
.Llaxis_reader_native_map_cons_results_ellf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    b .Llaxis_reader_native_map_cons_results_body
.Llaxis_reader_native_map_cons_results_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_map_cons_results, .-laxis_reader_native_map_cons_results
.p2align 2
.global laxis_reader_native_map_into
.type laxis_reader_native_map_into,%function
laxis_reader_native_map_into:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_map_into_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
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
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_native_map_values
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_map_into_lf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_map_into_body_return
.Llaxis_reader_native_map_into_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_map_cons_results
    add sp, sp, #64
    b .Llaxis_reader_native_map_into_body_return
.Llaxis_reader_native_map_into_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_map_into, .-laxis_reader_native_map_into
.p2align 2
.global laxis_reader_native_map_list
.type laxis_reader_native_map_list,%function
laxis_reader_native_map_list:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_map_list_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_callable_arity
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_map_list_f
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_map_list_body_return
.Llaxis_reader_native_map_list_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_map_list_elf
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
    bl laxis_native_map_storage
    add sp, sp, #64
    b .Llaxis_reader_native_map_list_body_return
.Llaxis_reader_native_map_list_elf:
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_map_list_body_return
.Llaxis_reader_native_map_list_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_map_list, .-laxis_reader_native_map_list
.p2align 2
.global laxis_reader_native_list_length
.type laxis_reader_native_list_length,%function
laxis_reader_native_list_length:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_list_length_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_list_length_lf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_native_list_length_body_return
.Llaxis_reader_native_list_length_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    b .Llaxis_reader_native_list_length_body_return
.Llaxis_reader_native_list_length_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_list_length, .-laxis_reader_native_list_length
.p2align 2
.global laxis_reader_native_reverse_tail
.type laxis_reader_native_reverse_tail,%function
laxis_reader_native_reverse_tail:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_reverse_tail_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_reverse_tail_f
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_reverse_tail_body_return
.Llaxis_reader_native_reverse_tail_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_pair
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_reverse_tail_elf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_reverse_tail_body_return
.Llaxis_reader_native_reverse_tail_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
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
    b .Llaxis_reader_native_reverse_tail_body
.Llaxis_reader_native_reverse_tail_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_reverse_tail, .-laxis_reader_native_reverse_tail
.p2align 2
.global laxis_reader_native_reverse_list
.type laxis_reader_native_reverse_list,%function
laxis_reader_native_reverse_list:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_reverse_list_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_reverse_list_llf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_reverse_list_body_return
.Llaxis_reader_native_reverse_list_llf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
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
    bl laxis_reader_native_reverse_tail
    add sp, sp, #64
    b .Llaxis_reader_native_reverse_list_body_return
.Llaxis_reader_native_reverse_list_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_reverse_list, .-laxis_reader_native_reverse_list
.p2align 2
.global laxis_reader_native_reduce_tail
.type laxis_reader_native_reduce_tail,%function
laxis_reader_native_reduce_tail:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_reduce_tail_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_reduce_tail_f
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_reduce_tail_body_return
.Llaxis_reader_native_reduce_tail_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_native_reduce_call
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_reduce_tail_elf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_reduce_tail_body_return
.Llaxis_reader_native_reduce_tail_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    b .Llaxis_reader_native_reduce_tail_body
.Llaxis_reader_native_reduce_tail_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_reduce_tail, .-laxis_reader_native_reduce_tail
.p2align 2
.global laxis_reader_native_reduce_list
.type laxis_reader_native_reduce_list,%function
laxis_reader_native_reduce_list:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_reduce_list_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_callable_arity
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_reduce_list_f
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_reduce_list_body_return
.Llaxis_reader_native_reduce_list_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_reduce_list_ellf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_native_reduce_list_body_return
.Llaxis_reader_native_reduce_list_ellf:
    sub x9, x29, #80
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_native_reduce_list_ellef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_reduce_tail
    add sp, sp, #80
    b .Llaxis_reader_native_reduce_list_body_return
.Llaxis_reader_native_reduce_list_ellef:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_reduce_list_elleef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_native_reduce_call
    add sp, sp, #80
    b .Llaxis_reader_native_reduce_list_body_return
.Llaxis_reader_native_reduce_list_elleef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_reduce_tail
    add sp, sp, #80
    b .Llaxis_reader_native_reduce_list_body_return
.Llaxis_reader_native_reduce_list_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_reduce_list, .-laxis_reader_native_reduce_list
.p2align 2
.global laxis_reader_native_filter_values
.type laxis_reader_native_filter_values,%function
laxis_reader_native_filter_values:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_native_filter_values_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_filter_values_f
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_filter_values_body_return
.Llaxis_reader_native_filter_values_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_map_unary_call
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_filter_values_ellf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_native_filter_values_body_return
.Llaxis_reader_native_filter_values_ellf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_value_truth
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_filter_values_ellelf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_native_filter_values_body_return
.Llaxis_reader_native_filter_values_ellelf:
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_filter_values_ellelef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    sub sp, x29, #96
    b .Llaxis_reader_native_filter_values_body
.Llaxis_reader_native_filter_values_ellelef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_map_store
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_filter_values_elleleelf
    sub x9, x29, #160
    ldr x0, [x9]
    b .Llaxis_reader_native_filter_values_body_return
.Llaxis_reader_native_filter_values_elleleelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    sub sp, x29, #96
    b .Llaxis_reader_native_filter_values_body
.Llaxis_reader_native_filter_values_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_filter_values, .-laxis_reader_native_filter_values
.p2align 2
.global laxis_reader_native_filter_into
.type laxis_reader_native_filter_into,%function
laxis_reader_native_filter_into:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_filter_into_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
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
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_native_filter_values
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_filter_into_lf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_filter_into_body_return
.Llaxis_reader_native_filter_into_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_map_cons_results
    add sp, sp, #64
    b .Llaxis_reader_native_filter_into_body_return
.Llaxis_reader_native_filter_into_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_filter_into, .-laxis_reader_native_filter_into
.p2align 2
.global laxis_reader_native_filter_list
.type laxis_reader_native_filter_list,%function
laxis_reader_native_filter_list:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_filter_list_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_callable_arity
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_filter_list_f
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_filter_list_body_return
.Llaxis_reader_native_filter_list_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_filter_list_elf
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
    bl laxis_native_filter_storage
    add sp, sp, #64
    b .Llaxis_reader_native_filter_list_body_return
.Llaxis_reader_native_filter_list_elf:
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_filter_list_body_return
.Llaxis_reader_native_filter_list_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_filter_list, .-laxis_reader_native_filter_list
.p2align 2
.global laxis_reader_native_append_size
.type laxis_reader_native_append_size,%function
laxis_reader_native_append_size:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_append_size_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_append_size_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_append_size_tlf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_append_size_body_return
.Llaxis_reader_native_append_size_tlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    b .Llaxis_reader_native_append_size_body
.Llaxis_reader_native_append_size_f:
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_append_size_body_return
.Llaxis_reader_native_append_size_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_append_size, .-laxis_reader_native_append_size
.p2align 2
.global laxis_reader_native_append_list
.type laxis_reader_native_append_list,%function
laxis_reader_native_append_list:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_append_list_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_append_list_f
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_append_list_body_return
.Llaxis_reader_native_append_list_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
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
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_map_store
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_append_list_elf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_append_list_body_return
.Llaxis_reader_native_append_list_elf:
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
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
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
    b .Llaxis_reader_native_append_list_body
.Llaxis_reader_native_append_list_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_append_list, .-laxis_reader_native_append_list
.p2align 2
.global laxis_reader_native_append_fill
.type laxis_reader_native_append_fill,%function
laxis_reader_native_append_fill:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_native_append_fill_body:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_append_fill_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_append_list
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_append_fill_tlf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_native_append_fill_body_return
.Llaxis_reader_native_append_fill_tlf:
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
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    sub sp, x29, #96
    b .Llaxis_reader_native_append_fill_body
.Llaxis_reader_native_append_fill_f:
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_append_fill_body_return
.Llaxis_reader_native_append_fill_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_append_fill, .-laxis_reader_native_append_fill
.p2align 2
.global laxis_reader_native_append_into
.type laxis_reader_native_append_into,%function
laxis_reader_native_append_into:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_append_into_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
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
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_native_append_fill
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_append_into_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_map_cons_results
    add sp, sp, #64
    b .Llaxis_reader_native_append_into_body_return
.Llaxis_reader_native_append_into_lf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_append_into_lef
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_append_into_body_return
.Llaxis_reader_native_append_into_lef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_append_into_body_return
.Llaxis_reader_native_append_into_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_append_into, .-laxis_reader_native_append_into
.p2align 2
.global laxis_reader_native_append
.type laxis_reader_native_append,%function
laxis_reader_native_append:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_append_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_append_qf
    movz x0, #1
    b .Llaxis_reader_native_append_qj
.Llaxis_reader_native_append_qf:
    movz x0, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_append_qef
    movz x0, #1
    b .Llaxis_reader_native_append_qej
.Llaxis_reader_native_append_qef:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_append_qeef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_append_qeej
.Llaxis_reader_native_append_qeef:
    movz x0, #0
.Llaxis_reader_native_append_qeej:
.Llaxis_reader_native_append_qej:
.Llaxis_reader_native_append_qj:
    cbz x0, .Llaxis_reader_native_append_f
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_append_body_return
.Llaxis_reader_native_append_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_append_size
    add sp, sp, #80
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_append_elf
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
    bl laxis_native_append_storage
    add sp, sp, #64
    b .Llaxis_reader_native_append_body_return
.Llaxis_reader_native_append_elf:
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_append_body_return
.Llaxis_reader_native_append_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_append, .-laxis_reader_native_append
.p2align 2
.global laxis_reader_native_text_match
.type laxis_reader_native_text_match,%function
laxis_reader_native_text_match:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_text_match_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_match_lqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_text_match_lqj
.Llaxis_reader_native_text_match_lqf:
    movz x0, #0
.Llaxis_reader_native_text_match_lqj:
    cbz x0, .Llaxis_reader_native_text_match_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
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
    bl laxis_native_text_search
    add sp, sp, #64
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_text_match_body_return
.Llaxis_reader_native_text_match_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_match_body_return
.Llaxis_reader_native_text_match_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_match, .-laxis_reader_native_text_match
.p2align 2
.global laxis_reader_native_text_contains
.type laxis_reader_native_text_contains,%function
laxis_reader_native_text_contains:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_text_contains_body:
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_text_match
    add sp, sp, #64
    b .Llaxis_reader_native_text_contains_body_return
.Llaxis_reader_native_text_contains_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_contains, .-laxis_reader_native_text_contains
.p2align 2
.global laxis_reader_native_text_find
.type laxis_reader_native_text_find,%function
laxis_reader_native_text_find:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_text_find_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_find_lqf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_text_find_lqj
.Llaxis_reader_native_text_find_lqf:
    movz x0, #0
.Llaxis_reader_native_text_find_lqj:
    cbz x0, .Llaxis_reader_native_text_find_lf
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_text_find
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    b .Llaxis_reader_native_text_find_body_return
.Llaxis_reader_native_text_find_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_find_body_return
.Llaxis_reader_native_text_find_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_find, .-laxis_reader_native_text_find
.p2align 2
.global laxis_reader_native_text_prefix
.type laxis_reader_native_text_prefix,%function
laxis_reader_native_text_prefix:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_text_prefix_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_text_match
    add sp, sp, #64
    b .Llaxis_reader_native_text_prefix_body_return
.Llaxis_reader_native_text_prefix_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_prefix, .-laxis_reader_native_text_prefix
.p2align 2
.global laxis_reader_native_text_suffix
.type laxis_reader_native_text_suffix,%function
laxis_reader_native_text_suffix:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_text_suffix_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_text_match
    add sp, sp, #64
    b .Llaxis_reader_native_text_suffix_body_return
.Llaxis_reader_native_text_suffix_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_suffix, .-laxis_reader_native_text_suffix
.p2align 2
.global laxis_reader_native_text_length
.type laxis_reader_native_text_length,%function
laxis_reader_native_text_length:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_text_length_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_size
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_length_lf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_native_text_length_body_return
.Llaxis_reader_native_text_length_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    b .Llaxis_reader_native_text_length_body_return
.Llaxis_reader_native_text_length_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_length, .-laxis_reader_native_text_length
.p2align 2
.global laxis_reader_native_signed_digits_less
.type laxis_reader_native_signed_digits_less,%function
laxis_reader_native_signed_digits_less:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_native_signed_digits_less_body:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_signed_digits_less_f
    movz x0, #0
    b .Llaxis_reader_native_signed_digits_less_body_return
.Llaxis_reader_native_signed_digits_less_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_big_digit
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_big_digit
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_signed_digits_less_elf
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
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    sub sp, x29, #96
    b .Llaxis_reader_native_signed_digits_less_body
.Llaxis_reader_native_signed_digits_less_elf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_native_signed_digits_less_body_return
.Llaxis_reader_native_signed_digits_less_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_signed_digits_less, .-laxis_reader_native_signed_digits_less
.p2align 2
.global laxis_reader_native_signed_less
.type laxis_reader_native_signed_less,%function
laxis_reader_native_signed_less:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_signed_less_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_signed_less_vf
    movz x0, #8
    b .Llaxis_reader_native_signed_less_vj
.Llaxis_reader_native_signed_less_vf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_width
    add sp, sp, #32
.Llaxis_reader_native_signed_less_vj:
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_signed_less_vnf
    movz x0, #8
    b .Llaxis_reader_native_signed_less_vnj
.Llaxis_reader_native_signed_less_vnf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_width
    add sp, sp, #32
.Llaxis_reader_native_signed_less_vnj:
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_signed_less_lvf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_native_signed_less_lvj
.Llaxis_reader_native_signed_less_lvf:
    sub x9, x29, #96
    ldr x0, [x9]
.Llaxis_reader_native_signed_less_lvj:
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_big_digit
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_big_digit
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_signed_less_lllf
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
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_native_signed_digits_less
    add sp, sp, #96
    b .Llaxis_reader_native_signed_less_body_return
.Llaxis_reader_native_signed_less_lllf:
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_native_signed_less_body_return
.Llaxis_reader_native_signed_less_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_signed_less, .-laxis_reader_native_signed_less
.p2align 2
.global laxis_reader_native_less_raw
.type laxis_reader_native_less_raw,%function
laxis_reader_native_less_raw:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_less_raw_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_less_raw_qf
    movz x0, #1
    b .Llaxis_reader_native_less_raw_qj
.Llaxis_reader_native_less_raw_qf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_less_raw_qj:
    cbz x0, .Llaxis_reader_native_less_raw_f
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_native_add_supported
    add sp, sp, #16
    cbz x0, .Llaxis_reader_native_less_raw_tqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_native_add_supported
    add sp, sp, #16
    b .Llaxis_reader_native_less_raw_tqj
.Llaxis_reader_native_less_raw_tqf:
    movz x0, #0
.Llaxis_reader_native_less_raw_tqj:
    cbz x0, .Llaxis_reader_native_less_raw_tf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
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
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_float_order
    add sp, sp, #64
    b .Llaxis_reader_native_less_raw_body_return
.Llaxis_reader_native_less_raw_tf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_less_raw_body_return
.Llaxis_reader_native_less_raw_f:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_less_raw_eqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_less_raw_eqj
.Llaxis_reader_native_less_raw_eqf:
    movz x0, #0
.Llaxis_reader_native_less_raw_eqj:
    cbz x0, .Llaxis_reader_native_less_raw_ef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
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
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_native_less_raw_body_return
.Llaxis_reader_native_less_raw_ef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_less_raw_eeqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_less_raw_eeqj
.Llaxis_reader_native_less_raw_eeqf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_less_raw_eeqef
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_less_raw_eeqetf
    movz x0, #1
    b .Llaxis_reader_native_less_raw_eeqetj
.Llaxis_reader_native_less_raw_eeqetf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_less_raw_eeqetj:
    b .Llaxis_reader_native_less_raw_eeqej
.Llaxis_reader_native_less_raw_eeqef:
    movz x0, #0
.Llaxis_reader_native_less_raw_eeqej:
.Llaxis_reader_native_less_raw_eeqj:
    cbz x0, .Llaxis_reader_native_less_raw_eef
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
    bl laxis_reader_native_signed_less
    add sp, sp, #80
    b .Llaxis_reader_native_less_raw_body_return
.Llaxis_reader_native_less_raw_eef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_less_raw_body_return
.Llaxis_reader_native_less_raw_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_less_raw, .-laxis_reader_native_less_raw
.p2align 2
.global laxis_reader_native_less
.type laxis_reader_native_less,%function
laxis_reader_native_less:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_less_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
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
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_less_raw
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_less_llf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_less_body_return
.Llaxis_reader_native_less_llf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_less_body_return
.Llaxis_reader_native_less_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_less, .-laxis_reader_native_less
.p2align 2
.global laxis_reader_native_greater
.type laxis_reader_native_greater,%function
laxis_reader_native_greater:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_greater_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_less
    add sp, sp, #48
    b .Llaxis_reader_native_greater_body_return
.Llaxis_reader_native_greater_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_greater, .-laxis_reader_native_greater
.p2align 2
.global laxis_reader_native_condition_handle_p
.type laxis_reader_native_condition_handle_p,%function
laxis_reader_native_condition_handle_p:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_condition_handle_p_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #13
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_condition_handle_p_body_return
.Llaxis_reader_native_condition_handle_p_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_condition_handle_p, .-laxis_reader_native_condition_handle_p
.p2align 2
.global laxis_reader_native_condition_p
.type laxis_reader_native_condition_p,%function
laxis_reader_native_condition_p:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_condition_p_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_condition_handle_p
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_condition_p_body_return
.Llaxis_reader_native_condition_p_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_condition_p, .-laxis_reader_native_condition_p
.p2align 2
.global laxis_reader_native_condition_make
.type laxis_reader_native_condition_make,%function
laxis_reader_native_condition_make:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_condition_make_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_make_lqf
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_make_lqtf
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_condition_make_lqttf
    movz x0, #0
    b .Llaxis_reader_native_condition_make_lqttj
.Llaxis_reader_native_condition_make_lqttf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_make_lqttef
    movz x0, #1
    b .Llaxis_reader_native_condition_make_lqttej
.Llaxis_reader_native_condition_make_lqttef:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_condition_handle_p
    add sp, sp, #32
.Llaxis_reader_native_condition_make_lqttej:
.Llaxis_reader_native_condition_make_lqttj:
    b .Llaxis_reader_native_condition_make_lqtj
.Llaxis_reader_native_condition_make_lqtf:
    movz x0, #0
.Llaxis_reader_native_condition_make_lqtj:
    b .Llaxis_reader_native_condition_make_lqj
.Llaxis_reader_native_condition_make_lqf:
    movz x0, #0
.Llaxis_reader_native_condition_make_lqj:
    cbz x0, .Llaxis_reader_native_condition_make_lf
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
    bl laxis_native_startup_pair
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_condition_make_ltlf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_native_condition_make_body_return
.Llaxis_reader_native_condition_make_ltlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_pair
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_condition_make_ltlelf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_native_condition_make_body_return
.Llaxis_reader_native_condition_make_ltlelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_pair
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_condition_make_ltlelelf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_native_condition_make_body_return
.Llaxis_reader_native_condition_make_ltlelelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_pair
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_condition_make_ltlelelelf
    sub x9, x29, #160
    ldr x0, [x9]
    b .Llaxis_reader_native_condition_make_body_return
.Llaxis_reader_native_condition_make_ltlelelelf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_condition_slot_new
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_condition_make_ltlelelelelf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_condition_make_body_return
.Llaxis_reader_native_condition_make_ltlelelelelf:
    sub x9, x29, #176
    ldr x0, [x9]
    b .Llaxis_reader_native_condition_make_body_return
.Llaxis_reader_native_condition_make_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_condition_make_body_return
.Llaxis_reader_native_condition_make_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_condition_make, .-laxis_reader_native_condition_make
.p2align 2
.global laxis_reader_native_condition_raise
.type laxis_reader_native_condition_raise,%function
laxis_reader_native_condition_raise:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_condition_raise_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_signal
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_condition_raise_lf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_native_condition_raise_body_return
.Llaxis_reader_native_condition_raise_lf:
    movz x0, #0
    movk x0, #65520, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_native_condition_raise_body_return
.Llaxis_reader_native_condition_raise_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_condition_raise, .-laxis_reader_native_condition_raise
.p2align 2
.global laxis_reader_native_condition_from_status
.type laxis_reader_native_condition_from_status,%function
laxis_reader_native_condition_from_status:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_condition_from_status_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #65520, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_condition_from_status_f
    movz x0, #0
    movk x0, #65520, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_condition_handle_p
    add sp, sp, #32
    cbz x0, .Llaxis_reader_native_condition_from_status_tlf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_native_condition_from_status_body_return
.Llaxis_reader_native_condition_from_status_tlf:
    movz x0, #0
    b .Llaxis_reader_native_condition_from_status_body_return
.Llaxis_reader_native_condition_from_status_f:
    movz x0, #0
    b .Llaxis_reader_native_condition_from_status_body_return
.Llaxis_reader_native_condition_from_status_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_condition_from_status, .-laxis_reader_native_condition_from_status
.p2align 2
.global laxis_reader_native_condition_field
.type laxis_reader_native_condition_field,%function
laxis_reader_native_condition_field:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_condition_field_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_condition_handle_p
    add sp, sp, #32
    cbz x0, .Llaxis_reader_native_condition_field_lf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_condition_field_ltqf
    movz x0, #1
    b .Llaxis_reader_native_condition_field_ltqj
.Llaxis_reader_native_condition_field_ltqf:
    movz x0, #3
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_condition_field_ltqj:
    cbz x0, .Llaxis_reader_native_condition_field_ltf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_condition_field_body_return
.Llaxis_reader_native_condition_field_ltf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_condition_slot_fields
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_condition_field_at
    add sp, sp, #48
    b .Llaxis_reader_native_condition_field_body_return
.Llaxis_reader_native_condition_field_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_condition_field_body_return
.Llaxis_reader_native_condition_field_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_condition_field, .-laxis_reader_native_condition_field
.p2align 2
.global laxis_reader_native_condition_field_at
.type laxis_reader_native_condition_field_at,%function
laxis_reader_native_condition_field_at:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_condition_field_at_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_field_at_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    b .Llaxis_reader_native_condition_field_at_body_return
.Llaxis_reader_native_condition_field_at_f:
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
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_native_condition_field_at_body
.Llaxis_reader_native_condition_field_at_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_condition_field_at, .-laxis_reader_native_condition_field_at
.p2align 2
.global laxis_reader_native_condition_family_match
.type laxis_reader_native_condition_family_match,%function
laxis_reader_native_condition_family_match:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_condition_family_match_body:
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_native_condition_family_match_f
    movz x0, #1
    b .Llaxis_reader_native_condition_family_match_body_return
.Llaxis_reader_native_condition_family_match_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_family_match_eqf
    movz x0, #1
    b .Llaxis_reader_native_condition_family_match_eqj
.Llaxis_reader_native_condition_family_match_eqf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_condition_family_match_eqj:
    cbz x0, .Llaxis_reader_native_condition_family_match_ef
    movz x0, #1
    b .Llaxis_reader_native_condition_family_match_body_return
.Llaxis_reader_native_condition_family_match_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_family_match_eef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_family_match_eetf
    movz x0, #0
    b .Llaxis_reader_native_condition_family_match_body_return
.Llaxis_reader_native_condition_family_match_eetf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_family_match_eetef
    movz x0, #0
    b .Llaxis_reader_native_condition_family_match_body_return
.Llaxis_reader_native_condition_family_match_eetef:
    movz x0, #1
    b .Llaxis_reader_native_condition_family_match_body_return
.Llaxis_reader_native_condition_family_match_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_family_match_eeef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_condition_family_match_body_return
.Llaxis_reader_native_condition_family_match_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_family_match_eeeef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_family_match_eeeetf
    movz x0, #1
    b .Llaxis_reader_native_condition_family_match_body_return
.Llaxis_reader_native_condition_family_match_eeeetf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_family_match_eeeetef
    movz x0, #1
    b .Llaxis_reader_native_condition_family_match_body_return
.Llaxis_reader_native_condition_family_match_eeeetef:
    movz x0, #7
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_condition_family_match_eeeeteef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #13
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_native_condition_family_match_body_return
.Llaxis_reader_native_condition_family_match_eeeeteef:
    movz x0, #0
    b .Llaxis_reader_native_condition_family_match_body_return
.Llaxis_reader_native_condition_family_match_eeeef:
    movz x0, #0
    b .Llaxis_reader_native_condition_family_match_body_return
.Llaxis_reader_native_condition_family_match_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_condition_family_match, .-laxis_reader_native_condition_family_match
.p2align 2
.global laxis_reader_native_slot_index_of
.type laxis_reader_native_slot_index_of,%function
laxis_reader_native_slot_index_of:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_slot_index_of_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_slot_index_of_f
    movz x0, #65478
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_slot_index_of_body_return
.Llaxis_reader_native_slot_index_of_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_slot_index_of_ef
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_slot_index_of_body_return
.Llaxis_reader_native_slot_index_of_ef:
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
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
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
    b .Llaxis_reader_native_slot_index_of_body
.Llaxis_reader_native_slot_index_of_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_slot_index_of, .-laxis_reader_native_slot_index_of
.p2align 2
.global laxis_reader_native_class_check_keys
.type laxis_reader_native_class_check_keys,%function
laxis_reader_native_class_check_keys:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_class_check_keys_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_class_check_keys_f
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_class_check_keys_body_return
.Llaxis_reader_native_class_check_keys_f:
    movz x0, #127
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_class_check_keys_ef
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_class_check_keys_body_return
.Llaxis_reader_native_class_check_keys_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_class_check_keys_eef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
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
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_class_check_keys_eetlqf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_slot_index_of
    add sp, sp, #64
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_class_check_keys_eetlqtf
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
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_slot_index_of
    add sp, sp, #64
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_native_class_check_keys_eetlqtj
.Llaxis_reader_native_class_check_keys_eetlqtf:
    movz x0, #0
.Llaxis_reader_native_class_check_keys_eetlqtj:
    b .Llaxis_reader_native_class_check_keys_eetlqj
.Llaxis_reader_native_class_check_keys_eetlqf:
    movz x0, #0
.Llaxis_reader_native_class_check_keys_eetlqj:
    cbz x0, .Llaxis_reader_native_class_check_keys_eetlf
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
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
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
    b .Llaxis_reader_native_class_check_keys_body
.Llaxis_reader_native_class_check_keys_eetlf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_class_check_keys_body_return
.Llaxis_reader_native_class_check_keys_eef:
    movz x0, #65479
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_class_check_keys_body_return
.Llaxis_reader_native_class_check_keys_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_class_check_keys, .-laxis_reader_native_class_check_keys
.p2align 2
.global laxis_reader_native_class_copy_keys
.type laxis_reader_native_class_copy_keys,%function
laxis_reader_native_class_copy_keys:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_class_copy_keys_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_class_copy_keys_f
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_class_copy_keys_body_return
.Llaxis_reader_native_class_copy_keys_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_class_copy_keys
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_class_copy_keys_elf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_class_copy_keys_body_return
.Llaxis_reader_native_class_copy_keys_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_pair
    add sp, sp, #48
    b .Llaxis_reader_native_class_copy_keys_body_return
.Llaxis_reader_native_class_copy_keys_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_class_copy_keys, .-laxis_reader_native_class_copy_keys
.p2align 2
.global laxis_reader_native_class_make
.type laxis_reader_native_class_make,%function
laxis_reader_native_class_make:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_class_make_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_class_make_lqf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_class_make_lqtf
    movz x0, #1
    b .Llaxis_reader_native_class_make_lqtj
.Llaxis_reader_native_class_make_lqtf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_class_make_lqtj:
    b .Llaxis_reader_native_class_make_lqj
.Llaxis_reader_native_class_make_lqf:
    movz x0, #0
.Llaxis_reader_native_class_make_lqj:
    cbz x0, .Llaxis_reader_native_class_make_lf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_class_make_ltvf
    movz x0, #0
    b .Llaxis_reader_native_class_make_ltvj
.Llaxis_reader_native_class_make_ltvf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_record_meta
    add sp, sp, #48
.Llaxis_reader_native_class_make_ltvj:
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_class_make_ltlf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_native_class_make_body_return
.Llaxis_reader_native_class_make_ltlf:
    sub x9, x29, #80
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
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_class_check_keys
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_class_make_ltlellf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_native_class_make_body_return
.Llaxis_reader_native_class_make_ltlellf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_class_make_ltlelleqcbarf
    movz x0, #0
    b .Llaxis_reader_native_class_make_ltlelleqcbarj
.Llaxis_reader_native_class_make_ltlelleqcbarf:
    sub x9, x29, #128
    ldr x0, [x9]
.Llaxis_reader_native_class_make_ltlelleqcbarj:
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_record_room
    add sp, sp, #32
    cbz x0, .Llaxis_reader_native_class_make_ltlellef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_class_make_ltlelletvf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_class_make_ltlelletvj
.Llaxis_reader_native_class_make_ltlelletvf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_class_copy_keys
    add sp, sp, #64
.Llaxis_reader_native_class_make_ltlelletvj:
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_class_make_ltlelletlf
    sub x9, x29, #160
    ldr x0, [x9]
    b .Llaxis_reader_native_class_make_body_return
.Llaxis_reader_native_class_make_ltlelletlf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_class_allocate
    add sp, sp, #64
    b .Llaxis_reader_native_class_make_body_return
.Llaxis_reader_native_class_make_ltlellef:
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_class_make_body_return
.Llaxis_reader_native_class_make_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_class_make_body_return
.Llaxis_reader_native_class_make_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_class_make, .-laxis_reader_native_class_make
.p2align 2
.global laxis_reader_native_record_new
.type laxis_reader_native_record_new,%function
laxis_reader_native_record_new:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_record_new_body:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_record_new_qf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #130
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_native_record_new_qj
.Llaxis_reader_native_record_new_qf:
    movz x0, #0
.Llaxis_reader_native_record_new_qj:
    cbz x0, .Llaxis_reader_native_record_new_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_record_new_tlf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_record_meta
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_record_new_tltlqf
    movz x0, #1
    b .Llaxis_reader_native_record_new_tltlqj
.Llaxis_reader_native_record_new_tltlqf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_record_new_tltlqj:
    cbz x0, .Llaxis_reader_native_record_new_tltlf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_args_valid
    add sp, sp, #64
    cbz x0, .Llaxis_reader_native_record_new_tltltf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_record_room
    add sp, sp, #32
    cbz x0, .Llaxis_reader_native_record_new_tltlttf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_record_new_tltltttcbbbaf
    movz x0, #0
    b .Llaxis_reader_native_record_new_tltltttcbbbaj
.Llaxis_reader_native_record_new_tltltttcbbbaf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_record_args_tail
    add sp, sp, #16
.Llaxis_reader_native_record_new_tltltttcbbbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_record_allocate
    add sp, sp, #64
    b .Llaxis_reader_native_record_new_body_return
.Llaxis_reader_native_record_new_tltlttf:
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_record_new_body_return
.Llaxis_reader_native_record_new_tltltf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_record_new_body_return
.Llaxis_reader_native_record_new_tltlf:
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_record_new_body_return
.Llaxis_reader_native_record_new_tlf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_record_new_body_return
.Llaxis_reader_native_record_new_f:
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_record_new_body_return
.Llaxis_reader_native_record_new_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_record_new, .-laxis_reader_native_record_new
.p2align 2
.global laxis_reader_native_class_p
.type laxis_reader_native_class_p,%function
laxis_reader_native_class_p:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_class_p_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_class_p_body_return
.Llaxis_reader_native_class_p_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_class_p, .-laxis_reader_native_class_p
.p2align 2
.global laxis_reader_native_object_p
.type laxis_reader_native_object_p,%function
laxis_reader_native_object_p:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_object_p_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #17
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_object_p_body_return
.Llaxis_reader_native_object_p_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_object_p, .-laxis_reader_native_object_p
.p2align 2
.global laxis_reader_native_class_of
.type laxis_reader_native_class_of,%function
laxis_reader_native_class_of:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_class_of_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #17
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_class_of_lf
    sub x9, x29, #48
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
    bl laxis_native_record_meta
    add sp, sp, #48
    b .Llaxis_reader_native_class_of_body_return
.Llaxis_reader_native_class_of_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_class_of_body_return
.Llaxis_reader_native_class_of_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_class_of, .-laxis_reader_native_class_of
.p2align 2
.global laxis_reader_native_class_matches
.type laxis_reader_native_class_matches,%function
laxis_reader_native_class_matches:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_class_matches_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_class_matches_f
    movz x0, #0
    b .Llaxis_reader_native_class_matches_body_return
.Llaxis_reader_native_class_matches_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_class_matches_ef
    movz x0, #1
    b .Llaxis_reader_native_class_matches_body_return
.Llaxis_reader_native_class_matches_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_record_meta
    add sp, sp, #48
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
    b .Llaxis_reader_native_class_matches_body
.Llaxis_reader_native_class_matches_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_class_matches, .-laxis_reader_native_class_matches
.p2align 2
.global laxis_reader_native_instance_p
.type laxis_reader_native_instance_p,%function
laxis_reader_native_instance_p:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_instance_p_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_instance_p_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #17
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_instance_p_ltcbaf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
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
    bl laxis_native_record_meta
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_class_matches
    add sp, sp, #48
    b .Llaxis_reader_native_instance_p_ltcbaj
.Llaxis_reader_native_instance_p_ltcbaf:
    movz x0, #0
.Llaxis_reader_native_instance_p_ltcbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_instance_p_body_return
.Llaxis_reader_native_instance_p_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_instance_p_body_return
.Llaxis_reader_native_instance_p_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_instance_p, .-laxis_reader_native_instance_p
.p2align 2
.global laxis_reader_native_instance_field
.type laxis_reader_native_instance_field,%function
laxis_reader_native_instance_field:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_instance_field_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #17
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_instance_field_qf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_instance_field_qj
.Llaxis_reader_native_instance_field_qf:
    movz x0, #0
.Llaxis_reader_native_instance_field_qj:
    cbz x0, .Llaxis_reader_native_instance_field_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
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
    bl laxis_native_record_meta
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_record_meta
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_slot_index_of
    add sp, sp, #64
    b .Llaxis_reader_native_instance_field_body_return
.Llaxis_reader_native_instance_field_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_instance_field_body_return
.Llaxis_reader_native_instance_field_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_instance_field, .-laxis_reader_native_instance_field
.p2align 2
.global laxis_reader_native_raw_slot
.type laxis_reader_native_raw_slot,%function
laxis_reader_native_raw_slot:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_raw_slot_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_instance_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_raw_slot_llf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_raw_slot_body_return
.Llaxis_reader_native_raw_slot_llf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_record_read
    add sp, sp, #48
    b .Llaxis_reader_native_raw_slot_body_return
.Llaxis_reader_native_raw_slot_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_raw_slot, .-laxis_reader_native_raw_slot
.p2align 2
.global laxis_reader_native_raw_set_slot
.type laxis_reader_native_raw_set_slot,%function
laxis_reader_native_raw_set_slot:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_raw_set_slot_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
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
    bl laxis_reader_native_instance_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_raw_set_slot_llf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_raw_set_slot_body_return
.Llaxis_reader_native_raw_set_slot_llf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_raw_set_slot_llef
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_raw_set_slot_body_return
.Llaxis_reader_native_raw_set_slot_llef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_record_write
    add sp, sp, #64
    b .Llaxis_reader_native_raw_set_slot_body_return
.Llaxis_reader_native_raw_set_slot_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_raw_set_slot, .-laxis_reader_native_raw_set_slot
.p2align 2
.global laxis_reader_debug_literal_byte
.type laxis_reader_debug_literal_byte,%function
laxis_reader_debug_literal_byte:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_debug_literal_byte_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_debug_literal_byte_f
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #16
    b.hs .Llaxis_reader_debug_literal_byte_tbad
    adrp x9, .Llaxis_reader_debug_literal_byte_tdata
    add x9, x9, :lo12:.Llaxis_reader_debug_literal_byte_tdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_debug_literal_byte_tdone
.Llaxis_reader_debug_literal_byte_tbad:
    mov x0, #-1
.Llaxis_reader_debug_literal_byte_tdone:
.pushsection .rodata
.Llaxis_reader_debug_literal_byte_tdata:
.byte 78
.byte 111
.byte 32
.byte 100
.byte 101
.byte 98
.byte 117
.byte 103
.byte 32
.byte 115
.byte 101
.byte 115
.byte 115
.byte 105
.byte 111
.byte 110
.popsection
    b .Llaxis_reader_debug_literal_byte_body_return
.Llaxis_reader_debug_literal_byte_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_debug_literal_byte_ef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #29
    b.hs .Llaxis_reader_debug_literal_byte_etbad
    adrp x9, .Llaxis_reader_debug_literal_byte_etdata
    add x9, x9, :lo12:.Llaxis_reader_debug_literal_byte_etdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_debug_literal_byte_etdone
.Llaxis_reader_debug_literal_byte_etbad:
    mov x0, #-1
.Llaxis_reader_debug_literal_byte_etdone:
.pushsection .rodata
.Llaxis_reader_debug_literal_byte_etdata:
.byte 87
.byte 97
.byte 116
.byte 99
.byte 104
.byte 32
.byte 109
.byte 117
.byte 115
.byte 116
.byte 32
.byte 98
.byte 101
.byte 32
.byte 97
.byte 32
.byte 118
.byte 97
.byte 114
.byte 105
.byte 97
.byte 98
.byte 108
.byte 101
.byte 32
.byte 110
.byte 97
.byte 109
.byte 101
.popsection
    b .Llaxis_reader_debug_literal_byte_body_return
.Llaxis_reader_debug_literal_byte_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_debug_literal_byte_eef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #25
    b.hs .Llaxis_reader_debug_literal_byte_eetbad
    adrp x9, .Llaxis_reader_debug_literal_byte_eetdata
    add x9, x9, :lo12:.Llaxis_reader_debug_literal_byte_eetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_debug_literal_byte_eetdone
.Llaxis_reader_debug_literal_byte_eetbad:
    mov x0, #-1
.Llaxis_reader_debug_literal_byte_eetdone:
.pushsection .rodata
.Llaxis_reader_debug_literal_byte_eetdata:
.byte 85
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
.byte 32
.byte 116
.byte 104
.byte 105
.byte 115
.byte 32
.byte 102
.byte 114
.byte 97
.byte 109
.byte 101
.popsection
    b .Llaxis_reader_debug_literal_byte_body_return
.Llaxis_reader_debug_literal_byte_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_debug_literal_byte_eeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #44
    b.hs .Llaxis_reader_debug_literal_byte_eeetbad
    adrp x9, .Llaxis_reader_debug_literal_byte_eeetdata
    add x9, x9, :lo12:.Llaxis_reader_debug_literal_byte_eeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_debug_literal_byte_eeetdone
.Llaxis_reader_debug_literal_byte_eeetbad:
    mov x0, #-1
.Llaxis_reader_debug_literal_byte_eeetdone:
.pushsection .rodata
.Llaxis_reader_debug_literal_byte_eeetdata:
.byte 87
.byte 97
.byte 116
.byte 99
.byte 104
.byte 32
.byte 118
.byte 97
.byte 108
.byte 117
.byte 101
.byte 32
.byte 99
.byte 97
.byte 110
.byte 110
.byte 111
.byte 116
.byte 32
.byte 98
.byte 101
.byte 32
.byte 100
.byte 105
.byte 115
.byte 112
.byte 108
.byte 97
.byte 121
.byte 101
.byte 100
.byte 32
.byte 110
.byte 97
.byte 116
.byte 105
.byte 118
.byte 101
.byte 108
.byte 121
.byte 32
.byte 121
.byte 101
.byte 116
.popsection
    b .Llaxis_reader_debug_literal_byte_body_return
.Llaxis_reader_debug_literal_byte_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_debug_literal_byte_eeeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #5
    b.hs .Llaxis_reader_debug_literal_byte_eeeetbad
    adrp x9, .Llaxis_reader_debug_literal_byte_eeeetdata
    add x9, x9, :lo12:.Llaxis_reader_debug_literal_byte_eeeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_debug_literal_byte_eeeetdone
.Llaxis_reader_debug_literal_byte_eeeetbad:
    mov x0, #-1
.Llaxis_reader_debug_literal_byte_eeeetdone:
.pushsection .rodata
.Llaxis_reader_debug_literal_byte_eeeetdata:
.byte 102
.byte 97
.byte 108
.byte 115
.byte 101
.popsection
    b .Llaxis_reader_debug_literal_byte_body_return
.Llaxis_reader_debug_literal_byte_eeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_debug_literal_byte_eeeeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #4
    b.hs .Llaxis_reader_debug_literal_byte_eeeeetbad
    adrp x9, .Llaxis_reader_debug_literal_byte_eeeeetdata
    add x9, x9, :lo12:.Llaxis_reader_debug_literal_byte_eeeeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_debug_literal_byte_eeeeetdone
.Llaxis_reader_debug_literal_byte_eeeeetbad:
    mov x0, #-1
.Llaxis_reader_debug_literal_byte_eeeeetdone:
.pushsection .rodata
.Llaxis_reader_debug_literal_byte_eeeeetdata:
.byte 116
.byte 114
.byte 117
.byte 101
.popsection
    b .Llaxis_reader_debug_literal_byte_body_return
.Llaxis_reader_debug_literal_byte_eeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_debug_literal_byte_eeeeeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #4
    b.hs .Llaxis_reader_debug_literal_byte_eeeeeetbad
    adrp x9, .Llaxis_reader_debug_literal_byte_eeeeeetdata
    add x9, x9, :lo12:.Llaxis_reader_debug_literal_byte_eeeeeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_debug_literal_byte_eeeeeetdone
.Llaxis_reader_debug_literal_byte_eeeeeetbad:
    mov x0, #-1
.Llaxis_reader_debug_literal_byte_eeeeeetdone:
.pushsection .rodata
.Llaxis_reader_debug_literal_byte_eeeeeetdata:
.byte 117
.byte 110
.byte 105
.byte 116
.popsection
    b .Llaxis_reader_debug_literal_byte_body_return
.Llaxis_reader_debug_literal_byte_eeeeeef:
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #10
    b.hs .Llaxis_reader_debug_literal_byte_eeeeeeebad
    adrp x9, .Llaxis_reader_debug_literal_byte_eeeeeeedata
    add x9, x9, :lo12:.Llaxis_reader_debug_literal_byte_eeeeeeedata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_debug_literal_byte_eeeeeeedone
.Llaxis_reader_debug_literal_byte_eeeeeeebad:
    mov x0, #-1
.Llaxis_reader_debug_literal_byte_eeeeeeedone:
.pushsection .rodata
.Llaxis_reader_debug_literal_byte_eeeeeeedata:
.byte 60
.byte 102
.byte 117
.byte 110
.byte 99
.byte 116
.byte 105
.byte 111
.byte 110
.byte 62
.popsection
    b .Llaxis_reader_debug_literal_byte_body_return
.Llaxis_reader_debug_literal_byte_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_debug_literal_byte, .-laxis_reader_debug_literal_byte
.p2align 2
.global laxis_reader_debug_literal
.type laxis_reader_debug_literal,%function
laxis_reader_debug_literal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_debug_literal_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_debug_literal_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_debug_literal_lf
    movz x0, #0
    b .Llaxis_reader_debug_literal_body_return
.Llaxis_reader_debug_literal_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_debug_literal_lelf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_debug_literal_body_return
.Llaxis_reader_debug_literal_lelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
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
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_debug_literal_body
.Llaxis_reader_debug_literal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_debug_literal, .-laxis_reader_debug_literal
.p2align 2
.global laxis_reader_datum_text_bytes
.type laxis_reader_datum_text_bytes,%function
laxis_reader_datum_text_bytes:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_datum_text_bytes_body:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_text_bytes_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #34
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    b .Llaxis_reader_datum_text_bytes_body_return
.Llaxis_reader_datum_text_bytes_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_text_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_text_bytes_elvf
    movz x0, #110
    b .Llaxis_reader_datum_text_bytes_elvj
.Llaxis_reader_datum_text_bytes_elvf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_text_bytes_elvef
    movz x0, #116
    b .Llaxis_reader_datum_text_bytes_elvej
.Llaxis_reader_datum_text_bytes_elvef:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #13
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_text_bytes_elveef
    movz x0, #114
    b .Llaxis_reader_datum_text_bytes_elveej
.Llaxis_reader_datum_text_bytes_elveef:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_text_bytes_elveeef
    movz x0, #98
    b .Llaxis_reader_datum_text_bytes_elveeej
.Llaxis_reader_datum_text_bytes_elveeef:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #12
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_text_bytes_elveeeef
    movz x0, #102
    b .Llaxis_reader_datum_text_bytes_elveeeej
.Llaxis_reader_datum_text_bytes_elveeeef:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #34
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_text_bytes_elveeeeeqf
    movz x0, #1
    b .Llaxis_reader_datum_text_bytes_elveeeeeqj
.Llaxis_reader_datum_text_bytes_elveeeeeqf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #92
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_datum_text_bytes_elveeeeeqj:
    cbz x0, .Llaxis_reader_datum_text_bytes_elveeeeef
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_datum_text_bytes_elveeeeej
.Llaxis_reader_datum_text_bytes_elveeeeef:
    movz x0, #0
.Llaxis_reader_datum_text_bytes_elveeeeej:
.Llaxis_reader_datum_text_bytes_elveeeej:
.Llaxis_reader_datum_text_bytes_elveeej:
.Llaxis_reader_datum_text_bytes_elveej:
.Llaxis_reader_datum_text_bytes_elvej:
.Llaxis_reader_datum_text_bytes_elvj:
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_datum_text_bytes_ellvf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #92
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    b .Llaxis_reader_datum_text_bytes_ellvj
.Llaxis_reader_datum_text_bytes_ellvf:
    movz x0, #0
.Llaxis_reader_datum_text_bytes_ellvj:
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_text_bytes_elllf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_datum_text_bytes_body_return
.Llaxis_reader_datum_text_bytes_elllf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_datum_text_bytes_elllevcbaf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_datum_text_bytes_elllevcbaj
.Llaxis_reader_datum_text_bytes_elllevcbaf:
    sub x9, x29, #96
    ldr x0, [x9]
.Llaxis_reader_datum_text_bytes_elllevcbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_text_bytes_elllelf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_datum_text_bytes_body_return
.Llaxis_reader_datum_text_bytes_elllelf:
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
    b .Llaxis_reader_datum_text_bytes_body
.Llaxis_reader_datum_text_bytes_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_datum_text_bytes, .-laxis_reader_datum_text_bytes
.p2align 2
.global laxis_reader_datum_write_pair
.type laxis_reader_datum_write_pair,%function
laxis_reader_datum_write_pair:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_datum_write_pair_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_write_pair_f
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #41
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    b .Llaxis_reader_datum_write_pair_body_return
.Llaxis_reader_datum_write_pair_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_write_pair_ef
    sub x9, x29, #96
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_datum_write_pair_etvf
    movz x0, #0
    b .Llaxis_reader_datum_write_pair_etvj
.Llaxis_reader_datum_write_pair_etvf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
.Llaxis_reader_datum_write_pair_etvj:
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_write_pair_etlf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_datum_write_pair_body_return
.Llaxis_reader_datum_write_pair_etlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_datum_write_value
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_write_pair_etlelf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_datum_write_pair_body_return
.Llaxis_reader_datum_write_pair_etlelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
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
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    stur x6, [x29, #-112]
    sub sp, x29, #112
    b .Llaxis_reader_datum_write_pair_body
.Llaxis_reader_datum_write_pair_ef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_write_pair_eelf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_datum_write_pair_body_return
.Llaxis_reader_datum_write_pair_eelf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #46
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_write_pair_eelelf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_datum_write_pair_body_return
.Llaxis_reader_datum_write_pair_eelelf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_write_pair_eelelelf
    sub x9, x29, #160
    ldr x0, [x9]
    b .Llaxis_reader_datum_write_pair_body_return
.Llaxis_reader_datum_write_pair_eelelelf:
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
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_datum_write_value
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_write_pair_eelelelelf
    sub x9, x29, #176
    ldr x0, [x9]
    b .Llaxis_reader_datum_write_pair_body_return
.Llaxis_reader_datum_write_pair_eelelelelf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #41
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    b .Llaxis_reader_datum_write_pair_body_return
.Llaxis_reader_datum_write_pair_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_datum_write_pair, .-laxis_reader_datum_write_pair
.p2align 2
.global laxis_reader_datum_queue_prefix
.type laxis_reader_datum_queue_prefix,%function
laxis_reader_datum_queue_prefix:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_datum_queue_prefix_body:
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #15
    b.hs .Llaxis_reader_datum_queue_prefix_vbad
    adrp x9, .Llaxis_reader_datum_queue_prefix_vdata
    add x9, x9, :lo12:.Llaxis_reader_datum_queue_prefix_vdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_datum_queue_prefix_vdone
.Llaxis_reader_datum_queue_prefix_vbad:
    mov x0, #-1
.Llaxis_reader_datum_queue_prefix_vdone:
.pushsection .rodata
.Llaxis_reader_datum_queue_prefix_vdata:
.byte 60
.byte 98
.byte 111
.byte 117
.byte 110
.byte 100
.byte 101
.byte 100
.byte 45
.byte 113
.byte 117
.byte 101
.byte 117
.byte 101
.byte 32
.popsection
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_queue_prefix_lf
    movz x0, #0
    b .Llaxis_reader_datum_queue_prefix_body_return
.Llaxis_reader_datum_queue_prefix_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_queue_prefix_lelf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_datum_queue_prefix_body_return
.Llaxis_reader_datum_queue_prefix_lelf:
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
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    sub sp, x29, #32
    b .Llaxis_reader_datum_queue_prefix_body
.Llaxis_reader_datum_queue_prefix_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_datum_queue_prefix, .-laxis_reader_datum_queue_prefix
.p2align 2
.global laxis_reader_datum_write_queue_preview
.type laxis_reader_datum_write_queue_preview,%function
laxis_reader_datum_write_queue_preview:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_datum_write_queue_preview_body:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #25
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_write_queue_preview_vf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ring_storage_count
    add sp, sp, #32
    b .Llaxis_reader_datum_write_queue_preview_vj
.Llaxis_reader_datum_write_queue_preview_vf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_sparse_queue_observe
    add sp, sp, #32
.Llaxis_reader_datum_write_queue_preview_vj:
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_write_queue_preview_lf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_datum_write_queue_preview_body_return
.Llaxis_reader_datum_write_queue_preview_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_datum_queue_prefix
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_write_queue_preview_lelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_datum_write_queue_preview_body_return
.Llaxis_reader_datum_write_queue_preview_lelf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_text_word
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_write_queue_preview_lelelf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_datum_write_queue_preview_body_return
.Llaxis_reader_datum_write_queue_preview_lelelf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #62
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    b .Llaxis_reader_datum_write_queue_preview_body_return
.Llaxis_reader_datum_write_queue_preview_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_datum_write_queue_preview, .-laxis_reader_datum_write_queue_preview
.p2align 2
.global laxis_reader_datum_write_value
.type laxis_reader_datum_write_value,%function
laxis_reader_datum_write_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_datum_write_value_body:
    movz x0, #128
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_write_value_f
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_datum_write_value_body_return
.Llaxis_reader_datum_write_value_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_write_value_elqf
    movz x0, #1
    b .Llaxis_reader_datum_write_value_elqj
.Llaxis_reader_datum_write_value_elqf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_datum_write_value_elqj:
    cbz x0, .Llaxis_reader_datum_write_value_elf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #40
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_write_value_eltlf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_datum_write_value_body_return
.Llaxis_reader_datum_write_value_eltlf:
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
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    bl laxis_reader_datum_write_pair
    add sp, sp, #112
    b .Llaxis_reader_datum_write_value_body_return
.Llaxis_reader_datum_write_value_elf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_write_value_elef
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #34
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_datum_write_value_eletlf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_datum_write_value_body_return
.Llaxis_reader_datum_write_value_eletlf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_size
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_datum_text_bytes
    add sp, sp, #80
    b .Llaxis_reader_datum_write_value_body_return
.Llaxis_reader_datum_write_value_elef:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_write_value_eleef
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    cbz x0, .Llaxis_reader_datum_write_value_eleetcbaf
    movz x0, #6
    b .Llaxis_reader_datum_write_value_eleetcbaj
.Llaxis_reader_datum_write_value_eleetcbaf:
    movz x0, #5
.Llaxis_reader_datum_write_value_eleetcbaj:
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_debug_literal
    add sp, sp, #48
    b .Llaxis_reader_datum_write_value_body_return
.Llaxis_reader_datum_write_value_eleef:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #14
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_write_value_eleeef
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_debug_literal
    add sp, sp, #48
    b .Llaxis_reader_datum_write_value_body_return
.Llaxis_reader_datum_write_value_eleeef:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_write_value_eleeeeqf
    movz x0, #1
    b .Llaxis_reader_datum_write_value_eleeeeqj
.Llaxis_reader_datum_write_value_eleeeeqf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #11
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_datum_write_value_eleeeeqj:
    cbz x0, .Llaxis_reader_datum_write_value_eleeeef
    sub x9, x29, #96
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_datum_write_value_eleeeetf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_debug_literal
    add sp, sp, #48
    b .Llaxis_reader_datum_write_value_body_return
.Llaxis_reader_datum_write_value_eleeeetf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_datum_write_value_body_return
.Llaxis_reader_datum_write_value_eleeeef:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_write_value_eleeeeeqf
    movz x0, #1
    b .Llaxis_reader_datum_write_value_eleeeeeqj
.Llaxis_reader_datum_write_value_eleeeeeqf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_datum_write_value_eleeeeeqj:
    cbz x0, .Llaxis_reader_datum_write_value_eleeeeef
    sub x9, x29, #32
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
    bl laxis_reader_native_text_append_value
    add sp, sp, #48
    b .Llaxis_reader_datum_write_value_body_return
.Llaxis_reader_datum_write_value_eleeeeef:
    sub x9, x29, #96
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_datum_write_value_eleeeeeeqf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #25
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_datum_write_value_eleeeeeeqtf
    movz x0, #1
    b .Llaxis_reader_datum_write_value_eleeeeeeqtj
.Llaxis_reader_datum_write_value_eleeeeeeqtf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #55
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_datum_write_value_eleeeeeeqtj:
    b .Llaxis_reader_datum_write_value_eleeeeeeqj
.Llaxis_reader_datum_write_value_eleeeeeeqf:
    movz x0, #0
.Llaxis_reader_datum_write_value_eleeeeeeqj:
    cbz x0, .Llaxis_reader_datum_write_value_eleeeeeef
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
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_datum_write_queue_preview
    add sp, sp, #80
    b .Llaxis_reader_datum_write_value_body_return
.Llaxis_reader_datum_write_value_eleeeeeef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_datum_write_value_body_return
.Llaxis_reader_datum_write_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_datum_write_value, .-laxis_reader_datum_write_value
.p2align 2
.global laxis_reader_native_studio_data_repr
.type laxis_reader_native_studio_data_repr,%function
laxis_reader_native_studio_data_repr:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_studio_data_repr_body:
    bl laxis_native_text_sink_new
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_studio_data_repr_lf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_studio_data_repr_body_return
.Llaxis_reader_native_studio_data_repr_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_datum_write_value
    add sp, sp, #96
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_text_sink_done
    add sp, sp, #48
    b .Llaxis_reader_native_studio_data_repr_body_return
.Llaxis_reader_native_studio_data_repr_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_studio_data_repr, .-laxis_reader_native_studio_data_repr
.p2align 2
.global laxis_reader_test_unprintable
.type laxis_reader_test_unprintable,%function
laxis_reader_test_unprintable:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_test_unprintable_body:
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #19
    b.hs .Llaxis_reader_test_unprintable_vbad
    adrp x9, .Llaxis_reader_test_unprintable_vdata
    add x9, x9, :lo12:.Llaxis_reader_test_unprintable_vdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_test_unprintable_vdone
.Llaxis_reader_test_unprintable_vbad:
    mov x0, #-1
.Llaxis_reader_test_unprintable_vdone:
.pushsection .rodata
.Llaxis_reader_test_unprintable_vdata:
.byte 60
.byte 117
.byte 110
.byte 112
.byte 114
.byte 105
.byte 110
.byte 116
.byte 97
.byte 98
.byte 108
.byte 101
.byte 32
.byte 118
.byte 97
.byte 108
.byte 117
.byte 101
.byte 62
.popsection
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_test_unprintable_lf
    movz x0, #0
    b .Llaxis_reader_test_unprintable_body_return
.Llaxis_reader_test_unprintable_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_test_unprintable_lelf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_test_unprintable_body_return
.Llaxis_reader_test_unprintable_lelf:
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
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    sub sp, x29, #32
    b .Llaxis_reader_test_unprintable_body
.Llaxis_reader_test_unprintable_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_test_unprintable, .-laxis_reader_test_unprintable
.p2align 2
.global laxis_reader_native_test_unprintable
.type laxis_reader_native_test_unprintable,%function
laxis_reader_native_test_unprintable:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_native_test_unprintable_body:
    bl laxis_native_text_sink_new
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_test_unprintable_lf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_test_unprintable_body_return
.Llaxis_reader_native_test_unprintable_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_test_unprintable
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_text_sink_done
    add sp, sp, #48
    b .Llaxis_reader_native_test_unprintable_body_return
.Llaxis_reader_native_test_unprintable_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_test_unprintable, .-laxis_reader_native_test_unprintable
.p2align 2
.global laxis_reader_native_test_repr
.type laxis_reader_native_test_repr,%function
laxis_reader_native_test_repr:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_test_repr_body:
    bl laxis_native_text_sink_new
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_test_repr_lf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_test_repr_body_return
.Llaxis_reader_native_test_repr_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_datum_write_value
    add sp, sp, #96
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_text_sink_done
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_test_repr_lelf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_native_test_unprintable
    add sp, sp, #16
    b .Llaxis_reader_native_test_repr_body_return
.Llaxis_reader_native_test_repr_lelf:
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_test_repr_body_return
.Llaxis_reader_native_test_repr_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_test_repr, .-laxis_reader_native_test_repr
.p2align 2
.global laxis_reader_debug_reply_pair
.type laxis_reader_debug_reply_pair,%function
laxis_reader_debug_reply_pair:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_debug_reply_pair_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_debug_reply_pair_f
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_debug_reply_pair_body_return
.Llaxis_reader_debug_reply_pair_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_debug_reply_pair_elf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_debug_reply_pair_body_return
.Llaxis_reader_debug_reply_pair_elf:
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
    bl laxis_native_startup_pair
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_debug_reply_pair_elelf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_debug_reply_pair_body_return
.Llaxis_reader_debug_reply_pair_elelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_pair
    add sp, sp, #48
    b .Llaxis_reader_debug_reply_pair_body_return
.Llaxis_reader_debug_reply_pair_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_debug_reply_pair, .-laxis_reader_debug_reply_pair
.p2align 2
.global laxis_reader_native_debug_watch_reply
.type laxis_reader_native_debug_watch_reply,%function
laxis_reader_native_debug_watch_reply:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_debug_watch_reply_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_debug_watch_reply_lqf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_debug_watch_reply_lqj
.Llaxis_reader_native_debug_watch_reply_lqf:
    movz x0, #0
.Llaxis_reader_native_debug_watch_reply_lqj:
    cbz x0, .Llaxis_reader_native_debug_watch_reply_lf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_native_debug_watch_reply_body_return
.Llaxis_reader_native_debug_watch_reply_lf:
    bl laxis_native_text_sink_new
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_debug_watch_reply_lelf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_debug_watch_reply_body_return
.Llaxis_reader_native_debug_watch_reply_lelf:
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_native_debug_watch_reply_lelevf
    sub x9, x29, #80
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
    bl laxis_reader_debug_literal
    add sp, sp, #48
    b .Llaxis_reader_native_debug_watch_reply_lelevj
.Llaxis_reader_native_debug_watch_reply_lelevf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_datum_write_value
    add sp, sp, #96
.Llaxis_reader_native_debug_watch_reply_lelevj:
    str x0, [sp, #-16]!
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
    bl laxis_native_text_sink_done
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_debug_watch_reply_lelellqf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_debug_watch_reply_lelellqj
.Llaxis_reader_native_debug_watch_reply_lelellqf:
    movz x0, #0
.Llaxis_reader_native_debug_watch_reply_lelellqj:
    cbz x0, .Llaxis_reader_native_debug_watch_reply_lelellf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_native_debug_watch_reply_body
.Llaxis_reader_native_debug_watch_reply_lelellf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_debug_reply_pair
    add sp, sp, #48
    b .Llaxis_reader_native_debug_watch_reply_body_return
.Llaxis_reader_native_debug_watch_reply_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_debug_watch_reply, .-laxis_reader_native_debug_watch_reply
.p2align 2
.global laxis_reader_wiki_keys_present
.type laxis_reader_wiki_keys_present,%function
laxis_reader_wiki_keys_present:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_wiki_keys_present_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_wiki_keys_present_f
    movz x0, #1
    b .Llaxis_reader_wiki_keys_present_body_return
.Llaxis_reader_wiki_keys_present_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_wiki_keys_present_elf
    sub x9, x29, #16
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
    bl laxis_reader_dictionary_find_slot
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_wiki_keys_present_eltlf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_wiki_keys_present_body_return
.Llaxis_reader_wiki_keys_present_eltlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_dictionary_read
    add sp, sp, #64
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_wiki_keys_present_eltlef
    movz x0, #0
    b .Llaxis_reader_wiki_keys_present_body_return
.Llaxis_reader_wiki_keys_present_eltlef:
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
    bl laxis_arena_cdr
    add sp, sp, #32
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
    b .Llaxis_reader_wiki_keys_present_body
.Llaxis_reader_wiki_keys_present_elf:
    movz x0, #0
    b .Llaxis_reader_wiki_keys_present_body_return
.Llaxis_reader_wiki_keys_present_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_wiki_keys_present, .-laxis_reader_wiki_keys_present
.p2align 2
.global laxis_reader_wiki_keys_distinct
.type laxis_reader_wiki_keys_distinct,%function
laxis_reader_wiki_keys_distinct:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_wiki_keys_distinct_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_wiki_keys_distinct_f
    movz x0, #1
    b .Llaxis_reader_wiki_keys_distinct_body_return
.Llaxis_reader_wiki_keys_distinct_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_slot_index_of
    add sp, sp, #64
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_wiki_keys_distinct_elf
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
    b .Llaxis_reader_wiki_keys_distinct_body
.Llaxis_reader_wiki_keys_distinct_elf:
    movz x0, #2
    b .Llaxis_reader_wiki_keys_distinct_body_return
.Llaxis_reader_wiki_keys_distinct_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_wiki_keys_distinct, .-laxis_reader_wiki_keys_distinct
.p2align 2
.global laxis_reader_native_wiki_key_check
.type laxis_reader_native_wiki_key_check,%function
laxis_reader_native_wiki_key_check:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_wiki_key_check_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_wiki_key_check_lf
    sub x9, x29, #80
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
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_wiki_key_check_ltlqf
    movz x0, #1
    b .Llaxis_reader_native_wiki_key_check_ltlqj
.Llaxis_reader_native_wiki_key_check_ltlqf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_wiki_key_check_ltlqj:
    cbz x0, .Llaxis_reader_native_wiki_key_check_ltlf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    b .Llaxis_reader_native_wiki_key_check_body_return
.Llaxis_reader_native_wiki_key_check_ltlf:
    sub x9, x29, #80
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
    bl laxis_reader_wiki_keys_present
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_wiki_key_check_ltlelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_native_wiki_key_check_body_return
.Llaxis_reader_native_wiki_key_check_ltlelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_native_wiki_key_check_ltlelecbaf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_wiki_keys_distinct
    add sp, sp, #32
    b .Llaxis_reader_native_wiki_key_check_ltlelecbaj
.Llaxis_reader_native_wiki_key_check_ltlelecbaf:
    movz x0, #0
.Llaxis_reader_native_wiki_key_check_ltlelecbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    b .Llaxis_reader_native_wiki_key_check_body_return
.Llaxis_reader_native_wiki_key_check_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_wiki_key_check_body_return
.Llaxis_reader_native_wiki_key_check_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_wiki_key_check, .-laxis_reader_native_wiki_key_check
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.global laxis_reader_native_utf8_two
.type laxis_reader_native_utf8_two,%function
laxis_reader_native_utf8_two:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_utf8_two_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_utf8_two_lf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_utf8_two_body_return
.Llaxis_reader_native_utf8_two_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #128
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #63
    ldr x9, [sp], #16
    and x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    b .Llaxis_reader_native_utf8_two_body_return
.Llaxis_reader_native_utf8_two_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_utf8_two, .-laxis_reader_native_utf8_two
.p2align 2
.global laxis_reader_native_utf8_three
.type laxis_reader_native_utf8_three,%function
laxis_reader_native_utf8_three:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_utf8_three_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_utf8_three_lf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_utf8_three_body_return
.Llaxis_reader_native_utf8_three_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #128
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #63
    ldr x9, [sp], #16
    and x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_utf8_two
    add sp, sp, #48
    b .Llaxis_reader_native_utf8_three_body_return
.Llaxis_reader_native_utf8_three_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_utf8_three, .-laxis_reader_native_utf8_three
.p2align 2
.global laxis_reader_native_utf8_emit
.type laxis_reader_native_utf8_emit,%function
laxis_reader_native_utf8_emit:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_utf8_emit_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #128
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_utf8_emit_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    b .Llaxis_reader_native_utf8_emit_body_return
.Llaxis_reader_native_utf8_emit_f:
    sub x9, x29, #32
    ldr x0, [x9]
    lsr x0, x0, #6
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2048
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_utf8_emit_elf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #192
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_utf8_two
    add sp, sp, #48
    b .Llaxis_reader_native_utf8_emit_body_return
.Llaxis_reader_native_utf8_emit_elf:
    sub x9, x29, #48
    ldr x0, [x9]
    lsr x0, x0, #6
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #1, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_utf8_emit_elelf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #224
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_utf8_three
    add sp, sp, #64
    b .Llaxis_reader_native_utf8_emit_body_return
.Llaxis_reader_native_utf8_emit_elelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #240
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    lsr x0, x0, #6
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_sink_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_utf8_emit_elelelf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_utf8_emit_body_return
.Llaxis_reader_native_utf8_emit_elelelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #128
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #63
    ldr x9, [sp], #16
    and x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_utf8_three
    add sp, sp, #64
    b .Llaxis_reader_native_utf8_emit_body_return
.Llaxis_reader_native_utf8_emit_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_utf8_emit, .-laxis_reader_native_utf8_emit
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.global laxis_reader_native_utf8_continuation
.type laxis_reader_native_utf8_continuation,%function
laxis_reader_native_utf8_continuation:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_native_utf8_continuation_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_utf8_continuation_f
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_native_utf8_continuation_body_return
.Llaxis_reader_native_utf8_continuation_f:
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
    bl laxis_native_text_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_utf8_continuation_elqf
    movz x0, #1
    b .Llaxis_reader_native_utf8_continuation_elqj
.Llaxis_reader_native_utf8_continuation_elqf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_utf8_continuation_elqj:
    cbz x0, .Llaxis_reader_native_utf8_continuation_elf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_utf8_continuation_body_return
.Llaxis_reader_native_utf8_continuation_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #128
    str x0, [sp, #-16]!
    movz x0, #191
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    sub sp, x29, #96
    b .Llaxis_reader_native_utf8_continuation_body
.Llaxis_reader_native_utf8_continuation_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_utf8_continuation, .-laxis_reader_native_utf8_continuation
.p2align 2
.global laxis_reader_native_utf8_next
.type laxis_reader_native_utf8_next,%function
laxis_reader_native_utf8_next:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_utf8_next_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #128
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_utf8_next_f
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_native_utf8_next_body_return
.Llaxis_reader_native_utf8_next_f:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #194
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_utf8_next_ef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_utf8_next_body_return
.Llaxis_reader_native_utf8_next_ef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #224
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_utf8_next_eef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    movz x0, #128
    str x0, [sp, #-16]!
    movz x0, #191
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_native_utf8_continuation
    add sp, sp, #96
    b .Llaxis_reader_native_utf8_next_body_return
.Llaxis_reader_native_utf8_next_eef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #240
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_utf8_next_eeef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #224
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_utf8_next_eeetcbbbbaf
    movz x0, #160
    b .Llaxis_reader_native_utf8_next_eeetcbbbbaj
.Llaxis_reader_native_utf8_next_eeetcbbbbaf:
    movz x0, #128
.Llaxis_reader_native_utf8_next_eeetcbbbbaj:
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #237
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_utf8_next_eeetcbbbbbaf
    movz x0, #159
    b .Llaxis_reader_native_utf8_next_eeetcbbbbbaj
.Llaxis_reader_native_utf8_next_eeetcbbbbbaf:
    movz x0, #191
.Llaxis_reader_native_utf8_next_eeetcbbbbbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_native_utf8_continuation
    add sp, sp, #96
    b .Llaxis_reader_native_utf8_next_body_return
.Llaxis_reader_native_utf8_next_eeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #245
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_utf8_next_eeeef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #240
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_utf8_next_eeeetcbbbbaf
    movz x0, #144
    b .Llaxis_reader_native_utf8_next_eeeetcbbbbaj
.Llaxis_reader_native_utf8_next_eeeetcbbbbaf:
    movz x0, #128
.Llaxis_reader_native_utf8_next_eeeetcbbbbaj:
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #244
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_utf8_next_eeeetcbbbbbaf
    movz x0, #143
    b .Llaxis_reader_native_utf8_next_eeeetcbbbbbaj
.Llaxis_reader_native_utf8_next_eeeetcbbbbbaf:
    movz x0, #191
.Llaxis_reader_native_utf8_next_eeeetcbbbbbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_native_utf8_continuation
    add sp, sp, #96
    b .Llaxis_reader_native_utf8_next_body_return
.Llaxis_reader_native_utf8_next_eeeef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_utf8_next_body_return
.Llaxis_reader_native_utf8_next_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_utf8_next, .-laxis_reader_native_utf8_next
.p2align 2
.global laxis_reader_native_utf8_valid_tail
.type laxis_reader_native_utf8_valid_tail,%function
laxis_reader_native_utf8_valid_tail:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_utf8_valid_tail_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_utf8_valid_tail_f
    movz x0, #1
    b .Llaxis_reader_native_utf8_valid_tail_body_return
.Llaxis_reader_native_utf8_valid_tail_f:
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
    bl laxis_native_text_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_utf8_valid_tail_elf
    movz x0, #0
    b .Llaxis_reader_native_utf8_valid_tail_body_return
.Llaxis_reader_native_utf8_valid_tail_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_utf8_next
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_utf8_valid_tail_elelqf
    movz x0, #1
    b .Llaxis_reader_native_utf8_valid_tail_elelqj
.Llaxis_reader_native_utf8_valid_tail_elelqf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_utf8_valid_tail_elelqj:
    cbz x0, .Llaxis_reader_native_utf8_valid_tail_elelf
    movz x0, #0
    b .Llaxis_reader_native_utf8_valid_tail_body_return
.Llaxis_reader_native_utf8_valid_tail_elelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    b .Llaxis_reader_native_utf8_valid_tail_body
.Llaxis_reader_native_utf8_valid_tail_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_utf8_valid_tail, .-laxis_reader_native_utf8_valid_tail
.p2align 2
.global laxis_reader_native_text_valid_utf8
.type laxis_reader_native_text_valid_utf8,%function
laxis_reader_native_text_valid_utf8:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_text_valid_utf8_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_size
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_valid_utf8_llf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_text_valid_utf8_body_return
.Llaxis_reader_native_text_valid_utf8_llf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_utf8_valid_tail
    add sp, sp, #64
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_text_valid_utf8_body_return
.Llaxis_reader_native_text_valid_utf8_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_valid_utf8, .-laxis_reader_native_text_valid_utf8
.p2align 2
.global laxis_reader_native_utf8_scalar
.type laxis_reader_native_utf8_scalar,%function
laxis_reader_native_utf8_scalar:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_native_utf8_scalar_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_utf8_scalar_f
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_utf8_scalar_body_return
.Llaxis_reader_native_utf8_scalar_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #64
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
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
    bl laxis_native_text_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #128
    ldr x9, [sp], #16
    sub x0, x9, x0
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
    b .Llaxis_reader_native_utf8_scalar_body
.Llaxis_reader_native_utf8_scalar_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_utf8_scalar, .-laxis_reader_native_utf8_scalar
.p2align 2
.global laxis_reader_native_codepoint_walk
.type laxis_reader_native_codepoint_walk,%function
laxis_reader_native_codepoint_walk:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_native_codepoint_walk_body:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_codepoint_walk_f
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_codepoint_walk_body_return
.Llaxis_reader_native_codepoint_walk_f:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_codepoint_walk_ef
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_codepoint_walk_etf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_codepoint_walk_body_return
.Llaxis_reader_native_codepoint_walk_etf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_codepoint_walk_body_return
.Llaxis_reader_native_codepoint_walk_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_text_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_utf8_next
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_codepoint_walk_eelf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_codepoint_walk_body_return
.Llaxis_reader_native_codepoint_walk_eelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    sub sp, x29, #96
    b .Llaxis_reader_native_codepoint_walk_body
.Llaxis_reader_native_codepoint_walk_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_codepoint_walk, .-laxis_reader_native_codepoint_walk
.p2align 2
.global laxis_reader_native_text_codepoint_length
.type laxis_reader_native_text_codepoint_length,%function
laxis_reader_native_text_codepoint_length:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_text_codepoint_length_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_size
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_codepoint_length_llf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_text_codepoint_length_body_return
.Llaxis_reader_native_text_codepoint_length_llf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_native_codepoint_walk
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_codepoint_length_llelf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_text_codepoint_length_body_return
.Llaxis_reader_native_text_codepoint_length_llelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    b .Llaxis_reader_native_text_codepoint_length_body_return
.Llaxis_reader_native_text_codepoint_length_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_codepoint_length, .-laxis_reader_native_text_codepoint_length
.p2align 2
.global laxis_reader_native_text_codepoint_ref
.type laxis_reader_native_text_codepoint_ref,%function
laxis_reader_native_text_codepoint_ref:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_text_codepoint_ref_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_codepoint_ref_lf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_size
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_codepoint_ref_ltlqf
    movz x0, #1
    b .Llaxis_reader_native_text_codepoint_ref_ltlqj
.Llaxis_reader_native_text_codepoint_ref_ltlqf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_text_codepoint_ref_ltlqj:
    cbz x0, .Llaxis_reader_native_text_codepoint_ref_ltlf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_codepoint_ref_body_return
.Llaxis_reader_native_text_codepoint_ref_ltlf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_native_codepoint_walk
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_codepoint_ref_ltlelqf
    movz x0, #1
    b .Llaxis_reader_native_text_codepoint_ref_ltlelqj
.Llaxis_reader_native_text_codepoint_ref_ltlelqf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_text_codepoint_ref_ltlelqj:
    cbz x0, .Llaxis_reader_native_text_codepoint_ref_ltlelf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_codepoint_ref_body_return
.Llaxis_reader_native_text_codepoint_ref_ltlelf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_text_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_utf8_next
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_codepoint_ref_ltlelellqf
    movz x0, #1
    b .Llaxis_reader_native_text_codepoint_ref_ltlelellqj
.Llaxis_reader_native_text_codepoint_ref_ltlelellqf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_utf8_valid_tail
    add sp, sp, #64
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_text_codepoint_ref_ltlelellqj:
    cbz x0, .Llaxis_reader_native_text_codepoint_ref_ltlelellf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_codepoint_ref_body_return
.Llaxis_reader_native_text_codepoint_ref_ltlelellf:
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_codepoint_ref_ltlelellelcbacbbbbaf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_native_text_codepoint_ref_ltlelellelcbacbbbbaj
.Llaxis_reader_native_text_codepoint_ref_ltlelellelcbacbbbbaf:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_codepoint_ref_ltlelellelcbacbbbbaerf
    movz x0, #192
    b .Llaxis_reader_native_text_codepoint_ref_ltlelellelcbacbbbbaerj
.Llaxis_reader_native_text_codepoint_ref_ltlelellelcbacbbbbaerf:
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_codepoint_ref_ltlelellelcbacbbbbaeref
    movz x0, #224
    b .Llaxis_reader_native_text_codepoint_ref_ltlelellelcbacbbbbaerej
.Llaxis_reader_native_text_codepoint_ref_ltlelellelcbacbbbbaeref:
    movz x0, #240
.Llaxis_reader_native_text_codepoint_ref_ltlelellelcbacbbbbaerej:
.Llaxis_reader_native_text_codepoint_ref_ltlelellelcbacbbbbaerj:
    ldr x9, [sp], #16
    sub x0, x9, x0
.Llaxis_reader_native_text_codepoint_ref_ltlelellelcbacbbbbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_utf8_scalar
    add sp, sp, #80
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    b .Llaxis_reader_native_text_codepoint_ref_body_return
.Llaxis_reader_native_text_codepoint_ref_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_codepoint_ref_body_return
.Llaxis_reader_native_text_codepoint_ref_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_codepoint_ref, .-laxis_reader_native_text_codepoint_ref
.p2align 2
.global laxis_reader_native_text_codepoint_slice
.type laxis_reader_native_text_codepoint_slice,%function
laxis_reader_native_text_codepoint_slice:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_text_codepoint_slice_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_text_codepoint_slice_lqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_text_codepoint_slice_lqj
.Llaxis_reader_native_text_codepoint_slice_lqf:
    movz x0, #0
.Llaxis_reader_native_text_codepoint_slice_lqj:
    cbz x0, .Llaxis_reader_native_text_codepoint_slice_lf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_size
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_codepoint_slice_ltlqf
    movz x0, #1
    b .Llaxis_reader_native_text_codepoint_slice_ltlqj
.Llaxis_reader_native_text_codepoint_slice_ltlqf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_codepoint_slice_ltlqef
    movz x0, #1
    b .Llaxis_reader_native_text_codepoint_slice_ltlqej
.Llaxis_reader_native_text_codepoint_slice_ltlqef:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_text_codepoint_slice_ltlqej:
.Llaxis_reader_native_text_codepoint_slice_ltlqj:
    cbz x0, .Llaxis_reader_native_text_codepoint_slice_ltlf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_codepoint_slice_body_return
.Llaxis_reader_native_text_codepoint_slice_ltlf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_native_codepoint_walk
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_codepoint_slice_ltlelf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_native_text_codepoint_slice_body_return
.Llaxis_reader_native_text_codepoint_slice_ltlelf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_native_codepoint_walk
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_text_codepoint_slice_ltlelelqf
    movz x0, #1
    b .Llaxis_reader_native_text_codepoint_slice_ltlelelqj
.Llaxis_reader_native_text_codepoint_slice_ltlelelqf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_utf8_valid_tail
    add sp, sp, #64
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_text_codepoint_slice_ltlelelqj:
    cbz x0, .Llaxis_reader_native_text_codepoint_slice_ltlelelf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_codepoint_slice_body_return
.Llaxis_reader_native_text_codepoint_slice_ltlelelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_text_copy_slice
    add sp, sp, #64
    b .Llaxis_reader_native_text_codepoint_slice_body_return
.Llaxis_reader_native_text_codepoint_slice_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_text_codepoint_slice_body_return
.Llaxis_reader_native_text_codepoint_slice_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_text_codepoint_slice, .-laxis_reader_native_text_codepoint_slice
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.global laxis_reader_indexed_checked_size
.type laxis_reader_indexed_checked_size,%function
laxis_reader_indexed_checked_size:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_indexed_checked_size_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_indexed_checked_size_f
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
    bl laxis_native_indexed_size
    add sp, sp, #48
    b .Llaxis_reader_indexed_checked_size_body_return
.Llaxis_reader_indexed_checked_size_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_indexed_checked_size_body_return
.Llaxis_reader_indexed_checked_size_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_checked_size, .-laxis_reader_indexed_checked_size
.p2align 2
.global laxis_reader_indexed_list_fill
.type laxis_reader_indexed_list_fill,%function
laxis_reader_indexed_list_fill:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_indexed_list_fill_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_indexed_list_fill_f
    movz x0, #0
    b .Llaxis_reader_indexed_list_fill_body_return
.Llaxis_reader_indexed_list_fill_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_dictionary_data_budget
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_list_fill_ellf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_indexed_list_fill_body_return
.Llaxis_reader_indexed_list_fill_ellf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_map_store
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_list_fill_ellelf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_indexed_list_fill_body_return
.Llaxis_reader_indexed_list_fill_ellelf:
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
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #112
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
    b .Llaxis_reader_indexed_list_fill_body
.Llaxis_reader_indexed_list_fill_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_list_fill, .-laxis_reader_indexed_list_fill
.p2align 2
.global laxis_reader_indexed_values_fill
.type laxis_reader_indexed_values_fill,%function
laxis_reader_indexed_values_fill:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_indexed_values_fill_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_indexed_values_fill_f
    movz x0, #0
    b .Llaxis_reader_indexed_values_fill_body_return
.Llaxis_reader_indexed_values_fill_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_dictionary_data_budget
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_values_fill_ellf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_indexed_values_fill_body_return
.Llaxis_reader_indexed_values_fill_ellf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_map_store
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_values_fill_ellelf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_indexed_values_fill_body_return
.Llaxis_reader_indexed_values_fill_ellelf:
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
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    sub sp, x29, #96
    b .Llaxis_reader_indexed_values_fill_body
.Llaxis_reader_indexed_values_fill_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_values_fill, .-laxis_reader_indexed_values_fill
.p2align 2
.global laxis_reader_indexed_repeat_fill
.type laxis_reader_indexed_repeat_fill,%function
laxis_reader_indexed_repeat_fill:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_indexed_repeat_fill_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_indexed_repeat_fill_f
    movz x0, #0
    b .Llaxis_reader_indexed_repeat_fill_body_return
.Llaxis_reader_indexed_repeat_fill_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_map_store
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_repeat_fill_elf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_indexed_repeat_fill_body_return
.Llaxis_reader_indexed_repeat_fill_elf:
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
    b .Llaxis_reader_indexed_repeat_fill_body
.Llaxis_reader_indexed_repeat_fill_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_repeat_fill, .-laxis_reader_indexed_repeat_fill
.p2align 2
.global laxis_reader_indexed_list
.type laxis_reader_indexed_list,%function
laxis_reader_indexed_list:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_indexed_list_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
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
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_list_llf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_indexed_list_body_return
.Llaxis_reader_indexed_list_llf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_indexed_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_indexed_list_llelf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_indexed_list_body_return
.Llaxis_reader_indexed_list_llelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #8, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_indexed_list_fill
    add sp, sp, #80
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_native_indexed_finish
    add sp, sp, #80
    b .Llaxis_reader_indexed_list_body_return
.Llaxis_reader_indexed_list_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_list, .-laxis_reader_indexed_list
.p2align 2
.global laxis_reader_indexed_values
.type laxis_reader_indexed_values,%function
laxis_reader_indexed_values:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_indexed_values_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_indexed_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_indexed_values_lf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_indexed_values_body_return
.Llaxis_reader_indexed_values_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #8, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_indexed_values_fill
    add sp, sp, #96
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_native_indexed_finish
    add sp, sp, #80
    b .Llaxis_reader_indexed_values_body_return
.Llaxis_reader_indexed_values_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_values, .-laxis_reader_indexed_values
.p2align 2
.global laxis_reader_indexed_make_vector
.type laxis_reader_indexed_make_vector,%function
laxis_reader_indexed_make_vector:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_indexed_make_vector_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_indexed_make_vector_lf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #8, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_dictionary_data_budget
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_make_vector_ltlf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_indexed_make_vector_body_return
.Llaxis_reader_indexed_make_vector_ltlf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_make_vector_ltlef
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_indexed_make_vector_body_return
.Llaxis_reader_indexed_make_vector_ltlef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_indexed_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_indexed_make_vector_ltleelf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_indexed_make_vector_body_return
.Llaxis_reader_indexed_make_vector_ltleelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #22
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_indexed_repeat_fill
    add sp, sp, #64
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_native_indexed_finish
    add sp, sp, #80
    b .Llaxis_reader_indexed_make_vector_body_return
.Llaxis_reader_indexed_make_vector_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_indexed_make_vector_body_return
.Llaxis_reader_indexed_make_vector_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_make_vector, .-laxis_reader_indexed_make_vector
.p2align 2
.global laxis_reader_indexed_count_value
.type laxis_reader_indexed_count_value,%function
laxis_reader_indexed_count_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_indexed_count_value_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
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
    bl laxis_reader_indexed_checked_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_count_value_lf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_indexed_count_value_body_return
.Llaxis_reader_indexed_count_value_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_indexed_count_value_lef
    sub x9, x29, #16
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
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_indexed_count_value_body_return
.Llaxis_reader_indexed_count_value_lef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    b .Llaxis_reader_indexed_count_value_body_return
.Llaxis_reader_indexed_count_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_count_value, .-laxis_reader_indexed_count_value
.p2align 2
.global laxis_reader_indexed_predicate
.type laxis_reader_indexed_predicate,%function
laxis_reader_indexed_predicate:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_indexed_predicate_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_indexed_predicate_body_return
.Llaxis_reader_indexed_predicate_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_predicate, .-laxis_reader_indexed_predicate
.p2align 2
.global laxis_reader_indexed_checked_index
.type laxis_reader_indexed_checked_index,%function
laxis_reader_indexed_checked_index:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_indexed_checked_index_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_checked_index_qf
    movz x0, #0
    b .Llaxis_reader_indexed_checked_index_qj
.Llaxis_reader_indexed_checked_index_qf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_indexed_checked_index_qj:
    cbz x0, .Llaxis_reader_indexed_checked_index_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_checked_index_tlqf
    movz x0, #0
    b .Llaxis_reader_indexed_checked_index_tlqj
.Llaxis_reader_indexed_checked_index_tlqf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_indexed_checked_index_tlqj:
    cbz x0, .Llaxis_reader_indexed_checked_index_tlf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_indexed_checked_index_body_return
.Llaxis_reader_indexed_checked_index_tlf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_indexed_checked_index_body_return
.Llaxis_reader_indexed_checked_index_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_indexed_checked_index_body_return
.Llaxis_reader_indexed_checked_index_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_checked_index, .-laxis_reader_indexed_checked_index
.p2align 2
.global laxis_reader_indexed_ref
.type laxis_reader_indexed_ref,%function
laxis_reader_indexed_ref:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_indexed_ref_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_indexed_checked_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_indexed_checked_index
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_ref_llf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_indexed_ref_body_return
.Llaxis_reader_indexed_ref_llf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_indexed_read
    add sp, sp, #64
    b .Llaxis_reader_indexed_ref_body_return
.Llaxis_reader_indexed_ref_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_ref, .-laxis_reader_indexed_ref
.p2align 2
.global laxis_reader_indexed_set
.type laxis_reader_indexed_set,%function
laxis_reader_indexed_set:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_indexed_set_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_indexed_checked_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #8, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_dictionary_data_budget
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_indexed_checked_index
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_set_lllf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_indexed_set_body_return
.Llaxis_reader_indexed_set_lllf:
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_set_lllef
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_indexed_set_body_return
.Llaxis_reader_indexed_set_lllef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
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
    bl laxis_native_indexed_copy_replace
    add sp, sp, #80
    b .Llaxis_reader_indexed_set_body_return
.Llaxis_reader_indexed_set_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_set, .-laxis_reader_indexed_set
.p2align 2
.global laxis_reader_indexed_to_list_tail
.type laxis_reader_indexed_to_list_tail,%function
laxis_reader_indexed_to_list_tail:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_indexed_to_list_tail_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_indexed_to_list_tail_f
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_indexed_to_list_tail_body_return
.Llaxis_reader_indexed_to_list_tail_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_indexed_read
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_to_list_tail_elf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_indexed_to_list_tail_body_return
.Llaxis_reader_indexed_to_list_tail_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_pair
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_to_list_tail_elelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_indexed_to_list_tail_body_return
.Llaxis_reader_indexed_to_list_tail_elelf:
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
    sub x9, x29, #112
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
    b .Llaxis_reader_indexed_to_list_tail_body
.Llaxis_reader_indexed_to_list_tail_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_to_list_tail, .-laxis_reader_indexed_to_list_tail
.p2align 2
.global laxis_reader_indexed_to_list
.type laxis_reader_indexed_to_list,%function
laxis_reader_indexed_to_list:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_indexed_to_list_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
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
    bl laxis_reader_indexed_checked_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_to_list_lf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_indexed_to_list_body_return
.Llaxis_reader_indexed_to_list_lf:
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
    bl laxis_reader_indexed_to_list_tail
    add sp, sp, #80
    b .Llaxis_reader_indexed_to_list_body_return
.Llaxis_reader_indexed_to_list_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_to_list, .-laxis_reader_indexed_to_list
.p2align 2
.global laxis_reader_indexed_array_edit_fill
.type laxis_reader_indexed_array_edit_fill,%function
laxis_reader_indexed_array_edit_fill:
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
.Llaxis_reader_indexed_array_edit_fill_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_indexed_array_edit_fill_f
    movz x0, #0
    b .Llaxis_reader_indexed_array_edit_fill_body_return
.Llaxis_reader_indexed_array_edit_fill_f:
    sub x9, x29, #128
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_indexed_array_edit_fill_evf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_indexed_array_edit_fill_evtf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_indexed_array_edit_fill_evtj
.Llaxis_reader_indexed_array_edit_fill_evtf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_array_edit_fill_evtecbbaf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_indexed_array_edit_fill_evtecbbaj
.Llaxis_reader_indexed_array_edit_fill_evtecbbaf:
    sub x9, x29, #64
    ldr x0, [x9]
.Llaxis_reader_indexed_array_edit_fill_evtecbbaj:
    str x0, [sp, #-16]!
    movz x0, #23
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_indexed_read
    add sp, sp, #64
.Llaxis_reader_indexed_array_edit_fill_evtj:
    b .Llaxis_reader_indexed_array_edit_fill_evj
.Llaxis_reader_indexed_array_edit_fill_evf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_array_edit_fill_evecbbaf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_indexed_array_edit_fill_evecbbaj
.Llaxis_reader_indexed_array_edit_fill_evecbbaf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
.Llaxis_reader_indexed_array_edit_fill_evecbbaj:
    str x0, [sp, #-16]!
    movz x0, #23
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_indexed_read
    add sp, sp, #64
.Llaxis_reader_indexed_array_edit_fill_evj:
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_array_edit_fill_elf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_indexed_array_edit_fill_body_return
.Llaxis_reader_indexed_array_edit_fill_elf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_map_store
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_array_edit_fill_elelf
    sub x9, x29, #160
    ldr x0, [x9]
    b .Llaxis_reader_indexed_array_edit_fill_body_return
.Llaxis_reader_indexed_array_edit_fill_elelf:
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
    add x0, x9, x0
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
    sub x9, x29, #128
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
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    stur x6, [x29, #-112]
    stur x7, [x29, #-128]
    sub sp, x29, #128
    b .Llaxis_reader_indexed_array_edit_fill_body
.Llaxis_reader_indexed_array_edit_fill_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_array_edit_fill, .-laxis_reader_indexed_array_edit_fill
.p2align 2
.global laxis_reader_indexed_array_edit
.type laxis_reader_indexed_array_edit,%function
laxis_reader_indexed_array_edit:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_indexed_array_edit_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_indexed_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_indexed_array_edit_lf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_indexed_array_edit_body_return
.Llaxis_reader_indexed_array_edit_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #23
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    bl laxis_reader_indexed_array_edit_fill
    add sp, sp, #128
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_native_indexed_finish
    add sp, sp, #80
    b .Llaxis_reader_indexed_array_edit_body_return
.Llaxis_reader_indexed_array_edit_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_array_edit, .-laxis_reader_indexed_array_edit
.p2align 2
.global laxis_reader_indexed_array_insert
.type laxis_reader_indexed_array_insert,%function
laxis_reader_indexed_array_insert:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_indexed_array_insert_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #23
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_indexed_checked_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #8, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_dictionary_data_budget
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_array_insert_llf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_indexed_array_insert_body_return
.Llaxis_reader_indexed_array_insert_llf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_array_insert_llef
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_indexed_array_insert_body_return
.Llaxis_reader_indexed_array_insert_llef:
    sub x9, x29, #80
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_indexed_array_insert_lleevf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_indexed_array_insert_lleevj
.Llaxis_reader_indexed_array_insert_lleevf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_indexed_checked_index
    add sp, sp, #48
.Llaxis_reader_indexed_array_insert_lleevj:
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_array_insert_lleelf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_indexed_array_insert_body_return
.Llaxis_reader_indexed_array_insert_lleelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_indexed_array_edit
    add sp, sp, #96
    b .Llaxis_reader_indexed_array_insert_body_return
.Llaxis_reader_indexed_array_insert_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_array_insert, .-laxis_reader_indexed_array_insert
.p2align 2
.global laxis_reader_indexed_array_remove
.type laxis_reader_indexed_array_remove,%function
laxis_reader_indexed_array_remove:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_indexed_array_remove_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #23
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_indexed_checked_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_array_remove_llf
    sub x9, x29, #64
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_indexed_array_remove_lltvf
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_indexed_array_remove_lltvj
.Llaxis_reader_indexed_array_remove_lltvf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_indexed_checked_index
    add sp, sp, #48
.Llaxis_reader_indexed_array_remove_lltvj:
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_array_remove_lltlf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_indexed_array_remove_body_return
.Llaxis_reader_indexed_array_remove_lltlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_indexed_array_edit
    add sp, sp, #96
    b .Llaxis_reader_indexed_array_remove_body_return
.Llaxis_reader_indexed_array_remove_llf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_indexed_array_remove_body_return
.Llaxis_reader_indexed_array_remove_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_array_remove, .-laxis_reader_indexed_array_remove
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.global laxis_reader_array_list_size_value
.type laxis_reader_array_list_size_value,%function
laxis_reader_array_list_size_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_array_list_size_value_body:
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
    bl laxis_native_array_list_meta
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_size_value_lf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_array_list_size_value_body_return
.Llaxis_reader_array_list_size_value_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    b .Llaxis_reader_array_list_size_value_body_return
.Llaxis_reader_array_list_size_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_array_list_size_value, .-laxis_reader_array_list_size_value
.p2align 2
.global laxis_reader_array_list_p_value
.type laxis_reader_array_list_p_value,%function
laxis_reader_array_list_p_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_array_list_p_value_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #24
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_array_list_p_value_body_return
.Llaxis_reader_array_list_p_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_array_list_p_value, .-laxis_reader_array_list_p_value
.p2align 2
.global laxis_reader_array_list_at
.type laxis_reader_array_list_at,%function
laxis_reader_array_list_at:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_array_list_at_body:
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
    bl laxis_native_array_list_meta
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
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
    bl laxis_reader_indexed_checked_index
    add sp, sp, #48
    b .Llaxis_reader_array_list_at_body_return
.Llaxis_reader_array_list_at_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_array_list_at, .-laxis_reader_array_list_at
.p2align 2
.global laxis_reader_array_list_ref_value
.type laxis_reader_array_list_ref_value,%function
laxis_reader_array_list_ref_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_array_list_ref_value_body:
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
    bl laxis_reader_array_list_at
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_ref_value_lf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_array_list_ref_value_body_return
.Llaxis_reader_array_list_ref_value_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_array_list_get
    add sp, sp, #48
    b .Llaxis_reader_array_list_ref_value_body_return
.Llaxis_reader_array_list_ref_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_array_list_ref_value, .-laxis_reader_array_list_ref_value
.p2align 2
.global laxis_reader_array_list_tail
.type laxis_reader_array_list_tail,%function
laxis_reader_array_list_tail:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_array_list_tail_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_array_list_tail_f
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_array_list_tail_body_return
.Llaxis_reader_array_list_tail_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_array_list_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_tail_elf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_array_list_tail_body_return
.Llaxis_reader_array_list_tail_elf:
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
    bl laxis_native_startup_pair
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_tail_elelf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_array_list_tail_body_return
.Llaxis_reader_array_list_tail_elelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    b .Llaxis_reader_array_list_tail_body
.Llaxis_reader_array_list_tail_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_array_list_tail, .-laxis_reader_array_list_tail
.p2align 2
.global laxis_reader_array_list_to_list_value
.type laxis_reader_array_list_to_list_value,%function
laxis_reader_array_list_to_list_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_array_list_to_list_value_body:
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
    bl laxis_native_array_list_meta
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_to_list_value_lf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_array_list_to_list_value_body_return
.Llaxis_reader_array_list_to_list_value_lf:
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_array_list_tail
    add sp, sp, #64
    b .Llaxis_reader_array_list_to_list_value_body_return
.Llaxis_reader_array_list_to_list_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_array_list_to_list_value, .-laxis_reader_array_list_to_list_value
.p2align 2
.global laxis_reader_array_list_set_value
.type laxis_reader_array_list_set_value,%function
laxis_reader_array_list_set_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_array_list_set_value_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #8, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_dictionary_data_budget
    add sp, sp, #64
    str x0, [sp, #-16]!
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
    bl laxis_reader_array_list_at
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_set_value_lf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_array_list_set_value_body_return
.Llaxis_reader_array_list_set_value_lf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_set_value_lef
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_array_list_set_value_body_return
.Llaxis_reader_array_list_set_value_lef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_box_unit
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_set_value_leelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_array_list_set_value_body_return
.Llaxis_reader_array_list_set_value_leelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_array_list_put
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_set_value_leelelf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_array_list_set_value_body_return
.Llaxis_reader_array_list_set_value_leelelf:
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_array_list_set_value_body_return
.Llaxis_reader_array_list_set_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_array_list_set_value, .-laxis_reader_array_list_set_value
.p2align 2
.global laxis_reader_array_list_pop_value
.type laxis_reader_array_list_pop_value,%function
laxis_reader_array_list_pop_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_array_list_pop_value_body:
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
    bl laxis_native_array_list_meta
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_pop_value_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_array_list_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_pop_value_ltlf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_array_list_pop_value_body_return
.Llaxis_reader_array_list_pop_value_ltlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_array_list_count
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_pop_value_ltlelf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_array_list_pop_value_body_return
.Llaxis_reader_array_list_pop_value_ltlelf:
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_array_list_pop_value_body_return
.Llaxis_reader_array_list_pop_value_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_array_list_pop_value_body_return
.Llaxis_reader_array_list_pop_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_array_list_pop_value, .-laxis_reader_array_list_pop_value
.p2align 2
.global laxis_reader_array_list_reserve_value
.type laxis_reader_array_list_reserve_value,%function
laxis_reader_array_list_reserve_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_array_list_reserve_value_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_array_list_reserve_value_lf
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
    bl laxis_native_array_list_meta
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_reserve_value_ltlqf
    movz x0, #1
    b .Llaxis_reader_array_list_reserve_value_ltlqj
.Llaxis_reader_array_list_reserve_value_ltlqf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_reserve_value_ltlqef
    movz x0, #1
    b .Llaxis_reader_array_list_reserve_value_ltlqej
.Llaxis_reader_array_list_reserve_value_ltlqef:
    movz x0, #16960
    movk x0, #15, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_array_list_reserve_value_ltlqej:
.Llaxis_reader_array_list_reserve_value_ltlqj:
    cbz x0, .Llaxis_reader_array_list_reserve_value_ltlf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_array_list_reserve_value_body_return
.Llaxis_reader_array_list_reserve_value_ltlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_box_unit
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_reserve_value_ltlelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_array_list_reserve_value_body_return
.Llaxis_reader_array_list_reserve_value_ltlelf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_reserve_value_ltlelef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_array_list_grow
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_reserve_value_ltleletlf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_array_list_reserve_value_body_return
.Llaxis_reader_array_list_reserve_value_ltleletlf:
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_array_list_reserve_value_body_return
.Llaxis_reader_array_list_reserve_value_ltlelef:
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_array_list_reserve_value_body_return
.Llaxis_reader_array_list_reserve_value_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_array_list_reserve_value_body_return
.Llaxis_reader_array_list_reserve_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_array_list_reserve_value, .-laxis_reader_array_list_reserve_value
.p2align 2
.global laxis_reader_array_list_ensure_append
.type laxis_reader_array_list_ensure_append,%function
laxis_reader_array_list_ensure_append:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_array_list_ensure_append_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_ensure_append_qf
    movz x0, #1
    b .Llaxis_reader_array_list_ensure_append_qj
.Llaxis_reader_array_list_ensure_append_qf:
    movz x0, #16959
    movk x0, #15, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_array_list_ensure_append_qj:
    cbz x0, .Llaxis_reader_array_list_ensure_append_f
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_array_list_ensure_append_body_return
.Llaxis_reader_array_list_ensure_append_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_ensure_append_ef
    movz x0, #0
    b .Llaxis_reader_array_list_ensure_append_body_return
.Llaxis_reader_array_list_ensure_append_ef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_ensure_append_eevf
    movz x0, #4
    b .Llaxis_reader_array_list_ensure_append_eevj
.Llaxis_reader_array_list_ensure_append_eevf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    mul x0, x9, x0
.Llaxis_reader_array_list_ensure_append_eevj:
    str x0, [sp, #-16]!
    movz x0, #16960
    movk x0, #15, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_ensure_append_eelvf
    movz x0, #16960
    movk x0, #15, lsl #16
    b .Llaxis_reader_array_list_ensure_append_eelvj
.Llaxis_reader_array_list_ensure_append_eelvf:
    sub x9, x29, #80
    ldr x0, [x9]
.Llaxis_reader_array_list_ensure_append_eelvj:
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_array_list_grow
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_array_list_ensure_append_eelllqf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_array_list_ensure_append_eelllqj
.Llaxis_reader_array_list_ensure_append_eelllqf:
    movz x0, #0
.Llaxis_reader_array_list_ensure_append_eelllqj:
    cbz x0, .Llaxis_reader_array_list_ensure_append_eelllf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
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
    bl laxis_native_array_list_grow
    add sp, sp, #48
    b .Llaxis_reader_array_list_ensure_append_body_return
.Llaxis_reader_array_list_ensure_append_eelllf:
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_array_list_ensure_append_body_return
.Llaxis_reader_array_list_ensure_append_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_array_list_ensure_append, .-laxis_reader_array_list_ensure_append
.p2align 2
.global laxis_reader_array_list_add_value
.type laxis_reader_array_list_add_value,%function
laxis_reader_array_list_add_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_array_list_add_value_body:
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
    bl laxis_native_array_list_meta
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #8, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_dictionary_data_budget
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_add_value_lf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_array_list_add_value_body_return
.Llaxis_reader_array_list_add_value_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_add_value_lef
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_array_list_add_value_body_return
.Llaxis_reader_array_list_add_value_lef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_box_unit
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_add_value_leelf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_array_list_add_value_body_return
.Llaxis_reader_array_list_add_value_leelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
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
    bl laxis_native_array_list_meta
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_array_list_ensure_append
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_add_value_leelelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_array_list_add_value_body_return
.Llaxis_reader_array_list_add_value_leelelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_array_list_put
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_add_value_leelelelf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_array_list_add_value_body_return
.Llaxis_reader_array_list_add_value_leelelelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_array_list_count
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_add_value_leelelelelf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_array_list_add_value_body_return
.Llaxis_reader_array_list_add_value_leelelelelf:
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_array_list_add_value_body_return
.Llaxis_reader_array_list_add_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_array_list_add_value, .-laxis_reader_array_list_add_value
.p2align 2
.global laxis_reader_array_list_from_values
.type laxis_reader_array_list_from_values,%function
laxis_reader_array_list_from_values:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_array_list_from_values_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_indexed_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_array_list_from_values_lf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_array_list_from_values_body_return
.Llaxis_reader_array_list_from_values_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #8, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_indexed_values_fill
    add sp, sp, #96
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_array_list_finish
    add sp, sp, #64
    b .Llaxis_reader_array_list_from_values_body_return
.Llaxis_reader_array_list_from_values_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_array_list_from_values, .-laxis_reader_array_list_from_values
.p2align 2
.global laxis_reader_array_list_from_list
.type laxis_reader_array_list_from_list,%function
laxis_reader_array_list_from_list:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_array_list_from_list_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_array_list_from_list_llf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_array_list_from_list_body_return
.Llaxis_reader_array_list_from_list_llf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_indexed_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_array_list_from_list_llelf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_array_list_from_list_body_return
.Llaxis_reader_array_list_from_list_llelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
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
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #8, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_indexed_list_fill
    add sp, sp, #80
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_array_list_finish
    add sp, sp, #64
    b .Llaxis_reader_array_list_from_list_body_return
.Llaxis_reader_array_list_from_list_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_array_list_from_list, .-laxis_reader_array_list_from_list
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.global laxis_reader_ring_capacity_ok
.type laxis_reader_ring_capacity_ok,%function
laxis_reader_ring_capacity_ok:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_ring_capacity_ok_body:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_capacity_ok_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16961
    movk x0, #15, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_ring_capacity_ok_body_return
.Llaxis_reader_ring_capacity_ok_f:
    movz x0, #0
    b .Llaxis_reader_ring_capacity_ok_body_return
.Llaxis_reader_ring_capacity_ok_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_capacity_ok, .-laxis_reader_ring_capacity_ok
.p2align 2
.global laxis_reader_ring_storage_slab
.type laxis_reader_ring_storage_slab,%function
laxis_reader_ring_storage_slab:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_ring_storage_slab_body:
    movz x0, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_ring_storage_slab_body_return
.Llaxis_reader_ring_storage_slab_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_slab, .-laxis_reader_ring_storage_slab
.p2align 2
.global laxis_reader_ring_storage_header_ok
.type laxis_reader_ring_storage_header_ok,%function
laxis_reader_ring_storage_header_ok:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_ring_storage_header_ok_body:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_header_ok_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65532
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_header_ok_tf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_header_ok_ttf
    movz x0, #0
    b .Llaxis_reader_ring_storage_header_ok_body_return
.Llaxis_reader_ring_storage_header_ok_ttf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_header_ok_ttef
    movz x0, #0
    b .Llaxis_reader_ring_storage_header_ok_body_return
.Llaxis_reader_ring_storage_header_ok_ttef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_header_ok_tteef
    movz x0, #0
    b .Llaxis_reader_ring_storage_header_ok_body_return
.Llaxis_reader_ring_storage_header_ok_tteef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_header_ok_tteeef
    movz x0, #0
    b .Llaxis_reader_ring_storage_header_ok_body_return
.Llaxis_reader_ring_storage_header_ok_tteeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    movk x0, #16, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_ring_storage_header_ok_body_return
.Llaxis_reader_ring_storage_header_ok_tf:
    movz x0, #0
    b .Llaxis_reader_ring_storage_header_ok_body_return
.Llaxis_reader_ring_storage_header_ok_f:
    movz x0, #0
    b .Llaxis_reader_ring_storage_header_ok_body_return
.Llaxis_reader_ring_storage_header_ok_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_header_ok, .-laxis_reader_ring_storage_header_ok
.p2align 2
.global laxis_reader_ring_storage_publish
.type laxis_reader_ring_storage_publish,%function
laxis_reader_ring_storage_publish:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_ring_storage_publish_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #25
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_arena_store_word_at
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_arena_store_word_at
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_arena_store_word_at
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #24
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_arena_store_word_at
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_arena_store_word_at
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
    bl laxis_native_arena_store_word_at
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_ring_storage_publish_body_return
.Llaxis_reader_ring_storage_publish_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_publish, .-laxis_reader_ring_storage_publish
.p2align 2
.global laxis_reader_ring_storage_claim
.type laxis_reader_ring_storage_claim,%function
laxis_reader_ring_storage_claim:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_ring_storage_claim_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ring_storage_claim_f
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ring_storage_claim_body_return
.Llaxis_reader_ring_storage_claim_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #24
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_ring_capacity_ok
    add sp, sp, #16
    cbz x0, .Llaxis_reader_ring_storage_claim_elqf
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_ring_storage_header_ok
    add sp, sp, #64
    b .Llaxis_reader_ring_storage_claim_elqj
.Llaxis_reader_ring_storage_claim_elqf:
    movz x0, #0
.Llaxis_reader_ring_storage_claim_elqj:
    cbz x0, .Llaxis_reader_ring_storage_claim_elf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_claim_eltqf
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_ring_storage_claim_eltqj
.Llaxis_reader_ring_storage_claim_eltqf:
    movz x0, #0
.Llaxis_reader_ring_storage_claim_eltqj:
    cbz x0, .Llaxis_reader_ring_storage_claim_eltf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_ring_storage_publish
    add sp, sp, #64
    b .Llaxis_reader_ring_storage_claim_body_return
.Llaxis_reader_ring_storage_claim_eltf:
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ring_storage_claim_body_return
.Llaxis_reader_ring_storage_claim_elf:
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ring_storage_claim_body_return
.Llaxis_reader_ring_storage_claim_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_claim, .-laxis_reader_ring_storage_claim
.p2align 2
.global laxis_reader_ring_storage_new
.type laxis_reader_ring_storage_new,%function
laxis_reader_ring_storage_new:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_ring_storage_new_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    cbz x0, .Llaxis_reader_ring_storage_new_f
    movz x0, #65486
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ring_storage_new_body_return
.Llaxis_reader_ring_storage_new_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ring_storage_claim
    add sp, sp, #32
    b .Llaxis_reader_ring_storage_new_body_return
.Llaxis_reader_ring_storage_new_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_new, .-laxis_reader_ring_storage_new
.p2align 2
.global laxis_reader_ring_storage_count
.type laxis_reader_ring_storage_count,%function
laxis_reader_ring_storage_count:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_ring_storage_count_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ring_storage_valid
    add sp, sp, #32
    cbz x0, .Llaxis_reader_ring_storage_count_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #24
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    ldr x9, [sp], #16
    and x0, x9, x0
    b .Llaxis_reader_ring_storage_count_body_return
.Llaxis_reader_ring_storage_count_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ring_storage_count_body_return
.Llaxis_reader_ring_storage_count_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_count, .-laxis_reader_ring_storage_count
.p2align 2
.global laxis_reader_ring_storage_metadata_ok
.type laxis_reader_ring_storage_metadata_ok,%function
laxis_reader_ring_storage_metadata_ok:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_ring_storage_metadata_ok_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_ring_capacity_ok
    add sp, sp, #16
    cbz x0, .Llaxis_reader_ring_storage_metadata_ok_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_metadata_ok_tf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_metadata_ok_ttf
    movz x0, #0
    b .Llaxis_reader_ring_storage_metadata_ok_body_return
.Llaxis_reader_ring_storage_metadata_ok_ttf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_metadata_ok_ttef
    movz x0, #0
    b .Llaxis_reader_ring_storage_metadata_ok_body_return
.Llaxis_reader_ring_storage_metadata_ok_ttef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_ring_storage_metadata_ok_body_return
.Llaxis_reader_ring_storage_metadata_ok_tf:
    movz x0, #0
    b .Llaxis_reader_ring_storage_metadata_ok_body_return
.Llaxis_reader_ring_storage_metadata_ok_f:
    movz x0, #0
    b .Llaxis_reader_ring_storage_metadata_ok_body_return
.Llaxis_reader_ring_storage_metadata_ok_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_metadata_ok, .-laxis_reader_ring_storage_metadata_ok
.p2align 2
.global laxis_reader_ring_storage_valid
.type laxis_reader_ring_storage_valid,%function
laxis_reader_ring_storage_valid:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_ring_storage_valid_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ring_storage_valid_f
    movz x0, #0
    b .Llaxis_reader_ring_storage_valid_body_return
.Llaxis_reader_ring_storage_valid_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #24
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_ring_storage_header_ok
    add sp, sp, #64
    cbz x0, .Llaxis_reader_ring_storage_valid_elf
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_valid_eltqf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_ring_storage_valid_eltqj
.Llaxis_reader_ring_storage_valid_eltqf:
    movz x0, #0
.Llaxis_reader_ring_storage_valid_eltqj:
    cbz x0, .Llaxis_reader_ring_storage_valid_eltf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #25
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ring_storage_valid_elttlf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #24
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_valid_elttltlf
    movz x0, #0
    b .Llaxis_reader_ring_storage_valid_body_return
.Llaxis_reader_ring_storage_valid_elttltlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #1, lsl #32
    ldr x9, [sp], #16
    sdiv x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_ring_storage_metadata_ok
    add sp, sp, #80
    b .Llaxis_reader_ring_storage_valid_body_return
.Llaxis_reader_ring_storage_valid_elttlf:
    movz x0, #0
    b .Llaxis_reader_ring_storage_valid_body_return
.Llaxis_reader_ring_storage_valid_eltf:
    movz x0, #0
    b .Llaxis_reader_ring_storage_valid_body_return
.Llaxis_reader_ring_storage_valid_elf:
    movz x0, #0
    b .Llaxis_reader_ring_storage_valid_body_return
.Llaxis_reader_ring_storage_valid_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_valid, .-laxis_reader_ring_storage_valid
.p2align 2
.global laxis_reader_ring_storage_meta
.type laxis_reader_ring_storage_meta,%function
laxis_reader_ring_storage_meta:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_ring_storage_meta_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ring_storage_valid
    add sp, sp, #32
    cbz x0, .Llaxis_reader_ring_storage_meta_lf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ring_storage_meta_ltlf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    b .Llaxis_reader_ring_storage_meta_body_return
.Llaxis_reader_ring_storage_meta_ltlf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #24
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ring_storage_meta_ltlelf
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    ldr x9, [sp], #16
    and x0, x9, x0
    b .Llaxis_reader_ring_storage_meta_body_return
.Llaxis_reader_ring_storage_meta_ltlelf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #1, lsl #32
    ldr x9, [sp], #16
    sdiv x0, x9, x0
    b .Llaxis_reader_ring_storage_meta_body_return
.Llaxis_reader_ring_storage_meta_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ring_storage_meta_body_return
.Llaxis_reader_ring_storage_meta_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_meta, .-laxis_reader_ring_storage_meta
.p2align 2
.global laxis_reader_ring_storage_index_ok
.type laxis_reader_ring_storage_index_ok,%function
laxis_reader_ring_storage_index_ok:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_ring_storage_index_ok_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ring_storage_valid
    add sp, sp, #32
    cbz x0, .Llaxis_reader_ring_storage_index_ok_f
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_index_ok_tf
    movz x0, #0
    b .Llaxis_reader_ring_storage_index_ok_body_return
.Llaxis_reader_ring_storage_index_ok_tf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_ring_storage_index_ok_body_return
.Llaxis_reader_ring_storage_index_ok_f:
    movz x0, #0
    b .Llaxis_reader_ring_storage_index_ok_body_return
.Llaxis_reader_ring_storage_index_ok_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_index_ok, .-laxis_reader_ring_storage_index_ok
.p2align 2
.global laxis_reader_ring_storage_cell
.type laxis_reader_ring_storage_cell,%function
laxis_reader_ring_storage_cell:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_ring_storage_cell_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_ring_storage_slab
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_ring_storage_cell_body_return
.Llaxis_reader_ring_storage_cell_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_cell, .-laxis_reader_ring_storage_cell
.p2align 2
.global laxis_reader_ring_storage_read_cell
.type laxis_reader_ring_storage_read_cell,%function
laxis_reader_ring_storage_read_cell:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_ring_storage_read_cell_body:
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
    bl laxis_reader_ring_storage_index_ok
    add sp, sp, #48
    cbz x0, .Llaxis_reader_ring_storage_read_cell_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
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
    bl laxis_reader_ring_storage_cell
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    b .Llaxis_reader_ring_storage_read_cell_body_return
.Llaxis_reader_ring_storage_read_cell_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ring_storage_read_cell_body_return
.Llaxis_reader_ring_storage_read_cell_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_read_cell, .-laxis_reader_ring_storage_read_cell
.p2align 2
.global laxis_reader_ring_storage_get
.type laxis_reader_ring_storage_get,%function
laxis_reader_ring_storage_get:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_ring_storage_get_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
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
    bl laxis_reader_ring_storage_read_cell
    add sp, sp, #48
    b .Llaxis_reader_ring_storage_get_body_return
.Llaxis_reader_ring_storage_get_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_get, .-laxis_reader_ring_storage_get
.p2align 2
.global laxis_reader_ring_storage_write_ok
.type laxis_reader_ring_storage_write_ok,%function
laxis_reader_ring_storage_write_ok:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_ring_storage_write_ok_body:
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
    bl laxis_reader_ring_storage_index_ok
    add sp, sp, #48
    cbz x0, .Llaxis_reader_ring_storage_write_ok_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_write_ok_tlf
    movz x0, #0
    b .Llaxis_reader_ring_storage_write_ok_body_return
.Llaxis_reader_ring_storage_write_ok_tlf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_write_ok_tlef
    movz x0, #0
    b .Llaxis_reader_ring_storage_write_ok_body_return
.Llaxis_reader_ring_storage_write_ok_tlef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_storage_write_ok_tleef
    movz x0, #0
    b .Llaxis_reader_ring_storage_write_ok_body_return
.Llaxis_reader_ring_storage_write_ok_tleef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_ring_storage_write_ok_body_return
.Llaxis_reader_ring_storage_write_ok_f:
    movz x0, #0
    b .Llaxis_reader_ring_storage_write_ok_body_return
.Llaxis_reader_ring_storage_write_ok_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_write_ok, .-laxis_reader_ring_storage_write_ok
.p2align 2
.global laxis_reader_ring_storage_store_cell
.type laxis_reader_ring_storage_store_cell,%function
laxis_reader_ring_storage_store_cell:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_ring_storage_store_cell_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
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
    bl laxis_reader_ring_storage_cell
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_arena_store_word_at
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #24
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #1, lsl #32
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_arena_store_word_at
    add sp, sp, #48
    b .Llaxis_reader_ring_storage_store_cell_body_return
.Llaxis_reader_ring_storage_store_cell_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_store_cell, .-laxis_reader_ring_storage_store_cell
.p2align 2
.global laxis_reader_ring_storage_write_cell
.type laxis_reader_ring_storage_write_cell,%function
laxis_reader_ring_storage_write_cell:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_ring_storage_write_cell_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_ring_storage_write_ok
    add sp, sp, #80
    cbz x0, .Llaxis_reader_ring_storage_write_cell_f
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
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_ring_storage_store_cell
    add sp, sp, #96
    b .Llaxis_reader_ring_storage_write_cell_body_return
.Llaxis_reader_ring_storage_write_cell_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ring_storage_write_cell_body_return
.Llaxis_reader_ring_storage_write_cell_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_write_cell, .-laxis_reader_ring_storage_write_cell
.p2align 2
.global laxis_reader_ring_storage_put
.type laxis_reader_ring_storage_put,%function
laxis_reader_ring_storage_put:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_ring_storage_put_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_ring_storage_write_ok
    add sp, sp, #80
    cbz x0, .Llaxis_reader_ring_storage_put_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_binding_control
    add sp, sp, #32
    cbz x0, .Llaxis_reader_ring_storage_put_ltf
    movz x0, #65486
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ring_storage_put_body_return
.Llaxis_reader_ring_storage_put_ltf:
    sub x9, x29, #112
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
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_ring_storage_store_cell
    add sp, sp, #96
    b .Llaxis_reader_ring_storage_put_body_return
.Llaxis_reader_ring_storage_put_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ring_storage_put_body_return
.Llaxis_reader_ring_storage_put_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_storage_put, .-laxis_reader_ring_storage_put
.p2align 2
.global laxis_reader_queue_fault
.type laxis_reader_queue_fault,%function
laxis_reader_queue_fault:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_queue_fault_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_queue_fault_qf
    movz x0, #0
    b .Llaxis_reader_queue_fault_qj
.Llaxis_reader_queue_fault_qf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_queue_fault_qj:
    cbz x0, .Llaxis_reader_queue_fault_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_bounded_queue_fault_type
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_queue_fault_tlf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_queue_fault_body_return
.Llaxis_reader_queue_fault_tlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_bounded_queue_fault_text
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_queue_fault_tlelf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_queue_fault_body_return
.Llaxis_reader_queue_fault_tlelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_raise_error_value
    add sp, sp, #48
    b .Llaxis_reader_queue_fault_body_return
.Llaxis_reader_queue_fault_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_queue_fault_body_return
.Llaxis_reader_queue_fault_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_queue_fault, .-laxis_reader_queue_fault
.p2align 2
.global laxis_reader_bounded_queue_make_value
.type laxis_reader_bounded_queue_make_value,%function
laxis_reader_bounded_queue_make_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_bounded_queue_make_value_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bounded_queue_make_value_lf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bounded_queue_make_value_ltlqf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16961
    movk x0, #15, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_bounded_queue_make_value_ltlqj
.Llaxis_reader_bounded_queue_make_value_ltlqf:
    movz x0, #0
.Llaxis_reader_bounded_queue_make_value_ltlqj:
    cbz x0, .Llaxis_reader_bounded_queue_make_value_ltlf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ring_storage_new
    add sp, sp, #32
    b .Llaxis_reader_bounded_queue_make_value_body_return
.Llaxis_reader_bounded_queue_make_value_ltlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_queue_fault
    add sp, sp, #32
    b .Llaxis_reader_bounded_queue_make_value_body_return
.Llaxis_reader_bounded_queue_make_value_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_queue_fault
    add sp, sp, #32
    b .Llaxis_reader_bounded_queue_make_value_body_return
.Llaxis_reader_bounded_queue_make_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bounded_queue_make_value, .-laxis_reader_bounded_queue_make_value
.p2align 2
.global laxis_reader_ring_next
.type laxis_reader_ring_next,%function
laxis_reader_ring_next:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_ring_next_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ring_next_f
    sub x9, x29, #16
    ldr x0, [x9]
    b .Llaxis_reader_ring_next_body_return
.Llaxis_reader_ring_next_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_ring_next_body_return
.Llaxis_reader_ring_next_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ring_next, .-laxis_reader_ring_next
.p2align 2
.global laxis_reader_bounded_queue_enqueue_value
.type laxis_reader_bounded_queue_enqueue_value,%function
laxis_reader_bounded_queue_enqueue_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_bounded_queue_enqueue_value_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #8, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_dictionary_data_budget
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bounded_queue_enqueue_value_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_queue_fault
    add sp, sp, #32
    b .Llaxis_reader_bounded_queue_enqueue_value_body_return
.Llaxis_reader_bounded_queue_enqueue_value_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bounded_queue_enqueue_value_lef
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_bounded_queue_enqueue_value_body_return
.Llaxis_reader_bounded_queue_enqueue_value_lef:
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
    bl laxis_reader_ring_storage_meta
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
    bl laxis_reader_ring_storage_meta
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_ring_storage_meta
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bounded_queue_enqueue_value_leelf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_queue_fault
    add sp, sp, #32
    b .Llaxis_reader_bounded_queue_enqueue_value_body_return
.Llaxis_reader_bounded_queue_enqueue_value_leelf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bounded_queue_enqueue_value_leelef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_bounded_queue_enqueue_value_body_return
.Llaxis_reader_bounded_queue_enqueue_value_leelef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bounded_queue_enqueue_value_leeleelf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_bounded_queue_enqueue_value_body_return
.Llaxis_reader_bounded_queue_enqueue_value_leeleelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ring_next
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_ring_storage_put
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bounded_queue_enqueue_value_leeleelelf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_bounded_queue_enqueue_value_body_return
.Llaxis_reader_bounded_queue_enqueue_value_leeleelelf:
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_bounded_queue_enqueue_value_body_return
.Llaxis_reader_bounded_queue_enqueue_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bounded_queue_enqueue_value, .-laxis_reader_bounded_queue_enqueue_value
.p2align 2
.global laxis_reader_bounded_queue_dequeue_value
.type laxis_reader_bounded_queue_dequeue_value,%function
laxis_reader_bounded_queue_dequeue_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_bounded_queue_dequeue_value_body:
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
    bl laxis_reader_ring_storage_meta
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
    bl laxis_reader_ring_storage_meta
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_ring_storage_meta
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bounded_queue_dequeue_value_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_queue_fault
    add sp, sp, #32
    b .Llaxis_reader_bounded_queue_dequeue_value_body_return
.Llaxis_reader_bounded_queue_dequeue_value_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bounded_queue_dequeue_value_lef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_queue_fault
    add sp, sp, #32
    b .Llaxis_reader_bounded_queue_dequeue_value_body_return
.Llaxis_reader_bounded_queue_dequeue_value_lef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_ring_storage_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bounded_queue_dequeue_value_leelf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_bounded_queue_dequeue_value_body_return
.Llaxis_reader_bounded_queue_dequeue_value_leelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ring_next
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_ring_storage_put
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bounded_queue_dequeue_value_leelelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_bounded_queue_dequeue_value_body_return
.Llaxis_reader_bounded_queue_dequeue_value_leelelf:
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_bounded_queue_dequeue_value_body_return
.Llaxis_reader_bounded_queue_dequeue_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bounded_queue_dequeue_value, .-laxis_reader_bounded_queue_dequeue_value
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.hidden laxis_bounded_queue_fault_text
laxis_bounded_queue_fault_text:
    cmp x1, #0
    b.eq .Lbounded_queue_message_0
    cmp x1, #1
    b.eq .Lbounded_queue_message_1
    cmp x1, #2
    b.eq .Lbounded_queue_message_2
    cmp x1, #3
    b.eq .Lbounded_queue_message_3
    cmp x1, #4
    b.eq .Lbounded_queue_message_4
    cmp x1, #5
    b.eq .Lbounded_queue_message_5
    mov x0, #-52
    ret
.Lbounded_queue_message_0:
    adrp x1, .Lbounded_queue_message_0_bytes
    add x1, x1, :lo12:.Lbounded_queue_message_0_bytes
    mov x2, #30
    b laxis_native_startup_literal_text
.pushsection .rodata
.Lbounded_queue_message_0_bytes:
.byte 105
.byte 110
.byte 118
.byte 97
.byte 108
.byte 105
.byte 100
.byte 32
.byte 98
.byte 111
.byte 117
.byte 110
.byte 100
.byte 101
.byte 100
.byte 45
.byte 113
.byte 117
.byte 101
.byte 117
.byte 101
.byte 32
.byte 99
.byte 97
.byte 112
.byte 97
.byte 99
.byte 105
.byte 116
.byte 121
.popsection
.Lbounded_queue_message_1:
    adrp x1, .Lbounded_queue_message_1_bytes
    add x1, x1, :lo12:.Lbounded_queue_message_1_bytes
    mov x2, #50
    b laxis_native_startup_literal_text
.pushsection .rodata
.Lbounded_queue_message_1_bytes:
.byte 99
.byte 111
.byte 108
.byte 108
.byte 101
.byte 99
.byte 116
.byte 105
.byte 111
.byte 110
.byte 32
.byte 118
.byte 97
.byte 108
.byte 117
.byte 101
.byte 115
.byte 32
.byte 109
.byte 117
.byte 115
.byte 116
.byte 32
.byte 99
.byte 111
.byte 110
.byte 116
.byte 97
.byte 105
.byte 110
.byte 32
.byte 111
.byte 110
.byte 108
.byte 121
.byte 32
.byte 105
.byte 109
.byte 109
.byte 117
.byte 116
.byte 97
.byte 98
.byte 108
.byte 101
.byte 32
.byte 100
.byte 97
.byte 116
.byte 97
.popsection
.Lbounded_queue_message_2:
    adrp x1, .Lbounded_queue_message_2_bytes
    add x1, x1, :lo12:.Lbounded_queue_message_2_bytes
    mov x2, #22
    b laxis_native_startup_literal_text
.pushsection .rodata
.Lbounded_queue_message_2_bytes:
.byte 101
.byte 120
.byte 112
.byte 101
.byte 99
.byte 116
.byte 101
.byte 100
.byte 32
.byte 98
.byte 111
.byte 117
.byte 110
.byte 100
.byte 101
.byte 100
.byte 45
.byte 113
.byte 117
.byte 101
.byte 117
.byte 101
.popsection
.Lbounded_queue_message_3:
    adrp x1, .Lbounded_queue_message_3_bytes
    add x1, x1, :lo12:.Lbounded_queue_message_3_bytes
    mov x2, #16
    b laxis_native_startup_literal_text
.pushsection .rodata
.Lbounded_queue_message_3_bytes:
.byte 101
.byte 109
.byte 112
.byte 116
.byte 121
.byte 32
.byte 99
.byte 111
.byte 108
.byte 108
.byte 101
.byte 99
.byte 116
.byte 105
.byte 111
.byte 110
.popsection
.Lbounded_queue_message_4:
    adrp x1, .Lbounded_queue_message_4_bytes
    add x1, x1, :lo12:.Lbounded_queue_message_4_bytes
    mov x2, #16
    b laxis_native_startup_literal_text
.pushsection .rodata
.Lbounded_queue_message_4_bytes:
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
.Lbounded_queue_message_5:
    adrp x1, .Lbounded_queue_message_5_bytes
    add x1, x1, :lo12:.Lbounded_queue_message_5_bytes
    mov x2, #76
    b laxis_native_startup_literal_text
.pushsection .rodata
.Lbounded_queue_message_5_bytes:
.byte 112
.byte 97
.byte 114
.byte 97
.byte 108
.byte 108
.byte 101
.byte 108
.byte 32
.byte 114
.byte 101
.byte 115
.byte 117
.byte 108
.byte 116
.byte 115
.byte 32
.byte 109
.byte 117
.byte 115
.byte 116
.byte 32
.byte 99
.byte 111
.byte 110
.byte 116
.byte 97
.byte 105
.byte 110
.byte 32
.byte 111
.byte 110
.byte 108
.byte 121
.byte 32
.byte 105
.byte 109
.byte 109
.byte 117
.byte 116
.byte 97
.byte 98
.byte 108
.byte 101
.byte 32
.byte 100
.byte 97
.byte 116
.byte 97
.byte 32
.byte 111
.byte 114
.byte 32
.byte 115
.byte 121
.byte 110
.byte 99
.byte 104
.byte 114
.byte 111
.byte 110
.byte 105
.byte 122
.byte 97
.byte 116
.byte 105
.byte 111
.byte 110
.byte 32
.byte 104
.byte 97
.byte 110
.byte 100
.byte 108
.byte 101
.byte 115
.popsection
.p2align 2
.hidden laxis_bounded_queue_fault_type
laxis_bounded_queue_fault_type:
    adrp x1, laxis_bounded_queue_fault_type_bytes
    add x1, x1, :lo12:laxis_bounded_queue_fault_type_bytes
    mov x2, #5
    b laxis_native_intern_build_symbol
.pushsection .rodata
laxis_bounded_queue_fault_type_bytes:
.byte 101
.byte 114
.byte 114
.byte 111
.byte 114
.popsection
.text
.p2align 2
.global laxis_reader_native_function_p
.type laxis_reader_native_function_p,%function
laxis_reader_native_function_p:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_function_p_body:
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
    bl laxis_reader_native_callable_arity
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_function_p_body_return
.Llaxis_reader_native_function_p_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_function_p, .-laxis_reader_native_function_p
.p2align 2
.global laxis_reader_forward_copy_prefix
.type laxis_reader_forward_copy_prefix,%function
laxis_reader_forward_copy_prefix:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_forward_copy_prefix_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_forward_copy_prefix_f
    movz x0, #0
    b .Llaxis_reader_forward_copy_prefix_body_return
.Llaxis_reader_forward_copy_prefix_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_map_store
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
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
    b .Llaxis_reader_forward_copy_prefix_body
.Llaxis_reader_forward_copy_prefix_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_forward_copy_prefix, .-laxis_reader_forward_copy_prefix
.p2align 2
.global laxis_reader_forward_copy_tail
.type laxis_reader_forward_copy_tail,%function
laxis_reader_forward_copy_tail:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_forward_copy_tail_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_forward_copy_tail_f
    movz x0, #0
    b .Llaxis_reader_forward_copy_tail_body_return
.Llaxis_reader_forward_copy_tail_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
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
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_map_store
    add sp, sp, #48
    str x0, [sp, #-16]!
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
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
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
    b .Llaxis_reader_forward_copy_tail_body
.Llaxis_reader_forward_copy_tail_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_forward_copy_tail, .-laxis_reader_forward_copy_tail
.p2align 2
.global laxis_reader_native_forward_apply_into
.type laxis_reader_native_forward_apply_into,%function
laxis_reader_native_forward_apply_into:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_forward_apply_into_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_forward_apply_into_qf
    movz x0, #1
    b .Llaxis_reader_native_forward_apply_into_qj
.Llaxis_reader_native_forward_apply_into_qf:
    movz x0, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_forward_apply_into_qef
    movz x0, #1
    b .Llaxis_reader_native_forward_apply_into_qej
.Llaxis_reader_native_forward_apply_into_qef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_forward_apply_into_qej:
.Llaxis_reader_native_forward_apply_into_qj:
    cbz x0, .Llaxis_reader_native_forward_apply_into_f
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_forward_apply_into_body_return
.Llaxis_reader_native_forward_apply_into_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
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
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_forward_apply_into_ellf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_native_forward_apply_into_body_return
.Llaxis_reader_native_forward_apply_into_ellf:
    movz x0, #32
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_forward_apply_into_ellef
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_forward_apply_into_body_return
.Llaxis_reader_native_forward_apply_into_ellef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_forward_copy_prefix
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_forward_copy_tail
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_native_call
    add sp, sp, #80
    b .Llaxis_reader_native_forward_apply_into_body_return
.Llaxis_reader_native_forward_apply_into_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_forward_apply_into, .-laxis_reader_native_forward_apply_into
.p2align 2
.global laxis_reader_native_forward_funcall
.type laxis_reader_native_forward_funcall,%function
laxis_reader_native_forward_funcall:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_forward_funcall_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_forward_funcall_qf
    movz x0, #1
    b .Llaxis_reader_native_forward_funcall_qj
.Llaxis_reader_native_forward_funcall_qf:
    movz x0, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_forward_funcall_qef
    movz x0, #1
    b .Llaxis_reader_native_forward_funcall_qej
.Llaxis_reader_native_forward_funcall_qef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_forward_funcall_qej:
.Llaxis_reader_native_forward_funcall_qj:
    cbz x0, .Llaxis_reader_native_forward_funcall_f
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_forward_funcall_body_return
.Llaxis_reader_native_forward_funcall_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_native_call
    add sp, sp, #80
    b .Llaxis_reader_native_forward_funcall_body_return
.Llaxis_reader_native_forward_funcall_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_forward_funcall, .-laxis_reader_native_forward_funcall
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.global laxis_reader_syntax_origin_of
.type laxis_reader_syntax_origin_of,%function
laxis_reader_syntax_origin_of:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_syntax_origin_of_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_origin_of_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_pair_origin
    add sp, sp, #32
    b .Llaxis_reader_syntax_origin_of_body_return
.Llaxis_reader_syntax_origin_of_f:
    movz x0, #0
    b .Llaxis_reader_syntax_origin_of_body_return
.Llaxis_reader_syntax_origin_of_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_syntax_origin_of, .-laxis_reader_syntax_origin_of
.p2align 2
.global laxis_reader_syntax_replace_origin
.type laxis_reader_syntax_replace_origin,%function
laxis_reader_syntax_replace_origin:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_syntax_replace_origin_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_syntax_origin_of
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_replace_origin_f
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_syntax_replace_origin_body_return
.Llaxis_reader_syntax_replace_origin_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_replace_origin_ef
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
    bl laxis_native_pair_with_origin
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_replace_origin_etlf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_syntax_replace_origin_body_return
.Llaxis_reader_syntax_replace_origin_etlf:
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_syntax_replace_origin_body_return
.Llaxis_reader_syntax_replace_origin_ef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_syntax_replace_origin_body_return
.Llaxis_reader_syntax_replace_origin_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_syntax_replace_origin, .-laxis_reader_syntax_replace_origin
.p2align 2
.global laxis_reader_native_syntax_copy_origin
.type laxis_reader_native_syntax_copy_origin,%function
laxis_reader_native_syntax_copy_origin:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_syntax_copy_origin_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_syntax_copy_origin_lqf
    movz x0, #1
    b .Llaxis_reader_native_syntax_copy_origin_lqj
.Llaxis_reader_native_syntax_copy_origin_lqf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_syntax_copy_origin_lqj:
    cbz x0, .Llaxis_reader_native_syntax_copy_origin_lf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_syntax_copy_origin_body_return
.Llaxis_reader_native_syntax_copy_origin_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_syntax_origin_of
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_syntax_replace_origin
    add sp, sp, #48
    b .Llaxis_reader_native_syntax_copy_origin_body_return
.Llaxis_reader_native_syntax_copy_origin_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_syntax_copy_origin, .-laxis_reader_native_syntax_copy_origin
.p2align 2
.global laxis_reader_native_syntax_location
.type laxis_reader_native_syntax_location,%function
laxis_reader_native_syntax_location:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_syntax_location_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_syntax_origin_of
    add sp, sp, #32
    b .Llaxis_reader_native_syntax_location_body_return
.Llaxis_reader_native_syntax_location_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_syntax_location, .-laxis_reader_native_syntax_location
.p2align 2
.global laxis_reader_native_syntax_p
.type laxis_reader_native_syntax_p,%function
laxis_reader_native_syntax_p:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_syntax_p_body:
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
    bl laxis_reader_native_syntax_location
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
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_syntax_p_body_return
.Llaxis_reader_native_syntax_p_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_syntax_p, .-laxis_reader_native_syntax_p
.p2align 2
.global laxis_reader_source_coordinate
.type laxis_reader_source_coordinate,%function
laxis_reader_source_coordinate:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_source_coordinate_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_source_coordinate_f
    sub x9, x29, #112
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_source_coordinate_tf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_source_coordinate_body_return
.Llaxis_reader_source_coordinate_tf:
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_source_coordinate_body_return
.Llaxis_reader_source_coordinate_f:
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
    bl laxis_native_text_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_source_coordinate_ef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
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
    movz x0, #1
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
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    stur x6, [x29, #-112]
    sub sp, x29, #112
    b .Llaxis_reader_source_coordinate_body
.Llaxis_reader_source_coordinate_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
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
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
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
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    stur x6, [x29, #-112]
    sub sp, x29, #112
    b .Llaxis_reader_source_coordinate_body
.Llaxis_reader_source_coordinate_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_source_coordinate, .-laxis_reader_source_coordinate
.p2align 2
.global laxis_reader_source_boundary
.type laxis_reader_source_boundary,%function
laxis_reader_source_boundary:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_source_boundary_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_source_boundary_f
    movz x0, #1
    b .Llaxis_reader_source_boundary_body_return
.Llaxis_reader_source_boundary_f:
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
    bl laxis_native_text_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #192
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #128
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_source_boundary_body_return
.Llaxis_reader_source_boundary_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_source_boundary, .-laxis_reader_source_boundary
.p2align 2
.global laxis_reader_source_origin_field
.type laxis_reader_source_origin_field,%function
laxis_reader_source_origin_field:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_source_origin_field_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_source_origin_field_f
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_source_origin_field_body_return
.Llaxis_reader_source_origin_field_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_source_origin_field_ef
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_source_origin_field_body_return
.Llaxis_reader_source_origin_field_ef:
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
    bl laxis_native_startup_pair
    add sp, sp, #48
    b .Llaxis_reader_source_origin_field_body_return
.Llaxis_reader_source_origin_field_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_source_origin_field, .-laxis_reader_source_origin_field
.p2align 2
.global laxis_reader_make_reader_origin
.type laxis_reader_make_reader_origin,%function
laxis_reader_make_reader_origin:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_make_reader_origin_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_empty_syntax_text
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_source_origin_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_source_origin_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_source_origin_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_source_origin_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_source_origin_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_source_origin_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_source_origin_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_source_origin_field
    add sp, sp, #48
    b .Llaxis_reader_make_reader_origin_body_return
.Llaxis_reader_make_reader_origin_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_make_reader_origin, .-laxis_reader_make_reader_origin
.p2align 2
.global laxis_reader_native_syntax_with_source
.type laxis_reader_native_syntax_with_source,%function
laxis_reader_native_syntax_with_source:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_native_syntax_with_source_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_syntax_with_source_lqf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_syntax_with_source_lqtf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_syntax_with_source_lqttf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_syntax_with_source_lqtttf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_syntax_with_source_lqtttj
.Llaxis_reader_native_syntax_with_source_lqtttf:
    movz x0, #0
.Llaxis_reader_native_syntax_with_source_lqtttj:
    b .Llaxis_reader_native_syntax_with_source_lqttj
.Llaxis_reader_native_syntax_with_source_lqttf:
    movz x0, #0
.Llaxis_reader_native_syntax_with_source_lqttj:
    b .Llaxis_reader_native_syntax_with_source_lqtj
.Llaxis_reader_native_syntax_with_source_lqtf:
    movz x0, #0
.Llaxis_reader_native_syntax_with_source_lqtj:
    b .Llaxis_reader_native_syntax_with_source_lqj
.Llaxis_reader_native_syntax_with_source_lqf:
    movz x0, #0
.Llaxis_reader_native_syntax_with_source_lqj:
    cbz x0, .Llaxis_reader_native_syntax_with_source_lf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_size
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_syntax_with_source_ltlqf
    movz x0, #1
    b .Llaxis_reader_native_syntax_with_source_ltlqj
.Llaxis_reader_native_syntax_with_source_ltlqf:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_syntax_with_source_ltlqef
    movz x0, #1
    b .Llaxis_reader_native_syntax_with_source_ltlqej
.Llaxis_reader_native_syntax_with_source_ltlqef:
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_syntax_with_source_ltlqej:
.Llaxis_reader_native_syntax_with_source_ltlqj:
    cbz x0, .Llaxis_reader_native_syntax_with_source_ltlf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_syntax_with_source_body_return
.Llaxis_reader_native_syntax_with_source_ltlf:
    movz x0, #0
    movk x0, #128, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_syntax_with_source_ltlef
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_syntax_with_source_body_return
.Llaxis_reader_native_syntax_with_source_ltlef:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_source_boundary
    add sp, sp, #64
    cbz x0, .Llaxis_reader_native_syntax_with_source_ltleeqf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_source_boundary
    add sp, sp, #64
    b .Llaxis_reader_native_syntax_with_source_ltleeqj
.Llaxis_reader_native_syntax_with_source_ltleeqf:
    movz x0, #0
.Llaxis_reader_native_syntax_with_source_ltleeqj:
    cbz x0, .Llaxis_reader_native_syntax_with_source_ltleef
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    movz x0, #1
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
    bl laxis_reader_source_coordinate
    add sp, sp, #112
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    bl laxis_reader_source_coordinate
    add sp, sp, #112
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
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
    bl laxis_reader_source_coordinate
    add sp, sp, #112
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    bl laxis_reader_source_coordinate
    add sp, sp, #112
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_make_reader_origin
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #208
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_syntax_with_source_ltleetllf
    sub x9, x29, #208
    ldr x0, [x9]
    b .Llaxis_reader_native_syntax_with_source_body_return
.Llaxis_reader_native_syntax_with_source_ltleetllf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #208
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_syntax_replace_origin
    add sp, sp, #48
    b .Llaxis_reader_native_syntax_with_source_body_return
.Llaxis_reader_native_syntax_with_source_ltleef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_syntax_with_source_body_return
.Llaxis_reader_native_syntax_with_source_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_syntax_with_source_body_return
.Llaxis_reader_native_syntax_with_source_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_syntax_with_source, .-laxis_reader_native_syntax_with_source
.p2align 2
.global laxis_reader_syntax_map_record
.type laxis_reader_syntax_map_record,%function
laxis_reader_syntax_map_record:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_syntax_map_record_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_reverse_tail
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_map_record_lf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_syntax_map_record_body_return
.Llaxis_reader_syntax_map_record_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_source_origin_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_source_origin_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_source_origin_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_map_record_lelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_syntax_map_record_body_return
.Llaxis_reader_syntax_map_record_lelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_pair
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_map_record_lelelf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_syntax_map_record_body_return
.Llaxis_reader_syntax_map_record_lelelf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_map_store
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_map_record_lelelelf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_syntax_map_record_body_return
.Llaxis_reader_syntax_map_record_lelelelf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_map_store
    add sp, sp, #48
    b .Llaxis_reader_syntax_map_record_body_return
.Llaxis_reader_syntax_map_record_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_syntax_map_record, .-laxis_reader_syntax_map_record
.p2align 2
.global laxis_reader_syntax_map_proper
.type laxis_reader_syntax_map_proper,%function
laxis_reader_syntax_map_proper:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_syntax_map_proper_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_map_proper_f
    movz x0, #1
    b .Llaxis_reader_syntax_map_proper_body_return
.Llaxis_reader_syntax_map_proper_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_map_proper_ef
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
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    sub sp, x29, #32
    b .Llaxis_reader_syntax_map_proper_body
.Llaxis_reader_syntax_map_proper_ef:
    movz x0, #0
    b .Llaxis_reader_syntax_map_proper_body_return
.Llaxis_reader_syntax_map_proper_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_syntax_map_proper, .-laxis_reader_syntax_map_proper
.p2align 2
.global laxis_reader_syntax_map_list
.type laxis_reader_syntax_map_list,%function
laxis_reader_syntax_map_list:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_syntax_map_list_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_map_list_f
    movz x0, #0
    b .Llaxis_reader_syntax_map_list_body_return
.Llaxis_reader_syntax_map_list_f:
    movz x0, #511
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_map_list_eqf
    movz x0, #1
    b .Llaxis_reader_syntax_map_list_eqj
.Llaxis_reader_syntax_map_list_eqf:
    movz x0, #127
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_syntax_map_list_eqj:
    cbz x0, .Llaxis_reader_syntax_map_list_ef
    movz x0, #1
    b .Llaxis_reader_syntax_map_list_body_return
.Llaxis_reader_syntax_map_list_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_source_origin_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_map_list_eelf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_syntax_map_list_body_return
.Llaxis_reader_syntax_map_list_eelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_syntax_map_visit
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_map_list_eelelf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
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
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    stur x6, [x29, #-112]
    sub sp, x29, #112
    b .Llaxis_reader_syntax_map_list_body
.Llaxis_reader_syntax_map_list_eelelf:
    sub x9, x29, #160
    ldr x0, [x9]
    b .Llaxis_reader_syntax_map_list_body_return
.Llaxis_reader_syntax_map_list_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_syntax_map_list, .-laxis_reader_syntax_map_list
.p2align 2
.global laxis_reader_syntax_map_dotted_child
.type laxis_reader_syntax_map_dotted_child,%function
laxis_reader_syntax_map_dotted_child:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_syntax_map_dotted_child_body:
    movz x0, #511
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_map_dotted_child_qf
    movz x0, #1
    b .Llaxis_reader_syntax_map_dotted_child_qj
.Llaxis_reader_syntax_map_dotted_child_qf:
    movz x0, #127
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_syntax_map_dotted_child_qj:
    cbz x0, .Llaxis_reader_syntax_map_dotted_child_f
    movz x0, #1
    b .Llaxis_reader_syntax_map_dotted_child_body_return
.Llaxis_reader_syntax_map_dotted_child_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_syntax_map_pair_label
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_source_origin_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_map_dotted_child_elf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_syntax_map_dotted_child_body_return
.Llaxis_reader_syntax_map_dotted_child_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_syntax_map_visit
    add sp, sp, #96
    b .Llaxis_reader_syntax_map_dotted_child_body_return
.Llaxis_reader_syntax_map_dotted_child_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_syntax_map_dotted_child, .-laxis_reader_syntax_map_dotted_child
.p2align 2
.global laxis_reader_syntax_map_visit
.type laxis_reader_syntax_map_visit,%function
laxis_reader_syntax_map_visit:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_syntax_map_visit_body:
    movz x0, #511
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_map_visit_qf
    movz x0, #1
    b .Llaxis_reader_syntax_map_visit_qj
.Llaxis_reader_syntax_map_visit_qf:
    movz x0, #127
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_syntax_map_visit_qj:
    cbz x0, .Llaxis_reader_syntax_map_visit_f
    movz x0, #1
    b .Llaxis_reader_syntax_map_visit_body_return
.Llaxis_reader_syntax_map_visit_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_syntax_origin_of
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_map_visit_ellvf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_syntax_map_visit_ellvj
.Llaxis_reader_syntax_map_visit_ellvf:
    sub x9, x29, #128
    ldr x0, [x9]
.Llaxis_reader_syntax_map_visit_ellvj:
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_map_visit_elllvf
    movz x0, #0
    b .Llaxis_reader_syntax_map_visit_elllvj
.Llaxis_reader_syntax_map_visit_elllvf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_syntax_map_record
    add sp, sp, #80
.Llaxis_reader_syntax_map_visit_elllvj:
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_map_visit_ellllf
    sub x9, x29, #160
    ldr x0, [x9]
    b .Llaxis_reader_syntax_map_visit_body_return
.Llaxis_reader_syntax_map_visit_ellllf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_map_visit_ellllef
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_syntax_map_proper
    add sp, sp, #32
    cbz x0, .Llaxis_reader_syntax_map_visit_elllletf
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
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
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
    bl laxis_reader_syntax_map_list
    add sp, sp, #112
    b .Llaxis_reader_syntax_map_visit_body_return
.Llaxis_reader_syntax_map_visit_elllletf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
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
    bl laxis_reader_syntax_map_dotted_child
    add sp, sp, #112
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_map_visit_elllletelf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    bl laxis_reader_syntax_map_dotted_child
    add sp, sp, #112
    b .Llaxis_reader_syntax_map_visit_body_return
.Llaxis_reader_syntax_map_visit_elllletelf:
    sub x9, x29, #176
    ldr x0, [x9]
    b .Llaxis_reader_syntax_map_visit_body_return
.Llaxis_reader_syntax_map_visit_ellllef:
    movz x0, #0
    b .Llaxis_reader_syntax_map_visit_body_return
.Llaxis_reader_syntax_map_visit_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_syntax_map_visit, .-laxis_reader_syntax_map_visit
.p2align 2
.global laxis_reader_native_syntax_map_into
.type laxis_reader_native_syntax_map_into,%function
laxis_reader_native_syntax_map_into:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_syntax_map_into_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_syntax_map_into_f
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_syntax_map_into_body_return
.Llaxis_reader_native_syntax_map_into_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_syntax_map_visit
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_syntax_map_into_elf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_syntax_map_into_body_return
.Llaxis_reader_native_syntax_map_into_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_reverse_tail
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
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
    bl laxis_reader_source_origin_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_source_origin_field
    add sp, sp, #48
    b .Llaxis_reader_native_syntax_map_into_body_return
.Llaxis_reader_native_syntax_map_into_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_syntax_map_into, .-laxis_reader_native_syntax_map_into
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.global laxis_reader_native_handler_check
.type laxis_reader_native_handler_check,%function
laxis_reader_native_handler_check:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_handler_check_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_callable_arity
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_handler_check_f
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_handler_check_body_return
.Llaxis_reader_native_handler_check_f:
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_native_handler_check_body_return
.Llaxis_reader_native_handler_check_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_handler_check, .-laxis_reader_native_handler_check
.p2align 2
.global laxis_reader_notify_handler_bindings
.type laxis_reader_notify_handler_bindings,%function
laxis_reader_notify_handler_bindings:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_notify_handler_bindings_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_notify_handler_bindings_f
    movz x0, #0
    b .Llaxis_reader_notify_handler_bindings_body_return
.Llaxis_reader_notify_handler_bindings_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_handler_matches
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_notify_handler_bindings_ellf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_notify_handler_bindings_body_return
.Llaxis_reader_notify_handler_bindings_ellf:
    sub x9, x29, #96
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_notify_handler_bindings_ellevf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_map_unary_call
    add sp, sp, #48
    b .Llaxis_reader_notify_handler_bindings_ellevj
.Llaxis_reader_notify_handler_bindings_ellevf:
    movz x0, #0
.Llaxis_reader_notify_handler_bindings_ellevj:
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_notify_handler_bindings_ellelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_notify_handler_bindings_body_return
.Llaxis_reader_notify_handler_bindings_ellelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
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
    b .Llaxis_reader_notify_handler_bindings_body
.Llaxis_reader_notify_handler_bindings_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_notify_handler_bindings, .-laxis_reader_notify_handler_bindings
.p2align 2
.global laxis_reader_notify_handler_groups
.type laxis_reader_notify_handler_groups,%function
laxis_reader_notify_handler_groups:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_notify_handler_groups_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_notify_handler_groups_f
    movz x0, #0
    b .Llaxis_reader_notify_handler_groups_body_return
.Llaxis_reader_notify_handler_groups_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_handlers_previous
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_handlers_current
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_handlers_publish
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_handlers_bindings
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_notify_handler_bindings
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_handlers_publish
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_notify_handler_groups_ellllf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_notify_handler_groups_body_return
.Llaxis_reader_notify_handler_groups_ellllf:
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
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    sub sp, x29, #64
    b .Llaxis_reader_notify_handler_groups_body
.Llaxis_reader_notify_handler_groups_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_notify_handler_groups, .-laxis_reader_notify_handler_groups
.p2align 2
.global laxis_reader_native_signal
.type laxis_reader_native_signal,%function
laxis_reader_native_signal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_signal_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #13
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_signal_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_condition_capture_trace
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_handlers_current
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_notify_handler_groups
    add sp, sp, #64
    b .Llaxis_reader_native_signal_body_return
.Llaxis_reader_native_signal_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_signal_body_return
.Llaxis_reader_native_signal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_signal, .-laxis_reader_native_signal
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.global laxis_reader_syntax_canonical_symbol
.type laxis_reader_syntax_canonical_symbol,%function
laxis_reader_syntax_canonical_symbol:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_syntax_canonical_symbol_body:
    sub x9, x29, #16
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
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_canonical_symbol_lf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_syntax_canonical_symbol_body_return
.Llaxis_reader_syntax_canonical_symbol_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    b .Llaxis_reader_syntax_canonical_symbol_body_return
.Llaxis_reader_syntax_canonical_symbol_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_syntax_canonical_symbol, .-laxis_reader_syntax_canonical_symbol
.p2align 2
.global laxis_reader_native_scoped_symbol_equal
.type laxis_reader_native_scoped_symbol_equal,%function
laxis_reader_native_scoped_symbol_equal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_scoped_symbol_equal_body:
    sub x9, x29, #16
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
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_symbol_scope_data
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_scoped_symbol_equal_lqf
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_native_scoped_symbol_equal_lqj
.Llaxis_reader_native_scoped_symbol_equal_lqf:
    movz x0, #0
.Llaxis_reader_native_scoped_symbol_equal_lqj:
    cbz x0, .Llaxis_reader_native_scoped_symbol_equal_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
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
    bl laxis_arena_car
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_scoped_symbol_equal_ltf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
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
    bl laxis_arena_cdr
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_scoped_symbol_equal_body_return
.Llaxis_reader_native_scoped_symbol_equal_ltf:
    movz x0, #0
    b .Llaxis_reader_native_scoped_symbol_equal_body_return
.Llaxis_reader_native_scoped_symbol_equal_lf:
    movz x0, #0
    b .Llaxis_reader_native_scoped_symbol_equal_body_return
.Llaxis_reader_native_scoped_symbol_equal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_scoped_symbol_equal, .-laxis_reader_native_scoped_symbol_equal
.p2align 2
.global laxis_reader_native_syntax_scope
.type laxis_reader_native_syntax_scope,%function
laxis_reader_native_syntax_scope:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_syntax_scope_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #17
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_syntax_scope_lf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_syntax_scope_allocate
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_syntax_scope_ltlf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_syntax_scope_body_return
.Llaxis_reader_native_syntax_scope_ltlf:
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_syntax_scope_body_return
.Llaxis_reader_native_syntax_scope_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_syntax_scope_body_return
.Llaxis_reader_native_syntax_scope_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_syntax_scope, .-laxis_reader_native_syntax_scope
.p2align 2
.global laxis_reader_native_syntax_tag
.type laxis_reader_native_syntax_tag,%function
laxis_reader_native_syntax_tag:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_syntax_tag_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_syntax_tag_lqf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #21
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_syntax_tag_lqj
.Llaxis_reader_native_syntax_tag_lqf:
    movz x0, #0
.Llaxis_reader_native_syntax_tag_lqj:
    cbz x0, .Llaxis_reader_native_syntax_tag_lf
    sub x9, x29, #64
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
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_syntax_tag_ltlqf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_syntax_tag_ltlqj
.Llaxis_reader_native_syntax_tag_ltlqf:
    movz x0, #0
.Llaxis_reader_native_syntax_tag_ltlqj:
    cbz x0, .Llaxis_reader_native_syntax_tag_ltlf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_native_syntax_tag_body_return
.Llaxis_reader_native_syntax_tag_ltlf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_syntax_canonical_symbol
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_pair
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_syntax_tag_ltlellf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_native_syntax_tag_body_return
.Llaxis_reader_native_syntax_tag_ltlellf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_symbol_scope_clone
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_syntax_tag_ltlellelf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_syntax_tag_body_return
.Llaxis_reader_native_syntax_tag_ltlellelf:
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_native_syntax_tag_body_return
.Llaxis_reader_native_syntax_tag_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_syntax_tag_body_return
.Llaxis_reader_native_syntax_tag_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_syntax_tag, .-laxis_reader_native_syntax_tag
.p2align 2
.global laxis_reader_native_syntax_owner
.type laxis_reader_native_syntax_owner,%function
laxis_reader_native_syntax_owner:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_syntax_owner_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_syntax_owner_lf
    sub x9, x29, #48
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
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_syntax_owner_ltlf
    movz x0, #0
    b .Llaxis_reader_native_syntax_owner_body_return
.Llaxis_reader_native_syntax_owner_ltlf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_syntax_scope_owner
    add sp, sp, #32
    b .Llaxis_reader_native_syntax_owner_body_return
.Llaxis_reader_native_syntax_owner_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_syntax_owner_body_return
.Llaxis_reader_native_syntax_owner_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_syntax_owner, .-laxis_reader_native_syntax_owner
.p2align 2
.global laxis_reader_syntax_context_walk
.type laxis_reader_syntax_context_walk,%function
laxis_reader_syntax_context_walk:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_syntax_context_walk_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_context_walk_qf
    movz x0, #1
    b .Llaxis_reader_syntax_context_walk_qj
.Llaxis_reader_syntax_context_walk_qf:
    movz x0, #128
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_syntax_context_walk_qj:
    cbz x0, .Llaxis_reader_syntax_context_walk_f
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_syntax_context_walk_body_return
.Llaxis_reader_syntax_context_walk_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_context_walk_elf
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
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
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
    bl laxis_reader_syntax_context_walk
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_context_walk_eltlf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_syntax_context_walk_body_return
.Llaxis_reader_syntax_context_walk_eltlf:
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
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    b .Llaxis_reader_syntax_context_walk_body
.Llaxis_reader_syntax_context_walk_elf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_context_walk_elef
    sub x9, x29, #16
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
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_context_walk_eletqf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_symbol_hygiene_prefix
    add sp, sp, #32
    b .Llaxis_reader_syntax_context_walk_eletqj
.Llaxis_reader_syntax_context_walk_eletqf:
    movz x0, #1
.Llaxis_reader_syntax_context_walk_eletqj:
    cbz x0, .Llaxis_reader_syntax_context_walk_eletf
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_syntax_context_walk_body_return
.Llaxis_reader_syntax_context_walk_eletf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_syntax_context_walk_body_return
.Llaxis_reader_syntax_context_walk_elef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_syntax_context_walk_body_return
.Llaxis_reader_syntax_context_walk_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_syntax_context_walk, .-laxis_reader_syntax_context_walk
.p2align 2
.global laxis_reader_native_syntax_contextual
.type laxis_reader_native_syntax_contextual,%function
laxis_reader_native_syntax_contextual:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_syntax_contextual_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #8, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_syntax_context_walk
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_syntax_contextual_lf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_native_syntax_contextual_body_return
.Llaxis_reader_native_syntax_contextual_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_syntax_contextual_body_return
.Llaxis_reader_native_syntax_contextual_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_syntax_contextual, .-laxis_reader_native_syntax_contextual
.p2align 2
.global laxis_reader_syntax_datum_tree
.type laxis_reader_syntax_datum_tree,%function
laxis_reader_syntax_datum_tree:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_syntax_datum_tree_body:
    movz x0, #128
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_datum_tree_f
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_syntax_datum_tree_body_return
.Llaxis_reader_syntax_datum_tree_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_datum_tree_elf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_syntax_datum_tree
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_datum_tree_eltlf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_syntax_datum_tree_body_return
.Llaxis_reader_syntax_datum_tree_eltlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_syntax_datum_tree
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_syntax_datum_tree_eltlelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_syntax_datum_tree_body_return
.Llaxis_reader_syntax_datum_tree_eltlelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_pair
    add sp, sp, #48
    b .Llaxis_reader_syntax_datum_tree_body_return
.Llaxis_reader_syntax_datum_tree_elf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_syntax_datum_tree_elef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_syntax_canonical_symbol
    add sp, sp, #32
    b .Llaxis_reader_syntax_datum_tree_body_return
.Llaxis_reader_syntax_datum_tree_elef:
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_syntax_datum_tree_body_return
.Llaxis_reader_syntax_datum_tree_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_syntax_datum_tree, .-laxis_reader_syntax_datum_tree
.p2align 2
.global laxis_reader_native_syntax_datum
.type laxis_reader_native_syntax_datum,%function
laxis_reader_native_syntax_datum:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_syntax_datum_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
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
    bl laxis_reader_syntax_datum_tree
    add sp, sp, #64
    b .Llaxis_reader_native_syntax_datum_body_return
.Llaxis_reader_native_syntax_datum_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_syntax_datum, .-laxis_reader_native_syntax_datum
.p2align 2
.global laxis_reader_native_gensym
.type laxis_reader_native_gensym,%function
laxis_reader_native_gensym:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_native_gensym_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_gensym_serial
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #32767, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_gensym_lf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_gensym_body_return
.Llaxis_reader_native_gensym_lf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_gensym_box
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_gensym_lellf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_gensym_body_return
.Llaxis_reader_native_gensym_lellf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_gensym_store
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_gensym_body_return
.Llaxis_reader_native_gensym_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_gensym, .-laxis_reader_native_gensym
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.global laxis_reader_trace_fields
.type laxis_reader_trace_fields,%function
laxis_reader_trace_fields:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_trace_fields_body:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_trace_fields_f
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_trace_fields_body_return
.Llaxis_reader_trace_fields_f:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_trace_fields_ef
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_trace_fields_body_return
.Llaxis_reader_trace_fields_ef:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_trace_fields_eevf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_trace_fields_eevj
.Llaxis_reader_trace_fields_eevf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_trace_fields_eeveqf
    movz x0, #1
    b .Llaxis_reader_trace_fields_eeveqj
.Llaxis_reader_trace_fields_eeveqf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_trace_fields_eeveqj:
    cbz x0, .Llaxis_reader_trace_fields_eevef
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_trace_fields_eevej
.Llaxis_reader_trace_fields_eevef:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_trace_fields_eeveef
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_trace_fields_eeveej
.Llaxis_reader_trace_fields_eeveef:
    sub x9, x29, #64
    ldr x0, [x9]
.Llaxis_reader_trace_fields_eeveej:
.Llaxis_reader_trace_fields_eevej:
.Llaxis_reader_trace_fields_eevj:
    str x0, [sp, #-16]!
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
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_pair
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    stur x6, [x29, #-112]
    sub sp, x29, #112
    b .Llaxis_reader_trace_fields_body
.Llaxis_reader_trace_fields_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_trace_fields, .-laxis_reader_trace_fields
.p2align 2
.global laxis_reader_trace_row
.type laxis_reader_trace_row,%function
laxis_reader_trace_row:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_trace_row_body:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_trace_row_f
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_trace_row_body_return
.Llaxis_reader_trace_row_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_trace_row_ef
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_trace_row_body_return
.Llaxis_reader_trace_row_ef:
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
    movz x0, #7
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
    bl laxis_reader_trace_fields
    add sp, sp, #112
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_trace_row_eelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_trace_row_body_return
.Llaxis_reader_trace_row_eelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_pair
    add sp, sp, #48
    b .Llaxis_reader_trace_row_body_return
.Llaxis_reader_trace_row_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_trace_row, .-laxis_reader_trace_row
.p2align 2
.global laxis_reader_capture_trace_rows
.type laxis_reader_capture_trace_rows,%function
laxis_reader_capture_trace_rows:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_capture_trace_rows_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_capture_trace_rows_f
    movz x0, #0
    b .Llaxis_reader_capture_trace_rows_body_return
.Llaxis_reader_capture_trace_rows_f:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_capture_trace_rows_ef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_trace_label
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_trace_label
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_capture_trace_rows_etlf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_capture_trace_rows_body_return
.Llaxis_reader_capture_trace_rows_etlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_trace_row
    add sp, sp, #96
    b .Llaxis_reader_capture_trace_rows_body_return
.Llaxis_reader_capture_trace_rows_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_trace_name
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_capture_trace_rows_eelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_capture_trace_rows_body_return
.Llaxis_reader_capture_trace_rows_eelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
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
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_trace_previous
    add sp, sp, #16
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
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_capture_trace_rows
    add sp, sp, #96
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_trace_row
    add sp, sp, #96
    b .Llaxis_reader_capture_trace_rows_body_return
.Llaxis_reader_capture_trace_rows_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_capture_trace_rows, .-laxis_reader_capture_trace_rows
.p2align 2
.global laxis_reader_native_condition_capture_trace
.type laxis_reader_native_condition_capture_trace,%function
laxis_reader_native_condition_capture_trace:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_condition_capture_trace_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_trace_current
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_capture_trace_lqf
    movz x0, #1
    b .Llaxis_reader_native_condition_capture_trace_lqj
.Llaxis_reader_native_condition_capture_trace_lqf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_condition_trace_load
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
.Llaxis_reader_native_condition_capture_trace_lqj:
    cbz x0, .Llaxis_reader_native_condition_capture_trace_lf
    movz x0, #0
    b .Llaxis_reader_native_condition_capture_trace_body_return
.Llaxis_reader_native_condition_capture_trace_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_trace_label
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_trace_label
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_condition_capture_trace_lelqf
    movz x0, #1
    b .Llaxis_reader_native_condition_capture_trace_lelqj
.Llaxis_reader_native_condition_capture_trace_lelqf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_condition_capture_trace_lelqef
    movz x0, #1
    b .Llaxis_reader_native_condition_capture_trace_lelqej
.Llaxis_reader_native_condition_capture_trace_lelqef:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_condition_capture_trace_lelqej:
.Llaxis_reader_native_condition_capture_trace_lelqj:
    cbz x0, .Llaxis_reader_native_condition_capture_trace_lelf
    movz x0, #0
    b .Llaxis_reader_native_condition_capture_trace_body_return
.Llaxis_reader_native_condition_capture_trace_lelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #64
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_capture_trace_rows
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_condition_capture_trace_lelelf
    movz x0, #0
    b .Llaxis_reader_native_condition_capture_trace_body_return
.Llaxis_reader_native_condition_capture_trace_lelelf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_condition_trace_save
    add sp, sp, #48
    b .Llaxis_reader_native_condition_capture_trace_body_return
.Llaxis_reader_native_condition_capture_trace_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_condition_capture_trace, .-laxis_reader_native_condition_capture_trace
.p2align 2
.global laxis_reader_native_condition_trace
.type laxis_reader_native_condition_trace,%function
laxis_reader_native_condition_trace:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_condition_trace_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #13
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_trace_lf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_condition_trace_load
    add sp, sp, #32
    b .Llaxis_reader_native_condition_trace_body_return
.Llaxis_reader_native_condition_trace_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_condition_trace_body_return
.Llaxis_reader_native_condition_trace_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_condition_trace, .-laxis_reader_native_condition_trace
.p2align 2
.global laxis_reader_native_condition_with_cleanup_cause
.type laxis_reader_native_condition_with_cleanup_cause,%function
laxis_reader_native_condition_with_cleanup_cause:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_condition_with_cleanup_cause_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_condition_from_status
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
    bl laxis_reader_native_condition_from_status
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_with_cleanup_cause_lqf
    movz x0, #0
    b .Llaxis_reader_native_condition_with_cleanup_cause_lqj
.Llaxis_reader_native_condition_with_cleanup_cause_lqf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_condition_with_cleanup_cause_lqef
    movz x0, #0
    b .Llaxis_reader_native_condition_with_cleanup_cause_lqej
.Llaxis_reader_native_condition_with_cleanup_cause_lqef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_condition_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_condition_with_cleanup_cause_lqej:
.Llaxis_reader_native_condition_with_cleanup_cause_lqj:
    cbz x0, .Llaxis_reader_native_condition_with_cleanup_cause_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_condition_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_condition_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_condition_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_condition_make
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_condition_with_cleanup_cause_ltllf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_native_condition_with_cleanup_cause_body_return
.Llaxis_reader_native_condition_with_cleanup_cause_ltllf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_condition_trace_load
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_condition_trace_save
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #65520, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_native_condition_with_cleanup_cause_body_return
.Llaxis_reader_native_condition_with_cleanup_cause_lf:
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_native_condition_with_cleanup_cause_body_return
.Llaxis_reader_native_condition_with_cleanup_cause_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_condition_with_cleanup_cause, .-laxis_reader_native_condition_with_cleanup_cause
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.global laxis_reader_dictionary_hash_bytes
.type laxis_reader_dictionary_hash_bytes,%function
laxis_reader_dictionary_hash_bytes:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_dictionary_hash_bytes_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_hash_bytes_f
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_hash_bytes_body_return
.Llaxis_reader_dictionary_hash_bytes_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #32767, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #63
    movk x0, #1, lsl #16
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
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
    bl laxis_native_text_byte
    add sp, sp, #48
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    and x0, x9, x0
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
    b .Llaxis_reader_dictionary_hash_bytes_body
.Llaxis_reader_dictionary_hash_bytes_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_hash_bytes, .-laxis_reader_dictionary_hash_bytes
.p2align 2
.global laxis_reader_dictionary_hash
.type laxis_reader_dictionary_hash,%function
laxis_reader_dictionary_hash:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_dictionary_hash_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_hash_lf
    sub x9, x29, #16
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
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_hash_ltf
    movz x0, #65535
    movk x0, #32767, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #31153
    movk x0, #40503, lsl #16
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    and x0, x9, x0
    b .Llaxis_reader_dictionary_hash_body_return
.Llaxis_reader_dictionary_hash_ltf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_dictionary_hash_body_return
.Llaxis_reader_dictionary_hash_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_hash_lef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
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
    bl laxis_native_text_size
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #5381
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_dictionary_hash_bytes
    add sp, sp, #80
    b .Llaxis_reader_dictionary_hash_body_return
.Llaxis_reader_dictionary_hash_lef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_hash_leeqf
    movz x0, #1
    b .Llaxis_reader_dictionary_hash_leeqj
.Llaxis_reader_dictionary_hash_leeqf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_dictionary_hash_leeqj:
    cbz x0, .Llaxis_reader_dictionary_hash_leef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_word_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #256, lsl #16
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_word_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #1, lsl #16
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_word_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #256
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_word_byte
    add sp, sp, #48
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #32767, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #63
    movk x0, #1, lsl #16
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    eor x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    and x0, x9, x0
    b .Llaxis_reader_dictionary_hash_body_return
.Llaxis_reader_dictionary_hash_leef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_dictionary_hash_body_return
.Llaxis_reader_dictionary_hash_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_hash, .-laxis_reader_dictionary_hash
.p2align 2
.global laxis_reader_dictionary_key_equal
.type laxis_reader_dictionary_key_equal,%function
laxis_reader_dictionary_key_equal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_dictionary_key_equal_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_key_equal_f
    movz x0, #1
    b .Llaxis_reader_dictionary_key_equal_body_return
.Llaxis_reader_dictionary_key_equal_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_key_equal_elf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_key_equal_eltf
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
    bl laxis_native_text_equal
    add sp, sp, #48
    b .Llaxis_reader_dictionary_key_equal_body_return
.Llaxis_reader_dictionary_key_equal_eltf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_key_equal_elteqf
    movz x0, #1
    b .Llaxis_reader_dictionary_key_equal_elteqj
.Llaxis_reader_dictionary_key_equal_elteqf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_dictionary_key_equal_elteqj:
    cbz x0, .Llaxis_reader_dictionary_key_equal_eltef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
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
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_dictionary_key_equal_body_return
.Llaxis_reader_dictionary_key_equal_eltef:
    movz x0, #0
    b .Llaxis_reader_dictionary_key_equal_body_return
.Llaxis_reader_dictionary_key_equal_elf:
    movz x0, #0
    b .Llaxis_reader_dictionary_key_equal_body_return
.Llaxis_reader_dictionary_key_equal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_key_equal, .-laxis_reader_dictionary_key_equal
.p2align 2
.global laxis_reader_dictionary_data_budget
.type laxis_reader_dictionary_data_budget,%function
laxis_reader_dictionary_data_budget:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_dictionary_data_budget_body:
    movz x0, #128
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_data_budget_qf
    movz x0, #1
    b .Llaxis_reader_dictionary_data_budget_qj
.Llaxis_reader_dictionary_data_budget_qf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_dictionary_data_budget_qj:
    cbz x0, .Llaxis_reader_dictionary_data_budget_f
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_dictionary_data_budget_body_return
.Llaxis_reader_dictionary_data_budget_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_data_budget_elf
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
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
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
    bl laxis_reader_dictionary_data_budget
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_data_budget_eltlf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_data_budget_body_return
.Llaxis_reader_dictionary_data_budget_eltlf:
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
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    b .Llaxis_reader_dictionary_data_budget_body
.Llaxis_reader_dictionary_data_budget_elf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_data_budget_eleqf
    movz x0, #0
    b .Llaxis_reader_dictionary_data_budget_eleqj
.Llaxis_reader_dictionary_data_budget_eleqf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_data_budget_eleqef
    movz x0, #1
    b .Llaxis_reader_dictionary_data_budget_eleqej
.Llaxis_reader_dictionary_data_budget_eleqef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_data_budget_eleqeef
    sub x9, x29, #16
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
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_dictionary_data_budget_eleqeej
.Llaxis_reader_dictionary_data_budget_eleqeef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_data_budget_eleqeeef
    movz x0, #1
    b .Llaxis_reader_dictionary_data_budget_eleqeeej
.Llaxis_reader_dictionary_data_budget_eleqeeef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_data_budget_eleqeeeef
    movz x0, #1
    b .Llaxis_reader_dictionary_data_budget_eleqeeeej
.Llaxis_reader_dictionary_data_budget_eleqeeeef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #14
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_data_budget_eleqeeeeef
    movz x0, #1
    b .Llaxis_reader_dictionary_data_budget_eleqeeeeej
.Llaxis_reader_dictionary_data_budget_eleqeeeeef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #19
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_data_budget_eleqeeeeeef
    movz x0, #1
    b .Llaxis_reader_dictionary_data_budget_eleqeeeeeej
.Llaxis_reader_dictionary_data_budget_eleqeeeeeef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #22
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_data_budget_eleqeeeeeeef
    movz x0, #1
    b .Llaxis_reader_dictionary_data_budget_eleqeeeeeeej
.Llaxis_reader_dictionary_data_budget_eleqeeeeeeef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #23
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_dictionary_data_budget_eleqeeeeeeej:
.Llaxis_reader_dictionary_data_budget_eleqeeeeeej:
.Llaxis_reader_dictionary_data_budget_eleqeeeeej:
.Llaxis_reader_dictionary_data_budget_eleqeeeej:
.Llaxis_reader_dictionary_data_budget_eleqeeej:
.Llaxis_reader_dictionary_data_budget_eleqeej:
.Llaxis_reader_dictionary_data_budget_eleqej:
.Llaxis_reader_dictionary_data_budget_eleqj:
    cbz x0, .Llaxis_reader_dictionary_data_budget_elef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_dictionary_data_budget_body_return
.Llaxis_reader_dictionary_data_budget_elef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_dictionary_data_budget_body_return
.Llaxis_reader_dictionary_data_budget_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_data_budget, .-laxis_reader_dictionary_data_budget
.p2align 2
.global laxis_reader_dictionary_probe
.type laxis_reader_dictionary_probe,%function
laxis_reader_dictionary_probe:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_dictionary_probe_body:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_probe_f
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_dictionary_probe_body_return
.Llaxis_reader_dictionary_probe_f:
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_dictionary_probe_evf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_dictionary_scratch_key
    add sp, sp, #32
    b .Llaxis_reader_dictionary_probe_evj
.Llaxis_reader_dictionary_probe_evf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_dictionary_read
    add sp, sp, #64
.Llaxis_reader_dictionary_probe_evj:
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_probe_elf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_probe_body_return
.Llaxis_reader_dictionary_probe_elf:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_probe_eleqf
    movz x0, #1
    b .Llaxis_reader_dictionary_probe_eleqj
.Llaxis_reader_dictionary_probe_eleqf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_dictionary_key_equal
    add sp, sp, #48
.Llaxis_reader_dictionary_probe_eleqj:
    cbz x0, .Llaxis_reader_dictionary_probe_elef
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_probe_body_return
.Llaxis_reader_dictionary_probe_elef:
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
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    stur x6, [x29, #-112]
    sub sp, x29, #112
    b .Llaxis_reader_dictionary_probe_body
.Llaxis_reader_dictionary_probe_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_probe, .-laxis_reader_dictionary_probe
.p2align 2
.global laxis_reader_dictionary_capacity_for
.type laxis_reader_dictionary_capacity_for,%function
laxis_reader_dictionary_capacity_for:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_dictionary_capacity_for_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_capacity_for_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    sub sp, x29, #32
    b .Llaxis_reader_dictionary_capacity_for_body
.Llaxis_reader_dictionary_capacity_for_f:
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_capacity_for_body_return
.Llaxis_reader_dictionary_capacity_for_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_capacity_for, .-laxis_reader_dictionary_capacity_for
.p2align 2
.global laxis_reader_dictionary_fill
.type laxis_reader_dictionary_fill,%function
laxis_reader_dictionary_fill:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_dictionary_fill_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_fill_f
    movz x0, #0
    b .Llaxis_reader_dictionary_fill_body_return
.Llaxis_reader_dictionary_fill_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_fill_elf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_car
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_dictionary_hash
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_dictionary_data_budget
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_fill_eltllf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_fill_body_return
.Llaxis_reader_dictionary_fill_eltllf:
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_fill_eltllef
    sub x9, x29, #160
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_fill_body_return
.Llaxis_reader_dictionary_fill_eltllef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    bl laxis_reader_dictionary_probe
    add sp, sp, #112
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_fill_eltlleellf
    sub x9, x29, #192
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_fill_body_return
.Llaxis_reader_dictionary_fill_eltlleellf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_dictionary_scratch_key
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_fill_eltlleellef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_dictionary_store
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #208
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_fill_eltlleelletlf
    sub x9, x29, #208
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_fill_body_return
.Llaxis_reader_dictionary_fill_eltlleelletlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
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
    b .Llaxis_reader_dictionary_fill_body
.Llaxis_reader_dictionary_fill_eltlleellef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_dictionary_fill_body_return
.Llaxis_reader_dictionary_fill_elf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_dictionary_fill_body_return
.Llaxis_reader_dictionary_fill_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_fill, .-laxis_reader_dictionary_fill
.p2align 2
.global laxis_reader_native_dictionary_from_pairs
.type laxis_reader_native_dictionary_from_pairs,%function
laxis_reader_native_dictionary_from_pairs:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_dictionary_from_pairs_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    bl laxis_reader_native_map_list_size
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_dictionary_from_pairs_llf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_dictionary_from_pairs_body_return
.Llaxis_reader_native_dictionary_from_pairs_llf:
    movz x0, #4096
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_dictionary_from_pairs_llef
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_dictionary_from_pairs_body_return
.Llaxis_reader_native_dictionary_from_pairs_llef:
    movz x0, #2
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_dictionary_capacity_for
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_dictionary_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_dictionary_from_pairs_lleellf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_dictionary_from_pairs_body_return
.Llaxis_reader_native_dictionary_from_pairs_lleellf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #8, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_dictionary_fill
    add sp, sp, #80
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_dictionary_finish
    add sp, sp, #64
    b .Llaxis_reader_native_dictionary_from_pairs_body_return
.Llaxis_reader_native_dictionary_from_pairs_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_dictionary_from_pairs, .-laxis_reader_native_dictionary_from_pairs
.p2align 2
.global laxis_reader_dictionary_args_to_pairs
.type laxis_reader_dictionary_args_to_pairs,%function
laxis_reader_dictionary_args_to_pairs:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_dictionary_args_to_pairs_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_args_to_pairs_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_dictionary_from_pairs
    add sp, sp, #32
    b .Llaxis_reader_dictionary_args_to_pairs_body_return
.Llaxis_reader_dictionary_args_to_pairs_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_pair
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_args_to_pairs_elf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_args_to_pairs_body_return
.Llaxis_reader_dictionary_args_to_pairs_elf:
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
    bl laxis_native_startup_pair
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_args_to_pairs_elelf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_args_to_pairs_body_return
.Llaxis_reader_dictionary_args_to_pairs_elelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    b .Llaxis_reader_dictionary_args_to_pairs_body
.Llaxis_reader_dictionary_args_to_pairs_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_args_to_pairs, .-laxis_reader_dictionary_args_to_pairs
.p2align 2
.global laxis_reader_native_dictionary_from_args
.type laxis_reader_native_dictionary_from_args,%function
laxis_reader_native_dictionary_from_args:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_dictionary_from_args_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_dictionary_from_args_qf
    movz x0, #1
    b .Llaxis_reader_native_dictionary_from_args_qj
.Llaxis_reader_native_dictionary_from_args_qf:
    movz x0, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_dictionary_from_args_qef
    movz x0, #1
    b .Llaxis_reader_native_dictionary_from_args_qej
.Llaxis_reader_native_dictionary_from_args_qef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    and x0, x9, x0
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
.Llaxis_reader_native_dictionary_from_args_qej:
.Llaxis_reader_native_dictionary_from_args_qj:
    cbz x0, .Llaxis_reader_native_dictionary_from_args_f
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_dictionary_from_args_body_return
.Llaxis_reader_native_dictionary_from_args_f:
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_dictionary_args_to_pairs
    add sp, sp, #64
    b .Llaxis_reader_native_dictionary_from_args_body_return
.Llaxis_reader_native_dictionary_from_args_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_dictionary_from_args, .-laxis_reader_native_dictionary_from_args
.p2align 2
.global laxis_reader_dictionary_find_slot
.type laxis_reader_dictionary_find_slot,%function
laxis_reader_dictionary_find_slot:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_dictionary_find_slot_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_dictionary_capacity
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
    bl laxis_reader_dictionary_hash
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_find_slot_lf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_find_slot_body_return
.Llaxis_reader_dictionary_find_slot_lf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_find_slot_lef
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_find_slot_body_return
.Llaxis_reader_dictionary_find_slot_lef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    bl laxis_reader_dictionary_probe
    add sp, sp, #112
    b .Llaxis_reader_dictionary_find_slot_body_return
.Llaxis_reader_dictionary_find_slot_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_find_slot, .-laxis_reader_dictionary_find_slot
.p2align 2
.global laxis_reader_native_dictionary_get_default
.type laxis_reader_native_dictionary_get_default,%function
laxis_reader_native_dictionary_get_default:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_dictionary_get_default_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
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
    bl laxis_reader_dictionary_find_slot
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_dictionary_get_default_llf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_dictionary_get_default_body_return
.Llaxis_reader_native_dictionary_get_default_llf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_dictionary_read
    add sp, sp, #64
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_dictionary_get_default_llef
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_native_dictionary_get_default_body_return
.Llaxis_reader_native_dictionary_get_default_llef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_dictionary_read
    add sp, sp, #64
    b .Llaxis_reader_native_dictionary_get_default_body_return
.Llaxis_reader_native_dictionary_get_default_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_dictionary_get_default, .-laxis_reader_native_dictionary_get_default
.p2align 2
.global laxis_reader_native_dictionary_get
.type laxis_reader_native_dictionary_get,%function
laxis_reader_native_dictionary_get:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_dictionary_get_body:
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_dictionary_get_default
    add sp, sp, #64
    b .Llaxis_reader_native_dictionary_get_body_return
.Llaxis_reader_native_dictionary_get_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_dictionary_get, .-laxis_reader_native_dictionary_get
.p2align 2
.global laxis_reader_native_dictionary_contains
.type laxis_reader_native_dictionary_contains,%function
laxis_reader_native_dictionary_contains:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_dictionary_contains_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_dictionary_find_slot
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_dictionary_contains_llf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_dictionary_contains_body_return
.Llaxis_reader_native_dictionary_contains_llf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_dictionary_read
    add sp, sp, #64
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
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_dictionary_contains_body_return
.Llaxis_reader_native_dictionary_contains_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_dictionary_contains, .-laxis_reader_native_dictionary_contains
.p2align 2
.global laxis_reader_dictionary_occupied
.type laxis_reader_dictionary_occupied,%function
laxis_reader_dictionary_occupied:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_dictionary_occupied_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_occupied_f
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_occupied_body_return
.Llaxis_reader_dictionary_occupied_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_dictionary_read
    add sp, sp, #64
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
    b .Llaxis_reader_dictionary_occupied_body
.Llaxis_reader_dictionary_occupied_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_occupied, .-laxis_reader_dictionary_occupied
.p2align 2
.global laxis_reader_dictionary_store_key
.type laxis_reader_dictionary_store_key,%function
laxis_reader_dictionary_store_key:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_dictionary_store_key_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_dictionary_hash
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    bl laxis_reader_dictionary_probe
    add sp, sp, #112
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_store_key_llf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_store_key_body_return
.Llaxis_reader_dictionary_store_key_llf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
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
    bl laxis_native_dictionary_store
    add sp, sp, #64
    b .Llaxis_reader_dictionary_store_key_body_return
.Llaxis_reader_dictionary_store_key_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_store_key, .-laxis_reader_dictionary_store_key
.p2align 2
.global laxis_reader_dictionary_copy_except
.type laxis_reader_dictionary_copy_except,%function
laxis_reader_dictionary_copy_except:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_dictionary_copy_except_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_copy_except_f
    movz x0, #0
    b .Llaxis_reader_dictionary_copy_except_body_return
.Llaxis_reader_dictionary_copy_except_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_dictionary_read
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_copy_except_elvqf
    movz x0, #1
    b .Llaxis_reader_dictionary_copy_except_elvqj
.Llaxis_reader_dictionary_copy_except_elvqf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_dictionary_copy_except_elvqj:
    cbz x0, .Llaxis_reader_dictionary_copy_except_elvf
    movz x0, #0
    b .Llaxis_reader_dictionary_copy_except_elvj
.Llaxis_reader_dictionary_copy_except_elvf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_dictionary_read
    add sp, sp, #64
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_dictionary_store_key
    add sp, sp, #80
.Llaxis_reader_dictionary_copy_except_elvj:
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_copy_except_ellf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_copy_except_body_return
.Llaxis_reader_dictionary_copy_except_ellf:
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
    add x0, x9, x0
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
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    stur x6, [x29, #-112]
    sub sp, x29, #112
    b .Llaxis_reader_dictionary_copy_except_body
.Llaxis_reader_dictionary_copy_except_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_copy_except, .-laxis_reader_dictionary_copy_except
.p2align 2
.global laxis_reader_native_dictionary_set
.type laxis_reader_native_dictionary_set,%function
laxis_reader_native_dictionary_set:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_dictionary_set_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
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
    bl laxis_reader_dictionary_find_slot
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #8, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_dictionary_data_budget
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_dictionary_set_llf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_native_dictionary_set_body_return
.Llaxis_reader_native_dictionary_set_llf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_dictionary_set_llef
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_native_dictionary_set_body_return
.Llaxis_reader_native_dictionary_set_llef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_dictionary_capacity
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_dictionary_read
    add sp, sp, #64
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_native_dictionary_set_lleelvf
    movz x0, #2
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_dictionary_occupied
    add sp, sp, #80
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_dictionary_capacity_for
    add sp, sp, #32
    b .Llaxis_reader_native_dictionary_set_lleelvj
.Llaxis_reader_native_dictionary_set_lleelvf:
    sub x9, x29, #128
    ldr x0, [x9]
.Llaxis_reader_native_dictionary_set_lleelvj:
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_dictionary_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_dictionary_set_lleelllf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_dictionary_set_body_return
.Llaxis_reader_native_dictionary_set_lleelllf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    bl laxis_reader_dictionary_copy_except
    add sp, sp, #112
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_dictionary_set_lleelllelcbbbaf
    sub x9, x29, #192
    ldr x0, [x9]
    b .Llaxis_reader_native_dictionary_set_lleelllelcbbbaj
.Llaxis_reader_native_dictionary_set_lleelllelcbbbaf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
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
    bl laxis_reader_dictionary_store_key
    add sp, sp, #80
.Llaxis_reader_native_dictionary_set_lleelllelcbbbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_native_dictionary_finish
    add sp, sp, #64
    b .Llaxis_reader_native_dictionary_set_body_return
.Llaxis_reader_native_dictionary_set_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_dictionary_set, .-laxis_reader_native_dictionary_set
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.global laxis_reader_product_magnitude
.type laxis_reader_product_magnitude,%function
laxis_reader_product_magnitude:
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
.Llaxis_reader_product_magnitude_body:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_product_magnitude_f
    movz x0, #0
    b .Llaxis_reader_product_magnitude_body_return
.Llaxis_reader_product_magnitude_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_big_digit
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_product_magnitude_elvf
    movz x0, #255
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_product_magnitude_elvj
.Llaxis_reader_product_magnitude_elvf:
    sub x9, x29, #144
    ldr x0, [x9]
.Llaxis_reader_product_magnitude_elvj:
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #255
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_bigint_store
    add sp, sp, #48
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
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    lsr x0, x0, #8
    str x0, [sp, #-16]!
    ldr x0, [sp, #112]
    ldr x1, [sp, #96]
    ldr x2, [sp, #80]
    ldr x3, [sp, #64]
    ldr x4, [sp, #48]
    ldr x5, [sp, #32]
    ldr x6, [sp, #16]
    ldr x7, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    stur x6, [x29, #-112]
    stur x7, [x29, #-128]
    sub sp, x29, #128
    b .Llaxis_reader_product_magnitude_body
.Llaxis_reader_product_magnitude_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_product_magnitude, .-laxis_reader_product_magnitude
.p2align 2
.global laxis_reader_product_clear
.type laxis_reader_product_clear,%function
laxis_reader_product_clear:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_product_clear_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_product_clear_f
    movz x0, #0
    b .Llaxis_reader_product_clear_body_return
.Llaxis_reader_product_clear_f:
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
    bl laxis_native_bigint_store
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_product_clear_body
.Llaxis_reader_product_clear_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_product_clear, .-laxis_reader_product_clear
.p2align 2
.global laxis_reader_product_row
.type laxis_reader_product_row,%function
laxis_reader_product_row:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_product_row_body:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_product_row_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_bigint_store
    add sp, sp, #48
    b .Llaxis_reader_product_row_body_return
.Llaxis_reader_product_row_f:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_load
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_load
    add sp, sp, #32
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #255
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_bigint_store
    add sp, sp, #48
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
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    lsr x0, x0, #8
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    stur x6, [x29, #-112]
    sub sp, x29, #112
    b .Llaxis_reader_product_row_body
.Llaxis_reader_product_row_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_product_row, .-laxis_reader_product_row
.p2align 2
.global laxis_reader_product_rows
.type laxis_reader_product_rows,%function
laxis_reader_product_rows:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_product_rows_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_product_rows_f
    movz x0, #0
    b .Llaxis_reader_product_rows_body_return
.Llaxis_reader_product_rows_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_load
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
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
    bl laxis_reader_product_row
    add sp, sp, #112
    str x0, [sp, #-16]!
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
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    sub sp, x29, #96
    b .Llaxis_reader_product_rows_body
.Llaxis_reader_product_rows_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_product_rows, .-laxis_reader_product_rows
.p2align 2
.global laxis_reader_product_negate
.type laxis_reader_product_negate,%function
laxis_reader_product_negate:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_product_negate_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_product_negate_f
    movz x0, #0
    b .Llaxis_reader_product_negate_body_return
.Llaxis_reader_product_negate_f:
    movz x0, #255
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_load
    add sp, sp, #32
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #255
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_bigint_store
    add sp, sp, #48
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
    sub x9, x29, #80
    ldr x0, [x9]
    lsr x0, x0, #8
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
    b .Llaxis_reader_product_negate_body
.Llaxis_reader_product_negate_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_product_negate, .-laxis_reader_product_negate
.p2align 2
.global laxis_reader_product_box
.type laxis_reader_product_box,%function
laxis_reader_product_box:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_product_box_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_bigint_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_product_box_llf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_product_box_body_return
.Llaxis_reader_product_box_llf:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_product_clear
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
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
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_product_rows
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_product_box_llellvf
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_product_negate
    add sp, sp, #64
    b .Llaxis_reader_product_box_llellvj
.Llaxis_reader_product_box_llellvf:
    movz x0, #0
.Llaxis_reader_product_box_llellvj:
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_big_normal_width
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_box_bigint
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_release
    add sp, sp, #32
    b .Llaxis_reader_product_box_body_return
.Llaxis_reader_product_box_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_product_box, .-laxis_reader_product_box
.p2align 2
.global laxis_reader_product_big
.type laxis_reader_product_big,%function
laxis_reader_product_big:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_product_big_body:
    sub x9, x29, #80
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_product_big_vf
    movz x0, #8
    b .Llaxis_reader_product_big_vj
.Llaxis_reader_product_big_vf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_width
    add sp, sp, #32
.Llaxis_reader_product_big_vj:
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_product_big_vnf
    movz x0, #8
    b .Llaxis_reader_product_big_vnj
.Llaxis_reader_product_big_vnf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_width
    add sp, sp, #32
.Llaxis_reader_product_big_vnj:
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_product_big_lqf
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_product_big_lqtf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #8193
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_product_big_lqttf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #1
    movk x0, #16, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_product_big_lqttj
.Llaxis_reader_product_big_lqttf:
    movz x0, #0
.Llaxis_reader_product_big_lqttj:
    b .Llaxis_reader_product_big_lqtj
.Llaxis_reader_product_big_lqtf:
    movz x0, #0
.Llaxis_reader_product_big_lqtj:
    b .Llaxis_reader_product_big_lqj
.Llaxis_reader_product_big_lqf:
    movz x0, #0
.Llaxis_reader_product_big_lqj:
    cbz x0, .Llaxis_reader_product_big_lf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_bigint_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_product_big_ltlf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_product_big_body_return
.Llaxis_reader_product_big_ltlf:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_bigint_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_product_big_ltlelcbaf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_product_big_ltlelcbaj
.Llaxis_reader_product_big_ltlelcbaf:
    movz x0, #127
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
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
    bl laxis_reader_native_big_digit
    add sp, sp, #64
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    movz x0, #127
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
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
    bl laxis_reader_native_big_digit
    add sp, sp, #64
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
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
    bl laxis_reader_product_magnitude
    add sp, sp, #128
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #208
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #208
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
    bl laxis_reader_product_magnitude
    add sp, sp, #128
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #208
    ldr x0, [x9]
    ldr x9, [sp], #16
    eor x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_product_box
    add sp, sp, #96
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_release
    add sp, sp, #32
    add sp, sp, #32
    add sp, sp, #32
.Llaxis_reader_product_big_ltlelcbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_release
    add sp, sp, #32
    b .Llaxis_reader_product_big_body_return
.Llaxis_reader_product_big_lf:
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_product_big_body_return
.Llaxis_reader_product_big_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_product_big, .-laxis_reader_product_big
.p2align 2
.global laxis_reader_native_value_product
.type laxis_reader_native_value_product,%function
laxis_reader_native_value_product:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_value_product_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_value_product_llqf
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_value_product_llqtf
    movz x0, #1
    b .Llaxis_reader_native_value_product_llqtj
.Llaxis_reader_native_value_product_llqtf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_value_product_llqtj:
    b .Llaxis_reader_native_value_product_llqj
.Llaxis_reader_native_value_product_llqf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_value_product_llqef
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_value_product_llqej
.Llaxis_reader_native_value_product_llqef:
    movz x0, #0
.Llaxis_reader_native_value_product_llqej:
.Llaxis_reader_native_value_product_llqj:
    cbz x0, .Llaxis_reader_native_value_product_llf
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
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_product_big
    add sp, sp, #96
    b .Llaxis_reader_native_value_product_body_return
.Llaxis_reader_native_value_product_llf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_native_add_supported
    add sp, sp, #16
    cbz x0, .Llaxis_reader_native_value_product_lleqf
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_native_add_supported
    add sp, sp, #16
    b .Llaxis_reader_native_value_product_lleqj
.Llaxis_reader_native_value_product_lleqf:
    movz x0, #0
.Llaxis_reader_native_value_product_lleqj:
    cbz x0, .Llaxis_reader_native_value_product_llef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_value_product_lletlqf
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_value_product_lletlqj
.Llaxis_reader_native_value_product_lletlqf:
    movz x0, #0
.Llaxis_reader_native_value_product_lletlqj:
    cbz x0, .Llaxis_reader_native_value_product_lletlf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    b .Llaxis_reader_native_value_product_body_return
.Llaxis_reader_native_value_product_lletlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_native_mul_real
    add sp, sp, #80
    b .Llaxis_reader_native_value_product_body_return
.Llaxis_reader_native_value_product_llef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_value_product_body_return
.Llaxis_reader_native_value_product_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_value_product, .-laxis_reader_native_value_product
.p2align 2
.global laxis_reader_native_i64_lane
.type laxis_reader_native_i64_lane,%function
laxis_reader_native_i64_lane:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_i64_lane_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_i64_lane_lqf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_i64_lane_lqj
.Llaxis_reader_native_i64_lane_lqf:
    movz x0, #0
.Llaxis_reader_native_i64_lane_lqj:
    cbz x0, .Llaxis_reader_native_i64_lane_lf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_i64_lane_ltlqf
    movz x0, #0
    b .Llaxis_reader_native_i64_lane_ltlqj
.Llaxis_reader_native_i64_lane_ltlqf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_native_i64_lane_ltlqj:
    cbz x0, .Llaxis_reader_native_i64_lane_ltlf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_word_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #256
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_word_byte
    add sp, sp, #48
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    b .Llaxis_reader_native_i64_lane_body_return
.Llaxis_reader_native_i64_lane_ltlf:
    movz x0, #65478
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_i64_lane_body_return
.Llaxis_reader_native_i64_lane_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_i64_lane_body_return
.Llaxis_reader_native_i64_lane_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_i64_lane, .-laxis_reader_native_i64_lane
.p2align 2
.global laxis_reader_native_not_less
.type laxis_reader_native_not_less,%function
laxis_reader_native_not_less:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_not_less_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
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
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_less_raw
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_not_less_llf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_not_less_body_return
.Llaxis_reader_native_not_less_llf:
    sub x9, x29, #16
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
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_not_less_body_return
.Llaxis_reader_native_not_less_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_not_less, .-laxis_reader_native_not_less
.p2align 2
.global laxis_reader_native_at_least
.type laxis_reader_native_at_least,%function
laxis_reader_native_at_least:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_at_least_body:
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
    bl laxis_reader_native_not_less
    add sp, sp, #48
    b .Llaxis_reader_native_at_least_body_return
.Llaxis_reader_native_at_least_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_at_least, .-laxis_reader_native_at_least
.p2align 2
.global laxis_reader_native_at_most
.type laxis_reader_native_at_most,%function
laxis_reader_native_at_most:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_at_most_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_not_less
    add sp, sp, #48
    b .Llaxis_reader_native_at_most_body_return
.Llaxis_reader_native_at_most_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_at_most, .-laxis_reader_native_at_most
.p2align 2
.global laxis_reader_native_raise_error_value
.type laxis_reader_native_raise_error_value,%function
laxis_reader_native_raise_error_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_raise_error_value_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #13
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_raise_error_value_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_condition_raise
    add sp, sp, #32
    b .Llaxis_reader_native_raise_error_value_body_return
.Llaxis_reader_native_raise_error_value_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_raise_error_value_lef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_native_condition_make
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_raise_error_value_letlf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_native_raise_error_value_body_return
.Llaxis_reader_native_raise_error_value_letlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_condition_raise
    add sp, sp, #32
    b .Llaxis_reader_native_raise_error_value_body_return
.Llaxis_reader_native_raise_error_value_lef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_raise_error_value_body_return
.Llaxis_reader_native_raise_error_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_raise_error_value, .-laxis_reader_native_raise_error_value
.p2align 2
.global laxis_reader_division_compare
.type laxis_reader_division_compare,%function
laxis_reader_division_compare:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_division_compare_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_division_compare_f
    movz x0, #0
    b .Llaxis_reader_division_compare_body_return
.Llaxis_reader_division_compare_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_load
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_load
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_division_compare_elf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_division_compare_body
.Llaxis_reader_division_compare_elf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_division_compare_body_return
.Llaxis_reader_division_compare_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_division_compare, .-laxis_reader_division_compare
.p2align 2
.global laxis_reader_division_shift
.type laxis_reader_division_shift,%function
laxis_reader_division_shift:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_division_shift_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_division_shift_f
    movz x0, #0
    b .Llaxis_reader_division_shift_body_return
.Llaxis_reader_division_shift_f:
    movz x0, #2
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_load
    add sp, sp, #32
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #255
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_bigint_store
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
    sub x9, x29, #80
    ldr x0, [x9]
    lsr x0, x0, #8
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
    b .Llaxis_reader_division_shift_body
.Llaxis_reader_division_shift_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_division_shift, .-laxis_reader_division_shift
.p2align 2
.global laxis_reader_division_subtract
.type laxis_reader_division_subtract,%function
laxis_reader_division_subtract:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_division_subtract_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_division_subtract_f
    movz x0, #0
    b .Llaxis_reader_division_subtract_body_return
.Llaxis_reader_division_subtract_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_load
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_load
    add sp, sp, #32
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #255
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_bigint_store
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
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
    b .Llaxis_reader_division_subtract_body
.Llaxis_reader_division_subtract_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_division_subtract, .-laxis_reader_division_subtract
.p2align 2
.global laxis_reader_division_byte
.type laxis_reader_division_byte,%function
laxis_reader_division_byte:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_division_byte_body:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_division_byte_f
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_division_byte_body_return
.Llaxis_reader_division_byte_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #127
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_division_shift
    add sp, sp, #64
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_division_compare
    add sp, sp, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_division_byte_ellvf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_division_subtract
    add sp, sp, #80
    b .Llaxis_reader_division_byte_ellvj
.Llaxis_reader_division_byte_ellvf:
    movz x0, #0
.Llaxis_reader_division_byte_ellvj:
    str x0, [sp, #-16]!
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
    movz x0, #2
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #255
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    sub sp, x29, #96
    b .Llaxis_reader_division_byte_body
.Llaxis_reader_division_byte_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_division_byte, .-laxis_reader_division_byte
.p2align 2
.global laxis_reader_division_digits
.type laxis_reader_division_digits,%function
laxis_reader_division_digits:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_division_digits_body:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_division_digits_f
    movz x0, #0
    b .Llaxis_reader_division_digits_body_return
.Llaxis_reader_division_digits_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_load
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #8
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_division_byte
    add sp, sp, #96
    str x0, [sp, #-16]!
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
    bl laxis_native_bigint_store
    add sp, sp, #48
    str x0, [sp, #-16]!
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
    sub x0, x9, x0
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
    b .Llaxis_reader_division_digits_body
.Llaxis_reader_division_digits_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_division_digits, .-laxis_reader_division_digits
.p2align 2
.global laxis_reader_division_result
.type laxis_reader_division_result,%function
laxis_reader_division_result:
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
.Llaxis_reader_division_result_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_product_clear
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
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_division_compare
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_division_result_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_numeric_condition
    add sp, sp, #32
    b .Llaxis_reader_division_result_body_return
.Llaxis_reader_division_result_lf:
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
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_division_digits
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_division_result_lelvf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_division_result_lelvj
.Llaxis_reader_division_result_lelvf:
    sub x9, x29, #32
    ldr x0, [x9]
.Llaxis_reader_division_result_lelvj:
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_division_result_lelvnf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_division_result_lelvnj
.Llaxis_reader_division_result_lelvnf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    eor x0, x9, x0
.Llaxis_reader_division_result_lelvnj:
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_division_result_lellvf
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_product_negate
    add sp, sp, #64
    b .Llaxis_reader_division_result_lellvj
.Llaxis_reader_division_result_lellvf:
    movz x0, #0
.Llaxis_reader_division_result_lellvj:
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_big_normal_width
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_box_bigint
    add sp, sp, #48
    b .Llaxis_reader_division_result_body_return
.Llaxis_reader_division_result_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_division_result, .-laxis_reader_division_result
.p2align 2
.global laxis_reader_division_load
.type laxis_reader_division_load,%function
laxis_reader_division_load:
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
.Llaxis_reader_division_load_body:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_bigint_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_bigint_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_bigint_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_division_load_lcbacbacbaqf
    movz x0, #0
    b .Llaxis_reader_division_load_lcbacbacbaqj
.Llaxis_reader_division_load_lcbacbacbaqf:
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_division_load_lcbacbacbaqef
    movz x0, #0
    b .Llaxis_reader_division_load_lcbacbacbaqej
.Llaxis_reader_division_load_lcbacbacbaqef:
    sub x9, x29, #176
    ldr x0, [x9]
.Llaxis_reader_division_load_lcbacbacbaqej:
.Llaxis_reader_division_load_lcbacbacbaqj:
    cbz x0, .Llaxis_reader_division_load_lcbacbacbaf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    movz x0, #127
    str x0, [sp, #-16]!
    sub x9, x29, #240
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #256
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
    bl laxis_reader_native_big_digit
    add sp, sp, #64
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    movz x0, #127
    str x0, [sp, #-16]!
    sub x9, x29, #240
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #272
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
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
    bl laxis_reader_native_big_digit
    add sp, sp, #64
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    sub x9, x29, #240
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #256
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #288
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #288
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
    bl laxis_reader_product_magnitude
    add sp, sp, #128
    str x0, [sp, #-16]!
    sub x9, x29, #240
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #272
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #304
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #304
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
    bl laxis_reader_product_magnitude
    add sp, sp, #128
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #288
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #304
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
    bl laxis_reader_division_result
    add sp, sp, #128
    add sp, sp, #32
    add sp, sp, #32
    add sp, sp, #48
    b .Llaxis_reader_division_load_lcbacbacbaj
.Llaxis_reader_division_load_lcbacbacbaf:
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
.Llaxis_reader_division_load_lcbacbacbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_release
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_release
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_release
    add sp, sp, #32
    b .Llaxis_reader_division_load_body_return
.Llaxis_reader_division_load_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_division_load, .-laxis_reader_division_load
.p2align 2
.global laxis_reader_division_big
.type laxis_reader_division_big,%function
laxis_reader_division_big:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_division_big_body:
    sub x9, x29, #80
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_division_big_vf
    movz x0, #8
    b .Llaxis_reader_division_big_vj
.Llaxis_reader_division_big_vf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_width
    add sp, sp, #32
.Llaxis_reader_division_big_vj:
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_division_big_vnf
    movz x0, #8
    b .Llaxis_reader_division_big_vnj
.Llaxis_reader_division_big_vnf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_width
    add sp, sp, #32
.Llaxis_reader_division_big_vnj:
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_division_big_lvrf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_division_big_lvrj
.Llaxis_reader_division_big_lvrf:
    sub x9, x29, #128
    ldr x0, [x9]
.Llaxis_reader_division_big_lvrj:
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_division_big_llqf
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_division_big_llqtf
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #513
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_division_big_llqtj
.Llaxis_reader_division_big_llqtf:
    movz x0, #0
.Llaxis_reader_division_big_llqtj:
    b .Llaxis_reader_division_big_llqj
.Llaxis_reader_division_big_llqf:
    movz x0, #0
.Llaxis_reader_division_big_llqj:
    cbz x0, .Llaxis_reader_division_big_llf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #160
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
    bl laxis_reader_division_load
    add sp, sp, #128
    b .Llaxis_reader_division_big_body_return
.Llaxis_reader_division_big_llf:
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_division_big_body_return
.Llaxis_reader_division_big_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_division_big, .-laxis_reader_division_big
.p2align 2
.global laxis_reader_native_divide_or_remainder
.type laxis_reader_native_divide_or_remainder,%function
laxis_reader_native_divide_or_remainder:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_native_divide_or_remainder_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_divide_or_remainder_llqf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_divide_or_remainder_llqtf
    movz x0, #1
    b .Llaxis_reader_native_divide_or_remainder_llqtj
.Llaxis_reader_native_divide_or_remainder_llqtf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_native_divide_or_remainder_llqtj:
    b .Llaxis_reader_native_divide_or_remainder_llqj
.Llaxis_reader_native_divide_or_remainder_llqf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_divide_or_remainder_llqef
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_divide_or_remainder_llqej
.Llaxis_reader_native_divide_or_remainder_llqef:
    movz x0, #0
.Llaxis_reader_native_divide_or_remainder_llqej:
.Llaxis_reader_native_divide_or_remainder_llqj:
    cbz x0, .Llaxis_reader_native_divide_or_remainder_llf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    bl laxis_reader_division_big
    add sp, sp, #112
    b .Llaxis_reader_native_divide_or_remainder_body_return
.Llaxis_reader_native_divide_or_remainder_llf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_native_add_supported
    add sp, sp, #16
    cbz x0, .Llaxis_reader_native_divide_or_remainder_lleqf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_native_add_supported
    add sp, sp, #16
    b .Llaxis_reader_native_divide_or_remainder_lleqj
.Llaxis_reader_native_divide_or_remainder_lleqf:
    movz x0, #0
.Llaxis_reader_native_divide_or_remainder_lleqj:
    cbz x0, .Llaxis_reader_native_divide_or_remainder_llef
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_divide_or_remainder_lletlqf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_divide_or_remainder_lletlqj
.Llaxis_reader_native_divide_or_remainder_lletlqf:
    movz x0, #0
.Llaxis_reader_native_divide_or_remainder_lletlqj:
    cbz x0, .Llaxis_reader_native_divide_or_remainder_lletlf
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_divide_or_remainder_lletltf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_numeric_condition
    add sp, sp, #32
    b .Llaxis_reader_native_divide_or_remainder_body_return
.Llaxis_reader_native_divide_or_remainder_lletltf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_native_divide_or_remainder_lletltecbaf
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    sdiv x10, x9, x0
    msub x0, x10, x0, x9
    b .Llaxis_reader_native_divide_or_remainder_lletltecbaj
.Llaxis_reader_native_divide_or_remainder_lletltecbaf:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    sdiv x0, x9, x0
.Llaxis_reader_native_divide_or_remainder_lletltecbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_box_i64
    add sp, sp, #32
    b .Llaxis_reader_native_divide_or_remainder_body_return
.Llaxis_reader_native_divide_or_remainder_lletlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_native_div_real
    add sp, sp, #96
    b .Llaxis_reader_native_divide_or_remainder_body_return
.Llaxis_reader_native_divide_or_remainder_llef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_divide_or_remainder_body_return
.Llaxis_reader_native_divide_or_remainder_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_divide_or_remainder, .-laxis_reader_native_divide_or_remainder
.p2align 2
.global laxis_reader_native_value_divide
.type laxis_reader_native_value_divide,%function
laxis_reader_native_value_divide:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_value_divide_body:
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_divide_or_remainder
    add sp, sp, #64
    b .Llaxis_reader_native_value_divide_body_return
.Llaxis_reader_native_value_divide_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_value_divide, .-laxis_reader_native_value_divide
.p2align 2
.global laxis_reader_native_value_remainder
.type laxis_reader_native_value_remainder,%function
laxis_reader_native_value_remainder:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_value_remainder_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_native_divide_or_remainder
    add sp, sp, #64
    b .Llaxis_reader_native_value_remainder_body_return
.Llaxis_reader_native_value_remainder_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_value_remainder, .-laxis_reader_native_value_remainder
.p2align 2
.global laxis_reader_native_pred_number
.type laxis_reader_native_pred_number,%function
laxis_reader_native_pred_number:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_pred_number_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_pred_number_lcbaf
    movz x0, #1
    b .Llaxis_reader_native_pred_number_lcbaj
.Llaxis_reader_native_pred_number_lcbaf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_native_add_supported
    add sp, sp, #16
.Llaxis_reader_native_pred_number_lcbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_pred_number_body_return
.Llaxis_reader_native_pred_number_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_pred_number, .-laxis_reader_native_pred_number
.p2align 2
.global laxis_reader_native_pred_integer
.type laxis_reader_native_pred_integer,%function
laxis_reader_native_pred_integer:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_pred_integer_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_pred_integer_body_return
.Llaxis_reader_native_pred_integer_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_pred_integer, .-laxis_reader_native_pred_integer
.p2align 2
.global laxis_reader_native_pred_float
.type laxis_reader_native_pred_float,%function
laxis_reader_native_pred_float:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_pred_float_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_pred_float_body_return
.Llaxis_reader_native_pred_float_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_pred_float, .-laxis_reader_native_pred_float
.p2align 2
.global laxis_reader_native_pred_bigint
.type laxis_reader_native_pred_bigint,%function
laxis_reader_native_pred_bigint:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_pred_bigint_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_pred_bigint_body_return
.Llaxis_reader_native_pred_bigint_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_pred_bigint, .-laxis_reader_native_pred_bigint
.p2align 2
.global laxis_reader_native_pred_boolean
.type laxis_reader_native_pred_boolean,%function
laxis_reader_native_pred_boolean:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_pred_boolean_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_pred_boolean_body_return
.Llaxis_reader_native_pred_boolean_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_pred_boolean, .-laxis_reader_native_pred_boolean
.p2align 2
.global laxis_reader_native_pred_string
.type laxis_reader_native_pred_string,%function
laxis_reader_native_pred_string:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_pred_string_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_pred_string_body_return
.Llaxis_reader_native_pred_string_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_pred_string, .-laxis_reader_native_pred_string
.p2align 2
.global laxis_reader_native_proper_list
.type laxis_reader_native_proper_list,%function
laxis_reader_native_proper_list:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_native_proper_list_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_proper_list_f
    movz x0, #1
    b .Llaxis_reader_native_proper_list_body_return
.Llaxis_reader_native_proper_list_f:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_native_proper_list_eqf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_native_proper_list_eqj
.Llaxis_reader_native_proper_list_eqf:
    movz x0, #0
.Llaxis_reader_native_proper_list_eqj:
    cbz x0, .Llaxis_reader_native_proper_list_ef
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
    bl laxis_arena_cdr
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_native_proper_list_body
.Llaxis_reader_native_proper_list_ef:
    movz x0, #0
    b .Llaxis_reader_native_proper_list_body_return
.Llaxis_reader_native_proper_list_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_proper_list, .-laxis_reader_native_proper_list
.p2align 2
.global laxis_reader_native_pred_list
.type laxis_reader_native_pred_list,%function
laxis_reader_native_pred_list:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_pred_list_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8192
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_proper_list
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_startup_bool
    add sp, sp, #32
    b .Llaxis_reader_native_pred_list_body_return
.Llaxis_reader_native_pred_list_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_pred_list, .-laxis_reader_native_pred_list
.p2align 2
.global laxis_reader_bigint_decimal_step
.type laxis_reader_bigint_decimal_step,%function
laxis_reader_bigint_decimal_step:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_bigint_decimal_step_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bigint_decimal_step_f
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bigint_decimal_step_tf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_bigint_decimal_step_body_return
.Llaxis_reader_bigint_decimal_step_tf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_bigint_store
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_bigint_decimal_step_body_return
.Llaxis_reader_bigint_decimal_step_f:
    movz x0, #10
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_load
    add sp, sp, #32
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #255
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_bigint_store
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
    sub x9, x29, #80
    ldr x0, [x9]
    lsr x0, x0, #8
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
    b .Llaxis_reader_bigint_decimal_step_body
.Llaxis_reader_bigint_decimal_step_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bigint_decimal_step, .-laxis_reader_bigint_decimal_step
.p2align 2
.global laxis_reader_bigint_decimal_digits
.type laxis_reader_bigint_decimal_digits,%function
laxis_reader_bigint_decimal_digits:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_bigint_decimal_digits_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bigint_decimal_digits_f
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_bigint_decimal_digits_body_return
.Llaxis_reader_bigint_decimal_digits_f:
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
    bl laxis_native_text_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #47
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bigint_decimal_digits_elqf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #58
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_bigint_decimal_digits_elqj
.Llaxis_reader_bigint_decimal_digits_elqf:
    movz x0, #0
.Llaxis_reader_bigint_decimal_digits_elqj:
    cbz x0, .Llaxis_reader_bigint_decimal_digits_elf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #48
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_bigint_decimal_step
    add sp, sp, #64
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    sub sp, x29, #96
    b .Llaxis_reader_bigint_decimal_digits_body
.Llaxis_reader_bigint_decimal_digits_elf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bigint_decimal_digits_body_return
.Llaxis_reader_bigint_decimal_digits_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bigint_decimal_digits, .-laxis_reader_bigint_decimal_digits
.p2align 2
.global laxis_reader_bigint_from_decimal
.type laxis_reader_bigint_from_decimal,%function
laxis_reader_bigint_from_decimal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_bigint_from_decimal_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_text_size
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bigint_from_decimal_lqf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4097
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_bigint_from_decimal_lqj
.Llaxis_reader_bigint_from_decimal_lqf:
    movz x0, #0
.Llaxis_reader_bigint_from_decimal_lqj:
    cbz x0, .Llaxis_reader_bigint_from_decimal_lf
    sub x9, x29, #32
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
    bl laxis_native_text_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #45
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bigint_from_decimal_ltlvqf
    movz x0, #1
    b .Llaxis_reader_bigint_from_decimal_ltlvqj
.Llaxis_reader_bigint_from_decimal_ltlvqf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #43
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_bigint_from_decimal_ltlvqj:
    cbz x0, .Llaxis_reader_bigint_from_decimal_ltlvf
    movz x0, #1
    b .Llaxis_reader_bigint_from_decimal_ltlvj
.Llaxis_reader_bigint_from_decimal_ltlvf:
    movz x0, #0
.Llaxis_reader_bigint_from_decimal_ltlvj:
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bigint_from_decimal_ltllf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bigint_from_decimal_body_return
.Llaxis_reader_bigint_from_decimal_ltllf:
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #5
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #11
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #12
    ldr x9, [sp], #16
    sdiv x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_bigint_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bigint_from_decimal_ltllellf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bigint_from_decimal_body_return
.Llaxis_reader_bigint_from_decimal_ltllellf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_bigint_decimal_digits
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bigint_from_decimal_ltllellelcbaf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_bigint_from_decimal_ltllellelcbaj
.Llaxis_reader_bigint_from_decimal_ltllellelcbaf:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_bigint_store
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #45
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_bigint_from_decimal_ltllellelcbaelvf
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_product_negate
    add sp, sp, #64
    b .Llaxis_reader_bigint_from_decimal_ltllellelcbaelvj
.Llaxis_reader_bigint_from_decimal_ltllellelcbaelvf:
    movz x0, #0
.Llaxis_reader_bigint_from_decimal_ltllellelcbaelvj:
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_big_normal_width
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_box_bigint
    add sp, sp, #48
    add sp, sp, #16
    add sp, sp, #32
.Llaxis_reader_bigint_from_decimal_ltllellelcbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_release
    add sp, sp, #32
    b .Llaxis_reader_bigint_from_decimal_body_return
.Llaxis_reader_bigint_from_decimal_lf:
    movz x0, #4096
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_bigint_from_decimal_lef
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bigint_from_decimal_body_return
.Llaxis_reader_bigint_from_decimal_lef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_bigint_from_decimal_body_return
.Llaxis_reader_bigint_from_decimal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_bigint_from_decimal, .-laxis_reader_bigint_from_decimal
.p2align 2
.global laxis_reader_native_bigint
.type laxis_reader_native_bigint,%function
laxis_reader_native_bigint:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_native_bigint_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_bigint_llf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_native_bigint_body_return
.Llaxis_reader_native_bigint_llf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_bigint_llef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_bigint_from_decimal
    add sp, sp, #48
    b .Llaxis_reader_native_bigint_body_return
.Llaxis_reader_native_bigint_llef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_bigint_lleef
    movz x0, #8
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_bigint_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_native_bigint_lleetlf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_bigint_body_return
.Llaxis_reader_native_bigint_lleetlf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #8
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #112]
    ldr x1, [sp, #96]
    ldr x2, [sp, #80]
    ldr x3, [sp, #64]
    ldr x4, [sp, #48]
    ldr x5, [sp, #32]
    ldr x6, [sp, #16]
    ldr x7, [sp, #0]
    bl laxis_reader_product_magnitude
    add sp, sp, #128
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_native_big_normal_width
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_box_bigint
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_bigint_release
    add sp, sp, #32
    b .Llaxis_reader_native_bigint_body_return
.Llaxis_reader_native_bigint_lleef:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_native_bigint_body_return
.Llaxis_reader_native_bigint_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_native_bigint, .-laxis_reader_native_bigint
.section .note.GNU-stack,"",%progbits

.text
.p2align 2
.global laxis_reader_dictionary_storage_address
.type laxis_reader_dictionary_storage_address,%function
laxis_reader_dictionary_storage_address:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_dictionary_storage_address_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_dictionary_storage_address_body_return
.Llaxis_reader_dictionary_storage_address_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_storage_address, .-laxis_reader_dictionary_storage_address
.p2align 2
.global laxis_reader_dictionary_storage_buffer
.type laxis_reader_dictionary_storage_buffer,%function
laxis_reader_dictionary_storage_buffer:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_dictionary_storage_buffer_body:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_storage_buffer_qf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8193
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_dictionary_storage_buffer_qj
.Llaxis_reader_dictionary_storage_buffer_qf:
    movz x0, #0
.Llaxis_reader_dictionary_storage_buffer_qj:
    cbz x0, .Llaxis_reader_dictionary_storage_buffer_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl calloc
    add sp, sp, #32
    b .Llaxis_reader_dictionary_storage_buffer_body_return
.Llaxis_reader_dictionary_storage_buffer_f:
    movz x0, #0
    b .Llaxis_reader_dictionary_storage_buffer_body_return
.Llaxis_reader_dictionary_storage_buffer_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_storage_buffer, .-laxis_reader_dictionary_storage_buffer
.p2align 2
.global laxis_reader_dictionary_storage_store
.type laxis_reader_dictionary_storage_store,%function
laxis_reader_dictionary_storage_store:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_dictionary_storage_store_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_dictionary_storage_address
    add sp, sp, #32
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
    bl laxis_dictionary_storage_stp
    add sp, sp, #48
    b .Llaxis_reader_dictionary_storage_store_body_return
.Llaxis_reader_dictionary_storage_store_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_storage_store, .-laxis_reader_dictionary_storage_store
.p2align 2
.global laxis_reader_dictionary_storage_scratch_key
.type laxis_reader_dictionary_storage_scratch_key,%function
laxis_reader_dictionary_storage_scratch_key:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_dictionary_storage_scratch_key_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_dictionary_storage_address
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_dictionary_storage_ldr
    add sp, sp, #16
    b .Llaxis_reader_dictionary_storage_scratch_key_body_return
.Llaxis_reader_dictionary_storage_scratch_key_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_storage_scratch_key, .-laxis_reader_dictionary_storage_scratch_key
.p2align 2
.global laxis_reader_dictionary_storage_finish
.type laxis_reader_dictionary_storage_finish,%function
laxis_reader_dictionary_storage_finish:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_dictionary_storage_finish_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_storage_finish_vf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_storage_finish_vj
.Llaxis_reader_dictionary_storage_finish_vf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_arena_dictionary_allocate
    add sp, sp, #48
.Llaxis_reader_dictionary_storage_finish_vj:
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl free
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_storage_finish_llf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_dictionary_storage_finish_body_return
.Llaxis_reader_dictionary_storage_finish_llf:
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_storage_finish_body_return
.Llaxis_reader_dictionary_storage_finish_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_storage_finish, .-laxis_reader_dictionary_storage_finish
.p2align 2
.global laxis_reader_dictionary_storage_capacity
.type laxis_reader_dictionary_storage_capacity,%function
laxis_reader_dictionary_storage_capacity:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_dictionary_storage_capacity_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_storage_capacity_qf
    movz x0, #0
    b .Llaxis_reader_dictionary_storage_capacity_qj
.Llaxis_reader_dictionary_storage_capacity_qf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_storage_capacity_qef
    movz x0, #0
    b .Llaxis_reader_dictionary_storage_capacity_qej
.Llaxis_reader_dictionary_storage_capacity_qef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #15
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_dictionary_storage_capacity_qej:
.Llaxis_reader_dictionary_storage_capacity_qj:
    cbz x0, .Llaxis_reader_dictionary_storage_capacity_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    sdiv x0, x9, x0
    b .Llaxis_reader_dictionary_storage_capacity_body_return
.Llaxis_reader_dictionary_storage_capacity_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_dictionary_storage_capacity_body_return
.Llaxis_reader_dictionary_storage_capacity_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_storage_capacity, .-laxis_reader_dictionary_storage_capacity
.p2align 2
.global laxis_reader_dictionary_storage_read
.type laxis_reader_dictionary_storage_read,%function
laxis_reader_dictionary_storage_read:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_dictionary_storage_read_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_storage_read_qf
    movz x0, #0
    b .Llaxis_reader_dictionary_storage_read_qj
.Llaxis_reader_dictionary_storage_read_qf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_dictionary_storage_read_qef
    movz x0, #0
    b .Llaxis_reader_dictionary_storage_read_qej
.Llaxis_reader_dictionary_storage_read_qef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    sdiv x0, x9, x0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_dictionary_storage_read_qej:
.Llaxis_reader_dictionary_storage_read_qj:
    cbz x0, .Llaxis_reader_dictionary_storage_read_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_dictionary_storage_address
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_dictionary_storage_read_tlcaf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_dictionary_storage_read_tlcaj
.Llaxis_reader_dictionary_storage_read_tlcaf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    add x0, x9, x0
.Llaxis_reader_dictionary_storage_read_tlcaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_dictionary_storage_ldr
    add sp, sp, #16
    b .Llaxis_reader_dictionary_storage_read_body_return
.Llaxis_reader_dictionary_storage_read_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_dictionary_storage_read_body_return
.Llaxis_reader_dictionary_storage_read_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_dictionary_storage_read, .-laxis_reader_dictionary_storage_read
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.hidden laxis_dictionary_storage_stp
laxis_dictionary_storage_stp:
    stp x1, x2, [x0]
    mov x0, xzr
    ret
.hidden laxis_dictionary_storage_ldr
laxis_dictionary_storage_ldr:
    ldr x0, [x0]
    ret
.global laxis_native_dictionary_buffer
.hidden laxis_native_dictionary_buffer
.set laxis_native_dictionary_buffer,laxis_reader_dictionary_storage_buffer
.hidden laxis_reader_dictionary_storage_buffer
.global laxis_native_dictionary_store
.hidden laxis_native_dictionary_store
.set laxis_native_dictionary_store,laxis_reader_dictionary_storage_store
.hidden laxis_reader_dictionary_storage_store
.global laxis_native_dictionary_scratch_key
.hidden laxis_native_dictionary_scratch_key
.set laxis_native_dictionary_scratch_key,laxis_reader_dictionary_storage_scratch_key
.hidden laxis_reader_dictionary_storage_scratch_key
.global laxis_native_dictionary_finish
.hidden laxis_native_dictionary_finish
.set laxis_native_dictionary_finish,laxis_reader_dictionary_storage_finish
.hidden laxis_reader_dictionary_storage_finish
.hidden laxis_reader_dictionary_storage_address
.hidden laxis_reader_dictionary_storage_capacity
.hidden laxis_reader_dictionary_storage_read
.global laxis_native_dictionary_capacity
.hidden laxis_native_dictionary_capacity
.type laxis_native_dictionary_capacity,%function
laxis_native_dictionary_capacity:
    str x30, [sp, #-16]!
    bl laxis_arena_dictionary_view
    ldr x30, [sp], #16
    b laxis_reader_dictionary_storage_capacity
.size laxis_native_dictionary_capacity,.-laxis_native_dictionary_capacity
.global laxis_native_dictionary_read
.hidden laxis_native_dictionary_read
.type laxis_native_dictionary_read,%function
laxis_native_dictionary_read:
    str x30, [sp, #-32]!
    stp x2, x3, [sp, #16]
    bl laxis_arena_dictionary_view
    ldp x2, x3, [sp, #16]
    ldr x30, [sp], #32
    b laxis_reader_dictionary_storage_read
.size laxis_native_dictionary_read,.-laxis_native_dictionary_read

.text
.p2align 2
.global laxis_reader_text_storage_equal
.type laxis_reader_text_storage_equal,%function
laxis_reader_text_storage_equal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_text_storage_equal_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_storage_equal_qf
    movz x0, #0
    b .Llaxis_reader_text_storage_equal_qj
.Llaxis_reader_text_storage_equal_qf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_storage_equal_qef
    movz x0, #0
    b .Llaxis_reader_text_storage_equal_qej
.Llaxis_reader_text_storage_equal_qef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_text_storage_equal_qej:
.Llaxis_reader_text_storage_equal_qj:
    cbz x0, .Llaxis_reader_text_storage_equal_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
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
    b .Llaxis_reader_text_storage_equal_body_return
.Llaxis_reader_text_storage_equal_f:
    movz x0, #0
    b .Llaxis_reader_text_storage_equal_body_return
.Llaxis_reader_text_storage_equal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_storage_equal, .-laxis_reader_text_storage_equal
.p2align 2
.global laxis_reader_text_storage_search
.type laxis_reader_text_storage_search,%function
laxis_reader_text_storage_search:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_text_storage_search_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_storage_search_f
    movz x0, #1
    b .Llaxis_reader_text_storage_search_body_return
.Llaxis_reader_text_storage_search_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_text_storage_search_ef
    movz x0, #0
    b .Llaxis_reader_text_storage_search_body_return
.Llaxis_reader_text_storage_search_ef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_storage_search_eef
    sub x9, x29, #16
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
    b .Llaxis_reader_text_storage_search_body_return
.Llaxis_reader_text_storage_search_eef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_storage_search_eeef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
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
    b .Llaxis_reader_text_storage_search_body_return
.Llaxis_reader_text_storage_search_eeef:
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
    bl memmem
    add sp, sp, #64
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
    b .Llaxis_reader_text_storage_search_body_return
.Llaxis_reader_text_storage_search_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_storage_search, .-laxis_reader_text_storage_search
.p2align 2
.global laxis_reader_text_storage_find
.type laxis_reader_text_storage_find,%function
laxis_reader_text_storage_find:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_text_storage_find_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_storage_find_f
    movz x0, #0
    b .Llaxis_reader_text_storage_find_body_return
.Llaxis_reader_text_storage_find_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_text_storage_find_ef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_text_storage_find_body_return
.Llaxis_reader_text_storage_find_ef:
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
    bl memmem
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_storage_find_eelf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_text_storage_find_body_return
.Llaxis_reader_text_storage_find_eelf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_text_storage_find_body_return
.Llaxis_reader_text_storage_find_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_storage_find, .-laxis_reader_text_storage_find
.p2align 2
.global laxis_reader_text_storage_size
.type laxis_reader_text_storage_size,%function
laxis_reader_text_storage_size:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_text_storage_size_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_storage_size_f
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_text_storage_size_body_return
.Llaxis_reader_text_storage_size_f:
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_text_storage_size_body_return
.Llaxis_reader_text_storage_size_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_storage_size, .-laxis_reader_text_storage_size
.p2align 2
.global laxis_reader_text_storage_next_lf
.type laxis_reader_text_storage_next_lf,%function
laxis_reader_text_storage_next_lf:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_text_storage_next_lf_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_storage_next_lf_qf
    movz x0, #0
    b .Llaxis_reader_text_storage_next_lf_qj
.Llaxis_reader_text_storage_next_lf_qf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_text_storage_next_lf_qef
    movz x0, #0
    b .Llaxis_reader_text_storage_next_lf_qej
.Llaxis_reader_text_storage_next_lf_qef:
    sub x9, x29, #32
    ldr x0, [x9]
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
.Llaxis_reader_text_storage_next_lf_qej:
.Llaxis_reader_text_storage_next_lf_qj:
    cbz x0, .Llaxis_reader_text_storage_next_lf_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #10
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl memchr
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_storage_next_lf_tlf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_text_storage_next_lf_body_return
.Llaxis_reader_text_storage_next_lf_tlf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_text_storage_next_lf_body_return
.Llaxis_reader_text_storage_next_lf_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_text_storage_next_lf_body_return
.Llaxis_reader_text_storage_next_lf_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_storage_next_lf, .-laxis_reader_text_storage_next_lf
.p2align 2
.global laxis_reader_text_storage_byte
.type laxis_reader_text_storage_byte,%function
laxis_reader_text_storage_byte:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_text_storage_byte_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_storage_byte_qf
    movz x0, #0
    b .Llaxis_reader_text_storage_byte_qj
.Llaxis_reader_text_storage_byte_qf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_text_storage_byte_qef
    movz x0, #0
    b .Llaxis_reader_text_storage_byte_qej
.Llaxis_reader_text_storage_byte_qef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_text_storage_byte_qej:
.Llaxis_reader_text_storage_byte_qj:
    cbz x0, .Llaxis_reader_text_storage_byte_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_text_storage_ldrb
    add sp, sp, #16
    b .Llaxis_reader_text_storage_byte_body_return
.Llaxis_reader_text_storage_byte_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_text_storage_byte_body_return
.Llaxis_reader_text_storage_byte_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_storage_byte, .-laxis_reader_text_storage_byte
.p2align 2
.global laxis_reader_text_storage_copy_slice
.type laxis_reader_text_storage_copy_slice,%function
laxis_reader_text_storage_copy_slice:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_text_storage_copy_slice_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_storage_copy_slice_qf
    movz x0, #0
    b .Llaxis_reader_text_storage_copy_slice_qj
.Llaxis_reader_text_storage_copy_slice_qf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_text_storage_copy_slice_qef
    movz x0, #0
    b .Llaxis_reader_text_storage_copy_slice_qej
.Llaxis_reader_text_storage_copy_slice_qef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_text_storage_copy_slice_qeef
    movz x0, #0
    b .Llaxis_reader_text_storage_copy_slice_qeej
.Llaxis_reader_text_storage_copy_slice_qeef:
    sub x9, x29, #32
    ldr x0, [x9]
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
.Llaxis_reader_text_storage_copy_slice_qeej:
.Llaxis_reader_text_storage_copy_slice_qej:
.Llaxis_reader_text_storage_copy_slice_qj:
    cbz x0, .Llaxis_reader_text_storage_copy_slice_f
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_arena_text
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_text_storage_copy_slice_tlf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_text_storage_copy_slice_body_return
.Llaxis_reader_text_storage_copy_slice_tlf:
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_text_storage_copy_slice_body_return
.Llaxis_reader_text_storage_copy_slice_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_text_storage_copy_slice_body_return
.Llaxis_reader_text_storage_copy_slice_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_storage_copy_slice, .-laxis_reader_text_storage_copy_slice
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.hidden laxis_text_storage_ldrb
laxis_text_storage_ldrb:
    ldrb w0, [x0]
    ret
.p2align 2
.global laxis_native_text_equal
.hidden laxis_native_text_equal
.type laxis_native_text_equal,%function
laxis_native_text_equal:
    stp x29, x30, [sp, #-64]!
    mov x29, sp
    stp x0, x2, [sp, #16]
    str x3, [sp, #32]
    bl laxis_arena_text_view
    stp x0, x1, [sp, #48]
    ldp x0, x1, [sp, #16]
    bl laxis_arena_text_view
    mov x2, x0
    mov x3, x1
    ldp x0, x1, [sp, #48]
    ldr x4, [sp, #32]
    ldp x29, x30, [sp], #64
    b laxis_reader_text_storage_equal
.size laxis_native_text_equal,.-laxis_native_text_equal
.hidden laxis_reader_text_storage_equal
.p2align 2
.global laxis_native_text_search
.hidden laxis_native_text_search
.type laxis_native_text_search,%function
laxis_native_text_search:
    stp x29, x30, [sp, #-64]!
    mov x29, sp
    stp x0, x2, [sp, #16]
    str x3, [sp, #32]
    bl laxis_arena_text_view
    stp x0, x1, [sp, #48]
    ldp x0, x1, [sp, #16]
    bl laxis_arena_text_view
    mov x2, x0
    mov x3, x1
    ldp x0, x1, [sp, #48]
    ldr x4, [sp, #32]
    ldp x29, x30, [sp], #64
    b laxis_reader_text_storage_search
.size laxis_native_text_search,.-laxis_native_text_search
.hidden laxis_reader_text_storage_search
.p2align 2
.global laxis_native_text_find
.hidden laxis_native_text_find
.type laxis_native_text_find,%function
laxis_native_text_find:
    stp x29, x30, [sp, #-64]!
    mov x29, sp
    stp x0, x2, [sp, #16]
    str x3, [sp, #32]
    bl laxis_arena_text_view
    stp x0, x1, [sp, #48]
    ldp x0, x1, [sp, #16]
    bl laxis_arena_text_view
    mov x2, x0
    mov x3, x1
    ldp x0, x1, [sp, #48]
    ldr x4, [sp, #32]
    ldp x29, x30, [sp], #64
    b laxis_reader_text_storage_find
.size laxis_native_text_find,.-laxis_native_text_find
.hidden laxis_reader_text_storage_find
.p2align 2
.global laxis_native_text_size
.hidden laxis_native_text_size
.type laxis_native_text_size,%function
laxis_native_text_size:
    stp x2, x30, [sp, #-16]!
    bl laxis_arena_text_view
    ldp x2, x30, [sp], #16
    b laxis_reader_text_storage_size
.size laxis_native_text_size,.-laxis_native_text_size
.hidden laxis_reader_text_storage_size
.p2align 2
.global laxis_native_text_next_lf
.hidden laxis_native_text_next_lf
.type laxis_native_text_next_lf,%function
laxis_native_text_next_lf:
    stp x2, x30, [sp, #-16]!
    bl laxis_arena_text_view
    ldp x2, x30, [sp], #16
    b laxis_reader_text_storage_next_lf
.size laxis_native_text_next_lf,.-laxis_native_text_next_lf
.hidden laxis_reader_text_storage_next_lf
.p2align 2
.global laxis_native_text_byte
.hidden laxis_native_text_byte
.type laxis_native_text_byte,%function
laxis_native_text_byte:
    stp x2, x30, [sp, #-16]!
    bl laxis_arena_text_view
    ldp x2, x30, [sp], #16
    b laxis_reader_text_storage_byte
.size laxis_native_text_byte,.-laxis_native_text_byte
.hidden laxis_reader_text_storage_byte
.p2align 2
.global laxis_native_text_copy_slice
.hidden laxis_native_text_copy_slice
.type laxis_native_text_copy_slice,%function
laxis_native_text_copy_slice:
    stp x29, x30, [sp, #-48]!
    mov x29, sp
    stp x2, x3, [sp, #16]
    ldr x0, [x0]
    str x0, [sp, #32]
    bl laxis_arena_text_view
    ldp x2, x3, [sp, #16]
    ldr x4, [sp, #32]
    ldp x29, x30, [sp], #48
    b laxis_reader_text_storage_copy_slice
.size laxis_native_text_copy_slice,.-laxis_native_text_copy_slice
.hidden laxis_reader_text_storage_copy_slice

.text
.p2align 2
.global laxis_reader_gensym_storage_decimal
.type laxis_reader_gensym_storage_decimal,%function
laxis_reader_gensym_storage_decimal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_gensym_storage_decimal_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    sdiv x10, x9, x0
    msub x0, x10, x0, x9
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    sdiv x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_gensym_storage_decimal_lvcbarf
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_gensym_storage_decimal_lvcbarj
.Llaxis_reader_gensym_storage_decimal_lvcbarf:
    sub x9, x29, #48
    ldr x0, [x9]
.Llaxis_reader_gensym_storage_decimal_lvcbarj:
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_gensym_strb
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_gensym_storage_decimal_llf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_gensym_storage_decimal_body_return
.Llaxis_reader_gensym_storage_decimal_llf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    sub sp, x29, #32
    b .Llaxis_reader_gensym_storage_decimal_body
.Llaxis_reader_gensym_storage_decimal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_gensym_storage_decimal, .-laxis_reader_gensym_storage_decimal
.p2align 2
.global laxis_reader_gensym_storage_signed
.type laxis_reader_gensym_storage_signed,%function
laxis_reader_gensym_storage_signed:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_gensym_storage_signed_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_gensym_storage_decimal
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_gensym_storage_signed_lf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #45
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_gensym_strb
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_gensym_storage_signed_body_return
.Llaxis_reader_gensym_storage_signed_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_gensym_storage_signed_body_return
.Llaxis_reader_gensym_storage_signed_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_gensym_storage_signed, .-laxis_reader_gensym_storage_signed
.p2align 2
.global laxis_reader_gensym_storage_box
.type laxis_reader_gensym_storage_box,%function
laxis_reader_gensym_storage_box:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_gensym_storage_box_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_gensym_storage_signed
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #11
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_gensym_write_prefix
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_gensym_owner_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_arena_generated_symbol
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_gensym_storage_box_llllf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_gensym_storage_box_body_return
.Llaxis_reader_gensym_storage_box_llllf:
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_gensym_storage_box_body_return
.Llaxis_reader_gensym_storage_box_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_gensym_storage_box, .-laxis_reader_gensym_storage_box
.p2align 2
.global laxis_reader_gensym_storage_hygiene_prefix
.type laxis_reader_gensym_storage_hygiene_prefix,%function
laxis_reader_gensym_storage_hygiene_prefix:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_gensym_storage_hygiene_prefix_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_gensym_storage_hygiene_prefix_qf
    movz x0, #0
    b .Llaxis_reader_gensym_storage_hygiene_prefix_qj
.Llaxis_reader_gensym_storage_hygiene_prefix_qf:
    movz x0, #8
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_gensym_storage_hygiene_prefix_qj:
    cbz x0, .Llaxis_reader_gensym_storage_hygiene_prefix_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    bl laxis_gensym_hygiene_bytes
    str x0, [sp, #-16]!
    movz x0, #9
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
    b .Llaxis_reader_gensym_storage_hygiene_prefix_body_return
.Llaxis_reader_gensym_storage_hygiene_prefix_f:
    movz x0, #0
    b .Llaxis_reader_gensym_storage_hygiene_prefix_body_return
.Llaxis_reader_gensym_storage_hygiene_prefix_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_gensym_storage_hygiene_prefix, .-laxis_reader_gensym_storage_hygiene_prefix
.p2align 2
.global laxis_reader_gensym_storage_invoke
.type laxis_reader_gensym_storage_invoke,%function
laxis_reader_gensym_storage_invoke:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_gensym_storage_invoke_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_gensym_storage_invoke_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_native_gensym
    add sp, sp, #16
    b .Llaxis_reader_gensym_storage_invoke_body_return
.Llaxis_reader_gensym_storage_invoke_f:
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_gensym_storage_invoke_body_return
.Llaxis_reader_gensym_storage_invoke_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_gensym_storage_invoke, .-laxis_reader_gensym_storage_invoke
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.global laxis_native_gensym_serial
.hidden laxis_native_gensym_serial
.type laxis_native_gensym_serial,%function
laxis_native_gensym_serial:
    ldr x0, [x0, #18472]
    ret
.size laxis_native_gensym_serial,.-laxis_native_gensym_serial
.p2align 2
.global laxis_native_gensym_store
.hidden laxis_native_gensym_store
.type laxis_native_gensym_store,%function
laxis_native_gensym_store:
    str x1, [x0, #18472]
    mov x0, x1
    ret
.size laxis_native_gensym_store,.-laxis_native_gensym_store
.p2align 2
.global laxis_native_gensym_box
.hidden laxis_native_gensym_box
.type laxis_native_gensym_box,%function
laxis_native_gensym_box:
    str x30, [sp, #-48]!
    add x2, sp, #48
    bl laxis_reader_gensym_storage_box
    ldr x30, [sp], #48
    ret
.size laxis_native_gensym_box,.-laxis_native_gensym_box
.p2align 2
.global laxis_native_symbol_hygiene_prefix
.hidden laxis_native_symbol_hygiene_prefix
.type laxis_native_symbol_hygiene_prefix,%function
laxis_native_symbol_hygiene_prefix:
    str x30, [sp, #-16]!
    bl laxis_arena_symbol_view
    ldr x30, [sp], #16
    b laxis_reader_gensym_storage_hygiene_prefix
.size laxis_native_symbol_hygiene_prefix,.-laxis_native_symbol_hygiene_prefix
.global laxis_native_primitive_gensym
.hidden laxis_native_primitive_gensym
.set laxis_native_primitive_gensym,laxis_reader_gensym_storage_invoke
.hidden laxis_reader_gensym_storage_box
.hidden laxis_reader_gensym_storage_decimal
.hidden laxis_reader_gensym_storage_signed
.hidden laxis_reader_gensym_storage_hygiene_prefix
.hidden laxis_reader_gensym_storage_invoke
.p2align 2
.hidden laxis_gensym_strb
laxis_gensym_strb:
    strb w1, [x0]
    ret
.hidden laxis_gensym_owner_arena
laxis_gensym_owner_arena:
    ldr x0, [x0]
    ret
.hidden laxis_gensym_hygiene_bytes
laxis_gensym_hygiene_bytes:
    adr x0, .Lgensym_hygiene
    ret
.hidden laxis_gensym_write_prefix
laxis_gensym_write_prefix:
    adr x1, .Lgensym_prefix
    mov x2, #11
    b memcpy
.Lgensym_hygiene:
    .ascii "%hygiene-"
.Lgensym_prefix:
    .ascii "%generated-"

.text
.p2align 2
.global laxis_reader_condition_storage_current
.type laxis_reader_condition_storage_current,%function
laxis_reader_condition_storage_current:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_condition_storage_current_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #18464
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_condition_load
    add sp, sp, #16
    b .Llaxis_reader_condition_storage_current_body_return
.Llaxis_reader_condition_storage_current_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_condition_storage_current, .-laxis_reader_condition_storage_current
.p2align 2
.global laxis_reader_condition_storage_previous
.type laxis_reader_condition_storage_previous,%function
laxis_reader_condition_storage_previous:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_condition_storage_previous_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_condition_load
    add sp, sp, #16
    b .Llaxis_reader_condition_storage_previous_body_return
.Llaxis_reader_condition_storage_previous_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_condition_storage_previous, .-laxis_reader_condition_storage_previous
.p2align 2
.global laxis_reader_condition_storage_bindings
.type laxis_reader_condition_storage_bindings,%function
laxis_reader_condition_storage_bindings:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_condition_storage_bindings_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_condition_load
    add sp, sp, #16
    b .Llaxis_reader_condition_storage_bindings_body_return
.Llaxis_reader_condition_storage_bindings_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_condition_storage_bindings, .-laxis_reader_condition_storage_bindings
.p2align 2
.global laxis_reader_condition_storage_publish
.type laxis_reader_condition_storage_publish,%function
laxis_reader_condition_storage_publish:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_condition_storage_publish_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #18464
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_condition_str
    add sp, sp, #32
    b .Llaxis_reader_condition_storage_publish_body_return
.Llaxis_reader_condition_storage_publish_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_condition_storage_publish, .-laxis_reader_condition_storage_publish
.p2align 2
.global laxis_reader_condition_storage_enter
.type laxis_reader_condition_storage_enter,%function
laxis_reader_condition_storage_enter:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_condition_storage_enter_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_condition_storage_current
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_condition_stp
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_condition_storage_publish
    add sp, sp, #32
    b .Llaxis_reader_condition_storage_enter_body_return
.Llaxis_reader_condition_storage_enter_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_condition_storage_enter, .-laxis_reader_condition_storage_enter
.p2align 2
.global laxis_reader_condition_storage_leave
.type laxis_reader_condition_storage_leave,%function
laxis_reader_condition_storage_leave:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_condition_storage_leave_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_condition_storage_previous
    add sp, sp, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_condition_storage_publish
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_condition_storage_leave_body_return
.Llaxis_reader_condition_storage_leave_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_condition_storage_leave, .-laxis_reader_condition_storage_leave
.p2align 2
.global laxis_reader_condition_storage_colon
.type laxis_reader_condition_storage_colon,%function
laxis_reader_condition_storage_colon:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_condition_storage_colon_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_condition_storage_colon_qf
    movz x0, #0
    b .Llaxis_reader_condition_storage_colon_qj
.Llaxis_reader_condition_storage_colon_qf:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_condition_storage_colon_qj:
    cbz x0, .Llaxis_reader_condition_storage_colon_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_condition_ldrb
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #58
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_condition_storage_colon_body_return
.Llaxis_reader_condition_storage_colon_f:
    movz x0, #0
    b .Llaxis_reader_condition_storage_colon_body_return
.Llaxis_reader_condition_storage_colon_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_condition_storage_colon, .-laxis_reader_condition_storage_colon
.p2align 2
.global laxis_reader_condition_storage_name_class
.type laxis_reader_condition_storage_name_class,%function
laxis_reader_condition_storage_name_class:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_condition_storage_name_class_body:
    movz x0, #12
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_condition_storage_name_class_f
    movz x0, #0
    b .Llaxis_reader_condition_storage_name_class_body_return
.Llaxis_reader_condition_storage_name_class_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_condition_name_size
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_condition_storage_name_class_eqf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_condition_name_bytes
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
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
    b .Llaxis_reader_condition_storage_name_class_eqj
.Llaxis_reader_condition_storage_name_class_eqf:
    movz x0, #0
.Llaxis_reader_condition_storage_name_class_eqj:
    cbz x0, .Llaxis_reader_condition_storage_name_class_ef
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_condition_storage_name_class_body_return
.Llaxis_reader_condition_storage_name_class_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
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
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_condition_storage_name_class_body
.Llaxis_reader_condition_storage_name_class_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_condition_storage_name_class, .-laxis_reader_condition_storage_name_class
.p2align 2
.global laxis_reader_condition_storage_views
.type laxis_reader_condition_storage_views,%function
laxis_reader_condition_storage_views:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_condition_storage_views_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_condition_storage_views_f
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_condition_storage_views_body_return
.Llaxis_reader_condition_storage_views_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_condition_storage_colon
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_condition_storage_colon
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_condition_storage_views_ellqf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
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
    b .Llaxis_reader_condition_storage_views_ellqj
.Llaxis_reader_condition_storage_views_ellqf:
    movz x0, #0
.Llaxis_reader_condition_storage_views_ellqj:
    cbz x0, .Llaxis_reader_condition_storage_views_ellf
    movz x0, #1
    b .Llaxis_reader_condition_storage_views_body_return
.Llaxis_reader_condition_storage_views_ellf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_condition_storage_name_class
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_condition_storage_name_class
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_condition_family_match
    add sp, sp, #48
    b .Llaxis_reader_condition_storage_views_body_return
.Llaxis_reader_condition_storage_views_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_condition_storage_views, .-laxis_reader_condition_storage_views
.p2align 2
.global laxis_reader_condition_storage_match
.type laxis_reader_condition_storage_match,%function
laxis_reader_condition_storage_match:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_condition_storage_match_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_condition_storage_match_qf
    movz x0, #0
    b .Llaxis_reader_condition_storage_match_qj
.Llaxis_reader_condition_storage_match_qf:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_condition_storage_match_qef
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #513
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_condition_storage_match_qej
.Llaxis_reader_condition_storage_match_qef:
    movz x0, #0
.Llaxis_reader_condition_storage_match_qej:
.Llaxis_reader_condition_storage_match_qj:
    cbz x0, .Llaxis_reader_condition_storage_match_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_native_condition_field
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_condition_storage_match_tlf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_condition_storage_match_body_return
.Llaxis_reader_condition_storage_match_tlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_condition_read_actual
    add sp, sp, #64
    b .Llaxis_reader_condition_storage_match_body_return
.Llaxis_reader_condition_storage_match_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_condition_storage_match_body_return
.Llaxis_reader_condition_storage_match_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_condition_storage_match, .-laxis_reader_condition_storage_match
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.hidden laxis_condition_load
laxis_condition_load:
    ldr x0, [x0]
    ret
.hidden laxis_condition_ldrb
laxis_condition_ldrb:
    ldrb w0, [x0]
    ret
.hidden laxis_condition_str
laxis_condition_str:
    str x1, [x0]
    mov x0, xzr
    ret
.hidden laxis_condition_stp
laxis_condition_stp:
    stp x1, x2, [x0]
    mov x0, xzr
    ret
.hidden laxis_condition_name_size
laxis_condition_name_size:
    adr x1, .Lcondition_kinds-4
    add x1, x1, x0, lsl #3
    ldr w0, [x1]
    ret
.hidden laxis_condition_name_bytes
laxis_condition_name_bytes:
    adr x1, .Lcondition_kinds-8
    add x2, x1, x0, lsl #3
    ldrsw x2, [x2]
    add x1, x1, #8
    add x0, x1, x2
    ret
.hidden laxis_condition_read_actual
laxis_condition_read_actual:
    str x30, [sp, #-32]!
    stp x1, x2, [sp, #16]
    ldr x0, [x0]
    mov x1, x3
    bl laxis_arena_symbol_view
    mov x2, x0
    mov x3, x1
    ldp x0, x1, [sp, #16]
    ldr x30, [sp], #32
    b laxis_reader_condition_storage_views
.global laxis_native_handler_matches
.hidden laxis_native_handler_matches
.type laxis_native_handler_matches,%function
laxis_native_handler_matches:
    str x30, [sp, #-32]!
    stp x0, x2, [sp, #16]
    ldr x0, [x0]
    bl laxis_arena_symbol_view
    mov x2, x1
    mov x1, x0
    ldr x0, [sp, #16]
    ldr x3, [sp, #24]
    ldr x30, [sp], #32
    b laxis_reader_condition_storage_match
.size laxis_native_handler_matches,.-laxis_native_handler_matches
.global laxis_native_handlers_current
.hidden laxis_native_handlers_current
.set laxis_native_handlers_current,laxis_reader_condition_storage_current
.hidden laxis_reader_condition_storage_current
.global laxis_native_handlers_previous
.hidden laxis_native_handlers_previous
.set laxis_native_handlers_previous,laxis_reader_condition_storage_previous
.hidden laxis_reader_condition_storage_previous
.global laxis_native_handlers_bindings
.hidden laxis_native_handlers_bindings
.set laxis_native_handlers_bindings,laxis_reader_condition_storage_bindings
.hidden laxis_reader_condition_storage_bindings
.global laxis_native_handlers_publish
.hidden laxis_native_handlers_publish
.set laxis_native_handlers_publish,laxis_reader_condition_storage_publish
.hidden laxis_reader_condition_storage_publish
.global laxis_native_handlers_enter
.hidden laxis_native_handlers_enter
.set laxis_native_handlers_enter,laxis_reader_condition_storage_enter
.hidden laxis_reader_condition_storage_enter
.global laxis_native_handlers_leave
.hidden laxis_native_handlers_leave
.set laxis_native_handlers_leave,laxis_reader_condition_storage_leave
.hidden laxis_reader_condition_storage_leave
.global laxis_native_condition_matches
.hidden laxis_native_condition_matches
.set laxis_native_condition_matches,laxis_reader_condition_storage_match
.hidden laxis_reader_condition_storage_match
.hidden laxis_reader_condition_storage_colon
.hidden laxis_reader_condition_storage_name_class
.hidden laxis_reader_condition_storage_views
.p2align 2
.Lcondition_kinds:
    .long .Lcondition_kind1-.Lcondition_kinds, 9
    .long .Lcondition_kind2-.Lcondition_kinds, 7
    .long .Lcondition_kind3-.Lcondition_kinds, 5
    .long .Lcondition_kind4-.Lcondition_kinds, 7
    .long .Lcondition_kind5-.Lcondition_kinds, 16
    .long .Lcondition_kind6-.Lcondition_kinds, 16
    .long .Lcondition_kind7-.Lcondition_kinds, 13
    .long .Lcondition_kind8-.Lcondition_kinds, 14
    .long .Lcondition_kind9-.Lcondition_kinds, 10
    .long .Lcondition_kind10-.Lcondition_kinds, 11
    .long .Lcondition_kind11-.Lcondition_kinds, 15
    .long .Lcondition_kind12-.Lcondition_kinds, 14
.Lcondition_kind1:
    .ascii "condition"
.Lcondition_kind2:
    .ascii "default"
.Lcondition_kind3:
    .ascii "error"
.Lcondition_kind4:
    .ascii "warning"
.Lcondition_kind5:
    .ascii "arithmetic-error"
.Lcondition_kind6:
    .ascii "division-by-zero"
.Lcondition_kind7:
    .ascii "runtime-error"
.Lcondition_kind8:
    .ascii "unbound-symbol"
.Lcondition_kind9:
    .ascii "type-error"
.Lcondition_kind10:
    .ascii "arity-error"
.Lcondition_kind11:
    .ascii "assertion-error"
.Lcondition_kind12:
    .ascii "host-exception"

.text
.p2align 2
.global laxis_reader_startup_owner_arena
.type laxis_reader_startup_owner_arena,%function
laxis_reader_startup_owner_arena:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_startup_owner_arena_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_startup_storage_ldr
    add sp, sp, #16
    b .Llaxis_reader_startup_owner_arena_body_return
.Llaxis_reader_startup_owner_arena_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_owner_arena, .-laxis_reader_startup_owner_arena
.p2align 2
.global laxis_reader_startup_storage_unbox_i64
.type laxis_reader_startup_storage_unbox_i64,%function
laxis_reader_startup_storage_unbox_i64:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_startup_storage_unbox_i64_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_startup_owner_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_storage_unbox_i64_lf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_scalar_payload
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_startup_storage_str
    add sp, sp, #32
    b .Llaxis_reader_startup_storage_unbox_i64_body_return
.Llaxis_reader_startup_storage_unbox_i64_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_startup_storage_unbox_i64_body_return
.Llaxis_reader_startup_storage_unbox_i64_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_storage_unbox_i64, .-laxis_reader_startup_storage_unbox_i64
.p2align 2
.global laxis_reader_startup_storage_read
.type laxis_reader_startup_storage_read,%function
laxis_reader_startup_storage_read:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_startup_storage_read_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #72
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_startup_storage_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_storage_read_f
    movz x0, #65486
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_startup_storage_read_body_return
.Llaxis_reader_startup_storage_read_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_environment_lookup
    add sp, sp, #80
    b .Llaxis_reader_startup_storage_read_body_return
.Llaxis_reader_startup_storage_read_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_storage_read, .-laxis_reader_startup_storage_read
.p2align 2
.global laxis_reader_startup_storage_read_i64
.type laxis_reader_startup_storage_read_i64,%function
laxis_reader_startup_storage_read_i64:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_startup_storage_read_i64_body:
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
    bl laxis_reader_startup_storage_read
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_startup_storage_read_i64_lf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_startup_storage_read_i64_body_return
.Llaxis_reader_startup_storage_read_i64_lf:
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
    bl laxis_reader_startup_storage_unbox_i64
    add sp, sp, #48
    b .Llaxis_reader_startup_storage_read_i64_body_return
.Llaxis_reader_startup_storage_read_i64_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_storage_read_i64, .-laxis_reader_startup_storage_read_i64
.p2align 2
.global laxis_reader_startup_storage_literal_text
.type laxis_reader_startup_storage_literal_text,%function
laxis_reader_startup_storage_literal_text:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_startup_storage_literal_text_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_startup_owner_arena
    add sp, sp, #16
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
    bl laxis_arena_text
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_startup_storage_literal_text_lf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_startup_storage_literal_text_body_return
.Llaxis_reader_startup_storage_literal_text_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_startup_storage_literal_text_body_return
.Llaxis_reader_startup_storage_literal_text_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_storage_literal_text, .-laxis_reader_startup_storage_literal_text
.p2align 2
.global laxis_reader_startup_storage_empty_text
.type laxis_reader_startup_storage_empty_text,%function
laxis_reader_startup_storage_empty_text:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_startup_storage_empty_text_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_startup_storage_literal_text
    add sp, sp, #48
    b .Llaxis_reader_startup_storage_empty_text_body_return
.Llaxis_reader_startup_storage_empty_text_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_storage_empty_text, .-laxis_reader_startup_storage_empty_text
.p2align 2
.global laxis_reader_startup_storage_pair
.type laxis_reader_startup_storage_pair,%function
laxis_reader_startup_storage_pair:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_startup_storage_pair_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_startup_owner_arena
    add sp, sp, #16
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
    bl laxis_arena_cons
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_startup_storage_pair_lf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_startup_storage_pair_body_return
.Llaxis_reader_startup_storage_pair_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_startup_storage_pair_body_return
.Llaxis_reader_startup_storage_pair_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_storage_pair, .-laxis_reader_startup_storage_pair
.p2align 2
.global laxis_reader_startup_storage_primitive_cons
.type laxis_reader_startup_storage_primitive_cons,%function
laxis_reader_startup_storage_primitive_cons:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_startup_storage_primitive_cons_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_storage_primitive_cons_qf
    sub x9, x29, #32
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
    b .Llaxis_reader_startup_storage_primitive_cons_qj
.Llaxis_reader_startup_storage_primitive_cons_qf:
    movz x0, #0
.Llaxis_reader_startup_storage_primitive_cons_qj:
    cbz x0, .Llaxis_reader_startup_storage_primitive_cons_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_startup_storage_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_startup_storage_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_startup_storage_pair
    add sp, sp, #48
    b .Llaxis_reader_startup_storage_primitive_cons_body_return
.Llaxis_reader_startup_storage_primitive_cons_f:
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_startup_storage_primitive_cons_body_return
.Llaxis_reader_startup_storage_primitive_cons_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_storage_primitive_cons, .-laxis_reader_startup_storage_primitive_cons
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.hidden laxis_startup_storage_ldr
laxis_startup_storage_ldr:
    ldr x0, [x0]
    ret
.hidden laxis_startup_storage_str
laxis_startup_storage_str:
    str x1, [x0]
    mov x0, xzr
    ret
.hidden laxis_reader_startup_owner_arena
.global laxis_native_unbox_i64
.hidden laxis_native_unbox_i64
.set laxis_native_unbox_i64,laxis_reader_startup_storage_unbox_i64
.hidden laxis_reader_startup_storage_unbox_i64
.global laxis_native_startup_read
.hidden laxis_native_startup_read
.set laxis_native_startup_read,laxis_reader_startup_storage_read
.hidden laxis_reader_startup_storage_read
.global laxis_native_startup_read_i64
.hidden laxis_native_startup_read_i64
.set laxis_native_startup_read_i64,laxis_reader_startup_storage_read_i64
.hidden laxis_reader_startup_storage_read_i64
.global laxis_native_startup_literal_text
.hidden laxis_native_startup_literal_text
.set laxis_native_startup_literal_text,laxis_reader_startup_storage_literal_text
.hidden laxis_reader_startup_storage_literal_text
.global laxis_native_empty_syntax_text
.hidden laxis_native_empty_syntax_text
.set laxis_native_empty_syntax_text,laxis_reader_startup_storage_empty_text
.hidden laxis_reader_startup_storage_empty_text
.global laxis_native_startup_pair
.hidden laxis_native_startup_pair
.set laxis_native_startup_pair,laxis_reader_startup_storage_pair
.hidden laxis_reader_startup_storage_pair
.global laxis_native_primitive_cons
.hidden laxis_native_primitive_cons
.set laxis_native_primitive_cons,laxis_reader_startup_storage_primitive_cons
.hidden laxis_reader_startup_storage_primitive_cons

.text
.p2align 2
.global laxis_reader_trace_storage_enter
.type laxis_reader_trace_storage_enter,%function
laxis_reader_trace_storage_enter:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_trace_storage_enter_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #18456
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_trace_storage_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_trace_storage_enter_llvf
    movz x0, #1
    b .Llaxis_reader_trace_storage_enter_llvj
.Llaxis_reader_trace_storage_enter_llvf:
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #24
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_trace_storage_ldrw
    add sp, sp, #16
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    ldr x9, [sp], #16
    and x0, x9, x0
.Llaxis_reader_trace_storage_enter_llvj:
    str x0, [sp, #-16]!
    movz x0, #96
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_trace_storage_enter_lllf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_trace_storage_enter_body_return
.Llaxis_reader_trace_storage_enter_lllf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_trace_storage_init
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_trace_storage_str
    add sp, sp, #32
    b .Llaxis_reader_trace_storage_enter_body_return
.Llaxis_reader_trace_storage_enter_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_trace_storage_enter, .-laxis_reader_trace_storage_enter
.p2align 2
.global laxis_reader_trace_storage_leave
.type laxis_reader_trace_storage_leave,%function
laxis_reader_trace_storage_leave:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_trace_storage_leave_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #18456
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_trace_storage_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_trace_storage_str
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_trace_storage_leave_body_return
.Llaxis_reader_trace_storage_leave_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_trace_storage_leave, .-laxis_reader_trace_storage_leave
.p2align 2
.global laxis_reader_trace_storage_current
.type laxis_reader_trace_storage_current,%function
laxis_reader_trace_storage_current:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_trace_storage_current_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #72
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_trace_storage_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_trace_storage_current_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #18456
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_trace_storage_ldr
    add sp, sp, #16
    b .Llaxis_reader_trace_storage_current_body_return
.Llaxis_reader_trace_storage_current_f:
    movz x0, #0
    b .Llaxis_reader_trace_storage_current_body_return
.Llaxis_reader_trace_storage_current_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_trace_storage_current, .-laxis_reader_trace_storage_current
.p2align 2
.global laxis_reader_trace_storage_previous
.type laxis_reader_trace_storage_previous,%function
laxis_reader_trace_storage_previous:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_trace_storage_previous_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_trace_storage_ldr
    add sp, sp, #16
    b .Llaxis_reader_trace_storage_previous_body_return
.Llaxis_reader_trace_storage_previous_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_trace_storage_previous, .-laxis_reader_trace_storage_previous
.p2align 2
.global laxis_reader_trace_storage_name
.type laxis_reader_trace_storage_name,%function
laxis_reader_trace_storage_name:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_trace_storage_name_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_trace_storage_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_trace_storage_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_literal_text
    add sp, sp, #48
    b .Llaxis_reader_trace_storage_name_body_return
.Llaxis_reader_trace_storage_name_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_trace_storage_name, .-laxis_reader_trace_storage_name
.p2align 2
.global laxis_reader_trace_storage_label
.type laxis_reader_trace_storage_label,%function
laxis_reader_trace_storage_label:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_trace_storage_label_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_trace_storage_label_qf
    movz x0, #0
    b .Llaxis_reader_trace_storage_label_qj
.Llaxis_reader_trace_storage_label_qf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_trace_storage_label_qj:
    cbz x0, .Llaxis_reader_trace_storage_label_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_trace_storage_label_ptr
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_trace_storage_label_len
    add sp, sp, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_startup_literal_text
    add sp, sp, #48
    b .Llaxis_reader_trace_storage_label_body_return
.Llaxis_reader_trace_storage_label_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_trace_storage_label_body_return
.Llaxis_reader_trace_storage_label_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_trace_storage_label, .-laxis_reader_trace_storage_label
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.hidden laxis_trace_storage_ldr
laxis_trace_storage_ldr:
    ldr x0, [x0]
    ret
.hidden laxis_trace_storage_ldrw
laxis_trace_storage_ldrw:
    ldr w0, [x0]
    ret
.hidden laxis_trace_storage_str
laxis_trace_storage_str:
    str x1, [x0]
    mov x0, xzr
    ret
.hidden laxis_trace_storage_init
laxis_trace_storage_init:
    stp x1, x2, [x0]
    str x3, [x0, #16]
    str w4, [x0, #24]
    ret
.hidden laxis_trace_storage_label_len
laxis_trace_storage_label_len:
    adr x1, .Ltrace_storage_labels
    add x1, x1, x0, lsl #3
    ldr w0, [x1, #4]
    ret
.hidden laxis_trace_storage_label_ptr
laxis_trace_storage_label_ptr:
    adr x1, .Ltrace_storage_labels
    add x2, x1, x0, lsl #3
    ldrsw x2, [x2]
    add x0, x1, x2
    ret
.global laxis_native_trace_enter
.hidden laxis_native_trace_enter
.set laxis_native_trace_enter,laxis_reader_trace_storage_enter
.hidden laxis_reader_trace_storage_enter
.global laxis_native_trace_leave
.hidden laxis_native_trace_leave
.set laxis_native_trace_leave,laxis_reader_trace_storage_leave
.hidden laxis_reader_trace_storage_leave
.global laxis_native_trace_current
.hidden laxis_native_trace_current
.set laxis_native_trace_current,laxis_reader_trace_storage_current
.hidden laxis_reader_trace_storage_current
.global laxis_native_trace_previous
.hidden laxis_native_trace_previous
.set laxis_native_trace_previous,laxis_reader_trace_storage_previous
.hidden laxis_reader_trace_storage_previous
.global laxis_native_trace_name
.hidden laxis_native_trace_name
.set laxis_native_trace_name,laxis_reader_trace_storage_name
.hidden laxis_reader_trace_storage_name
.global laxis_native_trace_label
.hidden laxis_native_trace_label
.set laxis_native_trace_label,laxis_reader_trace_storage_label
.hidden laxis_reader_trace_storage_label
.p2align 2
.Ltrace_storage_labels:
    .long .Ltrace_storage_name0-.Ltrace_storage_labels, 9
    .long .Ltrace_storage_name1-.Ltrace_storage_labels, 8
    .long .Ltrace_storage_name2-.Ltrace_storage_labels, 9
    .long .Ltrace_storage_name3-.Ltrace_storage_labels, 20
.Ltrace_storage_name0:
    .ascii "<unknown>"
.Ltrace_storage_name1:
    .ascii "function"
.Ltrace_storage_name2:
    .ascii "truncated"
.Ltrace_storage_name3:
    .ascii "older frames omitted"

.text
.p2align 2
.global laxis_reader_scalar_cache_store_committed
.type laxis_reader_scalar_cache_store_committed,%function
laxis_reader_scalar_cache_store_committed:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_scalar_cache_store_committed_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_scalar_cache_store_committed_qf
    movz x0, #0
    b .Llaxis_reader_scalar_cache_store_committed_qj
.Llaxis_reader_scalar_cache_store_committed_qf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #72
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_scalar_cache_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_scalar_cache_store_committed_qj:
    cbz x0, .Llaxis_reader_scalar_cache_store_committed_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_scalar_cache_str
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_scalar_cache_store_committed_body_return
.Llaxis_reader_scalar_cache_store_committed_f:
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_scalar_cache_store_committed_body_return
.Llaxis_reader_scalar_cache_store_committed_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_scalar_cache_store_committed, .-laxis_reader_scalar_cache_store_committed
.p2align 2
.global laxis_reader_scalar_cache_new
.type laxis_reader_scalar_cache_new,%function
laxis_reader_scalar_cache_new:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_scalar_cache_new_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_scalar_cache_ldr
    add sp, sp, #16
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
    bl laxis_arena_scalar
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_scalar_cache_new_lf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_scalar_cache_new_body_return
.Llaxis_reader_scalar_cache_new_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_scalar_cache_store_committed
    add sp, sp, #48
    b .Llaxis_reader_scalar_cache_new_body_return
.Llaxis_reader_scalar_cache_new_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_scalar_cache_new, .-laxis_reader_scalar_cache_new
.p2align 2
.global laxis_reader_scalar_cache_box
.type laxis_reader_scalar_cache_box,%function
laxis_reader_scalar_cache_box:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_scalar_cache_box_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_scalar_cache_box_vf
    movz x0, #0
    b .Llaxis_reader_scalar_cache_box_vj
.Llaxis_reader_scalar_cache_box_vf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_scalar_cache_ldr
    add sp, sp, #16
.Llaxis_reader_scalar_cache_box_vj:
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_scalar_cache_box_lf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_scalar_cache_box_body_return
.Llaxis_reader_scalar_cache_box_lf:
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
    bl laxis_reader_scalar_cache_new
    add sp, sp, #64
    b .Llaxis_reader_scalar_cache_box_body_return
.Llaxis_reader_scalar_cache_box_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_scalar_cache_box, .-laxis_reader_scalar_cache_box
.p2align 2
.global laxis_reader_scalar_cache_bool
.type laxis_reader_scalar_cache_bool,%function
laxis_reader_scalar_cache_bool:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_scalar_cache_bool_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_scalar_cache_bool_qf
    movz x0, #1
    b .Llaxis_reader_scalar_cache_bool_qj
.Llaxis_reader_scalar_cache_bool_qf:
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_scalar_cache_bool_qj:
    cbz x0, .Llaxis_reader_scalar_cache_bool_f
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_scalar_cache_bool_body_return
.Llaxis_reader_scalar_cache_bool_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16584
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_scalar_cache_box
    add sp, sp, #64
    b .Llaxis_reader_scalar_cache_bool_body_return
.Llaxis_reader_scalar_cache_bool_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_scalar_cache_bool, .-laxis_reader_scalar_cache_bool
.p2align 2
.global laxis_reader_scalar_cache_unit
.type laxis_reader_scalar_cache_unit,%function
laxis_reader_scalar_cache_unit:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_scalar_cache_unit_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #14
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16600
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_scalar_cache_box
    add sp, sp, #64
    b .Llaxis_reader_scalar_cache_unit_body_return
.Llaxis_reader_scalar_cache_unit_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_scalar_cache_unit, .-laxis_reader_scalar_cache_unit
.p2align 2
.global laxis_reader_scalar_cache_predicate
.type laxis_reader_scalar_cache_predicate,%function
laxis_reader_scalar_cache_predicate:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_scalar_cache_predicate_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_scalar_cache_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_scalar_cache_predicate_lf
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_scalar_cache_predicate_body_return
.Llaxis_reader_scalar_cache_predicate_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_scalar_cache_bool
    add sp, sp, #32
    b .Llaxis_reader_scalar_cache_predicate_body_return
.Llaxis_reader_scalar_cache_predicate_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_scalar_cache_predicate, .-laxis_reader_scalar_cache_predicate
.p2align 2
.global laxis_reader_scalar_cache_unit_predicate
.type laxis_reader_scalar_cache_unit_predicate,%function
laxis_reader_scalar_cache_unit_predicate:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_scalar_cache_unit_predicate_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #14
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_scalar_cache_predicate
    add sp, sp, #48
    b .Llaxis_reader_scalar_cache_unit_predicate_body_return
.Llaxis_reader_scalar_cache_unit_predicate_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_scalar_cache_unit_predicate, .-laxis_reader_scalar_cache_unit_predicate
.p2align 2
.global laxis_reader_scalar_cache_symbol_predicate
.type laxis_reader_scalar_cache_symbol_predicate,%function
laxis_reader_scalar_cache_symbol_predicate:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_scalar_cache_symbol_predicate_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_scalar_cache_predicate
    add sp, sp, #48
    b .Llaxis_reader_scalar_cache_symbol_predicate_body_return
.Llaxis_reader_scalar_cache_symbol_predicate_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_scalar_cache_symbol_predicate, .-laxis_reader_scalar_cache_symbol_predicate
.p2align 2
.global laxis_reader_scalar_cache_box_i64
.type laxis_reader_scalar_cache_box_i64,%function
laxis_reader_scalar_cache_box_i64:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_scalar_cache_box_i64_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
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
    bl laxis_reader_scalar_cache_box
    add sp, sp, #64
    b .Llaxis_reader_scalar_cache_box_i64_body_return
.Llaxis_reader_scalar_cache_box_i64_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_scalar_cache_box_i64, .-laxis_reader_scalar_cache_box_i64
.p2align 2
.global laxis_reader_scalar_cache_box_literal_i64
.type laxis_reader_scalar_cache_box_literal_i64,%function
laxis_reader_scalar_cache_box_literal_i64:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_scalar_cache_box_literal_i64_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65528
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_scalar_cache_box_literal_i64_vqf
    movz x0, #0
    b .Llaxis_reader_scalar_cache_box_literal_i64_vqj
.Llaxis_reader_scalar_cache_box_literal_i64_vqf:
    movz x0, #128
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_scalar_cache_box_literal_i64_vqj:
    cbz x0, .Llaxis_reader_scalar_cache_box_literal_i64_vf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16608
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_scalar_cache_box_literal_i64_vj
.Llaxis_reader_scalar_cache_box_literal_i64_vf:
    movz x0, #0
.Llaxis_reader_scalar_cache_box_literal_i64_vj:
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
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
    bl laxis_reader_scalar_cache_box
    add sp, sp, #64
    b .Llaxis_reader_scalar_cache_box_literal_i64_body_return
.Llaxis_reader_scalar_cache_box_literal_i64_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_scalar_cache_box_literal_i64, .-laxis_reader_scalar_cache_box_literal_i64
.p2align 2
.global laxis_reader_scalar_cache_primitive_unit
.type laxis_reader_scalar_cache_primitive_unit,%function
laxis_reader_scalar_cache_primitive_unit:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_scalar_cache_primitive_unit_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_scalar_cache_primitive_unit_qf
    sub x9, x29, #32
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
    b .Llaxis_reader_scalar_cache_primitive_unit_qj
.Llaxis_reader_scalar_cache_primitive_unit_qf:
    movz x0, #0
.Llaxis_reader_scalar_cache_primitive_unit_qj:
    cbz x0, .Llaxis_reader_scalar_cache_primitive_unit_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_scalar_cache_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_scalar_cache_unit_predicate
    add sp, sp, #32
    b .Llaxis_reader_scalar_cache_primitive_unit_body_return
.Llaxis_reader_scalar_cache_primitive_unit_f:
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_scalar_cache_primitive_unit_body_return
.Llaxis_reader_scalar_cache_primitive_unit_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_scalar_cache_primitive_unit, .-laxis_reader_scalar_cache_primitive_unit
.p2align 2
.global laxis_reader_scalar_cache_primitive_symbol
.type laxis_reader_scalar_cache_primitive_symbol,%function
laxis_reader_scalar_cache_primitive_symbol:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_scalar_cache_primitive_symbol_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_scalar_cache_primitive_symbol_qf
    sub x9, x29, #32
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
    b .Llaxis_reader_scalar_cache_primitive_symbol_qj
.Llaxis_reader_scalar_cache_primitive_symbol_qf:
    movz x0, #0
.Llaxis_reader_scalar_cache_primitive_symbol_qj:
    cbz x0, .Llaxis_reader_scalar_cache_primitive_symbol_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_scalar_cache_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_scalar_cache_symbol_predicate
    add sp, sp, #32
    b .Llaxis_reader_scalar_cache_primitive_symbol_body_return
.Llaxis_reader_scalar_cache_primitive_symbol_f:
    movz x0, #65485
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_scalar_cache_primitive_symbol_body_return
.Llaxis_reader_scalar_cache_primitive_symbol_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_scalar_cache_primitive_symbol, .-laxis_reader_scalar_cache_primitive_symbol
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.hidden laxis_scalar_cache_ldr
laxis_scalar_cache_ldr:
    ldr x0, [x0]
    ret
.hidden laxis_scalar_cache_str
laxis_scalar_cache_str:
    str x1, [x0]
    mov x0, xzr
    ret
.hidden laxis_reader_scalar_cache_store_committed
.hidden laxis_reader_scalar_cache_new
.hidden laxis_reader_scalar_cache_box
.hidden laxis_reader_scalar_cache_predicate
.global laxis_native_startup_bool
.hidden laxis_native_startup_bool
.set laxis_native_startup_bool,laxis_reader_scalar_cache_bool
.hidden laxis_reader_scalar_cache_bool
.global laxis_native_box_unit
.hidden laxis_native_box_unit
.set laxis_native_box_unit,laxis_reader_scalar_cache_unit
.hidden laxis_reader_scalar_cache_unit
.global laxis_native_unit_predicate
.hidden laxis_native_unit_predicate
.set laxis_native_unit_predicate,laxis_reader_scalar_cache_unit_predicate
.hidden laxis_reader_scalar_cache_unit_predicate
.global laxis_native_symbol_predicate
.hidden laxis_native_symbol_predicate
.set laxis_native_symbol_predicate,laxis_reader_scalar_cache_symbol_predicate
.hidden laxis_reader_scalar_cache_symbol_predicate
.global laxis_native_box_i64
.hidden laxis_native_box_i64
.set laxis_native_box_i64,laxis_reader_scalar_cache_box_i64
.hidden laxis_reader_scalar_cache_box_i64
.global laxis_native_box_literal_i64
.hidden laxis_native_box_literal_i64
.set laxis_native_box_literal_i64,laxis_reader_scalar_cache_box_literal_i64
.hidden laxis_reader_scalar_cache_box_literal_i64
.global laxis_native_primitive_unit
.hidden laxis_native_primitive_unit
.set laxis_native_primitive_unit,laxis_reader_scalar_cache_primitive_unit
.hidden laxis_reader_scalar_cache_primitive_unit
.global laxis_native_primitive_symbol
.hidden laxis_native_primitive_symbol
.set laxis_native_primitive_symbol,laxis_reader_scalar_cache_primitive_symbol
.hidden laxis_reader_scalar_cache_primitive_symbol

.text
.p2align 2
.global laxis_reader_float_storage_exponent_all_ones
.type laxis_reader_float_storage_exponent_all_ones,%function
laxis_reader_float_storage_exponent_all_ones:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_float_storage_exponent_all_ones_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #32752, lsl #48
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #32752, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_float_storage_exponent_all_ones_body_return
.Llaxis_reader_float_storage_exponent_all_ones_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_float_storage_exponent_all_ones, .-laxis_reader_float_storage_exponent_all_ones
.p2align 2
.global laxis_reader_float_storage_nan
.type laxis_reader_float_storage_nan,%function
laxis_reader_float_storage_nan:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_float_storage_nan_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_float_storage_exponent_all_ones
    add sp, sp, #16
    cbz x0, .Llaxis_reader_float_storage_nan_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #15, lsl #48
    ldr x9, [sp], #16
    and x0, x9, x0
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
    b .Llaxis_reader_float_storage_nan_body_return
.Llaxis_reader_float_storage_nan_f:
    movz x0, #0
    b .Llaxis_reader_float_storage_nan_body_return
.Llaxis_reader_float_storage_nan_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_float_storage_nan, .-laxis_reader_float_storage_nan
.p2align 2
.global laxis_reader_float_storage_box
.type laxis_reader_float_storage_box,%function
laxis_reader_float_storage_box:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_float_storage_box_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_float_storage_exponent_all_ones
    add sp, sp, #16
    cbz x0, .Llaxis_reader_float_storage_box_f
    movz x0, #65477
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_float_storage_box_body_return
.Llaxis_reader_float_storage_box_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_float_storage_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #9
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_arena_scalar
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_float_storage_box_elf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_float_storage_box_body_return
.Llaxis_reader_float_storage_box_elf:
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_float_storage_box_body_return
.Llaxis_reader_float_storage_box_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_float_storage_box, .-laxis_reader_float_storage_box
.p2align 2
.global laxis_reader_float_storage_equal
.type laxis_reader_float_storage_equal,%function
laxis_reader_float_storage_equal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_float_storage_equal_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_float_storage_eq
    add sp, sp, #32
    b .Llaxis_reader_float_storage_equal_body_return
.Llaxis_reader_float_storage_equal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_float_storage_equal, .-laxis_reader_float_storage_equal
.p2align 2
.global laxis_reader_float_storage_mixed_order
.type laxis_reader_float_storage_mixed_order,%function
laxis_reader_float_storage_mixed_order:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_float_storage_mixed_order_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_float_storage_nan
    add sp, sp, #16
    cbz x0, .Llaxis_reader_float_storage_mixed_order_f
    movz x0, #0
    b .Llaxis_reader_float_storage_mixed_order_body_return
.Llaxis_reader_float_storage_mixed_order_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #17376, lsl #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_float_storage_lt
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_float_storage_mixed_order_ef
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_float_storage_mixed_order_body_return
.Llaxis_reader_float_storage_mixed_order_ef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #50144, lsl #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_float_storage_lt
    add sp, sp, #32
    cbz x0, .Llaxis_reader_float_storage_mixed_order_eef
    sub x9, x29, #48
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
    b .Llaxis_reader_float_storage_mixed_order_body_return
.Llaxis_reader_float_storage_mixed_order_eef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_float_storage_trunc
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_float_storage_mixed_order_eeelf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_float_storage_from_word
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_float_storage_mixed_order_eeeltlf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_float_storage_lt
    add sp, sp, #32
    b .Llaxis_reader_float_storage_mixed_order_body_return
.Llaxis_reader_float_storage_mixed_order_eeeltlf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_float_storage_lt
    add sp, sp, #32
    b .Llaxis_reader_float_storage_mixed_order_body_return
.Llaxis_reader_float_storage_mixed_order_eeelf:
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_float_storage_mixed_order_eeelef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_float_storage_mixed_order_body_return
.Llaxis_reader_float_storage_mixed_order_eeelef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_float_storage_mixed_order_body_return
.Llaxis_reader_float_storage_mixed_order_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_float_storage_mixed_order, .-laxis_reader_float_storage_mixed_order
.p2align 2
.global laxis_reader_float_storage_order
.type laxis_reader_float_storage_order,%function
laxis_reader_float_storage_order:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_float_storage_order_body:
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_float_storage_order_qf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_float_storage_order_qj
.Llaxis_reader_float_storage_order_qf:
    movz x0, #0
.Llaxis_reader_float_storage_order_qj:
    cbz x0, .Llaxis_reader_float_storage_order_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_float_storage_lt
    add sp, sp, #32
    b .Llaxis_reader_float_storage_order_body_return
.Llaxis_reader_float_storage_order_f:
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_float_storage_order_ef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_float_storage_mixed_order
    add sp, sp, #48
    b .Llaxis_reader_float_storage_order_body_return
.Llaxis_reader_float_storage_order_ef:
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
    bl laxis_reader_float_storage_mixed_order
    add sp, sp, #48
    b .Llaxis_reader_float_storage_order_body_return
.Llaxis_reader_float_storage_order_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_float_storage_order, .-laxis_reader_float_storage_order
.p2align 2
.global laxis_reader_float_storage_word_equal
.type laxis_reader_float_storage_word_equal,%function
laxis_reader_float_storage_word_equal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_float_storage_word_equal_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_float_storage_nan
    add sp, sp, #16
    cbz x0, .Llaxis_reader_float_storage_word_equal_qf
    movz x0, #0
    b .Llaxis_reader_float_storage_word_equal_qj
.Llaxis_reader_float_storage_word_equal_qf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #50144, lsl #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_float_storage_lt
    add sp, sp, #32
    cbz x0, .Llaxis_reader_float_storage_word_equal_qef
    movz x0, #0
    b .Llaxis_reader_float_storage_word_equal_qej
.Llaxis_reader_float_storage_word_equal_qef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #17376, lsl #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_float_storage_lt
    add sp, sp, #32
.Llaxis_reader_float_storage_word_equal_qej:
.Llaxis_reader_float_storage_word_equal_qj:
    cbz x0, .Llaxis_reader_float_storage_word_equal_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_float_storage_trunc
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_float_storage_word_equal_tf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_float_storage_from_word
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_float_storage_eq
    add sp, sp, #32
    b .Llaxis_reader_float_storage_word_equal_body_return
.Llaxis_reader_float_storage_word_equal_tf:
    movz x0, #0
    b .Llaxis_reader_float_storage_word_equal_body_return
.Llaxis_reader_float_storage_word_equal_f:
    movz x0, #0
    b .Llaxis_reader_float_storage_word_equal_body_return
.Llaxis_reader_float_storage_word_equal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_float_storage_word_equal, .-laxis_reader_float_storage_word_equal
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.hidden laxis_float_storage_arena
laxis_float_storage_arena:
    ldr x0, [x0]
    ret
.hidden laxis_float_storage_eq
laxis_float_storage_eq:
    fmov d0, x0
    fmov d1, x1
    fcmp d0, d1
    cset x0, eq
    ret
.hidden laxis_float_storage_lt
laxis_float_storage_lt:
    fmov d0, x0
    fmov d1, x1
    fcmp d0, d1
    cset x0, mi
    ret
.hidden laxis_float_storage_trunc
laxis_float_storage_trunc:
    fmov d0, x0
    fcvtzs x0, d0
    ret
.hidden laxis_float_storage_from_word
laxis_float_storage_from_word:
    scvtf d0, x0
    fmov x0, d0
    ret
.hidden laxis_reader_float_storage_exponent_all_ones
.hidden laxis_reader_float_storage_nan
.hidden laxis_reader_float_storage_mixed_order
.global laxis_native_box_f64
.hidden laxis_native_box_f64
.set laxis_native_box_f64,laxis_reader_float_storage_box
.hidden laxis_reader_float_storage_box
.global laxis_native_f64_eq
.hidden laxis_native_f64_eq
.set laxis_native_f64_eq,laxis_reader_float_storage_equal
.hidden laxis_reader_float_storage_equal
.global laxis_native_float_order
.hidden laxis_native_float_order
.set laxis_native_float_order,laxis_reader_float_storage_order
.hidden laxis_reader_float_storage_order
.global laxis_native_word_float_eq
.hidden laxis_native_word_float_eq
.set laxis_native_word_float_eq,laxis_reader_float_storage_word_equal
.hidden laxis_reader_float_storage_word_equal

.text
.p2align 2
.global laxis_reader_line_storage_buffer
.type laxis_reader_line_storage_buffer,%function
laxis_reader_line_storage_buffer:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_line_storage_buffer_body:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_line_storage_buffer_qf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    movk x0, #4, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_line_storage_buffer_qj
.Llaxis_reader_line_storage_buffer_qf:
    movz x0, #0
.Llaxis_reader_line_storage_buffer_qj:
    cbz x0, .Llaxis_reader_line_storage_buffer_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl calloc
    add sp, sp, #32
    b .Llaxis_reader_line_storage_buffer_body_return
.Llaxis_reader_line_storage_buffer_f:
    movz x0, #0
    b .Llaxis_reader_line_storage_buffer_body_return
.Llaxis_reader_line_storage_buffer_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_line_storage_buffer, .-laxis_reader_line_storage_buffer
.p2align 2
.global laxis_reader_line_storage_store
.type laxis_reader_line_storage_store,%function
laxis_reader_line_storage_store:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_line_storage_store_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_line_storage_str32
    add sp, sp, #32
    b .Llaxis_reader_line_storage_store_body_return
.Llaxis_reader_line_storage_store_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_line_storage_store, .-laxis_reader_line_storage_store
.p2align 2
.global laxis_reader_line_storage_finish
.type laxis_reader_line_storage_finish,%function
laxis_reader_line_storage_finish:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_line_storage_finish_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_arena_line_index_allocate
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl free
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_line_storage_finish_llf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_line_storage_finish_body_return
.Llaxis_reader_line_storage_finish_llf:
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_line_storage_finish_body_return
.Llaxis_reader_line_storage_finish_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_line_storage_finish, .-laxis_reader_line_storage_finish
.p2align 2
.global laxis_reader_line_storage_words
.type laxis_reader_line_storage_words,%function
laxis_reader_line_storage_words:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_line_storage_words_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_line_storage_words_qf
    movz x0, #0
    b .Llaxis_reader_line_storage_words_qj
.Llaxis_reader_line_storage_words_qf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_line_storage_words_qef
    movz x0, #0
    b .Llaxis_reader_line_storage_words_qej
.Llaxis_reader_line_storage_words_qef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_line_storage_words_qej:
.Llaxis_reader_line_storage_words_qj:
    cbz x0, .Llaxis_reader_line_storage_words_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    sdiv x0, x9, x0
    b .Llaxis_reader_line_storage_words_body_return
.Llaxis_reader_line_storage_words_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_line_storage_words_body_return
.Llaxis_reader_line_storage_words_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_line_storage_words, .-laxis_reader_line_storage_words
.p2align 2
.global laxis_reader_line_storage_load
.type laxis_reader_line_storage_load,%function
laxis_reader_line_storage_load:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_line_storage_load_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_line_storage_load_qf
    movz x0, #0
    b .Llaxis_reader_line_storage_load_qj
.Llaxis_reader_line_storage_load_qf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_line_storage_load_qef
    movz x0, #0
    b .Llaxis_reader_line_storage_load_qej
.Llaxis_reader_line_storage_load_qef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    sdiv x0, x9, x0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_line_storage_load_qej:
.Llaxis_reader_line_storage_load_qj:
    cbz x0, .Llaxis_reader_line_storage_load_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_line_storage_ldr32
    add sp, sp, #16
    b .Llaxis_reader_line_storage_load_body_return
.Llaxis_reader_line_storage_load_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_line_storage_load_body_return
.Llaxis_reader_line_storage_load_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_line_storage_load, .-laxis_reader_line_storage_load
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.hidden laxis_line_storage_str32
laxis_line_storage_str32:
    str w1, [x0]
    mov x0, xzr
    ret
.hidden laxis_line_storage_ldr32
laxis_line_storage_ldr32:
    ldr w0, [x0]
    ret
.global laxis_native_line_buffer
.hidden laxis_native_line_buffer
.set laxis_native_line_buffer,laxis_reader_line_storage_buffer
.hidden laxis_reader_line_storage_buffer
.global laxis_native_line_store
.hidden laxis_native_line_store
.set laxis_native_line_store,laxis_reader_line_storage_store
.hidden laxis_reader_line_storage_store
.global laxis_native_line_finish
.hidden laxis_native_line_finish
.set laxis_native_line_finish,laxis_reader_line_storage_finish
.hidden laxis_reader_line_storage_finish
.p2align 2
.global laxis_native_line_words
.hidden laxis_native_line_words
.type laxis_native_line_words,%function
laxis_native_line_words:
    stp x2, x30, [sp, #-16]!
    bl laxis_arena_line_index_view
    ldp x2, x30, [sp], #16
    b laxis_reader_line_storage_words
.size laxis_native_line_words,.-laxis_native_line_words
.hidden laxis_reader_line_storage_words
.p2align 2
.global laxis_native_line_load
.hidden laxis_native_line_load
.type laxis_native_line_load,%function
laxis_native_line_load:
    stp x2, x30, [sp, #-16]!
    bl laxis_arena_line_index_view
    ldp x2, x30, [sp], #16
    b laxis_reader_line_storage_load
.size laxis_native_line_load,.-laxis_native_line_load
.hidden laxis_reader_line_storage_load

.text
.p2align 2
.global laxis_reader_text_writer_new
.type laxis_reader_text_writer_new,%function
laxis_reader_text_writer_new:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
.Llaxis_reader_text_writer_new_body:
    movz x0, #1
    str x0, [sp, #-16]!
    movz x0, #24
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl calloc
    add sp, sp, #32
    b .Llaxis_reader_text_writer_new_body_return
.Llaxis_reader_text_writer_new_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_writer_new, .-laxis_reader_text_writer_new
.p2align 2
.global laxis_reader_text_writer_capacity
.type laxis_reader_text_writer_capacity,%function
laxis_reader_text_writer_capacity:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_text_writer_capacity_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_text_writer_capacity_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    sub sp, x29, #32
    b .Llaxis_reader_text_writer_capacity_body
.Llaxis_reader_text_writer_capacity_f:
    sub x9, x29, #16
    ldr x0, [x9]
    b .Llaxis_reader_text_writer_capacity_body_return
.Llaxis_reader_text_writer_capacity_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_writer_capacity, .-laxis_reader_text_writer_capacity
.p2align 2
.global laxis_reader_text_writer_reserve
.type laxis_reader_text_writer_reserve,%function
laxis_reader_text_writer_reserve:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_text_writer_reserve_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_text_writer_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_text_writer_reserve_lf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_writer_reserve_ltvcaf
    movz x0, #64
    b .Llaxis_reader_text_writer_reserve_ltvcaj
.Llaxis_reader_text_writer_reserve_ltvcaf:
    sub x9, x29, #48
    ldr x0, [x9]
.Llaxis_reader_text_writer_reserve_ltvcaj:
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_text_writer_capacity
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_text_writer_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl realloc
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_writer_reserve_ltllf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_text_writer_reserve_body_return
.Llaxis_reader_text_writer_reserve_ltllf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_text_writer_str
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_text_writer_str
    add sp, sp, #32
    b .Llaxis_reader_text_writer_reserve_body_return
.Llaxis_reader_text_writer_reserve_lf:
    movz x0, #0
    b .Llaxis_reader_text_writer_reserve_body_return
.Llaxis_reader_text_writer_reserve_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_writer_reserve, .-laxis_reader_text_writer_reserve
.p2align 2
.global laxis_reader_text_writer_append
.type laxis_reader_text_writer_append,%function
laxis_reader_text_writer_append:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_text_writer_append_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_text_writer_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_text_writer_append_lqf
    movz x0, #1
    b .Llaxis_reader_text_writer_append_lqj
.Llaxis_reader_text_writer_append_lqf:
    movz x0, #0
    movk x0, #16, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_text_writer_append_lqj:
    cbz x0, .Llaxis_reader_text_writer_append_lf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_text_writer_append_body_return
.Llaxis_reader_text_writer_append_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_writer_append_lef
    movz x0, #0
    b .Llaxis_reader_text_writer_append_body_return
.Llaxis_reader_text_writer_append_lef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_text_writer_reserve
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_text_writer_append_leellf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_text_writer_append_body_return
.Llaxis_reader_text_writer_append_leellf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_text_writer_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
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
    bl memcpy
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_text_writer_str
    add sp, sp, #32
    b .Llaxis_reader_text_writer_append_body_return
.Llaxis_reader_text_writer_append_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_writer_append, .-laxis_reader_text_writer_append
.p2align 2
.global laxis_reader_text_writer_span
.type laxis_reader_text_writer_span,%function
laxis_reader_text_writer_span:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_text_writer_span_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_writer_span_qf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_text_writer_span_qtf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_text_writer_span_qtj
.Llaxis_reader_text_writer_span_qtf:
    movz x0, #0
.Llaxis_reader_text_writer_span_qtj:
    b .Llaxis_reader_text_writer_span_qj
.Llaxis_reader_text_writer_span_qf:
    movz x0, #1
.Llaxis_reader_text_writer_span_qj:
    cbz x0, .Llaxis_reader_text_writer_span_f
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
    bl laxis_reader_text_writer_append
    add sp, sp, #48
    b .Llaxis_reader_text_writer_span_body_return
.Llaxis_reader_text_writer_span_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_text_writer_span_body_return
.Llaxis_reader_text_writer_span_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_writer_span, .-laxis_reader_text_writer_span
.p2align 2
.global laxis_reader_text_writer_box
.type laxis_reader_text_writer_box,%function
laxis_reader_text_writer_box:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_text_writer_box_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_text_writer_ldr
    add sp, sp, #16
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
    bl laxis_arena_text
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_text_writer_box_lf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_text_writer_box_body_return
.Llaxis_reader_text_writer_box_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_text_writer_box_body_return
.Llaxis_reader_text_writer_box_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_writer_box, .-laxis_reader_text_writer_box
.p2align 2
.global laxis_reader_text_writer_done
.type laxis_reader_text_writer_done,%function
laxis_reader_text_writer_done:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_text_writer_done_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_text_writer_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_text_writer_done_lvf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_text_writer_done_lvj
.Llaxis_reader_text_writer_done_lvf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_text_writer_ldr
    add sp, sp, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_text_writer_box
    add sp, sp, #48
.Llaxis_reader_text_writer_done_lvj:
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl free
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl free
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_text_writer_done_body_return
.Llaxis_reader_text_writer_done_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_writer_done, .-laxis_reader_text_writer_done
.p2align 2
.global laxis_reader_text_writer_arg
.type laxis_reader_text_writer_arg,%function
laxis_reader_text_writer_arg:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_text_writer_arg_body:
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
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_text_writer_ldr
    add sp, sp, #16
    b .Llaxis_reader_text_writer_arg_body_return
.Llaxis_reader_text_writer_arg_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_writer_arg, .-laxis_reader_text_writer_arg
.p2align 2
.global laxis_reader_text_writer_div10
.type laxis_reader_text_writer_div10,%function
laxis_reader_text_writer_div10:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_text_writer_div10_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    sdiv x0, x9, x0
    b .Llaxis_reader_text_writer_div10_body_return
.Llaxis_reader_text_writer_div10_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_text_writer_div10, .-laxis_reader_text_writer_div10
.section .note.GNU-stack,"",%progbits
.text
.p2align 2
.hidden laxis_text_writer_ldr
laxis_text_writer_ldr:
    ldr x0, [x0]
    ret
.hidden laxis_text_writer_str
laxis_text_writer_str:
    str x1, [x0]
    mov x0, xzr
    ret
.p2align 2
.global laxis_native_text_sink_byte
.hidden laxis_native_text_sink_byte
.type laxis_native_text_sink_byte,%function
laxis_native_text_sink_byte:
    str x30, [sp, #-32]!
    strb w1, [sp, #16]
    add x1, sp, #16
    mov x2, #1
    bl laxis_reader_text_writer_append
    ldr x30, [sp], #32
    ret
.size laxis_native_text_sink_byte,.-laxis_native_text_sink_byte
.p2align 2
.global laxis_native_text_sink_value
.hidden laxis_native_text_sink_value
.type laxis_native_text_sink_value,%function
laxis_native_text_sink_value:
    str x30, [sp, #-32]!
    stp x0, x3, [sp, #16]
    mov x0, x1
    mov x1, x2
    cmp x3, #1
    b.ne .Ltext_writer_symbol
    bl laxis_arena_text_view
    b .Ltext_writer_finish_view
.Ltext_writer_symbol:
    bl laxis_arena_symbol_view
.Ltext_writer_finish_view:
    mov x2, x1
    mov x1, x0
    ldp x0, x3, [sp, #16]
    ldr x30, [sp], #32
    b laxis_reader_text_writer_span
.size laxis_native_text_sink_value,.-laxis_native_text_sink_value
.global laxis_native_text_sink_new
.hidden laxis_native_text_sink_new
.set laxis_native_text_sink_new,laxis_reader_text_writer_new
.hidden laxis_reader_text_writer_new
.global laxis_native_text_sink_done
.hidden laxis_native_text_sink_done
.set laxis_native_text_sink_done,laxis_reader_text_writer_done
.hidden laxis_reader_text_writer_done
.global laxis_native_text_arg
.hidden laxis_native_text_arg
.set laxis_native_text_arg,laxis_reader_text_writer_arg
.hidden laxis_reader_text_writer_arg
.global laxis_native_word_div10
.hidden laxis_native_word_div10
.set laxis_native_word_div10,laxis_reader_text_writer_div10
.hidden laxis_reader_text_writer_div10
.hidden laxis_reader_text_writer_box
.hidden laxis_reader_text_writer_append
.hidden laxis_reader_text_writer_reserve
.hidden laxis_reader_text_writer_capacity
.hidden laxis_reader_text_writer_span

.text
.p2align 2
.global laxis_reader_indexed_storage_buffer
.type laxis_reader_indexed_storage_buffer,%function
laxis_reader_indexed_storage_buffer:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_indexed_storage_buffer_body:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_storage_buffer_qf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    movk x0, #2, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_indexed_storage_buffer_qj
.Llaxis_reader_indexed_storage_buffer_qf:
    movz x0, #0
.Llaxis_reader_indexed_storage_buffer_qj:
    cbz x0, .Llaxis_reader_indexed_storage_buffer_f
    movz x0, #8
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_indexed_storage_buffer_tcarf
    movz x0, #1
    b .Llaxis_reader_indexed_storage_buffer_tcarj
.Llaxis_reader_indexed_storage_buffer_tcarf:
    sub x9, x29, #16
    ldr x0, [x9]
.Llaxis_reader_indexed_storage_buffer_tcarj:
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl malloc
    add sp, sp, #16
    b .Llaxis_reader_indexed_storage_buffer_body_return
.Llaxis_reader_indexed_storage_buffer_f:
    movz x0, #0
    b .Llaxis_reader_indexed_storage_buffer_body_return
.Llaxis_reader_indexed_storage_buffer_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_storage_buffer, .-laxis_reader_indexed_storage_buffer
.p2align 2
.global laxis_reader_indexed_storage_finish
.type laxis_reader_indexed_storage_finish,%function
laxis_reader_indexed_storage_finish:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_indexed_storage_finish_body:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_storage_finish_vf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_indexed_storage_finish_vj
.Llaxis_reader_indexed_storage_finish_vf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_storage_finish_veqf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    movk x0, #2, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_indexed_storage_finish_veqj
.Llaxis_reader_indexed_storage_finish_veqf:
    movz x0, #0
.Llaxis_reader_indexed_storage_finish_veqj:
    cbz x0, .Llaxis_reader_indexed_storage_finish_vef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_native_arena
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_arena_indexed_allocate
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_storage_finish_vetlf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_indexed_storage_finish_vetlj
.Llaxis_reader_indexed_storage_finish_vetlf:
    sub x9, x29, #96
    ldr x0, [x9]
.Llaxis_reader_indexed_storage_finish_vetlj:
    add sp, sp, #16
    b .Llaxis_reader_indexed_storage_finish_vej
.Llaxis_reader_indexed_storage_finish_vef:
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
.Llaxis_reader_indexed_storage_finish_vej:
.Llaxis_reader_indexed_storage_finish_vj:
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl free
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_indexed_storage_finish_body_return
.Llaxis_reader_indexed_storage_finish_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_storage_finish, .-laxis_reader_indexed_storage_finish
.p2align 2
.global laxis_reader_indexed_storage_size
.type laxis_reader_indexed_storage_size,%function
laxis_reader_indexed_storage_size:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_indexed_storage_size_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_indexed_storage_size_qf
    movz x0, #0
    b .Llaxis_reader_indexed_storage_size_qj
.Llaxis_reader_indexed_storage_size_qf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_storage_size_qef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    movk x0, #16, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_storage_size_qetf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_indexed_storage_size_qetj
.Llaxis_reader_indexed_storage_size_qetf:
    movz x0, #0
.Llaxis_reader_indexed_storage_size_qetj:
    b .Llaxis_reader_indexed_storage_size_qej
.Llaxis_reader_indexed_storage_size_qef:
    movz x0, #0
.Llaxis_reader_indexed_storage_size_qej:
.Llaxis_reader_indexed_storage_size_qj:
    cbz x0, .Llaxis_reader_indexed_storage_size_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    sdiv x0, x9, x0
    b .Llaxis_reader_indexed_storage_size_body_return
.Llaxis_reader_indexed_storage_size_f:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_indexed_storage_size_body_return
.Llaxis_reader_indexed_storage_size_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_storage_size, .-laxis_reader_indexed_storage_size
.p2align 2
.global laxis_reader_indexed_storage_position
.type laxis_reader_indexed_storage_position,%function
laxis_reader_indexed_storage_position:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_indexed_storage_position_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_indexed_storage_size
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_storage_position_lqf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_indexed_storage_position_lqj
.Llaxis_reader_indexed_storage_position_lqf:
    movz x0, #0
.Llaxis_reader_indexed_storage_position_lqj:
    cbz x0, .Llaxis_reader_indexed_storage_position_lf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_indexed_storage_position_body_return
.Llaxis_reader_indexed_storage_position_lf:
    movz x0, #65484
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_indexed_storage_position_body_return
.Llaxis_reader_indexed_storage_position_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_storage_position, .-laxis_reader_indexed_storage_position
.p2align 2
.global laxis_reader_indexed_storage_read
.type laxis_reader_indexed_storage_read,%function
laxis_reader_indexed_storage_read:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_indexed_storage_read_body:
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
    bl laxis_reader_indexed_storage_position
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_storage_read_lf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_indexed_storage_read_body_return
.Llaxis_reader_indexed_storage_read_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_native_arena_load_word_at
    add sp, sp, #32
    b .Llaxis_reader_indexed_storage_read_body_return
.Llaxis_reader_indexed_storage_read_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_storage_read, .-laxis_reader_indexed_storage_read
.p2align 2
.global laxis_reader_indexed_storage_copy_replace
.type laxis_reader_indexed_storage_copy_replace,%function
laxis_reader_indexed_storage_copy_replace:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_indexed_storage_copy_replace_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_indexed_storage_position
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_indexed_storage_copy_replace_lf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_indexed_storage_copy_replace_body_return
.Llaxis_reader_indexed_storage_copy_replace_lf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    sdiv x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_indexed_storage_buffer
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_indexed_storage_copy_replace_lellf
    movz x0, #65483
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_indexed_storage_copy_replace_body_return
.Llaxis_reader_indexed_storage_copy_replace_lellf:
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl memcpy
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_native_arena_store_word_at
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_indexed_storage_finish
    add sp, sp, #80
    b .Llaxis_reader_indexed_storage_copy_replace_body_return
.Llaxis_reader_indexed_storage_copy_replace_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_indexed_storage_copy_replace, .-laxis_reader_indexed_storage_copy_replace
.section .note.GNU-stack,"",%progbits
.text
.global laxis_native_indexed_buffer
.hidden laxis_native_indexed_buffer
.set laxis_native_indexed_buffer,laxis_reader_indexed_storage_buffer
.global laxis_native_indexed_finish
.hidden laxis_native_indexed_finish
.set laxis_native_indexed_finish,laxis_reader_indexed_storage_finish
.p2align 2
.global laxis_native_indexed_size
.hidden laxis_native_indexed_size
.type laxis_native_indexed_size,%function
laxis_native_indexed_size:
    str x30, [sp, #-16]!
    bl laxis_arena_indexed_view
    ldr x30, [sp], #16
    b laxis_reader_indexed_storage_size
.size laxis_native_indexed_size,.-laxis_native_indexed_size
.p2align 2
.global laxis_native_indexed_read
.hidden laxis_native_indexed_read
.type laxis_native_indexed_read,%function
laxis_native_indexed_read:
    stp x30, x2, [sp, #-16]!
    mov x2, x3
    bl laxis_arena_indexed_view
    ldp x30, x2, [sp], #16
    b laxis_reader_indexed_storage_read
.size laxis_native_indexed_read,.-laxis_native_indexed_read
.p2align 2
.global laxis_native_indexed_copy_replace
.hidden laxis_native_indexed_copy_replace
.type laxis_native_indexed_copy_replace,%function
laxis_native_indexed_copy_replace:
    str x30, [sp, #-48]!
    stp x0, x1, [sp, #16]
    stp x2, x3, [sp, #32]
    str x4, [sp, #8]
    bl laxis_native_arena
    ldr x1, [sp, #24]
    ldr x2, [sp, #8]
    bl laxis_arena_indexed_view
    ldr x2, [sp, #16]
    ldp x3, x4, [sp, #32]
    ldr x5, [sp, #8]
    ldr x30, [sp], #48
    b laxis_reader_indexed_storage_copy_replace
.size laxis_native_indexed_copy_replace,.-laxis_native_indexed_copy_replace
.hidden laxis_reader_indexed_storage_buffer
.hidden laxis_reader_indexed_storage_finish
.hidden laxis_reader_indexed_storage_size
.hidden laxis_reader_indexed_storage_position
.hidden laxis_reader_indexed_storage_read
.hidden laxis_reader_indexed_storage_copy_replace
