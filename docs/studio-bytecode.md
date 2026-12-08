# Studio bytecode on startup and hot swap

Studio uses the same `bytecode-compile-via-ir` lowering and verified bytecode
format as Console Mixed. The editor's own code has a private cache per active
revision. It does not change Console settings, require a new interpreter, or
write bytecode to disk.

On startup, and again after validating a hot-swap candidate, Studio prepares
eligible functions in a separate runtime with no project or platform hooks.
The staged cache is published together with the staged runtime, never before.
A rejected edit leaves both the previous runtime and its cache intact. A
successful edit cannot execute code from the previous revision.

The first tier covers small, pure integer and Boolean expressions, guarded
against operator rebinding and argument type changes. Integer overflow, an
unsupported operation, or a guard miss uses the original evaluator. This
keeps arbitrary-precision math and the normal error behavior. The bundled
Wiki gesture code has a matching arithmetic helper; complex editor logic,
I/O, and side-effecting code remain interpreted.

The host regression checks cache hits, state transitions and matching
results for the same Studio gesture. The targeted timing output is for
diagnosis only: it is not an Android benchmark or a speed guarantee.
