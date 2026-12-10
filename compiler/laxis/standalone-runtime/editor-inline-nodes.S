// Fixed memory adapter for parser-owned nodes. It does not interpret tags.
// Table context: [aligned node array, capacity, initialized count].
// Nodes contain 12 unsigned 64-bit fields, identifiers are 1-based.
.text
.p2align 2
.global laxis_inline_node_new
.hidden laxis_inline_node_new
.type laxis_inline_node_new,%function
laxis_inline_node_new:
    cbz x0,.Lbad_node
    ldp x9,x10,[x0]
    cbz x9,.Lbad_node
    tst x9,#7
    b.ne .Lbad_node
    cmp x10,#8192
    b.hi .Lbad_node
    ldr x11,[x0,#16]
    cmp x11,x10
    b.hs .Lbad_node
    add x12,x11,x11,lsl #1
    add x9,x9,x12,lsl #5
    stp xzr,xzr,[x9]
    stp xzr,xzr,[x9,#16]
    stp xzr,xzr,[x9,#32]
    stp xzr,xzr,[x9,#48]
    stp xzr,xzr,[x9,#64]
    stp xzr,xzr,[x9,#80]
    add x11,x11,#1
    str x11,[x0,#16]
    mov x0,x11
    ret
.size laxis_inline_node_new, .-laxis_inline_node_new

.macro node_field
    cbz x0,.Lbad_node
    cbz x1,.Lbad_node
    cmp x2,#11
    b.hi .Lbad_node
    ldr x9,[x0,#16]
    cmp x1,x9
    b.hi .Lbad_node
    ldr x9,[x0]
    cbz x9,.Lbad_node
    sub x1,x1,#1
    add x12,x1,x1,lsl #1
    add x9,x9,x12,lsl #5
.endm
.global laxis_inline_node_get
.hidden laxis_inline_node_get
.type laxis_inline_node_get,%function
laxis_inline_node_get:
    node_field
    ldr x0,[x9,x2,lsl #3]
    ret
.size laxis_inline_node_get, .-laxis_inline_node_get
.global laxis_inline_node_set
.hidden laxis_inline_node_set
.type laxis_inline_node_set,%function
laxis_inline_node_set:
    node_field
    str x3,[x9,x2,lsl #3]
    mov x0,#0
    ret
.Lbad_node:
    mov x0,#-1
    ret
.size laxis_inline_node_set, .-laxis_inline_node_set
.section .note.GNU-stack,"",%progbits

.text
.p2align 2
.global laxis_inline_copy_text
.hidden laxis_inline_copy_text
.type laxis_inline_copy_text,%function
// Copy a checked source slice to the same arena, with no reader policy.
laxis_inline_copy_text:
    stp x29,x30,[sp,#-48]!
    mov x29,sp
    stp x19,x20,[sp,#16]
    str x21,[sp,#32]
    mov x19,x0
    mov x20,x2
    mov x21,x3
    bl laxis_arena_text_view
    cbz x0,.Lslice_bad
    cmp x21,x1
    b.hi .Lslice_bad
    subs x2,x21,x20
    b.ls .Lslice_bad
    adds x1,x0,x20
    b.cs .Lslice_bad
    mov x0,x19
    bl laxis_arena_text
    b .Lslice_done
.Lslice_bad:
    mov x0,#-1
.Lslice_done:
    ldr x21,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#48
    ret
.size laxis_inline_copy_text, .-laxis_inline_copy_text
