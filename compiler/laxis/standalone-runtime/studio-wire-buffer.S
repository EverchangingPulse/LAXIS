// Fixed ABI for a single-owner transport output: [byte pointer, capacity, used].
// The caller supplies real writable storage. There is no JSON policy here.
.text
.p2align 2
.global laxis_studio_wire_put
.hidden laxis_studio_wire_put
.type laxis_studio_wire_put,%function
laxis_studio_wire_put:
    cbz x0,.Lbad
    cmp x1,#255
    b.hi .Lbad
    ldp x9,x10,[x0]
    cbz x9,.Lbad
    mov x11,#0x1000000
    cmp x10,x11
    b.hi .Lbad
    ldr x11,[x0,#16]
    cmp x11,x10
    b.hs .Lbad
    adds x9,x9,x11
    b.cs .Lbad
    strb w1,[x9]
    add x11,x11,#1
    str x11,[x0,#16]
    mov x0,#0
    ret
.Lbad:
    mov x0,#-1
    ret
.size laxis_studio_wire_put, .-laxis_studio_wire_put
// Copy a compiler-owned literal from rodata into the bounded output.
.global laxis_studio_wire_copy
.hidden laxis_studio_wire_copy
.type laxis_studio_wire_copy,%function
laxis_studio_wire_copy:
    cbz x0,.Lbad
    cbz x1,.Lbad
    cmp x2,#128
    b.hi .Lbad
    ldp x9,x10,[x0]
    cbz x9,.Lbad
    mov x11,#0x1000000
    cmp x10,x11
    b.hi .Lbad
    ldr x11,[x0,#16]
    adds x12,x11,x2
    b.cs .Lbad
    cmp x12,x10
    b.hi .Lbad
    adds x9,x9,x11
    b.cs .Lbad
    adds x13,x9,x2
    b.cs .Lbad
    mov x13,x9
    cbz x2,.Lcopy_done
.Lcopy:
    ldrb w14,[x1],#1
    strb w14,[x13],#1
    subs x2,x2,#1
    b.ne .Lcopy
.Lcopy_done:
    str x12,[x0,#16]
    mov x0,#0
    ret
.size laxis_studio_wire_copy, .-laxis_studio_wire_copy
// Borrow only already-staged bytes from a caller-owned buffer.
.global laxis_studio_wire_data
.hidden laxis_studio_wire_data
.type laxis_studio_wire_data,%function
laxis_studio_wire_data:
    ldr x0,[x0]
    ret
.size laxis_studio_wire_data, .-laxis_studio_wire_data
.global laxis_studio_wire_used
.hidden laxis_studio_wire_used
.type laxis_studio_wire_used,%function
laxis_studio_wire_used:
    ldr x0,[x0,#16]
    ret
.size laxis_studio_wire_used, .-laxis_studio_wire_used
// Wire metadata only. The caller owns a real writable three-word descriptor.
.global laxis_studio_wire_capacity
.hidden laxis_studio_wire_capacity
.type laxis_studio_wire_capacity,%function
laxis_studio_wire_capacity:
    ldr x0,[x0,#8]
    ret
.size laxis_studio_wire_capacity, .-laxis_studio_wire_capacity
.global laxis_studio_wire_clear
.hidden laxis_studio_wire_clear
.type laxis_studio_wire_clear,%function
laxis_studio_wire_clear:
    str xzr,[x0,#16]
    mov x0,#0
    ret
.size laxis_studio_wire_clear, .-laxis_studio_wire_clear
.global laxis_studio_wire_init
.hidden laxis_studio_wire_init
.type laxis_studio_wire_init,%function
laxis_studio_wire_init:
    stp x1,x2,[x0]
    str xzr,[x0,#16]
    mov x0,#0
    ret
.size laxis_studio_wire_init, .-laxis_studio_wire_init
.section .note.GNU-stack,"",%progbits
