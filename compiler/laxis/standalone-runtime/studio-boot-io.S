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

#ifdef LAXIS_ENABLE_STARTER_FILESYSTEM
// Starter publication I/O only. Every path is exactly one bounded component
// under an already-held directory fd. Do not retry without RENAME_NOREPLACE
// or report a post-rename sync failure as an uncommitted operation.
.section .text.laxis_starter_fs,"ax",%progbits
.p2align 2
// x1 = bytes, x2 = length, x3 = 64-byte scratch; x9 = 0 or -EINVAL.
// No pathname handed to Linux is a borrowed, unterminated LAXIS text.
.Lstarter_leaf:
    cbz x1,.Lstarter_bad_leaf
    sub x9,x2,#1
    cmp x9,#62
    b.hi .Lstarter_bad_leaf
    ldrb w9,[x1]
    cmp w9,#46                     // reject "." and "..", not hidden staging names
    b.ne .Lstarter_scan_start
    cmp x2,#1
    b.eq .Lstarter_bad_leaf
    cmp x2,#2
    b.ne .Lstarter_scan_start
    ldrb w9,[x1,#1]
    cmp w9,#46
    b.eq .Lstarter_bad_leaf
.Lstarter_scan_start:
    mov x10,xzr
.Lstarter_scan:
    ldrb w9,[x1,x10]
    sub w11,w9,#97
    cmp w11,#25
    b.ls .Lstarter_byte
    sub w11,w9,#65
    cmp w11,#25
    b.ls .Lstarter_byte
    sub w11,w9,#48
    cmp w11,#9
    b.ls .Lstarter_byte
    cmp w9,#45
    b.eq .Lstarter_byte
    cmp w9,#46
    b.eq .Lstarter_byte
    cmp w9,#95
    b.ne .Lstarter_bad_leaf
.Lstarter_byte:
    strb w9,[x3,x10]
    add x10,x10,#1
    cmp x10,x2
    b.lo .Lstarter_scan
    strb wzr,[x3,x10]
    mov x9,xzr
    ret
.Lstarter_bad_leaf:
    mov x9,#-22
    ret

.macro starter_export name
.global \name
.hidden \name
.type \name,%function
\name:
.endm

// (dirfd, bytes, length): probe returns 0 absent, 1 present (including a
// symlink), or negative errno. Open a directory without following a link;
// mkdir refuses an existing leaf. EEXIST is not success.
starter_export laxis_starter_fs_probe
    mov w4,#0
    b .Lstarter_entry
.size laxis_starter_fs_probe, .-laxis_starter_fs_probe
starter_export laxis_starter_fs_open_dir
    mov w4,#1
    b .Lstarter_entry
.size laxis_starter_fs_open_dir, .-laxis_starter_fs_open_dir
starter_export laxis_starter_fs_mkdir
    mov w4,#2
    b .Lstarter_entry
.size laxis_starter_fs_mkdir, .-laxis_starter_fs_mkdir
starter_export laxis_starter_fs_unlink
    mov w4,#3
    b .Lstarter_entry
.size laxis_starter_fs_unlink, .-laxis_starter_fs_unlink
starter_export laxis_starter_fs_rmdir
    mov w4,#4
    b .Lstarter_entry
.size laxis_starter_fs_rmdir, .-laxis_starter_fs_rmdir
.Lstarter_entry:
    lsr x9,x0,#31
    cbnz x9,.Lstarter_bad_arg
    stp x29,x30,[sp,#-80]!
    add x3,sp,#16
    bl .Lstarter_leaf
    cbnz x9,.Lstarter_entry_bad
    mov x5,x0
    mov x1,x3
    cmp w4,#2
    b.eq .Lstarter_mkdir
    b.hi .Lstarter_unlink
    mov w2,#0x8000                 // O_NOFOLLOW
    movk w2,#8,lsl #16             // O_CLOEXEC
    cbnz w4,.Lstarter_directory
    orr x2,x2,#0x200000            // O_PATH opens the symlink itself
    b .Lstarter_open
.Lstarter_directory:
    orr x2,x2,#0x4000              // O_DIRECTORY
.Lstarter_open:
    mov w8,#56                     // openat
    svc #0
    cmn x0,#4
    b.ne .Lstarter_open_done
    mov x0,x5
    b .Lstarter_open
.Lstarter_open_done:
    cbnz w4,.Lstarter_entry_exit
    cmp x0,#0
    b.lt .Lstarter_probe_error
    mov w8,#57                     // close; Linux consumes fd even on EINTR
    svc #0
    mov x0,#1
    b .Lstarter_entry_exit
.Lstarter_probe_error:
    cmn x0,#2
    b.ne .Lstarter_entry_exit
    mov x0,xzr
    b .Lstarter_entry_exit
.Lstarter_mkdir:
    mov w2,#448                    // 0700
    mov w8,#34
    svc #0
    b .Lstarter_entry_exit
.Lstarter_unlink:
    mov w2,#0
    cmp w4,#4
    b.ne .Lstarter_do_unlink
    mov w2,#0x200                  // AT_REMOVEDIR
.Lstarter_do_unlink:
    mov w8,#35
    svc #0
    b .Lstarter_entry_exit
.Lstarter_entry_bad:
    mov x0,x9
.Lstarter_entry_exit:
    ldp x29,x30,[sp],#80
    ret
.Lstarter_bad_arg:
    mov x0,#-22
    ret

// Descriptor-relative exclusive write of an exact nonempty byte span, then
// file sync. A failed operation can leave a partial private staging leaf;
// the transaction owner decides how to discard it.
starter_export laxis_starter_fs_write
    lsr x9,x0,#31
    cbnz x9,.Lstarter_bad_arg
    cbz x3,.Lstarter_bad_arg
    sub x9,x4,#1
    cmp x9,#0x10000
    b.hs .Lstarter_bad_arg
    stp x29,x30,[sp,#-112]!
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    mov x19,x3
    mov x20,x4
    mov x21,x0
    add x3,sp,#48
    bl .Lstarter_leaf
    cbnz x9,.Lstarter_write_bad
    mov x1,x3
    mov w2,#0x80c1                 // O_NOFOLLOW | O_CREAT | O_EXCL | O_WRONLY
    movk w2,#8,lsl #16             // O_CLOEXEC
    mov w3,#384                    // 0600
.Lstarter_create_file:
    mov x0,x21
    mov w8,#56
    svc #0
    cmn x0,#4
    b.eq .Lstarter_create_file
    tbnz x0,#63,.Lstarter_write_exit
    mov x21,x0
.Lstarter_write_more:
    mov x0,x21
    mov x1,x19
    mov x2,x20
    mov w8,#64                     // write
    svc #0
    cmn x0,#4
    b.eq .Lstarter_write_more
    tbnz x0,#63,.Lstarter_write_close
    cbz x0,.Lstarter_write_zero
    add x19,x19,x0
    subs x20,x20,x0
    b.ne .Lstarter_write_more
    mov x0,x21
    bl laxis_starter_fs_sync
    b .Lstarter_write_close
.Lstarter_write_zero:
    mov x0,#-5
.Lstarter_write_close:
    mov x22,x0
    mov x0,x21
    mov w8,#57
    svc #0
    cbz x22,.Lstarter_write_exit
    mov x0,x22
    b .Lstarter_write_exit
.Lstarter_write_bad:
    mov x0,x9
.Lstarter_write_exit:
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#112
    ret
.size laxis_starter_fs_write, .-laxis_starter_fs_write

// (fd): raw fsync status, retry only interrupted sync.
starter_export laxis_starter_fs_sync
    lsr x9,x0,#31
    cbnz x9,.Lstarter_bad_arg
    mov x5,x0
.Lstarter_sync:
    mov x0,x5
    mov w8,#82
    svc #0
    cmn x0,#4
    b.eq .Lstarter_sync
    ret
.size laxis_starter_fs_sync, .-laxis_starter_fs_sync

// (fd): consume the descriptor once, even on EINTR.
starter_export laxis_starter_fs_close
    lsr x9,x0,#31
    cbnz x9,.Lstarter_bad_arg
    mov w8,#57
    svc #0
    ret
.size laxis_starter_fs_close, .-laxis_starter_fs_close

// (parent fd, staging name bytes and length, destination bytes and length).
// Both names have the same parent. A negative result means no rename; 0 means
// committed and synced; 1 means committed but parent fsync failed.
starter_export laxis_starter_fs_publish
    lsr x9,x0,#31
    cbnz x9,.Lstarter_bad_arg
    stp x29,x30,[sp,#-160]!
    stp x19,x20,[sp,#16]
    mov x19,x0
    mov x20,x3
    add x3,sp,#32
    bl .Lstarter_leaf
    cbnz x9,.Lstarter_publish_bad
    mov x1,x20
    mov x2,x4
    add x3,sp,#96
    bl .Lstarter_leaf
    cbnz x9,.Lstarter_publish_bad
    mov x0,x19
    add x1,sp,#32
    mov x2,x19
    add x3,sp,#96
    mov w4,#1                      // RENAME_NOREPLACE
    mov w8,#276                    // renameat2 on ARM64 Linux
    svc #0
    cbnz x0,.Lstarter_publish_exit
    mov x0,x19
    bl laxis_starter_fs_sync
    cmp x0,#0
    cset x0,ne
    b .Lstarter_publish_exit
.Lstarter_publish_bad:
    mov x0,x9
.Lstarter_publish_exit:
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#160
    ret
.size laxis_starter_fs_publish, .-laxis_starter_fs_publish
// Private compiled transport: (environment, boxed op, boxed fd, a, b).
// Reserve a previously unexposed scalar before I/O, so a successful mkdir,
// open or publish cannot lose its result to a later box allocation.
.section .text.laxis_starter_fs_boxed,"ax",%progbits
.p2align 2
starter_export laxis_starter_fs_boxed
    cbz x0,.Lstarter_box_bad
    stp x29,x30,[sp,#-96]!
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    stp x23,x24,[sp,#48]
    stp x25,x26,[sp,#64]
    ldr x19,[x0]                   // laxis_environment.arena
    cbz x19,.Lstarter_box_fail
    mov x20,x1
    mov x21,x2
    mov x22,x3
    mov x23,x4
    mov x0,x19
    bl laxis_arena_kind
    cmp x0,#3
    b.ne .Lstarter_box_fail
    mov x0,x19
    mov x1,x20
    bl laxis_arena_scalar_payload
    cmp x0,#8
    b.hi .Lstarter_box_fail
    mov x20,x0
    mov x0,x19
    mov x1,x21
    bl laxis_arena_kind
    cmp x0,#3
    b.ne .Lstarter_box_fail
    mov x0,x19
    mov x1,x21
    bl laxis_arena_scalar_payload
    lsr x9,x0,#31
    cbnz x9,.Lstarter_box_fail
    mov x21,x0
    cmp x20,#8
    b.eq .Lstarter_box_close
    mov x0,x19
    mov w1,#3
    mov x2,xzr
    bl laxis_arena_scalar
    tbnz x0,#63,.Lstarter_box_exit
    mov x24,x0
    cmp x20,#6
    b.eq .Lstarter_box_sync
    mov x0,x19
    mov x1,x22
    bl laxis_arena_text_view
    cbz x0,.Lstarter_box_bad_handle
    mov x25,x0
    mov x26,x1
    cmp x20,#5
    b.eq .Lstarter_box_data
    cmp x20,#7
    b.eq .Lstarter_box_data
    mov x0,x21
    mov x1,x25
    mov x2,x26
    cmp x20,#0
    b.eq .Lstarter_box_probe
    cmp x20,#1
    b.eq .Lstarter_box_open
    cmp x20,#2
    b.eq .Lstarter_box_mkdir
    cmp x20,#3
    b.eq .Lstarter_box_unlink
    bl laxis_starter_fs_rmdir
    b .Lstarter_box_set
.Lstarter_box_probe:
    bl laxis_starter_fs_probe
    b .Lstarter_box_set
.Lstarter_box_open:
    bl laxis_starter_fs_open_dir
    b .Lstarter_box_set
.Lstarter_box_mkdir:
    bl laxis_starter_fs_mkdir
    b .Lstarter_box_set
.Lstarter_box_unlink:
    bl laxis_starter_fs_unlink
    b .Lstarter_box_set
.Lstarter_box_data:
    mov x0,x19
    mov x1,x23
    bl laxis_arena_text_view
    cbz x0,.Lstarter_box_bad_handle
    mov x3,x0
    mov x4,x1
    mov x0,x21
    mov x1,x25
    mov x2,x26
    cmp x20,#7
    b.eq .Lstarter_box_publish
    bl laxis_starter_fs_write
    b .Lstarter_box_set
.Lstarter_box_publish:
    bl laxis_starter_fs_publish
    b .Lstarter_box_set
.Lstarter_box_sync:
    mov x0,x21
    bl laxis_starter_fs_sync
    b .Lstarter_box_set
.Lstarter_box_close:
    mov x0,x21
    bl laxis_starter_fs_close
    // Close consumes the descriptor; the finally path never needs errno.
    mov x0,xzr
    b .Lstarter_box_exit
.Lstarter_box_bad_handle:
    mov x0,#-22
.Lstarter_box_set:
    // The reserved i64 record has not escaped to Lisp or the scalar cache.
    add x9,x19,x24,lsl #5
    str x0,[x9,#8]
    mov x0,x24
    b .Lstarter_box_exit
.Lstarter_box_fail:
    mov x0,#-52
.Lstarter_box_exit:
    ldp x25,x26,[sp,#64]
    ldp x23,x24,[sp,#48]
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#96
    ret
.Lstarter_box_bad:
    mov x0,#-52
    ret
.size laxis_starter_fs_boxed, .-laxis_starter_fs_boxed
.purgem starter_export
#endif

.section .note.GNU-stack,"",%progbits
