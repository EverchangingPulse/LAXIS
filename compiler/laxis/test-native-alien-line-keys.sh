#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
awk '
/^\(defn alien-line-key / { include=1 }
/^\(defn alien-line-edges / { exit }
{ print include ? $0 : "" }
' "$root/lib/alien-git.lxs" >alien-line-keys.lxs
test "$("$@" eval '(compile-file "alien-line-keys.lxs")')" = '"alien-line-keys.lxc"'
cat >contract.lxs <<'LAXIS'
(def edit '(E1 "src/file.lxs" 2 "before" "after" nil))
(assert-equal '("src/file.lxs" 2) (alien-line-key edit))
(assert-equal '("src/file.lxs" 2 "after") (alien-line-after edit))
(assert-equal '(nil -2) (alien-line-key '(temporary nil -2 a nil)))
(assert-equal '(nil -2 nil) (alien-line-after '(temporary nil -2 a nil)))
(try (alien-line-key '(E1)) (catch error c (print (list (condition-type c) (ex-message c)))))
(try (alien-line-after '(E1 "src/file.lxs" 2 "before"))
    (catch error c (print (list (condition-type c) (ex-message c)))))
true
LAXIS
interpreter=$("$@" run alien-line-keys.lxs contract.lxs)
native=$("$@" eval '(do (load "alien-line-keys.lxc") (load "contract.lxs"))')
test "$native" = "$interpreter"$'\ntrue'
cat >rebind.lxs <<'LAXIS'
(def calls 0)
(set at (fn (edit index) (set calls (+ calls 1)) nil))
(assert-equal "compiled operation requires its original at binding"
    (try (alien-line-key '(E1 "src" 2)) (catch error c (ex-message c))))
(assert-equal 0 calls)
LAXIS
test "$("$@" eval '(do (load "alien-line-keys.lxc") (load "rebind.lxs"))')" = true
echo 'Native Alien Git line projections: four outcomes, two exact errors, and checked indexing passed'
