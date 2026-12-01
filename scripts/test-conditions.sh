#!/usr/bin/env bash
set -Eeuo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
cd "$(dirname "$0")/.."
cli=$(realpath "${1:-build/lisp}")
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
build_step 'Condition recovery regressions' "$cli" run "$PWD/lib/sequence.lisp" "$PWD/tests/conditions.lisp"
cat > "$work/trace.lisp" <<'LISP'
(defn trace-leaf () (/ 1 0))
(defn trace-parent () (trace-leaf))
(trace-parent)
LISP
status=0
"$cli" run "$work/trace.lisp" > "$work/failure.log" 2>&1 || status=$?
if [[ "$status" != 1 ]]; then
    printf 'FAIL: uncaught exception returned exit %s instead of 1\n' "$status" >&2
    cat "$work/failure.log" >&2
    exit 1
fi
build_expect_diagnostic "$work/failure.log" ':division-by-zero: division by zero'
build_expect_diagnostic "$work/failure.log" 'Lisp stack trace (innermost first):'
build_expect_diagnostic "$work/failure.log" 'at trace-leaf'
build_expect_diagnostic "$work/failure.log" 'at trace-parent'
build_expect_diagnostic "$work/failure.log" "$work/trace.lisp:1:"
printf '%s\n' 'PASS: uncaught exception includes type, original message, call stack and source location'
