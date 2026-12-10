// Memory-only sink. Context [record buffer, capacity, count].
// Records contain {u32 kind, u32 start, u32 end}; allocation is caller-owned.
.text
.p2align 2
.global laxis_inline_push
.hidden laxis_inline_push
.type laxis_inline_push,%function
laxis_inline_push:
    cbz x0,.Lbad
    sub x9,x1,#1
    cmp x9,#4
    b.hi .Lbad
    cmp x2,x3
    b.hs .Lbad
    cmp x3,#65536
    b.hi .Lbad
    ldp x9,x10,[x0]
    cbz x9,.Lbad
    tst x9,#3
    b.ne .Lbad
    cmp x10,#8192
    b.hi .Lbad
    ldr x11,[x0,#16]
    cmp x11,x10
    b.hs .Lbad
    add x12,x11,x11,lsl #1
    adds x9,x9,x12,lsl #2
    b.cs .Lbad
    stp w1,w2,[x9]
    str w3,[x9,#8]
    add x11,x11,#1
    str x11,[x0,#16]
    mov x0,#0
    ret
.Lbad:
    mov x0,#-1
    ret
.size laxis_inline_push, .-laxis_inline_push
.section .note.GNU-stack,"",%progbits
