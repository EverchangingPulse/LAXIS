#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
lisp=$(realpath "${1:-build/lisp}")
count=0
for form in '0b102' '#o89' '0x8000000000000000' '1e9999' '(/ 1.0 0)' '(* 1e308 1e308)' '(+ 1n 1.0)' '(sqrt -1)' '(real-pow 0 -1)' '(do (defn f ((a :f64)) :f64 a) (f 1))' '(do (defn f ((a :i64)) :f64 a) (f 1))'; do
    if "$lisp" eval "$form" >/dev/null 2>&1; then echo "FAIL expected rejection: $form"; exit 1; fi
    count=$((count+1))
done
work=$(mktemp)
trap 'rm -f "$work"' EXIT
for form in '(matrix* (quote ((1 2))) (quote ((3 4))))' '(matrix (quote ((1 2) (3))))' '(vector+ (quote (1)) (quote (1 2)))' '(rational 1 0)' '(power 2 -1)'; do
    printf '%s\n' "$form" > "$work"
    if "$lisp" run lib/math.lisp lib/sequence.lisp lib/linalg.lisp "$work" >/dev/null 2>&1; then echo "FAIL expected rejection: $form"; exit 1; fi
    count=$((count+1))
done
printf '%s invalid numeric or dimension cases rejected\n' "$count"
