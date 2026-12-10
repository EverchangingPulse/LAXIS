.text
.hidden laxis_unit_0_startup_plan_capacity_valid
.p2align 2
.global laxis_unit_0_startup_plan_capacity_valid
.type laxis_unit_0_startup_plan_capacity_valid,%function
laxis_unit_0_startup_plan_capacity_valid:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_unit_0_startup_plan_capacity_valid_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_unit_0_startup_plan_capacity_valid_f
    movz x0, #0
    b .Llaxis_unit_0_startup_plan_capacity_valid_body_return
.Llaxis_unit_0_startup_plan_capacity_valid_f:
    movz x0, #0
    movk x0, #4, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_unit_0_startup_plan_capacity_valid_ef
    movz x0, #0
    b .Llaxis_unit_0_startup_plan_capacity_valid_body_return
.Llaxis_unit_0_startup_plan_capacity_valid_ef:
    movz x0, #1
    b .Llaxis_unit_0_startup_plan_capacity_valid_body_return
.Llaxis_unit_0_startup_plan_capacity_valid_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_unit_0_startup_plan_capacity_valid, .-laxis_unit_0_startup_plan_capacity_valid
.section .note.GNU-stack,"",%progbits
