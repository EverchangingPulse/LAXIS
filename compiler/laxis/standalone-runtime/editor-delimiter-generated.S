.text
.p2align 2
.global laxis_reader_studio_json_negative_digits
.type laxis_reader_studio_json_negative_digits,%function
laxis_reader_studio_json_negative_digits:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_studio_json_negative_digits_body:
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
    cbz x0, .Llaxis_reader_studio_json_negative_digits_lqf
    movz x0, #0
    b .Llaxis_reader_studio_json_negative_digits_lqj
.Llaxis_reader_studio_json_negative_digits_lqf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_studio_json_negative_digits
    add sp, sp, #32
.Llaxis_reader_studio_json_negative_digits_lqj:
    cbz x0, .Llaxis_reader_studio_json_negative_digits_lf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_studio_json_negative_digits_body_return
.Llaxis_reader_studio_json_negative_digits_lf:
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
    b .Llaxis_reader_studio_json_negative_digits_body_return
.Llaxis_reader_studio_json_negative_digits_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_studio_json_negative_digits, .-laxis_reader_studio_json_negative_digits
.p2align 2
.global laxis_reader_studio_json_integer
.type laxis_reader_studio_json_integer,%function
laxis_reader_studio_json_integer:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_studio_json_integer_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_studio_json_integer_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #45
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_studio_json_integer_tf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_studio_json_integer_body_return
.Llaxis_reader_studio_json_integer_tf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_studio_json_negative_digits
    add sp, sp, #32
    b .Llaxis_reader_studio_json_integer_body_return
.Llaxis_reader_studio_json_integer_f:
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
    bl laxis_reader_studio_json_negative_digits
    add sp, sp, #32
    b .Llaxis_reader_studio_json_integer_body_return
.Llaxis_reader_studio_json_integer_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_studio_json_integer, .-laxis_reader_studio_json_integer
.p2align 2
.global laxis_reader_editor_step_width
.type laxis_reader_editor_step_width,%function
laxis_reader_editor_step_width:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_editor_step_width_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #55296
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_editor_step_width_f
    movz x0, #1
    b .Llaxis_reader_editor_step_width_body_return
.Llaxis_reader_editor_step_width_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #56320
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_editor_step_width_ef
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
    bl laxis_editor_char
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #56320
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_editor_step_width_etlf
    movz x0, #1
    b .Llaxis_reader_editor_step_width_body_return
.Llaxis_reader_editor_step_width_etlf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #57344
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_editor_step_width_etlef
    movz x0, #2
    b .Llaxis_reader_editor_step_width_body_return
.Llaxis_reader_editor_step_width_etlef:
    movz x0, #1
    b .Llaxis_reader_editor_step_width_body_return
.Llaxis_reader_editor_step_width_ef:
    movz x0, #1
    b .Llaxis_reader_editor_step_width_body_return
.Llaxis_reader_editor_step_width_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_editor_step_width, .-laxis_reader_editor_step_width
.p2align 2
.global laxis_reader_editor_next
.type laxis_reader_editor_next,%function
laxis_reader_editor_next:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_editor_next_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_editor_char
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_next_lqf
    movz x0, #1
    b .Llaxis_reader_editor_next_lqj
.Llaxis_reader_editor_next_lqf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #9
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_editor_next_lqj:
    cbz x0, .Llaxis_reader_editor_next_lf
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
    b .Llaxis_reader_editor_next_body
.Llaxis_reader_editor_next_lf:
    sub x9, x29, #48
    ldr x0, [x9]
    b .Llaxis_reader_editor_next_body_return
.Llaxis_reader_editor_next_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_editor_next, .-laxis_reader_editor_next
.p2align 2
.global laxis_reader_editor_sample_depth
.type laxis_reader_editor_sample_depth,%function
laxis_reader_editor_sample_depth:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_editor_sample_depth_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_sample_depth_qf
    movz x0, #1
    b .Llaxis_reader_editor_sample_depth_qj
.Llaxis_reader_editor_sample_depth_qf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_editor_sample_depth_qj:
    cbz x0, .Llaxis_reader_editor_sample_depth_f
    movz x0, #0
    b .Llaxis_reader_editor_sample_depth_body_return
.Llaxis_reader_editor_sample_depth_f:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_sample_depth_evqf
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    b .Llaxis_reader_editor_sample_depth_evqj
.Llaxis_reader_editor_sample_depth_evqf:
    movz x0, #0
.Llaxis_reader_editor_sample_depth_evqj:
    cbz x0, .Llaxis_reader_editor_sample_depth_evf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_editor_next
    add sp, sp, #32
    str x0, [sp, #-16]!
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
    bl laxis_editor_stack_get
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_sample_depth_evtf
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_editor_sample_depth_evtj
.Llaxis_reader_editor_sample_depth_evtf:
    sub x9, x29, #48
    ldr x0, [x9]
.Llaxis_reader_editor_sample_depth_evtj:
    b .Llaxis_reader_editor_sample_depth_evj
.Llaxis_reader_editor_sample_depth_evf:
    sub x9, x29, #48
    ldr x0, [x9]
.Llaxis_reader_editor_sample_depth_evj:
    str x0, [sp, #-16]!
    movz x0, #128
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_editor_sample_depth_elf
    movz x0, #128
    b .Llaxis_reader_editor_sample_depth_body_return
.Llaxis_reader_editor_sample_depth_elf:
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_editor_sample_depth_body_return
.Llaxis_reader_editor_sample_depth_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_editor_sample_depth, .-laxis_reader_editor_sample_depth
.p2align 2
.global laxis_reader_editor_mode
.type laxis_reader_editor_mode,%function
laxis_reader_editor_mode:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_editor_mode_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #3
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_mode_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #10
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_mode_tf
    movz x0, #0
    b .Llaxis_reader_editor_mode_body_return
.Llaxis_reader_editor_mode_tf:
    movz x0, #3
    b .Llaxis_reader_editor_mode_body_return
.Llaxis_reader_editor_mode_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_mode_ef
    movz x0, #1
    b .Llaxis_reader_editor_mode_body_return
.Llaxis_reader_editor_mode_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_mode_eef
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #34
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_mode_eetf
    movz x0, #0
    b .Llaxis_reader_editor_mode_body_return
.Llaxis_reader_editor_mode_eetf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #92
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_mode_eetef
    movz x0, #2
    b .Llaxis_reader_editor_mode_body_return
.Llaxis_reader_editor_mode_eetef:
    movz x0, #1
    b .Llaxis_reader_editor_mode_body_return
.Llaxis_reader_editor_mode_eef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #59
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_mode_eeef
    movz x0, #3
    b .Llaxis_reader_editor_mode_body_return
.Llaxis_reader_editor_mode_eeef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #34
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_mode_eeeef
    movz x0, #1
    b .Llaxis_reader_editor_mode_body_return
.Llaxis_reader_editor_mode_eeeef:
    movz x0, #0
    b .Llaxis_reader_editor_mode_body_return
.Llaxis_reader_editor_mode_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_editor_mode, .-laxis_reader_editor_mode
.p2align 2
.global laxis_reader_editor_delimiter
.type laxis_reader_editor_delimiter,%function
laxis_reader_editor_delimiter:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_editor_delimiter_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_delimiter_f
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #40
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_delimiter_tf
    movz x0, #41
    b .Llaxis_reader_editor_delimiter_body_return
.Llaxis_reader_editor_delimiter_tf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #91
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_delimiter_tef
    movz x0, #93
    b .Llaxis_reader_editor_delimiter_body_return
.Llaxis_reader_editor_delimiter_tef:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #41
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_delimiter_teeqf
    movz x0, #1
    b .Llaxis_reader_editor_delimiter_teeqj
.Llaxis_reader_editor_delimiter_teeqf:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #93
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_editor_delimiter_teeqj:
    cbz x0, .Llaxis_reader_editor_delimiter_teef
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_editor_delimiter_teetqf
    sub x9, x29, #32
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
    sub x0, x9, x0
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_editor_stack_get
    add sp, sp, #32
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    b .Llaxis_reader_editor_delimiter_teetqj
.Llaxis_reader_editor_delimiter_teetqf:
    movz x0, #0
.Llaxis_reader_editor_delimiter_teetqj:
    cbz x0, .Llaxis_reader_editor_delimiter_teetf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_editor_delimiter_body_return
.Llaxis_reader_editor_delimiter_teetf:
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_editor_delimiter_body_return
.Llaxis_reader_editor_delimiter_teef:
    movz x0, #0
    b .Llaxis_reader_editor_delimiter_body_return
.Llaxis_reader_editor_delimiter_f:
    movz x0, #0
    b .Llaxis_reader_editor_delimiter_body_return
.Llaxis_reader_editor_delimiter_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_editor_delimiter, .-laxis_reader_editor_delimiter
.p2align 2
.global laxis_reader_editor_span
.type laxis_reader_editor_span,%function
laxis_reader_editor_span:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_editor_span_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_span_qf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #91
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    b .Llaxis_reader_editor_span_qj
.Llaxis_reader_editor_span_qf:
    sub x9, x29, #16
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_editor_span_qebytes
    add x1, x1, :lo12:.Llaxis_reader_editor_span_qebytes
    mov x2, #2
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_editor_span_qebytes:
.byte 44
.byte 91
.popsection
.Llaxis_reader_editor_span_qj:
    cbz x0, .Llaxis_reader_editor_span_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_editor_span_body_return
.Llaxis_reader_editor_span_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_studio_json_integer
    add sp, sp, #32
    cbz x0, .Llaxis_reader_editor_span_ef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_editor_span_body_return
.Llaxis_reader_editor_span_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #44
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    cbz x0, .Llaxis_reader_editor_span_eef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_editor_span_body_return
.Llaxis_reader_editor_span_eef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_studio_json_integer
    add sp, sp, #32
    cbz x0, .Llaxis_reader_editor_span_eeef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_editor_span_body_return
.Llaxis_reader_editor_span_eeef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #93
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_studio_wire_put
    add sp, sp, #32
    b .Llaxis_reader_editor_span_body_return
.Llaxis_reader_editor_span_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_editor_span, .-laxis_reader_editor_span
.p2align 2
.global laxis_reader_editor_scan
.type laxis_reader_editor_scan,%function
laxis_reader_editor_scan:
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
.Llaxis_reader_editor_scan_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_editor_char
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_scan_lvf
    sub x9, x29, #16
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_editor_sample_depth
    add sp, sp, #64
    b .Llaxis_reader_editor_scan_lvj
.Llaxis_reader_editor_scan_lvf:
    sub x9, x29, #96
    ldr x0, [x9]
.Llaxis_reader_editor_scan_lvj:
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
    cbz x0, .Llaxis_reader_editor_scan_llf
    sub x9, x29, #160
    ldr x0, [x9]
    b .Llaxis_reader_editor_scan_body_return
.Llaxis_reader_editor_scan_llf:
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_editor_scan_llef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_editor_scan_body_return
.Llaxis_reader_editor_scan_llef:
    sub x9, x29, #16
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
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_editor_delimiter
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_scan_lleelvf
    movz x0, #0
    b .Llaxis_reader_editor_scan_lleelvj
.Llaxis_reader_editor_scan_lleelvf:
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    movk x0, #1, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
.Llaxis_reader_editor_scan_lleelvj:
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_editor_scan_lleellqf
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_scan_lleellqtcbbaf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_editor_scan_lleellqtcbbaj
.Llaxis_reader_editor_scan_lleellqtcbbaf:
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_scan_lleellqtcbbaef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_editor_scan_lleellqtcbbaej
.Llaxis_reader_editor_scan_lleellqtcbbaef:
    sub x9, x29, #64
    ldr x0, [x9]
.Llaxis_reader_editor_scan_lleellqtcbbaej:
.Llaxis_reader_editor_scan_lleellqtcbbaj:
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_editor_span
    add sp, sp, #64
    b .Llaxis_reader_editor_scan_lleellqj
.Llaxis_reader_editor_scan_lleellqf:
    movz x0, #0
.Llaxis_reader_editor_scan_lleellqj:
    cbz x0, .Llaxis_reader_editor_scan_lleellf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_editor_scan_body_return
.Llaxis_reader_editor_scan_lleellf:
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_editor_scan_lleelleqf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_editor_stack_put
    add sp, sp, #48
    b .Llaxis_reader_editor_scan_lleelleqj
.Llaxis_reader_editor_scan_lleelleqf:
    movz x0, #0
.Llaxis_reader_editor_scan_lleelleqj:
    cbz x0, .Llaxis_reader_editor_scan_lleellef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_editor_scan_body_return
.Llaxis_reader_editor_scan_lleellef:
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
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_reader_editor_step_width
    add sp, sp, #48
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #176
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_editor_scan_lleelleecbbbaf
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    b .Llaxis_reader_editor_scan_lleelleecbbbaj
.Llaxis_reader_editor_scan_lleelleecbbbaf:
    sub x9, x29, #176
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_scan_lleelleecbbbaef
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_editor_scan_lleelleecbbbaej
.Llaxis_reader_editor_scan_lleelleecbbbaef:
    sub x9, x29, #64
    ldr x0, [x9]
.Llaxis_reader_editor_scan_lleelleecbbbaej:
.Llaxis_reader_editor_scan_lleelleecbbbaj:
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #144
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_editor_mode
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #160
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #192
    ldr x0, [x9]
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
    b .Llaxis_reader_editor_scan_body
.Llaxis_reader_editor_scan_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_editor_scan, .-laxis_reader_editor_scan
.p2align 2
.global laxis_reader_editor_indent
.type laxis_reader_editor_indent,%function
laxis_reader_editor_indent:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_editor_indent_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_indent_f
    sub x9, x29, #16
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_editor_indent_tbytes
    add x1, x1, :lo12:.Llaxis_reader_editor_indent_tbytes
    mov x2, #3
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_editor_indent_tbytes:
.byte 34
.byte 93
.byte 93
.popsection
    b .Llaxis_reader_editor_indent_body_return
.Llaxis_reader_editor_indent_f:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_indent_eqf
    sub x9, x29, #16
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_editor_indent_eqtbytes
    add x1, x1, :lo12:.Llaxis_reader_editor_indent_eqtbytes
    mov x2, #6
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_editor_indent_eqtbytes:
.byte 92
.byte 117
.byte 48
.byte 48
.byte 48
.byte 57
.popsection
    b .Llaxis_reader_editor_indent_eqj
.Llaxis_reader_editor_indent_eqf:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_indent_eqef
    sub x9, x29, #16
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_editor_indent_eqetbytes
    add x1, x1, :lo12:.Llaxis_reader_editor_indent_eqetbytes
    mov x2, #2
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_editor_indent_eqetbytes:
.byte 32
.byte 32
.popsection
    b .Llaxis_reader_editor_indent_eqej
.Llaxis_reader_editor_indent_eqef:
    sub x9, x29, #16
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_editor_indent_eqeebytes
    add x1, x1, :lo12:.Llaxis_reader_editor_indent_eqeebytes
    mov x2, #4
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_editor_indent_eqeebytes:
.byte 32
.byte 32
.byte 32
.byte 32
.popsection
.Llaxis_reader_editor_indent_eqej:
.Llaxis_reader_editor_indent_eqj:
    cbz x0, .Llaxis_reader_editor_indent_ef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_editor_indent_body_return
.Llaxis_reader_editor_indent_ef:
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
    b .Llaxis_reader_editor_indent_body
.Llaxis_reader_editor_indent_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_editor_indent, .-laxis_reader_editor_indent
.p2align 2
.global laxis_reader_editor_response
.type laxis_reader_editor_response,%function
laxis_reader_editor_response:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_editor_response_body:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_response_qf
    movz x0, #1
    b .Llaxis_reader_editor_response_qj
.Llaxis_reader_editor_response_qf:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_editor_response_qef
    movz x0, #1
    b .Llaxis_reader_editor_response_qej
.Llaxis_reader_editor_response_qef:
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
.Llaxis_reader_editor_response_qej:
.Llaxis_reader_editor_response_qj:
    cbz x0, .Llaxis_reader_editor_response_f
    sub x9, x29, #32
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_editor_response_tqbytes
    add x1, x1, :lo12:.Llaxis_reader_editor_response_tqbytes
    mov x2, #8
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_editor_response_tqbytes:
.byte 91
.byte 116
.byte 114
.byte 117
.byte 101
.byte 44
.byte 91
.byte 91
.popsection
    cbz x0, .Llaxis_reader_editor_response_tf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_editor_response_body_return
.Llaxis_reader_editor_response_tf:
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
    movz x0, #0
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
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
    bl laxis_reader_editor_scan
    add sp, sp, #128
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_editor_response_telf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_editor_response_body_return
.Llaxis_reader_editor_response_telf:
    sub x9, x29, #32
    ldr x0, [x9]
    adrp x1, .Llaxis_reader_editor_response_teleqbytes
    add x1, x1, :lo12:.Llaxis_reader_editor_response_teleqbytes
    mov x2, #3
    bl laxis_studio_wire_copy
.pushsection .rodata
.Llaxis_reader_editor_response_teleqbytes:
.byte 93
.byte 44
.byte 34
.popsection
    cbz x0, .Llaxis_reader_editor_response_telef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_editor_response_body_return
.Llaxis_reader_editor_response_telef:
    sub x9, x29, #32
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
    bl laxis_reader_editor_indent
    add sp, sp, #48
    b .Llaxis_reader_editor_response_body_return
.Llaxis_reader_editor_response_f:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_editor_response_body_return
.Llaxis_reader_editor_response_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_editor_response, .-laxis_reader_editor_response
.section .note.GNU-stack,"",%progbits
