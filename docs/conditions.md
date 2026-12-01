# Conditions, exceptions and diagnostics

LAXIS combines structured exceptions inspired by Clojure with dynamically scoped condition handlers and named restarts inspired by Common Lisp. It is not a complete implementation of either language's condition or exception model.

## Construct, throw and inspect

```lisp
(try
  (throw (ex-info "Cannot open project" '(path "project.lisp")))
  (catch :exception-info e
    (list (condition-type e) (ex-message e) (ex-data e))))
```

- `(condition 'type "message" [data [cause]])` constructs a tagged condition value.
- `(ex-info "message" data [cause])` constructs an `:exception-info` condition.
- `condition?`, `condition-type`, `ex-message`, `ex-data`, `ex-cause` and `condition-trace` inspect conditions.
- `(error "message")` raises an `:error` condition. `error` and `throw` also accept constructed conditions.
- `(stack-trace)` inspects the active logical trace; `(stack-trace e)` returns a condition's captured trace.
- Rethrowing a captured condition retains its original trace. Explicit causes can be chained using the optional cause argument.

Type names are symbols, quoted when passed as values. Native errors preserve their original messages. Common categories include `:unbound-symbol`, `:division-by-zero`, `:arithmetic-error`, `:type-error`, `:arity-error`, `:assertion-error`, `:runtime-error` and `:host-exception`. Assertions retain expected and actual values in their data.

`catch` and handler clauses accept exact type symbols, `condition` or `default` for all conditions, and `error` for errors. `:arithmetic-error` includes `:division-by-zero`; `:runtime-error` also matches the built-in native error categories. This initial type hierarchy is not a user-extensible CLOS hierarchy.

## Unwinding and cleanup

```lisp
(try
  (/ 10 0)
  (catch :division-by-zero e
    (ex-message e))
  (finally
    (print "cleanup completed")))
```

`try` evaluates its body, selects the first matching catch on failure, and executes the optional final cleanup on normal return, exception or restart transfer. If cleanup raises a new condition while an earlier condition is propagating, the earlier condition is retained as its cause when the new condition has no explicit cause.

```lisp
(handler-case
    (/ 1 0)
  (:arithmetic-error (e) (ex-message e)))
```

`handler-case` handles an unwound exception. In contrast, `handler-bind` invokes matching handlers before unwinding the signaling computation. Returning normally declines a condition; invoking a restart transfers control to that restart. `(signal condition)` notifies handlers and returns nil if no handler transfers control.

## Named restarts

```lisp
(handler-bind
  ((:division-by-zero
    (fn (e)
      (invoke-restart 'use-value 42))))
  (restart-case
    (/ 10 0)
    (use-value (value) value)))
```

The example returns 42. A restart is dynamically scoped to its protected expression and is removed when execution leaves that scope. `compute-restarts` lists active names; `find-restart` returns the nearest matching name or nil; `invoke-restart` transfers control with positional arguments. These are nonlocal recovery transfers, not general continuations or automatic instruction retries.

## Source stack

An uncaught exception contains the original message and a logical Lisp stack (innermost first), including call-site file, line and column and available function-definition origins. Macro/operative execution is traced. Recent tail calls are explicitly labeled, with truncation markers for older calls. The current bounds are 32 historical tail calls per evaluator scope and 192 frames per capture. Condition data in the human-readable diagnostic is bounded to 4096 characters and cause formatting to eight levels; structured condition values remain available to Lisp.

Source locations are available for reader-originated forms and named project test sources. Dynamically constructed forms, older library images and native ARM64 machine-code execution may lack individual source positions. Mixed bytecode traces identify the Lisp executor and available function definitions, but are not instruction-level native unwinding. Native process termination, signals and out-of-memory failures cannot be guaranteed to produce Lisp conditions. Parallel branches retain immutable condition data; runtime-owned values cannot safely cross branch boundaries.

## Build reports

Run `bash scripts/build-graphics-apk.sh`. The report `android/termux-build/apk-build-report.txt` records named checks, their expanded non-secret command arguments, original program output, Lisp errors and traces, exit status, working directory and shell stack. The Git panel harness identifies the failing event, assertion number and actual rendered model when applicable.

Expected negative checks remain mandatory. A mismatch prints the expected diagnostic and the actual captured exception instead of silently failing a grep. Condition recovery and uncaught trace checks run before IDE integration; project tests also verify original source filenames. No error is converted into a passing build merely because it was captured.

Diagnostic output can contain application-provided condition data or test arguments. Review a report for sensitive information before sharing it.
