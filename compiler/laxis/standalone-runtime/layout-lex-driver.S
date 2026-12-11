// AAPCS64 buffer traversal. All lexical decisions come from compiled LAXIS.
// Output is one u16 event word per input byte. Use only on a nonnegative return.
.text
.p2align 2
.global laxis_layout_lex
.type laxis_layout_lex,%function
.hidden lisp_entry
// (non-overlapping source, byte length, aligned output, u16 capacity) -> byte count or -1
laxis_layout_lex:
    mov x8,#32768
    b .Lbounded_lex
.size laxis_layout_lex, .-laxis_layout_lex

// Catalogue assets use the same non-evaluating scanner, but have their own
// byte budget. The layout reader entry retains its original 32 KiB limit.
.global laxis_catalogue_lex
.hidden laxis_catalogue_lex
.type laxis_catalogue_lex,%function
laxis_catalogue_lex:
    mov x8,#262144
.Lbounded_lex:
    cbz x0,.Lbad
    cbz x2,.Lbad
    tst x2,#1
    b.ne .Lbad
    cmp x1,x3
    b.hi .Lbad
    cmp x1,x8
    b.hi .Lbad
    adds x9,x0,x1
    b.cs .Lbad
    adds x10,x2,x1,lsl #1
    b.cs .Lbad
    cmp x2,x9
    b.hs .Lnonoverlap
    cmp x0,x10
    b.lo .Lbad
.Lnonoverlap:
    stp x29,x30,[sp,#-64]!
    mov x29,sp
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    str x23,[sp,#48]
    mov x19,x0
    mov x20,x1
    mov x21,x2
    mov x22,#0
    mov x23,#0
.Lscan:
    cmp x22,x20
    b.eq .Ldone
    mov x0,x23
    ldrb w1,[x19,x22]
    bl lisp_entry
    and x23,x0,#7
    cmp x23,#5
    b.hs .Lscan_error
    strh w0,[x21,x22,lsl #1]
    add x22,x22,#1
    b .Lscan
.Ldone:
    cmp x23,#2
    b.eq .Lscan_error
    cmp x23,#3
    b.eq .Lscan_error
    mov x0,x22
    b .Lrestore
.Lscan_error:
    mov x0,#-1
.Lrestore:
    ldr x23,[sp,#48]
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#64
    ret
.Lbad:
    mov x0,#-1
    ret
.size laxis_catalogue_lex, .-laxis_catalogue_lex
.section .note.GNU-stack,"",%progbits
