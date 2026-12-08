#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
# The shape predicate owns no forward references. Keep its original source and
# line numbers, while leaving the recursive group's late dependencies out.
awk '
/^\(defn alien-three-way-lists / { omit=1 }
/^\(defn alien-three-way-shape\? / { omit=0 }
/^\(defn alien-three-way-step / { exit }
{ print omit ? "" : $0 }
' "$root/lib/alien-git.lxs" >alien-shape.lxs
test "$("$@" eval '(compile-file "alien-shape.lxs")')" = '"alien-shape.lxc"'
cat >contract.lxs <<'LAXIS'
(assert-equal true (alien-three-way-shape? '(root 1 2) '(root 3 2) '(root 1 4)))
(assert-equal true (alien-three-way-shape? '((x y) 1) '((x y) 8) '((x y) 9)))
(assert-equal false (alien-three-way-shape? '(root 1) '(other 1) '(root 1)))
(assert-equal false (alien-three-way-shape? '(root 1) '(root 1) '(other 1)))
(assert-equal false (alien-three-way-shape? '(root 1) '(root) '(root 1)))
(assert-equal false (alien-three-way-shape? '(root 1) '(root 1) '(root)))
(assert-equal false (alien-three-way-shape? nil nil nil))
(assert-equal false (alien-three-way-shape? 3 '(root 1) '(root 1)))
(assert-equal false (alien-three-way-shape? '(root 1) 3 '(root 1)))
(assert-equal false (alien-three-way-shape? '(root 1) '(root 1) 3))
LAXIS
"$@" run alien-shape.lxs contract.lxs
test "$("$@" eval '(do (load "alien-shape.lxc") (load "contract.lxs"))')" = true
cat >rebind.lxs <<'LAXIS'
(def calls 0)
(set alien-equal? (fn (a b) (set calls (+ calls 1)) true))
(assert-equal false (alien-three-way-shape? '(root 1) '(root) '(root 1)))
(assert-equal "compiled expression requires a verified native target: alien-equal?"
    (try (alien-three-way-shape? '(root 1) '(root 1) '(root 1)) (catch error c (ex-message c))))
(assert-equal 0 calls)
LAXIS
test "$("$@" eval '(do (load "alien-shape.lxc") (load "rebind.lxs"))')" = true
echo 'Native Alien Git merge shape: 10 exact parity cases, short-circuit order, and guarded binding passed'
