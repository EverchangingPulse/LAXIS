.text
.p2align 2
.global laxis_reader_startup_path_byte
.type laxis_reader_startup_path_byte,%function
laxis_reader_startup_path_byte:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_startup_path_byte_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_path_byte_f
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #10
    b.hs .Llaxis_reader_startup_path_byte_tbad
    adrp x9, .Llaxis_reader_startup_path_byte_tdata
    add x9, x9, :lo12:.Llaxis_reader_startup_path_byte_tdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_startup_path_byte_tdone
.Llaxis_reader_startup_path_byte_tbad:
    mov x0, #-1
.Llaxis_reader_startup_path_byte_tdone:
.pushsection .rodata
.Llaxis_reader_startup_path_byte_tdata:
.byte 115
.byte 116
.byte 117
.byte 100
.byte 105
.byte 111
.byte 46
.byte 108
.byte 120
.byte 115
.popsection
    b .Llaxis_reader_startup_path_byte_body_return
.Llaxis_reader_startup_path_byte_f:
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #25
    b.hs .Llaxis_reader_startup_path_byte_ebad
    adrp x9, .Llaxis_reader_startup_path_byte_edata
    add x9, x9, :lo12:.Llaxis_reader_startup_path_byte_edata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_startup_path_byte_edone
.Llaxis_reader_startup_path_byte_ebad:
    mov x0, #-1
.Llaxis_reader_startup_path_byte_edone:
.pushsection .rodata
.Llaxis_reader_startup_path_byte_edata:
.byte 110
.byte 97
.byte 116
.byte 105
.byte 118
.byte 101
.byte 45
.byte 115
.byte 116
.byte 97
.byte 114
.byte 116
.byte 117
.byte 112
.byte 47
.byte 115
.byte 116
.byte 117
.byte 100
.byte 105
.byte 111
.byte 46
.byte 108
.byte 120
.byte 99
.popsection
    b .Llaxis_reader_startup_path_byte_body_return
.Llaxis_reader_startup_path_byte_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_path_byte, .-laxis_reader_startup_path_byte
.p2align 2
.global laxis_reader_startup_fixed_path
.type laxis_reader_startup_fixed_path,%function
laxis_reader_startup_fixed_path:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_startup_fixed_path_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_fixed_path_f
    movz x0, #1
    b .Llaxis_reader_startup_fixed_path_body_return
.Llaxis_reader_startup_fixed_path_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_aot_byte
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
    bl laxis_reader_startup_path_byte
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_fixed_path_ef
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
    b .Llaxis_reader_startup_fixed_path_body
.Llaxis_reader_startup_fixed_path_ef:
    movz x0, #0
    b .Llaxis_reader_startup_fixed_path_body_return
.Llaxis_reader_startup_fixed_path_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_fixed_path, .-laxis_reader_startup_fixed_path
.p2align 2
.global laxis_reader_startup_between
.type laxis_reader_startup_between,%function
laxis_reader_startup_between:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_startup_between_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_startup_between_f
    movz x0, #0
    b .Llaxis_reader_startup_between_body_return
.Llaxis_reader_startup_between_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_startup_between_ef
    movz x0, #0
    b .Llaxis_reader_startup_between_body_return
.Llaxis_reader_startup_between_ef:
    movz x0, #1
    b .Llaxis_reader_startup_between_body_return
.Llaxis_reader_startup_between_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_between, .-laxis_reader_startup_between
.p2align 2
.global laxis_reader_startup_basename_byte
.type laxis_reader_startup_basename_byte,%function
laxis_reader_startup_basename_byte:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_startup_basename_byte_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #97
    str x0, [sp, #-16]!
    movz x0, #122
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_startup_between
    add sp, sp, #48
    cbz x0, .Llaxis_reader_startup_basename_byte_f
    movz x0, #1
    b .Llaxis_reader_startup_basename_byte_body_return
.Llaxis_reader_startup_basename_byte_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65
    str x0, [sp, #-16]!
    movz x0, #90
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_startup_between
    add sp, sp, #48
    cbz x0, .Llaxis_reader_startup_basename_byte_ef
    movz x0, #1
    b .Llaxis_reader_startup_basename_byte_body_return
.Llaxis_reader_startup_basename_byte_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #48
    str x0, [sp, #-16]!
    movz x0, #57
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_startup_between
    add sp, sp, #48
    cbz x0, .Llaxis_reader_startup_basename_byte_eef
    movz x0, #1
    b .Llaxis_reader_startup_basename_byte_body_return
.Llaxis_reader_startup_basename_byte_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #45
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_basename_byte_eeef
    movz x0, #1
    b .Llaxis_reader_startup_basename_byte_body_return
.Llaxis_reader_startup_basename_byte_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #95
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_startup_basename_byte_body_return
.Llaxis_reader_startup_basename_byte_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_basename_byte, .-laxis_reader_startup_basename_byte
.p2align 2
.global laxis_reader_startup_companion_path
.type laxis_reader_startup_companion_path,%function
laxis_reader_startup_companion_path:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_startup_companion_path_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_companion_path_f
    movz x0, #1
    b .Llaxis_reader_startup_companion_path_body_return
.Llaxis_reader_startup_companion_path_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_aot_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_startup_companion_path_elvf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    cmp x0, #8
    b.hs .Llaxis_reader_startup_companion_path_elvtrbad
    adrp x9, .Llaxis_reader_startup_companion_path_elvtrdata
    add x9, x9, :lo12:.Llaxis_reader_startup_companion_path_elvtrdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_startup_companion_path_elvtrdone
.Llaxis_reader_startup_companion_path_elvtrbad:
    mov x0, #-1
.Llaxis_reader_startup_companion_path_elvtrdone:
.pushsection .rodata
.Llaxis_reader_startup_companion_path_elvtrdata:
.byte 115
.byte 114
.byte 99
.byte 47
.byte 108
.byte 105
.byte 98
.byte 47
.popsection
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_startup_companion_path_elvj
.Llaxis_reader_startup_companion_path_elvf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    sub x0, x9, x0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_startup_companion_path_elvef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_startup_basename_byte
    add sp, sp, #16
    b .Llaxis_reader_startup_companion_path_elvej
.Llaxis_reader_startup_companion_path_elvef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    sub x0, x9, x0
    ldr x9, [sp], #16
    sub x0, x9, x0
    cmp x0, #4
    b.hs .Llaxis_reader_startup_companion_path_elveerbad
    adrp x9, .Llaxis_reader_startup_companion_path_elveerdata
    add x9, x9, :lo12:.Llaxis_reader_startup_companion_path_elveerdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_startup_companion_path_elveerdone
.Llaxis_reader_startup_companion_path_elveerbad:
    mov x0, #-1
.Llaxis_reader_startup_companion_path_elveerdone:
.pushsection .rodata
.Llaxis_reader_startup_companion_path_elveerdata:
.byte 46
.byte 108
.byte 120
.byte 115
.popsection
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_startup_companion_path_elvej:
.Llaxis_reader_startup_companion_path_elvj:
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_startup_companion_path_ellf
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
    b .Llaxis_reader_startup_companion_path_body
.Llaxis_reader_startup_companion_path_ellf:
    movz x0, #0
    b .Llaxis_reader_startup_companion_path_body_return
.Llaxis_reader_startup_companion_path_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_companion_path, .-laxis_reader_startup_companion_path
.p2align 2
.global laxis_reader_startup_path_valid
.type laxis_reader_startup_path_valid,%function
laxis_reader_startup_path_valid:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_startup_path_valid_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_path_valid_f
    movz x0, #0
    b .Llaxis_reader_startup_path_valid_body_return
.Llaxis_reader_startup_path_valid_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_path_valid_ef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_path_valid_etf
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
    bl laxis_reader_startup_fixed_path
    add sp, sp, #64
    b .Llaxis_reader_startup_path_valid_body_return
.Llaxis_reader_startup_path_valid_etf:
    movz x0, #0
    b .Llaxis_reader_startup_path_valid_body_return
.Llaxis_reader_startup_path_valid_ef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_path_valid_eef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #25
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_path_valid_eetf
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
    bl laxis_reader_startup_fixed_path
    add sp, sp, #64
    b .Llaxis_reader_startup_path_valid_body_return
.Llaxis_reader_startup_path_valid_eetf:
    movz x0, #0
    b .Llaxis_reader_startup_path_valid_body_return
.Llaxis_reader_startup_path_valid_eef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #13
    str x0, [sp, #-16]!
    movz x0, #240
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_startup_between
    add sp, sp, #48
    cbz x0, .Llaxis_reader_startup_path_valid_eeef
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
    bl laxis_reader_startup_companion_path
    add sp, sp, #48
    b .Llaxis_reader_startup_path_valid_body_return
.Llaxis_reader_startup_path_valid_eeef:
    movz x0, #0
    b .Llaxis_reader_startup_path_valid_body_return
.Llaxis_reader_startup_path_valid_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_path_valid, .-laxis_reader_startup_path_valid
.p2align 2
.global laxis_reader_startup_path_before
.type laxis_reader_startup_path_before,%function
laxis_reader_startup_path_before:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_startup_path_before_body:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_path_before_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_startup_path_before_body_return
.Llaxis_reader_startup_path_before_f:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_path_before_ef
    movz x0, #0
    b .Llaxis_reader_startup_path_before_body_return
.Llaxis_reader_startup_path_before_ef:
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
    sub x9, x29, #48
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
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_path_before_eellf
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
    b .Llaxis_reader_startup_path_before_body
.Llaxis_reader_startup_path_before_eellf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_startup_path_before_body_return
.Llaxis_reader_startup_path_before_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_path_before, .-laxis_reader_startup_path_before
.p2align 2
.global laxis_reader_startup_ordered
.type laxis_reader_startup_ordered,%function
laxis_reader_startup_ordered:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_startup_ordered_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_startup_ordered_f
    movz x0, #1
    b .Llaxis_reader_startup_ordered_body_return
.Llaxis_reader_startup_ordered_f:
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
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_bundle_record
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
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_bundle_record
    add sp, sp, #48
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
    bl laxis_reader_startup_path_before
    add sp, sp, #80
    b .Llaxis_reader_startup_ordered_body_return
.Llaxis_reader_startup_ordered_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_ordered, .-laxis_reader_startup_ordered
.p2align 2
.global laxis_reader_startup_certify_content
.type laxis_reader_startup_certify_content,%function
laxis_reader_startup_certify_content:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_startup_certify_content_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_bundle_record
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_certify_content_lqcbbaf
    movz x0, #0
    movk x0, #64, lsl #16
    b .Llaxis_reader_startup_certify_content_lqcbbaj
.Llaxis_reader_startup_certify_content_lqcbbaf:
    sub x9, x29, #80
    ldr x0, [x9]
.Llaxis_reader_startup_certify_content_lqcbbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_startup_between
    add sp, sp, #48
    cbz x0, .Llaxis_reader_startup_certify_content_lf
    sub x9, x29, #16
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
    bl laxis_bundle_record
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #32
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
    bl laxis_bundle_record
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_certify_content_ltllqf
    movz x0, #1
    b .Llaxis_reader_startup_certify_content_ltllqj
.Llaxis_reader_startup_certify_content_ltllqf:
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_startup_certify_content_ltllqj:
    cbz x0, .Llaxis_reader_startup_certify_content_ltllf
    movz x0, #65527
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_startup_certify_content_body_return
.Llaxis_reader_startup_certify_content_ltllf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_bundle_record
    add sp, sp, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_certify_content_ltllef
    sub x9, x29, #112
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
    bl laxis_bundle_difference
    add sp, sp, #48
    cbz x0, .Llaxis_reader_startup_certify_content_ltlletf
    movz x0, #65524
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_startup_certify_content_body_return
.Llaxis_reader_startup_certify_content_ltlletf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_certify_content_ltlletef
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_startup_certify_content_body_return
.Llaxis_reader_startup_certify_content_ltlletef:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_startup_certify_content_body_return
.Llaxis_reader_startup_certify_content_ltllef:
    movz x0, #65524
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_startup_certify_content_body_return
.Llaxis_reader_startup_certify_content_lf:
    movz x0, #65526
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_startup_certify_content_body_return
.Llaxis_reader_startup_certify_content_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_certify_content, .-laxis_reader_startup_certify_content
.p2align 2
.global laxis_reader_startup_certify_slot
.type laxis_reader_startup_certify_slot,%function
laxis_reader_startup_certify_slot:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_startup_certify_slot_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_startup_certify_slot_vf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_startup_certify_slot_vj
.Llaxis_reader_startup_certify_slot_vf:
    movz x0, #3
.Llaxis_reader_startup_certify_slot_vj:
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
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
    bl laxis_bundle_record
    add sp, sp, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_certify_slot_lqf
    sub x9, x29, #80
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_bundle_record
    add sp, sp, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_startup_certify_slot_lqj
.Llaxis_reader_startup_certify_slot_lqf:
    movz x0, #0
.Llaxis_reader_startup_certify_slot_lqj:
    cbz x0, .Llaxis_reader_startup_certify_slot_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_bundle_record
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_bundle_record
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_startup_path_valid
    add sp, sp, #48
    cbz x0, .Llaxis_reader_startup_certify_slot_ltllqf
    sub x9, x29, #16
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_startup_ordered
    add sp, sp, #64
    b .Llaxis_reader_startup_certify_slot_ltllqj
.Llaxis_reader_startup_certify_slot_ltllqf:
    movz x0, #0
.Llaxis_reader_startup_certify_slot_ltllqj:
    cbz x0, .Llaxis_reader_startup_certify_slot_ltllf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_bundle_record
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_certify_slot_ltlltlqf
    movz x0, #0
    b .Llaxis_reader_startup_certify_slot_ltlltlqj
.Llaxis_reader_startup_certify_slot_ltlltlqf:
    sub x9, x29, #112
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_bundle_record
    add sp, sp, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_startup_certify_slot_ltlltlqj:
    cbz x0, .Llaxis_reader_startup_certify_slot_ltlltlf
    sub x9, x29, #96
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
    bl laxis_bundle_difference
    add sp, sp, #48
    cbz x0, .Llaxis_reader_startup_certify_slot_ltlltltf
    movz x0, #65525
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_startup_certify_slot_body_return
.Llaxis_reader_startup_certify_slot_ltlltltf:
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
    bl laxis_reader_startup_certify_content
    add sp, sp, #80
    b .Llaxis_reader_startup_certify_slot_body_return
.Llaxis_reader_startup_certify_slot_ltlltlf:
    movz x0, #65525
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_startup_certify_slot_body_return
.Llaxis_reader_startup_certify_slot_ltllf:
    movz x0, #65526
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_startup_certify_slot_body_return
.Llaxis_reader_startup_certify_slot_lf:
    movz x0, #65526
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_startup_certify_slot_body_return
.Llaxis_reader_startup_certify_slot_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_certify_slot, .-laxis_reader_startup_certify_slot
.p2align 2
.global laxis_reader_startup_certify_slots
.type laxis_reader_startup_certify_slots,%function
laxis_reader_startup_certify_slots:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_startup_certify_slots_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_certify_slots_f
    movz x0, #0
    b .Llaxis_reader_startup_certify_slots_body_return
.Llaxis_reader_startup_certify_slots_f:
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
    bl laxis_reader_startup_certify_slot
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_startup_certify_slots_elf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_startup_certify_slots_body_return
.Llaxis_reader_startup_certify_slots_elf:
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
    b .Llaxis_reader_startup_certify_slots_body
.Llaxis_reader_startup_certify_slots_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_certify_slots, .-laxis_reader_startup_certify_slots
.p2align 2
.global laxis_reader_startup_bundle_match
.type laxis_reader_startup_bundle_match,%function
laxis_reader_startup_bundle_match:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_startup_bundle_match_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_bundle_match_qf
    movz x0, #1
    b .Llaxis_reader_startup_bundle_match_qj
.Llaxis_reader_startup_bundle_match_qf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_startup_bundle_match_qj:
    cbz x0, .Llaxis_reader_startup_bundle_match_f
    movz x0, #65527
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_startup_bundle_match_body_return
.Llaxis_reader_startup_bundle_match_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_startup_bundle_match_eqf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    movz x0, #130
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_startup_between
    add sp, sp, #48
    b .Llaxis_reader_startup_bundle_match_eqj
.Llaxis_reader_startup_bundle_match_eqf:
    movz x0, #0
.Llaxis_reader_startup_bundle_match_eqj:
    cbz x0, .Llaxis_reader_startup_bundle_match_ef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #16, lsl #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_startup_certify_slots
    add sp, sp, #80
    b .Llaxis_reader_startup_bundle_match_body_return
.Llaxis_reader_startup_bundle_match_ef:
    movz x0, #65526
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_startup_bundle_match_body_return
.Llaxis_reader_startup_bundle_match_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_bundle_match, .-laxis_reader_startup_bundle_match
.section .note.GNU-stack,"",%progbits
