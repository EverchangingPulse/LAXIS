.text
.p2align 2
.global laxis_reader_ppm_white
.type laxis_reader_ppm_white,%function
laxis_reader_ppm_white:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_ppm_white_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ppm_white_f
    movz x0, #1
    b .Llaxis_reader_ppm_white_body_return
.Llaxis_reader_ppm_white_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_white_ef
    movz x0, #0
    b .Llaxis_reader_ppm_white_body_return
.Llaxis_reader_ppm_white_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #14
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_ppm_white_body_return
.Llaxis_reader_ppm_white_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ppm_white, .-laxis_reader_ppm_white
.p2align 2
.global laxis_reader_ppm_skip
.type laxis_reader_ppm_skip,%function
laxis_reader_ppm_skip:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_ppm_skip_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_ppm_peek
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_skip_lf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_skip_body_return
.Llaxis_reader_ppm_skip_lf:
    sub x9, x29, #32
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_ppm_skip_lef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_ppm_get
    add sp, sp, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_not_lf
    add sp, sp, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    sub sp, x29, #32
    b .Llaxis_reader_ppm_skip_body
.Llaxis_reader_ppm_skip_lef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_ppm_white
    add sp, sp, #16
    cbz x0, .Llaxis_reader_ppm_skip_leef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_ppm_get
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    sub sp, x29, #32
    b .Llaxis_reader_ppm_skip_body
.Llaxis_reader_ppm_skip_leef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #35
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ppm_skip_leeef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_ppm_get
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #35
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    sub sp, x29, #32
    b .Llaxis_reader_ppm_skip_body
.Llaxis_reader_ppm_skip_leeef:
    movz x0, #0
    b .Llaxis_reader_ppm_skip_body_return
.Llaxis_reader_ppm_skip_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ppm_skip, .-laxis_reader_ppm_skip
.p2align 2
.global laxis_reader_not_lf
.type laxis_reader_not_lf,%function
laxis_reader_not_lf:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_not_lf_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_not_lf_f
    movz x0, #0
    b .Llaxis_reader_not_lf_body_return
.Llaxis_reader_not_lf_f:
    movz x0, #1
    b .Llaxis_reader_not_lf_body_return
.Llaxis_reader_not_lf_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_not_lf, .-laxis_reader_not_lf
.p2align 2
.global laxis_reader_ppm_token_end
.type laxis_reader_ppm_token_end,%function
laxis_reader_ppm_token_end:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_ppm_token_end_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_token_end_f
    movz x0, #1
    b .Llaxis_reader_ppm_token_end_body_return
.Llaxis_reader_ppm_token_end_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #35
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ppm_token_end_ef
    movz x0, #1
    b .Llaxis_reader_ppm_token_end_body_return
.Llaxis_reader_ppm_token_end_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_ppm_white
    add sp, sp, #16
    b .Llaxis_reader_ppm_token_end_body_return
.Llaxis_reader_ppm_token_end_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ppm_token_end, .-laxis_reader_ppm_token_end
.p2align 2
.global laxis_reader_ppm_magic_body
.type laxis_reader_ppm_magic_body,%function
laxis_reader_ppm_magic_body:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_ppm_magic_body_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_ppm_peek
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_ppm_token_end
    add sp, sp, #16
    cbz x0, .Llaxis_reader_ppm_magic_body_lf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ppm_magic_body_ltqf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_ppm_magic_body_ltqj
.Llaxis_reader_ppm_magic_body_ltqf:
    movz x0, #0
.Llaxis_reader_ppm_magic_body_ltqj:
    cbz x0, .Llaxis_reader_ppm_magic_body_ltf
    movz x0, #0
    b .Llaxis_reader_ppm_magic_body_body_return
.Llaxis_reader_ppm_magic_body_ltf:
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_magic_body_body_return
.Llaxis_reader_ppm_magic_body_lf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ppm_magic_body_lef
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_magic_body_body_return
.Llaxis_reader_ppm_magic_body_lef:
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
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_ppm_get
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #2
    b.hs .Llaxis_reader_ppm_magic_body_leecbbaqrbad
    adrp x9, .Llaxis_reader_ppm_magic_body_leecbbaqrdata
    add x9, x9, :lo12:.Llaxis_reader_ppm_magic_body_leecbbaqrdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_ppm_magic_body_leecbbaqrdone
.Llaxis_reader_ppm_magic_body_leecbbaqrbad:
    mov x0, #-1
.Llaxis_reader_ppm_magic_body_leecbbaqrdone:
.pushsection .rodata
.Llaxis_reader_ppm_magic_body_leecbbaqrdata:
.byte 80
.byte 54
.popsection
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ppm_magic_body_leecbbaf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_ppm_magic_body_leecbbaj
.Llaxis_reader_ppm_magic_body_leecbbaf:
    movz x0, #0
.Llaxis_reader_ppm_magic_body_leecbbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_ppm_magic_body_body
.Llaxis_reader_ppm_magic_body_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ppm_magic_body, .-laxis_reader_ppm_magic_body
.p2align 2
.global laxis_reader_ppm_digits
.type laxis_reader_ppm_digits,%function
laxis_reader_ppm_digits:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_ppm_digits_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_ppm_peek
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_ppm_token_end
    add sp, sp, #16
    cbz x0, .Llaxis_reader_ppm_digits_lf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_digits_ltqf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_digits_ltqtf
    movz x0, #0
    b .Llaxis_reader_ppm_digits_ltqtj
.Llaxis_reader_ppm_digits_ltqtf:
    movz x0, #1
.Llaxis_reader_ppm_digits_ltqtj:
    b .Llaxis_reader_ppm_digits_ltqj
.Llaxis_reader_ppm_digits_ltqf:
    movz x0, #0
.Llaxis_reader_ppm_digits_ltqj:
    cbz x0, .Llaxis_reader_ppm_digits_ltf
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_ppm_digits_lttf
    movz x0, #0
    movk x0, #32768, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_ppm_digits_body_return
.Llaxis_reader_ppm_digits_lttf:
    movz x0, #0
    movk x0, #32768, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_ppm_digits_body_return
.Llaxis_reader_ppm_digits_ltf:
    movz x0, #65532
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_digits_body_return
.Llaxis_reader_ppm_digits_lf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ppm_digits_lef
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_digits_body_return
.Llaxis_reader_ppm_digits_lef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_ppm_get
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #48
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_digits_leelqf
    movz x0, #1
    b .Llaxis_reader_ppm_digits_leelqj
.Llaxis_reader_ppm_digits_leelqf:
    movz x0, #9
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_digits_leelqef
    movz x0, #1
    b .Llaxis_reader_ppm_digits_leelqej
.Llaxis_reader_ppm_digits_leelqef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_ppm_digits_leelqej:
.Llaxis_reader_ppm_digits_leelqj:
    cbz x0, .Llaxis_reader_ppm_digits_leelf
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
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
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
    b .Llaxis_reader_ppm_digits_body
.Llaxis_reader_ppm_digits_leelf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #32767, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_digits_leelelcbbbaf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_digits_leelelcbbbaj
.Llaxis_reader_ppm_digits_leelelcbbbaf:
    sub x9, x29, #112
    ldr x0, [x9]
.Llaxis_reader_ppm_digits_leelelcbbbaj:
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
    b .Llaxis_reader_ppm_digits_body
.Llaxis_reader_ppm_digits_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ppm_digits, .-laxis_reader_ppm_digits
.p2align 2
.global laxis_reader_ppm_number
.type laxis_reader_ppm_number,%function
laxis_reader_ppm_number:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_ppm_number_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ppm_skip
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_number_lf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_ppm_number_body_return
.Llaxis_reader_ppm_number_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_ppm_peek
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #45
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ppm_number_lef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_ppm_get
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #45
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_ppm_digits
    add sp, sp, #64
    b .Llaxis_reader_ppm_number_body_return
.Llaxis_reader_ppm_number_lef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_ppm_digits
    add sp, sp, #64
    b .Llaxis_reader_ppm_number_body_return
.Llaxis_reader_ppm_number_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ppm_number, .-laxis_reader_ppm_number
.p2align 2
.global laxis_reader_ppm_separator
.type laxis_reader_ppm_separator,%function
laxis_reader_ppm_separator:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_ppm_separator_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_ppm_get
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_ppm_white
    add sp, sp, #16
    cbz x0, .Llaxis_reader_ppm_separator_lf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #13
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ppm_separator_ltqf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_ppm_peek
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_ppm_separator_ltqj
.Llaxis_reader_ppm_separator_ltqf:
    movz x0, #0
.Llaxis_reader_ppm_separator_ltqj:
    cbz x0, .Llaxis_reader_ppm_separator_ltf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_ppm_get
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_ppm_separator_body_return
.Llaxis_reader_ppm_separator_ltf:
    movz x0, #0
    b .Llaxis_reader_ppm_separator_body_return
.Llaxis_reader_ppm_separator_lf:
    movz x0, #65530
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_separator_body_return
.Llaxis_reader_ppm_separator_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ppm_separator, .-laxis_reader_ppm_separator
.p2align 2
.global laxis_reader_ppm_size
.type laxis_reader_ppm_size,%function
laxis_reader_ppm_size:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_ppm_size_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_size_qf
    movz x0, #1
    b .Llaxis_reader_ppm_size_qj
.Llaxis_reader_ppm_size_qf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_size_qef
    movz x0, #1
    b .Llaxis_reader_ppm_size_qej
.Llaxis_reader_ppm_size_qef:
    movz x0, #4096
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_size_qeef
    movz x0, #1
    b .Llaxis_reader_ppm_size_qeej
.Llaxis_reader_ppm_size_qeef:
    movz x0, #4096
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_ppm_size_qeej:
.Llaxis_reader_ppm_size_qej:
.Llaxis_reader_ppm_size_qj:
    cbz x0, .Llaxis_reader_ppm_size_f
    movz x0, #65529
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_size_body_return
.Llaxis_reader_ppm_size_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8192
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_ppm_size_body_return
.Llaxis_reader_ppm_size_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ppm_size, .-laxis_reader_ppm_size
.p2align 2
.global laxis_reader_ppm_header_size
.type laxis_reader_ppm_header_size,%function
laxis_reader_ppm_header_size:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_ppm_header_size_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ppm_skip
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_header_size_lf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_ppm_header_size_body_return
.Llaxis_reader_ppm_header_size_lf:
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
    bl laxis_reader_ppm_magic_body
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_header_size_lelf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_ppm_header_size_body_return
.Llaxis_reader_ppm_header_size_lelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_ppm_number
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_header_size_lelelf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_ppm_header_size_body_return
.Llaxis_reader_ppm_header_size_lelelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_ppm_number
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_header_size_lelelelf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_ppm_header_size_body_return
.Llaxis_reader_ppm_header_size_lelelelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_ppm_number
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_header_size_lelelelelf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_ppm_header_size_body_return
.Llaxis_reader_ppm_header_size_lelelelelf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #255
    movk x0, #32768, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ppm_header_size_lelelelelef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_ppm_separator
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_ppm_header_size_leleleleletlf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_ppm_header_size_body_return
.Llaxis_reader_ppm_header_size_leleleleletlf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #32768, lsl #16
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #32768, lsl #16
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ppm_size
    add sp, sp, #32
    b .Llaxis_reader_ppm_header_size_body_return
.Llaxis_reader_ppm_header_size_lelelelelef:
    movz x0, #65531
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_header_size_body_return
.Llaxis_reader_ppm_header_size_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ppm_header_size, .-laxis_reader_ppm_header_size
.p2align 2
.global laxis_reader_ppm_char
.type laxis_reader_ppm_char,%function
laxis_reader_ppm_char:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_ppm_char_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_ppm_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_ppm_char_f
    movz x0, #65528
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_char_body_return
.Llaxis_reader_ppm_char_f:
    movz x0, #0
    b .Llaxis_reader_ppm_char_body_return
.Llaxis_reader_ppm_char_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ppm_char, .-laxis_reader_ppm_char
.p2align 2
.global laxis_reader_ppm_literal
.type laxis_reader_ppm_literal,%function
laxis_reader_ppm_literal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_ppm_literal_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ppm_literal_f
    movz x0, #0
    b .Llaxis_reader_ppm_literal_body_return
.Llaxis_reader_ppm_literal_f:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ppm_literal_evf
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #3
    b.hs .Llaxis_reader_ppm_literal_evtbad
    adrp x9, .Llaxis_reader_ppm_literal_evtdata
    add x9, x9, :lo12:.Llaxis_reader_ppm_literal_evtdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_ppm_literal_evtdone
.Llaxis_reader_ppm_literal_evtbad:
    mov x0, #-1
.Llaxis_reader_ppm_literal_evtdone:
.pushsection .rodata
.Llaxis_reader_ppm_literal_evtdata:
.byte 80
.byte 54
.byte 10
.popsection
    b .Llaxis_reader_ppm_literal_evj
.Llaxis_reader_ppm_literal_evf:
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #5
    b.hs .Llaxis_reader_ppm_literal_evebad
    adrp x9, .Llaxis_reader_ppm_literal_evedata
    add x9, x9, :lo12:.Llaxis_reader_ppm_literal_evedata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_ppm_literal_evedone
.Llaxis_reader_ppm_literal_evebad:
    mov x0, #-1
.Llaxis_reader_ppm_literal_evedone:
.pushsection .rodata
.Llaxis_reader_ppm_literal_evedata:
.byte 10
.byte 50
.byte 53
.byte 53
.byte 10
.popsection
.Llaxis_reader_ppm_literal_evj:
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ppm_char
    add sp, sp, #32
    cbz x0, .Llaxis_reader_ppm_literal_elf
    movz x0, #65528
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_literal_body_return
.Llaxis_reader_ppm_literal_elf:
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
    b .Llaxis_reader_ppm_literal_body
.Llaxis_reader_ppm_literal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ppm_literal, .-laxis_reader_ppm_literal
.p2align 2
.global laxis_reader_ppm_decimal
.type laxis_reader_ppm_decimal,%function
laxis_reader_ppm_decimal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_ppm_decimal_body:
    sub x9, x29, #32
    ldr x0, [x9]
    mov x9, #10
    udiv x0, x0, x9
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ppm_decimal_lqf
    movz x0, #0
    b .Llaxis_reader_ppm_decimal_lqj
.Llaxis_reader_ppm_decimal_lqf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ppm_decimal
    add sp, sp, #32
.Llaxis_reader_ppm_decimal_lqj:
    cbz x0, .Llaxis_reader_ppm_decimal_lf
    movz x0, #65528
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_decimal_body_return
.Llaxis_reader_ppm_decimal_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #48
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    mul x0, x9, x0
    ldr x9, [sp], #16
    sub x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ppm_char
    add sp, sp, #32
    b .Llaxis_reader_ppm_decimal_body_return
.Llaxis_reader_ppm_decimal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ppm_decimal, .-laxis_reader_ppm_decimal
.p2align 2
.global laxis_reader_ppm_write_header
.type laxis_reader_ppm_write_header,%function
laxis_reader_ppm_write_header:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_ppm_write_header_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_ppm_literal
    add sp, sp, #64
    cbz x0, .Llaxis_reader_ppm_write_header_f
    movz x0, #65528
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_write_header_body_return
.Llaxis_reader_ppm_write_header_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ppm_decimal
    add sp, sp, #32
    cbz x0, .Llaxis_reader_ppm_write_header_ef
    movz x0, #65528
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_write_header_body_return
.Llaxis_reader_ppm_write_header_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ppm_char
    add sp, sp, #32
    cbz x0, .Llaxis_reader_ppm_write_header_eef
    movz x0, #65528
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_write_header_body_return
.Llaxis_reader_ppm_write_header_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_ppm_decimal
    add sp, sp, #32
    cbz x0, .Llaxis_reader_ppm_write_header_eeef
    movz x0, #65528
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_write_header_body_return
.Llaxis_reader_ppm_write_header_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #5
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_ppm_literal
    add sp, sp, #64
    b .Llaxis_reader_ppm_write_header_body_return
.Llaxis_reader_ppm_write_header_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ppm_write_header, .-laxis_reader_ppm_write_header
.p2align 2
.global laxis_reader_ppm_decode_rgb
.type laxis_reader_ppm_decode_rgb,%function
laxis_reader_ppm_decode_rgb:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_ppm_decode_rgb_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ppm_decode_rgb_f
    movz x0, #0
    b .Llaxis_reader_ppm_decode_rgb_body_return
.Llaxis_reader_ppm_decode_rgb_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_aot_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #1, lsl #16
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_aot_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #256
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_aot_byte
    add sp, sp, #32
    ldr x9, [sp], #16
    add x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_ppm_store_color
    add sp, sp, #48
    cbz x0, .Llaxis_reader_ppm_decode_rgb_ellf
    movz x0, #65528
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_decode_rgb_body_return
.Llaxis_reader_ppm_decode_rgb_ellf:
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
    b .Llaxis_reader_ppm_decode_rgb_body
.Llaxis_reader_ppm_decode_rgb_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ppm_decode_rgb, .-laxis_reader_ppm_decode_rgb
.p2align 2
.global laxis_reader_ppm_encode_rgb
.type laxis_reader_ppm_encode_rgb,%function
laxis_reader_ppm_encode_rgb:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_ppm_encode_rgb_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_ppm_encode_rgb_f
    movz x0, #0
    b .Llaxis_reader_ppm_encode_rgb_body_return
.Llaxis_reader_ppm_encode_rgb_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_aot_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_ppm_store_byte
    add sp, sp, #48
    cbz x0, .Llaxis_reader_ppm_encode_rgb_ellf
    movz x0, #65528
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_encode_rgb_body_return
.Llaxis_reader_ppm_encode_rgb_ellf:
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
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_aot_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_ppm_store_byte
    add sp, sp, #48
    cbz x0, .Llaxis_reader_ppm_encode_rgb_ellef
    movz x0, #65528
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_encode_rgb_body_return
.Llaxis_reader_ppm_encode_rgb_ellef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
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
    bl laxis_aot_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_ppm_store_byte
    add sp, sp, #48
    cbz x0, .Llaxis_reader_ppm_encode_rgb_elleef
    movz x0, #65528
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_ppm_encode_rgb_body_return
.Llaxis_reader_ppm_encode_rgb_elleef:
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
    b .Llaxis_reader_ppm_encode_rgb_body
.Llaxis_reader_ppm_encode_rgb_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_ppm_encode_rgb, .-laxis_reader_ppm_encode_rgb
.section .note.GNU-stack,"",%progbits
