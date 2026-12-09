// Internal cursor: [borrowed aligned token pointer, count, position] u64s.
// Cursor is initialized by the owner from a verified token buffer.
.text
.p2align 2
.global laxis_reader_take
.global laxis_reader_peek
.type laxis_reader_take,%function
.type laxis_reader_peek,%function
laxis_reader_take:
    mov w9,#1
    b .Lcursor
.size laxis_reader_take, .-laxis_reader_take
laxis_reader_peek:
    mov w9,#0
.Lcursor:
    cbz x0,.Lbad
    ldp x10,x11,[x0]
    cbz x10,.Lbad
    tst x10,#1
    b.ne .Lbad
    cmp x11,#32768
    b.hi .Lbad
    ldr x12,[x0,#16]
    cmp x12,x11
    b.hi .Lbad
    b.eq .Lend
    ldrh w13,[x10,x12,lsl #1]
    cbz w13,.Lbad
    add x12,x12,x9
    str x12,[x0,#16]
    mov w0,w13
    ret
.Lend:
    mov x0,#0
    ret
.Lbad:
    mov x0,#-1
    ret
.size laxis_reader_peek, .-laxis_reader_peek
.section .note.GNU-stack,"",%progbits
