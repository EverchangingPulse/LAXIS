.text
.p2align 2
.global Java_org_nativelisp_studio_EditorAnalysis_nativeEditorAnalyze
.type Java_org_nativelisp_studio_EditorAnalysis_nativeEditorAnalyze,%function
.hidden laxis_editor_request
.hidden laxis_editor_inline_request
.global Java_org_nativelisp_studio_EditorAnalysis_nativeInlineSuggestion
.type Java_org_nativelisp_studio_EditorAnalysis_nativeInlineSuggestion,%function
Java_org_nativelisp_studio_EditorAnalysis_nativeInlineSuggestion:
    mov x6, #1
    b .Lbuffers
.size Java_org_nativelisp_studio_EditorAnalysis_nativeInlineSuggestion, .-Java_org_nativelisp_studio_EditorAnalysis_nativeInlineSuggestion
Java_org_nativelisp_studio_EditorAnalysis_nativeEditorAnalyze:
    mov x6, #0
.Lbuffers:
    cbz x2, .Linvalid
    cbz x4, .Linvalid
    tbnz x3, #63, .Linvalid
    tbnz x5, #63, .Linvalid
    mov x9, #0x1000000
    cmp x3, x9
    b.hi .Linvalid
    cmp x5, x9
    b.hi .Linvalid

    stp x29, x30, [sp, #-80]!
    mov x29, sp
    stp x19, x20, [sp, #16]
    stp x21, x22, [sp, #32]
    stp x23, x24, [sp, #48]
    stp x25, x26, [sp, #64]
    mov x26, x6
    mov x19, x0
    mov x20, x2
    mov x21, x3
    mov x22, x4
    mov x23, x5
    ldr x24, [x19]

    mov x1, x20
    ldr x9, [x24, #(231 * 8)]
    blr x9
    cmp x0, x21
    b.lt .Lfail
    mov x0, x19
    mov x1, x22
    ldr x9, [x24, #(231 * 8)]
    blr x9
    cmp x0, x23
    b.lt .Lfail

    mov x0, x19
    mov x1, x20
    ldr x9, [x24, #(230 * 8)]
    blr x9
    cbz x0, .Lfail
    mov x25, x0
    mov x0, x19
    mov x1, x22
    ldr x9, [x24, #(230 * 8)]
    blr x9
    cbz x0, .Lfail
    mov x2, x0
    // Reject overlapping slices before handing control to the runtime.
    adds x9, x25, x21
    b.cs .Lfail
    adds x10, x2, x23
    b.cs .Lfail
    cbz x21, .Lcall
    cbz x23, .Lcall
    cmp x25, x10
    b.hs .Lcall
    cmp x2, x9
    b.lo .Lfail
.Lcall:
    mov x0, x25
    mov x1, x21
    mov x3, x23
    cbnz x26, .Linline
    bl laxis_editor_request
    b .Lvalidate
.Linline:
    bl laxis_editor_inline_request
.Lvalidate:
    cmp x0, x23
    b.gt .Lfail
    b .Lrestore
.Lfail:
    mov x0, #-1
.Lrestore:
    ldp x25, x26, [sp, #64]
    ldp x23, x24, [sp, #48]
    ldp x21, x22, [sp, #32]
    ldp x19, x20, [sp, #16]
    ldp x29, x30, [sp], #80
    ret
.Linvalid:
    mov x0, #-1
    ret
.size Java_org_nativelisp_studio_EditorAnalysis_nativeEditorAnalyze, .-Java_org_nativelisp_studio_EditorAnalysis_nativeEditorAnalyze
.section .note.GNU-stack,"",%progbits
