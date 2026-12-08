#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn %wiki-join/,$d' "$root/lib/wiki.lxs" >wiki-prefix.lxs
test "$("$@" eval '(compile-file "wiki-prefix.lxs")')" = '"wiki-prefix.lxc"'
cat >contract.lxs <<'LAXIS'
(assert-equal '("ab" "previous") (%wiki-finish-word '(98 97) '("previous")))
(assert-equal '("previous") (%wiki-finish-word nil '("previous")))
(assert-equal '("wiki" "ab") (%wiki-scan-words '(87 73 75 73 32 65 66) nil nil))
(assert-equal '("wiki" "clÔjure!?" "alpha" "beta") (%wiki-words "WiKi ClÔjure!? alpha, beta"))
(assert-equal '("wiki" "日本語" "123") (%wiki-words "(#WIKI) 日本語 123"))
(assert-equal '("λ" "_+-?") (%wiki-words "λ, _+-?"))
(assert-equal nil (%wiki-words "  ,  "))
LAXIS
# The harness only calls functions loaded from the authenticated native prefix.
test "$("$@" eval '(do (load "wiki-prefix.lxc") (load "contract.lxs"))')" = true
echo 'Wiki scanner: 7 cases passed'
