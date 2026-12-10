.text
.p2align 2
.global laxis_reader_plan_between
.type laxis_reader_plan_between,%function
laxis_reader_plan_between:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_plan_between_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_plan_between_f
    movz x0, #0
    b .Llaxis_reader_plan_between_body_return
.Llaxis_reader_plan_between_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_plan_between_ef
    movz x0, #0
    b .Llaxis_reader_plan_between_body_return
.Llaxis_reader_plan_between_ef:
    movz x0, #1
    b .Llaxis_reader_plan_between_body_return
.Llaxis_reader_plan_between_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_plan_between, .-laxis_reader_plan_between
.p2align 2
.global laxis_reader_plan_key_byte
.type laxis_reader_plan_key_byte,%function
laxis_reader_plan_key_byte:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_plan_key_byte_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_key_byte_f
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #7
    b.hs .Llaxis_reader_plan_key_byte_tbad
    adrp x9, .Llaxis_reader_plan_key_byte_tdata
    add x9, x9, :lo12:.Llaxis_reader_plan_key_byte_tdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_plan_key_byte_tdone
.Llaxis_reader_plan_key_byte_tbad:
    mov x0, #-1
.Llaxis_reader_plan_key_byte_tdone:
.pushsection .rodata
.Llaxis_reader_plan_key_byte_tdata:
.byte 60
.byte 101
.byte 110
.byte 116
.byte 114
.byte 121
.byte 62
.popsection
    b .Llaxis_reader_plan_key_byte_body_return
.Llaxis_reader_plan_key_byte_f:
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
    cbz x0, .Llaxis_reader_plan_key_byte_ef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #33
    b.hs .Llaxis_reader_plan_key_byte_etbad
    adrp x9, .Llaxis_reader_plan_key_byte_etdata
    add x9, x9, :lo12:.Llaxis_reader_plan_key_byte_etdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_plan_key_byte_etdone
.Llaxis_reader_plan_key_byte_etbad:
    mov x0, #-1
.Llaxis_reader_plan_key_byte_etdone:
.pushsection .rodata
.Llaxis_reader_plan_key_byte_etdata:
.byte 33
.byte 108
.byte 97
.byte 120
.byte 105
.byte 115
.byte 45
.byte 111
.byte 114
.byte 105
.byte 103
.byte 105
.byte 110
.byte 97
.byte 108
.byte 45
.byte 112
.byte 114
.byte 111
.byte 109
.byte 105
.byte 115
.byte 101
.byte 45
.byte 112
.byte 114
.byte 111
.byte 103
.byte 114
.byte 97
.byte 109
.byte 115
.byte 33
.popsection
    b .Llaxis_reader_plan_key_byte_body_return
.Llaxis_reader_plan_key_byte_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_key_byte_eef
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #41
    b.hs .Llaxis_reader_plan_key_byte_eetbad
    adrp x9, .Llaxis_reader_plan_key_byte_eetdata
    add x9, x9, :lo12:.Llaxis_reader_plan_key_byte_eetdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_plan_key_byte_eetdone
.Llaxis_reader_plan_key_byte_eetbad:
    mov x0, #-1
.Llaxis_reader_plan_key_byte_eetdone:
.pushsection .rodata
.Llaxis_reader_plan_key_byte_eetdata:
.byte 33
.byte 108
.byte 97
.byte 120
.byte 105
.byte 115
.byte 45
.byte 111
.byte 114
.byte 105
.byte 103
.byte 105
.byte 110
.byte 97
.byte 108
.byte 45
.byte 105
.byte 115
.byte 111
.byte 108
.byte 97
.byte 116
.byte 101
.byte 100
.byte 45
.byte 115
.byte 101
.byte 113
.byte 117
.byte 101
.byte 110
.byte 99
.byte 101
.byte 45
.byte 108
.byte 101
.byte 97
.byte 118
.byte 101
.byte 115
.byte 33
.popsection
    b .Llaxis_reader_plan_key_byte_body_return
.Llaxis_reader_plan_key_byte_eef:
    sub x9, x29, #32
    ldr x0, [x9]
    cmp x0, #19
    b.hs .Llaxis_reader_plan_key_byte_eeebad
    adrp x9, .Llaxis_reader_plan_key_byte_eeedata
    add x9, x9, :lo12:.Llaxis_reader_plan_key_byte_eeedata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_plan_key_byte_eeedone
.Llaxis_reader_plan_key_byte_eeebad:
    mov x0, #-1
.Llaxis_reader_plan_key_byte_eeedone:
.pushsection .rodata
.Llaxis_reader_plan_key_byte_eeedata:
.byte 33
.byte 108
.byte 97
.byte 120
.byte 105
.byte 115
.byte 45
.byte 112
.byte 114
.byte 101
.byte 112
.byte 97
.byte 114
.byte 101
.byte 100
.byte 45
.byte 105
.byte 114
.byte 33
.popsection
    b .Llaxis_reader_plan_key_byte_body_return
.Llaxis_reader_plan_key_byte_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_plan_key_byte, .-laxis_reader_plan_key_byte
.p2align 2
.global laxis_reader_plan_key_equal
.type laxis_reader_plan_key_equal,%function
laxis_reader_plan_key_equal:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_plan_key_equal_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_key_equal_f
    movz x0, #1
    b .Llaxis_reader_plan_key_equal_body_return
.Llaxis_reader_plan_key_equal_f:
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
    bl laxis_reader_plan_key_byte
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_key_equal_ef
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
    b .Llaxis_reader_plan_key_equal_body
.Llaxis_reader_plan_key_equal_ef:
    movz x0, #0
    b .Llaxis_reader_plan_key_equal_body_return
.Llaxis_reader_plan_key_equal_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_plan_key_equal, .-laxis_reader_plan_key_equal
.p2align 2
.global laxis_reader_plan_key_is
.type laxis_reader_plan_key_is,%function
laxis_reader_plan_key_is:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_plan_key_is_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_key_is_f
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
    bl laxis_reader_plan_key_equal
    add sp, sp, #64
    b .Llaxis_reader_plan_key_is_body_return
.Llaxis_reader_plan_key_is_f:
    movz x0, #0
    b .Llaxis_reader_plan_key_is_body_return
.Llaxis_reader_plan_key_is_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_plan_key_is, .-laxis_reader_plan_key_is
.p2align 2
.global laxis_reader_plan_find_companion
.type laxis_reader_plan_find_companion,%function
laxis_reader_plan_find_companion:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_plan_find_companion_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_startup_plan_word
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_find_companion_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_find_companion_body_return
.Llaxis_reader_plan_find_companion_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_startup_plan_word
    add sp, sp, #32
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
    cbz x0, .Llaxis_reader_plan_find_companion_elf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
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
    bl laxis_bundle_record
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_bundle_difference
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_find_companion_eltf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_plan_find_companion_body_return
.Llaxis_reader_plan_find_companion_eltf:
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
    b .Llaxis_reader_plan_find_companion_body
.Llaxis_reader_plan_find_companion_elf:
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
    b .Llaxis_reader_plan_find_companion_body
.Llaxis_reader_plan_find_companion_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_plan_find_companion, .-laxis_reader_plan_find_companion
.p2align 2
.global laxis_reader_plan_resolve_unit
.type laxis_reader_plan_resolve_unit,%function
laxis_reader_plan_resolve_unit:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_plan_resolve_unit_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #7
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_plan_key_is
    add sp, sp, #64
    cbz x0, .Llaxis_reader_plan_resolve_unit_f
    movz x0, #0
    b .Llaxis_reader_plan_resolve_unit_body_return
.Llaxis_reader_plan_resolve_unit_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    movz x0, #33
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_plan_key_is
    add sp, sp, #64
    cbz x0, .Llaxis_reader_plan_resolve_unit_ef
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_resolve_unit_body_return
.Llaxis_reader_plan_resolve_unit_ef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    movz x0, #41
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_plan_key_is
    add sp, sp, #64
    cbz x0, .Llaxis_reader_plan_resolve_unit_eef
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_resolve_unit_body_return
.Llaxis_reader_plan_resolve_unit_eef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65532
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    movz x0, #19
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_plan_key_is
    add sp, sp, #64
    cbz x0, .Llaxis_reader_plan_resolve_unit_eeef
    movz x0, #65532
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_resolve_unit_body_return
.Llaxis_reader_plan_resolve_unit_eeef:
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
    bl laxis_reader_plan_find_companion
    add sp, sp, #64
    b .Llaxis_reader_plan_resolve_unit_body_return
.Llaxis_reader_plan_resolve_unit_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_plan_resolve_unit, .-laxis_reader_plan_resolve_unit
.p2align 2
.global laxis_reader_plan_valid_span
.type laxis_reader_plan_valid_span,%function
laxis_reader_plan_valid_span:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_plan_valid_span_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_startup_plan_word
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_plan_between
    add sp, sp, #48
    cbz x0, .Llaxis_reader_plan_valid_span_f
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_startup_plan_word
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_plan_between
    add sp, sp, #48
    b .Llaxis_reader_plan_valid_span_body_return
.Llaxis_reader_plan_valid_span_f:
    movz x0, #0
    b .Llaxis_reader_plan_valid_span_body_return
.Llaxis_reader_plan_valid_span_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_plan_valid_span, .-laxis_reader_plan_valid_span
.p2align 2
.global laxis_reader_plan_compact
.type laxis_reader_plan_compact,%function
laxis_reader_plan_compact:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_plan_compact_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_plan_compact_f
    movz x0, #0
    b .Llaxis_reader_plan_compact_body_return
.Llaxis_reader_plan_compact_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_compact_ef
    movz x0, #0
    b .Llaxis_reader_plan_compact_body_return
.Llaxis_reader_plan_compact_ef:
    movz x0, #1
    b .Llaxis_reader_plan_compact_body_return
.Llaxis_reader_plan_compact_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_plan_compact, .-laxis_reader_plan_compact
.p2align 2
.global laxis_reader_plan_seed_match
.type laxis_reader_plan_seed_match,%function
laxis_reader_plan_seed_match:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_plan_seed_match_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_startup_plan_span
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_startup_plan_span
    add sp, sp, #48
    str x0, [sp, #-16]!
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
    bl laxis_reader_plan_valid_span
    add sp, sp, #48
    cbz x0, .Llaxis_reader_plan_seed_match_llf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_seed_match_lltf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_startup_plan_word
    add sp, sp, #32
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
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_startup_plan_word
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #128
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
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_bundle_difference
    add sp, sp, #48
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_plan_seed_match_body_return
.Llaxis_reader_plan_seed_match_lltf:
    movz x0, #0
    b .Llaxis_reader_plan_seed_match_body_return
.Llaxis_reader_plan_seed_match_llf:
    movz x0, #0
    b .Llaxis_reader_plan_seed_match_body_return
.Llaxis_reader_plan_seed_match_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_plan_seed_match, .-laxis_reader_plan_seed_match
.p2align 2
.global laxis_reader_plan_compact_valid
.type laxis_reader_plan_compact_valid,%function
laxis_reader_plan_compact_valid:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_plan_compact_valid_body:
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
    bl laxis_startup_plan_span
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
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_startup_plan_span
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_startup_plan_word
    add sp, sp, #32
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
    sub x9, x29, #80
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
    bl laxis_reader_plan_between
    add sp, sp, #48
    cbz x0, .Llaxis_reader_plan_compact_valid_lllf
    sub x9, x29, #96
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
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_plan_between
    add sp, sp, #48
    cbz x0, .Llaxis_reader_plan_compact_valid_llltf
    movz x0, #0
    str x0, [sp, #-16]!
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
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_startup_plan_span
    add sp, sp, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_plan_compact_valid_lllttqf
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_startup_plan_span
    add sp, sp, #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_plan_compact_valid_lllttqj
.Llaxis_reader_plan_compact_valid_lllttqf:
    movz x0, #0
.Llaxis_reader_plan_compact_valid_lllttqj:
    cbz x0, .Llaxis_reader_plan_compact_valid_lllttf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_compact_valid_llltttf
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
    bl laxis_reader_plan_seed_match
    add sp, sp, #80
    b .Llaxis_reader_plan_compact_valid_body_return
.Llaxis_reader_plan_compact_valid_llltttf:
    movz x0, #1
    b .Llaxis_reader_plan_compact_valid_body_return
.Llaxis_reader_plan_compact_valid_lllttf:
    movz x0, #0
    b .Llaxis_reader_plan_compact_valid_body_return
.Llaxis_reader_plan_compact_valid_llltf:
    movz x0, #0
    b .Llaxis_reader_plan_compact_valid_body_return
.Llaxis_reader_plan_compact_valid_lllf:
    movz x0, #0
    b .Llaxis_reader_plan_compact_valid_body_return
.Llaxis_reader_plan_compact_valid_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_plan_compact_valid, .-laxis_reader_plan_compact_valid
.p2align 2
.global laxis_reader_plan_action_ref
.type laxis_reader_plan_action_ref,%function
laxis_reader_plan_action_ref:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_plan_action_ref_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_action_ref_f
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
    bl laxis_startup_plan_span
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
    bl laxis_startup_plan_span
    add sp, sp, #48
    str x0, [sp, #-16]!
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
    bl laxis_startup_plan_word
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_plan_find_companion
    add sp, sp, #64
    b .Llaxis_reader_plan_action_ref_body_return
.Llaxis_reader_plan_action_ref_f:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_action_ref_body_return
.Llaxis_reader_plan_action_ref_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_plan_action_ref, .-laxis_reader_plan_action_ref
.p2align 2
.global laxis_reader_plan_stage_action
.type laxis_reader_plan_stage_action,%function
laxis_reader_plan_stage_action:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_plan_stage_action_body:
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
    bl laxis_startup_plan_span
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
    bl laxis_startup_plan_span
    add sp, sp, #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_plan_valid_span
    add sp, sp, #48
    cbz x0, .Llaxis_reader_plan_stage_action_f
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_plan_compact
    add sp, sp, #16
    cbz x0, .Llaxis_reader_plan_stage_action_tf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_plan_stage_action_ttqf
    movz x0, #0
    b .Llaxis_reader_plan_stage_action_ttqj
.Llaxis_reader_plan_stage_action_ttqf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_stage_action_ttqerf
    movz x0, #5
    b .Llaxis_reader_plan_stage_action_ttqerj
.Llaxis_reader_plan_stage_action_ttqerf:
    movz x0, #4
.Llaxis_reader_plan_stage_action_ttqerj:
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_plan_stage_action_ttqj:
    cbz x0, .Llaxis_reader_plan_stage_action_ttf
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_plan_compact_valid
    add sp, sp, #64
    cbz x0, .Llaxis_reader_plan_stage_action_tttf
    sub x9, x29, #16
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
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #96]
    ldr x1, [sp, #80]
    ldr x2, [sp, #64]
    ldr x3, [sp, #48]
    ldr x4, [sp, #32]
    ldr x5, [sp, #16]
    ldr x6, [sp, #0]
    bl laxis_startup_plan_append
    add sp, sp, #112
    cbz x0, .Llaxis_reader_plan_stage_action_ttttf
    movz x0, #65513
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_stage_action_body_return
.Llaxis_reader_plan_stage_action_ttttf:
    movz x0, #0
    b .Llaxis_reader_plan_stage_action_body_return
.Llaxis_reader_plan_stage_action_tttf:
    movz x0, #65514
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_stage_action_body_return
.Llaxis_reader_plan_stage_action_ttf:
    movz x0, #65515
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_stage_action_body_return
.Llaxis_reader_plan_stage_action_tf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_stage_action_teqf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_plan_stage_action_teqtf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_plan_stage_action_teqtj
.Llaxis_reader_plan_stage_action_teqtf:
    movz x0, #1
.Llaxis_reader_plan_stage_action_teqtj:
    b .Llaxis_reader_plan_stage_action_teqj
.Llaxis_reader_plan_stage_action_teqf:
    movz x0, #0
.Llaxis_reader_plan_stage_action_teqj:
    cbz x0, .Llaxis_reader_plan_stage_action_tef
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
    bl laxis_reader_plan_action_ref
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_stage_action_tetlqf
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_plan_stage_action_tetlqj
.Llaxis_reader_plan_stage_action_tetlqf:
    movz x0, #0
.Llaxis_reader_plan_stage_action_tetlqj:
    cbz x0, .Llaxis_reader_plan_stage_action_tetlf
    movz x0, #65516
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_stage_action_body_return
.Llaxis_reader_plan_stage_action_tetlf:
    sub x9, x29, #16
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
    sub x9, x29, #32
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
    bl laxis_startup_plan_append
    add sp, sp, #112
    cbz x0, .Llaxis_reader_plan_stage_action_tetlef
    movz x0, #65513
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_stage_action_body_return
.Llaxis_reader_plan_stage_action_tetlef:
    movz x0, #0
    b .Llaxis_reader_plan_stage_action_body_return
.Llaxis_reader_plan_stage_action_tef:
    movz x0, #65515
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_stage_action_body_return
.Llaxis_reader_plan_stage_action_f:
    movz x0, #65515
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_stage_action_body_return
.Llaxis_reader_plan_stage_action_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_plan_stage_action, .-laxis_reader_plan_stage_action
.p2align 2
.global laxis_reader_plan_walk_unit
.type laxis_reader_plan_walk_unit,%function
laxis_reader_plan_walk_unit:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_plan_walk_unit_body:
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
    bl laxis_startup_plan_span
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
    bl laxis_startup_plan_span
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
    bl laxis_reader_plan_valid_span
    add sp, sp, #48
    cbz x0, .Llaxis_reader_plan_walk_unit_llf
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
    bl laxis_startup_plan_word
    add sp, sp, #32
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
    bl laxis_reader_plan_resolve_unit
    add sp, sp, #48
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
    cbz x0, .Llaxis_reader_plan_walk_unit_lltlf
    movz x0, #65516
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_walk_unit_body_return
.Llaxis_reader_plan_walk_unit_lltlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_startup_plan_mark
    add sp, sp, #32
    cbz x0, .Llaxis_reader_plan_walk_unit_lltlef
    movz x0, #65516
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_walk_unit_body_return
.Llaxis_reader_plan_walk_unit_lltlef:
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_plan_walk_unit_body_return
.Llaxis_reader_plan_walk_unit_llf:
    movz x0, #65515
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_walk_unit_body_return
.Llaxis_reader_plan_walk_unit_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_plan_walk_unit, .-laxis_reader_plan_walk_unit
.p2align 2
.global laxis_reader_plan_walk
.type laxis_reader_plan_walk,%function
laxis_reader_plan_walk:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_plan_walk_body:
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
    bl laxis_startup_plan_word
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_walk_f
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_walk_tqf
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_startup_plan_word
    add sp, sp, #32
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_plan_walk_tqj
.Llaxis_reader_plan_walk_tqf:
    movz x0, #0
.Llaxis_reader_plan_walk_tqj:
    cbz x0, .Llaxis_reader_plan_walk_tf
    movz x0, #0
    b .Llaxis_reader_plan_walk_body_return
.Llaxis_reader_plan_walk_tf:
    movz x0, #65516
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_walk_body_return
.Llaxis_reader_plan_walk_f:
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
    bl laxis_startup_plan_span
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_walk_elf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_walk_eltf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_plan_walk_unit
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65532
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_plan_walk_elttlf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_plan_walk_body_return
.Llaxis_reader_plan_walk_elttlf:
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
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_plan_walk_elttlecbbbbbaf
    sub x9, x29, #96
    ldr x0, [x9]
    b .Llaxis_reader_plan_walk_elttlecbbbbbaj
.Llaxis_reader_plan_walk_elttlecbbbbbaf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
.Llaxis_reader_plan_walk_elttlecbbbbbaj:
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
    b .Llaxis_reader_plan_walk_body
.Llaxis_reader_plan_walk_eltf:
    movz x0, #65515
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_walk_body_return
.Llaxis_reader_plan_walk_elf:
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
    cbz x0, .Llaxis_reader_plan_walk_elef
    movz x0, #65515
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_walk_body_return
.Llaxis_reader_plan_walk_elef:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_walk_eleef
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_plan_walk_eleetf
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
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_walk_eleettcbbbaf
    sub x9, x29, #32
    ldr x0, [x9]
    b .Llaxis_reader_plan_walk_eleettcbbbaj
.Llaxis_reader_plan_walk_eleettcbbbaf:
    sub x9, x29, #64
    ldr x0, [x9]
.Llaxis_reader_plan_walk_eleettcbbbaj:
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
    b .Llaxis_reader_plan_walk_body
.Llaxis_reader_plan_walk_eleetf:
    movz x0, #65515
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_walk_body_return
.Llaxis_reader_plan_walk_eleef:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_walk_eleeef
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_plan_walk_eleeetf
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
    movz x0, #5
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
    b .Llaxis_reader_plan_walk_body
.Llaxis_reader_plan_walk_eleeetf:
    movz x0, #65515
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_walk_body_return
.Llaxis_reader_plan_walk_eleeef:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #7
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_plan_between
    add sp, sp, #48
    cbz x0, .Llaxis_reader_plan_walk_eleeeef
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
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_plan_stage_action
    add sp, sp, #96
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_plan_walk_eleeeetlf
    sub x9, x29, #128
    ldr x0, [x9]
    b .Llaxis_reader_plan_walk_body_return
.Llaxis_reader_plan_walk_eleeeetlf:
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
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    stur x5, [x29, #-96]
    sub sp, x29, #96
    b .Llaxis_reader_plan_walk_body
.Llaxis_reader_plan_walk_eleeeef:
    movz x0, #65515
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_plan_walk_body_return
.Llaxis_reader_plan_walk_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_plan_walk, .-laxis_reader_plan_walk
.p2align 2
.global laxis_reader_startup_stage_plan
.type laxis_reader_startup_stage_plan,%function
laxis_reader_startup_stage_plan:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_startup_stage_plan_body:
    sub x9, x29, #16
    ldr x0, [x9]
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
    ldr x0, [sp, #80]
    ldr x1, [sp, #64]
    ldr x2, [sp, #48]
    ldr x3, [sp, #32]
    ldr x4, [sp, #16]
    ldr x5, [sp, #0]
    bl laxis_reader_plan_walk
    add sp, sp, #96
    b .Llaxis_reader_startup_stage_plan_body_return
.Llaxis_reader_startup_stage_plan_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_startup_stage_plan, .-laxis_reader_startup_stage_plan
.section .note.GNU-stack,"",%progbits
