.text
.p2align 2
.global laxis_reader_linked_known_id
.type laxis_reader_linked_known_id,%function
laxis_reader_linked_known_id:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_linked_known_id_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_known_id_f
    movz x0, #0
    b .Llaxis_reader_linked_known_id_body_return
.Llaxis_reader_linked_known_id_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #11
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_linked_known_id_body_return
.Llaxis_reader_linked_known_id_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_linked_known_id, .-laxis_reader_linked_known_id
.p2align 2
.global laxis_reader_linked_function_new
.type laxis_reader_linked_function_new,%function
laxis_reader_linked_function_new:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_linked_function_new_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_function_new_qf
    movz x0, #0
    b .Llaxis_reader_linked_function_new_qj
.Llaxis_reader_linked_function_new_qf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_linked_known_id
    add sp, sp, #16
.Llaxis_reader_linked_function_new_qj:
    cbz x0, .Llaxis_reader_linked_function_new_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_linked_alloc_function
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_function_new_tlf
    movz x0, #65492
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_linked_function_new_body_return
.Llaxis_reader_linked_function_new_tlf:
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_linked_function_new_body_return
.Llaxis_reader_linked_function_new_f:
    movz x0, #65496
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_linked_function_new_body_return
.Llaxis_reader_linked_function_new_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_linked_function_new, .-laxis_reader_linked_function_new
.p2align 2
.global laxis_reader_linked_arity
.type laxis_reader_linked_arity,%function
laxis_reader_linked_arity:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_linked_arity_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_arity_f
    movz x0, #2
    b .Llaxis_reader_linked_arity_body_return
.Llaxis_reader_linked_arity_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_arity_ef
    movz x0, #1
    b .Llaxis_reader_linked_arity_body_return
.Llaxis_reader_linked_arity_ef:
    movz x0, #2
    b .Llaxis_reader_linked_arity_body_return
.Llaxis_reader_linked_arity_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_linked_arity, .-laxis_reader_linked_arity
.p2align 2
.global laxis_reader_linked_result
.type laxis_reader_linked_result,%function
laxis_reader_linked_result:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_linked_result_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_result_f
    movz x0, #65492
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_linked_result_body_return
.Llaxis_reader_linked_result_f:
    sub x9, x29, #16
    ldr x0, [x9]
    b .Llaxis_reader_linked_result_body_return
.Llaxis_reader_linked_result_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_linked_result, .-laxis_reader_linked_result
.p2align 2
.global laxis_reader_linked_not
.type laxis_reader_linked_not,%function
laxis_reader_linked_not:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_linked_not_body:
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
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_not_lf
    movz x0, #65494
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_linked_not_body_return
.Llaxis_reader_linked_not_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_not_lef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_arena_scalar
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_linked_result
    add sp, sp, #16
    b .Llaxis_reader_linked_not_body_return
.Llaxis_reader_linked_not_lef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_not_leef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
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
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_arena_scalar
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_linked_result
    add sp, sp, #16
    b .Llaxis_reader_linked_not_body_return
.Llaxis_reader_linked_not_leef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_arena_scalar
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_linked_result
    add sp, sp, #16
    b .Llaxis_reader_linked_not_body_return
.Llaxis_reader_linked_not_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_linked_not, .-laxis_reader_linked_not
.p2align 2
.global laxis_reader_linked_add
.type laxis_reader_linked_add,%function
laxis_reader_linked_add:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_linked_add_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_add_lqf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_add_lqtf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_add_lqttf
    movz x0, #0
    b .Llaxis_reader_linked_add_lqttj
.Llaxis_reader_linked_add_lqttf:
    movz x0, #1
.Llaxis_reader_linked_add_lqttj:
    b .Llaxis_reader_linked_add_lqtj
.Llaxis_reader_linked_add_lqtf:
    movz x0, #0
.Llaxis_reader_linked_add_lqtj:
    b .Llaxis_reader_linked_add_lqj
.Llaxis_reader_linked_add_lqf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_add_lqef
    movz x0, #0
    b .Llaxis_reader_linked_add_lqej
.Llaxis_reader_linked_add_lqef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_linked_add_lqej:
.Llaxis_reader_linked_add_lqj:
    cbz x0, .Llaxis_reader_linked_add_lf
    movz x0, #65493
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_linked_add_body_return
.Llaxis_reader_linked_add_lf:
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
    bl laxis_arena_scalar
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_linked_result
    add sp, sp, #16
    b .Llaxis_reader_linked_add_body_return
.Llaxis_reader_linked_add_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_linked_add, .-laxis_reader_linked_add
.p2align 2
.global laxis_reader_linked_subtract
.type laxis_reader_linked_subtract,%function
laxis_reader_linked_subtract:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_linked_subtract_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_subtract_lqf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_subtract_lqtf
    movz x0, #0
    b .Llaxis_reader_linked_subtract_lqtj
.Llaxis_reader_linked_subtract_lqtf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_subtract_lqtef
    movz x0, #0
    b .Llaxis_reader_linked_subtract_lqtej
.Llaxis_reader_linked_subtract_lqtef:
    movz x0, #1
.Llaxis_reader_linked_subtract_lqtej:
.Llaxis_reader_linked_subtract_lqtj:
    b .Llaxis_reader_linked_subtract_lqj
.Llaxis_reader_linked_subtract_lqf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_subtract_lqef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_linked_subtract_lqej
.Llaxis_reader_linked_subtract_lqef:
    movz x0, #0
.Llaxis_reader_linked_subtract_lqej:
.Llaxis_reader_linked_subtract_lqj:
    cbz x0, .Llaxis_reader_linked_subtract_lf
    movz x0, #65493
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_linked_subtract_body_return
.Llaxis_reader_linked_subtract_lf:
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
    bl laxis_arena_scalar
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_linked_result
    add sp, sp, #16
    b .Llaxis_reader_linked_subtract_body_return
.Llaxis_reader_linked_subtract_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_linked_subtract, .-laxis_reader_linked_subtract
.p2align 2
.global laxis_reader_linked_integer
.type laxis_reader_linked_integer,%function
laxis_reader_linked_integer:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_linked_integer_body:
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
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_integer_qf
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
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_linked_integer_qj
.Llaxis_reader_linked_integer_qf:
    movz x0, #0
.Llaxis_reader_linked_integer_qj:
    cbz x0, .Llaxis_reader_linked_integer_f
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
    sub x9, x29, #16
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
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_integer_tllf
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
    bl laxis_reader_linked_add
    add sp, sp, #48
    b .Llaxis_reader_linked_integer_body_return
.Llaxis_reader_linked_integer_tllf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_integer_tllef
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
    bl laxis_reader_linked_subtract
    add sp, sp, #48
    b .Llaxis_reader_linked_integer_body_return
.Llaxis_reader_linked_integer_tllef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_integer_tlleecacbbaf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_linked_integer_tlleecacbbaj
.Llaxis_reader_linked_integer_tlleecacbbaf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_integer_tlleecacbbaef
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_linked_integer_tlleecacbbaej
.Llaxis_reader_linked_integer_tlleecacbbaef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_integer_tlleecacbbaeef
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_integer_tlleecacbbaeetf
    movz x0, #0
    b .Llaxis_reader_linked_integer_tlleecacbbaeetj
.Llaxis_reader_linked_integer_tlleecacbbaeetf:
    movz x0, #1
.Llaxis_reader_linked_integer_tlleecacbbaeetj:
    b .Llaxis_reader_linked_integer_tlleecacbbaeej
.Llaxis_reader_linked_integer_tlleecacbbaeef:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_integer_tlleecacbbaeeef
    movz x0, #0
    b .Llaxis_reader_linked_integer_tlleecacbbaeeej
.Llaxis_reader_linked_integer_tlleecacbbaeeef:
    movz x0, #1
.Llaxis_reader_linked_integer_tlleecacbbaeeej:
.Llaxis_reader_linked_integer_tlleecacbbaeej:
.Llaxis_reader_linked_integer_tlleecacbbaej:
.Llaxis_reader_linked_integer_tlleecacbbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_arena_scalar
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_linked_result
    add sp, sp, #16
    b .Llaxis_reader_linked_integer_body_return
.Llaxis_reader_linked_integer_f:
    movz x0, #65494
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_linked_integer_body_return
.Llaxis_reader_linked_integer_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_linked_integer, .-laxis_reader_linked_integer
.p2align 2
.global laxis_reader_linked_pair_field
.type laxis_reader_linked_pair_field,%function
laxis_reader_linked_pair_field:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_linked_pair_field_body:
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
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_pair_field_lf
    movz x0, #0
    b .Llaxis_reader_linked_pair_field_body_return
.Llaxis_reader_linked_pair_field_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_pair_field_lef
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_pair_field_letf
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
    b .Llaxis_reader_linked_pair_field_body_return
.Llaxis_reader_linked_pair_field_letf:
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
    b .Llaxis_reader_linked_pair_field_body_return
.Llaxis_reader_linked_pair_field_lef:
    movz x0, #65494
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_linked_pair_field_body_return
.Llaxis_reader_linked_pair_field_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_linked_pair_field, .-laxis_reader_linked_pair_field
.p2align 2
.global laxis_reader_linked_apply
.type laxis_reader_linked_apply,%function
laxis_reader_linked_apply:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_linked_apply_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_linked_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_apply_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_linked_not
    add sp, sp, #32
    b .Llaxis_reader_linked_apply_body_return
.Llaxis_reader_linked_apply_lf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_apply_leqf
    movz x0, #1
    b .Llaxis_reader_linked_apply_leqj
.Llaxis_reader_linked_apply_leqf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_linked_apply_leqj:
    cbz x0, .Llaxis_reader_linked_apply_lef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_linked_pair_field
    add sp, sp, #48
    b .Llaxis_reader_linked_apply_body_return
.Llaxis_reader_linked_apply_lef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_linked_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_apply_leelf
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
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_apply_leeltqf
    movz x0, #1
    b .Llaxis_reader_linked_apply_leeltqj
.Llaxis_reader_linked_apply_leeltqf:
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
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_linked_apply_leeltqj:
    cbz x0, .Llaxis_reader_linked_apply_leeltf
    movz x0, #65494
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_linked_apply_body_return
.Llaxis_reader_linked_apply_leeltf:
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
    bl laxis_arena_cons
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_linked_result
    add sp, sp, #16
    b .Llaxis_reader_linked_apply_body_return
.Llaxis_reader_linked_apply_leelf:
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
    bl laxis_reader_linked_integer
    add sp, sp, #64
    b .Llaxis_reader_linked_apply_body_return
.Llaxis_reader_linked_apply_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_linked_apply, .-laxis_reader_linked_apply
.p2align 2
.global laxis_reader_linked_call
.type laxis_reader_linked_call,%function
laxis_reader_linked_call:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_linked_call_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_call_qf
    movz x0, #0
    b .Llaxis_reader_linked_call_qj
.Llaxis_reader_linked_call_qf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_linked_known_id
    add sp, sp, #16
.Llaxis_reader_linked_call_qj:
    cbz x0, .Llaxis_reader_linked_call_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_linked_function_id
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_call_tf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_linked_arity
    add sp, sp, #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_call_ttqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_linked_call_ttqtf
    movz x0, #0
    b .Llaxis_reader_linked_call_ttqtj
.Llaxis_reader_linked_call_ttqtf:
    movz x0, #1
.Llaxis_reader_linked_call_ttqtj:
    b .Llaxis_reader_linked_call_ttqj
.Llaxis_reader_linked_call_ttqf:
    movz x0, #0
.Llaxis_reader_linked_call_ttqj:
    cbz x0, .Llaxis_reader_linked_call_ttf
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
    bl laxis_reader_linked_apply
    add sp, sp, #48
    b .Llaxis_reader_linked_call_body_return
.Llaxis_reader_linked_call_ttf:
    movz x0, #65495
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_linked_call_body_return
.Llaxis_reader_linked_call_tf:
    movz x0, #65496
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_linked_call_body_return
.Llaxis_reader_linked_call_f:
    movz x0, #65496
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_linked_call_body_return
.Llaxis_reader_linked_call_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_linked_call, .-laxis_reader_linked_call
.p2align 2
.global laxis_reader_linked_call_expected
.type laxis_reader_linked_call_expected,%function
laxis_reader_linked_call_expected:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_linked_call_expected_body:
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
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_linked_call
    add sp, sp, #80
    b .Llaxis_reader_linked_call_expected_body_return
.Llaxis_reader_linked_call_expected_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_linked_call_expected, .-laxis_reader_linked_call_expected
.p2align 2
.global laxis_reader_linked_call_binding
.type laxis_reader_linked_call_binding,%function
laxis_reader_linked_call_binding:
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
.Llaxis_reader_linked_call_binding_body:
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
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_environment_lookup
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_linked_call_binding_lf
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_linked_call_binding_body_return
.Llaxis_reader_linked_call_binding_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_linked_arg
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #144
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
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_linked_call
    add sp, sp, #80
    b .Llaxis_reader_linked_call_binding_body_return
.Llaxis_reader_linked_call_binding_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_linked_call_binding, .-laxis_reader_linked_call_binding
.section .note.GNU-stack,"",%progbits

.text
.p2align 2
.global laxis_linked_arg
.hidden laxis_linked_arg
.type laxis_linked_arg,%function
laxis_linked_arg:
    ldr x0,[x0,x1,lsl #3]
    ret
.size laxis_linked_arg, .-laxis_linked_arg
.global laxis_linked_primitive_new
.set laxis_linked_primitive_new,laxis_reader_linked_function_new
.global laxis_linked_call_expected
.set laxis_linked_call_expected,laxis_reader_linked_call_expected
.global laxis_linked_call_binding
.set laxis_linked_call_binding,laxis_reader_linked_call_binding
