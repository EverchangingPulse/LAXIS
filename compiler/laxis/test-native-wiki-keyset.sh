#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn %wiki-check-keys/,$d' "$root/lib/wiki.lxs" >wiki-prefix.lxs
test "$("$@" eval '(compile-file "wiki-prefix.lxs")')" = '"wiki-prefix.lxc"'
cat >contract.lxs <<'LAXIS'
(assert-equal true (dictionary-get (%wiki-key-set '(first second)) 'first))
(assert-equal true (dictionary-get (%wiki-key-set '(first second)) 'second))
(assert-equal false (dictionary-contains? (%wiki-key-set '(first second)) 'missing))
(assert-equal nil (dictionary-get (%wiki-key-set nil) 'first))
(assert-equal "duplicate dictionary key" (try (%wiki-key-set '(first first)) (catch error c (ex-message c))))
LAXIS
test "$("$@" eval '(do (load "wiki-prefix.lxc") (load "contract.lxs"))')" = true
echo 'Wiki key-set: 5 cases passed'
