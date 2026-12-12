// AAPCS64, single owner per arena. Handles are local to this arena and request.
// Header: [slot count, slot limit, text used, text limit], each u64.
// Slots are 32 bytes: [kind, field A, field B, reserved]. Text lives after slots.
// Tags: 0 nil handle, 1 text, 2 cons, 3 signed word, 4 boolean, 7 interned symbol, 9 finite f64, 10 bigint bytes.
// Handle 0 is nil. Failure is -1. No operation changes the arena on failure.
.text
.p2align 2
// (base, backing byte count, slot limit, text byte limit) -> status
// Layout tokens reserve the top four u16 values for delimiters.
.global laxis_arena_init
.type laxis_arena_init,%function
laxis_arena_init:
    mov x10,#8192
    b .Linit_shared
.size laxis_arena_init, .-laxis_arena_init

// App owners may need two related trees at once (for example Studio's
// active layout and its draft model). Small standalone arenas stay at 8192.
.global laxis_app_arena_init
.hidden laxis_app_arena_init
.type laxis_app_arena_init,%function
laxis_app_arena_init:
    mov x10,#16384
    b .Linit_shared
.size laxis_app_arena_init, .-laxis_app_arena_init

.global laxis_layout_arena_init
.hidden laxis_layout_arena_init
.type laxis_layout_arena_init,%function
laxis_layout_arena_init:
    mov x10,#65531
.Linit_shared:
    cbz x0,.Lbad
    tst x0,#7
    b.ne .Lbad
    cbz x2,.Lbad
    cmp x2,x10
    b.hi .Lbad
    mov x9,#0x100000
    cmp x3,x9
    b.hi .Lbad
    add x9,x3,x2,lsl #5
    add x9,x9,#32
    cmp x1,x9
    b.lo .Lbad
    adds x9,x0,x9
    b.cs .Lbad
    stp xzr,x2,[x0]
    stp xzr,x3,[x0,#16]
    mov x0,#0
    ret
.size laxis_layout_arena_init, .-laxis_layout_arena_init

.global laxis_arena_text
.type laxis_arena_text,%function
// (initialized arena, readable bytes, count) -> text handle
laxis_arena_text:
    cbz x0,.Lbad
    cbnz x1,.Ltext_inputs
    cbnz x2,.Lbad
.Ltext_inputs:
    ldp x8,x9,[x0]
    cmp x8,x9
    b.hs .Lbad
    ldp x10,x11,[x0,#16]
    subs x11,x11,x10
    b.lo .Lbad
    cmp x2,x11
    b.hi .Lbad
    adds x11,x1,x2
    b.cs .Lbad
    add x12,x0,#32
    add x13,x12,x9,lsl #5
    add x13,x13,x10       // destination address
    add x12,x12,x8,lsl #5  // new slot
    cbz x2,.Ltext_commit
    // Host source can overlap the arena text slab. Copy with memmove.
    stp x29,x30,[sp,#-64]!
    mov x29,sp
    stp x0,x2,[sp,#16]
    stp x8,x10,[sp,#32]
    str x12,[sp,#48]
    mov x0,x13
    bl memmove
    ldr x12,[sp,#48]
    ldp x8,x10,[sp,#32]
    ldp x0,x2,[sp,#16]
    ldp x29,x30,[sp],#64
.Ltext_commit:
    mov x9,#1
    stp x9,x10,[x12]
    stp x2,xzr,[x12,#16]
    add x10,x10,x2
    str x10,[x0,#16]
    add x8,x8,#1
    str x8,[x0]
    mov x0,x8
    ret
.size laxis_arena_text, .-laxis_arena_text

// (arena, name pointer, byte count) -> newly allocated symbol slot.
// Only the compiled interner calls this primitive.
.global laxis_arena_symbol_allocate
.hidden laxis_arena_symbol_allocate
.type laxis_arena_symbol_allocate,%function
laxis_arena_symbol_allocate:
    stp x29,x30,[sp,#-32]!
    mov x29,sp
    str x0,[sp,#16]
    bl laxis_arena_text
    tbnz x0,#63,.Lsymbol_allocate_done
    ldr x9,[sp,#16]
    add x9,x9,x0,lsl #5
    mov x10,#7
    str x10,[x9]
.Lsymbol_allocate_done:
    ldp x29,x30,[sp],#32
    ret
.size laxis_arena_symbol_allocate, .-laxis_arena_symbol_allocate

// Fresh, non-interned symbol. The negative marker distinguishes it
// from both an ordinary symbol and a positive lexical-scope handle.
.global laxis_arena_generated_symbol
.hidden laxis_arena_generated_symbol
.type laxis_arena_generated_symbol,%function
laxis_arena_generated_symbol:
    stp x29,x30,[sp,#-32]!
    mov x29,sp
    str x0,[sp,#16]
    bl laxis_arena_symbol_allocate
    tbnz x0,#63,.Lgenerated_symbol_done
    ldr x8,[sp,#16]
    add x8,x8,x0,lsl #5
    mov x9,#-1
    str x9,[x8,#24]
.Lgenerated_symbol_done:
    ldp x29,x30,[sp],#32
    ret
.size laxis_arena_generated_symbol, .-laxis_arena_generated_symbol

// Copy canonical little-endian signed bytes supplied by compiled LAXIS.
.global laxis_arena_bigint_allocate
.hidden laxis_arena_bigint_allocate
.type laxis_arena_bigint_allocate,%function
laxis_arena_bigint_allocate:
    cbz x2,.Lbad
    stp x29,x30,[sp,#-32]!
    mov x29,sp
    str x0,[sp,#16]
    bl laxis_arena_text
    tbnz x0,#63,.Lbigint_allocate_done
    ldr x9,[sp,#16]
    add x9,x9,x0,lsl #5
    mov x10,#10
    str x10,[x9]
.Lbigint_allocate_done:
    ldp x29,x30,[sp],#32
    ret
.size laxis_arena_bigint_allocate, .-laxis_arena_bigint_allocate

// Opaque immutable line index: source handle followed by u32 line starts.
.global laxis_arena_line_index_allocate
.hidden laxis_arena_line_index_allocate
.type laxis_arena_line_index_allocate,%function
laxis_arena_line_index_allocate:
    stp x29,x30,[sp,#-32]!
    mov x29,sp
    str x0,[sp,#16]
    bl laxis_arena_text
    tbnz x0,#63,.Lline_index_done
    ldr x9,[sp,#16]
    add x9,x9,x0,lsl #5
    mov x10,#15
    str x10,[x9]
.Lline_index_done:
    ldp x29,x30,[sp],#32
    ret
.size laxis_arena_line_index_allocate, .-laxis_arena_line_index_allocate

.global laxis_arena_line_index_view
.hidden laxis_arena_line_index_view
.type laxis_arena_line_index_view,%function
laxis_arena_line_index_view:
    mov x14,#15
    b .Lname_view
.size laxis_arena_line_index_view, .-laxis_arena_line_index_view

// Immutable native dictionary: a packed open-addressing table of handle pairs.
.global laxis_arena_dictionary_allocate
.hidden laxis_arena_dictionary_allocate
.type laxis_arena_dictionary_allocate,%function
laxis_arena_dictionary_allocate:
    stp x29,x30,[sp,#-32]!
    mov x29,sp
    str x0,[sp,#16]
    bl laxis_arena_text
    tbnz x0,#63,.Ldictionary_done
    ldr x9,[sp,#16]
    add x9,x9,x0,lsl #5
    mov x10,#19
    str x10,[x9]
.Ldictionary_done:
    ldp x29,x30,[sp],#32
    ret
.size laxis_arena_dictionary_allocate, .-laxis_arena_dictionary_allocate

.global laxis_arena_dictionary_view
.hidden laxis_arena_dictionary_view
.type laxis_arena_dictionary_view,%function
laxis_arena_dictionary_view:
    mov x14,#19
    b .Lname_view
.size laxis_arena_dictionary_view, .-laxis_arena_dictionary_view

// Immutable indexed values share the byte slab, but not the text tag.
// (arena, bytes, byte count, internal kind 22 or 23) -> handle.
.global laxis_arena_indexed_allocate
.hidden laxis_arena_indexed_allocate
.type laxis_arena_indexed_allocate,%function
laxis_arena_indexed_allocate:
    tst x2,#7
    b.ne .Lbad
    sub x9,x3,#22
    cmp x9,#1
    b.hi .Lbad
    stp x29,x30,[sp,#-32]!
    mov x29,sp
    stp x0,x3,[sp,#16]
    bl laxis_arena_text
    tbnz x0,#63,.Lindexed_allocate_done
    ldp x9,x10,[sp,#16]
    add x9,x9,x0,lsl #5
    str x10,[x9]
.Lindexed_allocate_done:
    ldp x29,x30,[sp],#32
    ret
.size laxis_arena_indexed_allocate, .-laxis_arena_indexed_allocate

.global laxis_arena_indexed_view
.hidden laxis_arena_indexed_view
.type laxis_arena_indexed_view,%function
laxis_arena_indexed_view:
    sub x9,x2,#22
    cmp x9,#1
    b.hi .Lbad_view
    mov x14,x2
    b .Lname_view
.size laxis_arena_indexed_view, .-laxis_arena_indexed_view

.p2align 2
.global laxis_native_symbol_scope_data
.hidden laxis_native_symbol_scope_data
laxis_native_symbol_scope_data:
    cbz x1,.Lsymbol_no_scope
    ldr x8,[x0]
    cmp x1,x8
    b.hi .Lsymbol_no_scope
    add x9,x0,x1,lsl #5
    ldr x8,[x9]
    cmp x8,#7
    b.ne .Lsymbol_no_scope
    ldr x0,[x9,#24]
    ret
.Lsymbol_no_scope:
    mov x0,#0
    ret

.global laxis_arena_bigint_view
.hidden laxis_arena_bigint_view
.type laxis_arena_bigint_view,%function
laxis_arena_bigint_view:
    mov x14,#10
    b .Lname_view
.size laxis_arena_bigint_view, .-laxis_arena_bigint_view

.global laxis_arena_symbol_view
.hidden laxis_arena_symbol_view
.type laxis_arena_symbol_view,%function
laxis_arena_symbol_view:
    mov x14,#7
    b .Lname_view
.size laxis_arena_symbol_view, .-laxis_arena_symbol_view

// Cold-launch transport only. x1 points into the verified image's immutable
// mapping and must outlive the arena. Never use for decoded or heap bytes.
// Kind stays text; reserved word is the optional readonly external pointer.
.global laxis_arena_linked_text
.hidden laxis_arena_linked_text
.type laxis_arena_linked_text,%function
laxis_arena_linked_text:
    cbz x0,.Lbad
    cbz x1,.Lbad
    cbz x2,.Lbad
    tbnz x2,#63,.Lbad
    adds x10,x1,x2
    b.cs .Lbad
    ldp x8,x9,[x0]
    cmp x8,x9
    b.hs .Lbad
    add x10,x0,#32
    add x10,x10,x8,lsl #5
    mov x11,#1
    stp x11,xzr,[x10]
    stp x2,x1,[x10,#16]
    add x8,x8,#1
    str x8,[x0]
    mov x0,x8
    ret
.size laxis_arena_linked_text, .-laxis_arena_linked_text

.global laxis_arena_text_view
.type laxis_arena_text_view,%function
// (arena, text handle) -> (borrowed pointer, byte count); (NULL,0) on error.
laxis_arena_text_view:
    mov x14,#1
.Lname_view:
    cbz x0,.Lbad_view
    cbz x1,.Lbad_view
    ldp x8,x9,[x0]
    cmp x1,x8
    b.hi .Lbad_view
    sub x1,x1,#1
    add x10,x0,#32
    add x11,x10,x1,lsl #5
    ldp x12,x13,[x11]
    cmp x12,x14
    b.ne .Lbad_view
    ldr x1,[x11,#16]
    cmp x14,#1
    b.ne .Lslab_view
    ldr x0,[x11,#24]
    cbnz x0,.Lview_done
.Lslab_view:
    add x10,x10,x9,lsl #5
    add x0,x10,x13
.Lview_done:
    ret
.Lbad_view:
    mov x0,#0
    mov x1,#0
    ret
.size laxis_arena_text_view, .-laxis_arena_text_view

// Scalar adapter for typed LAXIS consumers of the x0/x1 view ABI.
// The caller selects the expected arena kind; only the second return word
// is projected, using the exact same storage and invalid-handle checks.
.global laxis_arena_view_length
.hidden laxis_arena_view_length
.type laxis_arena_view_length,%function
laxis_arena_view_length:
    stp x29,x30,[sp,#-16]!
    mov x29,sp
    mov x14,x2
    bl .Lname_view
    cmp x0,#0
    csinv x0,x1,xzr,ne
    ldp x29,x30,[sp],#16
    ret
.size laxis_arena_view_length, .-laxis_arena_view_length

.global laxis_arena_cons
.type laxis_arena_cons,%function
// (arena, first handle, rest handle) -> cons handle. Nil is a valid child.
laxis_arena_cons:
    cbz x0,.Lbad
    ldp x8,x9,[x0]
    cmp x8,x9
    b.hs .Lbad
    cmp x1,x8
    b.hi .Lbad
    cmp x2,x8
    b.hi .Lbad
    add x10,x0,#32
    add x10,x10,x8,lsl #5
    mov x11,#2
    stp x11,x1,[x10]
    stp x2,xzr,[x10,#16]
    add x8,x8,#1
    str x8,[x0]
    mov x0,x8
    ret
.size laxis_arena_cons, .-laxis_arena_cons

.global laxis_arena_car
.global laxis_arena_cdr
.type laxis_arena_car,%function
.type laxis_arena_cdr,%function
laxis_arena_car:
    mov x9,#8
    b .Lcons_field
.size laxis_arena_car, .-laxis_arena_car
laxis_arena_cdr:
    mov x9,#16
.Lcons_field:
    cbz x0,.Lbad
    cbz x1,.Lnil
    ldr x8,[x0]
    cmp x1,x8
    b.hi .Lbad
    sub x1,x1,#1
    add x10,x0,#32
    add x10,x10,x1,lsl #5
    ldr x11,[x10]
    cmp x11,#2
    b.ne .Lbad
    ldr x0,[x10,x9]
    ret
.Lnil:
    mov x0,#0
    ret
.Lbad:
    mov x0,#-1
    ret
.size laxis_arena_cdr, .-laxis_arena_cdr
// Allocate a non-pointer scalar. Validate the tag and reserve a slot before
// publishing its handle; i64/f64 payloads retain all 64 bits.
.global laxis_arena_scalar
.type laxis_arena_scalar,%function
laxis_arena_scalar:
    cbz x0,.Lbad
    cmp x1,#3
    b.eq .Lscalar_alloc
    // Tag 14 is unit: a single logical value, distinct from nil.
    cmp x1,#14
    b.ne .Lscalar_check_real
    cbnz x2,.Lbad
    b .Lscalar_alloc
.Lscalar_check_real:
    cmp x1,#9
    b.ne .Lscalar_check_bool
    ubfx x11,x2,#52,#11
    cmp x11,#2047
    b.eq .Lbad
    b .Lscalar_alloc
.Lscalar_check_bool:
    cmp x1,#4
    b.ne .Lbad
    cmp x2,#1
    b.hi .Lbad
.Lscalar_alloc:
    ldp x8,x9,[x0]
    cmp x8,x9
    b.hs .Lbad
    add x10,x0,#32
    add x10,x10,x8,lsl #5
    stp x1,x2,[x10]
    stp xzr,xzr,[x10,#16]
    add x8,x8,#1
    str x8,[x0]
    mov x0,x8
    ret
.size laxis_arena_scalar, .-laxis_arena_scalar

.global laxis_arena_kind
.type laxis_arena_kind,%function
laxis_arena_kind:
    cbz x0,.Lbad
    cbz x1,.Lnil
    ldr x8,[x0]
    cmp x1,x8
    b.hi .Lbad
    sub x1,x1,#1
    add x10,x0,#32
    add x10,x10,x1,lsl #5
    ldr x0,[x10]
    ret
.size laxis_arena_kind, .-laxis_arena_kind

// Valid only after a same-arena kind check; the full signed word has no spare
// failure sentinel. The arena owner is single-threaded during the read.
.global laxis_arena_scalar_payload
.type laxis_arena_scalar_payload,%function
laxis_arena_scalar_payload:
    cbz x0,.Lbad
    cbz x1,.Lbad
    ldr x8,[x0]
    cmp x1,x8
    b.hi .Lbad
    sub x1,x1,#1
    add x10,x0,#32
    add x10,x10,x1,lsl #5
    ldp x9,x0,[x10]
    cmp x9,#9
    b.eq .Lpayload_ok
    sub x9,x9,#3
    cmp x9,#1
    b.hi .Lbad
.Lpayload_ok:
    ret
.size laxis_arena_scalar_payload, .-laxis_arena_scalar_payload
.section .note.GNU-stack,"",%progbits
