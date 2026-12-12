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

## Debugger inspection

`(laxis-interpreter-debug-watch frame name)` takes the interpreter frame selected
by a paused debugger and a symbol. It returns `(true value)` for a local binding
(including `nil`) or `(false reason)`. It neither searches other frames nor
evaluates a symbol macro.

For top-level stepping, the host serializes requests to a session created by
`laxis-interpreter-debug-open`. Pass a parsed form to
`laxis-interpreter-debug-step`; the same guest frame is retained between steps,
including after a signaled condition. Use `laxis-interpreter-debug-session-watch`
between steps and `laxis-interpreter-debug-close` to drop the frame. This API
does not pause within a function, select a caller frame, or connect Android.

To run the offline session regression check with a bootstrap built from this
checkout:

```sh
cat interpreter/laxis-interpreter.lxs interpreter/tests-debug-session.lxs > /tmp/laxis-debug-suite.lxs
lisp call-task /tmp/laxis-debug-suite.lxs check-debug ""
```

This checks persistent timers and event callbacks across steps, not the
Android production worker or the native timer ABI.

## Interpreter-only hot bytecode

An interpreter host may opt a session into the in-memory tier with
`(laxis-interpreter-set-hot-bytecode! session true)`. The first supported
subset is a procedure with one expression made from literals, its own
parameters, or nested `if`. On the 32nd eligible invocation its private
procedure object stores a small bytecode program. Unsupported bodies
stay on the regular evaluator. The setting is off by default; a host
can set it to false for an instrumented session. It is also bypassed
for module syntax evaluation, parallel workers, and cross-session calls.

This tier does not serialize bytecode or use Studio, native Build, or
the ARM64 compiler. Studio does not enable it yet. Run the focused
interpreter test with `interpreter/test-hot-bytecode.sh /path/to/lisp`.

## Compiler expansion session

The compiler's phase driver in `compiler/laxis/phase-expansion.lxs` accepts
already parsed forms with byte ranges. It expands inputs in source order in
a fresh compiler-only session and returns ordinary application forms without
evaluating them. Macro work shares a bounded counter; the session has no file,
timer, wait, or parallel-work capability. This is separate from the interpreter's
hot bytecode tier. The driver isn't connected to Studio's native macro inspector
yet; reader and module phase installation and nested macro origin maps remain
separate work.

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

### Audit the two LAXIS engines

Use a CLI built with the independent LAXIS AOT compiler:

```sh
python3 compiler/laxis/test-core-engines.py --report core-engines.csv -- /path/to/lisp
```

For an ARM64 CLI on an x86 host, put the emulator before the CLI after `--`.
Use `--backend interpreter` or `--backend compiler` to run a single column,
and repeat `--only NAME` for focused checks.

- **Interpreter** loads the LAXIS-written evaluator and runs each fixture in a
  fresh guest environment. The bootstrap runtime does not directly evaluate
  the test case.
- **Compiler** compiles each isolated file, requires an AOT `.lxc` image and
  loads that image. It never uses an interpreted fallback during the test.
- Each fixture checks the result and standard output. The CSV records all
  failures, including missing bindings, unsupported compilation, incorrect
  results, timeouts, and host-dependent cases without deterministic fixtures.
  A nonzero exit means at least one row did not pass; the report is still kept.
- A rejected source file identifies a gap for that exact program and route.
  It does not by itself prove that every use of a primitive is unsupported.
