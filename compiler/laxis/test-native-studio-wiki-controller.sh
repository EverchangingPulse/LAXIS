#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
mkdir -p src/lib lib
cp "$source_root/lib/"{sequence,wiki}.lxs src/lib/
cp "$source_root/lib/"wiki-{entries,terms}.lxd lib/
printf '%s\n' '(load "src/lib/sequence.lxs")' '(load "src/lib/wiki.lxs")' > controller.lxs
sed -n '228,261p' "$source_root/android/app/src/main/assets/studio.lxs" >> controller.lxs
test "$("$@" eval '(compile-file "controller.lxs")')" = '"controller.lxc"'
query='(list (g-wiki "") (eq? (g-wiki "cons") (wiki "cons")) (eq? (g-wiki "car") (wiki "car")) (do (%g-wiki-back) (car %g-wiki-current)) %g-wiki-show-markup)'
actual=$("$@" eval "(do (load \"controller.lxc\") $query)")
expected=$("$@" eval "(do (load \"controller.lxs\") $query)")
test "$actual" = "$expected"
test "$actual" = '("Search for a LAXIS symbol or feature." true true "cons" false)'
cat > rebind.lxs <<'LAXIS'
(def calls 0)
(set %wiki-result (fn (query) (set calls (+ calls 1)) nil))
(assert-equal "Search for a LAXIS symbol or feature." (g-wiki ""))
(assert-equal "compiled expression requires a verified native target: %wiki-result"
    (try (g-wiki "cons") (catch error c (ex-message c))))
(assert-equal 0 calls)
true
LAXIS
test "$("$@" eval '(do (load "controller.lxc") (load "rebind.lxs"))')" = true
echo 'PASS: original graphical Wiki controller uses native Wiki, history and checked resolver identity'
