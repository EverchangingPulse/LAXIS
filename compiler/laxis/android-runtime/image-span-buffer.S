// AAPCS64 storage adapter for the compiled LAXIS AOT reader.
// Each record is three signed words: tag, first/value, exclusive end.
// A caller owns both the 24-byte descriptor {records, capacity, count}
// and the writable array of 24-byte records. The array must not alias
// the descriptor or input image. No allocation, execution or callbacks
// outside the LAXIS frame reader. Count is zero on any failure.
.text
.p2align 2
.global laxis_aot_emit_span
.hidden laxis_aot_emit_span
.type laxis_aot_emit_span,%function
laxis_aot_emit_span:
    ldp x4, x5, [x0]
    ldr x6, [x0,#16]
    cmp x6, x5
    b.hs .Lspan_full
    mov x7, #24
    madd x4, x6, x7, x4
    stp x1, x2, [x4]
    str x3, [x4,#16]
    add x6, x6, #1
    str x6, [x0,#16]
    mov x0, #0
    ret
.Lspan_full:
    mov x0, #-1
    ret
.size laxis_aot_emit_span, .-laxis_aot_emit_span

.p2align 2
.global laxis_android_collect_image_spans
.type laxis_android_collect_image_spans,%function
// (image, image_length, writable_descriptor) -> framing status.
laxis_android_collect_image_spans:
    cbz x2, .Linvalid_sink
    str xzr, [x2,#16]
    ldp x3, x4, [x2]
    cbz x3, .Linvalid_sink
    mov x5, #1048576
    cmp x4, x5
    b.hi .Linvalid_sink
    stp x29, x30, [sp,#-32]!
    mov x29, sp
    str x2, [sp,#16]
    bl laxis_reader_aot_envelope_project
    cbz x0, .Lspan_done
    ldr x2, [sp,#16]
    str xzr, [x2,#16]
.Lspan_done:
    ldp x29, x30, [sp],#32
    ret
.Linvalid_sink:
    mov x0, #-5
    ret
.size laxis_android_collect_image_spans, .-laxis_android_collect_image_spans
.section .note.GNU-stack,"",%progbits
