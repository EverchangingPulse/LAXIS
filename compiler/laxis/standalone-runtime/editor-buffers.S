// Fixed memory adapter: no lexer, delimiter or indentation policy here.
// Context [u16 source pointer, length in code units, u16 closer stack].
.text
.p2align 2
.global laxis_editor_char
.hidden laxis_editor_char
laxis_editor_char:
    cbz x0,.Lbad
    ldp x9,x10,[x0]
    cmp x1,x10
    b.eq .Lend
    b.hi .Lbad
    ldrh w0,[x9,x1,lsl #1]
    ret
.Lend:
    mov x0,#-2
    ret
.global laxis_editor_stack_get
.hidden laxis_editor_stack_get
laxis_editor_stack_get:
    cbz x0,.Lbad
    ldp x9,x10,[x0,#8]
    cmp x1,x9
    b.hs .Lbad
    ldrh w0,[x10,x1,lsl #1]
    ret
.global laxis_editor_stack_put
.hidden laxis_editor_stack_put
laxis_editor_stack_put:
    cbz x0,.Lbad
    ldp x9,x10,[x0,#8]
    cmp x1,x9
    b.hs .Lbad
    tst x2,#0xffffffffffff0000
    b.ne .Lbad
    strh w2,[x10,x1,lsl #1]
    mov x0,#0
    ret
.Lbad:
    mov x0,#-1
    ret

// Input: int32 caret, uint32 indentation width, followed by little-endian
// UTF-16 code units. Use output only on a positive byte count.
.global laxis_editor_request
.hidden laxis_editor_request
.type laxis_editor_request,%function
laxis_editor_request:
    cbz x0,.Lbad
    cbz x2,.Lbad
    tst x0,#3
    b.ne .Lbad
    tst x1,#1
    b.ne .Lbad
    subs x1,x1,#8
    b.lo .Lbad
    mov x9,#0x200000
    cmp x1,x9
    b.hi .Lbad
    cmp x3,x9
    b.hi .Lbad
    cbz x3,.Lbad
    ldrsw x10,[x0]
    cmn x10,#1
    b.lt .Lbad
    lsr x11,x1,#1
    cmp x10,x11
    b.gt .Lbad
    stp x29,x30,[sp,#-96]!
    mov x29,sp
    stp x19,x20,[sp,#16]
    mov x19,x10
    ldr w20,[x0,#4]
    add x9,x0,#8
    stp x9,x11,[sp,#32]
    stp x2,x3,[sp,#56]
    str xzr,[sp,#72]
    add x0,x1,#2
    bl malloc
    cbz x0,.Lnomem
    str x0,[sp,#48]
    add x0,sp,#32
    add x1,sp,#56
    mov x2,x19
    mov x3,x20
    bl laxis_reader_editor_response
    ldr x19,[sp,#72]
    cmp x0,#0
    csel x19,x19,x0,eq
    ldr x0,[sp,#48]
    bl free
    mov x0,x19
    b .Ldone
.Lnomem:
    mov x0,#-1
.Ldone:
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#96
    ret
.size laxis_editor_request, .-laxis_editor_request
.section .note.GNU-stack,"",%progbits
