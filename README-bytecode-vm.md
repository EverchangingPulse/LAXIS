# Experimental compact bytecode

`bytecode-vm-compile` converts a successful `bytecode-compile` result to an immutable compact program with forward branches. `bytecode-vm-run` runs that program with a list of arguments. `bytecode-vm-link` creates a typed Lisp closure from an ordinary compiled program.

This path is experimental and is not selected by `bytecode-link` or mixed execution. Binary operations are resolved using the calling lexical environment, so redefined operators can still be invoked. A linked closure uses its lexical environment. The VM does not yet retain individual instruction source locations or reproduce the Lisp interpreter's instruction-by-instruction stack trace. Use the existing bytecode path when those diagnostics are needed.

The native executor validates opcode shape, argument indices, supported operations, and maximum instruction count and branch depth. Invalid stacks and arities raise errors. It has no backward jumps. Both correctness and timings must be checked before using it as a default.
