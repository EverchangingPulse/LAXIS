.text
.p2align 2
.global laxis_reader_device_name_matches
.type laxis_reader_device_name_matches,%function
laxis_reader_device_name_matches:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_device_name_matches_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_device_name_matches_f
    movz x0, #1
    b .Llaxis_reader_device_name_matches_body_return
.Llaxis_reader_device_name_matches_f:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_device_name_matches_evf
    sub x9, x29, #48
    ldr x0, [x9]
    cmp x0, #4
    b.hs .Llaxis_reader_device_name_matches_evtbad
    adrp x9, .Llaxis_reader_device_name_matches_evtdata
    add x9, x9, :lo12:.Llaxis_reader_device_name_matches_evtdata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_device_name_matches_evtdone
.Llaxis_reader_device_name_matches_evtbad:
    mov x0, #-1
.Llaxis_reader_device_name_matches_evtdone:
.pushsection .rodata
.Llaxis_reader_device_name_matches_evtdata:
.byte 116
.byte 105
.byte 109
.byte 101
.popsection
    b .Llaxis_reader_device_name_matches_evj
.Llaxis_reader_device_name_matches_evf:
    sub x9, x29, #48
    ldr x0, [x9]
    cmp x0, #12
    b.hs .Llaxis_reader_device_name_matches_evebad
    adrp x9, .Llaxis_reader_device_name_matches_evedata
    add x9, x9, :lo12:.Llaxis_reader_device_name_matches_evedata
    ldrb w0, [x9, x0]
    b .Llaxis_reader_device_name_matches_evedone
.Llaxis_reader_device_name_matches_evebad:
    mov x0, #-1
.Llaxis_reader_device_name_matches_evedone:
.pushsection .rodata
.Llaxis_reader_device_name_matches_evedata:
.byte 99
.byte 97
.byte 112
.byte 97
.byte 98
.byte 105
.byte 108
.byte 105
.byte 116
.byte 105
.byte 101
.byte 115
.popsection
.Llaxis_reader_device_name_matches_evj:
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
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_device_name_matches_elf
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
    b .Llaxis_reader_device_name_matches_body
.Llaxis_reader_device_name_matches_elf:
    movz x0, #0
    b .Llaxis_reader_device_name_matches_body_return
.Llaxis_reader_device_name_matches_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_device_name_matches, .-laxis_reader_device_name_matches
.p2align 2
.global laxis_reader_device_dispatch
.type laxis_reader_device_dispatch,%function
laxis_reader_device_dispatch:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
    str x5, [sp, #-16]!
.Llaxis_reader_device_dispatch_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_device_dispatch_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_device_dispatch_tf
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_device_dispatch_ttf
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_device_dispatch_body_return
.Llaxis_reader_device_dispatch_ttf:
    movz x0, #0
    b .Llaxis_reader_device_dispatch_body_return
.Llaxis_reader_device_dispatch_tf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_device_dispatch_body_return
.Llaxis_reader_device_dispatch_f:
    sub x9, x29, #48
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_device_dispatch_ef
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_device_dispatch_body_return
.Llaxis_reader_device_dispatch_ef:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_device_dispatch_eef
    movz x0, #65533
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_device_dispatch_body_return
.Llaxis_reader_device_dispatch_eef:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_device_dispatch_eeeqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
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
    bl laxis_reader_device_name_matches
    add sp, sp, #64
    b .Llaxis_reader_device_dispatch_eeeqj
.Llaxis_reader_device_dispatch_eeeqf:
    movz x0, #0
.Llaxis_reader_device_dispatch_eeeqj:
    cbz x0, .Llaxis_reader_device_dispatch_eeef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_device_dispatch_eeetf
    movz x0, #1
    b .Llaxis_reader_device_dispatch_body_return
.Llaxis_reader_device_dispatch_eeetf:
    movz x0, #65532
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_device_dispatch_body_return
.Llaxis_reader_device_dispatch_eeef:
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #12
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_device_dispatch_eeeeqf
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #1
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_device_name_matches
    add sp, sp, #64
    b .Llaxis_reader_device_dispatch_eeeeqj
.Llaxis_reader_device_dispatch_eeeeqf:
    movz x0, #0
.Llaxis_reader_device_dispatch_eeeeqj:
    cbz x0, .Llaxis_reader_device_dispatch_eeeef
    movz x0, #65531
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_device_dispatch_body_return
.Llaxis_reader_device_dispatch_eeeef:
    sub x9, x29, #64
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_device_dispatch_eeeeef
    movz x0, #2
    b .Llaxis_reader_device_dispatch_body_return
.Llaxis_reader_device_dispatch_eeeeef:
    movz x0, #65530
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_device_dispatch_body_return
.Llaxis_reader_device_dispatch_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_device_dispatch, .-laxis_reader_device_dispatch
.section .note.GNU-stack,"",%progbits
