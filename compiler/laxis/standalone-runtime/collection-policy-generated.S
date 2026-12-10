.text
.p2align 2
.global laxis_reader_queue_capacity_allowed
.type laxis_reader_queue_capacity_allowed,%function
laxis_reader_queue_capacity_allowed:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_queue_capacity_allowed_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_queue_capacity_allowed_f
    movz x0, #0
    b .Llaxis_reader_queue_capacity_allowed_body_return
.Llaxis_reader_queue_capacity_allowed_f:
    movz x0, #16960
    movk x0, #15, lsl #16
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_queue_capacity_allowed_ef
    movz x0, #0
    b .Llaxis_reader_queue_capacity_allowed_body_return
.Llaxis_reader_queue_capacity_allowed_ef:
    movz x0, #1
    b .Llaxis_reader_queue_capacity_allowed_body_return
.Llaxis_reader_queue_capacity_allowed_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_queue_capacity_allowed, .-laxis_reader_queue_capacity_allowed
.p2align 2
.global laxis_reader_queue_wrap
.type laxis_reader_queue_wrap,%function
laxis_reader_queue_wrap:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_queue_wrap_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_queue_wrap_f
    sub x9, x29, #16
    ldr x0, [x9]
    b .Llaxis_reader_queue_wrap_body_return
.Llaxis_reader_queue_wrap_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    sub x0, x9, x0
    b .Llaxis_reader_queue_wrap_body_return
.Llaxis_reader_queue_wrap_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_queue_wrap, .-laxis_reader_queue_wrap
.p2align 2
.global laxis_reader_queue_enqueue_index
.type laxis_reader_queue_enqueue_index,%function
laxis_reader_queue_enqueue_index:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_queue_enqueue_index_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_queue_enqueue_index_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_queue_enqueue_index_body_return
.Llaxis_reader_queue_enqueue_index_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_queue_wrap
    add sp, sp, #32
    b .Llaxis_reader_queue_enqueue_index_body_return
.Llaxis_reader_queue_enqueue_index_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_queue_enqueue_index, .-laxis_reader_queue_enqueue_index
.p2align 2
.global laxis_reader_queue_next_head
.type laxis_reader_queue_next_head,%function
laxis_reader_queue_next_head:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_queue_next_head_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_queue_next_head_f
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_queue_next_head_body_return
.Llaxis_reader_queue_next_head_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_queue_wrap
    add sp, sp, #32
    b .Llaxis_reader_queue_next_head_body_return
.Llaxis_reader_queue_next_head_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_queue_next_head, .-laxis_reader_queue_next_head
.p2align 2
.global laxis_reader_graph_insert_mode
.type laxis_reader_graph_insert_mode,%function
laxis_reader_graph_insert_mode:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
.Llaxis_reader_graph_insert_mode_body:
    sub x9, x29, #16
    ldr x0, [x9]
    cbz x0, .Llaxis_reader_graph_insert_mode_f
    movz x0, #0
    b .Llaxis_reader_graph_insert_mode_body_return
.Llaxis_reader_graph_insert_mode_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #16960
    movk x0, #15, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_graph_insert_mode_ef
    movz x0, #1
    b .Llaxis_reader_graph_insert_mode_body_return
.Llaxis_reader_graph_insert_mode_ef:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_graph_insert_mode_body_return
.Llaxis_reader_graph_insert_mode_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_graph_insert_mode, .-laxis_reader_graph_insert_mode
.p2align 2
.global laxis_reader_graph_has_edge
.type laxis_reader_graph_has_edge,%function
laxis_reader_graph_has_edge:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_graph_has_edge_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_graph_has_edge_f
    movz x0, #0
    b .Llaxis_reader_graph_has_edge_body_return
.Llaxis_reader_graph_has_edge_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_graph_edge_equal
    add sp, sp, #48
    cbz x0, .Llaxis_reader_graph_has_edge_ef
    movz x0, #1
    b .Llaxis_reader_graph_has_edge_body_return
.Llaxis_reader_graph_has_edge_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    sub sp, x29, #64
    b .Llaxis_reader_graph_has_edge_body
.Llaxis_reader_graph_has_edge_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_graph_has_edge, .-laxis_reader_graph_has_edge
.p2align 2
.global laxis_reader_graph_edge_mode
.type laxis_reader_graph_edge_mode,%function
laxis_reader_graph_edge_mode:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
.Llaxis_reader_graph_edge_mode_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #48]
    ldr x1, [sp, #32]
    ldr x2, [sp, #16]
    ldr x3, [sp, #0]
    bl laxis_reader_graph_has_edge
    add sp, sp, #64
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_reader_graph_insert_mode
    add sp, sp, #32
    b .Llaxis_reader_graph_edge_mode_body_return
.Llaxis_reader_graph_edge_mode_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_graph_edge_mode, .-laxis_reader_graph_edge_mode
.p2align 2
.global laxis_reader_graph_neighbors_project
.type laxis_reader_graph_neighbors_project,%function
laxis_reader_graph_neighbors_project:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
.Llaxis_reader_graph_neighbors_project_body:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_graph_neighbors_project_f
    movz x0, #0
    b .Llaxis_reader_graph_neighbors_project_body_return
.Llaxis_reader_graph_neighbors_project_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_graph_emit_neighbor
    add sp, sp, #32
    cbz x0, .Llaxis_reader_graph_neighbors_project_ef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_graph_neighbors_project_body_return
.Llaxis_reader_graph_neighbors_project_ef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    sub sp, x29, #48
    b .Llaxis_reader_graph_neighbors_project_body
.Llaxis_reader_graph_neighbors_project_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_graph_neighbors_project, .-laxis_reader_graph_neighbors_project
.p2align 2
.global laxis_reader_trie_find_node
.type laxis_reader_trie_find_node,%function
laxis_reader_trie_find_node:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_trie_find_node_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_trie_find_node_f
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_trie_find_node_body_return
.Llaxis_reader_trie_find_node_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_aot_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_trie_child
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_trie_find_node_elf
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_trie_find_node_body_return
.Llaxis_reader_trie_find_node_elf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    sub sp, x29, #80
    b .Llaxis_reader_trie_find_node_body
.Llaxis_reader_trie_find_node_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_trie_find_node, .-laxis_reader_trie_find_node
.p2align 2
.global laxis_reader_trie_insert_node
.type laxis_reader_trie_insert_node,%function
laxis_reader_trie_insert_node:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
    str x1, [sp, #-16]!
    str x2, [sp, #-16]!
    str x3, [sp, #-16]!
    str x4, [sp, #-16]!
.Llaxis_reader_trie_insert_node_body:
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_trie_insert_node_f
    sub x9, x29, #80
    ldr x0, [x9]
    b .Llaxis_reader_trie_insert_node_body_return
.Llaxis_reader_trie_insert_node_f:
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_aot_byte
    add sp, sp, #32
    str x0, [sp, #-16]!
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_trie_child
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_trie_insert_node_ellf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_trie_nodes
    add sp, sp, #16
    str x0, [sp, #-16]!
    movz x0, #16960
    movk x0, #15, lsl #16
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_trie_insert_node_elltf
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #80
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #96
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #32]
    ldr x1, [sp, #16]
    ldr x2, [sp, #0]
    bl laxis_trie_add_child
    add sp, sp, #48
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, lt
    cbz x0, .Llaxis_reader_trie_insert_node_ellttlf
    movz x0, #65534
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_trie_insert_node_body_return
.Llaxis_reader_trie_insert_node_ellttlf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #128
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    sub sp, x29, #80
    b .Llaxis_reader_trie_insert_node_body
.Llaxis_reader_trie_insert_node_elltf:
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_trie_insert_node_body_return
.Llaxis_reader_trie_insert_node_ellf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #48
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    add x0, x9, x0
    str x0, [sp, #-16]!
    sub x9, x29, #64
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #112
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #64]
    ldr x1, [sp, #48]
    ldr x2, [sp, #32]
    ldr x3, [sp, #16]
    ldr x4, [sp, #0]
    stur x0, [x29, #-16]
    stur x1, [x29, #-32]
    stur x2, [x29, #-48]
    stur x3, [x29, #-64]
    stur x4, [x29, #-80]
    sub sp, x29, #80
    b .Llaxis_reader_trie_insert_node_body
.Llaxis_reader_trie_insert_node_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_trie_insert_node, .-laxis_reader_trie_insert_node
.p2align 2
.global laxis_reader_trie_prefix_op
.type laxis_reader_trie_prefix_op,%function
laxis_reader_trie_prefix_op:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_trie_prefix_op_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #1
    ldr x9, [sp], #16
    and x0, x9, x0
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_trie_prefix_op_f
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #4
    ldr x9, [sp], #16
    and x0, x9, x0
    cbz x0, .Llaxis_reader_trie_prefix_op_tf
    movz x0, #1
    b .Llaxis_reader_trie_prefix_op_body_return
.Llaxis_reader_trie_prefix_op_tf:
    movz x0, #0
    b .Llaxis_reader_trie_prefix_op_body_return
.Llaxis_reader_trie_prefix_op_f:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #2
    ldr x9, [sp], #16
    and x0, x9, x0
    cbz x0, .Llaxis_reader_trie_prefix_op_ef
    movz x0, #2
    b .Llaxis_reader_trie_prefix_op_body_return
.Llaxis_reader_trie_prefix_op_ef:
    movz x0, #3
    b .Llaxis_reader_trie_prefix_op_body_return
.Llaxis_reader_trie_prefix_op_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_trie_prefix_op, .-laxis_reader_trie_prefix_op
.p2align 2
.global laxis_reader_trie_prefix_walk
.type laxis_reader_trie_prefix_walk,%function
laxis_reader_trie_prefix_walk:
    stp x29, x30, [sp, #-16]!
    mov x29, sp
    str x0, [sp, #-16]!
.Llaxis_reader_trie_prefix_walk_body:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_trie_prefix_state
    add sp, sp, #16
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    movz x0, #0
    ldr x9, [sp], #16
    cmp x9, x0
    cset x0, eq
    cbz x0, .Llaxis_reader_trie_prefix_walk_lf
    movz x0, #0
    b .Llaxis_reader_trie_prefix_walk_body_return
.Llaxis_reader_trie_prefix_walk_lf:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    sub x9, x29, #32
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    bl laxis_reader_trie_prefix_op
    add sp, sp, #16
    str x0, [sp, #-16]!
    ldr x0, [sp, #16]
    ldr x1, [sp, #0]
    bl laxis_trie_prefix_step
    add sp, sp, #32
    cbz x0, .Llaxis_reader_trie_prefix_walk_lef
    movz x0, #65535
    movk x0, #65535, lsl #16
    movk x0, #65535, lsl #32
    movk x0, #65535, lsl #48
    b .Llaxis_reader_trie_prefix_walk_body_return
.Llaxis_reader_trie_prefix_walk_lef:
    sub x9, x29, #16
    ldr x0, [x9]
    str x0, [sp, #-16]!
    ldr x0, [sp, #0]
    stur x0, [x29, #-16]
    sub sp, x29, #16
    b .Llaxis_reader_trie_prefix_walk_body
.Llaxis_reader_trie_prefix_walk_body_return:
    mov sp, x29
    ldp x29, x30, [sp], #16
    ret
.size laxis_reader_trie_prefix_walk, .-laxis_reader_trie_prefix_walk
.section .note.GNU-stack,"",%progbits
