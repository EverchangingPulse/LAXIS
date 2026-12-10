// Private arena tag 6: prototype index, capture descriptor handle,
// immutable registry identity. No executable address is stored.
.text
.p2align 2
.global laxis_closure_allocate
.hidden laxis_closure_allocate
.type laxis_closure_allocate,%function
laxis_closure_allocate:
    ldp x8, x9, [x0]
    cmp x8, x9
    b.hs .Lclosure_bad
    add x10,x0,#32
    add x10,x10,x8,lsl #5
    mov x11,#6
    stp x11,x2,[x10]
    stp x3,x1,[x10,#16]
    add x8,x8,#1
    str x8,[x0]
    mov x0,x8
    ret
.size laxis_closure_allocate, .-laxis_closure_allocate

.global laxis_closure_field
.hidden laxis_closure_field
.type laxis_closure_field,%function
laxis_closure_field:
    cbz x2,.Lclosure_bad
    ldr x8,[x0]
    cmp x2,x8
    b.hi .Lclosure_bad
    sub x2,x2,#1
    add x10,x0,#32
    add x10,x10,x2,lsl #5
    ldr x8,[x10]
    cmp x8,#6
    b.ne .Lclosure_bad
    ldr x8,[x10,#24]
    cmp x8,x1
    b.ne .Lclosure_bad
    cmp x3,#0
    b.eq .Lclosure_proto
    ldr x0,[x10,#16]
    ret
.Lclosure_proto:
    ldr x0,[x10,#8]
    ret
.Lclosure_bad:
    mov x0,#-1
    ret
.size laxis_closure_field, .-laxis_closure_field
.section .note.GNU-stack,"",%progbits
