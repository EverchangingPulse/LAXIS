// AArch64 Bionic ABI. The offline fixture checks flags and stat layout.
// x0: borrowed workspace directory fd; x1/x2: relative path bytes/length;
// x3/x4: output buffer/capacity. On failure discard output (may be partial).
.text
.p2align 2
.global laxis_workspace_read
.type laxis_workspace_read,%function
laxis_workspace_read:
    tbnz w0,#31,.Linvalid
    cbz x1,.Linvalid
    cbz x3,.Linvalid
    cbz x2,.Linvalid
    cmp x2,#240
    b.hi .Linvalid
    mov x9,#0x100000
    cmp x4,x9
    b.hi .Linvalid

    stp x29,x30,[sp,#-480]!
    mov x29,sp
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    stp x23,x24,[sp,#48]
    stp x25,x26,[sp,#64]
    stp x27,x28,[sp,#80]
    mov w19,w0
    mov x20,x3
    mov x21,x4
    mov w26,#-1
    add x23,sp,#224
    mov x9,x23
    mov x10,x23
    add x24,x23,x2
.Lcopy:
    cmp x9,x24
    b.eq .Llast
    ldrb w11,[x1],#1
    cmp w11,#47
    b.eq .Lslash
    cmp w11,#46
    b.eq .Lput
    cmp w11,#45
    b.eq .Lput
    cmp w11,#95
    b.eq .Lput
    sub w12,w11,#48
    cmp w12,#9
    b.ls .Lput
    orr w12,w11,#0x20
    sub w12,w12,#97
    cmp w12,#25
    b.hi .Lbad_path
.Lput:
    strb w11,[x9],#1
    b .Lcopy
.Lslash:
    bl .Lvalidate_segment
    strb wzr,[x9],#1
    mov x10,x9
    b .Lcopy
.Llast:
    bl .Lvalidate_segment
    strb wzr,[x9]
.Lopen:
    mov x25,x23
.Lscan:
    ldrb w9,[x25],#1
    cbnz w9,.Lscan
    mov w0,w19
    mov x1,x23
    // O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC
    mov w2,#0x8800
    movk w2,#8,lsl #16
    cmp x25,x24
    b.hi .Lopen_final
    // Intermediate paths must resolve as directories, never links.
    orr w2,w2,#0x4000
    mov w3,wzr
    bl openat
    tbnz w0,#31,.Lopen_retry
    mov w27,w0
    bl .Lclose_owned
    mov w26,w27
    mov w19,w27
    mov x23,x25
    b .Lopen
.Lopen_final:
    mov w3,wzr
    bl openat
    tbnz w0,#31,.Lopen_retry
    mov w27,w0
    bl .Lclose_owned
    mov w26,w27
.Lstat:
    mov w0,w26
    add x1,sp,#96
    bl fstat
    cbz w0,.Lclassify
    bl __errno
    ldr w9,[x0]
    cmp w9,#4
    b.eq .Lstat
    b .Lio
.Lclassify:
    ldr w9,[sp,#112]
    and w9,w9,#0xf000
    cmp w9,#0x8000
    b.ne .Lnot_file
    mov x22,#0
.Lread:
    mov w0,w26
    add x1,x20,x22
    subs x2,x21,x22
    b.ne .Lread_call
    // Probe EOF even when the file exactly filled the caller's buffer.
    add x1,sp,#472
    mov x2,#1
.Lread_call:
    bl read
    cbz x0,.Ldone
    tbnz x0,#63,.Lread_error
    cmp x21,x22
    b.eq .Ltoo_large
    add x22,x22,x0
    b .Lread
.Lread_error:
    bl __errno
    ldr w9,[x0]
    cmp w9,#4
    b.eq .Lread
    b .Lio
.Lopen_retry:
    bl __errno
    ldr w9,[x0]
    cmp w9,#4
    b.eq .Lopen
    cmp w9,#2                 // ENOENT is distinct from other I/O failures.
    b.eq .Lmissing
.Lio:
    mov x22,#-2
    b .Ldone
.Lmissing:
    mov x22,#-5
    b .Ldone
.Lnot_file:
    mov x22,#-3
    b .Ldone
.Ltoo_large:
    mov x22,#-4
    b .Ldone
.Lbad_path:
    mov x22,#-1
.Ldone:
    bl .Lclose_owned
    mov x0,x22
    ldp x27,x28,[sp,#80]
    ldp x25,x26,[sp,#64]
    ldp x23,x24,[sp,#48]
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#480
    ret
.Linvalid:
    mov x0,#-1
    ret
// x10..x9 is a component; reject empty, dot, dot-dot.
.Lvalidate_segment:
    sub x12,x9,x10
    cbz x12,.Lbad_path
    cmp x12,#2
    b.hi .Lvalid_segment
    ldrb w11,[x10]
    cmp w11,#46
    b.ne .Lvalid_segment
    cmp x12,#1
    b.eq .Lbad_path
    ldrb w11,[x10,#1]
    cmp w11,#46
    b.eq .Lbad_path
.Lvalid_segment:
    ret
.Lclose_owned:
    tbnz w26,#31,.Lnothing_owned
    mov w0,w26
    b close
.Lnothing_owned:
    ret
.size laxis_workspace_read, .-laxis_workspace_read
.section .note.GNU-stack,"",%progbits
