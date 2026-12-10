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
.section .note.GNU-stack,"",%progbits
