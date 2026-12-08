#!/usr/bin/env bash
# Pass the compiler CLI, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the LAXIS compiler CLI command' >&2; exit 2; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
cat > ordered.lxs <<'LAXIS'
(defn ordered-let (outer)
  (if (< 0 outer)
      (let ((outer (+ 1 outer)) (second (+ 2 outer)))
        (set outer (* outer 2))
        (+ outer second))
      0))
(defn ordered-let-calls (outer)
  (let ((first (+ 1 outer)) (second (+ 2 outer)))
    (+ first second)
    (* first second)))
LAXIS
test "$("$@" eval '(compile-file "ordered.lxs")')" = '"ordered.lxc"'
test "$("$@" eval '(do (load "ordered.lxc") (list (car (function-info ordered-let)) (car (function-info ordered-let-calls))))')" = '(native native)'
native=$("$@" eval '(do (load "ordered.lxc") (list (ordered-let 4) (ordered-let 0) (ordered-let-calls 4)))')
source=$("$@" eval '(do (load "ordered.lxs") (list (ordered-let 4) (ordered-let 0) (ordered-let-calls 4)))')
test "$native" = "$source"
test "$native" = '(16 0 30)'
echo 'PASS native multi-expression let: initializer scope, shadowing, local assignment and ordered results'
