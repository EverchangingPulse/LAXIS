// Fixed primitive records are private extensions to the shared arena:
// kind 5, checked integer primitive id in field A, no machine pointers.
.text
.p2align 2
.global laxis_linked_alloc_function
.hidden laxis_linked_alloc_function
.type laxis_linked_alloc_function,%function
laxis_linked_alloc_function:
    cbz x0, .Linvalid
    ldp x8, x9, [x0]
    cmp x8, x9
    b.hs .Linvalid
    add x10, x0, #32
    add x10, x10, x8, lsl #5
    mov x11, #5
    stp x11, x1, [x10]
    stp xzr, xzr, [x10,#16]
    add x8, x8, #1
    str x8, [x0]
    mov x0, x8
    ret
.size laxis_linked_alloc_function, .-laxis_linked_alloc_function

.global laxis_linked_function_id
.hidden laxis_linked_function_id
.type laxis_linked_function_id,%function
laxis_linked_function_id:
    cbz x0, .Linvalid
    cbz x1, .Linvalid
    ldr x8, [x0]
    cmp x1, x8
    b.hi .Linvalid
    sub x1, x1, #1
    add x10, x0, #32
    add x10, x10, x1, lsl #5
    ldp x8, x9, [x10]
    cmp x8, #5
    b.ne .Linvalid
    mov x0, x9
    ret
.Linvalid:
    mov x0, #-1
    ret
.size laxis_linked_function_id, .-laxis_linked_function_id
.section .note.GNU-stack,"",%progbits
