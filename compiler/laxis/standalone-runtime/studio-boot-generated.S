.text
.p2align 2
.global laxis_reader_boot_hash
.type laxis_reader_boot_hash,%function
laxis_reader_boot_hash:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_boot_hash_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_boot_hash_f
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_boot_hash_body_return
.Llaxis_reader_boot_hash_f:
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
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_boot_source_byte
    add sp, sp, #32
    ldr x9, [sp], #16
    eor x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #435
    movk x0, #256, lsl #32
    ldr x9, [sp], #16
    mul x0, x9, x0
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
    b .Llaxis_reader_boot_hash_body
.Llaxis_reader_boot_hash_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_boot_hash, .-laxis_reader_boot_hash
.p2align 2
.global laxis_reader_boot_unsigned_digits
.type laxis_reader_boot_unsigned_digits,%function
laxis_reader_boot_unsigned_digits:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_boot_unsigned_digits_body:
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
    cbz x0, .Llaxis_reader_boot_unsigned_digits_lqf
    movz x0, #0
    b .Llaxis_reader_boot_unsigned_digits_lqj
.Llaxis_reader_boot_unsigned_digits_lqf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_boot_unsigned_digits
    add sp, sp, #32
.Llaxis_reader_boot_unsigned_digits_lqj:
    cbz x0, .Llaxis_reader_boot_unsigned_digits_lf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_unsigned_digits_body_return
.Llaxis_reader_boot_unsigned_digits_lf:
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
    bl laxis_studio_wire_put
    add sp, sp, #32
    b .Llaxis_reader_boot_unsigned_digits_body_return
.Llaxis_reader_boot_unsigned_digits_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_boot_unsigned_digits, .-laxis_reader_boot_unsigned_digits
.p2align 2
.global laxis_reader_boot_revision
.type laxis_reader_boot_revision,%function
laxis_reader_boot_revision:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_boot_revision_body:
    sub x9, x29, #48
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_boot_revision_qbytes
    add x1, x1, :lo12:.Llaxis_reader_boot_revision_qbytes
    mov x2, #18
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_boot_revision_qbytes:
.byte 40
.byte 110
.byte 97
.byte 116
.byte 105
.byte 118
.byte 101
.byte 45
.byte 98
.byte 117
.byte 110
.byte 100
.byte 108
.byte 101
.byte 45
.byte 105
.byte 100
.byte 32
.popsection
    cbz x0, .Llaxis_reader_boot_revision_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_revision_body_return
.Llaxis_reader_boot_revision_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_boot_unsigned_digits
    add sp, sp, #32
    cbz x0, .Llaxis_reader_boot_revision_ef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_revision_body_return
.Llaxis_reader_boot_revision_ef:
    sub x9, x29, #48
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_boot_revision_eeqbytes
    add x1, x1, :lo12:.Llaxis_reader_boot_revision_eeqbytes
    mov x2, #2
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_boot_revision_eeqbytes:
.byte 32
.byte 34
.popsection
    cbz x0, .Llaxis_reader_boot_revision_eef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_revision_body_return
.Llaxis_reader_boot_revision_eef:
    sub x9, x29, #48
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
    movz x0, #8997
    movk x0, #33826, lsl #16
    movk x0, #40164, lsl #32
    movk x0, #52210, lsl #48
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_boot_hash
    add sp, sp, #64
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_boot_unsigned_digits
    add sp, sp, #32
    cbz x0, .Llaxis_reader_boot_revision_eeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_revision_body_return
.Llaxis_reader_boot_revision_eeef:
    sub x9, x29, #48
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_boot_revision_eeeebytes
    add x1, x1, :lo12:.Llaxis_reader_boot_revision_eeeebytes
    mov x2, #3
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_boot_revision_eeeebytes:
.byte 34
.byte 41
.byte 10
.popsection
    b .Llaxis_reader_boot_revision_body_return
.Llaxis_reader_boot_revision_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_boot_revision, .-laxis_reader_boot_revision
.p2align 2
.global laxis_reader_boot_leaf_name
.type laxis_reader_boot_leaf_name,%function
laxis_reader_boot_leaf_name:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_boot_leaf_name_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_boot_leaf_name_f
    sub x9, x29, #32
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_boot_leaf_name_tbytes
    add x1, x1, :lo12:.Llaxis_reader_boot_leaf_name_tbytes
    mov x2, #22
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_boot_leaf_name_tbytes:
.byte 115
.byte 116
.byte 117
.byte 100
.byte 105
.byte 111
.byte 45
.byte 97
.byte 99
.byte 116
.byte 105
.byte 118
.byte 101
.byte 45
.byte 118
.byte 50
.byte 51
.byte 57
.byte 46
.byte 108
.byte 120
.byte 115
.popsection
    b .Llaxis_reader_boot_leaf_name_body_return
.Llaxis_reader_boot_leaf_name_f:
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
    cbz x0, .Llaxis_reader_boot_leaf_name_ef
    sub x9, x29, #32
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_boot_leaf_name_etbytes
    add x1, x1, :lo12:.Llaxis_reader_boot_leaf_name_etbytes
    mov x2, #27
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_boot_leaf_name_etbytes:
.byte 46
.byte 108
.byte 97
.byte 120
.byte 105
.byte 115
.byte 45
.byte 110
.byte 97
.byte 116
.byte 105
.byte 118
.byte 101
.byte 45
.byte 98
.byte 117
.byte 110
.byte 100
.byte 108
.byte 101
.byte 45
.byte 105
.byte 100
.byte 46
.byte 108
.byte 120
.byte 100
.popsection
    b .Llaxis_reader_boot_leaf_name_body_return
.Llaxis_reader_boot_leaf_name_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_boot_leaf_name_eeqf
    movz x0, #1
    b .Llaxis_reader_boot_leaf_name_eeqj
.Llaxis_reader_boot_leaf_name_eeqf:
    movz x0, #127
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_boot_leaf_name_eeqj:
    cbz x0, .Llaxis_reader_boot_leaf_name_eef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_leaf_name_body_return
.Llaxis_reader_boot_leaf_name_eef:
    sub x9, x29, #32
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_boot_leaf_name_eeeqbytes
    add x1, x1, :lo12:.Llaxis_reader_boot_leaf_name_eeeqbytes
    mov x2, #36
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_boot_leaf_name_eeeqbytes:
.byte 115
.byte 116
.byte 117
.byte 100
.byte 105
.byte 111
.byte 45
.byte 97
.byte 99
.byte 116
.byte 105
.byte 118
.byte 101
.byte 45
.byte 98
.byte 101
.byte 102
.byte 111
.byte 114
.byte 101
.byte 45
.byte 110
.byte 97
.byte 116
.byte 105
.byte 118
.byte 101
.byte 45
.byte 117
.byte 112
.byte 103
.byte 114
.byte 97
.byte 100
.byte 101
.byte 45
.popsection
    cbz x0, .Llaxis_reader_boot_leaf_name_eeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_leaf_name_body_return
.Llaxis_reader_boot_leaf_name_eeef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_boot_unsigned_digits
    add sp, sp, #32
    cbz x0, .Llaxis_reader_boot_leaf_name_eeeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_leaf_name_body_return
.Llaxis_reader_boot_leaf_name_eeeef:
    sub x9, x29, #32
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_boot_leaf_name_eeeeebytes
    add x1, x1, :lo12:.Llaxis_reader_boot_leaf_name_eeeeebytes
    mov x2, #4
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_boot_leaf_name_eeeeebytes:
.byte 46
.byte 108
.byte 120
.byte 115
.popsection
    b .Llaxis_reader_boot_leaf_name_body_return
.Llaxis_reader_boot_leaf_name_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_boot_leaf_name, .-laxis_reader_boot_leaf_name
.p2align 2
.global laxis_reader_boot_request
.type laxis_reader_boot_request,%function
laxis_reader_boot_request:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_boot_request_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_boot_name_wire
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_boot_leaf_name
    add sp, sp, #32
    cbz x0, .Llaxis_reader_boot_request_lf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_request_body_return
.Llaxis_reader_boot_request_lf:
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
    bl laxis_boot_file
    add sp, sp, #64
    b .Llaxis_reader_boot_request_body_return
.Llaxis_reader_boot_request_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_boot_request, .-laxis_reader_boot_request
.p2align 2
.global laxis_reader_boot_preserve
.type laxis_reader_boot_preserve,%function
laxis_reader_boot_preserve:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_boot_preserve_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #128
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_boot_preserve_f
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_preserve_body_return
.Llaxis_reader_boot_preserve_f:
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_boot_request
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_boot_preserve_elf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_preserve_body_return
.Llaxis_reader_boot_preserve_elf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_boot_preserve_elef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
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
    bl laxis_reader_boot_request
    add sp, sp, #64
    b .Llaxis_reader_boot_preserve_body_return
.Llaxis_reader_boot_preserve_elef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_boot_preserve_eleevf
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
    bl laxis_reader_boot_request
    add sp, sp, #64
    b .Llaxis_reader_boot_preserve_eleevj
.Llaxis_reader_boot_preserve_eleevf:
    movz x0, #0
.Llaxis_reader_boot_preserve_eleevj:
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_boot_preserve_eleelf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_preserve_body_return
.Llaxis_reader_boot_preserve_eleelf:
    sub x9, x29, #80
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_boot_preserve_eleelef
    movz x0, #0
    b .Llaxis_reader_boot_preserve_body_return
.Llaxis_reader_boot_preserve_eleelef:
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
    b .Llaxis_reader_boot_preserve_body
.Llaxis_reader_boot_preserve_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_boot_preserve, .-laxis_reader_boot_preserve
.p2align 2
.global laxis_reader_boot_update
.type laxis_reader_boot_update,%function
laxis_reader_boot_update:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_boot_update_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_boot_request
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_boot_update_lf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_update_body_return
.Llaxis_reader_boot_update_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_boot_update_lef
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_boot_request
    add sp, sp, #64
    b .Llaxis_reader_boot_update_body_return
.Llaxis_reader_boot_update_lef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_boot_request
    add sp, sp, #64
    cbz x0, .Llaxis_reader_boot_update_leef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_update_body_return
.Llaxis_reader_boot_update_leef:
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
    bl laxis_reader_boot_preserve
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_boot_update_leeelf
    sub x9, x29, #64
    ldr x0, [x9]
    b .Llaxis_reader_boot_update_body_return
.Llaxis_reader_boot_update_leeelf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #5
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_boot_request
    add sp, sp, #64
    cbz x0, .Llaxis_reader_boot_update_leeelef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_update_body_return
.Llaxis_reader_boot_update_leeelef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #7
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_boot_request
    add sp, sp, #64
    b .Llaxis_reader_boot_update_body_return
.Llaxis_reader_boot_update_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_boot_update, .-laxis_reader_boot_update
.p2align 2
.global laxis_reader_boot_override
.type laxis_reader_boot_override,%function
laxis_reader_boot_override:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_boot_override_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_boot_override_qf
    movz x0, #1
    b .Llaxis_reader_boot_override_qj
.Llaxis_reader_boot_override_qf:
    movz x0, #0
    movk x0, #16, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_boot_override_qj:
    cbz x0, .Llaxis_reader_boot_override_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_override_body_return
.Llaxis_reader_boot_override_f:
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
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_boot_request
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_boot_override_elf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_override_body_return
.Llaxis_reader_boot_override_elf:
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_boot_override_elef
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
    bl laxis_reader_boot_revision
    add sp, sp, #48
    cbz x0, .Llaxis_reader_boot_override_eletf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_override_body_return
.Llaxis_reader_boot_override_eletf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_boot_request
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_boot_override_eletelf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_override_body_return
.Llaxis_reader_boot_override_eletelf:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_boot_override_eletelevf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #6
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_boot_request
    add sp, sp, #64
    b .Llaxis_reader_boot_override_eletelevj
.Llaxis_reader_boot_override_eletelevf:
    movz x0, #0
.Llaxis_reader_boot_override_eletelevj:
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_boot_override_eletelelf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_boot_override_body_return
.Llaxis_reader_boot_override_eletelelf:
    sub x9, x29, #112
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_boot_override_eletelelef
    movz x0, #0
    b .Llaxis_reader_boot_override_body_return
.Llaxis_reader_boot_override_eletelelef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_boot_update
    add sp, sp, #32
    b .Llaxis_reader_boot_override_body_return
.Llaxis_reader_boot_override_elef:
    movz x0, #0
    b .Llaxis_reader_boot_override_body_return
.Llaxis_reader_boot_override_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_boot_override, .-laxis_reader_boot_override
.section .note.GNU-stack,"",%progbits
