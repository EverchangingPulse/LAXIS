// Fixed AAPCS64 buffers supplied by the single owner for one selection request.
// Offsets: fd 0; source[32768] pointer 8; events[32768] pointer 16;
// tokens[32768] pointer 24; arena[163872] pointer 32;
// default bytes/length 40/48; cursor at 56 (tokens/count/position).
// Sources remain separate; this bridge marshals IO and parsing scratch only.
.text
.p2align 2
.global laxis_layout_prepare
.hidden laxis_layout_prepare
.type laxis_layout_prepare,%function
laxis_layout_prepare:
    cbz x0,.Lbad_layout
    cmp x1,#2
    b.hi .Lbad_layout
    stp x29,x30,[sp,#-112]!
    mov x29,sp
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    mov x19,x0
    mov x22,x1
    stp xzr,xzr,[x19,#56]
    str xzr,[x19,#72]
    ldr x0,[x19,#32]
    mov x1,#32768
    movk x1,#2,lsl #16
    add x1,x1,#32
    mov x2,#4096
    mov x3,#32768
    bl laxis_arena_init
    cbnz x0,.Linvalid_layout
    cmp x22,#2
    b.eq .Ldefault_layout
    ldr w0,[x19]
    ldr x1,[x19,#8]
    mov x2,#32768
    cbnz x22,.Ldraft_layout
    bl laxis_startup_layout_read
    b .Ldisk_layout
.Ldraft_layout:
    bl laxis_startup_layout_draft_read
.Ldisk_layout:
    tbnz x0,#63,.Ldone_layout
    mov x21,x0
    ldr x20,[x19,#8]
    b .Llex_layout
.Ldefault_layout:
    ldp x20,x21,[x19,#40]
.Llex_layout:
    cbz x21,.Linvalid_layout
    mov x0,x20
    mov x1,x21
    ldr x2,[x19,#16]
    mov x3,#32768
    bl laxis_layout_lex
    cmp x0,x21
    b.ne .Linvalid_layout
    // Pack ABI on the stack, with count initially zero.
    ldp x9,x10,[x19,#16]
    stp x20,x9,[sp,#48]
    stp x21,x10,[sp,#64]
    mov x11,#32768
    stp x11,xzr,[sp,#80]
    ldr x11,[x19,#32]
    str x11,[sp,#96]
    add x0,sp,#48
    bl laxis_reader_pack_layout
    cbnz x0,.Linvalid_layout
    ldr x9,[x19,#24]
    ldr x10,[sp,#88]
    stp x9,x10,[x19,#56]
    b .Ldone_layout
.Linvalid_layout:
    mov x0,#-1
.Ldone_layout:
    ldp x19,x20,[sp,#16]
    ldp x21,x22,[sp,#32]
    ldp x29,x30,[sp],#112
    ret
.Lbad_layout:
    mov x0,#-1
    ret
.size laxis_layout_prepare, .-laxis_layout_prepare

.global laxis_layout_prepared_arena
.hidden laxis_layout_prepared_arena
laxis_layout_prepared_arena:
    ldr x0,[x0,#32]
    ret
.global laxis_layout_prepared_cursor
.hidden laxis_layout_prepared_cursor
laxis_layout_prepared_cursor:
    add x0,x0,#56
    ret
.section .note.GNU-stack,"",%progbits
