#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn lazy-array /,$d' "$source_root/lib/lazy.lxs" > validation.lxs
test "$("$@" eval '(compile-file "validation.lxs")')" = '"validation.lxc"'
cat > contract.lxs <<'LAXIS'
(def calls 0)
(def promise (make-promise (fn () (set calls (+ calls 1)) 42)))
(def other (new (class 'fixture-other nil nil)))
(def many nil)
(def i 0)
(loop (< i 512) (set many (cons promise many)) (set i (+ i 1)))
(defn result (x)
    (try (%lazy-array-promises? x) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result nil) (result (list promise)) (result many)
      (result (list 42)) (result (list other))
      (result (list promise other)) (result (cons 42 'dotted))
      (result (cons promise 'dotted)) (raw-slot promise 'state) calls)
LAXIS
actual=$("$@" eval '(do (load "validation.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "validation.lxs") (load "contract.lxs"))')
test "${actual//validation.lxc/validation.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    '(true true true false false false false ('*'car requires a list or pair'*' pending 0)') ;;
    *) printf 'Unexpected lazy-array predicate result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "validation.lxc") (car (function-info %lazy-array-promises?)))')" = native
cat > rejection.lxs <<'LAXIS'
(def calls 0)
(def promise (make-promise (fn () 42)))
(defn class-of (x) (set calls (+ calls 1)) %promise-class)
(list (%lazy-array-promises? (list 42))
      (try (%lazy-array-promises? (list promise)) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "validation.lxc") (load "rejection.lxs"))')
case "$rejected" in
    '(false "'*'original class-of binding'*' 0)'|'(false "'*'canonical class-of binding'*' 0)') ;;
    *) printf 'Unexpected rebound class-of result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original lazy array promise validator matches interpreter results and traces, preserves pending promises, and rejects rebound class-of'
