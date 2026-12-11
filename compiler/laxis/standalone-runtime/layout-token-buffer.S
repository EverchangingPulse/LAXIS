// Internal context: [source, events, byte length, tokens, capacity, count, arena].
// One caller owns this context. Paths, JNI and parser policy are not implemented here.
.text
.p2align 2
.global laxis_token_event
.type laxis_token_event,%function
laxis_token_event:
    cbz x0,.Lbad
    ldp x9,x10,[x0,#8]
    cbz x9,.Lbad
    tst x9,#1
    b.ne .Lbad
    cmp x10,#262144
    b.hi .Lbad
    cmp x1,x10
    b.hi .Lbad
    b.eq .Lend
    ldrh w0,[x9,x1,lsl #1]
    cmp w0,#2047
    b.hi .Lbad
    ret
.Lend:
    mov x0,#-2
    ret
.size laxis_token_event, .-laxis_token_event

.global laxis_token_push
.type laxis_token_push,%function
laxis_token_push:
    cbz x0,.Lbad
    cbz x1,.Lbad
    mov x9,#65535
    cmp x1,x9
    b.hi .Lbad
    ldp x9,x10,[x0,#24]
    cbz x9,.Lbad
    tst x9,#1
    b.ne .Lbad
    cmp x10,#32768
    b.hi .Lbad
    ldr x11,[x0,#40]
    cmp x11,x10
    b.hs .Lbad
    strh w1,[x9,x11,lsl #1]
    add x11,x11,#1
    str x11,[x0,#40]
    mov x0,#0
    ret
.size laxis_token_push, .-laxis_token_push

.global laxis_token_span
.type laxis_token_span,%function
laxis_token_span:
    cbz x0,.Lbad
    ldr x9,[x0]
    cbz x9,.Lbad
    ldr x10,[x0,#16]
    cmp x10,#262144
    b.hi .Lbad
    cmp x2,x10
    b.hi .Lbad
    subs x2,x2,x1
    b.ls .Lbad
    adds x1,x9,x1
    b.cs .Lbad
    stp x19,x30,[sp,#-16]!
    mov x19,x0
    ldr x0,[x0,#48]
    bl laxis_arena_text
    cmp x0,#0
    b.le .Lspan_return
    mov x1,x0
    mov x0,x19
    bl laxis_token_push
.Lspan_return:
    ldp x19,x30,[sp],#16
    ret
.Lbad:
    mov x0,#-1
    ret
.size laxis_token_span, .-laxis_token_span
.section .note.GNU-stack,"",%progbits
