#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
# Preserve the original definitions, their relative order, and every source
# line. Skip unrelated declarations between the two native merge groups.
awk '
/^\(defn alien-structural-replay / { omit=1 }
/^\(defn alien-parameter-list\? / { omit=0 }
/^\(defn alien-join / { exit }
{ print omit ? "" : $0 }
' "$root/lib/alien-git.lxs" >alien-merge.lxs
test "$("$@" eval '(compile-file "alien-merge.lxs")')" = '"alien-merge.lxc"'
cat >contract.lxs <<'LAXIS'
(assert-equal true (alien-parameter-list? '(one two)))
(assert-equal false (alien-parameter-list? '(one one)))
(assert-equal false (alien-parameter-list? '(one &rest more)))
(assert-equal false (alien-parameter-list? '(one "two")))
(assert-equal '(true (nil nil (three))) (alien-parameter-gaps '(one two) '(one two three) nil))
(assert-equal '(false parameter-removed) (alien-parameter-gaps '(one two) '(one) nil))
(assert-equal '(false parameter-reordered) (alien-parameter-gaps '(one two) '(two one) nil))
(assert-equal '(true (a one b)) (alien-merge-gaps '(one) '((a) nil) '(nil (b))))
(assert-equal '(false parameter-order-conflict (a) (b)) (alien-merge-gaps '(one) '((a) nil) '((b) nil)))
(assert-equal '(true (start one two end)) (alien-merge-parameters '(one two) '(start one two) '(one two end)))
(assert-equal '(false duplicate-parameter) (alien-merge-parameters '(one) '(extra one) '(one extra)))
(assert-equal '(false unsupported-parameter-list) (alien-merge-parameters '(one) '(&rest one) '(one)))
(assert-equal true (alien-declaration? '(defn work (a) a)))
(assert-equal false (alien-declaration? '(defn work a a)))
(assert-equal '(defn work) (alien-declaration-key '(defn work (a) a)))
(assert-equal '(true (node 3 4)) (alien-three-way '(node 1 2) '(node 3 2) '(node 1 4)))
(assert-equal '(false structural-conflict (1) 1 2 3) (alien-three-way '(node 1) '(node 2) '(node 3)))
(assert-equal '(true (defn work (start one end) (list 3 2)))
    (alien-three-way '(defn work (one) (list 1 2))
                     '(defn work (start one) (list 3 2))
                     '(defn work (one end) (list 1 2))))
(assert-equal '(false declaration-identity-conflict)
    (alien-three-way '(defn work (one) one) '(defn left (one) one) '(defn right (one) one)))
(try (alien-three-way-lists '(node) 42 '(node) nil 0)
     (catch error c (print (ex-message c))))
true
LAXIS
interpreter=$("$@" run alien-merge.lxs contract.lxs)
native=$("$@" eval '(do (load "alien-merge.lxc") (load "contract.lxs"))')
test "$native" = "$interpreter"$'\ntrue' || { printf 'Interpreter:\n%s\nNative:\n%s\n' "$interpreter" "$native"; exit 1; }
cat >rebind.lxs <<'LAXIS'
(def calls 0)
(set alien-merge-declaration (fn (a b c) (set calls (+ calls 1)) nil))
(assert-equal '(true 2) (alien-three-way 1 1 2))
(assert-equal "compiled expression requires a verified native target: alien-merge-declaration"
    (try (alien-three-way '(defn f (x) x) '(defn f (a x) x) '(defn f (x b) x))
         (catch error c (ex-message c))))
(assert-equal 0 calls)
(set symbol? (fn (x) (set calls (+ calls 1)) true))
(assert-equal "compiled predicate call requires verified native unary leaf"
    (try (alien-parameter-list? '(one)) (catch error c (ex-message c))))
(assert-equal 0 calls)
LAXIS
test "$("$@" eval '(do (load "alien-merge.lxc") (load "rebind.lxs"))')" = true
echo 'Native Alien Git merge: 19 structural and parameter cases, operand error order, and checked merge binding passed'
