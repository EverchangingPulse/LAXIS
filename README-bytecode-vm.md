# Experimental compact bytecode

`bytecode-vm-compile` converts a successful `bytecode-compile` result to an immutable compact program with forward branches. `bytecode-vm-run` runs that program with a list of arguments. `bytecode-vm-link` creates a typed Lisp closure from an ordinary compiled program.

This path is experimental and is not selected by `bytecode-link` or mixed execution. Binary operations are resolved using the calling lexical environment, so redefined operators can still be invoked. A linked closure uses its lexical environment. Binary operator calls carry their original source token into the Lisp stack trace for both bytecode lowering paths. Instructions without source metadata use the surrounding call location. Structural VM errors still use the enclosing VM call site. Use the existing bytecode path when those diagnostics are needed.

The native executor validates opcode shape, argument indices, supported operations, and maximum instruction count and branch depth. Compilation checks stack depth on both branch paths, requires equal depths at each join, and requires exactly one result. Calling a compiled program with the wrong arity raises an error. It has no backward jumps. Both correctness and timings must be checked before using it as a default.

Programs containing a hygienic operator retain its lexical environment. They can run locally and follow the same isolation restriction as contextual syntax. Programs containing only ordinary operators can be shared with workers.
