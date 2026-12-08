#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
source="$root/lib/alien-git.lxs"
sed '/^(defn alien-ancestor-step?/,$d' "$source" >prefix.lxs
sed -n '/^(defn alien-order-visit /,/^(defn alien-line?/{/^(defn alien-line?/d;p;}' "$source" >order.lxs
cat >entry.lxs <<'LAXIS'
(load "prefix.lxs")
(load "order.lxs")
LAXIS
cat >contract.lxs <<'LAXIS'
(def graph '((A ()) (B (A)) (C (A B))))
(def cycles '((A (B)) (B (A))))
(assert-equal '(true (A B C)) (alien-order '(C) graph))
(assert-equal '(true (A B C)) (alien-order '(B C A) graph))
(assert-equal '(true (C A B)) (alien-order '(C B) '((A ()) (B (A)) (C ()))))
(assert-equal '(true nil) (alien-order nil graph))
(assert-equal '(false missing-dependency Z) (alien-order '(Z) graph))
(assert-equal '(false dependency-cycle A) (alien-order '(A) cycles))
(assert-equal '(false dependency-cycle A) (alien-order-visit 'A graph '(A) '(A)))
LAXIS
"$@" run entry.lxs contract.lxs
test "$("$@" eval '(compile-file "entry.lxs")')" = '"entry.lxc"'
test "$("$@" eval '(do (load "entry.lxc") (load "contract.lxs"))')" = true
echo 'Native Alien Git order: 7 original topological-sort cases passed'
