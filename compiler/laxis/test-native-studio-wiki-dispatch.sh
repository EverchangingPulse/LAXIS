#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
mkdir -p src/lib lib
cp "$source_root/lib/"{sequence,wiki}.lxs src/lib/
cp "$source_root/lib/"wiki-{entries,terms}.lxd lib/
printf '%s\n' '(load "src/lib/sequence.lxs")' '(load "src/lib/wiki.lxs")' > navigation.lxs
sed -n '228,286p' "$source_root/android/app/src/main/assets/studio.lxs" >> navigation.lxs
test "$("$@" eval '(compile-file "navigation.lxs")')" = '"navigation.lxc"'
cat > contract.lxs <<'LAXIS'
(assert-equal true (eq? (%g-wiki-dispatch "wiki-search" "cons") (wiki "cons")))
(assert-equal true (eq? (%g-wiki-dispatch "wiki-topic" "car") (wiki 'car)))
(assert-equal 'car (car %g-wiki-current))
(%g-wiki-dispatch "wiki-back" "")
(assert-equal "cons" (car %g-wiki-current))
(%g-wiki-dispatch "wiki-search" "delay")
(%g-wiki-dispatch "wiki-markup" "")
(assert-equal true %g-wiki-show-markup)
(%g-wiki-dispatch "wiki-markup" "")
(assert-equal false %g-wiki-show-markup)
(%g-wiki-dispatch "wiki-close" "")
(assert-equal nil %g-wiki-current)
(assert-equal nil %g-wiki-history)
true
LAXIS
actual=$("$@" eval '(do (load "navigation.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "navigation.lxs") (load "contract.lxs"))')
test "$actual" = true
test "$actual" = "$expected"
echo 'PASS: original graphical Wiki dispatch preserves search, topic, back, markup toggle and close'
