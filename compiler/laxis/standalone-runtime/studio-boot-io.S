#ifndef LAXIS_STARTER_COMPANION_ONLY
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

#endif  // LAXIS_STARTER_COMPANION_ONLY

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
.Lstarter_open_identity:
    mov w4,#5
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
    cmp w4,#5
    b.eq .Lstarter_identity
    cmp w4,#2
    b.hi .Lstarter_unlink
    mov w2,#0x8000                 // O_NOFOLLOW
    movk w2,#8,lsl #16             // O_CLOEXEC
    cbnz w4,.Lstarter_directory
.Lstarter_identity:
    mov w2,#0x8000
    movk w2,#8,lsl #16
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
    mov x5,xzr
.Lstarter_write_tracked:
    lsr x9,x0,#31
    cbnz x9,.Lstarter_bad_arg
    cbz x3,.Lstarter_bad_arg
    sub x9,x4,#1
    cmp x9,#0x10000
    b.hs .Lstarter_bad_arg
    stp x29,x30,[sp,#-256]!
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    str x5,[sp,#48]
    mov x19,x3
    mov x20,x4
    mov x21,x0
    add x3,sp,#64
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
    ldr x9,[sp,#48]
    cbz x9,.Lstarter_write_more
    mov x10,#1                     // Exclusive create succeeded; identity pending.
    str x10,[x9]
    str x21,[x9,#24]               // Keep the inode pinned until owner drain.
    add x1,sp,#128
    mov w8,#80                     // fstat the actual file descriptor
    svc #0
    cbnz x0,.Lstarter_write_close
    ldr x9,[sp,#48]
    ldp x10,x11,[sp,#128]
    stp x10,x11,[x9,#8]
    mov x10,#2
    str x10,[x9]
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
    ldr x9,[sp,#48]
    cbnz x9,.Lstarter_write_owned
    mov x22,x0
    mov x0,x21
    mov w8,#57
    svc #0
    cbnz x22,.Lstarter_write_primary
    b .Lstarter_write_exit
.Lstarter_write_owned:
    cbnz x0,.Lstarter_write_exit
    mov x10,#3                     // Complete write and file durability.
    str x10,[x9]
    b .Lstarter_write_exit
.Lstarter_write_primary:
    mov x0,x22
    b .Lstarter_write_exit
.Lstarter_write_bad:
    mov x0,x9
.Lstarter_write_exit:
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#256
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
    mov x5,xzr
.Lstarter_publish_tracked:
    lsr x9,x0,#31
    cbnz x9,.Lstarter_bad_arg
    stp x29,x30,[sp,#-176]!
    stp x19,x20,[sp,#16]
    str x5,[sp,#40]
    mov x19,x0
    mov x20,x3
    add x3,sp,#48
    bl .Lstarter_leaf
    cbnz x9,.Lstarter_publish_bad
    mov x1,x20
    mov x2,x4
    add x3,sp,#112
    bl .Lstarter_leaf
    cbnz x9,.Lstarter_publish_bad
    mov x0,x19
    add x1,sp,#48
    mov x2,x19
    add x3,sp,#112
    mov w4,#1                      // RENAME_NOREPLACE
    mov w8,#276                    // renameat2 on ARM64 Linux
    svc #0
    cbnz x0,.Lstarter_publish_exit
    ldr x9,[sp,#40]
    cbz x9,.Lstarter_publish_sync
    mov x10,#2                   // Rename committed: destructor must not unlink the stage name.
    str x10,[x9]
.Lstarter_publish_sync:
    mov x0,x19
    bl laxis_starter_fs_sync
    cmp x0,#0
    cset x0,ne
    cbnz x0,.Lstarter_publish_exit
    ldr x9,[sp,#40]
    cbz x9,.Lstarter_publish_exit
    mov x10,#3                   // Commit and parent sync are confirmed.
    str x10,[x9]
    b .Lstarter_publish_exit
.Lstarter_publish_bad:
    mov x0,x9
.Lstarter_publish_exit:
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#176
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
#ifdef LAXIS_ENABLE_STARTER_OWNER
// Stable prefix offsets of laxis_environment; native fixture asserts them.
.equ starter_env_fd,120
.equ starter_env_dispatch,124
.equ starter_env_device,128
.equ starter_env_inode,136
// The entire copied cleanup plan and journal live outside the Lisp arena.
.equ so_env,0
.equ so_workspace,8
.equ so_parent_fd,16
.equ so_stage_fd,24
.equ so_state,32                 // 0 none; 1 owned; 2 renamed; 3 synced
.equ so_stage_len,40
.equ so_name_len,48
.equ so_parent_len,56
.equ so_folders_count,64
.equ so_rows_count,72
.equ so_stage,80
.equ so_name,144
.equ so_parent,208
.equ so_folders,272
.equ so_rows,624
.equ sf_stride,88
.equ sf_length,0
.equ sf_fd,8
.equ sf_owned,16
.equ sf_name,24
.equ sr_stride,112
.equ sr_folder,0
.equ sr_length,8
.equ sr_state,16                // 0 not created; 1 uncertain; 2 identified; 3 durable
.equ sr_device,24
.equ sr_inode,32
.equ sr_fd,40
.equ sr_name,48
.section .text.laxis_starter_owner,"ax",%progbits
.p2align 2

// (parent fd, component span, pinned fd). The app-owned lock must exclude
// cooperating writers. This check is not authentication against a same-UID
// process racing between the identity check and the filesystem operation.
.Lowner_dir_identity:
    tbnz x3,#63,.Lowner_stale
    stp x29,x30,[sp,#-304]!
    stp x19,x20,[sp,#16]
    mov x19,x3
    bl laxis_starter_fs_open_dir
    tbnz x0,#63,.Lowner_dir_stale
    mov x20,x0
    add x1,sp,#48
    mov w8,#80
    svc #0
    cbnz x0,.Lowner_dir_close_stale
    mov x0,x19
    add x1,sp,#176
    mov w8,#80
    svc #0
    cbnz x0,.Lowner_dir_close_stale
    ldp x9,x10,[sp,#48]
    ldp x11,x12,[sp,#176]
    cmp x9,x11
    ccmp x10,x12,#0,eq
    b.ne .Lowner_dir_close_stale
    mov x0,x20
    bl laxis_starter_fs_close
    mov x0,xzr
    b .Lowner_dir_exit
.Lowner_dir_close_stale:
    mov x0,x20
    bl laxis_starter_fs_close
.Lowner_dir_stale:
    mov x0,#-50
.Lowner_dir_exit:
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#304
    ret

.Lowner_stale:
    mov x0,#-50
    ret
.Lowner_bad:
    mov x0,#-22
    ret

starter_export laxis_starter_owner_current
    cbz x0,.Lowner_stale
    stp x29,x30,[sp,#-160]!
    stp x19,x20,[sp,#16]
    mov x19,x0
    ldr x20,[x19,#so_env]
    ldr w9,[x20,#starter_env_dispatch]
    cmp w9,#2
    b.ne .Lowner_current_stale
    ldr x0,[x19,#so_workspace]
    ldr w9,[x20,#starter_env_fd]
    sub w9,w9,#1
    cmp x9,x0
    b.ne .Lowner_current_stale
    add x1,sp,#32
    mov w8,#80
    svc #0
    cbnz x0,.Lowner_current_stale
    ldp x9,x10,[sp,#32]
    ldp x11,x12,[x20,#starter_env_device]
    cmp x9,x11
    ccmp x10,x12,#0,eq
    b.ne .Lowner_current_stale
    ldr x0,[x19,#so_workspace]
    add x1,x19,#so_parent
    ldr x2,[x19,#so_parent_len]
    ldr x3,[x19,#so_parent_fd]
    bl .Lowner_dir_identity
    b .Lowner_current_exit
.Lowner_current_stale:
    mov x0,#-50
.Lowner_current_exit:
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#160
    ret
.size laxis_starter_owner_current, .-laxis_starter_owner_current

starter_export laxis_starter_owner_parent_fd
    ldr x0,[x0,#so_parent_fd]
    ret
.size laxis_starter_owner_parent_fd, .-laxis_starter_owner_parent_fd

// The stage is owned immediately after exclusive mkdir, before opening it.
starter_export laxis_starter_owner_begin
    stp x29,x30,[sp,#-32]!
    str x19,[sp,#16]
    mov x19,x0
    ldr x9,[x19,#so_state]
    cbnz x9,.Lowner_begin_busy
    bl laxis_starter_owner_current
    cbnz x0,.Lowner_begin_exit
    ldr x0,[x19,#so_parent_fd]
    add x1,x19,#so_stage
    ldr x2,[x19,#so_stage_len]
    bl laxis_starter_fs_mkdir
    cbnz x0,.Lowner_begin_exit
    mov x9,#1
    str x9,[x19,#so_state]
    ldr x0,[x19,#so_parent_fd]
    add x1,x19,#so_stage
    ldr x2,[x19,#so_stage_len]
    bl laxis_starter_fs_open_dir
    tbnz x0,#63,.Lowner_begin_exit
    str x0,[x19,#so_stage_fd]
    b .Lowner_begin_exit
.Lowner_begin_busy:
    mov x0,#-50
.Lowner_begin_exit:
    ldr x19,[sp,#16]
    ldp x29,x30,[sp],#32
    ret
.size laxis_starter_owner_begin, .-laxis_starter_owner_begin

.Lowner_stage_current:
    mov x9,x0
    ldr x0,[x9,#so_parent_fd]
    add x1,x9,#so_stage
    ldr x2,[x9,#so_stage_len]
    ldr x3,[x9,#so_stage_fd]
    b .Lowner_dir_identity

// (stage fd, folder-record). Verify the held folder and return its fd.
.Lowner_verify_folder:
    stp x29,x30,[sp,#-32]!
    str x19,[sp,#16]
    mov x19,x1
    ldr x3,[x19,#sf_fd]
    ldr x2,[x19,#sf_length]
    add x1,x19,#sf_name
    bl .Lowner_dir_identity
    cbnz x0,.Lowner_verify_folder_exit
    ldr x0,[x19,#sf_fd]
.Lowner_verify_folder_exit:
    ldr x19,[sp,#16]
    ldp x29,x30,[sp],#32
    ret

// (scope, row-record) -> pinned parent or failure. Does not create anything.
.Lowner_row_parent:
    ldr x9,[x1,#sr_folder]
    mov x11,x0
    ldr x0,[x11,#so_stage_fd]
    tbnz x9,#63,.Lowner_row_root
    add x1,x11,#so_folders
    mov x10,#sf_stride
    madd x1,x9,x10,x1
    b .Lowner_verify_folder
.Lowner_row_root:
    ret

// (scope, row index, bytes, byte count). The raw exclusive write records
// actual creation and the opened inode before calling write or fsync.
starter_export laxis_starter_owner_write_row
    stp x29,x30,[sp,#-80]!
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    stp x23,x24,[sp,#48]
    mov x19,x0
    mov x22,x2
    mov x23,x3
    ldr x9,[x19,#so_state]
    cmp x9,#1
    b.ne .Lowner_write_bad
    ldr x9,[x19,#so_rows_count]
    cmp x1,x9
    b.hs .Lowner_write_bad
    add x20,x19,#so_rows
    mov x9,#sr_stride
    madd x20,x1,x9,x20
    ldr x9,[x20,#sr_state]
    cbnz x9,.Lowner_write_bad
    bl laxis_starter_owner_current
    cbnz x0,.Lowner_write_exit
    mov x0,x19
    bl .Lowner_stage_current
    cbnz x0,.Lowner_write_exit
    ldr x24,[x19,#so_stage_fd]
    ldr x9,[x20,#sr_folder]
    tbnz x9,#63,.Lowner_write_leaf
    add x21,x19,#so_folders
    mov x10,#sf_stride
    madd x21,x9,x10,x21
    ldr x9,[x21,#sf_owned]
    cbnz x9,.Lowner_write_check_folder
    mov x0,x24
    add x1,x21,#sf_name
    ldr x2,[x21,#sf_length]
    bl laxis_starter_fs_mkdir
    cbnz x0,.Lowner_write_exit
    mov x9,#1
    str x9,[x21,#sf_owned]
    mov x0,x24
    add x1,x21,#sf_name
    ldr x2,[x21,#sf_length]
    bl laxis_starter_fs_open_dir
    tbnz x0,#63,.Lowner_write_exit
    str x0,[x21,#sf_fd]
.Lowner_write_check_folder:
    mov x0,x24
    mov x1,x21
    bl .Lowner_verify_folder
    tbnz x0,#63,.Lowner_write_exit
    mov x24,x0
.Lowner_write_leaf:
    mov x0,x24
    add x1,x20,#sr_name
    ldr x2,[x20,#sr_length]
    mov x3,x22
    mov x4,x23
    add x5,x20,#sr_state
    bl .Lstarter_write_tracked
    b .Lowner_write_exit
.Lowner_write_bad:
    mov x0,#-50
.Lowner_write_exit:
    ldp x23,x24,[sp,#48]
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#80
    ret
.size laxis_starter_owner_write_row, .-laxis_starter_owner_write_row

// (parent fd, row-record). Refuse a recreated or otherwise unverified leaf.
.Lowner_file_identity:
    stp x29,x30,[sp,#-176]!
    stp x19,x20,[sp,#16]
    mov x19,x1
    ldr x9,[x19,#sr_state]
    cmp x9,#2
    b.lo .Lowner_file_stale
    add x1,x19,#sr_name
    ldr x2,[x19,#sr_length]
    bl .Lstarter_open_identity
    tbnz x0,#63,.Lowner_file_exit
    mov x20,x0
    add x1,sp,#48
    mov w8,#80
    svc #0
    cbnz x0,.Lowner_file_close_stale
    ldp x9,x10,[sp,#48]
    ldp x11,x12,[x19,#sr_device]
    cmp x9,x11
    ccmp x10,x12,#0,eq
    b.ne .Lowner_file_close_stale
    mov x0,x20
    bl laxis_starter_fs_close
    mov x0,xzr
    b .Lowner_file_exit
.Lowner_file_close_stale:
    mov x0,x20
    bl laxis_starter_fs_close
.Lowner_file_stale:
    mov x0,#-50
.Lowner_file_exit:
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#176
    ret

starter_export laxis_starter_owner_publish
    stp x29,x30,[sp,#-64]!
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    mov x19,x0
    ldr x9,[x19,#so_state]
    cmp x9,#1
    b.ne .Lowner_publish_stale
    bl laxis_starter_owner_current
    cbnz x0,.Lowner_publish_exit
    mov x0,x19
    bl .Lowner_stage_current
    cbnz x0,.Lowner_publish_exit
    add x20,x19,#so_rows
    ldr x21,[x19,#so_rows_count]
.Lowner_check_commit_row:
    ldr x9,[x20,#sr_state]
    cmp x9,#3
    b.ne .Lowner_publish_stale
    mov x0,x19
    mov x1,x20
    bl .Lowner_row_parent
    tbnz x0,#63,.Lowner_publish_exit
    mov x22,x0
    mov x1,x20
    bl .Lowner_file_identity
    cbnz x0,.Lowner_publish_exit
    mov x0,x22
    bl laxis_starter_fs_sync
    cbnz x0,.Lowner_publish_exit
    add x20,x20,#sr_stride
    subs x21,x21,#1
    b.ne .Lowner_check_commit_row
    ldr x0,[x19,#so_stage_fd]
    bl laxis_starter_fs_sync
    cbnz x0,.Lowner_publish_exit
    mov x0,x19
    bl laxis_starter_owner_current
    cbnz x0,.Lowner_publish_exit
    mov x0,x19
    bl .Lowner_stage_current
    cbnz x0,.Lowner_publish_exit
    ldr x0,[x19,#so_parent_fd]
    add x1,x19,#so_stage
    ldr x2,[x19,#so_stage_len]
    add x3,x19,#so_name
    ldr x4,[x19,#so_name_len]
    add x5,x19,#so_state
    bl .Lstarter_publish_tracked
    b .Lowner_publish_exit
.Lowner_publish_stale:
    mov x0,#-50
.Lowner_publish_exit:
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#64
    ret
.size laxis_starter_owner_publish, .-laxis_starter_owner_publish

.macro owner_note_error
    cmn x0,#2
    csel x0,xzr,x0,eq
    cmp x22,#0
    csel x22,x0,x22,eq
.endm
.Lowner_discard:
    ldr x9,[x0,#so_state]
    cmp x9,#1
    b.ne .Lowner_discard_skip
    stp x29,x30,[sp,#-64]!
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    str x23,[sp,#48]
    mov x19,x0
    mov x22,xzr
    bl .Lowner_stage_current
    cbnz x0,.Lowner_discard_exit
    add x20,x19,#so_rows
    ldr x21,[x19,#so_rows_count]
.Lowner_remove_owned_file:
    ldr x9,[x20,#sr_state]
    cbz x9,.Lowner_cleanup_next_file
    mov x0,x19
    mov x1,x20
    bl .Lowner_row_parent
    tbnz x0,#63,.Lowner_cleanup_note_file
    mov x23,x0
    mov x1,x20
    bl .Lowner_file_identity
    cbnz x0,.Lowner_cleanup_note_file
    mov x0,x23
    add x1,x20,#sr_name
    ldr x2,[x20,#sr_length]
    bl laxis_starter_fs_unlink
.Lowner_cleanup_note_file:
    owner_note_error
.Lowner_cleanup_next_file:
    add x20,x20,#sr_stride
    subs x21,x21,#1
    b.ne .Lowner_remove_owned_file
    add x20,x19,#so_folders
    ldr x21,[x19,#so_folders_count]
    cbz x21,.Lowner_cleanup_stage
.Lowner_cleanup_owned_folder:
    ldr x9,[x20,#sf_owned]
    cbz x9,.Lowner_cleanup_next_folder
    ldr x0,[x19,#so_stage_fd]
    mov x1,x20
    bl .Lowner_verify_folder
    tbnz x0,#63,.Lowner_cleanup_note_folder
    ldr x0,[x19,#so_stage_fd]
    add x1,x20,#sf_name
    ldr x2,[x20,#sf_length]
    bl laxis_starter_fs_rmdir
.Lowner_cleanup_note_folder:
    owner_note_error
.Lowner_cleanup_next_folder:
    add x20,x20,#sf_stride
    subs x21,x21,#1
    b.ne .Lowner_cleanup_owned_folder
.Lowner_cleanup_stage:
    mov x0,x19
    bl .Lowner_stage_current
    owner_note_error
    cbnz x0,.Lowner_discard_note
    ldr x0,[x19,#so_parent_fd]
    add x1,x19,#so_stage
    ldr x2,[x19,#so_stage_len]
    bl laxis_starter_fs_rmdir
    owner_note_error
.Lowner_discard_note:
    mov x0,x22
.Lowner_discard_exit:
    ldr x23,[sp,#48]
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#64
    ret
.Lowner_discard_skip:
    mov x0,xzr
    ret
.purgem owner_note_error

// (scope, build-owned plan). Layout: parent byte span, folder count, row
// count, four folder byte spans, four (folder index, leaf byte span) rows.
// Each span is (const void* bytes, int64_t length). Index -1 means root.
// The compiled LAXIS caller validates the plan first; copy every bounded
// component into the stack journal before opening or modifying anything.
.Lowner_snapshot:
    cbz x1,.Lowner_bad
    stp x29,x30,[sp,#-64]!
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    str x23,[sp,#48]
    mov x19,x0
    mov x20,x1
    ldp x21,x22,[x20,#16]
    cmp x21,#4
    b.hi .Lowner_snapshot_bad
    sub x9,x22,#1
    cmp x9,#3
    b.hi .Lowner_snapshot_bad
    stp x21,x22,[x19,#so_folders_count]
    ldp x1,x2,[x20]
    add x3,x19,#so_parent
    bl .Lstarter_leaf
    cbnz x9,.Lowner_snapshot_bad
    str x2,[x19,#so_parent_len]
    add x20,x20,#32
    add x23,x19,#so_folders
    cbz x21,.Lowner_snapshot_rows
.Lowner_snapshot_folder:
    ldp x1,x2,[x20],#16
    add x3,x23,#sf_name
    bl .Lstarter_leaf
    cbnz x9,.Lowner_snapshot_bad
    mov x9,#-1
    stp x2,x9,[x23,#sf_length]
    str xzr,[x23,#sf_owned]
    add x23,x23,#sf_stride
    subs x21,x21,#1
    b.ne .Lowner_snapshot_folder
.Lowner_snapshot_rows:
    ldr x21,[x19,#so_folders_count]
    // input points immediately after used folders; skip to the fixed row array.
    mov x9,#4
    sub x9,x9,x21
    add x20,x20,x9,lsl #4
    add x23,x19,#so_rows
.Lowner_snapshot_row:
    ldr x9,[x20],#8
    cmn x9,#1
    b.eq .Lowner_snapshot_row_valid
    cmp x9,x21
    b.hs .Lowner_snapshot_bad
.Lowner_snapshot_row_valid:
    str x9,[x23,#sr_folder]
    ldp x1,x2,[x20],#16
    add x3,x23,#sr_name
    bl .Lstarter_leaf
    cbnz x9,.Lowner_snapshot_bad
    stp x2,xzr,[x23,#sr_length]
    stp xzr,xzr,[x23,#sr_device]
    mov x9,#-1
    str x9,[x23,#sr_fd]
    add x23,x23,#sr_stride
    subs x22,x22,#1
    b.ne .Lowner_snapshot_row
    mov x0,xzr
    b .Lowner_snapshot_exit
.Lowner_snapshot_bad:
    mov x0,#-22
.Lowner_snapshot_exit:
    ldr x23,[sp,#48]
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#64
    ret

// (env, stage bytes, stage length, destination bytes, destination length,
// build-owned callback(scope,opaque), opaque, receipt, build-owned plan).
// Receipt (88 bytes): cleanup errno, publication state, retained stage length,
// 64 bytes for retained stage name. Receipt survives arena exhaustion, not
// process death. Preserve it for authorized inspection, never delete by name.
starter_export laxis_starter_owner_scope
    cbz x7,.Lowner_bad
    stp xzr,xzr,[x7]
    stp xzr,xzr,[x7,#16]
    cbz x0,.Lowner_bad
    cbz x5,.Lowner_bad
    ldr x11,[sp]                  // ninth AAPCS64 argument
    sub sp,sp,#1168
    stp x29,x30,[sp]
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    stp x23,x24,[sp,#48]
    stp x25,x26,[sp,#64]
    str x11,[sp,#80]
    add x19,sp,#96
    mov x20,x5
    mov x21,x6
    mov x22,x7
    mov x23,x3
    mov x24,x4
    str x0,[x19,#so_env]
    ldr w9,[x0,#starter_env_fd]
    cbz w9,.Lowner_scope_stale
    sub w9,w9,#1
    str x9,[x19,#so_workspace]
    mov x9,#-1
    str x9,[x19,#so_stage_fd]
    str xzr,[x19,#so_state]
    str x2,[x19,#so_stage_len]
    str x24,[x19,#so_name_len]
    add x3,x19,#so_stage
    bl .Lstarter_leaf
    cbnz x9,.Lowner_scope_bad
    mov x1,x23
    mov x2,x24
    add x3,x19,#so_name
    bl .Lstarter_leaf
    cbnz x9,.Lowner_scope_bad
    ldr x9,[x19,#so_stage_len]
    cmp x9,x24
    b.ne .Lowner_scope_snapshot
    add x0,x19,#so_stage
    mov x1,x3
    mov x2,x24
    bl memcmp
    cbz w0,.Lowner_scope_bad       // Never stage under the target name.
.Lowner_scope_snapshot:
    mov x0,x19
    ldr x1,[sp,#80]
    bl .Lowner_snapshot
    cbnz x0,.Lowner_scope_exit
    ldr x0,[x19,#so_workspace]
    add x1,x19,#so_parent
    ldr x2,[x19,#so_parent_len]
    bl laxis_starter_fs_open_dir
    tbnz x0,#63,.Lowner_scope_exit
    str x0,[x19,#so_parent_fd]
    mov x0,x19
    bl laxis_starter_owner_current
    mov x23,x0
    cbnz x0,.Lowner_scope_close_parent
    mov x0,x19
    mov x1,x21
    blr x20
    mov x23,x0
    mov x0,x19
    bl .Lowner_discard
    str x0,[x22]
    cbz x0,.Lowner_scope_set_receipt_state
    ldr x9,[x19,#so_stage_len]
    str x9,[x22,#16]
    mov x10,xzr
    add x11,x19,#so_stage
    add x12,x22,#24
.Lowner_retained_name:
    ldrb w13,[x11,x10]
    strb w13,[x12,x10]
    add x10,x10,#1
    cmp x10,x9
    b.ls .Lowner_retained_name
.Lowner_scope_set_receipt_state:
    ldr x9,[x19,#so_state]
    cmp x9,#2
    csel x9,x9,xzr,hs
    str x9,[x22,#8]
    ldr x25,[x19,#so_rows_count]
    add x26,x19,#so_rows
.Lowner_close_row_fd:
    ldr x0,[x26,#sr_fd]
    tbnz x0,#63,.Lowner_close_next_row
    bl laxis_starter_fs_close
.Lowner_close_next_row:
    add x26,x26,#sr_stride
    subs x25,x25,#1
    b.ne .Lowner_close_row_fd
    ldr x25,[x19,#so_folders_count]
    add x26,x19,#so_folders
    cbz x25,.Lowner_close_stage_fd
.Lowner_close_folder_fd:
    ldr x0,[x26,#sf_fd]
    tbnz x0,#63,.Lowner_close_next_fd
    bl laxis_starter_fs_close
.Lowner_close_next_fd:
    add x26,x26,#sf_stride
    subs x25,x25,#1
    b.ne .Lowner_close_folder_fd
.Lowner_close_stage_fd:
    ldr x0,[x19,#so_stage_fd]
    tbnz x0,#63,.Lowner_scope_close_parent
    bl laxis_starter_fs_close
.Lowner_scope_close_parent:
    ldr x0,[x19,#so_parent_fd]
    bl laxis_starter_fs_close
    mov x0,x23
    b .Lowner_scope_exit
.Lowner_scope_stale:
    mov x0,#-50
    b .Lowner_scope_exit
.Lowner_scope_bad:
    mov x0,#-22
.Lowner_scope_exit:
    ldp x25,x26,[sp,#64]
    ldp x23,x24,[sp,#48]
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp]
    add sp,sp,#1168
    ret
.size laxis_starter_owner_scope, .-laxis_starter_owner_scope

#ifdef LAXIS_ENABLE_STARTER_OWNER_BRIDGE
// The opt-in Studio target links one private, compiled preparation function.
// The caller supplies raw receipt storage for this invocation; no guest
// value or pointer is accepted as authority. This entry must be used only
// during the real, serialized Studio owner dispatch, never from a guest.
.equ sb_plan, 112
.equ sb_ops, 304
.equ sb_target, 560
.equ sb_stage, 576
.equ sb_count, 592

// Batch interpreter for four private descriptor transport operations. The
// order and row contents are selected by the separately compiled LAXIS plan.
.Lstarter_bridge_batch:
    sub sp,sp,#64
    stp x29,x30,[sp]
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    mov x19,x0
    mov x20,x1
    add x21,x20,#sb_ops
    ldr x22,[x20,#sb_count]
.Lstarter_batch_next:
    ldr x9,[x21]
    cmp x9,#1
    b.eq .Lstarter_batch_begin
    cmp x9,#2
    b.eq .Lstarter_batch_write
    cmp x9,#3
    b.eq .Lstarter_batch_publish
    mov x0,x19
    bl laxis_starter_owner_parent_fd
    add x9,x20,#sb_target
    ldp x1,x2,[x9]
    bl laxis_starter_fs_probe
    cmp x0,#1
    b.ne .Lstarter_batch_checked
    mov x0,#-17
    b .Lstarter_batch_checked
.Lstarter_batch_begin:
    mov x0,x19
    bl laxis_starter_owner_begin
    cmp x0,#0
    csel x0,xzr,x0,ge
    b .Lstarter_batch_checked
.Lstarter_batch_write:
    mov x0,x19
    ldr x1,[x21,#8]
    ldp x2,x3,[x21,#16]
    bl laxis_starter_owner_write_row
    b .Lstarter_batch_checked
.Lstarter_batch_publish:
    mov x0,x19
    bl laxis_starter_owner_publish
    b .Lstarter_batch_done
.Lstarter_batch_checked:
    cbnz x0,.Lstarter_batch_done
    add x21,x21,#32
    subs x22,x22,#1
    b.ne .Lstarter_batch_next
    mov x0,#-22                  // A script cannot silently omit publication.
.Lstarter_batch_done:
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp]
    add sp,sp,#64
    ret

// env, &argument-handle, count=1, &receipt[88], &transport-status.
// A rejected LAXIS packet is returned unchanged with transport status 1.
// An accepted packet returns nil; only the raw status/receipt describes
// effects. The compiled operation plan never escapes this function.
// Negative compiler/transport status is preserved through cleanup.
starter_export laxis_starter_bridge_dispatch
    mov x5,xzr
    b .Lstarter_bridge_entry
#ifdef LAXIS_ENABLE_STARTER_JOURNAL_COMPOSITE
.Lstarter_bridge_packet:
    mov x5,#1
.Lstarter_bridge_entry:
#else
.Lstarter_bridge_entry:
#endif
    cbz x3,.Lowner_bad
    cbz x4,.Lowner_bad
    stp xzr,xzr,[x3]
    stp xzr,xzr,[x3,#16]
    mov x9,#-22
    str x9,[x4]
    cbz x0,.Lowner_bad
    cbz x1,.Lowner_bad
    cmp x2,#1
    b.ne .Lowner_bad
    sub sp,sp,#624
    stp x29,x30,[sp,#16]
    stp x19,x20,[sp,#32]
    stp x21,x22,[sp,#48]
    stp x23,x24,[sp,#64]
    stp x25,x26,[sp,#80]
    stp x27,x28,[sp,#96]
    mov x19,x0
    ldr x20,[x0]
    mov x21,x3
    mov x22,x4
    cbnz x5,.Lstarter_bridge_use_packet
    bl laxis_aot_starter_native_request
    b .Lstarter_bridge_have_packet
.Lstarter_bridge_use_packet:
    mov x0,x1
.Lstarter_bridge_have_packet:
    mov x23,x0
    tbnz x0,#63,.Lstarter_bridge_finish
    mov x1,x23
    mov x0,x20
    bl laxis_arena_car
    mov x1,x0
    mov x0,x20
    bl laxis_arena_scalar_payload
    cmp x0,#1
    b.ne .Lstarter_bridge_declined
    mov x1,x23
    mov x0,x20
    bl laxis_arena_cdr
    mov x24,x0
    mov x1,x24
    mov x0,x20
    bl laxis_arena_car
    mov x25,x0                    // layout list
    mov x1,x24
    mov x0,x20
    bl laxis_arena_cdr
    mov x26,x0                    // outer operations tail
    // Layout authority has already been validated by the compiled planner.
    // Decode its spans and counts into the existing, bounded scope ABI.
.macro bridge_pop reg
    mov x0,x20
    mov x1,\reg
    bl laxis_arena_car
    tbnz x0,#63,.Lstarter_bridge_malformed
    mov x28,x0
    mov x0,x20
    mov x1,\reg
    bl laxis_arena_cdr
    tbnz x0,#63,.Lstarter_bridge_malformed
    mov \reg,x0
.endm
.macro bridge_span reg, off
    bridge_pop \reg
    mov x0,x20
    mov x1,x28
    bl laxis_arena_text_view
    cbz x0,.Lstarter_bridge_malformed
    add x9,sp,#\off
    stp x0,x1,[x9]
.endm
    bridge_pop x25                // leading true marker
    bridge_span x25,sb_plan
    bridge_span x25,sb_stage
    bridge_span x25,sb_target
    bridge_pop x25
    mov x24,x28                  // folder list
    mov x27,xzr
.Lstarter_bridge_folders:
    cbz x24,.Lstarter_bridge_folders_done
    cmp x27,#4
    b.hs .Lstarter_bridge_malformed
    bridge_pop x24
    mov x0,x20
    mov x1,x28
    bl laxis_arena_text_view
    cbz x0,.Lstarter_bridge_malformed
    add x9,sp,#sb_plan+32
    add x9,x9,x27,lsl #4
    stp x0,x1,[x9]
    add x27,x27,#1
    b .Lstarter_bridge_folders
.Lstarter_bridge_folders_done:
    str x27,[sp,#sb_plan+16]
    bridge_pop x25
    cbnz x25,.Lstarter_bridge_malformed
    mov x24,x28                  // planned physical rows
    mov x27,xzr
.Lstarter_bridge_rows:
    cbz x24,.Lstarter_bridge_rows_done
    cmp x27,#4
    b.hs .Lstarter_bridge_malformed
    bridge_pop x24
    mov x25,x28
    bridge_pop x25
    mov x1,x28
    mov x0,x20
    bl laxis_arena_kind
    cmp x0,#3
    b.ne .Lstarter_bridge_malformed
    mov x1,x28
    mov x0,x20
    bl laxis_arena_scalar_payload
    add x9,x27,x27,lsl #1
    add x10,sp,#sb_plan+96
    str x0,[x10,x9,lsl #3]
    bridge_pop x25
    cbnz x25,.Lstarter_bridge_malformed
    mov x1,x28
    mov x0,x20
    bl laxis_arena_text_view
    cbz x0,.Lstarter_bridge_malformed
    add x9,x27,x27,lsl #1
    add x10,sp,#sb_plan+104
    add x10,x10,x9,lsl #3
    stp x0,x1,[x10]
    add x27,x27,#1
    b .Lstarter_bridge_rows
.Lstarter_bridge_rows_done:
    cbz x27,.Lstarter_bridge_malformed
    str x27,[sp,#sb_plan+24]
    bridge_pop x26
    cbnz x26,.Lstarter_bridge_malformed
    mov x24,x28                  // LAXIS-provided transport program
    mov x27,xzr
.Lstarter_bridge_ops:
    cbz x24,.Lstarter_bridge_ops_done
    cmp x27,#8
    b.hs .Lstarter_bridge_malformed
    bridge_pop x24
    mov x25,x28
    bridge_pop x25
    mov x0,x20
    mov x1,x28
    bl laxis_arena_scalar_payload
    cmp x0,#3
    b.hi .Lstarter_bridge_malformed
    b.ne .Lstarter_bridge_op_append
    cbnz x24,.Lstarter_bridge_malformed
.Lstarter_bridge_op_append:
    add x9,sp,#sb_ops
    add x9,x9,x27,lsl #5
    str x0,[x9]
    cmp x0,#2
    b.ne .Lstarter_bridge_op_arity
    bridge_pop x25
    mov x0,x20
    mov x1,x28
    bl laxis_arena_scalar_payload
    ldr x9,[sp,#sb_plan+24]
    cmp x0,x9
    b.hs .Lstarter_bridge_malformed
    add x9,sp,#sb_ops
    add x9,x9,x27,lsl #5
    str x0,[x9,#8]
    bridge_pop x25
    mov x0,x20
    mov x1,x28
    bl laxis_arena_text_view
    cbz x0,.Lstarter_bridge_malformed
    add x9,sp,#sb_ops
    add x9,x9,x27,lsl #5
    stp x0,x1,[x9,#16]
.Lstarter_bridge_op_arity:
    cbnz x25,.Lstarter_bridge_malformed
    add x27,x27,#1
    b .Lstarter_bridge_ops
.Lstarter_bridge_ops_done:
    cbz x27,.Lstarter_bridge_malformed
    sub x9,x27,#1
    add x10,sp,#sb_ops
    add x10,x10,x9,lsl #5
    ldr x10,[x10]
    cmp x10,#3
    b.ne .Lstarter_bridge_malformed
    str x27,[sp,#sb_count]
    add x9,sp,#sb_plan
    str x9,[sp]                  // raw scope's ninth AAPCS64 argument
    mov x0,x19
    add x9,sp,#sb_target
    ldp x3,x4,[x9]
    ldp x1,x2,[x9,#16]
    adr x5,.Lstarter_bridge_batch
    mov x6,sp
    mov x7,x21
    bl laxis_starter_owner_scope
    str x0,[x22]                 // status is independent of the value arena
    mov x0,xzr
    b .Lstarter_bridge_return
.Lstarter_bridge_declined:
    mov x9,#1
    str x9,[x22]
    mov x0,x23
    b .Lstarter_bridge_return
.Lstarter_bridge_malformed:
    mov x0,#-22
.Lstarter_bridge_finish:
    str x0,[x22]
.Lstarter_bridge_return:
    ldp x27,x28,[sp,#96]
    ldp x25,x26,[sp,#80]
    ldp x23,x24,[sp,#64]
    ldp x21,x22,[sp,#48]
    ldp x19,x20,[sp,#32]
    ldp x29,x30,[sp,#16]
    add sp,sp,#624
    ret
.purgem bridge_pop
.purgem bridge_span
.size laxis_starter_bridge_dispatch, .-laxis_starter_bridge_dispatch
#endif
#endif
#ifdef LAXIS_ENABLE_STARTER_JOURNAL_IO
#ifdef LAXIS_ENABLE_STARTER_INTENT_DIGEST
// Copies a canonical, already validated owner text into checked word slots,
// runs the LAXIS-owned SHA kernel and boxes 64 lowercase digest characters.
// The compiler admits callers only in the explicit trusted profile.
.p2align 2
starter_export laxis_native_starter_intent_sha256
    cbz x0,.Lstarter_bad_arg
    sub sp,sp,#4096
    sub sp,sp,#4096
    sub sp,sp,#4096
    stp x29,x30,[sp]
    stp x19,x20,[sp,#16]
    mov x19,x0
    ldr x0,[x19]
    bl laxis_arena_text_view
    cbz x0,.Lstarter_intent_bad
    sub x9,x1,#1
    cmp x9,#1280
    b.hs .Lstarter_intent_bad
    mov x20,x1
    add x9,sp,#112
    mov x10,xzr
.Lstarter_intent_copy:
    ldrb w11,[x0,x10]
    str x11,[x9,x10,lsl #3]
    add x10,x10,#1
    cmp x10,x20
    b.lo .Lstarter_intent_copy
    add x0,sp,#112
    mov x1,x20
    add x2,sp,#8192
    add x2,x2,#2160
    add x3,x2,#640
    bl laxis_reader_request_sha256_words
    cbnz x0,.Lstarter_intent_exit
    add x9,sp,#8192
    add x9,x9,#2800
    add x10,sp,#48
    mov x11,xzr
.Lstarter_intent_word:
    ldr x12,[x9,x11,lsl #3]
    mov x13,#28
.Lstarter_intent_digit:
    lsrv x14,x12,x13
    and w14,w14,#15
    cmp w14,#9
    mov w15,#48
    mov w16,#87
    csel w15,w15,w16,ls
    add w14,w14,w15
    strb w14,[x10],#1
    subs x13,x13,#4
    b.pl .Lstarter_intent_digit
    add x11,x11,#1
    cmp x11,#8
    b.lo .Lstarter_intent_word
    mov x0,x19
    add x1,sp,#48
    mov x2,#64
    bl laxis_native_startup_literal_text
    b .Lstarter_intent_exit
.Lstarter_intent_bad:
    mov x0,#-52
.Lstarter_intent_exit:
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp]
    add sp,sp,#4096
    add sp,sp,#4096
    add sp,sp,#4096
    ret
.size laxis_native_starter_intent_sha256, .-laxis_native_starter_intent_sha256

#endif
// The trusted owner may mint an operation ID *before* admitting a project
// effect. No guest input, process ID, time, fallback, or filesystem path
// participates. Bytes are returned only after all kernel entropy arrives.
// (destination, capacity=32) -> 0 or -errno. No trailing NUL is written.
starter_export laxis_starter_journal_mint_id
    cbz x0,.Lstarter_bad_arg
    cmp x1,#32
    b.ne .Lstarter_bad_arg
    stp x29,x30,[sp,#-64]!
    stp x19,x20,[sp,#16]
    mov x19,x0
    mov x20,xzr
.Ljournal_id_random:
    add x0,sp,#32
    add x0,x0,x20
    mov x1,#16
    sub x1,x1,x20
    mov w2,#1                    // GRND_NONBLOCK; no weak fallback
    mov w8,#278                  // Linux ARM64 getrandom
    svc #0
    cmn x0,#4                    // retry interrupted reads only
    b.eq .Ljournal_id_random
    tbnz x0,#63,.Ljournal_id_exit
    cbz x0,.Ljournal_id_empty
    add x20,x20,x0
    cmp x20,#16
    b.lo .Ljournal_id_random
    mov x9,xzr
    add x10,sp,#32
.Ljournal_id_format:
    ldrb w11,[x10,x9]
    lsr w12,w11,#4
    and w11,w11,#15
    cmp w12,#9
    mov w13,#48
    mov w14,#87
    csel w15,w13,w14,ls
    add w12,w12,w15
    cmp w11,#9
    csel w15,w13,w14,ls
    add w11,w11,w15
    add x15,x19,x9,lsl #1
    strb w12,[x15]
    strb w11,[x15,#1]
    add x9,x9,#1
    cmp x9,#16
    b.lo .Ljournal_id_format
    mov x0,xzr
    b .Ljournal_id_exit
.Ljournal_id_empty:
    mov x0,#-5
.Ljournal_id_exit:
    stp xzr,xzr,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#64
    ret
.size laxis_starter_journal_mint_id, .-laxis_starter_journal_mint_id

// Admit and duplicate only an app-private directory descriptor. The caller
// passes the current owner's workspace identity to rule out aliasing.
// (borrowed fd, workspace dev/ino, &pinned[fd,dev,ino]) -> 0 or -errno.
// No path is accepted; the Java platform bridge opens a fixed location.
starter_export laxis_starter_journal_pin
    cbz x3,.Lstarter_bad_arg
    lsr x9,x0,#31
    cbnz x9,.Lstarter_bad_arg
    cbz x2,.Lstarter_bad_arg
    stp x29,x30,[sp,#-176]!
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    mov x19,x3
    mov x20,x1
    mov x21,x2
    mov w1,#1030                // F_DUPFD_CLOEXEC
    mov w2,wzr
    mov w8,#25                  // fcntl
    svc #0
    tbnz x0,#63,.Ljournal_pin_exit
    mov x22,x0
    add x1,sp,#48
    mov w8,#80                  // fstat the actual duplicate
    svc #0
    cbnz x0,.Ljournal_pin_close
    ldr w9,[sp,#64]
    mov w10,#0x41c0             // owned 0700 directory only
    cmp w9,w10
    b.ne .Ljournal_pin_denied
    mov w8,#174                 // getuid
    svc #0
    ldr w9,[sp,#72]
    cmp w0,w9
    b.ne .Ljournal_pin_denied
    ldp x9,x10,[sp,#48]
    cmp x9,x20
    ccmp x10,x21,#0,eq
    b.eq .Ljournal_pin_denied
    str x22,[x19]
    stp x9,x10,[x19,#8]
    mov x0,xzr
    b .Ljournal_pin_exit
.Ljournal_pin_denied:
    mov x0,#-13
.Ljournal_pin_close:
    mov x20,x0
    mov x0,x22
    bl laxis_starter_fs_close
    mov x0,x20
.Ljournal_pin_exit:
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#176
    ret
.size laxis_starter_journal_pin, .-laxis_starter_journal_pin
// Verification-only companion owner lease. The caller must provision a
// dedicated sandbox workspace; this advisory lock is not compatible with
// a stock writer which does not participate in the same exclusion contract.
// (trusted workspace fd, journal fd, fixed native entry, context)
// The entry borrows (workspace fd, pinned journal pointer, context) just
// for this call. No returned handle owns either fd; scope always closes both.
starter_export laxis_starter_companion_owner_scope
    cbz x2,.Lstarter_bad_arg
    lsr x9,x0,#31
    cbnz x9,.Lstarter_bad_arg
    lsr x9,x1,#31
    cbnz x9,.Lstarter_bad_arg
    stp x29,x30,[sp,#-256]!
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    stp x23,x24,[sp,#48]
    mov x19,x0
    mov x20,x1
    mov x21,x2
    mov x22,x3
    add x1,sp,#96
    mov w8,#80                  // fstat the originally authorized workspace
    svc #0
    cbnz x0,.Lcompanion_scope_exit
    ldr w9,[sp,#112]
    mov w10,#0x41c0             // owned 0700 directory only
    cmp w9,w10
    b.ne .Lcompanion_scope_denied
    mov w8,#174                 // getuid
    svc #0
    ldr w9,[sp,#120]
    cmp w0,w9
    b.ne .Lcompanion_scope_denied
    ldp x23,x24,[sp,#96]
    mov x0,x19
    adr x1,.Lsj_dot
    mov w2,#0xc000              // O_DIRECTORY | O_NOFOLLOW
    movk w2,#8,lsl #16          // O_CLOEXEC
    mov w8,#56                  // openat: separate description for flock
    svc #0
    tbnz x0,#63,.Lcompanion_scope_exit
    mov x19,x0
    add x1,sp,#96
    mov w8,#80
    svc #0
    cbnz x0,.Lcompanion_scope_close
    ldp x9,x10,[sp,#96]
    cmp x9,x23
    ccmp x10,x24,#0,eq
    b.ne .Lcompanion_scope_stale
.Lcompanion_scope_lock:
    mov x0,x19
    mov x1,#6                   // LOCK_EX | LOCK_NB
    mov w8,#32                  // flock
    svc #0
    cmn x0,#4
    b.eq .Lcompanion_scope_lock
    cbnz x0,.Lcompanion_scope_close
    mov x0,x20
    mov x1,x23
    mov x2,x24
    add x3,sp,#64
    bl laxis_starter_journal_pin
    cbnz x0,.Lcompanion_scope_close
    mov x0,x19
    add x1,sp,#64
    mov x2,x22
    blr x21
    mov x23,x0
    ldr x0,[sp,#64]
    bl laxis_starter_fs_close
    mov x0,x23
.Lcompanion_scope_close:
    mov x23,x0
    mov x0,x19
    bl laxis_starter_fs_close
    mov x0,x23
    b .Lcompanion_scope_exit
.Lcompanion_scope_stale:
    mov x0,#-116
    b .Lcompanion_scope_close
.Lcompanion_scope_denied:
    mov x0,#-13
.Lcompanion_scope_exit:
    ldp x23,x24,[sp,#48]
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#256
    ret
.size laxis_starter_companion_owner_scope, .-laxis_starter_companion_owner_scope


// Caller-owned private 0700 journal directory; never pass a workspace fd.
// All cooperating writers/recovery hold the independently reopened inode
// lock. This does not grant protection from same-UID writers ignoring it.
//
// (&pinned[fd,dev,ino], op, id, id length, expected, expected length, bytes, count)
// op=0 read into bytes, op=1 reserve exact bytes, op=2 replace exact expected
// bytes via CAS. 0 = write durable; 1 = existing ID on reserve; negative =
// failure. Read returns positive byte count, -ENOENT for absent record.
// No unlink, directory creation, policy interpretation, or workspace access.
.equ sj_name, 112
.equ sj_tmp, 176
.equ sj_stat_a, 240
.equ sj_stat_b, 368
.equ sj_read, 496
.equ sj_capacity, 1024
.equ sj_frame, 1536

starter_export laxis_starter_journal_io
    cbz x0,.Lstarter_bad_arg
    ldr x10,[x0]
    lsr x9,x10,#31
    cbnz x9,.Lstarter_bad_arg
    cmp x1,#2
    b.hi .Lstarter_bad_arg
    cbz x2,.Lstarter_bad_arg
    cmp x3,#32
    b.ne .Lstarter_bad_arg
    cbz x6,.Lstarter_bad_arg
    sub x9,x7,#1
    cmp x9,#sj_capacity
    b.hs .Lstarter_bad_arg
    cmp x1,#2
    b.ne .Lsj_unconditional
    cbz x4,.Lstarter_bad_arg
    sub x9,x5,#1
    cmp x9,#sj_capacity
    b.hs .Lstarter_bad_arg
.Lsj_unconditional:
    sub sp,sp,#sj_frame
    stp x29,x30,[sp]
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    stp x23,x24,[sp,#48]
    stp x25,x26,[sp,#64]
    stp x27,x28,[sp,#80]
    mov x19,x10
    ldp x26,x27,[x0,#8]
    mov x20,x1
    mov x21,x4
    mov x22,x5
    mov x23,x6
    mov x24,x7
    add x9,sp,#sj_name
    add x10,sp,#sj_tmp
    mov x11,xzr
.Lsj_key:
    ldrb w12,[x2,x11]
    sub w13,w12,#48
    cmp w13,#9
    b.ls .Lsj_key_char
    sub w13,w12,#97
    cmp w13,#5
    b.hi .Lsj_invalid
.Lsj_key_char:
    strb w12,[x9,x11]
    strb w12,[x10,x11]
    add x11,x11,#1
    cmp x11,#32
    b.lo .Lsj_key
    movz w12,#0x6c2e             // .lxd
    movk w12,#0x6478,lsl #16
    str w12,[x9,#32]
    strb wzr,[x9,#36]
    strb wzr,[x10,#32]          // extensionless private staging leaf
    mov x0,x19
    add x1,sp,#sj_stat_a
    mov w8,#80                   // fstat the caller's pinned descriptor
    svc #0
    cbnz x0,.Lsj_finish
    add x9,sp,#sj_stat_a
    ldp x10,x11,[x9]
    cmp x10,x26
    ccmp x11,x27,#0,eq
    b.ne .Lsj_stale
    ldr w10,[x9,#16]
    mov w11,#0x41c0             // exact 0700 directory, no special bits
    cmp w10,w11
    b.ne .Lsj_denied
    mov w8,#174                  // getuid
    svc #0
    add x9,sp,#sj_stat_a
    ldr w10,[x9,#24]
    cmp w0,w10
    b.ne .Lsj_denied
    mov x28,x0
    // A dup would share the file description and would not serialize
    // concurrent same-owner operations; reopen relative to the pinned fd.
    mov x0,x19
    adr x1,.Lsj_dot
    mov w2,#0xc000              // O_DIRECTORY | O_NOFOLLOW
    movk w2,#8,lsl #16         // O_CLOEXEC
    mov w8,#56                  // openat
    svc #0
    tbnz x0,#63,.Lsj_finish
    mov x19,x0
    add x1,sp,#sj_stat_b
    mov w8,#80
    svc #0
    cbnz x0,.Lsj_close_dir
    add x9,sp,#sj_stat_a
    ldp x10,x11,[x9]
    ldp x12,x13,[x9,#128]
    cmp x10,x12
    ccmp x11,x13,#0,eq
    b.ne .Lsj_stale_dir
    ldr w10,[x9,#144]
    mov w11,#0x41c0
    cmp w10,w11
    b.ne .Lsj_access_dir
    ldr w10,[x9,#152]
    cmp w10,w28
    b.ne .Lsj_access_dir
.Lsj_lock:
    mov x0,x19
    cmp x20,#0
    cset w1,ne
    add w1,w1,#5               // LOCK_SH | LOCK_NB, or LOCK_EX | LOCK_NB
    mov w8,#32                 // flock
    svc #0
    cmn x0,#4
    b.eq .Lsj_lock
    cbnz x0,.Lsj_close_dir
.Lsj_open_record:
    mov x0,x19
    add x1,sp,#sj_name
    mov w2,#0x8800              // O_NOFOLLOW | O_NONBLOCK
    movk w2,#8,lsl #16
    mov w8,#56
    svc #0
    cmn x0,#4
    b.eq .Lsj_open_record
    cbz x20,.Lsj_read_existing
    cmp x20,#1
    b.ne .Lsj_read_existing
    cmn x0,#2
    b.eq .Lsj_stage
    tbnz x0,#63,.Lsj_close_dir
    bl laxis_starter_fs_close
    mov x0,#1                  // even an unreadable or alien regular ID wins
    b .Lsj_close_dir
.Lsj_read_existing:
    tbnz x0,#63,.Lsj_close_dir
    mov x25,x0
    add x1,sp,#sj_stat_b
    mov w8,#80
    svc #0
    cbnz x0,.Lsj_close_file
    add x9,sp,#sj_stat_b
    ldr w10,[x9,#16]
    mov w11,#0x8180            // exact private regular file, 0600
    cmp w10,w11
    b.ne .Lsj_access_file
    ldr w10,[x9,#20]
    cmp w10,#1                 // refuse an externally linked record
    b.ne .Lsj_access_file
    ldr w10,[x9,#24]
    cmp w10,w28
    b.ne .Lsj_access_file
    mov x26,xzr
.Lsj_read_more:
    mov x0,x25
    add x1,sp,#sj_read
    add x1,x1,x26
    mov x2,#sj_capacity+1
    sub x2,x2,x26
    mov w8,#63
    svc #0
    cmn x0,#4
    b.eq .Lsj_read_more
    tbnz x0,#63,.Lsj_close_file
    cbz x0,.Lsj_read_done
    add x26,x26,x0
    cmp x26,#sj_capacity
    b.ls .Lsj_read_more
    mov x0,#-27
    b .Lsj_close_file
.Lsj_read_done:
    cbz x26,.Lsj_access_file
    cbnz x20,.Lsj_compare
    cmp x26,x24
    b.hi .Lsj_small
    mov x0,x23
    add x1,sp,#sj_read
    mov x2,x26
    bl memcpy
    mov x0,x26
    b .Lsj_close_file
.Lsj_compare:
    cmp x26,x22
    b.ne .Lsj_changed
    add x0,sp,#sj_read
    mov x1,x21
    mov x2,x22
    bl memcmp
    cbnz w0,.Lsj_changed
    mov x0,x25
    bl laxis_starter_fs_close
    cbnz x0,.Lsj_close_dir
.Lsj_stage:
    mov x0,x19
    add x1,sp,#sj_tmp
    mov x2,#32
    mov x3,x23
    mov x4,x24
    bl laxis_starter_fs_write
    cbnz x0,.Lsj_close_dir
    cmp x20,#1
    b.ne .Lsj_replace
    mov x0,x19
    add x1,sp,#sj_tmp
    mov x2,#32
    add x3,sp,#sj_name
    mov x4,#36
    bl laxis_starter_fs_publish
    cmp x0,#1                 // rename occurred; reservation is not durable
    b.eq .Lsj_io_error
    cmn x0,#17
    b.ne .Lsj_close_dir
    mov x0,#1
    b .Lsj_close_dir
.Lsj_replace:
    // Under the exclusive private lease, we compared the actual full
    // record before staging. Never use this CAS against untrusted writers.
    mov x0,x19
    add x1,sp,#sj_tmp
    mov x2,x19
    add x3,sp,#sj_name
    mov w8,#38                 // renameat: temp -> exact existing record
    svc #0
    cbnz x0,.Lsj_close_dir
    mov x0,x19
    bl laxis_starter_fs_sync
    b .Lsj_close_dir
.Lsj_io_error:
    mov x0,#-5
    b .Lsj_close_dir
.Lsj_changed:
    mov x0,#-116
    b .Lsj_close_file
.Lsj_small:
    mov x0,#-105
    b .Lsj_close_file
.Lsj_access_file:
    mov x0,#-13
.Lsj_close_file:
    mov x27,x0
    mov x0,x25
    bl laxis_starter_fs_close
    mov x0,x27
    b .Lsj_close_dir
.Lsj_access_dir:
    mov x0,#-13
    b .Lsj_close_dir
.Lsj_stale_dir:
    mov x0,#-116
.Lsj_close_dir:
    mov x27,x0
    mov x0,x19
    bl laxis_starter_fs_close   // releases this operation's inode lease
    mov x0,x27
    b .Lsj_finish
.Lsj_stale:
    mov x0,#-116
    b .Lsj_finish
.Lsj_denied:
    mov x0,#-13
    b .Lsj_finish
.Lsj_invalid:
    mov x0,#-22
.Lsj_finish:
    ldp x27,x28,[sp,#80]
    ldp x25,x26,[sp,#64]
    ldp x23,x24,[sp,#48]
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp]
    add sp,sp,#sj_frame
    ret
.Lsj_dot:
    .asciz "."
.size laxis_starter_journal_io, .-laxis_starter_journal_io
#endif
#if defined(LAXIS_ENABLE_STARTER_OWNER) && defined(LAXIS_ENABLE_STARTER_OWNER_BRIDGE) && defined(LAXIS_ENABLE_STARTER_JOURNAL_IO) && defined(LAXIS_ENABLE_STARTER_JOURNAL_COMPOSITE)
// Opt-in bridge: env, two boxed arguments (metadata, operation ID), count,
// trusted pinned journal (fd/dev/ino), native receipt, outcome words.
// Outcome words are (reserve result, owner result, final CAS result).
// -125 means not attempted; no raw pointers or filename hints are returned
// as boxed guest values. The name-scoped receipt remains caller-owned.
.equ sc_ws, 112
.equ sc_pinned, 240
.equ sc_bytes, 272
.equ sc_key, 352
.equ sc_table, 392
.equ sc_data, 448
.equ sc_frame, 5568

.p2align 2
starter_export laxis_starter_journal_dispatch
    cbz x5,.Lstarter_bad_arg
    mov x9,#-125
    stp x9,x9,[x5]
    str x9,[x5,#16]
    cbz x4,.Lstarter_bad_arg
    stp xzr,xzr,[x4]
    stp xzr,xzr,[x4,#16]
    cbz x3,.Lstarter_bad_arg
    cbz x0,.Lstarter_bad_arg
    cbz x1,.Lstarter_bad_arg
    cmp x2,#2
    b.ne .Lstarter_bad_arg
    sub sp,sp,#4096
    sub sp,sp,#sc_frame-4096
    stp x29,x30,[sp]
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    stp x23,x24,[sp,#48]
    stp x25,x26,[sp,#64]
    stp x27,x28,[sp,#80]
    stp x1,x2,[sp,#96]
    mov x19,x0
    ldr x20,[x0]
    mov x21,x4
    mov x22,x5
    ldp x9,x10,[x3]
    ldr x11,[x3,#16]
    stp x9,x10,[sp,#sc_pinned]
    str x11,[sp,#sc_pinned+16]
    ldr w9,[x19,#starter_env_dispatch]
    cmp w9,#2
    b.ne .Lsc_stale
    ldr w9,[x19,#starter_env_fd]
    cbz w9,.Lsc_stale
    sub w0,w9,#1
    add x1,sp,#sc_ws
    mov w8,#80                  // fstat the actual borrowed workspace
    svc #0
    cbnz x0,.Lsc_stale
    ldp x9,x10,[sp,#sc_ws]
    ldr x11,[x19,#starter_env_device]
    ldr x12,[x19,#starter_env_inode]
    cmp x9,x11
    ccmp x10,x12,#0,eq
    b.ne .Lsc_stale
    ldp x11,x12,[sp,#sc_pinned+8]
    cmp x9,x11
    ccmp x10,x12,#0,eq
    b.eq .Lsc_stale             // never accept workspace as the journal
    mov x0,x19
    ldp x1,x2,[sp,#96]
    bl laxis_aot_starter_journal_job
    tbnz x0,#63,.Lsc_return
    mov x23,x0
    mov x1,x23
    mov x0,x20
    bl laxis_arena_car
    mov x1,x0
    mov x0,x20
    bl laxis_arena_scalar_payload
    cmp x0,#1
    b.ne .Lsc_declined
    mov x0,x20
    mov x1,x23
    bl laxis_arena_cdr
    mov x25,x0
.macro sc_pop
    mov x0,x20
    mov x1,x25
    bl laxis_arena_car
    tbnz x0,#63,.Lsc_malformed
    mov x28,x0
    mov x0,x20
    mov x1,x25
    bl laxis_arena_cdr
    tbnz x0,#63,.Lsc_malformed
    mov x25,x0
.endm
    sc_pop
    mov x23,x28                // prevalidated project packet
    sc_pop
    mov x0,x20
    mov x1,x28
    bl laxis_arena_text_view
    cbz x0,.Lsc_malformed
    cmp x1,#32
    b.ne .Lsc_malformed
    mov x1,x0
    add x0,sp,#sc_key
    mov x2,#32
    bl memcpy
    sc_pop
    mov x0,x20
    mov x1,x28
    bl laxis_arena_text_view
    cbz x0,.Lsc_malformed
    cmp x1,#48
    b.ne .Lsc_malformed
    mov x1,x0
    add x0,sp,#sc_table
    mov x2,#48
    bl memcpy
    add x9,sp,#sc_table
    mov x10,#48
.Lsc_check_table:
    ldrb w11,[x9],#1
    sub w11,w11,#48
    cmp w11,#4
    b.hi .Lsc_malformed
    subs x10,x10,#1
    b.ne .Lsc_check_table
    sc_pop
    cbnz x25,.Lsc_malformed
    mov x25,x28
    mov x26,xzr
.Lsc_copy_bytes:
    sc_pop
    mov x0,x20
    mov x1,x28
    bl laxis_arena_text_view
    cbz x0,.Lsc_malformed
    sub x9,x1,#1
    cmp x9,#1024
    b.hs .Lsc_malformed
    add x9,sp,#sc_data
    add x9,x9,x26,lsl #10
    add x10,sp,#sc_bytes
    add x10,x10,x26,lsl #4
    stp x9,x1,[x10]
    mov x2,x1
    mov x1,x0
    mov x0,x9
    bl memcpy
    add x26,x26,#1
    cmp x26,#5
    b.lo .Lsc_copy_bytes
    cbnz x25,.Lsc_malformed
    // First possible write: durable reserve before any project work.
    add x0,sp,#sc_pinned
    mov x1,#1
    add x2,sp,#sc_key
    mov x3,#32
    mov x4,xzr
    mov x5,xzr
    ldp x6,x7,[sp,#sc_bytes]
    bl laxis_starter_journal_io
    str x0,[x22]
    cbnz x0,.Lsc_no_effect
    mov x0,x19
    mov x1,x23
    mov x2,#1
    mov x3,x21
    add x4,x22,#8
    bl .Lstarter_bridge_packet
    cbnz x0,.Lsc_no_effect      // retain pending on malformed/unknown
    // Select precompiled bytes by raw numeric ABI category. No policy names,
    // parser, arena or LAXIS re-entry after native publication.
    ldr x9,[x21,#8]
    cmp x9,#3
    b.hi .Lsc_no_effect
    add x9,x9,x9,lsl #1
    ldr x10,[x21]
    cmp x10,#0
    cset x11,ge
    cset x10,gt
    add x9,x9,x11
    add x9,x9,x10
    ldr x10,[x22,#8]
    mov x11,#3
    cmp x10,#1
    b.gt .Lsc_status_index
    cmp x10,#0
    cset x11,ge
    cset x10,gt
    add x11,x11,x10
.Lsc_status_index:
    add x9,x11,x9,lsl #2
    add x10,sp,#sc_table
    ldrb w9,[x10,x9]
    sub w9,w9,#48
    cbz w9,.Lsc_no_effect       // unknown stays pending
    add x0,sp,#sc_pinned
    mov x1,#2
    add x2,sp,#sc_key
    mov x3,#32
    ldp x4,x5,[sp,#sc_bytes]
    add x10,sp,#sc_bytes
    add x10,x10,x9,lsl #4
    ldp x6,x7,[x10]
    bl laxis_starter_journal_io
    str x0,[x22,#16]
.Lsc_no_effect:
    mov x0,xzr
    b .Lsc_return
.Lsc_stale:
    mov x0,#-50
    b .Lsc_return
.Lsc_declined:
    mov x0,x23
    b .Lsc_return
.Lsc_malformed:
    mov x0,#-22
.Lsc_return:
    ldp x27,x28,[sp,#80]
    ldp x25,x26,[sp,#64]
    ldp x23,x24,[sp,#48]
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp]
    add sp,sp,#sc_frame-4096
    add sp,sp,#4096
    ret
.purgem sc_pop
.size laxis_starter_journal_dispatch, .-laxis_starter_journal_dispatch
#endif
#ifdef LAXIS_ENABLE_STARTER_OWNER_SERVICE
// Verification companion owner capability. Native platform, never a guest,
// supplies an immutable permit with workspace/journal fd+device+inode,
// allowed-mode mask, stable owner[64], and live generation[32].
// No path, owner, digest, or generation argument is accepted from a request.
// Normal JNI/IDE do not call this entry. The workspace must be dedicated;
// the old stock writer does not participate in this exclusion contract.
.equ ss_state, 64
.equ ss_env, 0
.equ ss_mode, 8
.equ ss_argument, 16
.equ ss_id, 24
.equ ss_journal, 32
.equ ss_args, 48
.equ ss_status, 88
.equ ss_permit, 128
.equ ss_workspace, 288
.equ ss_frame, 512

.pushsection .bss.laxis_starter_service,"aw",%nobits
.p2align 3
.Lstarter_service_gate:
    .zero 8
.popsection

.p2align 2
starter_export laxis_starter_companion_request
    cbz x0,.Lstarter_bad_arg
    cbz x4,.Lstarter_bad_arg
    cmp x1,#2
    b.hi .Lstarter_bad_arg
    // A stock dispatch or a nested companion must never mount this service.
    ldr w9,[x0,#starter_env_fd]
    cbnz w9,.Lstarter_service_busy
    ldr w9,[x0,#starter_env_dispatch]
    cbnz w9,.Lstarter_service_busy
    sub sp,sp,#ss_frame
    stp x29,x30,[sp]
    stp x19,x20,[sp,#16]
    add x19,sp,#ss_state
    stp x0,x1,[x19,#ss_env]
    stp x2,x3,[x19,#ss_argument]
    add x0,x19,#ss_permit
    mov x1,x4
    mov x2,#152
    bl memcpy
    ldr x9,[x19,#ss_permit+48]
    ldr x10,[x19,#ss_mode]
    lsr x9,x9,x10
    tbz x9,#0,.Lstarter_service_unauthorized
    adrp x20,.Lstarter_service_gate
    add x20,x20,:lo12:.Lstarter_service_gate
.Lstarter_service_take:
    ldaxr x9,[x20]
    cbnz x9,.Lstarter_service_taken
    stxr w9,x19,[x20]
    cbnz w9,.Lstarter_service_take
    ldp x0,x1,[x19,#ss_permit]
    adr x2,.Lstarter_service_enter
    mov x3,x19
    bl laxis_starter_companion_owner_scope
    stlr xzr,[x20]
    b .Lstarter_service_unwind
.Lstarter_service_taken:
    clrex
    mov x0,#-50
    b .Lstarter_service_unwind
.Lstarter_service_unauthorized:
    mov x0,#-13
.Lstarter_service_unwind:
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp]
    add sp,sp,#ss_frame
    ret
.Lstarter_service_busy:
    mov x0,#-50
    ret
.size laxis_starter_companion_request, .-laxis_starter_companion_request

.Lstarter_service_enter:
    sub sp,sp,#80
    stp x29,x30,[sp]
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    stp x23,x24,[sp,#48]
    mov x21,x0
    mov x22,x1
    mov x19,x2
    ldr x20,[x19,#ss_env]
    add x23,x19,#ss_permit
    ldp x9,x10,[x22,#8]
    ldp x11,x12,[x23,#32]
    cmp x9,x11
    ccmp x10,x12,#0,eq
    b.ne .Lstarter_service_stale
    add x1,x19,#ss_workspace
    mov w8,#80                     // verify the actual leased workspace fd
    svc #0
    cbnz x0,.Lstarter_service_stale
    ldp x9,x10,[x19,#ss_workspace]
    ldp x11,x12,[x23,#16]
    cmp x9,x11
    ccmp x10,x12,#0,eq
    b.ne .Lstarter_service_stale
    // The permit and successful lease, not request data, open the bridge.
    str x22,[x19,#ss_journal]
    ldp x9,x10,[x20,#starter_env_device]
    stp x9,x10,[sp,#64]
    stp x11,x12,[x20,#starter_env_device]
    add w9,w21,#1
    str w9,[x20,#starter_env_fd]
    mov w9,#2
    str w9,[x20,#starter_env_dispatch]
    ldr x0,[x20]
    mov x1,#3
    ldr x2,[x19,#ss_mode]
    bl laxis_arena_scalar
    tbnz x0,#63,.Lstarter_service_clear
    str x0,[x19,#ss_args]
    ldp x9,x10,[x19,#ss_argument]
    stp x9,x10,[x19,#ss_args+8]
    mov x0,x20
    add x1,x23,#56
    mov x2,#64
    bl laxis_native_startup_literal_text
    tbnz x0,#63,.Lstarter_service_clear
    str x0,[x19,#ss_args+24]
    mov x0,x20
    add x1,x23,#120
    mov x2,#32
    bl laxis_native_startup_literal_text
    tbnz x0,#63,.Lstarter_service_clear
    str x0,[x19,#ss_args+32]
    mov x0,x20
    add x1,x19,#ss_args
    mov x2,#5
    bl laxis_aot_starter_owner_serve
.Lstarter_service_clear:
    str xzr,[x19,#ss_journal]
    str wzr,[x20,#starter_env_dispatch]
    str wzr,[x20,#starter_env_fd]
    ldp x9,x10,[sp,#64]
    stp x9,x10,[x20,#starter_env_device]
    b .Lstarter_service_leave
.Lstarter_service_stale:
    mov x0,#-116
.Lstarter_service_leave:
    ldp x23,x24,[sp,#48]
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp]
    add sp,sp,#80
    ret

// Scoped trusted compiler primitive: read, reserve, exact CAS, mint, or
// execute the once-claimed publication. No descriptor is ever boxed.
starter_export laxis_native_starter_owner_io
    adrp x9,.Lstarter_service_gate
    add x9,x9,:lo12:.Lstarter_service_gate
    ldar x9,[x9]
    cbz x9,.Lstarter_service_busy
    ldr x10,[x9,#ss_env]
    cmp x10,x0
    b.ne .Lstarter_service_busy
    ldr x10,[x9,#ss_journal]
    cbz x10,.Lstarter_service_busy
    sub sp,sp,#1184
    stp x29,x30,[sp]
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    stp x23,x24,[sp,#48]
    stp x25,x26,[sp,#64]
    mov x19,x0
    ldr x20,[x0]
    mov x21,x10
    mov x22,x2
    mov x23,x3
    mov x24,x4
    mov x25,x9
    mov x0,x20
    bl laxis_arena_scalar_payload
    cmp x0,#4
    b.hi .Lstarter_service_io_bad
    mov x26,x0
    // Each operation also checks the authenticated route mode. Recovery
    // cannot reserve, finish, mint, or publish even if policy is changed.
    ldr x9,[x25,#ss_mode]
    cmp x26,#0
    b.eq .Lstarter_service_io_read
    cmp x26,#1
    b.eq .Lstarter_service_io_reserve
    cmp x26,#3
    b.eq .Lstarter_service_io_mint
    cmp x9,#1
    b.ne .Lstarter_service_io_denied
    cmp x26,#4
    b.eq .Lstarter_service_io_publish
    b .Lstarter_service_io_write
.Lstarter_service_io_reserve:
    cbnz x9,.Lstarter_service_io_denied
    b .Lstarter_service_io_write
.Lstarter_service_io_mint:
    cbnz x9,.Lstarter_service_io_denied
    add x0,sp,#112
    mov x1,#32
    bl laxis_starter_journal_mint_id
    cbnz x0,.Lstarter_service_io_exit
    mov x0,x19
    add x1,sp,#112
    mov x2,#32
    bl laxis_native_startup_literal_text
    b .Lstarter_service_io_exit
.Lstarter_service_io_publish:
    stp x23,x22,[sp,#80]        // exact hashed argument, hidden attempt ID
    mov x0,x19
    add x1,sp,#80
    mov x2,#2
    mov x3,x21
    add x4,sp,#112             // scoped native receipt, no arena references
    add x5,sp,#208             // raw status
    bl laxis_starter_journal_dispatch
    tbnz x0,#63,.Lstarter_service_io_exit
    cbnz x0,.Lstarter_service_io_bad
    ldr x0,[sp,#208]           // reserve succeeded iff the attempt started
    b .Lstarter_service_io_box
.Lstarter_service_io_write:
    mov x0,x20
    mov x1,x22
    bl laxis_arena_text_view
    cbz x0,.Lstarter_service_io_bad
    stp x0,x1,[sp,#80]
    mov x0,x20
    mov x1,x23
    bl laxis_arena_text_view
    cbz x0,.Lstarter_service_io_bad
    stp x0,x1,[sp,#96]
    mov x0,x20
    mov x1,x24
    bl laxis_arena_text_view
    cbz x0,.Lstarter_service_io_bad
    mov x6,x0
    mov x7,x1
    ldp x2,x3,[sp,#80]
    ldp x4,x5,[sp,#96]
    mov x0,x21
    mov x1,x26
    bl laxis_starter_journal_io
    b .Lstarter_service_io_box
.Lstarter_service_io_read:
    mov x0,x20
    mov x1,x22
    bl laxis_arena_text_view
    cbz x0,.Lstarter_service_io_bad
    mov x2,x0
    mov x3,x1
    mov x0,x21
    mov x1,xzr
    mov x4,xzr
    mov x5,xzr
    add x6,sp,#112
    mov x7,#1024
    bl laxis_starter_journal_io
    cmp x0,#0
    csel x2,x0,xzr,gt
    add x1,sp,#112
    mov x0,x19
    bl laxis_native_startup_literal_text
    b .Lstarter_service_io_exit
.Lstarter_service_io_box:
    mov x2,x0
    mov x0,x20
    mov x1,#3
    bl laxis_arena_scalar
    b .Lstarter_service_io_exit
.Lstarter_service_io_denied:
    mov x0,#-13
    b .Lstarter_service_io_exit
.Lstarter_service_io_bad:
    mov x0,#-22
.Lstarter_service_io_exit:
    ldp x25,x26,[sp,#64]
    ldp x23,x24,[sp,#48]
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp]
    add sp,sp,#1184
    ret
.size laxis_native_starter_owner_io, .-laxis_native_starter_owner_io
#endif
.purgem starter_export
#endif

.section .note.GNU-stack,"",%progbits
