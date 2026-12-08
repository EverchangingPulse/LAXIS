#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
awk '
/^\(defn alien-find / { omit=1 }
/^\(defn alien-provider / { omit=0 }
/^\(defn alien-infer-edit / { exit }
{ print omit ? "" : $0 }
' "$root/lib/alien-git.lxs" >alien-references.lxs
test "$("$@" eval '(compile-file "alien-references.lxs")')" = '"alien-references.lxc"'
cat >contract.lxs <<'LAXIS'
(assert-equal 'answer (alien-provider '(def answer 42)))
(assert-equal 'join (alien-provider '(defn join (x) x)))
(assert-equal 'when-ready (alien-provider '(defmacro when-ready (x) x)))
(assert-equal nil (alien-provider '(defn "not-a-symbol" (x) x)))
(assert-equal nil (alien-provider '(def)))
(assert-equal nil (alien-provider '(set elsewhere 42)))
(assert-equal '(join outer join outer)
    (alien-references-in '(defn f (bound) (join bound outer) (join bound outer)) nil))
(assert-equal '(pair external) (alien-references-in '(fn (x) (pair x external)) nil))
(assert-equal '(outside) (alien-references-in '(def value outside) nil))
(assert-equal nil (alien-references-in '(quote (ignored)) nil))
(assert-equal nil (alien-references-in '(quasiquote (ignored)) nil))
(assert-equal nil (alien-references-in '(let ((x unknown)) another) nil))
(assert-equal '(free free other)
    (alien-references-many '(free (free bound) 42 (quote no) other) '(bound)))
(assert-equal nil (alien-references-many nil nil))
true
LAXIS
"$@" run alien-references.lxs contract.lxs
test "$("$@" eval '(do (load "alien-references.lxc") (load "contract.lxs"))')" = true
cat >rebind.lxs <<'LAXIS'
(def calls 0)
(set alien-references-many (fn (forms bound) (set calls (+ calls 1)) nil))
(assert-equal nil (alien-references-in '(quote (ignored)) nil))
(assert-equal "compiled expression requires a verified native target: alien-references-many"
    (try (alien-references-in '(call argument) nil) (catch error c (ex-message c))))
(assert-equal 0 calls)
LAXIS
test "$("$@" eval '(do (load "alien-references.lxc") (load "rebind.lxs"))')" = true
awk '/^\(defn alien-references-many / { print "(print (quote forbidden-effect))" } {print}' \
    alien-references.lxs >with-effect.lxs
test "$("$@" eval '(compile-file "with-effect.lxs")')" = '"with-effect.lxc"'
if "$@" eval '(load "with-effect.lxc")' >refusal.txt 2>&1; then
    echo 'Expected unresolved lexical peer before the intervening effect' >&2
    exit 1
fi
grep -Fq 'unresolved checked lexical peer: alien-references-many' refusal.txt
! grep -Fxq 'forbidden-effect' refusal.txt
echo 'Native Alien Git references: 14 scope/order cases, verified binding, and forward-effect barrier passed'
