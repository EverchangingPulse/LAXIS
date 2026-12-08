#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed -n '232,235p' "$source_root/android/app/src/main/assets/studio.lxs" > field.lxs
test "$("$@" eval '(compile-file "field.lxs")')" = '"field.lxc"'
query='(list (%g-wiki-field (quote ((text . "first") (text . "later"))) (quote text)) (%g-wiki-field (quote ((text . "known"))) (quote links)) (%g-wiki-field (quote ((options . (a b)))) (quote options)) (%g-wiki-field nil (quote text)))'
actual=$("$@" eval "(do (load \"field.lxc\") $query)")
expected=$("$@" eval "(do (load \"field.lxs\") $query)")
test "$actual" = "$expected"
test "$actual" = '("first" () (a b) ())'
echo 'PASS: original graphical Wiki field lookup and first-match order'
