.text
.p2align 2
.global laxis_aot_byte
.hidden laxis_aot_byte
.type laxis_aot_byte,%function
laxis_aot_byte:
    ldrb w0, [x0, x1]
    ret
.size laxis_aot_byte, .-laxis_aot_byte
.section .note.GNU-stack,"",%progbits
