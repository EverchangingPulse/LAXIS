# LAXIS evaluator, written in LAXIS

This is a parallel implementation, not a change to the Studio default. Run the
tests with the existing host CLI from the repository root:

```sh
lisp run interpreter/laxis-interpreter.lxs tests/interpreter-parity.lxs
```

A session is an independent lexical root. Reuse it across inputs:

```lisp
(def session (laxis-interpreter-environment))
(laxis-interpreter-read-eval "(defn double (x) (+ x x))" session)
(laxis-interpreter-read-eval "(double 21)" session)
```

`laxis-interpreter-eval` takes a parsed form directly. The text convenience
entry uses the stock `read` primitive for a single expression. Each root
starts with explicitly selected host primitives. User forms, name resolution,
closure capture, argument order, calls, and macro expansion run through the
LAXIS evaluator. There is no guest fallback to the stock `eval`. Tests use
stock `eval` only as the reference for comparison.

## Coverage and remaining work

Implemented: lexical frames with mutable bindings, fixed-arity functions
and typed annotations, `apply`/`funcall`, `quote`/`quasiquote`, basic
`macro`/`defmacro` (including rest operands), `if`/`cond`/`do`,
`let`/`let-values`, `loop`, and list comprehensions. Untyped tail calls
use tail positions in the bootstrap evaluator. Typed return checks still
need their own bounded continuation strategy.

Not a full-language replacement. Next gates are guest procedure adapters for
the native standard library (such as `map`), conditions and matching source
traces, hygienic transformers and reader/module phases, object and parallel
forms, and a LAXIS reader. The bootstrap still runs on the stock C++ runtime
for primitive values, memory, and host I/O. There is no native bootstrap, Studio
selection, or APK change in this port.
