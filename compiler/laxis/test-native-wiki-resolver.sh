#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
mkdir lib
cp "$root/lib"/wiki{.lxs,-entries.lxd,-terms.lxd} lib/
test "$("$@" eval '(compile-file "lib/wiki.lxs")')" = '"lib/wiki.lxc"'
cat >contract.lxs <<'LAXIS'
(def postings (dictionary "one" '(alpha gamma) "two" '(beta gamma)))
(assert-equal '(alpha gamma) (%wiki-intersect '(alpha gamma beta) '("one") postings))
(assert-equal '(gamma) (%wiki-intersect '(alpha gamma beta) '("one" "two") postings))
(assert-equal '(alpha gamma beta) (%wiki-intersect '(alpha gamma beta) nil postings))
(assert-equal nil (%wiki-intersect nil '("one" "two") postings))
(assert-equal nil (%wiki-intersect '(alpha gamma beta) '("missing") postings))
(list (wiki 'cons) (wiki "CONS") (wiki 'def) (wiki "nothing-in-this-wiki-has-this-name"))
LAXIS
"$@" eval '(do (load "lib/wiki.lxs") (load "contract.lxs"))' >interpreted.txt
"$@" eval '(do (load "lib/wiki.lxc") (load "contract.lxs"))' >native.txt
cmp interpreted.txt native.txt

cat >rebind.lxs <<'LAXIS'
(def entries-touched 0)
(set %wiki-check-entry (fn (record) (set entries-touched (+ entries-touched 1)) record))
(assert-equal "compiled Wiki requires original module member: %wiki-check-entry"
  (try (wiki 'cons) (catch error c (ex-message c))))
(assert-equal 0 entries-touched)
(assert-equal nil %wiki-tables)
LAXIS
test "$("$@" eval '(do (load "lib/wiki.lxc") (load "rebind.lxs"))')" = true
echo 'Native Wiki: intersection, cold/warm lookup parity and private callback rejection passed'
