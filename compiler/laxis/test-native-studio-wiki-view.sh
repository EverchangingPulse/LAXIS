#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
mkdir -p src/lib lib
cp "$source_root/lib/"{sequence,ui,wiki}.lxs src/lib/
cp "$source_root/lib/"wiki-{entries,terms}.lxd lib/
printf '%s\n' '(load "src/lib/sequence.lxs")' '(load "src/lib/ui.lxs")' '(load "src/lib/wiki.lxs")' > view.lxs
sed -n '228,/^(%wiki-load!/{ /^(%wiki-load!/!p; }' "$source_root/android/app/src/main/assets/studio.lxs" >> view.lxs
test "$("$@" eval '(compile-file "view.lxs")')" = '"view.lxc"'
cat > contract.lxs <<'LAXIS'
(%g-wiki-dispatch "wiki-search" "delay")
(def explanation (%g-wiki-view))
(assert-equal "col" (car explanation))
(%g-wiki-dispatch "wiki-markup" "")
(def markup (%g-wiki-view))
(assert-equal "col" (car markup))
(assert-equal false (eq? explanation markup))
(assert-equal "button" (car (at (at markup 6) 2)))
(assert-equal "Explanation" (at (at (at markup 6) 2) 3))
(list explanation markup)
LAXIS
actual=$("$@" eval '(do (load "view.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "view.lxs") (load "contract.lxs"))')
test "$actual" = "$expected"
echo 'PASS: original graphical Wiki creates matching explanation, topics and markup view models'
