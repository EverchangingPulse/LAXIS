// Translate bounded Android buffers to per-request AAPCS64 storage.
// Request: LE u32 caret, LE u32 indent size, indent bytes, UTF-8 source.
// Positive result: reply byte length. Zero: no offer. Negative: invalid.
.text
.p2align 2
.global laxis_editor_inline_request
.hidden laxis_editor_inline_request
.type laxis_editor_inline_request,%function
laxis_editor_inline_request:
    cbz x0, .Linvalid
    cbz x2, .Linvalid
    cmp x3, #1024
    b.hi .Linvalid
    cbz x3, .Linvalid
    cmp x1, #8
    b.lo .Linvalid
    mov x9, #65536
    add x9, x9, #16
    cmp x1, x9
    b.hi .Linvalid
    ldp w4, w5, [x0]
    cmp w5, #8
    b.hi .Linvalid
    sub x9, x1, #8
    subs x9, x9, x5
    b.ls .Linvalid
    cmp x9, #65536
    b.hi .Linvalid
    cbz w4, .Linvalid
    cmp x4, x9
    b.hi .Linvalid
    stp x29, x30, [sp, #-176]!
    mov x29, sp
    stp x19, x20, [sp, #16]
    stp x21, x22, [sp, #32]
    stp x23, x24, [sp, #48]
    stp x25, x26, [sp, #64]
    stp x27, x28, [sp, #80]
    stp x2, x3, [sp, #144]
    str xzr, [sp, #160]
    add x19, x0, #8
    mov x20, x4
    mov x21, x5
    mov x22, x9
    // Events: at most one per source byte. Nodes: at most one per event plus root.
    // Arena text: original plus copied token bytes and indentation; slot cap 8192.
    add x23, x22, #1
    mov x9, #8192
    cmp x23, x9
    csel x23, x23, x9, lo
    add x24, x22, x22
    add x24, x24, #16
    and x24, x24, #-8
    mov x25, #262144
    add x25, x25, #32
    add x25, x25, x24
    add x9, x22, x22, lsl #1
    lsl x9, x9, #2
    add x9, x9, #7
    and x9, x9, #-8
    add x27, x25, x9
    add x9, x23, x23, lsl #1
    add x0, x27, x9, lsl #5
    bl malloc
    cbz x0, .Lfail
    mov x26, x0
    add x9, x26, x25
    stp x9, x22, [sp, #96]
    str xzr, [sp, #112]
    add x9, x26, x27
    stp x9, x23, [sp, #120]
    str xzr, [sp, #136]
    mov x1, x25
    mov x2, #8192
    mov x3, x24
    bl laxis_arena_init
    cbnz x0, .Lfree_fail
    mov x0, x26
    add x1, x19, x21
    mov x2, x22
    bl laxis_arena_text
    cmp x0, #0
    b.le .Lfree_fail
    mov x25, x0
    mov x0, x26
    mov x1, x19
    mov x2, x21
    bl laxis_arena_text
    cmp x0, #0
    b.le .Lfree_fail
    mov x4, x0
    mov x0, x26
    mov x1, x25
    add x2, sp, #96
    add x3, sp, #120
    mov x5, x20
    add x6, sp, #144
    bl laxis_reader_inline_response
    cmp x0, #0
    b.lt .Lfree_fail
    ldr x9, [sp, #160]
    csel x25, x9, xzr, eq
    b .Lrelease
.Lfree_fail:
    mov x25, #-1
.Lrelease:
    mov x0, x26
    bl free
    mov x0, x25
    b .Lrestore
.Lfail:
    mov x0, #-1
.Lrestore:
    ldp x27, x28, [sp, #80]
    ldp x25, x26, [sp, #64]
    ldp x23, x24, [sp, #48]
    ldp x21, x22, [sp, #32]
    ldp x19, x20, [sp, #16]
    ldp x29, x30, [sp], #176
    ret
.Linvalid:
    mov x0, #-1
    ret
.size laxis_editor_inline_request, .-laxis_editor_inline_request
.section .note.GNU-stack,"",%progbits
