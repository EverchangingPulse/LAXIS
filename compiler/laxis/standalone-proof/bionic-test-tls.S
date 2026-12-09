// QEMU/Linux has no Android app loader; Bionic's static test requires
// the TLS alignment that the Android platform expects. Test-only object.
.section .tbss,"awT",%nobits
.p2align 6
.space 64
.section .note.GNU-stack,"",%progbits
