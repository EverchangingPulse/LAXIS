// Exact raw-spelling predicate for layout symbols. Literal memory is read-only
// compiler output; arena views can only refer to complete allocated values.
.text
.p2align 2
.global laxis_arena_lexeme_eq
.type laxis_arena_lexeme_eq,%function
laxis_arena_lexeme_eq:
    stp x29,x30,[sp,#-32]!
    mov x29,sp
    stp x2,x3,[sp,#16]
    bl laxis_arena_text_view
    cbz x0,.Lne
    ldp x2,x3,[sp,#16]
    cmp x1,x3
    b.ne .Lne
    mov x1,x2
    mov x2,x3
    bl memcmp
    cmp w0,#0
    cset x0,eq
    b .Leq_done
.Lne:
    mov x0,#0
.Leq_done:
    ldp x29,x30,[sp],#32
    ret
.size laxis_arena_lexeme_eq, .-laxis_arena_lexeme_eq

.global laxis_arena_quoted_name
.global laxis_arena_quoted_text
.type laxis_arena_quoted_name,%function
.type laxis_arena_quoted_text,%function
laxis_arena_quoted_name:
    mov x2,#3
    b .Lquote_check
.size laxis_arena_quoted_name, .-laxis_arena_quoted_name
laxis_arena_quoted_text:
    mov x2,#2
.Lquote_check:
    stp x29,x30,[sp,#-32]!
    mov x29,sp
    str x2,[sp,#16]
    bl laxis_arena_text_view
    cbz x0,.Lname_bad
    ldr x2,[sp,#16]
    cmp x1,x2
    b.lo .Lname_bad
    ldrb w9,[x0]
    cmp w9,#34
    b.ne .Lname_bad
    sub x1,x1,#1
    ldrb w9,[x0,x1]
    cmp w9,#34
    cset x0,eq
    b .Lname_done
.Lname_bad:
    mov x0,#0
.Lname_done:
    ldp x29,x30,[sp],#32
    ret
.size laxis_arena_quoted_text, .-laxis_arena_quoted_text

.global laxis_arena_lexeme_length
.type laxis_arena_lexeme_length,%function
laxis_arena_lexeme_length:
    stp x29,x30,[sp,#-16]!
    mov x29,sp
    bl laxis_arena_text_view
    cbz x0,.Lbad_length
    mov x0,x1
    b .Llength_done
.Lbad_length:
    mov x0,#-1
.Llength_done:
    ldp x29,x30,[sp],#16
    ret
.size laxis_arena_lexeme_length, .-laxis_arena_lexeme_length

.global laxis_arena_lexeme_byte
.type laxis_arena_lexeme_byte,%function
laxis_arena_lexeme_byte:
    stp x29,x30,[sp,#-32]!
    mov x29,sp
    str x2,[sp,#16]
    bl laxis_arena_text_view
    cbz x0,.Lbad_byte
    ldr x2,[sp,#16]
    cmp x2,x1
    b.hs .Lbad_byte
    ldrb w0,[x0,x2]
    b .Lbyte_done
.Lbad_byte:
    mov x0,#-1
.Lbyte_done:
    ldp x29,x30,[sp],#32
    ret
.size laxis_arena_lexeme_byte, .-laxis_arena_lexeme_byte
.section .note.GNU-stack,"",%progbits
