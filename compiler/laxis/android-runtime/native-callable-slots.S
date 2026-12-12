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

// 16: class (name, parent, flattened slot keys).
// 17: instance (class, field count); 18: private contiguous mutable field.
// These storage functions are called only by the validated LAXIS record ABI.
.global laxis_native_record_room
.hidden laxis_native_record_room
.type laxis_native_record_room,%function
laxis_native_record_room:
    ldp x8,x9,[x0]
    sub x9,x9,x8
    cmp x9,x1
    cset x0,hs
    ret
.size laxis_native_record_room, .-laxis_native_record_room

.global laxis_native_class_allocate
.hidden laxis_native_class_allocate
.type laxis_native_class_allocate,%function
laxis_native_class_allocate:
    ldp x8,x9,[x0]
    cmp x8,x9
    b.hs .Lbad
    add x8,x8,#1
    add x10,x0,x8,lsl #5
    mov x11,#16
    stp x11,x1,[x10]
    stp x2,x3,[x10,#16]
    str x8,[x0]
    mov x0,x8
    ret
.size laxis_native_class_allocate, .-laxis_native_class_allocate

.global laxis_native_record_meta
.hidden laxis_native_record_meta
.type laxis_native_record_meta,%function
laxis_native_record_meta:
    add x8,x0,x1,lsl #5
    ldr x0,[x8,x2,lsl #3]
    ret
.size laxis_native_record_meta, .-laxis_native_record_meta

.global laxis_native_record_allocate
.hidden laxis_native_record_allocate
.type laxis_native_record_allocate,%function
laxis_native_record_allocate:
    ldp x8,x9,[x0]
    add x10,x8,#1
    add x11,x10,x2
    cmp x11,x9
    b.hi .Lbad
    add x12,x0,x10,lsl #5
    mov x13,#17
    stp x13,x1,[x12],#16
    stp x2,xzr,[x12],#16
    mov x13,#18
    cbz x2,.Lrecord_publish
.Lrecord_fields:
    mov x14,#0
    cbz x3,.Lrecord_zero_field
    ldr x14,[x3],#8
.Lrecord_zero_field:
    stp x13,x14,[x12],#16
    stp xzr,xzr,[x12],#16
    subs x2,x2,#1
    b.ne .Lrecord_fields
.Lrecord_publish:
    str x11,[x0]
    mov x0,x10
    ret
.size laxis_native_record_allocate, .-laxis_native_record_allocate

.global laxis_native_record_read
.hidden laxis_native_record_read
.type laxis_native_record_read,%function
laxis_native_record_read:
    add x8,x1,x2
    add x8,x0,x8,lsl #5
    ldr x0,[x8,#40]
    ret
.size laxis_native_record_read, .-laxis_native_record_read

.global laxis_native_record_store
.hidden laxis_native_record_store
.type laxis_native_record_store,%function
laxis_native_record_store:
    add x8,x1,x2
    add x8,x0,x8,lsl #5
    str x3,[x8,#40]
    mov x0,x3
    ret
.size laxis_native_record_store, .-laxis_native_record_store

// Initializer array arithmetic; nil means all fields default to nil.
.global laxis_native_record_args_tail
.hidden laxis_native_record_args_tail
.type laxis_native_record_args_tail,%function
laxis_native_record_args_tail:
    add x0,x0,#8
    ret
.size laxis_native_record_args_tail, .-laxis_native_record_args_tail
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
