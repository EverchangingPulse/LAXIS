.text
.p2align 2
.global laxis_studio_request
.hidden laxis_studio_request
.hidden lisp_entry
.type laxis_studio_request,%function
// Proof wire: request = width/height as two LE signed i64; reply = layout ID.
laxis_studio_request:
    cmp x1, #16
    b.ne .Lbad_request
    cbz x3, .Lshort_reply
    stp x19, x30, [sp, #-16]!
    mov x19, x2
    ldp x0, x1, [x0]
    bl lisp_entry
    strb w0, [x19]
    mov x0,#1
    ldp x19, x30, [sp], #16
    ret
.Lbad_request:
    mov x0,#-2
    ret
.Lshort_reply:
    mov x0,#-7
    ret
.size laxis_studio_request, .-laxis_studio_request
.section .note.GNU-stack,"",%progbits
