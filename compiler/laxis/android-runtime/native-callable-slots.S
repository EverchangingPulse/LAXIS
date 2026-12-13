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
// A checked condition handle has room for its immutable first-raise trace.
.p2align 2
.global laxis_native_condition_trace_load
.hidden laxis_native_condition_trace_load
laxis_native_condition_trace_load:
    add x8,x0,x1,lsl #5
    ldr x0,[x8,#16]
    ret

.p2align 2
.global laxis_native_condition_trace_save
.hidden laxis_native_condition_trace_save
laxis_native_condition_trace_save:
    add x8,x0,x1,lsl #5
    str x2,[x8,#16]
    mov x0,x2
    ret

// A scoped symbol shares its canonical spelling; the spare slot word
// holds a checked (canonical-symbol . lexical-scope) pair. Kind stays 7.
.p2align 2
.global laxis_native_symbol_scope_clone
.hidden laxis_native_symbol_scope_clone
laxis_native_symbol_scope_clone:
    ldp x8,x9,[x0]
    cmp x8,x9
    b.hs .Lbad
    add x10,x0,x1,lsl #5
    ldp x11,x12,[x10]
    ldr x13,[x10,#16]
    add x10,x0,#32
    add x10,x10,x8,lsl #5
    stp x11,x12,[x10]
    stp x13,x2,[x10,#16]
    add x8,x8,#1
    str x8,[x0]
    mov x0,x8
    ret

// 21: private lexical-scope marker with the owner LAXIS frame as payload.
.p2align 2
.global laxis_native_syntax_scope_allocate
.hidden laxis_native_syntax_scope_allocate
laxis_native_syntax_scope_allocate:
    ldp x8,x9,[x0]
    cmp x8,x9
    b.hs .Lbad
    add x10,x0,#32
    add x10,x10,x8,lsl #5
    mov x11,#21
    stp x11,x1,[x10]
    stp xzr,xzr,[x10,#16]
    add x8,x8,#1
    str x8,[x0]
    mov x0,x8
    ret

.p2align 2
.global laxis_native_syntax_scope_owner
.hidden laxis_native_syntax_scope_owner
laxis_native_syntax_scope_owner:
    add x8,x0,x1,lsl #5
    ldr x0,[x8,#8]
    ret

// Cons provenance lives in the spare word, independently of car/cdr.
.p2align 2
.global laxis_native_pair_origin
.hidden laxis_native_pair_origin
.type laxis_native_pair_origin,%function
laxis_native_pair_origin:
    add x8,x0,x1,lsl #5
    ldr x0,[x8,#24]
    ret
.size laxis_native_pair_origin, .-laxis_native_pair_origin

.p2align 2
.global laxis_native_pair_with_origin
.hidden laxis_native_pair_with_origin
.type laxis_native_pair_with_origin,%function
laxis_native_pair_with_origin:
    ldp x8,x9,[x0]
    cmp x8,x9
    b.hs .Lbad
    add x10,x0,x1,lsl #5
    ldp x11,x12,[x10]
    ldr x13,[x10,#16]
    add x10,x0,#32
    add x10,x10,x8,lsl #5
    stp x11,x12,[x10]
    stp x13,x2,[x10,#16]
    add x8,x8,#1
    str x8,[x0]
    mov x0,x8
    ret
.size laxis_native_pair_with_origin, .-laxis_native_pair_with_origin

// Narrow storage ABI: the LAXIS owner has checked the complete byte span.
// ARM64 scalar access permits unaligned data in the arena text slab.
.global laxis_native_arena_load_word_at
.hidden laxis_native_arena_load_word_at
.type laxis_native_arena_load_word_at,%function
laxis_native_arena_load_word_at:
    ldr x0,[x0,x1]
    ret
.size laxis_native_arena_load_word_at, .-laxis_native_arena_load_word_at
.global laxis_native_arena_store_word_at
.hidden laxis_native_arena_store_word_at
.type laxis_native_arena_store_word_at,%function
laxis_native_arena_store_word_at:
    str x2,[x0,x1]
    mov x0,#0
    ret
.size laxis_native_arena_store_word_at, .-laxis_native_arena_store_word_at
.section .note.GNU-stack,"",%progbits
