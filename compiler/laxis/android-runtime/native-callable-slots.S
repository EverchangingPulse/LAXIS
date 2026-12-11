// Private arena tag 8: catalogue row index, no execution address.
.text
.p2align 2
.global laxis_native_slot_new
.hidden laxis_native_slot_new
.type laxis_native_slot_new,%function
laxis_native_slot_new:
    ldp x8,x9,[x0]
    cmp x8,x9
    b.hs .Lbad
    add x10,x0,#32
    add x10,x10,x8,lsl #5
    mov x11,#8
    stp x11,x1,[x10]
    stp xzr,xzr,[x10,#16]
    add x8,x8,#1
    str x8,[x0]
    mov x0,x8
    ret
.size laxis_native_slot_new, .-laxis_native_slot_new

.p2align 2
.global laxis_native_slot_index
.hidden laxis_native_slot_index
.type laxis_native_slot_index,%function
laxis_native_slot_index:
    cbz x1,.Lbad
    ldr x8,[x0]
    cmp x1,x8
    b.hi .Lbad
    add x10,x0,x1,lsl #5
    ldp x8,x9,[x10]
    cmp x8,#8
    b.ne .Lbad
    mov x0,x9
    ret
.Lbad:
    mov x0,#-1
    ret
.size laxis_native_slot_index, .-laxis_native_slot_index
// Private tag 11: linker-owned descriptor and an arena capture list.
.p2align 2
.global laxis_native_closure_slot_new
.hidden laxis_native_closure_slot_new
.type laxis_native_closure_slot_new,%function
laxis_native_closure_slot_new:
    ldp x8,x9,[x0]
    cmp x8,x9
    b.hs .Lbad
    add x10,x0,#32
    add x10,x10,x8,lsl #5
    mov x11,#11
    stp x11,x1,[x10]
    stp x2,xzr,[x10,#16]
    add x8,x8,#1
    str x8,[x0]
    mov x0,x8
    ret
.size laxis_native_closure_slot_new, .-laxis_native_closure_slot_new

// Return descriptor and capture list in the two scalar result registers.
.p2align 2
.global laxis_native_closure_slot_read
.hidden laxis_native_closure_slot_read
.type laxis_native_closure_slot_read,%function
laxis_native_closure_slot_read:
    cbz x1,.Lmissing_closure
    ldr x8,[x0]
    cmp x1,x8
    b.hi .Lmissing_closure
    add x10,x0,x1,lsl #5
    ldr x8,[x10]
    cmp x8,#11
    b.ne .Lmissing_closure
    ldp x0,x1,[x10,#8]
    ret
.Lmissing_closure:
    mov x0,#0
    mov x1,#0
    ret
.size laxis_native_closure_slot_read, .-laxis_native_closure_slot_read
// Private tag 12: mutable lexical binding shared by the frame and closures.
.p2align 2
.global laxis_native_cell_slot_new
.hidden laxis_native_cell_slot_new
.type laxis_native_cell_slot_new,%function
laxis_native_cell_slot_new:
    ldp x8,x9,[x0]
    cmp x8,x9
    b.hs .Lbad
    add x10,x0,#32
    add x10,x10,x8,lsl #5
    mov x11,#12
    stp x11,x1,[x10]
    stp xzr,xzr,[x10,#16]
    add x8,x8,#1
    str x8,[x0]
    mov x0,x8
    ret
.size laxis_native_cell_slot_new, .-laxis_native_cell_slot_new

.p2align 2
.global laxis_native_cell_slot_read
.hidden laxis_native_cell_slot_read
.type laxis_native_cell_slot_read,%function
laxis_native_cell_slot_read:
    cbz x1,.Lbad
    ldr x8,[x0]
    cmp x1,x8
    b.hi .Lbad
    add x10,x0,x1,lsl #5
    ldp x8,x9,[x10]
    cmp x8,#12
    b.ne .Lbad
    mov x0,x9
    ret
.size laxis_native_cell_slot_read, .-laxis_native_cell_slot_read

// The caller established kind and bounds and owns the arena.
.p2align 2
.global laxis_native_cell_slot_store
.hidden laxis_native_cell_slot_store
.type laxis_native_cell_slot_store,%function
laxis_native_cell_slot_store:
    add x8,x0,x1,lsl #5
    str x2,[x8,#8]
    mov x0,x2
    ret
.size laxis_native_cell_slot_store, .-laxis_native_cell_slot_store
// Private tag 13: structured condition fields in a validated, local list.
.p2align 2
.global laxis_native_condition_slot_new
.hidden laxis_native_condition_slot_new
.type laxis_native_condition_slot_new,%function
laxis_native_condition_slot_new:
    ldp x8,x9,[x0]
    cmp x8,x9
    b.hs .Lbad
    add x10,x0,#32
    add x10,x10,x8,lsl #5
    mov x11,#13
    stp x11,x1,[x10]
    stp xzr,xzr,[x10,#16]
    add x8,x8,#1
    str x8,[x0]
    mov x0,x8
    ret
.size laxis_native_condition_slot_new, .-laxis_native_condition_slot_new

.p2align 2
.global laxis_native_condition_slot_fields
.hidden laxis_native_condition_slot_fields
.type laxis_native_condition_slot_fields,%function
laxis_native_condition_slot_fields:
    cbz x1,.Lbad
    ldr x8,[x0]
    cmp x1,x8
    b.hi .Lbad
    add x10,x0,x1,lsl #5
    ldp x8,x9,[x10]
    cmp x8,#13
    b.ne .Lbad
    mov x0,x9
    ret
.size laxis_native_condition_slot_fields, .-laxis_native_condition_slot_fields
.section .note.GNU-stack,"",%progbits
