# Opt-in Studio preview boundary

The normal Studio host still uses its existing expander. An authenticated native startup image receives the independent preview adapter instead. Its guarded LAXIS policy admits scalar and quoted data, the seeded typed i64 functions and their bounded expression forms, and single-parameter quasiquoted addition templates. This is not a general macro expander. In particular it cannot evaluate a compile-time action, install a reader extension, or resolve a source load.

The LAXIS policy decides template shape, typed definition scope and parameter uniqueness, and arity and lexical admissibility of calls. Native host code retains the named Reader, origin-carrying syntax values, per-invocation source order and output collection, and the existing checked native template operation. No declaration or transformer body is evaluated through the old expander.

## File compilation dependencies

The unchanged `assembly-file(path)` is an arity-one wrapper around `assembly-file-with-prelude(path, nil)`, an arity-two named call. The native managed lowering and matching trusted-source admission must allow that particular callee and record the same-unit member dependency; a name alone is not proof of authenticity.

The callee's two callbacks do different jobs:

- `(fn (p) (list p (host-read p)))` is an arity-one callback with no captured local. Read the ordered prelude followed by its target, using the existing path guard.
- `(fn (i) (assembly-form path (at forms i) (+ i 1)))` is an arity-one callback that captures `path` and `forms`. It must reach the verified arity-three `assembly-form` with the original 1-based output index and source order.

The original group now passes a focused ARM64 IdeHost test with a seeded arithmetic dependency and a macro prelude. Cleanup and the first progress callback retain their ordering, writes have ascending 1-based indices and stock bytes, and malformed, traversal, and missing-source failures match the stock route. This is not a full native Studio startup proof.
