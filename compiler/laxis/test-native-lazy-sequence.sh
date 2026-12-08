#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
cp "$root/lib/sequence.lxs" sequence.lxs

# The worker's exact callback must be in the same authenticated module set.
# The separate contract file only drives calls and checks their results.
cat >sequence-entry.lxs <<'LAXIS'
(load "sequence.lxs")
(defn native-thunk () (cond ((null? nil) (list 7))))
(defn native-increment (n) (+ n 1))
LAXIS
cat >contract.lxs <<'LAXIS'
(assert-equal '(1 2) (take 2 '(1 2 3)))
(assert-equal nil (take 0 '(1 2 3)))
(def native-tail (lazy-list native-thunk))
(assert-equal true (lazy-list? native-tail))
(assert-equal false (lazy-list? '(7)))
(assert-equal nil (take 0 native-tail))
(assert-equal 'pending (raw-slot (raw-slot native-tail 'promise) 'state))
(assert-equal '(7) (take 3 native-tail))
(assert-equal 'forced (raw-slot (raw-slot native-tail 'promise) 'state))
(assert-equal '(7) (take 3 native-tail))
(def inputs (range 0 128))
(assert-equal (map native-increment inputs) (parallel-map-part native-increment inputs 128 2))
LAXIS
test "$("$@" eval '(compile-file "sequence-entry.lxs")')" = '"sequence-entry.lxc"'
test "$("$@" eval '(do (load "sequence-entry.lxc") (load "contract.lxs"))')" = true
echo 'Native sequence: 10 assertions passed, including 128 ordered results from two worker tasks'
