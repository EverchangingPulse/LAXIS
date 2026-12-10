.text
.p2align 2
.global lisp_entry
.hidden lisp_entry
.type lisp_entry,%function
lisp_entry:
    cmp x1, #0
    b.ge .Ldecisionf
    movz x0, #5
    ret
.Ldecisionf:
    cmp x1, #0
    b.ne .Ldecisionff
    cmp x0, #2
    b.ne .Ldecisionftf
    movz x0, #2
    ret
.Ldecisionftf:
    cmp x0, #4
    b.ne .Ldecisionftff
    movz x0, #4
    ret
.Ldecisionftff:
    movz x0, #5
    ret
.Ldecisionff:
    cmp x1, #256
    b.ge .Ldecisionfff
    cmp x0, #2
    b.ge .Ldecisionfftf
    cmp x0, #0
    b.ge .Ldecisionffttf
    movz x0, #5
    ret
.Ldecisionffttf:
    cmp x1, #32
    b.ne .Ldecisionffttff
    cmp x0, #1
    b.ne .Ldecisionffttftf
    movz x0, #128
    ret
.Ldecisionffttftf:
    movz x0, #0
    ret
.Ldecisionffttff:
    cmp x1, #9
    b.ne .Ldecisionffttfff
    cmp x0, #1
    b.ne .Ldecisionffttfftf
    movz x0, #128
    ret
.Ldecisionffttfftf:
    movz x0, #0
    ret
.Ldecisionffttfff:
    cmp x1, #10
    b.ne .Ldecisionffttffff
    cmp x0, #1
    b.ne .Ldecisionffttffftf
    movz x0, #128
    ret
.Ldecisionffttffftf:
    movz x0, #0
    ret
.Ldecisionffttffff:
    cmp x1, #11
    b.ne .Ldecisionffttfffff
    cmp x0, #1
    b.ne .Ldecisionffttfffftf
    movz x0, #128
    ret
.Ldecisionffttfffftf:
    movz x0, #0
    ret
.Ldecisionffttfffff:
    cmp x1, #12
    b.ne .Ldecisionffttffffff
    cmp x0, #1
    b.ne .Ldecisionffttffffftf
    movz x0, #128
    ret
.Ldecisionffttffffftf:
    movz x0, #0
    ret
.Ldecisionffttffffff:
    cmp x1, #13
    b.ne .Ldecisionffttfffffff
    cmp x0, #1
    b.ne .Ldecisionffttfffffftf
    movz x0, #128
    ret
.Ldecisionffttfffffftf:
    movz x0, #0
    ret
.Ldecisionffttfffffff:
    cmp x1, #34
    b.ne .Ldecisionffttffffffff
    cmp x0, #1
    b.ne .Ldecisionffttffffffftf
    movz x0, #194
    ret
.Ldecisionffttffffffftf:
    movz x0, #66
    ret
.Ldecisionffttffffffff:
    cmp x1, #40
    b.ne .Ldecisionffttfffffffff
    cmp x0, #1
    b.ne .Ldecisionffttfffffffftf
    movz x0, #136
    ret
.Ldecisionffttfffffffftf:
    movz x0, #8
    ret
.Ldecisionffttfffffffff:
    cmp x1, #41
    b.ne .Ldecisionffttffffffffff
    cmp x0, #1
    b.ne .Ldecisionffttffffffffftf
    movz x0, #144
    ret
.Ldecisionffttffffffffftf:
    movz x0, #16
    ret
.Ldecisionffttffffffffff:
    cmp x1, #91
    b.ne .Ldecisionffttfffffffffff
    cmp x0, #1
    b.ne .Ldecisionffttfffffffffftf
    movz x0, #640
    ret
.Ldecisionffttfffffffffftf:
    movz x0, #512
    ret
.Ldecisionffttfffffffffff:
    cmp x1, #93
    b.ne .Ldecisionffttffffffffffff
    cmp x0, #1
    b.ne .Ldecisionffttffffffffffftf
    movz x0, #1152
    ret
.Ldecisionffttffffffffffftf:
    movz x0, #1024
    ret
.Ldecisionffttffffffffffff:
    cmp x1, #59
    b.ne .Ldecisionffttfffffffffffff
    cmp x0, #1
    b.ne .Ldecisionffttfffffffffffftf
    movz x0, #132
    ret
.Ldecisionffttfffffffffffftf:
    movz x0, #4
    ret
.Ldecisionffttfffffffffffff:
    cmp x1, #39
    b.ne .Ldecisionffttffffffffffffff
    movz x0, #5
    ret
.Ldecisionffttffffffffffffff:
    cmp x1, #96
    b.ne .Ldecisionffttfffffffffffffff
    movz x0, #5
    ret
.Ldecisionffttfffffffffffffff:
    cmp x1, #44
    b.ne .Ldecisionffttffffffffffffffff
    movz x0, #5
    ret
.Ldecisionffttffffffffffffffff:
    cmp x0, #1
    b.ne .Ldecisionffttfffffffffffffffff
    movz x0, #1
    ret
.Ldecisionffttfffffffffffffffff:
    movz x0, #33
    ret
.Ldecisionfftf:
    cmp x0, #2
    b.ne .Ldecisionfftff
    cmp x1, #92
    b.ne .Ldecisionfftftf
    movz x0, #3
    ret
.Ldecisionfftftf:
    cmp x1, #34
    b.ne .Ldecisionfftftff
    movz x0, #256
    ret
.Ldecisionfftftff:
    movz x0, #2
    ret
.Ldecisionfftff:
    cmp x0, #3
    b.ne .Ldecisionfftfff
    movz x0, #2
    ret
.Ldecisionfftfff:
    cmp x0, #4
    b.ne .Ldecisionfftffff
    cmp x1, #10
    b.ne .Ldecisionfftffftf
    movz x0, #0
    ret
.Ldecisionfftffftf:
    movz x0, #4
    ret
.Ldecisionfftffff:
    movz x0, #5
    ret
.Ldecisionfff:
    movz x0, #5
    ret
.size lisp_entry, .-lisp_entry
.section .note.GNU-stack,"",%progbits
