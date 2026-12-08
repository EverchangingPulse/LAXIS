#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
source="$source_root/android/app/src/main/assets/studio.lxs"
awk '
/^\(defn %g-wiki-(topic|markup-text) / { keep=1 }
/^\(defn %g-wiki-(dispatch|view) / { keep=0 }
{ print keep ? $0 : "" }
/^\(defn %g-wiki-view / { exit }
' "$source" > topics.lxs
test "$("$@" eval '(compile-file "topics.lxs")')" = '"topics.lxc"'
cat > contract.lxs <<'LAXIS'
(assert-equal 'car (%g-wiki-topic '(cons car cdr) "car"))
(assert-equal nil (%g-wiki-topic '(cons car cdr) "map"))
(assert-equal nil (%g-wiki-topic nil "car"))
(assert-equal "" (%g-wiki-markup-text nil))
(assert-equal "cons\n(cons a b)\n\ncar\n(car pair)\n\n" (%g-wiki-markup-text '((cons . "(cons a b)") (car . "(car pair)"))))
(list (%g-wiki-topic '(cons car cdr) "car") (%g-wiki-markup-text '((cons . "(cons a b)") (car . "(car pair)"))))
LAXIS
actual=$("$@" eval '(do (load "topics.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "topics.lxs") (load "contract.lxs"))')
test "$actual" = "$expected"
echo 'PASS: original graphical Wiki topic selection and markup match the interpreter'
