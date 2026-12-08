#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn meta-pass /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-specialize)))')" = native
cat > contract.lxs <<'LAXIS'
(defn result (definition constants)
    (try (meta-specialize 'fast definition constants) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(def typed '(defn original ((x :i64) (y :i64)) :i64 (+ x y)))
(list (result typed nil) (result typed '((x 40))) (result typed '((y 2) (x 40)))
      (result '(defn original ((x :i64) (y :i64)) :i64 (if true (+ x 2) (unused))) '((x 40)))
      (result typed '((z 40))) (result typed '((x "40")))
      (result '(defn original ((x :f64)) :f64 (+ x 2)) '((x 40)))
      (result '(defn malformed (x) (+ x 1)) nil) (result 'atom nil))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    '((defn fast ((x :i64) (y :i64)) :i64 (+ x y)) (defn fast ((y :i64)) :i64 (+ 40 y)) (defn fast () :i64 42) (defn fast ((y :i64)) :i64 42) '*) ;;
    *) printf 'Unexpected specialization output: %s\n' "$actual" >&2; exit 1 ;;
esac
cat > rebind.lxs <<'LAXIS'
(def calls 0)
(defn meta-assoc (key values) (set calls (+ calls 1)) nil)
(list (try (meta-specialize 'fast '(defn original ((x :i64)) :i64 (+ x 2)) nil)
           (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "meta-prefix.lxc") (load "rebind.lxs"))')
case "$rejected" in
    '("'*'verified native target: meta-assoc'*' 0)'|'("'*'original meta-assoc binding'*' 0)') ;;
    *) printf 'Unexpected rebound specialization dependency: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Meta specialization matches nine interpreter outcomes and rejects a replaced dependency before calling it'
