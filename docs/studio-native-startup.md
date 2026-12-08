# Incremental native Studio startup

Compile the published local Studio revision, including modules in their declared
order. A saved draft is not the active source until the normal hot-swap
validation accepts it. Read that revision as one immutable snapshot; do not
compile against live files that can change under the compiler.

Launch the UI using the last verified native cache that matches the exact
snapshot. If no cache matches, open with the existing bytecode/interpreter
path and compile off the UI thread with the LAXIS-written compiler. Verify and
publish new code at an event boundary. Never let a slow or unsupported compile
prevent the editor from opening or lose a local edit.

## Definition identity is not a machine address

Use the module, compiler phase and resolved declaration identity as a stable
key. The compiler records source span and macro origin, normalized input
fingerprint, dependencies, and the target ABI. A separate, per-image table
maps that identity to machine-code offset/length and relocations. Insertion
above a function can update its source map without changing its code bytes.
Cache machine-code fragments or linked groups, never raw pointers into an
earlier runtime.

Use call indirection for definitions replaceable at runtime. Include an edge
for every declaration or macro whose body, shape or other assumption is
embedded in the caller, including initializer ordering. Compile mutually
recursive definitions as a group when their ABI requires it. Always rerun the
ordinary hot-swap validation and state transfer before publishing a revision.
Keep the previous image alive while calls into it remain in flight. A late
background job may publish only if its revision is still current.

## Implemented here

`native-rebuild-plan` returns `(compile reuse remove)` from two compiler
manifests. Each row is `(definition-id input-fingerprint dependency-ids)`.
The snapshots also take context fingerprints covering the compiler, target,
runtime ABI, and any whole-image assumptions. Fingerprints must be supplied by
the compiler; the planner does not guess dependencies by scanning symbol text.
The union of old and new dependency graphs determines transitive invalidation.
The result preserves current declaration order for reporting; the linker is
responsible for ordering dependency groups. Reuse means eligible for cache
verification, not permission to load unverified bytes.

Run the planner checks with:
```sh
lisp run lib/native-rebuild-plan.lxs tests/native-rebuild-plan.lxs
```

This does not wire native compilation into startup. Remaining gates: emit a
complete manifest from the LAXIS compiler; verify independently reusable
artifacts and relocations; publish a native revision atomically through the
Studio loader; and prove real Android launch and edit latency. Full native
coverage of arbitrary local Studio edits is not established.
