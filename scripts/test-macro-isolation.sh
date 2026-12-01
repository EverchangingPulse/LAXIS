#!/usr/bin/env bash
set -Eeuo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
cli=$(realpath "${1:?Native CLI path required}")
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
check_output() {
    local label=$1 expected=$2 actual; shift 2
    printf 'CHECK %s\n' "$label"
    actual=$("$@")
    if [[ "$actual" != "$expected" ]]; then
        printf 'FAIL %s\nExpected: %s\nActual: %s\n' "$label" "$expected" "$actual" >&2
        return 1
    fi
    printf 'PASS %s\n' "$label"
}
check_rejection() {
    local label=$1 expected=$2 expression=$3 status=0
    printf 'CHECK %s\n' "$label"
    printf '%s\n' "$expression" > "$work/reject.lisp"
    "$cli" expand-macros "$work/reject.lisp" > "$work/error" 2>&1 || status=$?
    if [[ "$status" != 1 ]] || ! grep -Fq "$expected" "$work/error"; then
        cat "$work/error" >&2
        printf 'FAIL %s (exit %s)\n' "$label" "$status" >&2
        return 1
    fi
    printf 'PASS %s\n' "$label"
}
printf '%s\n' '(defn answer () 43)' > "$work/plain.lisp"
printf '%s\n' '(defmacro twice (x) `(+ ,x ,x))' '(twice 21)' > "$work/macro.lisp"
printf '%s\n' '; UTF-8 reader' '(list "α…😀" 42)' > "$work/unicode.lisp"
printf '%s\n' '(defmacro parse () (read "(+ 20 23)"))' '(parse)' > "$work/read.lisp"
check_output 'runtime startup' 43 "$cli" eval '(+ 20 23)'
check_output 'macro-free expansion' '(defn answer () 43)' "$cli" expand-macros "$work/plain.lisp"
check_output 'macro transformer expansion' '(+ 21 21)' "$cli" expand-macros "$work/macro.lisp"
check_output 'UTF-8 source reader' '(list "α…😀" 42)' "$cli" expand-macros "$work/unicode.lisp"
check_output 'compile-time string read' '(+ 20 23)' "$cli" expand-macros "$work/read.lisp"
check_rejection 'compile-time interactive read rejected' 'interactive read is not allowed' $'(defmacro denied () (read))\n(denied)'
check_rejection 'compile-time print rejected' 'print is not allowed' $'(defmacro denied () (print 42))\n(denied)'
check_rejection 'malformed source rejected with source name' 'reject.lisp:' '(defn unfinished ('
