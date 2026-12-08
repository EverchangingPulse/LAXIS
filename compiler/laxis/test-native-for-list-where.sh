#!/usr/bin/env bash
# Pass the compiler CLI, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the LAXIS compiler CLI command' >&2; exit 2; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
cat > guarded.lxs <<'LAXIS'
(def trace nil)
(defn collect-items (threshold input)
    (for/list ((item (do (set trace (list 'source)) input))
               (where (do (set trace (append trace (list (list 'check item)))) (> item threshold))))
        (set trace (append trace (list (list 'emit item))))
        (if (= item 3) nil (* 10 item))))
(defn collect-shadow (item)
    (let ((out (for/list ((item (list item (+ 1 item))) (where true)) (* item 2))))
        (list out item)))
(defn collect-error (input)
    (for/list ((item input) (where true))
        (if (= item 2) (error "first body error") item)))
LAXIS
test "$("$@" eval '(compile-file "guarded.lxs")')" = '"guarded.lxc"'
test "$("$@" eval '(do (load "guarded.lxc") (car (function-info collect-items)))')" = native
expr='(let ((out (collect-items 1 (list 1 2 3 4)))) (list out trace (collect-shadow 8) (collect-items 10 (list 2)) trace))'
native=$("$@" eval "(do (load \"guarded.lxc\") $expr)")
stock=$("$@" eval "(do (load \"guarded.lxs\") $expr)")
test "$native" = "$stock"
test "$native" = '((20 () 40) (source (check 1) (check 2) (emit 2) (check 3) (emit 3) (check 4) (emit 4)) ((16 18) 8) () (source (check 2)))'
for suffix in lxs lxc; do
    if "$@" eval "(do (load \"guarded.$suffix\") (collect-items 0 42))" > "improper-$suffix.log" 2>&1; then
        echo 'A non-list source unexpectedly succeeded' >&2; exit 1
    fi
    if "$@" eval "(do (load \"guarded.$suffix\") (collect-error (list 1 2 3)))" > "body-$suffix.log" 2>&1; then
        echo 'Body error unexpectedly succeeded' >&2; exit 1
    fi
done
cmp <(head -1 improper-lxs.log) <(head -1 improper-lxc.log)
cmp <(head -1 body-lxs.log) <(head -1 body-lxc.log)
echo 'PASS native for/list: one source evaluation, interleaved effects, nil output, shadowing and errors'
