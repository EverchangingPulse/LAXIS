// Fixed 40-byte record ABI, with bounds checked in compiled LAXIS.
.text
.p2align 2
.global laxis_bundle_record
.hidden laxis_bundle_record
.type laxis_bundle_record,%function
laxis_bundle_record:
    mov x3, #40
    madd x0, x1, x3, x0
    ldr x0, [x0, x2, lsl #3]
    ret
.size laxis_bundle_record, .-laxis_bundle_record

.p2align 2
.global laxis_bundle_difference
.hidden laxis_bundle_difference
.type laxis_bundle_difference,%function
laxis_bundle_difference:
    stp x29, x30, [sp,#-16]!
    mov x29, sp
    bl memcmp
    sxtw x0, w0
    ldp x29, x30, [sp],#16
    ret
.size laxis_bundle_difference, .-laxis_bundle_difference

// (trusted rows, trusted count, candidate rows, candidate count,
//  writable span descriptor) -> failure or successful framed plan.
// The framed image is taken from the immutable trusted rows, not the
// candidate copy. Never use workspace input
// for the first two arguments. This entry does not execute the plan.
.p2align 2
.global laxis_android_match_and_frame_bundle
.type laxis_android_match_and_frame_bundle,%function
laxis_android_match_and_frame_bundle:
    cbz x4, .Lmissing_output
    str xzr, [x4,#16]
    stp x29, x30, [sp,#-32]!
    mov x29, sp
    stp x0, x4, [sp,#16]
    bl laxis_reader_startup_bundle_match
    cbnz x0, .Lgate_done
    ldp x3, x2, [sp,#16]
    ldp x0, x1, [x3,#64]
    bl laxis_android_collect_image_spans
.Lgate_done:
    ldp x29, x30, [sp],#32
    ret
.Lmissing_output:
    mov x0, #-9
    ret
.size laxis_android_match_and_frame_bundle, .-laxis_android_match_and_frame_bundle
.section .note.GNU-stack,"",%progbits
