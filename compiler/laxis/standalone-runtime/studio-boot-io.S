// Startup upgrade platform I/O. Only names, byte ranges and operation numbers
// cross this boundary. The LAXIS unit owns names and transaction ordering.
.text
.p2align 2
.global laxis_boot_apply_at_root
.hidden laxis_boot_apply_at_root
.type laxis_boot_apply_at_root,%function
// x0 = trusted canonical workspace path, x1 = authenticated source, x2 = size.
laxis_boot_apply_at_root:
    cbz x0,.Lbad
    cbz x1,.Lbad
    cbz x2,.Lbad
    cmp x2,#0x100000
    b.hi .Lbad
    stp x29,x30,[sp,#-352]!
    mov x29,sp
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    stp x23,x24,[sp,#48]
    mov x19,x0
    mov x20,x1
    mov x21,x2
.Lroot_open:
    mov x0,x19
    mov w1,#0xc000                  // O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC
    movk w1,#8,lsl #16
    mov w2,wzr
    bl open
    tbnz w0,#31,.Lroot_error
    mov w22,w0
.Lide_open:
    mov w0,w22
    adrp x1,.Lide
    add x1,x1,:lo12:.Lide
    mov w2,#0xc000
    movk w2,#8,lsl #16
    mov w3,wzr
    bl openat
    tbnz w0,#31,.Lide_error
    mov w23,w0
    mov w0,w22
    bl close
    mov x0,#0x200000
    bl malloc
    cbz x0,.Lide_close_bad
    mov x24,x0
    add x22,sp,#64                 // request context
    stp x23,x20,[x22]              // directory, authenticated source
    stp x21,x24,[x22,#16]          // source length, saved override buffer
    mov x9,#-1
    add x10,x24,#0x100000
    stp x9,x10,[x22,#32]           // saved length, read scratch buffer
    add x9,x22,#72
    mov x10,#79
    stp x9,x10,[x22,#48]
    str xzr,[x22,#64]
    add x9,x22,#176
    mov x10,#96
    stp x9,x10,[x22,#152]
    str xzr,[x22,#168]
    mov x0,x22
    mov x1,x20
    mov x2,x21
    add x3,x22,#152
    bl laxis_reader_boot_override
    mov x20,x0
    mov x0,x24
    bl free
    b .Lide_close
.Lroot_error:
    bl __errno
    ldr w9,[x0]
    cmp w9,#4
    b.eq .Lroot_open
    mov x20,#-1
    b .Lrestore
.Lide_error:
    bl __errno
    ldr w9,[x0]
    cmp w9,#4
    b.eq .Lide_open
    cmp w9,#2                      // no ide folder -> no active override
    csetm x20,ne
    mov w0,w22
    bl close
    b .Lrestore
.Lide_close_bad:
    mov x20,#-1
.Lide_close:
    mov w0,w23
    bl close
.Lrestore:
    mov x0,x20
    ldp x23,x24,[sp,#48]
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#352
    ret
.size laxis_boot_apply_at_root, .-laxis_boot_apply_at_root

.global laxis_boot_source_byte
.hidden laxis_boot_source_byte
.type laxis_boot_source_byte,%function
laxis_boot_source_byte:
    ldrb w0,[x0,x1]
    ret
.size laxis_boot_source_byte, .-laxis_boot_source_byte

.global laxis_boot_name_wire
.hidden laxis_boot_name_wire
.type laxis_boot_name_wire,%function
laxis_boot_name_wire:
    str xzr,[x0,#64]
    add x0,x0,#48
    ret
.size laxis_boot_name_wire, .-laxis_boot_name_wire

.global laxis_boot_file
.hidden laxis_boot_file
.type laxis_boot_file,%function
// x0 context, x1 op, x2 leaf-name wire, x3 revision wire.
laxis_boot_file:
    cmp x1,#7
    b.hi .Lbad
    ldr x8,[x2,#16]
    cmp x8,#4
    b.lo .Lbad
    cmp x8,#79
    b.hi .Lbad
    ldr x9,[x2]
    mov x10,#0
.Lleaf:
    ldrb w11,[x9,x10]
    cmp w11,#46
    b.eq .Lleaf_next
    cmp w11,#45
    b.eq .Lleaf_next
    sub w12,w11,#48
    cmp w12,#9
    b.ls .Lleaf_next
    sub w12,w11,#97
    cmp w12,#25
    b.hi .Lbad
.Lleaf_next:
    add x10,x10,#1
    cmp x10,x8
    b.lo .Lleaf
    strb wzr,[x9,x8]
    stp x29,x30,[sp,#-288]!
    mov x29,sp
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    stp x23,x24,[sp,#48]
    stp x25,x26,[sp,#64]
    mov x19,x0
    mov x20,x1
    mov x21,x9
    mov x22,x8
    mov x23,x3
    cbz x20,.Lstatus
    cmp x20,#4
    b.eq .Lwrite_previous
    cmp x20,#5
    b.eq .Lwrite_source
    cmp x20,#7
    b.eq .Lwrite_marker
    ldr x3,[x19,#40]               // scratch for comparisons
    cmp x20,#2
    b.ne .Lread
    ldr x3,[x19,#24]               // preserve exact snapshot independently
.Lread:
    ldr w0,[x19]
    mov x1,x21
    mov x2,x22
    mov x4,#0x100000
    bl laxis_workspace_read
    tbnz x0,#63,.Lfile_bad
    cmp x20,#2
    b.eq .Lremember
    mov x10,x0
    cmp x20,#1
    b.eq .Lsource_compare
    cmp x20,#3
    b.eq .Lprev_compare
    ldr x1,[x23]
    ldr x2,[x23,#16]
    b .Lcompare
.Lsource_compare:
    ldp x1,x2,[x19,#8]
    b .Lcompare
.Lprev_compare:
    ldp x1,x2,[x19,#24]
    tbnz x2,#63,.Lfile_bad
.Lcompare:
    cmp x10,x2
    b.ne .Lfile_zero
    ldr x0,[x19,#40]
    bl memcmp
    cmp w0,#0
    cset x0,eq
    b .Lfile_done
.Lremember:
    str x0,[x19,#32]
    b .Lfile_zero
.Lstatus:
    ldr w0,[x19]
    mov x1,x21
    add x2,sp,#80
    mov w3,#0x100                  // AT_SYMLINK_NOFOLLOW
    bl fstatat
    cbnz w0,.Lstatus_error
    ldr w9,[sp,#96]               // struct stat mode, tested by ABI fixture
    and w9,w9,#0xf000
    cmp w9,#0xa000
    b.eq .Lfile_bad
    cmp w9,#0x8000
    b.ne .Lfile_bad
    mov x0,#1
    b .Lfile_done
.Lstatus_error:
    bl __errno
    ldr w9,[x0]
    cmp w9,#4
    b.eq .Lstatus
    cmp w9,#2
    b.ne .Lfile_bad
    b .Lfile_zero
.Lwrite_previous:
    ldp x23,x24,[x19,#24]
    b .Lwrite
.Lwrite_source:
    ldp x23,x24,[x19,#8]
    b .Lwrite
.Lwrite_marker:
    ldr x24,[x23,#16]
    ldr x23,[x23]
.Lwrite:
    cmp x24,#0x100000
    b.hi .Lfile_bad
    mov w26,wzr
.Ltemp_try:
    bl getpid
    mov w3,w0
    mov w4,w26
    add x0,sp,#80
    mov x1,#64
    adrp x2,.Ltemp_format
    add x2,x2,:lo12:.Ltemp_format
    bl snprintf
    cmp w0,#64
    b.hs .Lfile_bad
.Ltemp_open:
    ldr w0,[x19]
    add x1,sp,#80
    mov w2,#0x80c1                 // O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW
    movk w2,#8,lsl #16
    mov w3,#384                    // 0600
    bl openat
    tbnz w0,#31,.Ltemp_error
    mov w25,w0
.Lwrite_loop:
    cbz x24,.Lsync_file
    mov w0,w25
    mov x1,x23
    mov x2,x24
    bl write
    cbz x0,.Ltemp_close_bad
    tbnz x0,#63,.Lwrite_error
    add x23,x23,x0
    sub x24,x24,x0
    b .Lwrite_loop
.Lwrite_error:
    bl __errno
    ldr w9,[x0]
    cmp w9,#4
    b.eq .Lwrite_loop
    b .Ltemp_close_bad
.Lsync_file:
    mov w0,w25
    bl fsync
    cbnz w0,.Lsync_file_error
    mov w0,w25
    bl close
    cbnz w0,.Ltemp_unlink_bad
    // Backup publication must never replace a file that arrived after probe.
    cmp x20,#4
    b.eq .Lpublish_backup
    // Check destination type immediately before replacement. renameat never
    // writes through a final symlink even if the entry changes after this check.
.Lvalidate_dest:
    ldr w0,[x19]
    mov x1,x21
    add x2,sp,#144
    mov w3,#0x100
    bl fstatat
    cbnz w0,.Ldest_error
    ldr w9,[sp,#160]
    and w9,w9,#0xf000
    cmp w9,#0x8000
    b.ne .Ltemp_unlink_bad
    b .Lreplace
.Ldest_error:
    bl __errno
    ldr w9,[x0]
    cmp w9,#4
    b.eq .Lvalidate_dest
    cmp w9,#2
    b.ne .Ltemp_unlink_bad
    cmp x20,#7                    // only the marker may be absent here
    b.ne .Ltemp_unlink_bad
.Lreplace:
    ldr w0,[x19]
    add x1,sp,#80
    mov w2,w0
    mov x3,x21
    bl renameat
    cbnz w0,.Ltemp_unlink_bad
    b .Lsync_directory
.Lpublish_backup:
    ldr w0,[x19]
    add x1,sp,#80
    mov w2,w0
    mov x3,x21
    mov w4,wzr
    bl linkat
    cbnz w0,.Ltemp_unlink_bad
    bl .Lremove_temp
    cbnz w0,.Lfile_bad
.Lsync_directory:
    ldr w0,[x19]
    bl fsync
    cbz w0,.Lfile_zero
    bl __errno
    ldr w9,[x0]
    cmp w9,#4
    b.eq .Lsync_directory
    b .Lfile_bad
.Lsync_file_error:
    bl __errno
    ldr w9,[x0]
    cmp w9,#4
    b.eq .Lsync_file
.Ltemp_close_bad:
    mov w0,w25
    bl close
.Ltemp_unlink_bad:
    bl .Lremove_temp
    b .Lfile_bad
.Lremove_temp:
    ldr w0,[x19]
    add x1,sp,#80
    mov w2,wzr
    b unlinkat
.Ltemp_error:
    bl __errno
    ldr w9,[x0]
    cmp w9,#4
    b.eq .Ltemp_open
    cmp w9,#17                    // leftover staging file; never reuse it
    b.ne .Lfile_bad
    add w26,w26,#1
    cmp w26,#128
    b.lo .Ltemp_try
.Lfile_bad:
    mov x0,#-1
    b .Lfile_done
.Lfile_zero:
    mov x0,#0
.Lfile_done:
    ldp x25,x26,[sp,#64]
    ldp x23,x24,[sp,#48]
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#288
    ret
.Lbad:
    mov x0,#-1
    ret
.size laxis_boot_file, .-laxis_boot_file

.section .rodata
.Lide: .asciz "ide"
.Ltemp_format: .asciz ".laxis-boot-%d-%u.tmp"
.section .note.GNU-stack,"",%progbits
