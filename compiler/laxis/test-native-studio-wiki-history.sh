#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed -n '228,230p;237,238p;252,261p' "$source_root/android/app/src/main/assets/studio.lxs" > history.lxs
test "$("$@" eval '(compile-file "history.lxs")')" = '"history.lxc"'
query='(list (%g-wiki-open?) (do (set %g-wiki-current (quote (now))) (set %g-wiki-history (quote ((before)))) (set %g-wiki-show-markup true) (%g-wiki-back) (list %g-wiki-current %g-wiki-history %g-wiki-show-markup)) (do (%g-wiki-back) (list %g-wiki-current %g-wiki-history %g-wiki-show-markup)))'
actual=$("$@" eval "(do (load \"history.lxc\") $query)")
expected=$("$@" eval "(do (load \"history.lxs\") $query)")
test "$actual" = "$expected"
test "$actual" = '(false ((before) () false) (() () false))'
echo 'PASS: original graphical Wiki open, back, close, and absent-history semantics'
