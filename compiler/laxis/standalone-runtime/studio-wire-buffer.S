// Fixed ABI for a single-owner transport output: [byte pointer, capacity, used].
// The caller supplies real writable storage. There is no JSON policy here.
.text
.p2align 2
.global laxis_studio_wire_put
.hidden laxis_studio_wire_put
.type laxis_studio_wire_put,%function
laxis_studio_wire_put:
    cbz x0,.Lbad
    cmp x1,#255
    b.hi .Lbad
    ldp x9,x10,[x0]
    cbz x9,.Lbad
    mov x11,#0x1000000
    cmp x10,x11
    b.hi .Lbad
    ldr x11,[x0,#16]
    cmp x11,x10
    b.hs .Lbad
    adds x9,x9,x11
    b.cs .Lbad
    strb w1,[x9]
    add x11,x11,#1
    str x11,[x0,#16]
    mov x0,#0
    ret
.Lbad:
    mov x0,#-1
    ret
.size laxis_studio_wire_put, .-laxis_studio_wire_put
.section .note.GNU-stack,"",%progbits
