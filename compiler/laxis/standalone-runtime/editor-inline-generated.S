.text
.p2align 2
.global laxis_reader_layout_hex_digit
.type laxis_reader_layout_hex_digit,%function
laxis_reader_layout_hex_digit:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_layout_hex_digit_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_hex_digit_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_hex_digit_body_return
.Llaxis_reader_layout_hex_digit_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #58
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_hex_digit_ef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #48
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_layout_hex_digit_body_return
.Llaxis_reader_layout_hex_digit_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_hex_digit_eef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_hex_digit_body_return
.Llaxis_reader_layout_hex_digit_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #71
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_hex_digit_eeef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #55
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_layout_hex_digit_body_return
.Llaxis_reader_layout_hex_digit_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #97
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_hex_digit_eeeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_hex_digit_body_return
.Llaxis_reader_layout_hex_digit_eeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #103
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_hex_digit_eeeeef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #87
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_layout_hex_digit_body_return
.Llaxis_reader_layout_hex_digit_eeeeef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_hex_digit_body_return
.Llaxis_reader_layout_hex_digit_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_layout_hex_digit, .-laxis_reader_layout_hex_digit
.p2align 2
.global laxis_reader_layout_hex_value
.type laxis_reader_layout_hex_value,%function
laxis_reader_layout_hex_value:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_layout_hex_value_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_hex_value_f
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_layout_hex_value_body_return
.Llaxis_reader_layout_hex_value_f:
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_layout_hex_digit
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_hex_value_elf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_hex_value_body_return
.Llaxis_reader_layout_hex_value_elf:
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
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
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
    b .Llaxis_reader_layout_hex_value_body
.Llaxis_reader_layout_hex_value_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_layout_hex_value, .-laxis_reader_layout_hex_value
.p2align 2
.global laxis_reader_layout_surrogate
.type laxis_reader_layout_surrogate,%function
laxis_reader_layout_surrogate:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_layout_surrogate_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #55296
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_surrogate_f
    movz x0, #0
    b .Llaxis_reader_layout_surrogate_body_return
.Llaxis_reader_layout_surrogate_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #57344
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_layout_surrogate_body_return
.Llaxis_reader_layout_surrogate_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_layout_surrogate, .-laxis_reader_layout_surrogate
.p2align 2
.global laxis_reader_layout_text_scalar
.type laxis_reader_layout_text_scalar,%function
laxis_reader_layout_text_scalar:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_layout_text_scalar_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_text_scalar_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_text_scalar_body_return
.Llaxis_reader_layout_text_scalar_f:
    movz x0, #65535
    movk x0, #16, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_text_scalar_ef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_text_scalar_body_return
.Llaxis_reader_layout_text_scalar_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_layout_surrogate
    add sp, sp, #16
    cbz x0, .Llaxis_reader_layout_text_scalar_eef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_text_scalar_body_return
.Llaxis_reader_layout_text_scalar_eef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #32, lsl #16
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_layout_text_scalar_body_return
.Llaxis_reader_layout_text_scalar_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_layout_text_scalar, .-laxis_reader_layout_text_scalar
.p2align 2
.global laxis_reader_layout_text_pair
.type laxis_reader_layout_text_pair,%function
laxis_reader_layout_text_pair:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_layout_text_pair_body:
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #92
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_text_pair_f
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #117
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_text_pair_tf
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
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_layout_hex_value
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #56320
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_text_pair_ttlf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_text_pair_body_return
.Llaxis_reader_layout_text_pair_ttlf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #57344
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_text_pair_ttlef
    movz x0, #0
    movk x0, #1, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #55296
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #1024
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #56320
    ldr x9, [sp], #16
    sub x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_layout_text_scalar
    add sp, sp, #32
    b .Llaxis_reader_layout_text_pair_body_return
.Llaxis_reader_layout_text_pair_ttlef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_text_pair_body_return
.Llaxis_reader_layout_text_pair_tf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_text_pair_body_return
.Llaxis_reader_layout_text_pair_f:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_text_pair_body_return
.Llaxis_reader_layout_text_pair_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_layout_text_pair, .-laxis_reader_layout_text_pair
.p2align 2
.global laxis_reader_layout_escape_unicode
.type laxis_reader_layout_escape_unicode,%function
laxis_reader_layout_escape_unicode:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_layout_escape_unicode_body:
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
    bl laxis_reader_layout_hex_value
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_escape_unicode_lf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #55296
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_escape_unicode_ltf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_layout_text_scalar
    add sp, sp, #32
    b .Llaxis_reader_layout_escape_unicode_body_return
.Llaxis_reader_layout_escape_unicode_ltf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #56320
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_escape_unicode_ltef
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
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_layout_text_pair
    add sp, sp, #64
    b .Llaxis_reader_layout_escape_unicode_body_return
.Llaxis_reader_layout_escape_unicode_ltef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_layout_text_scalar
    add sp, sp, #32
    b .Llaxis_reader_layout_escape_unicode_body_return
.Llaxis_reader_layout_escape_unicode_lf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_layout_text_scalar
    add sp, sp, #32
    b .Llaxis_reader_layout_escape_unicode_body_return
.Llaxis_reader_layout_escape_unicode_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_layout_escape_unicode, .-laxis_reader_layout_escape_unicode
.p2align 2
.global laxis_reader_layout_escape_byte
.type laxis_reader_layout_escape_byte,%function
laxis_reader_layout_escape_byte:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_layout_escape_byte_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #34
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_escape_byte_f
    movz x0, #34
    b .Llaxis_reader_layout_escape_byte_body_return
.Llaxis_reader_layout_escape_byte_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #92
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_escape_byte_ef
    movz x0, #92
    b .Llaxis_reader_layout_escape_byte_body_return
.Llaxis_reader_layout_escape_byte_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #110
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_escape_byte_eef
    movz x0, #10
    b .Llaxis_reader_layout_escape_byte_body_return
.Llaxis_reader_layout_escape_byte_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #114
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_escape_byte_eeef
    movz x0, #13
    b .Llaxis_reader_layout_escape_byte_body_return
.Llaxis_reader_layout_escape_byte_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #116
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_escape_byte_eeeef
    movz x0, #9
    b .Llaxis_reader_layout_escape_byte_body_return
.Llaxis_reader_layout_escape_byte_eeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #98
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_escape_byte_eeeeef
    movz x0, #8
    b .Llaxis_reader_layout_escape_byte_body_return
.Llaxis_reader_layout_escape_byte_eeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #102
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_escape_byte_eeeeeef
    movz x0, #12
    b .Llaxis_reader_layout_escape_byte_body_return
.Llaxis_reader_layout_escape_byte_eeeeeef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_escape_byte_body_return
.Llaxis_reader_layout_escape_byte_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_layout_escape_byte, .-laxis_reader_layout_escape_byte
.p2align 2
.global laxis_reader_layout_text_escape
.type laxis_reader_layout_text_escape,%function
laxis_reader_layout_text_escape:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_layout_text_escape_body:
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #117
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_text_escape_lf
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
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_layout_escape_unicode
    add sp, sp, #64
    b .Llaxis_reader_layout_text_escape_body_return
.Llaxis_reader_layout_text_escape_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #85
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_text_escape_lef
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
    movz x0, #8
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_layout_escape_unicode
    add sp, sp, #64
    b .Llaxis_reader_layout_text_escape_body_return
.Llaxis_reader_layout_text_escape_lef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_layout_escape_byte
    add sp, sp, #16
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
    bl laxis_reader_layout_text_scalar
    add sp, sp, #32
    b .Llaxis_reader_layout_text_escape_body_return
.Llaxis_reader_layout_text_escape_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_layout_text_escape, .-laxis_reader_layout_text_escape
.p2align 2
.global laxis_reader_layout_utf8_rest
.type laxis_reader_layout_utf8_rest,%function
laxis_reader_layout_utf8_rest:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_layout_utf8_rest_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_utf8_rest_f
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_utf8_rest_tf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_utf8_rest_body_return
.Llaxis_reader_layout_utf8_rest_tf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_layout_text_scalar
    add sp, sp, #32
    b .Llaxis_reader_layout_utf8_rest_body_return
.Llaxis_reader_layout_utf8_rest_f:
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #128
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_utf8_rest_elf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_utf8_rest_body_return
.Llaxis_reader_layout_utf8_rest_elf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #192
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_utf8_rest_elef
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
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #64
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #128
    ldr x9, [sp], #16
    sub x0, x9, x0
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
    b .Llaxis_reader_layout_utf8_rest_body
.Llaxis_reader_layout_utf8_rest_elef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_utf8_rest_body_return
.Llaxis_reader_layout_utf8_rest_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_layout_utf8_rest, .-laxis_reader_layout_utf8_rest
.p2align 2
.global laxis_reader_layout_text_next
.type laxis_reader_layout_text_next,%function
laxis_reader_layout_text_next:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_layout_text_next_body:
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_text_next_lf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_text_next_body_return
.Llaxis_reader_layout_text_next_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #92
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_text_next_lef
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
    bl laxis_reader_layout_text_escape
    add sp, sp, #48
    b .Llaxis_reader_layout_text_next_body_return
.Llaxis_reader_layout_text_next_lef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #34
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_text_next_leef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_text_next_body_return
.Llaxis_reader_layout_text_next_leef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #128
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_text_next_leeef
    sub x9, x29, #64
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
    bl laxis_reader_layout_text_scalar
    add sp, sp, #32
    b .Llaxis_reader_layout_text_next_body_return
.Llaxis_reader_layout_text_next_leeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #194
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_text_next_leeeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_text_next_body_return
.Llaxis_reader_layout_text_next_leeeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #224
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_text_next_leeeeef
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
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #192
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #128
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_layout_utf8_rest
    add sp, sp, #96
    b .Llaxis_reader_layout_text_next_body_return
.Llaxis_reader_layout_text_next_leeeeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #240
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_text_next_leeeeeef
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
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #2048
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_layout_utf8_rest
    add sp, sp, #96
    b .Llaxis_reader_layout_text_next_body_return
.Llaxis_reader_layout_text_next_leeeeeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #245
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_text_next_leeeeeeef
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
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #1, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_layout_utf8_rest
    add sp, sp, #96
    b .Llaxis_reader_layout_text_next_body_return
.Llaxis_reader_layout_text_next_leeeeeeef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_layout_text_next_body_return
.Llaxis_reader_layout_text_next_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_layout_text_next, .-laxis_reader_layout_text_next
.p2align 2
.global laxis_reader_layout_text_walk
.type laxis_reader_layout_text_walk,%function
laxis_reader_layout_text_walk:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_layout_text_walk_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_text_walk_f
    movz x0, #1
    b .Llaxis_reader_layout_text_walk_body_return
.Llaxis_reader_layout_text_walk_f:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_text_walk_ef
    movz x0, #0
    b .Llaxis_reader_layout_text_walk_body_return
.Llaxis_reader_layout_text_walk_ef:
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
    bl laxis_reader_layout_text_next
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_text_walk_eelf
    movz x0, #0
    b .Llaxis_reader_layout_text_walk_body_return
.Llaxis_reader_layout_text_walk_eelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    lsr x0, x0, #21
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
    b .Llaxis_reader_layout_text_walk_body
.Llaxis_reader_layout_text_walk_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_layout_text_walk, .-laxis_reader_layout_text_walk
.p2align 2
.global laxis_reader_layout_text_valid
.type laxis_reader_layout_text_valid,%function
laxis_reader_layout_text_valid:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_layout_text_valid_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_quoted_text
    add sp, sp, #32
    cbz x0, .Llaxis_reader_layout_text_valid_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_lexeme_length
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_layout_text_walk
    add sp, sp, #64
    b .Llaxis_reader_layout_text_valid_body_return
.Llaxis_reader_layout_text_valid_f:
    movz x0, #0
    b .Llaxis_reader_layout_text_valid_body_return
.Llaxis_reader_layout_text_valid_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_layout_text_valid, .-laxis_reader_layout_text_valid
.p2align 2
.global laxis_reader_layout_text_match
.type laxis_reader_layout_text_match,%function
laxis_reader_layout_text_match:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_layout_text_match_body:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_text_match_f
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_layout_text_match_body_return
.Llaxis_reader_layout_text_match_f:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_text_match_ef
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
    bl laxis_reader_layout_text_next
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_layout_text_match_etlf
    movz x0, #0
    b .Llaxis_reader_layout_text_match_body_return
.Llaxis_reader_layout_text_match_etlf:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #31, lsl #16
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    ldrb w0, [x0, x1]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_layout_text_match_etlef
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
    sub x9, x29, #128
    ldr x0, [x9]
    lsr x0, x0, #21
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
    b .Llaxis_reader_layout_text_match_body
.Llaxis_reader_layout_text_match_etlef:
    movz x0, #0
    b .Llaxis_reader_layout_text_match_body_return
.Llaxis_reader_layout_text_match_ef:
    movz x0, #0
    b .Llaxis_reader_layout_text_match_body_return
.Llaxis_reader_layout_text_match_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_layout_text_match, .-laxis_reader_layout_text_match
.p2align 2
.global laxis_reader_layout_text_equal
.type laxis_reader_layout_text_equal,%function
laxis_reader_layout_text_equal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_layout_text_equal_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_quoted_text
    add sp, sp, #32
    cbz x0, .Llaxis_reader_layout_text_equal_f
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
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_lexeme_length
    add sp, sp, #32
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
    bl laxis_reader_layout_text_match
    add sp, sp, #112
    b .Llaxis_reader_layout_text_equal_body_return
.Llaxis_reader_layout_text_equal_f:
    movz x0, #0
    b .Llaxis_reader_layout_text_equal_body_return
.Llaxis_reader_layout_text_equal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_layout_text_equal, .-laxis_reader_layout_text_equal
.p2align 2
.global laxis_reader_inline_utf8_next
.type laxis_reader_inline_utf8_next,%function
laxis_reader_inline_utf8_next:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_utf8_next_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #128
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_utf8_next_f
    sub x9, x29, #64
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
    bl laxis_reader_layout_text_scalar
    add sp, sp, #32
    b .Llaxis_reader_inline_utf8_next_body_return
.Llaxis_reader_inline_utf8_next_f:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #194
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_utf8_next_ef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_utf8_next_body_return
.Llaxis_reader_inline_utf8_next_ef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #224
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_utf8_next_eef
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
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #192
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #128
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_layout_utf8_rest
    add sp, sp, #96
    b .Llaxis_reader_inline_utf8_next_body_return
.Llaxis_reader_inline_utf8_next_eef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #240
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_utf8_next_eeef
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
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #2048
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_layout_utf8_rest
    add sp, sp, #96
    b .Llaxis_reader_inline_utf8_next_body_return
.Llaxis_reader_inline_utf8_next_eeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #245
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_utf8_next_eeeef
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
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #1, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_layout_utf8_rest
    add sp, sp, #96
    b .Llaxis_reader_inline_utf8_next_body_return
.Llaxis_reader_inline_utf8_next_eeeef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_utf8_next_body_return
.Llaxis_reader_inline_utf8_next_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_utf8_next, .-laxis_reader_inline_utf8_next
.p2align 2
.global laxis_reader_inline_utf8_valid
.type laxis_reader_inline_utf8_valid,%function
laxis_reader_inline_utf8_valid:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_inline_utf8_valid_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_utf8_valid_f
    movz x0, #1
    b .Llaxis_reader_inline_utf8_valid_body_return
.Llaxis_reader_inline_utf8_valid_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_utf8_valid_ef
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
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_inline_utf8_next
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_utf8_valid_etlf
    movz x0, #0
    b .Llaxis_reader_inline_utf8_valid_body_return
.Llaxis_reader_inline_utf8_valid_etlf:
    sub x9, x29, #96
    ldr x0, [x9]
    lsr x0, x0, #21
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_utf8_valid_etlelqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_inline_utf8_valid_etlelqj
.Llaxis_reader_inline_utf8_valid_etlelqf:
    movz x0, #0
.Llaxis_reader_inline_utf8_valid_etlelqj:
    cbz x0, .Llaxis_reader_inline_utf8_valid_etlelf
    movz x0, #0
    b .Llaxis_reader_inline_utf8_valid_body_return
.Llaxis_reader_inline_utf8_valid_etlelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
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
    b .Llaxis_reader_inline_utf8_valid_body
.Llaxis_reader_inline_utf8_valid_ef:
    movz x0, #0
    b .Llaxis_reader_inline_utf8_valid_body_return
.Llaxis_reader_inline_utf8_valid_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_utf8_valid, .-laxis_reader_inline_utf8_valid
.p2align 2
.global laxis_reader_inline_white
.type laxis_reader_inline_white,%function
laxis_reader_inline_white:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_inline_white_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_white_f
    movz x0, #1
    b .Llaxis_reader_inline_white_body_return
.Llaxis_reader_inline_white_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_white_ef
    movz x0, #0
    b .Llaxis_reader_inline_white_body_return
.Llaxis_reader_inline_white_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #14
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_inline_white_body_return
.Llaxis_reader_inline_white_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_white, .-laxis_reader_inline_white
.p2align 2
.global laxis_reader_inline_kind
.type laxis_reader_inline_kind,%function
laxis_reader_inline_kind:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_inline_kind_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_inline_white
    add sp, sp, #16
    cbz x0, .Llaxis_reader_inline_kind_f
    movz x0, #7
    b .Llaxis_reader_inline_kind_body_return
.Llaxis_reader_inline_kind_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #40
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_kind_eqf
    movz x0, #1
    b .Llaxis_reader_inline_kind_eqj
.Llaxis_reader_inline_kind_eqf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #91
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_inline_kind_eqj:
    cbz x0, .Llaxis_reader_inline_kind_ef
    movz x0, #1
    b .Llaxis_reader_inline_kind_body_return
.Llaxis_reader_inline_kind_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #41
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_kind_eeqf
    movz x0, #1
    b .Llaxis_reader_inline_kind_eeqj
.Llaxis_reader_inline_kind_eeqf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #93
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_inline_kind_eeqj:
    cbz x0, .Llaxis_reader_inline_kind_eef
    movz x0, #2
    b .Llaxis_reader_inline_kind_body_return
.Llaxis_reader_inline_kind_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #34
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_kind_eeef
    movz x0, #4
    b .Llaxis_reader_inline_kind_body_return
.Llaxis_reader_inline_kind_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #39
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_kind_eeeeqf
    movz x0, #1
    b .Llaxis_reader_inline_kind_eeeeqj
.Llaxis_reader_inline_kind_eeeeqf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #96
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_kind_eeeeqef
    movz x0, #1
    b .Llaxis_reader_inline_kind_eeeeqej
.Llaxis_reader_inline_kind_eeeeqef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #44
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_inline_kind_eeeeqej:
.Llaxis_reader_inline_kind_eeeeqj:
    cbz x0, .Llaxis_reader_inline_kind_eeeef
    movz x0, #5
    b .Llaxis_reader_inline_kind_body_return
.Llaxis_reader_inline_kind_eeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #59
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_kind_eeeeef
    movz x0, #6
    b .Llaxis_reader_inline_kind_body_return
.Llaxis_reader_inline_kind_eeeeef:
    movz x0, #0
    b .Llaxis_reader_inline_kind_body_return
.Llaxis_reader_inline_kind_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_kind, .-laxis_reader_inline_kind
.p2align 2
.global laxis_reader_inline_comment_end
.type laxis_reader_inline_comment_end,%function
laxis_reader_inline_comment_end:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_inline_comment_end_body:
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_comment_end_lqf
    movz x0, #1
    b .Llaxis_reader_inline_comment_end_lqj
.Llaxis_reader_inline_comment_end_lqf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_inline_comment_end_lqj:
    cbz x0, .Llaxis_reader_inline_comment_end_lf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_inline_comment_end_body_return
.Llaxis_reader_inline_comment_end_lf:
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
    b .Llaxis_reader_inline_comment_end_body
.Llaxis_reader_inline_comment_end_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_comment_end, .-laxis_reader_inline_comment_end
.p2align 2
.global laxis_reader_inline_atom_end
.type laxis_reader_inline_atom_end,%function
laxis_reader_inline_atom_end:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_inline_atom_end_body:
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_atom_end_lqf
    movz x0, #1
    b .Llaxis_reader_inline_atom_end_lqj
.Llaxis_reader_inline_atom_end_lqf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_inline_kind
    add sp, sp, #16
.Llaxis_reader_inline_atom_end_lqj:
    cbz x0, .Llaxis_reader_inline_atom_end_lf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_inline_atom_end_body_return
.Llaxis_reader_inline_atom_end_lf:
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
    b .Llaxis_reader_inline_atom_end_body
.Llaxis_reader_inline_atom_end_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_atom_end, .-laxis_reader_inline_atom_end
.p2align 2
.global laxis_reader_inline_literal_end
.type laxis_reader_inline_literal_end,%function
laxis_reader_inline_literal_end:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_inline_literal_end_body:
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_literal_end_lf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_literal_end_body_return
.Llaxis_reader_inline_literal_end_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #34
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_literal_end_lef
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_inline_literal_end_body_return
.Llaxis_reader_inline_literal_end_lef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #92
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_literal_end_leef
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_literal_end_leetf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_literal_end_body_return
.Llaxis_reader_inline_literal_end_leetf:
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
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_inline_literal_end_body
.Llaxis_reader_inline_literal_end_leef:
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
    b .Llaxis_reader_inline_literal_end_body
.Llaxis_reader_inline_literal_end_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_literal_end, .-laxis_reader_inline_literal_end
.p2align 2
.global laxis_reader_inline_atom_kind
.type laxis_reader_inline_atom_kind,%function
laxis_reader_inline_atom_kind:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_atom_kind_body:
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #35
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_atom_kind_qf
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #64
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_inline_atom_kind_qj
.Llaxis_reader_inline_atom_kind_qf:
    movz x0, #0
.Llaxis_reader_inline_atom_kind_qj:
    cbz x0, .Llaxis_reader_inline_atom_kind_f
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_atom_kind_tf
    movz x0, #5
    b .Llaxis_reader_inline_atom_kind_body_return
.Llaxis_reader_inline_atom_kind_tf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_atom_kind_body_return
.Llaxis_reader_inline_atom_kind_f:
    movz x0, #3
    b .Llaxis_reader_inline_atom_kind_body_return
.Llaxis_reader_inline_atom_kind_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_atom_kind, .-laxis_reader_inline_atom_kind
.p2align 2
.global laxis_reader_inline_event_end
.type laxis_reader_inline_event_end,%function
laxis_reader_inline_event_end:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_inline_event_end_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_event_end_f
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
    bl laxis_reader_inline_atom_end
    add sp, sp, #48
    b .Llaxis_reader_inline_event_end_body_return
.Llaxis_reader_inline_event_end_f:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_event_end_ef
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
    bl laxis_reader_inline_literal_end
    add sp, sp, #48
    b .Llaxis_reader_inline_event_end_body_return
.Llaxis_reader_inline_event_end_ef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_event_end_eef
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
    bl laxis_reader_inline_comment_end
    add sp, sp, #48
    b .Llaxis_reader_inline_event_end_body_return
.Llaxis_reader_inline_event_end_eef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #44
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_event_end_eeeqf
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #64
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_inline_event_end_eeeqj
.Llaxis_reader_inline_event_end_eeeqf:
    movz x0, #0
.Llaxis_reader_inline_event_end_eeeqj:
    cbz x0, .Llaxis_reader_inline_event_end_eeef
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_inline_event_end_body_return
.Llaxis_reader_inline_event_end_eeef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_inline_event_end_body_return
.Llaxis_reader_inline_event_end_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_event_end, .-laxis_reader_inline_event_end
.p2align 2
.global laxis_reader_inline_inside_ignored
.type laxis_reader_inline_inside_ignored,%function
laxis_reader_inline_inside_ignored:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_inside_ignored_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_inside_ignored_f
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_inside_ignored_tf
    movz x0, #0
    b .Llaxis_reader_inline_inside_ignored_body_return
.Llaxis_reader_inline_inside_ignored_tf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_inside_ignored_tef
    movz x0, #0
    b .Llaxis_reader_inline_inside_ignored_body_return
.Llaxis_reader_inline_inside_ignored_tef:
    movz x0, #1
    b .Llaxis_reader_inline_inside_ignored_body_return
.Llaxis_reader_inline_inside_ignored_f:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_inside_ignored_ef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_inside_ignored_etf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_inline_inside_ignored_body_return
.Llaxis_reader_inline_inside_ignored_etf:
    movz x0, #0
    b .Llaxis_reader_inline_inside_ignored_body_return
.Llaxis_reader_inline_inside_ignored_ef:
    movz x0, #0
    b .Llaxis_reader_inline_inside_ignored_body_return
.Llaxis_reader_inline_inside_ignored_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_inside_ignored, .-laxis_reader_inline_inside_ignored
.p2align 2
.global laxis_reader_inline_scan_events
.type laxis_reader_inline_scan_events,%function
laxis_reader_inline_scan_events:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_inline_scan_events_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_scan_events_f
    movz x0, #0
    b .Llaxis_reader_inline_scan_events_body_return
.Llaxis_reader_inline_scan_events_f:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scan_events_ef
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_inline_kind
    add sp, sp, #16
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
    sub x9, x29, #128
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
    bl laxis_reader_inline_event_end
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scan_events_etlllf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scan_events_body_return
.Llaxis_reader_inline_scan_events_etlllf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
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
    bl laxis_reader_inline_inside_ignored
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_scan_events_etlllef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scan_events_body_return
.Llaxis_reader_inline_scan_events_etlllef:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_scan_events_etllleeqf
    movz x0, #1
    b .Llaxis_reader_inline_scan_events_etllleeqj
.Llaxis_reader_inline_scan_events_etllleeqf:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_inline_scan_events_etllleeqj:
    cbz x0, .Llaxis_reader_inline_scan_events_etllleef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    b .Llaxis_reader_inline_scan_events_body
.Llaxis_reader_inline_scan_events_etllleef:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_scan_events_etllleeevf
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_inline_atom_kind
    add sp, sp, #64
    b .Llaxis_reader_inline_scan_events_etllleeevj
.Llaxis_reader_inline_scan_events_etllleeevf:
    sub x9, x29, #128
    ldr x0, [x9]
.Llaxis_reader_inline_scan_events_etllleeevj:
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scan_events_etllleeelf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scan_events_body_return
.Llaxis_reader_inline_scan_events_etllleeelf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_push
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_scan_events_etllleeelef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scan_events_body_return
.Llaxis_reader_inline_scan_events_etllleeelef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    b .Llaxis_reader_inline_scan_events_body
.Llaxis_reader_inline_scan_events_ef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scan_events_body_return
.Llaxis_reader_inline_scan_events_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_scan_events, .-laxis_reader_inline_scan_events
.p2align 2
.global laxis_reader_inline_lex
.type laxis_reader_inline_lex,%function
laxis_reader_inline_lex:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_lex_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_lexeme_length
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_lex_lqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_lex_lqtf
    movz x0, #0
    b .Llaxis_reader_inline_lex_lqtj
.Llaxis_reader_inline_lex_lqtf:
    movz x0, #0
    movk x0, #1, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_lex_lqtef
    movz x0, #0
    b .Llaxis_reader_inline_lex_lqtej
.Llaxis_reader_inline_lex_lqtef:
    movz x0, #1
.Llaxis_reader_inline_lex_lqtej:
.Llaxis_reader_inline_lex_lqtj:
    b .Llaxis_reader_inline_lex_lqj
.Llaxis_reader_inline_lex_lqf:
    movz x0, #0
.Llaxis_reader_inline_lex_lqj:
    cbz x0, .Llaxis_reader_inline_lex_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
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
    bl laxis_reader_inline_utf8_valid
    add sp, sp, #80
    cbz x0, .Llaxis_reader_inline_lex_ltf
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
    sub x9, x29, #80
    ldr x0, [x9]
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
    bl laxis_reader_inline_scan_events
    add sp, sp, #96
    b .Llaxis_reader_inline_lex_body_return
.Llaxis_reader_inline_lex_ltf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_lex_body_return
.Llaxis_reader_inline_lex_lf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_lex_body_return
.Llaxis_reader_inline_lex_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_lex, .-laxis_reader_inline_lex
.p2align 2
.global laxis_reader_inline_append_link
.type laxis_reader_inline_append_link,%function
laxis_reader_inline_append_link:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_append_link_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_append_link_qf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_node_set
    add sp, sp, #64
    b .Llaxis_reader_inline_append_link_qj
.Llaxis_reader_inline_append_link_qf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #9
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_node_set
    add sp, sp, #64
.Llaxis_reader_inline_append_link_qj:
    cbz x0, .Llaxis_reader_inline_append_link_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_append_link_body_return
.Llaxis_reader_inline_append_link_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_node_set
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_append_link_ef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_append_link_body_return
.Llaxis_reader_inline_append_link_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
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
    bl laxis_inline_node_set
    add sp, sp, #64
    b .Llaxis_reader_inline_append_link_body_return
.Llaxis_reader_inline_append_link_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_append_link, .-laxis_reader_inline_append_link
.p2align 2
.global laxis_reader_inline_set_fields
.type laxis_reader_inline_set_fields,%function
laxis_reader_inline_set_fields:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_inline_set_fields_body:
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_node_set
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_set_fields_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_set_fields_body_return
.Llaxis_reader_inline_set_fields_f:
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_node_set
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_set_fields_ef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_set_fields_body_return
.Llaxis_reader_inline_set_fields_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_node_set
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_set_fields_eef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_set_fields_body_return
.Llaxis_reader_inline_set_fields_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_node_set
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_set_fields_eeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_set_fields_body_return
.Llaxis_reader_inline_set_fields_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_node_set
    add sp, sp, #64
    b .Llaxis_reader_inline_set_fields_body_return
.Llaxis_reader_inline_set_fields_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_set_fields, .-laxis_reader_inline_set_fields
.p2align 2
.global laxis_reader_inline_append_node
.type laxis_reader_inline_append_node,%function
laxis_reader_inline_append_node:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_inline_append_node_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_inline_node_new
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_append_node_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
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
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    ldr x9, [sp], #16
    and x0, x9, x0
    cbz x0, .Llaxis_reader_inline_append_node_ltllqcbbbbbbalf
    movz x0, #2
    b .Llaxis_reader_inline_append_node_ltllqcbbbbbbalj
.Llaxis_reader_inline_append_node_ltllqcbbbbbbalf:
    movz x0, #0
.Llaxis_reader_inline_append_node_ltllqcbbbbbbalj:
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_append_node_ltllqcbbbbbbarf
    movz x0, #0
    b .Llaxis_reader_inline_append_node_ltllqcbbbbbbarj
.Llaxis_reader_inline_append_node_ltllqcbbbbbbarf:
    movz x0, #1
.Llaxis_reader_inline_append_node_ltllqcbbbbbbarj:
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
    bl laxis_reader_inline_set_fields
    add sp, sp, #112
    cbz x0, .Llaxis_reader_inline_append_node_ltllf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_append_node_body_return
.Llaxis_reader_inline_append_node_ltllf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_node_set
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_append_node_ltllef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_append_node_body_return
.Llaxis_reader_inline_append_node_ltllef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_node_set
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_append_node_ltlleef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_append_node_body_return
.Llaxis_reader_inline_append_node_ltlleef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_node_set
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_append_node_ltlleeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_append_node_body_return
.Llaxis_reader_inline_append_node_ltlleeef:
    sub x9, x29, #16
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
    bl laxis_reader_inline_append_link
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_append_node_ltlleeeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_append_node_body_return
.Llaxis_reader_inline_append_node_ltlleeeef:
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_inline_append_node_body_return
.Llaxis_reader_inline_append_node_lf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_append_node_body_return
.Llaxis_reader_inline_append_node_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_append_node, .-laxis_reader_inline_append_node
.p2align 2
.global laxis_reader_inline_mark_pending
.type laxis_reader_inline_mark_pending,%function
laxis_reader_inline_mark_pending:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_inline_mark_pending_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    movz x0, #4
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    and x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_node_set
    add sp, sp, #64
    b .Llaxis_reader_inline_mark_pending_body_return
.Llaxis_reader_inline_mark_pending_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_mark_pending, .-laxis_reader_inline_mark_pending
.p2align 2
.global laxis_reader_inline_close_node
.type laxis_reader_inline_close_node,%function
laxis_reader_inline_close_node:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_close_node_body:
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_close_node_f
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    and x0, x9, x0
    cbz x0, .Llaxis_reader_inline_close_node_tlqf
    movz x0, #0
    b .Llaxis_reader_inline_close_node_tlqj
.Llaxis_reader_inline_close_node_tlqf:
    sub x9, x29, #48
    ldr x0, [x9]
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
    bl laxis_inline_node_get
    add sp, sp, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_inline_close_node_tlqj:
    cbz x0, .Llaxis_reader_inline_close_node_tlf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_node_set
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_close_node_tltf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_close_node_body_return
.Llaxis_reader_inline_close_node_tltf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    and x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_node_set
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_close_node_tltef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_close_node_body_return
.Llaxis_reader_inline_close_node_tltef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    b .Llaxis_reader_inline_close_node_body_return
.Llaxis_reader_inline_close_node_tlf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_close_node_body_return
.Llaxis_reader_inline_close_node_f:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_close_node_body_return
.Llaxis_reader_inline_close_node_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_close_node, .-laxis_reader_inline_close_node
.p2align 2
.global laxis_reader_inline_pending_clear
.type laxis_reader_inline_pending_clear,%function
laxis_reader_inline_pending_clear:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_inline_pending_clear_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_pending_clear_f
    movz x0, #1
    b .Llaxis_reader_inline_pending_clear_body_return
.Llaxis_reader_inline_pending_clear_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_pending_clear_ef
    movz x0, #0
    b .Llaxis_reader_inline_pending_clear_body_return
.Llaxis_reader_inline_pending_clear_ef:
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    and x0, x9, x0
    cbz x0, .Llaxis_reader_inline_pending_clear_eef
    movz x0, #0
    b .Llaxis_reader_inline_pending_clear_body_return
.Llaxis_reader_inline_pending_clear_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    sub sp, x29, #32
    b .Llaxis_reader_inline_pending_clear_body
.Llaxis_reader_inline_pending_clear_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_pending_clear, .-laxis_reader_inline_pending_clear
.p2align 2
.global laxis_reader_inline_finish_tree
.type laxis_reader_inline_finish_tree,%function
laxis_reader_inline_finish_tree:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_inline_finish_tree_body:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_finish_tree_qf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_pending_clear
    add sp, sp, #32
    b .Llaxis_reader_inline_finish_tree_qj
.Llaxis_reader_inline_finish_tree_qf:
    movz x0, #0
.Llaxis_reader_inline_finish_tree_qj:
    cbz x0, .Llaxis_reader_inline_finish_tree_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    and x0, x9, x0
    cbz x0, .Llaxis_reader_inline_finish_tree_tf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_finish_tree_body_return
.Llaxis_reader_inline_finish_tree_tf:
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_inline_finish_tree_body_return
.Llaxis_reader_inline_finish_tree_f:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_finish_tree_body_return
.Llaxis_reader_inline_finish_tree_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_finish_tree, .-laxis_reader_inline_finish_tree
.p2align 2
.global laxis_reader_inline_tree_events
.type laxis_reader_inline_tree_events,%function
laxis_reader_inline_tree_events:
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
.Llaxis_reader_inline_tree_events_body:
    sub x9, x29, #48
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
    bl laxis_inline_event
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_tree_events_lf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16383
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_finish_tree
    add sp, sp, #48
    b .Llaxis_reader_inline_tree_events_body_return
.Llaxis_reader_inline_tree_events_lf:
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_tree_events_lef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_tree_events_body_return
.Llaxis_reader_inline_tree_events_lef:
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_tree_events_leef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_mark_pending
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_tree_events_leetf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_tree_events_body_return
.Llaxis_reader_inline_tree_events_leetf:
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
    b .Llaxis_reader_inline_tree_events_body
.Llaxis_reader_inline_tree_events_leef:
    sub x9, x29, #48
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
    bl laxis_inline_event
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_event
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_tree_events_leeellf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_inline_close_node
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_tree_events_leeelltlf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_tree_events_body_return
.Llaxis_reader_inline_tree_events_leeelltlf:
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
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16384
    ldr x9, [sp], #16
    sub x0, x9, x0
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
    b .Llaxis_reader_inline_tree_events_body
.Llaxis_reader_inline_tree_events_leeellf:
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_tree_events_leeellef
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #32, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_tree_events_leeelletf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #160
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
    bl laxis_arena_lexeme_length
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #40
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_tree_events_leeellettvcbbbbbaf
    movz x0, #41
    b .Llaxis_reader_inline_tree_events_leeellettvcbbbbbaj
.Llaxis_reader_inline_tree_events_leeellettvcbbbbbaf:
    movz x0, #93
.Llaxis_reader_inline_tree_events_leeellettvcbbbbbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_inline_append_node
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_tree_events_leeellettlf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_tree_events_body_return
.Llaxis_reader_inline_tree_events_leeellettlf:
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
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16384
    ldr x9, [sp], #16
    add x0, x9, x0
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
    b .Llaxis_reader_inline_tree_events_body
.Llaxis_reader_inline_tree_events_leeelletf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_tree_events_body_return
.Llaxis_reader_inline_tree_events_leeellef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_inline_append_node
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_tree_events_leeelleelf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_tree_events_body_return
.Llaxis_reader_inline_tree_events_leeelleelf:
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
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_tree_events_leeelleelecbbbbbbaqf
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_inline_tree_events_leeelleelecbbbbbbaqj
.Llaxis_reader_inline_tree_events_leeelleelecbbbbbbaqf:
    movz x0, #0
.Llaxis_reader_inline_tree_events_leeelleelecbbbbbbaqj:
    cbz x0, .Llaxis_reader_inline_tree_events_leeelleelecbbbbbbaf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16383
    ldr x9, [sp], #16
    and x0, x9, x0
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_inline_tree_events_leeelleelecbbbbbbaj
.Llaxis_reader_inline_tree_events_leeelleelecbbbbbbaf:
    sub x9, x29, #112
    ldr x0, [x9]
.Llaxis_reader_inline_tree_events_leeelleelecbbbbbbaj:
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
    b .Llaxis_reader_inline_tree_events_body
.Llaxis_reader_inline_tree_events_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_tree_events, .-laxis_reader_inline_tree_events
.p2align 2
.global laxis_reader_inline_tree
.type laxis_reader_inline_tree,%function
laxis_reader_inline_tree:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_inline_tree_body:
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
    bl laxis_reader_inline_lex
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_tree_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_tree_body_return
.Llaxis_reader_inline_tree_f:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_inline_node_new
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_tree_ef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    movz x0, #0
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
    bl laxis_arena_lexeme_length
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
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
    bl laxis_reader_inline_set_fields
    add sp, sp, #112
    cbz x0, .Llaxis_reader_inline_tree_etf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_tree_body_return
.Llaxis_reader_inline_tree_etf:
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
    movz x0, #1
    str x0, [sp, #-16]!
    movz x0, #16384
    str x0, [sp, #-16]!
    sub x9, x29, #80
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
    bl laxis_reader_inline_tree_events
    add sp, sp, #128
    b .Llaxis_reader_inline_tree_body_return
.Llaxis_reader_inline_tree_ef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_tree_body_return
.Llaxis_reader_inline_tree_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_tree, .-laxis_reader_inline_tree
.p2align 2
.global laxis_reader_inline_token
.type laxis_reader_inline_token,%function
laxis_reader_inline_token:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_token_body:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_token_f
    sub x9, x29, #48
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_token_tqf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    and x0, x9, x0
    cbz x0, .Llaxis_reader_inline_token_tqtf
    movz x0, #0
    b .Llaxis_reader_inline_token_tqtj
.Llaxis_reader_inline_token_tqtf:
    movz x0, #1
.Llaxis_reader_inline_token_tqtj:
    b .Llaxis_reader_inline_token_tqj
.Llaxis_reader_inline_token_tqf:
    movz x0, #0
.Llaxis_reader_inline_token_tqj:
    cbz x0, .Llaxis_reader_inline_token_tf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #11
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_token_ttlf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_inline_token_body_return
.Llaxis_reader_inline_token_ttlf:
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_copy_text
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_token_ttlelf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_token_body_return
.Llaxis_reader_inline_token_ttlelf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #11
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_inline_node_set
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_token_ttlelef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_token_body_return
.Llaxis_reader_inline_token_ttlelef:
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_inline_token_body_return
.Llaxis_reader_inline_token_tf:
    movz x0, #0
    b .Llaxis_reader_inline_token_body_return
.Llaxis_reader_inline_token_f:
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_inline_token_body_return
.Llaxis_reader_inline_token_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_token, .-laxis_reader_inline_token
.p2align 2
.global laxis_reader_inline_nth_child
.type laxis_reader_inline_nth_child,%function
laxis_reader_inline_nth_child:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_inline_nth_child_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_nth_child_f
    movz x0, #0
    b .Llaxis_reader_inline_nth_child_body_return
.Llaxis_reader_inline_nth_child_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_nth_child_ef
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_inline_nth_child_body_return
.Llaxis_reader_inline_nth_child_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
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
    b .Llaxis_reader_inline_nth_child_body
.Llaxis_reader_inline_nth_child_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_nth_child, .-laxis_reader_inline_nth_child
.p2align 2
.global laxis_reader_inline_child
.type laxis_reader_inline_child,%function
laxis_reader_inline_child:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_inline_child_body:
    sub x9, x29, #16
    ldr x0, [x9]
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_nth_child
    add sp, sp, #48
    b .Llaxis_reader_inline_child_body_return
.Llaxis_reader_inline_child_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_child, .-laxis_reader_inline_child
.p2align 2
.global laxis_reader_inline_head
.type laxis_reader_inline_head,%function
laxis_reader_inline_head:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_head_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_child
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_inline_token
    add sp, sp, #64
    b .Llaxis_reader_inline_head_body_return
.Llaxis_reader_inline_head_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_head, .-laxis_reader_inline_head
.p2align 2
.global laxis_reader_inline_same_loop
.type laxis_reader_inline_same_loop,%function
laxis_reader_inline_same_loop:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_inline_same_loop_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_same_loop_f
    movz x0, #1
    b .Llaxis_reader_inline_same_loop_body_return
.Llaxis_reader_inline_same_loop_f:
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
    bl laxis_arena_lexeme_byte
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_same_loop_ef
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
    b .Llaxis_reader_inline_same_loop_body
.Llaxis_reader_inline_same_loop_ef:
    movz x0, #0
    b .Llaxis_reader_inline_same_loop_body_return
.Llaxis_reader_inline_same_loop_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_same_loop, .-laxis_reader_inline_same_loop
.p2align 2
.global laxis_reader_inline_same
.type laxis_reader_inline_same,%function
laxis_reader_inline_same:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_inline_same_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_lexeme_length
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_same_lf
    movz x0, #0
    b .Llaxis_reader_inline_same_body_return
.Llaxis_reader_inline_same_lf:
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
    bl laxis_arena_lexeme_length
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_same_lef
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
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_inline_same_loop
    add sp, sp, #80
    b .Llaxis_reader_inline_same_body_return
.Llaxis_reader_inline_same_lef:
    movz x0, #0
    b .Llaxis_reader_inline_same_body_return
.Llaxis_reader_inline_same_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_same, .-laxis_reader_inline_same
.p2align 2
.global laxis_reader_inline_local_member
.type laxis_reader_inline_local_member,%function
laxis_reader_inline_local_member:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_inline_local_member_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_local_member_f
    movz x0, #0
    b .Llaxis_reader_inline_local_member_body_return
.Llaxis_reader_inline_local_member_f:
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
    bl laxis_reader_inline_same
    add sp, sp, #48
    cbz x0, .Llaxis_reader_inline_local_member_ef
    movz x0, #1
    b .Llaxis_reader_inline_local_member_body_return
.Llaxis_reader_inline_local_member_ef:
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
    b .Llaxis_reader_inline_local_member_body
.Llaxis_reader_inline_local_member_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_local_member, .-laxis_reader_inline_local_member
.p2align 2
.global laxis_reader_inline_lower
.type laxis_reader_inline_lower,%function
laxis_reader_inline_lower:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_inline_lower_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #97
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_lower_f
    movz x0, #0
    b .Llaxis_reader_inline_lower_body_return
.Llaxis_reader_inline_lower_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #123
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_inline_lower_body_return
.Llaxis_reader_inline_lower_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_lower, .-laxis_reader_inline_lower
.p2align 2
.global laxis_reader_inline_identifier_tail
.type laxis_reader_inline_identifier_tail,%function
laxis_reader_inline_identifier_tail:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_identifier_tail_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_identifier_tail_f
    movz x0, #1
    b .Llaxis_reader_inline_identifier_tail_body_return
.Llaxis_reader_inline_identifier_tail_f:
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_inline_lower
    add sp, sp, #16
    cbz x0, .Llaxis_reader_inline_identifier_tail_elqf
    movz x0, #1
    b .Llaxis_reader_inline_identifier_tail_elqj
.Llaxis_reader_inline_identifier_tail_elqf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_identifier_tail_elqeqf
    movz x0, #0
    b .Llaxis_reader_inline_identifier_tail_elqeqj
.Llaxis_reader_inline_identifier_tail_elqeqf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #58
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_inline_identifier_tail_elqeqj:
    cbz x0, .Llaxis_reader_inline_identifier_tail_elqef
    movz x0, #1
    b .Llaxis_reader_inline_identifier_tail_elqej
.Llaxis_reader_inline_identifier_tail_elqef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #45
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_identifier_tail_elqeef
    movz x0, #1
    b .Llaxis_reader_inline_identifier_tail_elqeej
.Llaxis_reader_inline_identifier_tail_elqeef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #63
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_identifier_tail_elqeeef
    movz x0, #1
    b .Llaxis_reader_inline_identifier_tail_elqeeej
.Llaxis_reader_inline_identifier_tail_elqeeef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #33
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_inline_identifier_tail_elqeeej:
.Llaxis_reader_inline_identifier_tail_elqeej:
.Llaxis_reader_inline_identifier_tail_elqej:
.Llaxis_reader_inline_identifier_tail_elqj:
    cbz x0, .Llaxis_reader_inline_identifier_tail_elf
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
    b .Llaxis_reader_inline_identifier_tail_body
.Llaxis_reader_inline_identifier_tail_elf:
    movz x0, #0
    b .Llaxis_reader_inline_identifier_tail_body_return
.Llaxis_reader_inline_identifier_tail_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_identifier_tail, .-laxis_reader_inline_identifier_tail
.p2align 2
.global laxis_reader_inline_names_from
.type laxis_reader_inline_names_from,%function
laxis_reader_inline_names_from:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_inline_names_from_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_names_from_f
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_inline_names_from_body_return
.Llaxis_reader_inline_names_from_f:
    sub x9, x29, #80
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_inline_names_from_evf
    sub x9, x29, #48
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_names_from_evtqf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_names_from_evtqtf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_inline_names_from_evtqtj
.Llaxis_reader_inline_names_from_evtqtf:
    movz x0, #0
.Llaxis_reader_inline_names_from_evtqtj:
    b .Llaxis_reader_inline_names_from_evtqj
.Llaxis_reader_inline_names_from_evtqf:
    movz x0, #0
.Llaxis_reader_inline_names_from_evtqj:
    cbz x0, .Llaxis_reader_inline_names_from_evtf
    sub x9, x29, #48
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
    bl laxis_reader_inline_child
    add sp, sp, #48
    b .Llaxis_reader_inline_names_from_evtj
.Llaxis_reader_inline_names_from_evtf:
    movz x0, #0
.Llaxis_reader_inline_names_from_evtj:
    b .Llaxis_reader_inline_names_from_evj
.Llaxis_reader_inline_names_from_evf:
    sub x9, x29, #64
    ldr x0, [x9]
.Llaxis_reader_inline_names_from_evj:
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
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_inline_token
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_value_name
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_names_from_ellf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_local_member
    add sp, sp, #48
    cbz x0, .Llaxis_reader_inline_names_from_elltf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_names_from_body_return
.Llaxis_reader_inline_names_from_elltf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_arena_cons
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_names_from_elltelf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_names_from_body_return
.Llaxis_reader_inline_names_from_elltelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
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
    b .Llaxis_reader_inline_names_from_body
.Llaxis_reader_inline_names_from_ellf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_names_from_body_return
.Llaxis_reader_inline_names_from_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_names_from, .-laxis_reader_inline_names_from
.p2align 2
.global laxis_reader_inline_merge_locals
.type laxis_reader_inline_merge_locals,%function
laxis_reader_inline_merge_locals:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_inline_merge_locals_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_merge_locals_f
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_inline_merge_locals_body_return
.Llaxis_reader_inline_merge_locals_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_merge_locals_ef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_merge_locals_body_return
.Llaxis_reader_inline_merge_locals_ef:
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
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_local_member
    add sp, sp, #48
    cbz x0, .Llaxis_reader_inline_merge_locals_eelf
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
    b .Llaxis_reader_inline_merge_locals_body
.Llaxis_reader_inline_merge_locals_eelf:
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
    bl laxis_arena_cons
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_merge_locals_eelelf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_merge_locals_body_return
.Llaxis_reader_inline_merge_locals_eelelf:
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_inline_merge_locals_body
.Llaxis_reader_inline_merge_locals_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_merge_locals, .-laxis_reader_inline_merge_locals
.p2align 2
.global laxis_reader_inline_declaration
.type laxis_reader_inline_declaration,%function
laxis_reader_inline_declaration:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_inline_declaration_body:
    sub x9, x29, #48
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_declaration_qf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_inline_declaration_qj
.Llaxis_reader_inline_declaration_qf:
    movz x0, #0
.Llaxis_reader_inline_declaration_qj:
    cbz x0, .Llaxis_reader_inline_declaration_f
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
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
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
    bl laxis_reader_inline_names_from
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_merge_locals
    add sp, sp, #48
    b .Llaxis_reader_inline_declaration_body_return
.Llaxis_reader_inline_declaration_f:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_declaration_body_return
.Llaxis_reader_inline_declaration_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_declaration, .-laxis_reader_inline_declaration
.p2align 2
.global laxis_reader_inline_definition_check
.type laxis_reader_inline_definition_check,%function
laxis_reader_inline_definition_check:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_inline_definition_check_body:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_definition_check_f
    sub x9, x29, #48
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_definition_check_tqf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    and x0, x9, x0
    cbz x0, .Llaxis_reader_inline_definition_check_tqtf
    movz x0, #0
    b .Llaxis_reader_inline_definition_check_tqtj
.Llaxis_reader_inline_definition_check_tqtf:
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_inline_definition_check_tqtj:
    b .Llaxis_reader_inline_definition_check_tqj
.Llaxis_reader_inline_definition_check_tqf:
    movz x0, #0
.Llaxis_reader_inline_definition_check_tqj:
    cbz x0, .Llaxis_reader_inline_definition_check_tf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_child
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_inline_token
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_definition_check_ttlf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_definition_check_body_return
.Llaxis_reader_inline_definition_check_ttlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_same
    add sp, sp, #48
    cbz x0, .Llaxis_reader_inline_definition_check_ttlef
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
    bl laxis_reader_inline_head
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_definition_check_ttletlf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_definition_check_body_return
.Llaxis_reader_inline_definition_check_ttletlf:
    sub x9, x29, #96
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_inline_definition_check_ttletlef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_global_declaration
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_definition_check_ttletletf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_definition_check_body_return
.Llaxis_reader_inline_definition_check_ttletletf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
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
    b .Llaxis_reader_inline_definition_check_body
.Llaxis_reader_inline_definition_check_ttletlef:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_definition_check_ttletleeqf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_definition_check_ttletleeqtqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_definition_check_ttletleeqtqdata
    mov x3, #4
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_definition_check_ttletleeqtqdata:
.byte 100
.byte 101
.byte 102
.byte 110
.popsection
    cbz x0, .Llaxis_reader_inline_definition_check_ttletleeqtf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    and x0, x9, x0
    cbz x0, .Llaxis_reader_inline_definition_check_ttletleeqttf
    movz x0, #3
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_inline_definition_check_ttletleeqttj
.Llaxis_reader_inline_definition_check_ttletleeqttf:
    movz x0, #0
.Llaxis_reader_inline_definition_check_ttletleeqttj:
    b .Llaxis_reader_inline_definition_check_ttletleeqtj
.Llaxis_reader_inline_definition_check_ttletleeqtf:
    movz x0, #0
.Llaxis_reader_inline_definition_check_ttletleeqtj:
    b .Llaxis_reader_inline_definition_check_ttletleeqj
.Llaxis_reader_inline_definition_check_ttletleeqf:
    movz x0, #0
.Llaxis_reader_inline_definition_check_ttletleeqj:
    cbz x0, .Llaxis_reader_inline_definition_check_ttletleef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    stur x6, [x29, #-112]
    sub sp, x29, #112
    b .Llaxis_reader_inline_definition_check_body
.Llaxis_reader_inline_definition_check_ttletleef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_definition_check_body_return
.Llaxis_reader_inline_definition_check_ttlef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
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
    b .Llaxis_reader_inline_definition_check_body
.Llaxis_reader_inline_definition_check_tf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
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
    b .Llaxis_reader_inline_definition_check_body
.Llaxis_reader_inline_definition_check_f:
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_inline_definition_check_body_return
.Llaxis_reader_inline_definition_check_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_definition_check, .-laxis_reader_inline_definition_check
.p2align 2
.global laxis_reader_inline_scope_step
.type laxis_reader_inline_scope_step,%function
laxis_reader_inline_scope_step:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_inline_scope_step_body:
    sub x9, x29, #48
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_scope_step_qf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    and x0, x9, x0
    cbz x0, .Llaxis_reader_inline_scope_step_qtf
    movz x0, #0
    b .Llaxis_reader_inline_scope_step_qtj
.Llaxis_reader_inline_scope_step_qtf:
    movz x0, #1
.Llaxis_reader_inline_scope_step_qtj:
    b .Llaxis_reader_inline_scope_step_qj
.Llaxis_reader_inline_scope_step_qf:
    movz x0, #0
.Llaxis_reader_inline_scope_step_qj:
    cbz x0, .Llaxis_reader_inline_scope_step_f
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
    bl laxis_reader_inline_head
    add sp, sp, #64
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scope_step_tlf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_opaque_form
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_scope_step_tltlf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scope_step_body_return
.Llaxis_reader_inline_scope_step_tltlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_scope_step_tltleqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_scope_step_tltleqdata
    mov x3, #4
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_scope_step_tltleqdata:
.byte 100
.byte 101
.byte 102
.byte 110
.popsection
    cbz x0, .Llaxis_reader_inline_scope_step_tltlef
    sub x9, x29, #48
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_scope_step_tltletqf
    movz x0, #2
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scope_step_tltletqtf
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
    sub x9, x29, #48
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
    bl laxis_reader_inline_child
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_inline_token
    add sp, sp, #64
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_value_name
    add sp, sp, #32
    b .Llaxis_reader_inline_scope_step_tltletqtj
.Llaxis_reader_inline_scope_step_tltletqtf:
    movz x0, #0
.Llaxis_reader_inline_scope_step_tltletqtj:
    b .Llaxis_reader_inline_scope_step_tltletqj
.Llaxis_reader_inline_scope_step_tltletqf:
    movz x0, #0
.Llaxis_reader_inline_scope_step_tltletqj:
    cbz x0, .Llaxis_reader_inline_scope_step_tltletf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    bl laxis_reader_inline_child
    add sp, sp, #48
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
    bl laxis_reader_inline_declaration
    add sp, sp, #96
    b .Llaxis_reader_inline_scope_step_body_return
.Llaxis_reader_inline_scope_step_tltletf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scope_step_body_return
.Llaxis_reader_inline_scope_step_tltlef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_binding_form
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_scope_step_tltleef
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scope_step_tltleetf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_child
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_scope_step_tltleettcbbbbadata
    add x2, x2, :lo12:.Llaxis_reader_inline_scope_step_tltleettcbbbbadata
    mov x3, #3
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_scope_step_tltleettcbbbbadata:
.byte 108
.byte 101
.byte 116
.popsection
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
    bl laxis_reader_inline_declaration
    add sp, sp, #96
    b .Llaxis_reader_inline_scope_step_body_return
.Llaxis_reader_inline_scope_step_tltleetf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scope_step_body_return
.Llaxis_reader_inline_scope_step_tltleef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_scope_step_tltleeeqqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_scope_step_tltleeeqqdata
    mov x3, #2
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_scope_step_tltleeeqqdata:
.byte 105
.byte 102
.popsection
    cbz x0, .Llaxis_reader_inline_scope_step_tltleeeqf
    movz x0, #1
    b .Llaxis_reader_inline_scope_step_tltleeeqj
.Llaxis_reader_inline_scope_step_tltleeeqf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_scope_step_tltleeeqedata
    add x2, x2, :lo12:.Llaxis_reader_inline_scope_step_tltleeeqedata
    mov x3, #2
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_scope_step_tltleeeqedata:
.byte 100
.byte 111
.popsection
.Llaxis_reader_inline_scope_step_tltleeeqj:
    cbz x0, .Llaxis_reader_inline_scope_step_tltleeef
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scope_step_tltleeetqf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_scope_step_tltleeetqtqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_scope_step_tltleeetqtqdata
    mov x3, #2
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_scope_step_tltleeetqtqdata:
.byte 105
.byte 102
.popsection
    cbz x0, .Llaxis_reader_inline_scope_step_tltleeetqtf
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_inline_scope_step_tltleeetqtj
.Llaxis_reader_inline_scope_step_tltleeetqtf:
    movz x0, #1
.Llaxis_reader_inline_scope_step_tltleeetqtj:
    b .Llaxis_reader_inline_scope_step_tltleeetqj
.Llaxis_reader_inline_scope_step_tltleeetqf:
    movz x0, #0
.Llaxis_reader_inline_scope_step_tltleeetqj:
    cbz x0, .Llaxis_reader_inline_scope_step_tltleeetf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_inline_scope_step_body_return
.Llaxis_reader_inline_scope_step_tltleeetf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scope_step_body_return
.Llaxis_reader_inline_scope_step_tltleeef:
    sub x9, x29, #112
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_inline_scope_step_tltleeeeqf
    movz x0, #0
    b .Llaxis_reader_inline_scope_step_tltleeeeqj
.Llaxis_reader_inline_scope_step_tltleeeeqf:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scope_step_tltleeeeqef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_local_member
    add sp, sp, #48
    cbz x0, .Llaxis_reader_inline_scope_step_tltleeeeqetf
    movz x0, #0
    b .Llaxis_reader_inline_scope_step_tltleeeeqetj
.Llaxis_reader_inline_scope_step_tltleeeeqetf:
    movz x0, #1
.Llaxis_reader_inline_scope_step_tltleeeeqetj:
    b .Llaxis_reader_inline_scope_step_tltleeeeqej
.Llaxis_reader_inline_scope_step_tltleeeeqef:
    movz x0, #0
.Llaxis_reader_inline_scope_step_tltleeeeqej:
.Llaxis_reader_inline_scope_step_tltleeeeqj:
    cbz x0, .Llaxis_reader_inline_scope_step_tltleeeef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_ordinary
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
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    movz x0, #7
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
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
    bl laxis_reader_inline_definition_check
    add sp, sp, #112
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_inline_scope_step_tltleeeetllqrf
    movz x0, #0
    b .Llaxis_reader_inline_scope_step_tltleeeetllqrj
.Llaxis_reader_inline_scope_step_tltleeeetllqrf:
    movz x0, #1
.Llaxis_reader_inline_scope_step_tltleeeetllqrj:
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_scope_step_tltleeeetllf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_inline_scope_step_body_return
.Llaxis_reader_inline_scope_step_tltleeeetllf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scope_step_body_return
.Llaxis_reader_inline_scope_step_tltleeeef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scope_step_body_return
.Llaxis_reader_inline_scope_step_tlf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scope_step_body_return
.Llaxis_reader_inline_scope_step_f:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scope_step_body_return
.Llaxis_reader_inline_scope_step_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_scope_step, .-laxis_reader_inline_scope_step
.p2align 2
.global laxis_reader_inline_scope_parent
.type laxis_reader_inline_scope_parent,%function
laxis_reader_inline_scope_parent:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_inline_scope_parent_body:
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scope_parent_qf
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_inline_scope_parent_qj
.Llaxis_reader_inline_scope_parent_qf:
    movz x0, #0
.Llaxis_reader_inline_scope_parent_qj:
    cbz x0, .Llaxis_reader_inline_scope_parent_f
    sub x9, x29, #48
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_scope_parent_tlf
    movz x0, #0
    b .Llaxis_reader_inline_scope_parent_body_return
.Llaxis_reader_inline_scope_parent_tlf:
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
    bl laxis_reader_inline_scope_parent
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scope_parent_tlelf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scope_parent_body_return
.Llaxis_reader_inline_scope_parent_tlelf:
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
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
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
    bl laxis_reader_inline_scope_step
    add sp, sp, #112
    b .Llaxis_reader_inline_scope_parent_body_return
.Llaxis_reader_inline_scope_parent_f:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scope_parent_body_return
.Llaxis_reader_inline_scope_parent_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_scope_parent, .-laxis_reader_inline_scope_parent
.p2align 2
.global laxis_reader_inline_scope
.type laxis_reader_inline_scope,%function
laxis_reader_inline_scope:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_inline_scope_body:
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
    movz x0, #128
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_inline_scope_parent
    add sp, sp, #96
    b .Llaxis_reader_inline_scope_body_return
.Llaxis_reader_inline_scope_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_scope, .-laxis_reader_inline_scope
.p2align 2
.global laxis_reader_inline_reserved
.type laxis_reader_inline_reserved,%function
laxis_reader_inline_reserved:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_inline_reserved_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_qdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_qdata
    mov x3, #3
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_qdata:
.byte 110
.byte 105
.byte 108
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_f
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eqdata
    mov x3, #4
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eqdata:
.byte 117
.byte 110
.byte 105
.byte 116
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_ef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeqdata
    mov x3, #4
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeqdata:
.byte 116
.byte 114
.byte 117
.byte 101
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeeqdata
    mov x3, #5
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeeqdata:
.byte 102
.byte 97
.byte 108
.byte 115
.byte 101
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eeef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeeeqdata
    mov x3, #3
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeeeqdata:
.byte 100
.byte 101
.byte 102
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eeeef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeeeeqdata
    mov x3, #4
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeeeeqdata:
.byte 100
.byte 101
.byte 102
.byte 110
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eeeeef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeeeeeqdata
    mov x3, #8
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeeeeeqdata:
.byte 100
.byte 101
.byte 102
.byte 109
.byte 97
.byte 99
.byte 114
.byte 111
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeeeeeeqdata
    mov x3, #8
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeeeeeeqdata:
.byte 100
.byte 101
.byte 102
.byte 99
.byte 108
.byte 97
.byte 115
.byte 115
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeeeeeeeqdata
    mov x3, #10
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeeeeeeeqdata:
.byte 100
.byte 101
.byte 102
.byte 103
.byte 101
.byte 110
.byte 101
.byte 114
.byte 105
.byte 99
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeeeeeeeeqdata
    mov x3, #9
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeeeeeeeeqdata:
.byte 100
.byte 101
.byte 102
.byte 109
.byte 101
.byte 116
.byte 104
.byte 111
.byte 100
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeeeeeeeeeqdata
    mov x3, #6
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeeeeeeeeeqdata:
.byte 108
.byte 97
.byte 109
.byte 98
.byte 100
.byte 97
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeeeeeeeeeeqdata
    mov x3, #2
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeeeeeeeeeeqdata:
.byte 102
.byte 110
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeeeeeeeeeeeqdata
    mov x3, #3
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeeeeeeeeeeeqdata:
.byte 108
.byte 101
.byte 116
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eeeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeeeeeeeeeeeeqdata
    mov x3, #4
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeeeeeeeeeeeeqdata:
.byte 108
.byte 101
.byte 116
.byte 42
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eeeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eeeeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeqdata
    mov x3, #2
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeqdata:
.byte 105
.byte 102
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eeeeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eeeeeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeeqdata
    mov x3, #2
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeeqdata:
.byte 100
.byte 111
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeeeqdata
    mov x3, #5
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeeeqdata:
.byte 113
.byte 117
.byte 111
.byte 116
.byte 101
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeeeeqdata
    mov x3, #10
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeeeeqdata:
.byte 113
.byte 117
.byte 97
.byte 115
.byte 105
.byte 113
.byte 117
.byte 111
.byte 116
.byte 101
.popsection
    cbz x0, .Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_eeeeeeeeeeeeeeeeef:
    movz x0, #0
    b .Llaxis_reader_inline_reserved_body_return
.Llaxis_reader_inline_reserved_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_reserved, .-laxis_reader_inline_reserved
.p2align 2
.global laxis_reader_inline_opaque_form
.type laxis_reader_inline_opaque_form,%function
laxis_reader_inline_opaque_form:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_inline_opaque_form_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_opaque_form_qdata
    add x2, x2, :lo12:.Llaxis_reader_inline_opaque_form_qdata
    mov x3, #5
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_opaque_form_qdata:
.byte 113
.byte 117
.byte 111
.byte 116
.byte 101
.popsection
    cbz x0, .Llaxis_reader_inline_opaque_form_f
    movz x0, #1
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_opaque_form_eqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_opaque_form_eqdata
    mov x3, #10
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_opaque_form_eqdata:
.byte 113
.byte 117
.byte 97
.byte 115
.byte 105
.byte 113
.byte 117
.byte 111
.byte 116
.byte 101
.popsection
    cbz x0, .Llaxis_reader_inline_opaque_form_ef
    movz x0, #1
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_opaque_form_eeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_opaque_form_eeqdata
    mov x3, #7
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_opaque_form_eeqdata:
.byte 117
.byte 110
.byte 113
.byte 117
.byte 111
.byte 116
.byte 101
.popsection
    cbz x0, .Llaxis_reader_inline_opaque_form_eef
    movz x0, #1
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_opaque_form_eeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_opaque_form_eeeqdata
    mov x3, #16
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_opaque_form_eeeqdata:
.byte 117
.byte 110
.byte 113
.byte 117
.byte 111
.byte 116
.byte 101
.byte 45
.byte 115
.byte 112
.byte 108
.byte 105
.byte 99
.byte 105
.byte 110
.byte 103
.popsection
    cbz x0, .Llaxis_reader_inline_opaque_form_eeef
    movz x0, #1
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_opaque_form_eeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_opaque_form_eeeeqdata
    mov x3, #12
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_opaque_form_eeeeqdata:
.byte 115
.byte 121
.byte 110
.byte 116
.byte 97
.byte 120
.byte 45
.byte 113
.byte 117
.byte 111
.byte 116
.byte 101
.popsection
    cbz x0, .Llaxis_reader_inline_opaque_form_eeeef
    movz x0, #1
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_eeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_opaque_form_eeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_opaque_form_eeeeeqdata
    mov x3, #14
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_opaque_form_eeeeeqdata:
.byte 104
.byte 121
.byte 103
.byte 105
.byte 101
.byte 110
.byte 105
.byte 99
.byte 45
.byte 113
.byte 117
.byte 111
.byte 116
.byte 101
.popsection
    cbz x0, .Llaxis_reader_inline_opaque_form_eeeeef
    movz x0, #1
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_eeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_opaque_form_eeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_opaque_form_eeeeeeqdata
    mov x3, #8
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_opaque_form_eeeeeeqdata:
.byte 100
.byte 101
.byte 102
.byte 109
.byte 97
.byte 99
.byte 114
.byte 111
.popsection
    cbz x0, .Llaxis_reader_inline_opaque_form_eeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_eeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_opaque_form_eeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_opaque_form_eeeeeeeqdata
    mov x3, #9
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_opaque_form_eeeeeeeqdata:
.byte 100
.byte 101
.byte 102
.byte 114
.byte 101
.byte 97
.byte 100
.byte 101
.byte 114
.popsection
    cbz x0, .Llaxis_reader_inline_opaque_form_eeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_eeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_opaque_form_eeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_opaque_form_eeeeeeeeqdata
    mov x3, #9
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_opaque_form_eeeeeeeeqdata:
.byte 100
.byte 101
.byte 102
.byte 109
.byte 101
.byte 116
.byte 104
.byte 111
.byte 100
.popsection
    cbz x0, .Llaxis_reader_inline_opaque_form_eeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_eeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_opaque_form_eeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_opaque_form_eeeeeeeeeqdata
    mov x3, #10
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_opaque_form_eeeeeeeeeqdata:
.byte 100
.byte 101
.byte 102
.byte 103
.byte 101
.byte 110
.byte 101
.byte 114
.byte 105
.byte 99
.popsection
    cbz x0, .Llaxis_reader_inline_opaque_form_eeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_eeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_opaque_form_eeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_opaque_form_eeeeeeeeeeqdata
    mov x3, #8
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_opaque_form_eeeeeeeeeeqdata:
.byte 100
.byte 101
.byte 102
.byte 99
.byte 108
.byte 97
.byte 115
.byte 115
.popsection
    cbz x0, .Llaxis_reader_inline_opaque_form_eeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_eeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_opaque_form_eeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_opaque_form_eeeeeeeeeeeqdata
    mov x3, #5
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_opaque_form_eeeeeeeeeeeqdata:
.byte 109
.byte 97
.byte 99
.byte 114
.byte 111
.popsection
    cbz x0, .Llaxis_reader_inline_opaque_form_eeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_eeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_opaque_form_eeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_opaque_form_eeeeeeeeeeeeqdata
    mov x3, #12
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_opaque_form_eeeeeeeeeeeeqdata:
.byte 100
.byte 101
.byte 102
.byte 111
.byte 112
.byte 101
.byte 114
.byte 97
.byte 116
.byte 105
.byte 118
.byte 101
.popsection
    cbz x0, .Llaxis_reader_inline_opaque_form_eeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_eeeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_opaque_form_eeeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_opaque_form_eeeeeeeeeeeeeqdata
    mov x3, #4
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_opaque_form_eeeeeeeeeeeeeqdata:
.byte 108
.byte 101
.byte 116
.byte 42
.popsection
    cbz x0, .Llaxis_reader_inline_opaque_form_eeeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_eeeeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_opaque_form_eeeeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_opaque_form_eeeeeeeeeeeeeeqdata
    mov x3, #10
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_opaque_form_eeeeeeeeeeeeeeqdata:
.byte 108
.byte 101
.byte 116
.byte 45
.byte 118
.byte 97
.byte 108
.byte 117
.byte 101
.byte 115
.popsection
    cbz x0, .Llaxis_reader_inline_opaque_form_eeeeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_eeeeeeeeeeeeeef:
    movz x0, #0
    b .Llaxis_reader_inline_opaque_form_body_return
.Llaxis_reader_inline_opaque_form_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_opaque_form, .-laxis_reader_inline_opaque_form
.p2align 2
.global laxis_reader_inline_binding_form
.type laxis_reader_inline_binding_form,%function
laxis_reader_inline_binding_form:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_inline_binding_form_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_binding_form_qdata
    add x2, x2, :lo12:.Llaxis_reader_inline_binding_form_qdata
    mov x3, #2
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_binding_form_qdata:
.byte 102
.byte 110
.popsection
    cbz x0, .Llaxis_reader_inline_binding_form_f
    movz x0, #1
    b .Llaxis_reader_inline_binding_form_body_return
.Llaxis_reader_inline_binding_form_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_binding_form_eqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_binding_form_eqdata
    mov x3, #6
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_binding_form_eqdata:
.byte 108
.byte 97
.byte 109
.byte 98
.byte 100
.byte 97
.popsection
    cbz x0, .Llaxis_reader_inline_binding_form_ef
    movz x0, #1
    b .Llaxis_reader_inline_binding_form_body_return
.Llaxis_reader_inline_binding_form_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_binding_form_eeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_binding_form_eeqdata
    mov x3, #3
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_binding_form_eeqdata:
.byte 108
.byte 101
.byte 116
.popsection
    cbz x0, .Llaxis_reader_inline_binding_form_eef
    movz x0, #1
    b .Llaxis_reader_inline_binding_form_body_return
.Llaxis_reader_inline_binding_form_eef:
    movz x0, #0
    b .Llaxis_reader_inline_binding_form_body_return
.Llaxis_reader_inline_binding_form_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_binding_form, .-laxis_reader_inline_binding_form
.p2align 2
.global laxis_reader_inline_ordinary
.type laxis_reader_inline_ordinary,%function
laxis_reader_inline_ordinary:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_inline_ordinary_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_qdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_qdata
    mov x3, #1
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_qdata:
.byte 43
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_f
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eqdata
    mov x3, #1
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eqdata:
.byte 45
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_ef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeqdata
    mov x3, #1
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeqdata:
.byte 42
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeqdata
    mov x3, #1
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeqdata:
.byte 47
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeeqdata
    mov x3, #1
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeeqdata:
.byte 61
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeeeqdata
    mov x3, #1
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeeeqdata:
.byte 60
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeeeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeeeeqdata
    mov x3, #1
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeeeeqdata:
.byte 62
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeeeeeqdata
    mov x3, #4
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeeeeeqdata:
.byte 108
.byte 105
.byte 115
.byte 116
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeeeeeeqdata
    mov x3, #4
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeeeeeeqdata:
.byte 99
.byte 111
.byte 110
.byte 115
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeeeeeeeqdata
    mov x3, #3
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeeeeeeeqdata:
.byte 99
.byte 97
.byte 114
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeeeeeeeeqdata
    mov x3, #3
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeeeeeeeeqdata:
.byte 99
.byte 100
.byte 114
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeeeeeeeeeqdata
    mov x3, #2
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeeeeeeeeeqdata:
.byte 97
.byte 116
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeqdata
    mov x3, #5
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeqdata:
.byte 116
.byte 101
.byte 120
.byte 116
.byte 43
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeqdata
    mov x3, #11
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeqdata:
.byte 116
.byte 101
.byte 120
.byte 116
.byte 45
.byte 108
.byte 101
.byte 110
.byte 103
.byte 116
.byte 104
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeqdata
    mov x3, #6
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeqdata:
.byte 108
.byte 101
.byte 110
.byte 103
.byte 116
.byte 104
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeqdata
    mov x3, #7
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeqdata:
.byte 110
.byte 117
.byte 109
.byte 98
.byte 101
.byte 114
.byte 63
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeeqdata
    mov x3, #7
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeeqdata:
.byte 115
.byte 121
.byte 109
.byte 98
.byte 111
.byte 108
.byte 63
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeeeqdata
    mov x3, #7
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeeeqdata:
.byte 115
.byte 116
.byte 114
.byte 105
.byte 110
.byte 103
.byte 63
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeeeeqdata
    mov x3, #3
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeeeeqdata:
.byte 110
.byte 111
.byte 116
.popsection
    cbz x0, .Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_eeeeeeeeeeeeeeeeeef:
    movz x0, #0
    b .Llaxis_reader_inline_ordinary_body_return
.Llaxis_reader_inline_ordinary_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_ordinary, .-laxis_reader_inline_ordinary
.p2align 2
.global laxis_reader_inline_global_declaration
.type laxis_reader_inline_global_declaration,%function
laxis_reader_inline_global_declaration:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_inline_global_declaration_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_global_declaration_qdata
    add x2, x2, :lo12:.Llaxis_reader_inline_global_declaration_qdata
    mov x3, #3
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_global_declaration_qdata:
.byte 100
.byte 101
.byte 102
.popsection
    cbz x0, .Llaxis_reader_inline_global_declaration_f
    movz x0, #1
    b .Llaxis_reader_inline_global_declaration_body_return
.Llaxis_reader_inline_global_declaration_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_global_declaration_eqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_global_declaration_eqdata
    mov x3, #3
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_global_declaration_eqdata:
.byte 115
.byte 101
.byte 116
.popsection
    cbz x0, .Llaxis_reader_inline_global_declaration_ef
    movz x0, #1
    b .Llaxis_reader_inline_global_declaration_body_return
.Llaxis_reader_inline_global_declaration_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_global_declaration_eeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_global_declaration_eeqdata
    mov x3, #4
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_global_declaration_eeqdata:
.byte 100
.byte 101
.byte 102
.byte 110
.popsection
    cbz x0, .Llaxis_reader_inline_global_declaration_eef
    movz x0, #1
    b .Llaxis_reader_inline_global_declaration_body_return
.Llaxis_reader_inline_global_declaration_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_global_declaration_eeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_global_declaration_eeeqdata
    mov x3, #8
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_global_declaration_eeeqdata:
.byte 100
.byte 101
.byte 102
.byte 109
.byte 97
.byte 99
.byte 114
.byte 111
.popsection
    cbz x0, .Llaxis_reader_inline_global_declaration_eeef
    movz x0, #1
    b .Llaxis_reader_inline_global_declaration_body_return
.Llaxis_reader_inline_global_declaration_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_global_declaration_eeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_global_declaration_eeeeqdata
    mov x3, #12
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_global_declaration_eeeeqdata:
.byte 100
.byte 101
.byte 102
.byte 111
.byte 112
.byte 101
.byte 114
.byte 97
.byte 116
.byte 105
.byte 118
.byte 101
.popsection
    cbz x0, .Llaxis_reader_inline_global_declaration_eeeef
    movz x0, #1
    b .Llaxis_reader_inline_global_declaration_body_return
.Llaxis_reader_inline_global_declaration_eeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_global_declaration_eeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_global_declaration_eeeeeqdata
    mov x3, #10
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_global_declaration_eeeeeqdata:
.byte 100
.byte 101
.byte 102
.byte 103
.byte 101
.byte 110
.byte 101
.byte 114
.byte 105
.byte 99
.popsection
    cbz x0, .Llaxis_reader_inline_global_declaration_eeeeef
    movz x0, #1
    b .Llaxis_reader_inline_global_declaration_body_return
.Llaxis_reader_inline_global_declaration_eeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_global_declaration_eeeeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_global_declaration_eeeeeeqdata
    mov x3, #9
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_global_declaration_eeeeeeqdata:
.byte 100
.byte 101
.byte 102
.byte 115
.byte 121
.byte 109
.byte 98
.byte 111
.byte 108
.popsection
    cbz x0, .Llaxis_reader_inline_global_declaration_eeeeeef
    movz x0, #1
    b .Llaxis_reader_inline_global_declaration_body_return
.Llaxis_reader_inline_global_declaration_eeeeeef:
    movz x0, #0
    b .Llaxis_reader_inline_global_declaration_body_return
.Llaxis_reader_inline_global_declaration_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_global_declaration, .-laxis_reader_inline_global_declaration
.p2align 2
.global laxis_reader_inline_value_name
.type laxis_reader_inline_value_name,%function
laxis_reader_inline_value_name:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_inline_value_name_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_lexeme_length
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_value_name_lqf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_inline_value_name_lqj
.Llaxis_reader_inline_value_name_lqf:
    movz x0, #0
.Llaxis_reader_inline_value_name_lqj:
    cbz x0, .Llaxis_reader_inline_value_name_lf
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_inline_lower
    add sp, sp, #16
    cbz x0, .Llaxis_reader_inline_value_name_ltf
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
    bl laxis_reader_inline_identifier_tail
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_value_name_lttf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_reserved
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_value_name_ltttf
    movz x0, #0
    b .Llaxis_reader_inline_value_name_body_return
.Llaxis_reader_inline_value_name_ltttf:
    movz x0, #1
    b .Llaxis_reader_inline_value_name_body_return
.Llaxis_reader_inline_value_name_lttf:
    movz x0, #0
    b .Llaxis_reader_inline_value_name_body_return
.Llaxis_reader_inline_value_name_ltf:
    movz x0, #0
    b .Llaxis_reader_inline_value_name_body_return
.Llaxis_reader_inline_value_name_lf:
    movz x0, #0
    b .Llaxis_reader_inline_value_name_body_return
.Llaxis_reader_inline_value_name_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_value_name, .-laxis_reader_inline_value_name
.p2align 2
.global laxis_reader_inline_unique_prefix
.type laxis_reader_inline_unique_prefix,%function
laxis_reader_inline_unique_prefix:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_inline_unique_prefix_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_unique_prefix_f
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_inline_unique_prefix_body_return
.Llaxis_reader_inline_unique_prefix_f:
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
    sub x9, x29, #48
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
    bl laxis_arena_lexeme_length
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_unique_prefix_elqf
    sub x9, x29, #16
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
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_inline_same_loop
    add sp, sp, #80
    b .Llaxis_reader_inline_unique_prefix_elqj
.Llaxis_reader_inline_unique_prefix_elqf:
    movz x0, #0
.Llaxis_reader_inline_unique_prefix_elqj:
    cbz x0, .Llaxis_reader_inline_unique_prefix_elf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_unique_prefix_eltf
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
    b .Llaxis_reader_inline_unique_prefix_body
.Llaxis_reader_inline_unique_prefix_eltf:
    movz x0, #0
    b .Llaxis_reader_inline_unique_prefix_body_return
.Llaxis_reader_inline_unique_prefix_elf:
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
    b .Llaxis_reader_inline_unique_prefix_body
.Llaxis_reader_inline_unique_prefix_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_unique_prefix, .-laxis_reader_inline_unique_prefix
.p2align 2
.global laxis_reader_inline_candidate
.type laxis_reader_inline_candidate,%function
laxis_reader_inline_candidate:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_candidate_body:
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    bl laxis_inline_node_get
    add sp, sp, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_candidate_f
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
    bl laxis_reader_inline_token
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_value_name
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_candidate_tlf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_lexeme_length
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_candidate_tltlf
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
    bl laxis_reader_inline_scope
    add sp, sp, #80
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_candidate_tltltlqf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_local_member
    add sp, sp, #48
    cbz x0, .Llaxis_reader_inline_candidate_tltltlqtf
    movz x0, #0
    b .Llaxis_reader_inline_candidate_tltltlqtj
.Llaxis_reader_inline_candidate_tltltlqtf:
    movz x0, #1
.Llaxis_reader_inline_candidate_tltltlqtj:
    b .Llaxis_reader_inline_candidate_tltltlqj
.Llaxis_reader_inline_candidate_tltltlqf:
    movz x0, #0
.Llaxis_reader_inline_candidate_tltltlqj:
    cbz x0, .Llaxis_reader_inline_candidate_tltltlf
    sub x9, x29, #16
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
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_inline_unique_prefix
    add sp, sp, #80
    b .Llaxis_reader_inline_candidate_body_return
.Llaxis_reader_inline_candidate_tltltlf:
    movz x0, #0
    b .Llaxis_reader_inline_candidate_body_return
.Llaxis_reader_inline_candidate_tltlf:
    movz x0, #0
    b .Llaxis_reader_inline_candidate_body_return
.Llaxis_reader_inline_candidate_tlf:
    movz x0, #0
    b .Llaxis_reader_inline_candidate_body_return
.Llaxis_reader_inline_candidate_f:
    movz x0, #0
    b .Llaxis_reader_inline_candidate_body_return
.Llaxis_reader_inline_candidate_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_candidate, .-laxis_reader_inline_candidate
.p2align 2
.global laxis_reader_inline_json_negative_digits
.type laxis_reader_inline_json_negative_digits,%function
laxis_reader_inline_json_negative_digits:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_inline_json_negative_digits_body:
    sub x9, x29, #32
    ldr x0, [x9]
    mov x9, #10
    sdiv x0, x0, x9
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_json_negative_digits_lqf
    movz x0, #0
    b .Llaxis_reader_inline_json_negative_digits_lqj
.Llaxis_reader_inline_json_negative_digits_lqf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_json_negative_digits
    add sp, sp, #32
.Llaxis_reader_inline_json_negative_digits_lqj:
    cbz x0, .Llaxis_reader_inline_json_negative_digits_lf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_json_negative_digits_body_return
.Llaxis_reader_inline_json_negative_digits_lf:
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
    bl laxis_studio_wire_put
    add sp, sp, #32
    b .Llaxis_reader_inline_json_negative_digits_body_return
.Llaxis_reader_inline_json_negative_digits_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_json_negative_digits, .-laxis_reader_inline_json_negative_digits
.p2align 2
.global laxis_reader_inline_json_integer
.type laxis_reader_inline_json_integer,%function
laxis_reader_inline_json_integer:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_inline_json_integer_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_json_integer_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #45
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_json_integer_tf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_json_integer_body_return
.Llaxis_reader_inline_json_integer_tf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_json_negative_digits
    add sp, sp, #32
    b .Llaxis_reader_inline_json_integer_body_return
.Llaxis_reader_inline_json_integer_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_json_negative_digits
    add sp, sp, #32
    b .Llaxis_reader_inline_json_integer_body_return
.Llaxis_reader_inline_json_integer_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_json_integer, .-laxis_reader_inline_json_integer
.p2align 2
.global laxis_reader_inline_json_begin
.type laxis_reader_inline_json_begin,%function
laxis_reader_inline_json_begin:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_inline_json_begin_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #91
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_json_begin_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_json_begin_body_return
.Llaxis_reader_inline_json_begin_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_json_integer
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_json_begin_ef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_json_begin_body_return
.Llaxis_reader_inline_json_begin_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_json_begin_eebytes
    add x1, x1, :lo12:.Llaxis_reader_inline_json_begin_eebytes
    mov x2, #2
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_json_begin_eebytes:
.byte 44
.byte 34
.popsection
    b .Llaxis_reader_inline_json_begin_body_return
.Llaxis_reader_inline_json_begin_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_json_begin, .-laxis_reader_inline_json_begin
.p2align 2
.global laxis_reader_inline_json_range
.type laxis_reader_inline_json_range,%function
laxis_reader_inline_json_range:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_inline_json_range_body:
    sub x9, x29, #16
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_json_range_qbytes
    add x1, x1, :lo12:.Llaxis_reader_inline_json_range_qbytes
    mov x2, #2
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_json_range_qbytes:
.byte 34
.byte 44
.popsection
    cbz x0, .Llaxis_reader_inline_json_range_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_json_range_body_return
.Llaxis_reader_inline_json_range_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_json_integer
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_json_range_ef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_json_range_body_return
.Llaxis_reader_inline_json_range_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #44
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_json_range_eef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_json_range_body_return
.Llaxis_reader_inline_json_range_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_json_integer
    add sp, sp, #32
    b .Llaxis_reader_inline_json_range_body_return
.Llaxis_reader_inline_json_range_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_json_range, .-laxis_reader_inline_json_range
.p2align 2
.global laxis_reader_inline_json_bytes
.type laxis_reader_inline_json_bytes,%function
laxis_reader_inline_json_bytes:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_inline_json_bytes_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_json_bytes_f
    movz x0, #0
    b .Llaxis_reader_inline_json_bytes_body_return
.Llaxis_reader_inline_json_bytes_f:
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_json_bytes_elqf
    sub x9, x29, #80
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_json_bytes_elqtbytes
    add x1, x1, :lo12:.Llaxis_reader_inline_json_bytes_elqtbytes
    mov x2, #2
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_json_bytes_elqtbytes:
.byte 92
.byte 116
.popsection
    b .Llaxis_reader_inline_json_bytes_elqj
.Llaxis_reader_inline_json_bytes_elqf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
.Llaxis_reader_inline_json_bytes_elqj:
    cbz x0, .Llaxis_reader_inline_json_bytes_elf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_json_bytes_body_return
.Llaxis_reader_inline_json_bytes_elf:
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
    b .Llaxis_reader_inline_json_bytes_body
.Llaxis_reader_inline_json_bytes_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_json_bytes, .-laxis_reader_inline_json_bytes
.p2align 2
.global laxis_reader_inline_lexical_response
.type laxis_reader_inline_lexical_response,%function
laxis_reader_inline_lexical_response:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_inline_lexical_response_body:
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
    bl laxis_reader_inline_candidate
    add sp, sp, #64
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_lexical_response_lf
    sub x9, x29, #80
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_lexeme_length
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_json_begin
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_lexical_response_ltllf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_lexical_response_body_return
.Llaxis_reader_inline_lexical_response_ltllf:
    sub x9, x29, #16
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
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_inline_json_bytes
    add sp, sp, #80
    cbz x0, .Llaxis_reader_inline_lexical_response_ltllef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_lexical_response_body_return
.Llaxis_reader_inline_lexical_response_ltllef:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_json_range
    add sp, sp, #48
    cbz x0, .Llaxis_reader_inline_lexical_response_ltlleef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_lexical_response_body_return
.Llaxis_reader_inline_lexical_response_ltlleef:
    sub x9, x29, #96
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_lexical_response_ltlleeebytes
    add x1, x1, :lo12:.Llaxis_reader_inline_lexical_response_ltlleeebytes
    mov x2, #14
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_lexical_response_ltlleeebytes:
.byte 44
.byte 34
.byte 108
.byte 111
.byte 99
.byte 97
.byte 108
.byte 32
.byte 110
.byte 97
.byte 109
.byte 101
.byte 34
.byte 93
.popsection
    b .Llaxis_reader_inline_lexical_response_body_return
.Llaxis_reader_inline_lexical_response_lf:
    movz x0, #1
    b .Llaxis_reader_inline_lexical_response_body_return
.Llaxis_reader_inline_lexical_response_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_lexical_response, .-laxis_reader_inline_lexical_response
.p2align 2
.global laxis_reader_inline_name_length
.type laxis_reader_inline_name_length,%function
laxis_reader_inline_name_length:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_inline_name_length_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_length_f
    movz x0, #13
    b .Llaxis_reader_inline_name_length_body_return
.Llaxis_reader_inline_name_length_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_length_ef
    movz x0, #10
    b .Llaxis_reader_inline_name_length_body_return
.Llaxis_reader_inline_name_length_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_length_eef
    movz x0, #10
    b .Llaxis_reader_inline_name_length_body_return
.Llaxis_reader_inline_name_length_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_length_eeef
    movz x0, #5
    b .Llaxis_reader_inline_name_length_body_return
.Llaxis_reader_inline_name_length_eeef:
    movz x0, #4
    b .Llaxis_reader_inline_name_length_body_return
.Llaxis_reader_inline_name_length_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_name_length, .-laxis_reader_inline_name_length
.p2align 2
.global laxis_reader_inline_name_byte
.type laxis_reader_inline_name_byte,%function
laxis_reader_inline_name_byte:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_inline_name_byte_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_byte_f
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #13
    b.hs .Llaxis_reader_inline_name_byte_tbad
    adrp x9, .Llaxis_reader_inline_name_byte_tdata
    add x9, x9, :lo12:.Llaxis_reader_inline_name_byte_tdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_inline_name_byte_tdone
.Llaxis_reader_inline_name_byte_tbad:
    mov x0, #-1
.Llaxis_reader_inline_name_byte_tdone:
.pushsection .rodata
.Llaxis_reader_inline_name_byte_tdata:
.byte 102
.byte 117
.byte 110
.byte 99
.byte 116
.byte 105
.byte 111
.byte 110
.byte 45
.byte 110
.byte 97
.byte 109
.byte 101
.popsection
    b .Llaxis_reader_inline_name_byte_body_return
.Llaxis_reader_inline_name_byte_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_byte_ef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #10
    b.hs .Llaxis_reader_inline_name_byte_etbad
    adrp x9, .Llaxis_reader_inline_name_byte_etdata
    add x9, x9, :lo12:.Llaxis_reader_inline_name_byte_etdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_inline_name_byte_etdone
.Llaxis_reader_inline_name_byte_etbad:
    mov x0, #-1
.Llaxis_reader_inline_name_byte_etdone:
.pushsection .rodata
.Llaxis_reader_inline_name_byte_etdata:
.byte 109
.byte 97
.byte 99
.byte 114
.byte 111
.byte 45
.byte 110
.byte 97
.byte 109
.byte 101
.popsection
    b .Llaxis_reader_inline_name_byte_body_return
.Llaxis_reader_inline_name_byte_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_byte_eef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #10
    b.hs .Llaxis_reader_inline_name_byte_eetbad
    adrp x9, .Llaxis_reader_inline_name_byte_eetdata
    add x9, x9, :lo12:.Llaxis_reader_inline_name_byte_eetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_inline_name_byte_eetdone
.Llaxis_reader_inline_name_byte_eetbad:
    mov x0, #-1
.Llaxis_reader_inline_name_byte_eetdone:
.pushsection .rodata
.Llaxis_reader_inline_name_byte_eetdata:
.byte 99
.byte 108
.byte 97
.byte 115
.byte 115
.byte 45
.byte 110
.byte 97
.byte 109
.byte 101
.popsection
    b .Llaxis_reader_inline_name_byte_body_return
.Llaxis_reader_inline_name_byte_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_byte_eeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #5
    b.hs .Llaxis_reader_inline_name_byte_eeetbad
    adrp x9, .Llaxis_reader_inline_name_byte_eeetdata
    add x9, x9, :lo12:.Llaxis_reader_inline_name_byte_eeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_inline_name_byte_eeetdone
.Llaxis_reader_inline_name_byte_eeetbad:
    mov x0, #-1
.Llaxis_reader_inline_name_byte_eeetdone:
.pushsection .rodata
.Llaxis_reader_inline_name_byte_eeetdata:
.byte 118
.byte 97
.byte 108
.byte 117
.byte 101
.popsection
    b .Llaxis_reader_inline_name_byte_body_return
.Llaxis_reader_inline_name_byte_eeef:
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #4
    b.hs .Llaxis_reader_inline_name_byte_eeeebad
    adrp x9, .Llaxis_reader_inline_name_byte_eeeedata
    add x9, x9, :lo12:.Llaxis_reader_inline_name_byte_eeeedata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_inline_name_byte_eeeedone
.Llaxis_reader_inline_name_byte_eeeebad:
    mov x0, #-1
.Llaxis_reader_inline_name_byte_eeeedone:
.pushsection .rodata
.Llaxis_reader_inline_name_byte_eeeedata:
.byte 102
.byte 111
.byte 114
.byte 109
.popsection
    b .Llaxis_reader_inline_name_byte_body_return
.Llaxis_reader_inline_name_byte_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_name_byte, .-laxis_reader_inline_name_byte
.p2align 2
.global laxis_reader_inline_name_prefix
.type laxis_reader_inline_name_prefix,%function
laxis_reader_inline_name_prefix:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_inline_name_prefix_body:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_prefix_f
    movz x0, #1
    b .Llaxis_reader_inline_name_prefix_body_return
.Llaxis_reader_inline_name_prefix_f:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_name_byte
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
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_prefix_ef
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
    b .Llaxis_reader_inline_name_prefix_body
.Llaxis_reader_inline_name_prefix_ef:
    movz x0, #0
    b .Llaxis_reader_inline_name_prefix_body_return
.Llaxis_reader_inline_name_prefix_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_name_prefix, .-laxis_reader_inline_name_prefix
.p2align 2
.global laxis_reader_inline_decimal_length
.type laxis_reader_inline_decimal_length,%function
laxis_reader_inline_decimal_length:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_inline_decimal_length_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_decimal_length_f
    movz x0, #1
    b .Llaxis_reader_inline_decimal_length_body_return
.Llaxis_reader_inline_decimal_length_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #100
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_decimal_length_ef
    movz x0, #2
    b .Llaxis_reader_inline_decimal_length_body_return
.Llaxis_reader_inline_decimal_length_ef:
    movz x0, #3
    b .Llaxis_reader_inline_decimal_length_body_return
.Llaxis_reader_inline_decimal_length_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_decimal_length, .-laxis_reader_inline_decimal_length
.p2align 2
.global laxis_reader_inline_name_suffix
.type laxis_reader_inline_name_suffix,%function
laxis_reader_inline_name_suffix:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_name_suffix_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_suffix_f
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #45
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_inline_name_suffix_body_return
.Llaxis_reader_inline_name_suffix_f:
    sub x9, x29, #64
    ldr x0, [x9]
    mov x9, #10
    sdiv x0, x0, x9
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    sub x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_suffix_elf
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
    b .Llaxis_reader_inline_name_suffix_body
.Llaxis_reader_inline_name_suffix_elf:
    movz x0, #0
    b .Llaxis_reader_inline_name_suffix_body_return
.Llaxis_reader_inline_name_suffix_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_name_suffix, .-laxis_reader_inline_name_suffix
.p2align 2
.global laxis_reader_inline_name_taken
.type laxis_reader_inline_name_taken,%function
laxis_reader_inline_name_taken:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_inline_name_taken_body:
    sub x9, x29, #48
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_name_taken_lf
    movz x0, #0
    b .Llaxis_reader_inline_name_taken_body_return
.Llaxis_reader_inline_name_taken_lf:
    sub x9, x29, #48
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_taken_lellqf
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_taken_lellqtqrrf
    movz x0, #0
    b .Llaxis_reader_inline_name_taken_lellqtqrrj
.Llaxis_reader_inline_name_taken_lellqtqrrf:
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_inline_decimal_length
    add sp, sp, #16
    ldr x9, [sp], #16
    add x0, x9, x0
.Llaxis_reader_inline_name_taken_lellqtqrrj:
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_taken_lellqtf
    sub x9, x29, #16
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
    bl laxis_reader_inline_name_prefix
    add sp, sp, #96
    cbz x0, .Llaxis_reader_inline_name_taken_lellqttf
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_name_taken_lellqtttf
    movz x0, #1
    b .Llaxis_reader_inline_name_taken_lellqtttj
.Llaxis_reader_inline_name_taken_lellqtttf:
    sub x9, x29, #16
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
    bl laxis_reader_inline_name_suffix
    add sp, sp, #64
.Llaxis_reader_inline_name_taken_lellqtttj:
    b .Llaxis_reader_inline_name_taken_lellqttj
.Llaxis_reader_inline_name_taken_lellqttf:
    movz x0, #0
.Llaxis_reader_inline_name_taken_lellqttj:
    b .Llaxis_reader_inline_name_taken_lellqtj
.Llaxis_reader_inline_name_taken_lellqtf:
    movz x0, #0
.Llaxis_reader_inline_name_taken_lellqtj:
    b .Llaxis_reader_inline_name_taken_lellqj
.Llaxis_reader_inline_name_taken_lellqf:
    movz x0, #0
.Llaxis_reader_inline_name_taken_lellqj:
    cbz x0, .Llaxis_reader_inline_name_taken_lellf
    movz x0, #1
    b .Llaxis_reader_inline_name_taken_body_return
.Llaxis_reader_inline_name_taken_lellf:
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
    b .Llaxis_reader_inline_name_taken_body
.Llaxis_reader_inline_name_taken_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_name_taken, .-laxis_reader_inline_name_taken
.p2align 2
.global laxis_reader_inline_fresh
.type laxis_reader_inline_fresh,%function
laxis_reader_inline_fresh:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_inline_fresh_body:
    movz x0, #128
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_fresh_f
    movz x0, #0
    b .Llaxis_reader_inline_fresh_body_return
.Llaxis_reader_inline_fresh_f:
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
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_inline_name_length
    add sp, sp, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    bl laxis_reader_inline_name_taken
    add sp, sp, #112
    cbz x0, .Llaxis_reader_inline_fresh_ef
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
    b .Llaxis_reader_inline_fresh_body
.Llaxis_reader_inline_fresh_ef:
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_inline_fresh_body_return
.Llaxis_reader_inline_fresh_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_fresh, .-laxis_reader_inline_fresh
.p2align 2
.global laxis_reader_inline_emit_name_bytes
.type laxis_reader_inline_emit_name_bytes,%function
laxis_reader_inline_emit_name_bytes:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_emit_name_bytes_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_emit_name_bytes_f
    movz x0, #0
    b .Llaxis_reader_inline_emit_name_bytes_body_return
.Llaxis_reader_inline_emit_name_bytes_f:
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
    bl laxis_reader_inline_name_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_emit_name_bytes_ef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_name_bytes_body_return
.Llaxis_reader_inline_emit_name_bytes_ef:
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
    b .Llaxis_reader_inline_emit_name_bytes_body
.Llaxis_reader_inline_emit_name_bytes_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_emit_name_bytes, .-laxis_reader_inline_emit_name_bytes
.p2align 2
.global laxis_reader_inline_emit_name
.type laxis_reader_inline_emit_name,%function
laxis_reader_inline_emit_name:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_inline_emit_name_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_inline_name_length
    add sp, sp, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_inline_emit_name_bytes
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_emit_name_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_name_body_return
.Llaxis_reader_inline_emit_name_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_emit_name_ef
    movz x0, #0
    b .Llaxis_reader_inline_emit_name_body_return
.Llaxis_reader_inline_emit_name_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #45
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_emit_name_eef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_name_body_return
.Llaxis_reader_inline_emit_name_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_json_integer
    add sp, sp, #32
    b .Llaxis_reader_inline_emit_name_body_return
.Llaxis_reader_inline_emit_name_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_emit_name, .-laxis_reader_inline_emit_name
.p2align 2
.global laxis_reader_inline_fresh_length
.type laxis_reader_inline_fresh_length,%function
laxis_reader_inline_fresh_length:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_inline_fresh_length_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_inline_name_length
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_fresh_length_rf
    movz x0, #0
    b .Llaxis_reader_inline_fresh_length_rj
.Llaxis_reader_inline_fresh_length_rf:
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_inline_decimal_length
    add sp, sp, #16
    ldr x9, [sp], #16
    add x0, x9, x0
.Llaxis_reader_inline_fresh_length_rj:
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_inline_fresh_length_body_return
.Llaxis_reader_inline_fresh_length_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_fresh_length, .-laxis_reader_inline_fresh_length
.p2align 2
.global laxis_reader_inline_horizontal_range
.type laxis_reader_inline_horizontal_range,%function
laxis_reader_inline_horizontal_range:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_horizontal_range_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_horizontal_range_f
    movz x0, #1
    b .Llaxis_reader_inline_horizontal_range_body_return
.Llaxis_reader_inline_horizontal_range_f:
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_horizontal_range_elqf
    movz x0, #1
    b .Llaxis_reader_inline_horizontal_range_elqj
.Llaxis_reader_inline_horizontal_range_elqf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_inline_horizontal_range_elqj:
    cbz x0, .Llaxis_reader_inline_horizontal_range_elf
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
    b .Llaxis_reader_inline_horizontal_range_body
.Llaxis_reader_inline_horizontal_range_elf:
    movz x0, #0
    b .Llaxis_reader_inline_horizontal_range_body_return
.Llaxis_reader_inline_horizontal_range_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_horizontal_range, .-laxis_reader_inline_horizontal_range
.p2align 2
.global laxis_reader_inline_first_lf
.type laxis_reader_inline_first_lf,%function
laxis_reader_inline_first_lf:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_first_lf_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_first_lf_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_first_lf_body_return
.Llaxis_reader_inline_first_lf_f:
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_first_lf_ef
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_inline_first_lf_body_return
.Llaxis_reader_inline_first_lf_ef:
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
    b .Llaxis_reader_inline_first_lf_body
.Llaxis_reader_inline_first_lf_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_first_lf, .-laxis_reader_inline_first_lf
.p2align 2
.global laxis_reader_inline_base
.type laxis_reader_inline_base,%function
laxis_reader_inline_base:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_base_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_base_f
    movz x0, #0
    b .Llaxis_reader_inline_base_body_return
.Llaxis_reader_inline_base_f:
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_base_elf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_inline_base_body_return
.Llaxis_reader_inline_base_elf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_base_eleqf
    movz x0, #0
    b .Llaxis_reader_inline_base_eleqj
.Llaxis_reader_inline_base_eleqf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_base_eleqef
    movz x0, #1
    b .Llaxis_reader_inline_base_eleqej
.Llaxis_reader_inline_base_eleqef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_inline_base_eleqej:
.Llaxis_reader_inline_base_eleqj:
    cbz x0, .Llaxis_reader_inline_base_elef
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
    b .Llaxis_reader_inline_base_body
.Llaxis_reader_inline_base_elef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_base_body_return
.Llaxis_reader_inline_base_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_base, .-laxis_reader_inline_base
.p2align 2
.global laxis_reader_inline_row_key
.type laxis_reader_inline_row_key,%function
laxis_reader_inline_row_key:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_inline_row_key_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_row_key_vf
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
    bl laxis_arena_lexeme_length
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_inline_first_lf
    add sp, sp, #64
    b .Llaxis_reader_inline_row_key_vj
.Llaxis_reader_inline_row_key_vf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
.Llaxis_reader_inline_row_key_vj:
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #4, lsl #16
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #64
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_row_key_lrrf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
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
    bl laxis_arena_lexeme_byte
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #13
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_inline_row_key_lrrj
.Llaxis_reader_inline_row_key_lrrf:
    movz x0, #0
.Llaxis_reader_inline_row_key_lrrj:
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_inline_row_key_body_return
.Llaxis_reader_inline_row_key_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_row_key, .-laxis_reader_inline_row_key
.p2align 2
.global laxis_reader_inline_emit_row
.type laxis_reader_inline_emit_row,%function
laxis_reader_inline_emit_row:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_inline_emit_row_body:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    and x0, x9, x0
    cbz x0, .Llaxis_reader_inline_emit_row_qf
    sub x9, x29, #64
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_emit_row_qtbytes
    add x1, x1, :lo12:.Llaxis_reader_inline_emit_row_qtbytes
    mov x2, #4
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_emit_row_qtbytes:
.byte 92
.byte 114
.byte 92
.byte 110
.popsection
    b .Llaxis_reader_inline_emit_row_qj
.Llaxis_reader_inline_emit_row_qf:
    sub x9, x29, #64
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_emit_row_qebytes
    add x1, x1, :lo12:.Llaxis_reader_inline_emit_row_qebytes
    mov x2, #2
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_emit_row_qebytes:
.byte 92
.byte 110
.popsection
.Llaxis_reader_inline_emit_row_qj:
    cbz x0, .Llaxis_reader_inline_emit_row_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_row_body_return
.Llaxis_reader_inline_emit_row_f:
    sub x9, x29, #80
    ldr x0, [x9]
    lsr x0, x0, #6
    lsr x0, x0, #6
    lsr x0, x0, #6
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
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8191
    ldr x9, [sp], #16
    and x0, x9, x0
    lsr x0, x0, #6
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_inline_json_bytes
    add sp, sp, #80
    cbz x0, .Llaxis_reader_inline_emit_row_elf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_row_body_return
.Llaxis_reader_inline_emit_row_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_lexeme_length
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_inline_json_bytes
    add sp, sp, #80
    b .Llaxis_reader_inline_emit_row_body_return
.Llaxis_reader_inline_emit_row_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_emit_row, .-laxis_reader_inline_emit_row
.p2align 2
.global laxis_reader_inline_scaffold_kind
.type laxis_reader_inline_scaffold_kind,%function
laxis_reader_inline_scaffold_kind:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_inline_scaffold_kind_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_scaffold_kind_qdata
    add x2, x2, :lo12:.Llaxis_reader_inline_scaffold_kind_qdata
    mov x3, #4
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_scaffold_kind_qdata:
.byte 100
.byte 101
.byte 102
.byte 110
.popsection
    cbz x0, .Llaxis_reader_inline_scaffold_kind_f
    movz x0, #1
    b .Llaxis_reader_inline_scaffold_kind_body_return
.Llaxis_reader_inline_scaffold_kind_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_scaffold_kind_eqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_scaffold_kind_eqdata
    mov x3, #8
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_scaffold_kind_eqdata:
.byte 100
.byte 101
.byte 102
.byte 109
.byte 97
.byte 99
.byte 114
.byte 111
.popsection
    cbz x0, .Llaxis_reader_inline_scaffold_kind_ef
    movz x0, #2
    b .Llaxis_reader_inline_scaffold_kind_body_return
.Llaxis_reader_inline_scaffold_kind_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_scaffold_kind_eeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_scaffold_kind_eeqdata
    mov x3, #8
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_scaffold_kind_eeqdata:
.byte 100
.byte 101
.byte 102
.byte 99
.byte 108
.byte 97
.byte 115
.byte 115
.popsection
    cbz x0, .Llaxis_reader_inline_scaffold_kind_eef
    movz x0, #3
    b .Llaxis_reader_inline_scaffold_kind_body_return
.Llaxis_reader_inline_scaffold_kind_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_scaffold_kind_eeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_scaffold_kind_eeeqdata
    mov x3, #3
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_scaffold_kind_eeeqdata:
.byte 108
.byte 101
.byte 116
.popsection
    cbz x0, .Llaxis_reader_inline_scaffold_kind_eeef
    movz x0, #4
    b .Llaxis_reader_inline_scaffold_kind_body_return
.Llaxis_reader_inline_scaffold_kind_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    add sp, sp, #32
    adrp x2, .Llaxis_reader_inline_scaffold_kind_eeeeqdata
    add x2, x2, :lo12:.Llaxis_reader_inline_scaffold_kind_eeeeqdata
    mov x3, #2
    bl laxis_arena_lexeme_eq
.pushsection .rodata
.Llaxis_reader_inline_scaffold_kind_eeeeqdata:
.byte 105
.byte 102
.popsection
    cbz x0, .Llaxis_reader_inline_scaffold_kind_eeeef
    movz x0, #5
    b .Llaxis_reader_inline_scaffold_kind_body_return
.Llaxis_reader_inline_scaffold_kind_eeeef:
    movz x0, #0
    b .Llaxis_reader_inline_scaffold_kind_body_return
.Llaxis_reader_inline_scaffold_kind_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_scaffold_kind, .-laxis_reader_inline_scaffold_kind
.p2align 2
.global laxis_reader_inline_emit_body
.type laxis_reader_inline_emit_body,%function
laxis_reader_inline_emit_body:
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
.Llaxis_reader_inline_emit_body_body:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #93
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_emit_body_vf
    movz x0, #91
    b .Llaxis_reader_inline_emit_body_vj
.Llaxis_reader_inline_emit_body_vf:
    movz x0, #40
.Llaxis_reader_inline_emit_body_vj:
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4095
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    lsr x0, x0, #6
    lsr x0, x0, #6
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_emit_body_lllf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_lllf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_emit_body_lllef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_emit_name
    add sp, sp, #48
    cbz x0, .Llaxis_reader_inline_emit_body_llletf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llletf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_emit_body_llletef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llletef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_emit_body_llleteef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleteef:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_emit_body_llleteeeqf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_emit_body_llleteeeqtcbaf
    movz x0, #4
    b .Llaxis_reader_inline_emit_body_llleteeeqtcbaj
.Llaxis_reader_inline_emit_body_llleteeeqtcbaf:
    movz x0, #5
.Llaxis_reader_inline_emit_body_llleteeeqtcbaj:
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_emit_name
    add sp, sp, #48
    b .Llaxis_reader_inline_emit_body_llleteeeqj
.Llaxis_reader_inline_emit_body_llleteeeqf:
    movz x0, #0
.Llaxis_reader_inline_emit_body_llleteeeqj:
    cbz x0, .Llaxis_reader_inline_emit_body_llleteeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleteeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_emit_body_llleteeeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleteeeef:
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
    bl laxis_reader_inline_emit_row
    add sp, sp, #80
    cbz x0, .Llaxis_reader_inline_emit_body_llleteeeeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleteeeeef:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_emit_body_llleteeeeeef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_emit_body_llleteeeeeetcbaf
    movz x0, #4
    b .Llaxis_reader_inline_emit_body_llleteeeeeetcbaj
.Llaxis_reader_inline_emit_body_llleteeeeeetcbaf:
    movz x0, #5
.Llaxis_reader_inline_emit_body_llleteeeeeetcbaj:
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_emit_name
    add sp, sp, #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleteeeeeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_emit_body_llleteeeeeeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleteeeeeeef:
    sub x9, x29, #64
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_emit_body_llleteeeeeeeeqbytes
    add x1, x1, :lo12:.Llaxis_reader_inline_emit_body_llleteeeeeeeeqbytes
    mov x2, #5
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_emit_body_llleteeeeeeeeqbytes:
.byte 118
.byte 97
.byte 108
.byte 117
.byte 101
.popsection
    cbz x0, .Llaxis_reader_inline_emit_body_llleteeeeeeeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleteeeeeeeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_lllef:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_emit_body_llleef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_emit_body_llleetf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleetf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_emit_body_llleetef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleetef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_emit_name
    add sp, sp, #48
    cbz x0, .Llaxis_reader_inline_emit_body_llleeteef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleeteef:
    sub x9, x29, #64
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_emit_body_llleeteeeqbytes
    add x1, x1, :lo12:.Llaxis_reader_inline_emit_body_llleeteeeqbytes
    mov x2, #4
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_emit_body_llleeteeeqbytes:
.byte 32
.byte 110
.byte 105
.byte 108
.popsection
    cbz x0, .Llaxis_reader_inline_emit_body_llleeteeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleeteeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_emit_body_llleeteeeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleeteeeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_emit_body_llleeteeeeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleeteeeeef:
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
    bl laxis_reader_inline_emit_row
    add sp, sp, #80
    cbz x0, .Llaxis_reader_inline_emit_body_llleeteeeeeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleeteeeeeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_emit_name
    add sp, sp, #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleef:
    sub x9, x29, #64
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_emit_body_llleeeqbytes
    add x1, x1, :lo12:.Llaxis_reader_inline_emit_body_llleeeqbytes
    mov x2, #4
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_emit_body_llleeeqbytes:
.byte 116
.byte 114
.byte 117
.byte 101
.popsection
    cbz x0, .Llaxis_reader_inline_emit_body_llleeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleeef:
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
    bl laxis_reader_inline_emit_row
    add sp, sp, #80
    cbz x0, .Llaxis_reader_inline_emit_body_llleeeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleeeef:
    sub x9, x29, #64
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_emit_body_llleeeeeqbytes
    add x1, x1, :lo12:.Llaxis_reader_inline_emit_body_llleeeeeqbytes
    mov x2, #3
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_emit_body_llleeeeeqbytes:
.byte 110
.byte 105
.byte 108
.popsection
    cbz x0, .Llaxis_reader_inline_emit_body_llleeeeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleeeeef:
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
    bl laxis_reader_inline_emit_row
    add sp, sp, #80
    cbz x0, .Llaxis_reader_inline_emit_body_llleeeeeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_llleeeeeef:
    sub x9, x29, #64
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_emit_body_llleeeeeeebytes
    add x1, x1, :lo12:.Llaxis_reader_inline_emit_body_llleeeeeeebytes
    mov x2, #3
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_emit_body_llleeeeeeebytes:
.byte 110
.byte 105
.byte 108
.popsection
    b .Llaxis_reader_inline_emit_body_body_return
.Llaxis_reader_inline_emit_body_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_emit_body, .-laxis_reader_inline_emit_body
.p2align 2
.global laxis_reader_inline_scaffold_label
.type laxis_reader_inline_scaffold_label,%function
laxis_reader_inline_scaffold_label:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_inline_scaffold_label_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_scaffold_label_f
    sub x9, x29, #16
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_scaffold_label_tbytes
    add x1, x1, :lo12:.Llaxis_reader_inline_scaffold_label_tbytes
    mov x2, #17
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_scaffold_label_tbytes:
.byte 44
.byte 34
.byte 100
.byte 101
.byte 102
.byte 110
.byte 32
.byte 115
.byte 99
.byte 97
.byte 102
.byte 102
.byte 111
.byte 108
.byte 100
.byte 34
.byte 93
.popsection
    b .Llaxis_reader_inline_scaffold_label_body_return
.Llaxis_reader_inline_scaffold_label_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_scaffold_label_ef
    sub x9, x29, #16
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_scaffold_label_etbytes
    add x1, x1, :lo12:.Llaxis_reader_inline_scaffold_label_etbytes
    mov x2, #21
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_scaffold_label_etbytes:
.byte 44
.byte 34
.byte 100
.byte 101
.byte 102
.byte 109
.byte 97
.byte 99
.byte 114
.byte 111
.byte 32
.byte 115
.byte 99
.byte 97
.byte 102
.byte 102
.byte 111
.byte 108
.byte 100
.byte 34
.byte 93
.popsection
    b .Llaxis_reader_inline_scaffold_label_body_return
.Llaxis_reader_inline_scaffold_label_ef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_scaffold_label_eef
    sub x9, x29, #16
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_scaffold_label_eetbytes
    add x1, x1, :lo12:.Llaxis_reader_inline_scaffold_label_eetbytes
    mov x2, #21
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_scaffold_label_eetbytes:
.byte 44
.byte 34
.byte 100
.byte 101
.byte 102
.byte 99
.byte 108
.byte 97
.byte 115
.byte 115
.byte 32
.byte 115
.byte 99
.byte 97
.byte 102
.byte 102
.byte 111
.byte 108
.byte 100
.byte 34
.byte 93
.popsection
    b .Llaxis_reader_inline_scaffold_label_body_return
.Llaxis_reader_inline_scaffold_label_eef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_scaffold_label_eeef
    sub x9, x29, #16
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_scaffold_label_eeetbytes
    add x1, x1, :lo12:.Llaxis_reader_inline_scaffold_label_eeetbytes
    mov x2, #16
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_scaffold_label_eeetbytes:
.byte 44
.byte 34
.byte 108
.byte 101
.byte 116
.byte 32
.byte 115
.byte 99
.byte 97
.byte 102
.byte 102
.byte 111
.byte 108
.byte 100
.byte 34
.byte 93
.popsection
    b .Llaxis_reader_inline_scaffold_label_body_return
.Llaxis_reader_inline_scaffold_label_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_inline_scaffold_label_eeeebytes
    add x1, x1, :lo12:.Llaxis_reader_inline_scaffold_label_eeeebytes
    mov x2, #15
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_inline_scaffold_label_eeeebytes:
.byte 44
.byte 34
.byte 105
.byte 102
.byte 32
.byte 115
.byte 99
.byte 97
.byte 102
.byte 102
.byte 111
.byte 108
.byte 100
.byte 34
.byte 93
.popsection
    b .Llaxis_reader_inline_scaffold_label_body_return
.Llaxis_reader_inline_scaffold_label_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_scaffold_label, .-laxis_reader_inline_scaffold_label
.p2align 2
.global laxis_reader_inline_scaffold_range
.type laxis_reader_inline_scaffold_range,%function
laxis_reader_inline_scaffold_range:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_inline_scaffold_range_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scaffold_range_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_fresh_length
    add sp, sp, #32
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_json_range
    add sp, sp, #48
    b .Llaxis_reader_inline_scaffold_range_body_return
.Llaxis_reader_inline_scaffold_range_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_scaffold_range_ef
    movz x0, #4
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_fresh_length
    add sp, sp, #32
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_json_range
    add sp, sp, #48
    b .Llaxis_reader_inline_scaffold_range_body_return
.Llaxis_reader_inline_scaffold_range_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    movz x0, #5
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_json_range
    add sp, sp, #48
    b .Llaxis_reader_inline_scaffold_range_body_return
.Llaxis_reader_inline_scaffold_range_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_scaffold_range, .-laxis_reader_inline_scaffold_range
.p2align 2
.global laxis_reader_inline_scaffold_emit
.type laxis_reader_inline_scaffold_emit,%function
laxis_reader_inline_scaffold_emit:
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
.Llaxis_reader_inline_scaffold_emit_body:
    sub x9, x29, #48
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #64
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_inline_base
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scaffold_emit_llf
    movz x0, #1
    b .Llaxis_reader_inline_scaffold_emit_body_return
.Llaxis_reader_inline_scaffold_emit_llf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scaffold_emit_llevf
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
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_inline_fresh
    add sp, sp, #80
    b .Llaxis_reader_inline_scaffold_emit_llevj
.Llaxis_reader_inline_scaffold_emit_llevf:
    movz x0, #1
.Llaxis_reader_inline_scaffold_emit_llevj:
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scaffold_emit_llelvf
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
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_scaffold_emit_llelvtcbbbaf
    movz x0, #4
    b .Llaxis_reader_inline_scaffold_emit_llelvtcbbbaj
.Llaxis_reader_inline_scaffold_emit_llelvtcbbbaf:
    movz x0, #5
.Llaxis_reader_inline_scaffold_emit_llelvtcbbbaj:
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_inline_fresh
    add sp, sp, #80
    b .Llaxis_reader_inline_scaffold_emit_llelvj
.Llaxis_reader_inline_scaffold_emit_llelvf:
    movz x0, #1
.Llaxis_reader_inline_scaffold_emit_llelvj:
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_scaffold_emit_llellqf
    movz x0, #1
    b .Llaxis_reader_inline_scaffold_emit_llellqj
.Llaxis_reader_inline_scaffold_emit_llellqf:
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_inline_scaffold_emit_llellqj:
    cbz x0, .Llaxis_reader_inline_scaffold_emit_llellf
    movz x0, #1
    b .Llaxis_reader_inline_scaffold_emit_body_return
.Llaxis_reader_inline_scaffold_emit_llellf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_json_begin
    add sp, sp, #32
    cbz x0, .Llaxis_reader_inline_scaffold_emit_llellelf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scaffold_emit_body_return
.Llaxis_reader_inline_scaffold_emit_llellelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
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
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_inline_row_key
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #208
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4096
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #112]
    ldr x1, [sp, #96]
    ldr x2, [sp, #80]
    ldr x3, [sp, #64]
    ldr x4, [sp, #48]
    ldr x5, [sp, #32]
    ldr x6, [sp, #16]
    ldr x7, [sp, #0]
    bl laxis_reader_inline_emit_body
    add sp, sp, #128
    cbz x0, .Llaxis_reader_inline_scaffold_emit_llellelef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scaffold_emit_body_return
.Llaxis_reader_inline_scaffold_emit_llellelef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    and x0, x9, x0
    cbz x0, .Llaxis_reader_inline_scaffold_emit_llelleleeqf
    movz x0, #0
    b .Llaxis_reader_inline_scaffold_emit_llelleleeqj
.Llaxis_reader_inline_scaffold_emit_llelleleeqf:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #208
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
.Llaxis_reader_inline_scaffold_emit_llelleleeqj:
    cbz x0, .Llaxis_reader_inline_scaffold_emit_llelleleef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scaffold_emit_body_return
.Llaxis_reader_inline_scaffold_emit_llelleleef:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_inline_scaffold_range
    add sp, sp, #48
    cbz x0, .Llaxis_reader_inline_scaffold_emit_llelleleeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_inline_scaffold_emit_body_return
.Llaxis_reader_inline_scaffold_emit_llelleleeef:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_scaffold_label
    add sp, sp, #32
    b .Llaxis_reader_inline_scaffold_emit_body_return
.Llaxis_reader_inline_scaffold_emit_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_scaffold_emit, .-laxis_reader_inline_scaffold_emit
.p2align 2
.global laxis_reader_inline_scaffold_try
.type laxis_reader_inline_scaffold_try,%function
laxis_reader_inline_scaffold_try:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_inline_scaffold_try_body:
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
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_inline_token
    add sp, sp, #64
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_inline_scaffold_kind
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scaffold_try_llqf
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_inline_scaffold_try_llqj
.Llaxis_reader_inline_scaffold_try_llqf:
    movz x0, #0
.Llaxis_reader_inline_scaffold_try_llqj:
    cbz x0, .Llaxis_reader_inline_scaffold_try_llf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_scaffold_try_lltqf
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scaffold_try_lltqtf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_inline_scaffold_try_lltqtj
.Llaxis_reader_inline_scaffold_try_lltqtf:
    movz x0, #1
.Llaxis_reader_inline_scaffold_try_lltqtj:
    b .Llaxis_reader_inline_scaffold_try_lltqj
.Llaxis_reader_inline_scaffold_try_lltqf:
    movz x0, #0
.Llaxis_reader_inline_scaffold_try_lltqj:
    cbz x0, .Llaxis_reader_inline_scaffold_try_lltf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    and x0, x9, x0
    cbz x0, .Llaxis_reader_inline_scaffold_try_llttqf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_inline_node_get
    add sp, sp, #48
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
    b .Llaxis_reader_inline_scaffold_try_llttqj
.Llaxis_reader_inline_scaffold_try_llttqf:
    sub x9, x29, #96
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
    bl laxis_arena_lexeme_length
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_inline_scaffold_try_llttqj:
    cbz x0, .Llaxis_reader_inline_scaffold_try_llttf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_arena_lexeme_length
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scaffold_try_lltttlqf
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_inline_scaffold_try_lltttlqj
.Llaxis_reader_inline_scaffold_try_lltttlqf:
    movz x0, #0
.Llaxis_reader_inline_scaffold_try_lltttlqj:
    cbz x0, .Llaxis_reader_inline_scaffold_try_lltttlf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_inline_horizontal_range
    add sp, sp, #64
    cbz x0, .Llaxis_reader_inline_scaffold_try_lltttltf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_inline_scope
    add sp, sp, #80
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_scaffold_try_lltttlttf
    movz x0, #1
    b .Llaxis_reader_inline_scaffold_try_body_return
.Llaxis_reader_inline_scaffold_try_lltttlttf:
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
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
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
    bl laxis_reader_inline_scaffold_emit
    add sp, sp, #128
    b .Llaxis_reader_inline_scaffold_try_body_return
.Llaxis_reader_inline_scaffold_try_lltttltf:
    movz x0, #1
    b .Llaxis_reader_inline_scaffold_try_body_return
.Llaxis_reader_inline_scaffold_try_lltttlf:
    movz x0, #1
    b .Llaxis_reader_inline_scaffold_try_body_return
.Llaxis_reader_inline_scaffold_try_llttf:
    movz x0, #1
    b .Llaxis_reader_inline_scaffold_try_body_return
.Llaxis_reader_inline_scaffold_try_lltf:
    movz x0, #1
    b .Llaxis_reader_inline_scaffold_try_body_return
.Llaxis_reader_inline_scaffold_try_llf:
    movz x0, #1
    b .Llaxis_reader_inline_scaffold_try_body_return
.Llaxis_reader_inline_scaffold_try_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_scaffold_try, .-laxis_reader_inline_scaffold_try
.p2align 2
.global laxis_reader_inline_response
.type laxis_reader_inline_response,%function
laxis_reader_inline_response:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
    str x6, [sp, #-16]!
.Llaxis_reader_inline_response_body:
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
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_inline_tree
    add sp, sp, #80
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_inline_response_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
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
    bl laxis_reader_inline_scaffold_try
    add sp, sp, #112
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_inline_response_ltlf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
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
    bl laxis_reader_inline_lexical_response
    add sp, sp, #96
    b .Llaxis_reader_inline_response_body_return
.Llaxis_reader_inline_response_ltlf:
    sub x9, x29, #144
    ldr x0, [x9]
    b .Llaxis_reader_inline_response_body_return
.Llaxis_reader_inline_response_lf:
    movz x0, #1
    b .Llaxis_reader_inline_response_body_return
.Llaxis_reader_inline_response_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_inline_response, .-laxis_reader_inline_response
.section .note.GNU-stack,"",%progbits
