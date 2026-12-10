.text
.p2align 2
.global laxis_reader_cp_word_byte
.type laxis_reader_cp_word_byte,%function
laxis_reader_cp_word_byte:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_cp_word_byte_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_word_byte_f
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #4
    b.hs .Llaxis_reader_cp_word_byte_tbad
    adrp x9, .Llaxis_reader_cp_word_byte_tdata
    add x9, x9, :lo12:.Llaxis_reader_cp_word_byte_tdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_cp_word_byte_tdone
.Llaxis_reader_cp_word_byte_tbad:
    mov x0, #-1
.Llaxis_reader_cp_word_byte_tdone:
.pushsection .rodata
.Llaxis_reader_cp_word_byte_tdata:
.byte 100
.byte 101
.byte 102
.byte 110
.popsection
    b .Llaxis_reader_cp_word_byte_body_return
.Llaxis_reader_cp_word_byte_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_word_byte_ef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #3
    b.hs .Llaxis_reader_cp_word_byte_etbad
    adrp x9, .Llaxis_reader_cp_word_byte_etdata
    add x9, x9, :lo12:.Llaxis_reader_cp_word_byte_etdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_cp_word_byte_etdone
.Llaxis_reader_cp_word_byte_etbad:
    mov x0, #-1
.Llaxis_reader_cp_word_byte_etdone:
.pushsection .rodata
.Llaxis_reader_cp_word_byte_etdata:
.byte 110
.byte 105
.byte 108
.popsection
    b .Llaxis_reader_cp_word_byte_body_return
.Llaxis_reader_cp_word_byte_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_word_byte_eef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #4
    b.hs .Llaxis_reader_cp_word_byte_eetbad
    adrp x9, .Llaxis_reader_cp_word_byte_eetdata
    add x9, x9, :lo12:.Llaxis_reader_cp_word_byte_eetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_cp_word_byte_eetdone
.Llaxis_reader_cp_word_byte_eetbad:
    mov x0, #-1
.Llaxis_reader_cp_word_byte_eetdone:
.pushsection .rodata
.Llaxis_reader_cp_word_byte_eetdata:
.byte 116
.byte 114
.byte 117
.byte 101
.popsection
    b .Llaxis_reader_cp_word_byte_body_return
.Llaxis_reader_cp_word_byte_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_word_byte_eeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #5
    b.hs .Llaxis_reader_cp_word_byte_eeetbad
    adrp x9, .Llaxis_reader_cp_word_byte_eeetdata
    add x9, x9, :lo12:.Llaxis_reader_cp_word_byte_eeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_cp_word_byte_eeetdone
.Llaxis_reader_cp_word_byte_eeetbad:
    mov x0, #-1
.Llaxis_reader_cp_word_byte_eeetdone:
.pushsection .rodata
.Llaxis_reader_cp_word_byte_eeetdata:
.byte 102
.byte 97
.byte 108
.byte 115
.byte 101
.popsection
    b .Llaxis_reader_cp_word_byte_body_return
.Llaxis_reader_cp_word_byte_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_word_byte_eeeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #4
    b.hs .Llaxis_reader_cp_word_byte_eeeetbad
    adrp x9, .Llaxis_reader_cp_word_byte_eeeetdata
    add x9, x9, :lo12:.Llaxis_reader_cp_word_byte_eeeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_cp_word_byte_eeeetdone
.Llaxis_reader_cp_word_byte_eeeetbad:
    mov x0, #-1
.Llaxis_reader_cp_word_byte_eeeetdone:
.pushsection .rodata
.Llaxis_reader_cp_word_byte_eeeetdata:
.byte 99
.byte 111
.byte 110
.byte 115
.popsection
    b .Llaxis_reader_cp_word_byte_body_return
.Llaxis_reader_cp_word_byte_eeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_word_byte_eeeeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #3
    b.hs .Llaxis_reader_cp_word_byte_eeeeetbad
    adrp x9, .Llaxis_reader_cp_word_byte_eeeeetdata
    add x9, x9, :lo12:.Llaxis_reader_cp_word_byte_eeeeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_cp_word_byte_eeeeetdone
.Llaxis_reader_cp_word_byte_eeeeetbad:
    mov x0, #-1
.Llaxis_reader_cp_word_byte_eeeeetdone:
.pushsection .rodata
.Llaxis_reader_cp_word_byte_eeeeetdata:
.byte 99
.byte 97
.byte 114
.popsection
    b .Llaxis_reader_cp_word_byte_body_return
.Llaxis_reader_cp_word_byte_eeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_word_byte_eeeeeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #3
    b.hs .Llaxis_reader_cp_word_byte_eeeeeetbad
    adrp x9, .Llaxis_reader_cp_word_byte_eeeeeetdata
    add x9, x9, :lo12:.Llaxis_reader_cp_word_byte_eeeeeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_cp_word_byte_eeeeeetdone
.Llaxis_reader_cp_word_byte_eeeeeetbad:
    mov x0, #-1
.Llaxis_reader_cp_word_byte_eeeeeetdone:
.pushsection .rodata
.Llaxis_reader_cp_word_byte_eeeeeetdata:
.byte 99
.byte 100
.byte 114
.popsection
    b .Llaxis_reader_cp_word_byte_body_return
.Llaxis_reader_cp_word_byte_eeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_word_byte_eeeeeeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #3
    b.hs .Llaxis_reader_cp_word_byte_eeeeeeetbad
    adrp x9, .Llaxis_reader_cp_word_byte_eeeeeeetdata
    add x9, x9, :lo12:.Llaxis_reader_cp_word_byte_eeeeeeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_cp_word_byte_eeeeeeetdone
.Llaxis_reader_cp_word_byte_eeeeeeetbad:
    mov x0, #-1
.Llaxis_reader_cp_word_byte_eeeeeeetdone:
.pushsection .rodata
.Llaxis_reader_cp_word_byte_eeeeeeetdata:
.byte 110
.byte 111
.byte 116
.popsection
    b .Llaxis_reader_cp_word_byte_body_return
.Llaxis_reader_cp_word_byte_eeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_word_byte_eeeeeeeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #7
    b.hs .Llaxis_reader_cp_word_byte_eeeeeeeetbad
    adrp x9, .Llaxis_reader_cp_word_byte_eeeeeeeetdata
    add x9, x9, :lo12:.Llaxis_reader_cp_word_byte_eeeeeeeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_cp_word_byte_eeeeeeeetdone
.Llaxis_reader_cp_word_byte_eeeeeeeetbad:
    mov x0, #-1
.Llaxis_reader_cp_word_byte_eeeeeeeetdone:
.pushsection .rodata
.Llaxis_reader_cp_word_byte_eeeeeeeetdata:
.byte 105
.byte 54
.byte 52
.byte 45
.byte 97
.byte 100
.byte 100
.popsection
    b .Llaxis_reader_cp_word_byte_body_return
.Llaxis_reader_cp_word_byte_eeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_word_byte_eeeeeeeeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #7
    b.hs .Llaxis_reader_cp_word_byte_eeeeeeeeetbad
    adrp x9, .Llaxis_reader_cp_word_byte_eeeeeeeeetdata
    add x9, x9, :lo12:.Llaxis_reader_cp_word_byte_eeeeeeeeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_cp_word_byte_eeeeeeeeetdone
.Llaxis_reader_cp_word_byte_eeeeeeeeetbad:
    mov x0, #-1
.Llaxis_reader_cp_word_byte_eeeeeeeeetdone:
.pushsection .rodata
.Llaxis_reader_cp_word_byte_eeeeeeeeetdata:
.byte 105
.byte 54
.byte 52
.byte 45
.byte 115
.byte 117
.byte 98
.popsection
    b .Llaxis_reader_cp_word_byte_body_return
.Llaxis_reader_cp_word_byte_eeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_word_byte_eeeeeeeeeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #4
    b.hs .Llaxis_reader_cp_word_byte_eeeeeeeeeetbad
    adrp x9, .Llaxis_reader_cp_word_byte_eeeeeeeeeetdata
    add x9, x9, :lo12:.Llaxis_reader_cp_word_byte_eeeeeeeeeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_cp_word_byte_eeeeeeeeeetdone
.Llaxis_reader_cp_word_byte_eeeeeeeeeetbad:
    mov x0, #-1
.Llaxis_reader_cp_word_byte_eeeeeeeeeetdone:
.pushsection .rodata
.Llaxis_reader_cp_word_byte_eeeeeeeeeetdata:
.byte 105
.byte 54
.byte 52
.byte 61
.popsection
    b .Llaxis_reader_cp_word_byte_body_return
.Llaxis_reader_cp_word_byte_eeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #11
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_word_byte_eeeeeeeeeeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #4
    b.hs .Llaxis_reader_cp_word_byte_eeeeeeeeeeetbad
    adrp x9, .Llaxis_reader_cp_word_byte_eeeeeeeeeeetdata
    add x9, x9, :lo12:.Llaxis_reader_cp_word_byte_eeeeeeeeeeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_cp_word_byte_eeeeeeeeeeetdone
.Llaxis_reader_cp_word_byte_eeeeeeeeeeetbad:
    mov x0, #-1
.Llaxis_reader_cp_word_byte_eeeeeeeeeeetdone:
.pushsection .rodata
.Llaxis_reader_cp_word_byte_eeeeeeeeeeetdata:
.byte 105
.byte 54
.byte 52
.byte 60
.popsection
    b .Llaxis_reader_cp_word_byte_body_return
.Llaxis_reader_cp_word_byte_eeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #12
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_word_byte_eeeeeeeeeeeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #2
    b.hs .Llaxis_reader_cp_word_byte_eeeeeeeeeeeetbad
    adrp x9, .Llaxis_reader_cp_word_byte_eeeeeeeeeeeetdata
    add x9, x9, :lo12:.Llaxis_reader_cp_word_byte_eeeeeeeeeeeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_cp_word_byte_eeeeeeeeeeeetdone
.Llaxis_reader_cp_word_byte_eeeeeeeeeeeetbad:
    mov x0, #-1
.Llaxis_reader_cp_word_byte_eeeeeeeeeeeetdone:
.pushsection .rodata
.Llaxis_reader_cp_word_byte_eeeeeeeeeeeetdata:
.byte 62
.byte 61
.popsection
    b .Llaxis_reader_cp_word_byte_body_return
.Llaxis_reader_cp_word_byte_eeeeeeeeeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #13
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_word_byte_eeeeeeeeeeeeef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #2
    b.hs .Llaxis_reader_cp_word_byte_eeeeeeeeeeeeetbad
    adrp x9, .Llaxis_reader_cp_word_byte_eeeeeeeeeeeeetdata
    add x9, x9, :lo12:.Llaxis_reader_cp_word_byte_eeeeeeeeeeeeetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_cp_word_byte_eeeeeeeeeeeeetdone
.Llaxis_reader_cp_word_byte_eeeeeeeeeeeeetbad:
    mov x0, #-1
.Llaxis_reader_cp_word_byte_eeeeeeeeeeeeetdone:
.pushsection .rodata
.Llaxis_reader_cp_word_byte_eeeeeeeeeeeeetdata:
.byte 60
.byte 61
.popsection
    b .Llaxis_reader_cp_word_byte_body_return
.Llaxis_reader_cp_word_byte_eeeeeeeeeeeeef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_word_byte_body_return
.Llaxis_reader_cp_word_byte_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_word_byte, .-laxis_reader_cp_word_byte
.p2align 2
.global laxis_reader_cp_if_word
.type laxis_reader_cp_if_word,%function
laxis_reader_cp_if_word:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_cp_if_word_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_if_word_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #105
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_if_word_tf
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
    bl laxis_reader_cp_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #102
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_cp_if_word_body_return
.Llaxis_reader_cp_if_word_tf:
    movz x0, #0
    b .Llaxis_reader_cp_if_word_body_return
.Llaxis_reader_cp_if_word_f:
    movz x0, #0
    b .Llaxis_reader_cp_if_word_body_return
.Llaxis_reader_cp_if_word_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_if_word, .-laxis_reader_cp_if_word
.p2align 2
.global laxis_reader_cp_let_word
.type laxis_reader_cp_let_word,%function
laxis_reader_cp_let_word:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_cp_let_word_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_let_word_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #108
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_let_word_tf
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
    bl laxis_reader_cp_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #101
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_let_word_ttf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #116
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_cp_let_word_body_return
.Llaxis_reader_cp_let_word_ttf:
    movz x0, #0
    b .Llaxis_reader_cp_let_word_body_return
.Llaxis_reader_cp_let_word_tf:
    movz x0, #0
    b .Llaxis_reader_cp_let_word_body_return
.Llaxis_reader_cp_let_word_f:
    movz x0, #0
    b .Llaxis_reader_cp_let_word_body_return
.Llaxis_reader_cp_let_word_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_let_word, .-laxis_reader_cp_let_word
.p2align 2
.global laxis_reader_cp_at
.type laxis_reader_cp_at,%function
laxis_reader_cp_at:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_cp_at_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_source_byte
    add sp, sp, #32
    b .Llaxis_reader_cp_at_body_return
.Llaxis_reader_cp_at_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_at, .-laxis_reader_cp_at
.p2align 2
.global laxis_reader_cp_white
.type laxis_reader_cp_white,%function
laxis_reader_cp_white:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_cp_white_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_white_f
    movz x0, #1
    b .Llaxis_reader_cp_white_body_return
.Llaxis_reader_cp_white_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_white_ef
    movz x0, #0
    b .Llaxis_reader_cp_white_body_return
.Llaxis_reader_cp_white_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #14
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_cp_white_body_return
.Llaxis_reader_cp_white_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_white, .-laxis_reader_cp_white
.p2align 2
.global laxis_reader_cp_delimiter
.type laxis_reader_cp_delimiter,%function
laxis_reader_cp_delimiter:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_cp_delimiter_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_delimiter_f
    movz x0, #1
    b .Llaxis_reader_cp_delimiter_body_return
.Llaxis_reader_cp_delimiter_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_white
    add sp, sp, #16
    cbz x0, .Llaxis_reader_cp_delimiter_ef
    movz x0, #1
    b .Llaxis_reader_cp_delimiter_body_return
.Llaxis_reader_cp_delimiter_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #40
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_delimiter_eef
    movz x0, #1
    b .Llaxis_reader_cp_delimiter_body_return
.Llaxis_reader_cp_delimiter_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #41
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_delimiter_eeef
    movz x0, #1
    b .Llaxis_reader_cp_delimiter_body_return
.Llaxis_reader_cp_delimiter_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #59
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_cp_delimiter_body_return
.Llaxis_reader_cp_delimiter_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_delimiter, .-laxis_reader_cp_delimiter
.p2align 2
.global laxis_reader_cp_atom_end
.type laxis_reader_cp_atom_end,%function
laxis_reader_cp_atom_end:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_cp_atom_end_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_delimiter
    add sp, sp, #16
    cbz x0, .Llaxis_reader_cp_atom_end_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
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
    bl laxis_cp_token
    add sp, sp, #64
    b .Llaxis_reader_cp_atom_end_body_return
.Llaxis_reader_cp_atom_end_f:
    movz x0, #63
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_atom_end_ef
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_atom_end_body_return
.Llaxis_reader_cp_atom_end_ef:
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
    b .Llaxis_reader_cp_atom_end_body
.Llaxis_reader_cp_atom_end_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_atom_end, .-laxis_reader_cp_atom_end
.p2align 2
.global laxis_reader_cp_scan
.type laxis_reader_cp_scan,%function
laxis_reader_cp_scan:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_cp_scan_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_scan_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_cp_token
    add sp, sp, #64
    b .Llaxis_reader_cp_scan_body_return
.Llaxis_reader_cp_scan_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_cp_scan_lef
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
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_scan_letcbbaf
    movz x0, #0
    b .Llaxis_reader_cp_scan_letcbbaj
.Llaxis_reader_cp_scan_letcbbaf:
    movz x0, #1
.Llaxis_reader_cp_scan_letcbbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_cp_scan_body
.Llaxis_reader_cp_scan_lef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_white
    add sp, sp, #16
    cbz x0, .Llaxis_reader_cp_scan_leef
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
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_cp_scan_body
.Llaxis_reader_cp_scan_leef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #59
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_scan_leeef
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
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_cp_scan_body
.Llaxis_reader_cp_scan_leeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #40
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_scan_leeeef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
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
    bl laxis_cp_token
    add sp, sp, #64
    b .Llaxis_reader_cp_scan_body_return
.Llaxis_reader_cp_scan_leeeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #41
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_scan_leeeeef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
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
    bl laxis_cp_token
    add sp, sp, #64
    b .Llaxis_reader_cp_scan_body_return
.Llaxis_reader_cp_scan_leeeeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_cp_atom_end
    add sp, sp, #48
    b .Llaxis_reader_cp_scan_body_return
.Llaxis_reader_cp_scan_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_scan, .-laxis_reader_cp_scan
.p2align 2
.global laxis_reader_cp_next
.type laxis_reader_cp_next,%function
laxis_reader_cp_next:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_cp_next_body:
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
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_cp_scan
    add sp, sp, #48
    b .Llaxis_reader_cp_next_body_return
.Llaxis_reader_cp_next_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_next, .-laxis_reader_cp_next
.p2align 2
.global laxis_reader_cp_equal_from
.type laxis_reader_cp_equal_from,%function
laxis_reader_cp_equal_from:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_cp_equal_from_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_equal_from_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_word_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_cp_equal_from_body_return
.Llaxis_reader_cp_equal_from_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_word_byte
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_equal_from_ef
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
    b .Llaxis_reader_cp_equal_from_body
.Llaxis_reader_cp_equal_from_ef:
    movz x0, #0
    b .Llaxis_reader_cp_equal_from_body_return
.Llaxis_reader_cp_equal_from_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_equal_from, .-laxis_reader_cp_equal_from
.p2align 2
.global laxis_reader_cp_equal_word
.type laxis_reader_cp_equal_word,%function
laxis_reader_cp_equal_word:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_cp_equal_word_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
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
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_reader_cp_equal_from
    add sp, sp, #80
    b .Llaxis_reader_cp_equal_word_body_return
.Llaxis_reader_cp_equal_word_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_equal_word, .-laxis_reader_cp_equal_word
.p2align 2
.global laxis_reader_cp_alpha
.type laxis_reader_cp_alpha,%function
laxis_reader_cp_alpha:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_cp_alpha_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_alpha_f
    movz x0, #0
    b .Llaxis_reader_cp_alpha_body_return
.Llaxis_reader_cp_alpha_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #91
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_alpha_ef
    movz x0, #1
    b .Llaxis_reader_cp_alpha_body_return
.Llaxis_reader_cp_alpha_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #97
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_alpha_eef
    movz x0, #0
    b .Llaxis_reader_cp_alpha_body_return
.Llaxis_reader_cp_alpha_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #123
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_cp_alpha_body_return
.Llaxis_reader_cp_alpha_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_alpha, .-laxis_reader_cp_alpha
.p2align 2
.global laxis_reader_cp_digit
.type laxis_reader_cp_digit,%function
laxis_reader_cp_digit:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_cp_digit_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_digit_f
    movz x0, #0
    b .Llaxis_reader_cp_digit_body_return
.Llaxis_reader_cp_digit_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #58
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_cp_digit_body_return
.Llaxis_reader_cp_digit_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_digit, .-laxis_reader_cp_digit
.p2align 2
.global laxis_reader_cp_name_tail
.type laxis_reader_cp_name_tail,%function
laxis_reader_cp_name_tail:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_cp_name_tail_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_name_tail_f
    movz x0, #1
    b .Llaxis_reader_cp_name_tail_body_return
.Llaxis_reader_cp_name_tail_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_alpha
    add sp, sp, #16
    cbz x0, .Llaxis_reader_cp_name_tail_elqf
    movz x0, #1
    b .Llaxis_reader_cp_name_tail_elqj
.Llaxis_reader_cp_name_tail_elqf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_digit
    add sp, sp, #16
    cbz x0, .Llaxis_reader_cp_name_tail_elqef
    movz x0, #1
    b .Llaxis_reader_cp_name_tail_elqej
.Llaxis_reader_cp_name_tail_elqef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #95
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_name_tail_elqeef
    movz x0, #1
    b .Llaxis_reader_cp_name_tail_elqeej
.Llaxis_reader_cp_name_tail_elqeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #45
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_name_tail_elqeeef
    movz x0, #1
    b .Llaxis_reader_cp_name_tail_elqeeej
.Llaxis_reader_cp_name_tail_elqeeef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #63
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_cp_name_tail_elqeeej:
.Llaxis_reader_cp_name_tail_elqeej:
.Llaxis_reader_cp_name_tail_elqej:
.Llaxis_reader_cp_name_tail_elqj:
    cbz x0, .Llaxis_reader_cp_name_tail_elf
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
    b .Llaxis_reader_cp_name_tail_body
.Llaxis_reader_cp_name_tail_elf:
    movz x0, #0
    b .Llaxis_reader_cp_name_tail_body_return
.Llaxis_reader_cp_name_tail_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_name_tail, .-laxis_reader_cp_name_tail
.p2align 2
.global laxis_reader_cp_name
.type laxis_reader_cp_name,%function
laxis_reader_cp_name:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_cp_name_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_name_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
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
    bl laxis_reader_cp_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_alpha
    add sp, sp, #16
    cbz x0, .Llaxis_reader_cp_name_tllqf
    movz x0, #1
    b .Llaxis_reader_cp_name_tllqj
.Llaxis_reader_cp_name_tllqf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #95
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_cp_name_tllqj:
    cbz x0, .Llaxis_reader_cp_name_tllf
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
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_cp_name_tail
    add sp, sp, #48
    b .Llaxis_reader_cp_name_body_return
.Llaxis_reader_cp_name_tllf:
    movz x0, #0
    b .Llaxis_reader_cp_name_body_return
.Llaxis_reader_cp_name_f:
    movz x0, #0
    b .Llaxis_reader_cp_name_body_return
.Llaxis_reader_cp_name_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_name, .-laxis_reader_cp_name
.p2align 2
.global laxis_reader_cp_parameter
.type laxis_reader_cp_parameter,%function
laxis_reader_cp_parameter:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_cp_parameter_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_cp_find_parameter
    add sp, sp, #48
    b .Llaxis_reader_cp_parameter_body_return
.Llaxis_reader_cp_parameter_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_parameter, .-laxis_reader_cp_parameter
.p2align 2
.global laxis_reader_cp_params
.type laxis_reader_cp_params,%function
laxis_reader_cp_params:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_cp_params_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_params_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    b .Llaxis_reader_cp_params_body_return
.Llaxis_reader_cp_params_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_name
    add sp, sp, #16
    cbz x0, .Llaxis_reader_cp_params_ef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_equal_word
    add sp, sp, #32
    cbz x0, .Llaxis_reader_cp_params_etqf
    movz x0, #1
    b .Llaxis_reader_cp_params_etqj
.Llaxis_reader_cp_params_etqf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_equal_word
    add sp, sp, #32
    cbz x0, .Llaxis_reader_cp_params_etqef
    movz x0, #1
    b .Llaxis_reader_cp_params_etqej
.Llaxis_reader_cp_params_etqef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_equal_word
    add sp, sp, #32
.Llaxis_reader_cp_params_etqej:
.Llaxis_reader_cp_params_etqj:
    cbz x0, .Llaxis_reader_cp_params_etf
    movz x0, #65475
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_params_body_return
.Llaxis_reader_cp_params_etf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_parameter
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_params_etef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_cp_save_parameter
    add sp, sp, #48
    cbz x0, .Llaxis_reader_cp_params_etetf
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_params_body_return
.Llaxis_reader_cp_params_etetf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_params_etetelf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_cp_params_body_return
.Llaxis_reader_cp_params_etetelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    stur x0, [x29, #-16]
    sub sp, x29, #16
    b .Llaxis_reader_cp_params_body
.Llaxis_reader_cp_params_etef:
    movz x0, #65475
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_params_body_return
.Llaxis_reader_cp_params_ef:
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_params_body_return
.Llaxis_reader_cp_params_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_params, .-laxis_reader_cp_params
.p2align 2
.global laxis_reader_cp_emit_atom
.type laxis_reader_cp_emit_atom,%function
laxis_reader_cp_emit_atom:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_cp_emit_atom_body:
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
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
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
    bl laxis_cp_emit
    add sp, sp, #128
    cbz x0, .Llaxis_reader_cp_emit_atom_f
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_emit_atom_body_return
.Llaxis_reader_cp_emit_atom_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    b .Llaxis_reader_cp_emit_atom_body_return
.Llaxis_reader_cp_emit_atom_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_emit_atom, .-laxis_reader_cp_emit_atom
.p2align 2
.global laxis_reader_cp_number_digits
.type laxis_reader_cp_number_digits,%function
laxis_reader_cp_number_digits:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_cp_number_digits_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_number_digits_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_cp_number_digits_tcbbbaf
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_cp_number_digits_tcbbbaj
.Llaxis_reader_cp_number_digits_tcbbbaf:
    sub x9, x29, #96
    ldr x0, [x9]
.Llaxis_reader_cp_number_digits_tcbbbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_cp_emit_atom
    add sp, sp, #64
    b .Llaxis_reader_cp_number_digits_body_return
.Llaxis_reader_cp_number_digits_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_digit
    add sp, sp, #16
    cbz x0, .Llaxis_reader_cp_number_digits_elf
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    mul x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #48
    ldr x9, [sp], #16
    sub x0, x9, x0
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #32767, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_number_digits_eltlf
    movz x0, #65473
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_number_digits_body_return
.Llaxis_reader_cp_number_digits_eltlf:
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
    b .Llaxis_reader_cp_number_digits_body
.Llaxis_reader_cp_number_digits_elf:
    movz x0, #65475
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_number_digits_body_return
.Llaxis_reader_cp_number_digits_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_number_digits, .-laxis_reader_cp_number_digits
.p2align 2
.global laxis_reader_cp_number
.type laxis_reader_cp_number,%function
laxis_reader_cp_number:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_cp_number_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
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
    bl laxis_reader_cp_at
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #45
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_number_llf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_number_lltf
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
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_cp_number_digits
    add sp, sp, #96
    b .Llaxis_reader_cp_number_body_return
.Llaxis_reader_cp_number_lltf:
    movz x0, #65475
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_number_body_return
.Llaxis_reader_cp_number_llf:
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
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_cp_number_digits
    add sp, sp, #96
    b .Llaxis_reader_cp_number_body_return
.Llaxis_reader_cp_number_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_number, .-laxis_reader_cp_number
.p2align 2
.global laxis_reader_cp_unbound_atom
.type laxis_reader_cp_unbound_atom,%function
laxis_reader_cp_unbound_atom:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_cp_unbound_atom_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_parameter
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_unbound_atom_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_equal_word
    add sp, sp, #32
    cbz x0, .Llaxis_reader_cp_unbound_atom_ltf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_cp_emit_atom
    add sp, sp, #64
    b .Llaxis_reader_cp_unbound_atom_body_return
.Llaxis_reader_cp_unbound_atom_ltf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_equal_word
    add sp, sp, #32
    cbz x0, .Llaxis_reader_cp_unbound_atom_ltef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_cp_emit_atom
    add sp, sp, #64
    b .Llaxis_reader_cp_unbound_atom_body_return
.Llaxis_reader_cp_unbound_atom_ltef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_equal_word
    add sp, sp, #32
    cbz x0, .Llaxis_reader_cp_unbound_atom_lteef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_cp_emit_atom
    add sp, sp, #64
    b .Llaxis_reader_cp_unbound_atom_body_return
.Llaxis_reader_cp_unbound_atom_lteef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_number
    add sp, sp, #32
    b .Llaxis_reader_cp_unbound_atom_body_return
.Llaxis_reader_cp_unbound_atom_lf:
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
    bl laxis_reader_cp_emit_atom
    add sp, sp, #64
    b .Llaxis_reader_cp_unbound_atom_body_return
.Llaxis_reader_cp_unbound_atom_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_unbound_atom, .-laxis_reader_cp_unbound_atom
.p2align 2
.global laxis_reader_cp_local
.type laxis_reader_cp_local,%function
laxis_reader_cp_local:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_cp_local_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_cp_find_local
    add sp, sp, #48
    b .Llaxis_reader_cp_local_body_return
.Llaxis_reader_cp_local_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_local, .-laxis_reader_cp_local
.p2align 2
.global laxis_reader_cp_atom
.type laxis_reader_cp_atom,%function
laxis_reader_cp_atom:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_cp_atom_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_local
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_atom_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_unbound_atom
    add sp, sp, #32
    b .Llaxis_reader_cp_atom_body_return
.Llaxis_reader_cp_atom_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_cp_emit_atom
    add sp, sp, #64
    b .Llaxis_reader_cp_atom_body_return
.Llaxis_reader_cp_atom_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_atom, .-laxis_reader_cp_atom
.p2align 2
.global laxis_reader_cp_primitive
.type laxis_reader_cp_primitive,%function
laxis_reader_cp_primitive:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_cp_primitive_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #14
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_primitive_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_primitive_body_return
.Llaxis_reader_cp_primitive_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_equal_word
    add sp, sp, #32
    cbz x0, .Llaxis_reader_cp_primitive_ef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_cp_primitive_body_return
.Llaxis_reader_cp_primitive_ef:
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
    b .Llaxis_reader_cp_primitive_body
.Llaxis_reader_cp_primitive_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_primitive, .-laxis_reader_cp_primitive
.p2align 2
.global laxis_reader_cp_arguments
.type laxis_reader_cp_arguments,%function
laxis_reader_cp_arguments:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_cp_arguments_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_arguments_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_arguments_tf
    movz x0, #0
    b .Llaxis_reader_cp_arguments_body_return
.Llaxis_reader_cp_arguments_tf:
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_arguments_body_return
.Llaxis_reader_cp_arguments_f:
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
    bl laxis_reader_cp_expression
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_arguments_elf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_cp_arguments_body_return
.Llaxis_reader_cp_arguments_elf:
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
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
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
    b .Llaxis_reader_cp_arguments_body
.Llaxis_reader_cp_arguments_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_arguments, .-laxis_reader_cp_arguments
.p2align 2
.global laxis_reader_cp_emit_call
.type laxis_reader_cp_emit_call,%function
laxis_reader_cp_emit_call:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_cp_emit_call_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_linked_arity
    add sp, sp, #16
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
    bl laxis_cp_reserve
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_emit_call_llf
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_emit_call_body_return
.Llaxis_reader_cp_emit_call_llf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #112]
    ldr x1, [sp, #96]
    ldr x2, [sp, #80]
    ldr x3, [sp, #64]
    ldr x4, [sp, #48]
    ldr x5, [sp, #32]
    ldr x6, [sp, #16]
    ldr x7, [sp, #0]
    bl laxis_cp_emit
    add sp, sp, #128
    cbz x0, .Llaxis_reader_cp_emit_call_llef
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_emit_call_body_return
.Llaxis_reader_cp_emit_call_llef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_emit_call_lleelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_cp_emit_call_body_return
.Llaxis_reader_cp_emit_call_lleelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_cp_arguments
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_emit_call_lleelelf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_cp_emit_call_body_return
.Llaxis_reader_cp_emit_call_lleelelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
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
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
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
    bl laxis_cp_emit
    add sp, sp, #128
    cbz x0, .Llaxis_reader_cp_emit_call_lleelelef
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_emit_call_body_return
.Llaxis_reader_cp_emit_call_lleelelef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    b .Llaxis_reader_cp_emit_call_body_return
.Llaxis_reader_cp_emit_call_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_emit_call, .-laxis_reader_cp_emit_call
.p2align 2
.global laxis_reader_cp_if_finish
.type laxis_reader_cp_if_finish,%function
laxis_reader_cp_if_finish:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_cp_if_finish_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_if_finish_f
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_cp_if_finish_body_return
.Llaxis_reader_cp_if_finish_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_if_finish_ef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_cp_patch_target
    add sp, sp, #48
    cbz x0, .Llaxis_reader_cp_if_finish_etf
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_if_finish_body_return
.Llaxis_reader_cp_if_finish_etf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    b .Llaxis_reader_cp_if_finish_body_return
.Llaxis_reader_cp_if_finish_ef:
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_if_finish_body_return
.Llaxis_reader_cp_if_finish_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_if_finish, .-laxis_reader_cp_if_finish
.p2align 2
.global laxis_reader_cp_if_else
.type laxis_reader_cp_if_else,%function
laxis_reader_cp_if_else:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_cp_if_else_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #8
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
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
    bl laxis_cp_emit
    add sp, sp, #128
    cbz x0, .Llaxis_reader_cp_if_else_lf
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_if_else_body_return
.Llaxis_reader_cp_if_else_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_cp_patch_target
    add sp, sp, #48
    cbz x0, .Llaxis_reader_cp_if_else_lef
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_if_else_body_return
.Llaxis_reader_cp_if_else_lef:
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
    bl laxis_reader_cp_expression
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_cp_if_finish
    add sp, sp, #48
    b .Llaxis_reader_cp_if_else_body_return
.Llaxis_reader_cp_if_else_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_if_else, .-laxis_reader_cp_if_else
.p2align 2
.global laxis_reader_cp_if_arms
.type laxis_reader_cp_if_arms,%function
laxis_reader_cp_if_arms:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_cp_if_arms_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    str x0, [sp, #-16]!
    movz x0, #0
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
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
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
    bl laxis_cp_emit
    add sp, sp, #128
    cbz x0, .Llaxis_reader_cp_if_arms_lf
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_if_arms_body_return
.Llaxis_reader_cp_if_arms_lf:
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
    bl laxis_reader_cp_expression
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_if_arms_lelf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_cp_if_arms_body_return
.Llaxis_reader_cp_if_arms_lelf:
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
    bl laxis_reader_cp_if_else
    add sp, sp, #64
    b .Llaxis_reader_cp_if_arms_body_return
.Llaxis_reader_cp_if_arms_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_if_arms, .-laxis_reader_cp_if_arms
.p2align 2
.global laxis_reader_cp_emit_if
.type laxis_reader_cp_emit_if,%function
laxis_reader_cp_emit_if:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_cp_emit_if_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_reserve
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_emit_if_lf
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_emit_if_body_return
.Llaxis_reader_cp_emit_if_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_emit_if_lelf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_cp_emit_if_body_return
.Llaxis_reader_cp_emit_if_lelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_cp_expression
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_emit_if_lelelf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_cp_emit_if_body_return
.Llaxis_reader_cp_emit_if_lelelf:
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
    bl laxis_reader_cp_if_arms
    add sp, sp, #64
    b .Llaxis_reader_cp_emit_if_body_return
.Llaxis_reader_cp_emit_if_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_emit_if, .-laxis_reader_cp_emit_if
.p2align 2
.global laxis_reader_cp_let_body
.type laxis_reader_cp_let_body,%function
laxis_reader_cp_let_body:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_cp_let_body_body:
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
    bl laxis_reader_cp_expression
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_let_body_lf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_cp_let_body_body_return
.Llaxis_reader_cp_let_body_lf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_let_body_lef
    sub x9, x29, #16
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
    bl laxis_cp_scope
    add sp, sp, #48
    cbz x0, .Llaxis_reader_cp_let_body_letf
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_let_body_body_return
.Llaxis_reader_cp_let_body_letf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    b .Llaxis_reader_cp_let_body_body_return
.Llaxis_reader_cp_let_body_lef:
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
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    sub sp, x29, #64
    b .Llaxis_reader_cp_let_body_body
.Llaxis_reader_cp_let_body_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_let_body, .-laxis_reader_cp_let_body
.p2align 2
.global laxis_reader_cp_let_initializer
.type laxis_reader_cp_let_initializer,%function
laxis_reader_cp_let_initializer:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_cp_let_initializer_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_let_initializer_lf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_cp_let_initializer_body_return
.Llaxis_reader_cp_let_initializer_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_cp_expression
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_let_initializer_lelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_cp_let_initializer_body_return
.Llaxis_reader_cp_let_initializer_lelf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_let_initializer_lelef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_let_initializer_leletlf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_cp_let_initializer_body_return
.Llaxis_reader_cp_let_initializer_leletlf:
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
    bl laxis_reader_cp_let_bindings
    add sp, sp, #64
    b .Llaxis_reader_cp_let_initializer_body_return
.Llaxis_reader_cp_let_initializer_lelef:
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_let_initializer_body_return
.Llaxis_reader_cp_let_initializer_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_let_initializer, .-laxis_reader_cp_let_initializer
.p2align 2
.global laxis_reader_cp_let_name
.type laxis_reader_cp_let_name,%function
laxis_reader_cp_let_name:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_cp_let_name_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_name
    add sp, sp, #16
    cbz x0, .Llaxis_reader_cp_let_name_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_equal_word
    add sp, sp, #32
    cbz x0, .Llaxis_reader_cp_let_name_tqf
    movz x0, #1
    b .Llaxis_reader_cp_let_name_tqj
.Llaxis_reader_cp_let_name_tqf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_equal_word
    add sp, sp, #32
    cbz x0, .Llaxis_reader_cp_let_name_tqef
    movz x0, #1
    b .Llaxis_reader_cp_let_name_tqej
.Llaxis_reader_cp_let_name_tqef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_equal_word
    add sp, sp, #32
.Llaxis_reader_cp_let_name_tqej:
.Llaxis_reader_cp_let_name_tqj:
    cbz x0, .Llaxis_reader_cp_let_name_tf
    movz x0, #65475
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_let_name_body_return
.Llaxis_reader_cp_let_name_tf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_reserve
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_let_name_telf
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_let_name_body_return
.Llaxis_reader_cp_let_name_telf:
    sub x9, x29, #16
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
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    bl laxis_cp_save_local
    add sp, sp, #80
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_let_name_telelf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_cp_let_name_body_return
.Llaxis_reader_cp_let_name_telelf:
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
    bl laxis_reader_cp_let_initializer
    add sp, sp, #80
    b .Llaxis_reader_cp_let_name_body_return
.Llaxis_reader_cp_let_name_f:
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_let_name_body_return
.Llaxis_reader_cp_let_name_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_let_name, .-laxis_reader_cp_let_name
.p2align 2
.global laxis_reader_cp_let_bindings
.type laxis_reader_cp_let_bindings,%function
laxis_reader_cp_let_bindings:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_cp_let_bindings_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_let_bindings_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_cp_scope
    add sp, sp, #48
    cbz x0, .Llaxis_reader_cp_let_bindings_ltf
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_let_bindings_body_return
.Llaxis_reader_cp_let_bindings_ltf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_let_bindings_ltelf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_cp_let_bindings_body_return
.Llaxis_reader_cp_let_bindings_ltelf:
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
    bl laxis_reader_cp_let_body
    add sp, sp, #64
    b .Llaxis_reader_cp_let_bindings_body_return
.Llaxis_reader_cp_let_bindings_lf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_let_bindings_lef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_let_bindings_letlf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_cp_let_bindings_body_return
.Llaxis_reader_cp_let_bindings_letlf:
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
    bl laxis_reader_cp_let_name
    add sp, sp, #64
    b .Llaxis_reader_cp_let_bindings_body_return
.Llaxis_reader_cp_let_bindings_lef:
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_let_bindings_body_return
.Llaxis_reader_cp_let_bindings_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_let_bindings, .-laxis_reader_cp_let_bindings
.p2align 2
.global laxis_reader_cp_emit_let
.type laxis_reader_cp_emit_let,%function
laxis_reader_cp_emit_let:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_cp_emit_let_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_emit_let_lf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_cp_emit_let_body_return
.Llaxis_reader_cp_emit_let_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_emit_let_lef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_emit_let_letlf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_cp_emit_let_body_return
.Llaxis_reader_cp_emit_let_letlf:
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
    bl laxis_cp_scope
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_cp_let_bindings
    add sp, sp, #64
    b .Llaxis_reader_cp_emit_let_body_return
.Llaxis_reader_cp_emit_let_lef:
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_emit_let_body_return
.Llaxis_reader_cp_emit_let_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_emit_let, .-laxis_reader_cp_emit_let
.p2align 2
.global laxis_reader_cp_emit_peer
.type laxis_reader_cp_emit_peer,%function
laxis_reader_cp_emit_peer:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_cp_emit_peer_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_peer_arity
    add sp, sp, #32
    str x0, [sp, #-16]!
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
    cbz x0, .Llaxis_reader_cp_emit_peer_lvcbaf
    movz x0, #1
    b .Llaxis_reader_cp_emit_peer_lvcbaj
.Llaxis_reader_cp_emit_peer_lvcbaf:
    sub x9, x29, #80
    ldr x0, [x9]
.Llaxis_reader_cp_emit_peer_lvcbaj:
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_reserve
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_emit_peer_llf
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_emit_peer_body_return
.Llaxis_reader_cp_emit_peer_llf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_emit_peer_llelf
    sub x9, x29, #112
    ldr x0, [x9]
    b .Llaxis_reader_cp_emit_peer_body_return
.Llaxis_reader_cp_emit_peer_llelf:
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
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_cp_arguments
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_emit_peer_llelelf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_cp_emit_peer_body_return
.Llaxis_reader_cp_emit_peer_llelelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #14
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
    sub x9, x29, #80
    ldr x0, [x9]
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
    bl laxis_cp_emit
    add sp, sp, #128
    cbz x0, .Llaxis_reader_cp_emit_peer_llelelef
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_emit_peer_body_return
.Llaxis_reader_cp_emit_peer_llelelef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    b .Llaxis_reader_cp_emit_peer_body_return
.Llaxis_reader_cp_emit_peer_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_emit_peer, .-laxis_reader_cp_emit_peer
.p2align 2
.global laxis_reader_cp_named_call
.type laxis_reader_cp_named_call,%function
laxis_reader_cp_named_call:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_cp_named_call_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_cp_find_peer
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_named_call_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_primitive
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_named_call_ltlf
    movz x0, #65475
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_named_call_body_return
.Llaxis_reader_cp_named_call_ltlf:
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
    bl laxis_reader_cp_emit_call
    add sp, sp, #64
    b .Llaxis_reader_cp_named_call_body_return
.Llaxis_reader_cp_named_call_lf:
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
    bl laxis_reader_cp_emit_peer
    add sp, sp, #64
    b .Llaxis_reader_cp_named_call_body_return
.Llaxis_reader_cp_named_call_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_named_call, .-laxis_reader_cp_named_call
.p2align 2
.global laxis_reader_cp_ordinary_call
.type laxis_reader_cp_ordinary_call,%function
laxis_reader_cp_ordinary_call:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_cp_ordinary_call_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_local
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_ordinary_call_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_parameter
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_ordinary_call_tf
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
    bl laxis_reader_cp_named_call
    add sp, sp, #48
    b .Llaxis_reader_cp_ordinary_call_body_return
.Llaxis_reader_cp_ordinary_call_tf:
    movz x0, #65475
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_ordinary_call_body_return
.Llaxis_reader_cp_ordinary_call_f:
    movz x0, #65475
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_ordinary_call_body_return
.Llaxis_reader_cp_ordinary_call_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_ordinary_call, .-laxis_reader_cp_ordinary_call
.p2align 2
.global laxis_reader_cp_call
.type laxis_reader_cp_call,%function
laxis_reader_cp_call:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_cp_call_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_call_lf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_cp_call_body_return
.Llaxis_reader_cp_call_lf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_call_lef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_if_word
    add sp, sp, #32
    cbz x0, .Llaxis_reader_cp_call_letf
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
    bl laxis_reader_cp_emit_if
    add sp, sp, #48
    b .Llaxis_reader_cp_call_body_return
.Llaxis_reader_cp_call_letf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_let_word
    add sp, sp, #32
    cbz x0, .Llaxis_reader_cp_call_letef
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
    bl laxis_reader_cp_emit_let
    add sp, sp, #48
    b .Llaxis_reader_cp_call_body_return
.Llaxis_reader_cp_call_letef:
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
    bl laxis_reader_cp_ordinary_call
    add sp, sp, #48
    b .Llaxis_reader_cp_call_body_return
.Llaxis_reader_cp_call_lef:
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_call_body_return
.Llaxis_reader_cp_call_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_call, .-laxis_reader_cp_call
.p2align 2
.global laxis_reader_cp_expression
.type laxis_reader_cp_expression,%function
laxis_reader_cp_expression:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_cp_expression_body:
    movz x0, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_expression_f
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_expression_body_return
.Llaxis_reader_cp_expression_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_expression_elf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_atom
    add sp, sp, #32
    b .Llaxis_reader_cp_expression_body_return
.Llaxis_reader_cp_expression_elf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_expression_elef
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
    bl laxis_reader_cp_call
    add sp, sp, #48
    b .Llaxis_reader_cp_expression_body_return
.Llaxis_reader_cp_expression_elef:
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_expression_body_return
.Llaxis_reader_cp_expression_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_expression, .-laxis_reader_cp_expression
.p2align 2
.global laxis_reader_cp_finish_body
.type laxis_reader_cp_finish_body,%function
laxis_reader_cp_finish_body:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_cp_finish_body_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_finish_body_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    str x0, [sp, #-16]!
    movz x0, #0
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
    bl laxis_cp_emit
    add sp, sp, #128
    cbz x0, .Llaxis_reader_cp_finish_body_tf
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_finish_body_body_return
.Llaxis_reader_cp_finish_body_tf:
    movz x0, #0
    b .Llaxis_reader_cp_finish_body_body_return
.Llaxis_reader_cp_finish_body_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_finish_body_elf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    str x0, [sp, #-16]!
    movz x0, #0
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
    bl laxis_cp_emit
    add sp, sp, #128
    cbz x0, .Llaxis_reader_cp_finish_body_eltf
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_finish_body_body_return
.Llaxis_reader_cp_finish_body_eltf:
    movz x0, #0
    b .Llaxis_reader_cp_finish_body_body_return
.Llaxis_reader_cp_finish_body_elf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_finish_body_elef
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_cp_finish_body_body_return
.Llaxis_reader_cp_finish_body_elef:
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_finish_body_body_return
.Llaxis_reader_cp_finish_body_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_finish_body, .-laxis_reader_cp_finish_body
.p2align 2
.global laxis_reader_cp_header_close
.type laxis_reader_cp_header_close,%function
laxis_reader_cp_header_close:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_cp_header_close_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_header_close_lf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_cp_header_close_body_return
.Llaxis_reader_cp_header_close_lf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_header_close_lef
    movz x0, #0
    b .Llaxis_reader_cp_header_close_body_return
.Llaxis_reader_cp_header_close_lef:
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_header_close_body_return
.Llaxis_reader_cp_header_close_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_header_close, .-laxis_reader_cp_header_close
.p2align 2
.global laxis_reader_cp_skip_header_expression
.type laxis_reader_cp_skip_header_expression,%function
laxis_reader_cp_skip_header_expression:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_cp_skip_header_expression_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_skip_header_expression_lf
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_skip_header_expression_body_return
.Llaxis_reader_cp_skip_header_expression_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_skip_header_expression_lef
    movz x0, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_skip_header_expression_letf
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_skip_header_expression_body_return
.Llaxis_reader_cp_skip_header_expression_letf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_skip_header_expression_letelf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_cp_skip_header_expression_body_return
.Llaxis_reader_cp_skip_header_expression_letelf:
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
    b .Llaxis_reader_cp_skip_header_expression_body
.Llaxis_reader_cp_skip_header_expression_lef:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_skip_header_expression_leef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_skip_header_expression_leetf
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_skip_header_expression_body_return
.Llaxis_reader_cp_skip_header_expression_leetf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_skip_header_expression_leetef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_header_close
    add sp, sp, #16
    b .Llaxis_reader_cp_skip_header_expression_body_return
.Llaxis_reader_cp_skip_header_expression_leetef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_skip_header_expression_leeteelf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_cp_skip_header_expression_body_return
.Llaxis_reader_cp_skip_header_expression_leeteelf:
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
    b .Llaxis_reader_cp_skip_header_expression_body
.Llaxis_reader_cp_skip_header_expression_leef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_skip_header_expression_leeef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_header_close
    add sp, sp, #16
    b .Llaxis_reader_cp_skip_header_expression_body_return
.Llaxis_reader_cp_skip_header_expression_leeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_skip_header_expression_leeeelf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_cp_skip_header_expression_body_return
.Llaxis_reader_cp_skip_header_expression_leeeelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    sub sp, x29, #32
    b .Llaxis_reader_cp_skip_header_expression_body
.Llaxis_reader_cp_skip_header_expression_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_skip_header_expression, .-laxis_reader_cp_skip_header_expression
.p2align 2
.global laxis_reader_cp_body
.type laxis_reader_cp_body,%function
laxis_reader_cp_body:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_cp_body_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_reserve
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_body_lf
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_body_body_return
.Llaxis_reader_cp_body_lf:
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
    bl laxis_reader_cp_expression
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_body_lelf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_cp_body_body_return
.Llaxis_reader_cp_body_lelf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_body_lelef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_finish_body
    add sp, sp, #32
    b .Llaxis_reader_cp_body_body_return
.Llaxis_reader_cp_body_lelef:
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_body_body_return
.Llaxis_reader_cp_body_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_body, .-laxis_reader_cp_body
.p2align 2
.global laxis_reader_cp_module_name_reserved
.type laxis_reader_cp_module_name_reserved,%function
laxis_reader_cp_module_name_reserved:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_cp_module_name_reserved_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_module_name_reserved_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_if_word
    add sp, sp, #32
    cbz x0, .Llaxis_reader_cp_module_name_reserved_tf
    movz x0, #1
    b .Llaxis_reader_cp_module_name_reserved_body_return
.Llaxis_reader_cp_module_name_reserved_tf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_let_word
    add sp, sp, #32
    cbz x0, .Llaxis_reader_cp_module_name_reserved_tef
    movz x0, #1
    b .Llaxis_reader_cp_module_name_reserved_body_return
.Llaxis_reader_cp_module_name_reserved_tef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_equal_word
    add sp, sp, #32
    cbz x0, .Llaxis_reader_cp_module_name_reserved_teef
    movz x0, #1
    b .Llaxis_reader_cp_module_name_reserved_body_return
.Llaxis_reader_cp_module_name_reserved_teef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_equal_word
    add sp, sp, #32
    cbz x0, .Llaxis_reader_cp_module_name_reserved_teeef
    movz x0, #1
    b .Llaxis_reader_cp_module_name_reserved_body_return
.Llaxis_reader_cp_module_name_reserved_teeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_equal_word
    add sp, sp, #32
    b .Llaxis_reader_cp_module_name_reserved_body_return
.Llaxis_reader_cp_module_name_reserved_f:
    movz x0, #0
    b .Llaxis_reader_cp_module_name_reserved_body_return
.Llaxis_reader_cp_module_name_reserved_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_module_name_reserved, .-laxis_reader_cp_module_name_reserved
.p2align 2
.global laxis_reader_cp_named
.type laxis_reader_cp_named,%function
laxis_reader_cp_named:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_cp_named_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_name
    add sp, sp, #16
    cbz x0, .Llaxis_reader_cp_named_qf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_module_name_reserved
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_cp_named_qj
.Llaxis_reader_cp_named_qf:
    movz x0, #0
.Llaxis_reader_cp_named_qj:
    cbz x0, .Llaxis_reader_cp_named_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_cp_function_name
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_cp_named_tlf
    movz x0, #65474
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_named_body_return
.Llaxis_reader_cp_named_tlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_named_tlelf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_named_tleltlf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_cp_named_body_return
.Llaxis_reader_cp_named_tleltlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_params
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_named_tleltlelf
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_cp_named_body_return
.Llaxis_reader_cp_named_tleltlelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_cp_named_tleltlelef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_skip_header_expression
    add sp, sp, #32
    b .Llaxis_reader_cp_named_body_return
.Llaxis_reader_cp_named_tleltlelef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_body
    add sp, sp, #16
    b .Llaxis_reader_cp_named_body_return
.Llaxis_reader_cp_named_tlelf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_cp_named_tlelef
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_cp_named_body_return
.Llaxis_reader_cp_named_tlelef:
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_named_body_return
.Llaxis_reader_cp_named_f:
    movz x0, #65475
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_cp_named_body_return
.Llaxis_reader_cp_named_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_cp_named, .-laxis_reader_cp_named
.p2align 2
.global laxis_reader_compile_defn
.type laxis_reader_compile_defn,%function
laxis_reader_compile_defn:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_compile_defn_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_compile_defn_lf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_compile_defn_ltlf
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_compile_defn_body_return
.Llaxis_reader_compile_defn_ltlf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_compile_defn_ltleqf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_cp_equal_word
    add sp, sp, #32
    b .Llaxis_reader_compile_defn_ltleqj
.Llaxis_reader_compile_defn_ltleqf:
    movz x0, #0
.Llaxis_reader_compile_defn_ltleqj:
    cbz x0, .Llaxis_reader_compile_defn_ltlef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_next
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_compile_defn_ltletlf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_compile_defn_body_return
.Llaxis_reader_compile_defn_ltletlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_cp_named
    add sp, sp, #16
    b .Llaxis_reader_compile_defn_body_return
.Llaxis_reader_compile_defn_ltlef:
    movz x0, #65475
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_compile_defn_body_return
.Llaxis_reader_compile_defn_lf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_compile_defn_lef
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_compile_defn_body_return
.Llaxis_reader_compile_defn_lef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_compile_defn_leeqf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_cp_state
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_compile_defn_leeqj
.Llaxis_reader_compile_defn_leeqf:
    movz x0, #0
.Llaxis_reader_compile_defn_leeqj:
    cbz x0, .Llaxis_reader_compile_defn_leef
    movz x0, #1
    b .Llaxis_reader_compile_defn_body_return
.Llaxis_reader_compile_defn_leef:
    movz x0, #65476
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_compile_defn_body_return
.Llaxis_reader_compile_defn_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_compile_defn, .-laxis_reader_compile_defn
.section .note.GNU-stack,"",%progbits
