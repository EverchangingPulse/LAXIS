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
    cmp x10,#65536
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

.text
.p2align 2
.global laxis_inline_event
.hidden laxis_inline_event
.type laxis_inline_event,%function
// Read field 0..2 of a published event. -2 means end, -1 invalid access.
laxis_inline_event:
    cbz x0,.Levent_bad
    cmp x2,#2
    b.hi .Levent_bad
    ldp x9,x10,[x0]
    cbz x9,.Levent_bad
    ldr x11,[x0,#16]
    cmp x11,x10
    b.hi .Levent_bad
    cmp x1,x11
    b.eq .Levent_end
    b.hi .Levent_bad
    add x12,x1,x1,lsl #1
    add x9,x9,x12,lsl #2
    ldr w0,[x9,x2,lsl #2]
    ret
.Levent_end:
    mov x0,#-2
    ret
.Levent_bad:
    mov x0,#-1
    ret
.size laxis_inline_event, .-laxis_inline_event
