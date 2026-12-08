#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn meta-assoc /,$d' "$source_root/lib/meta.lxs" > meta-equal.lxs
test "$("$@" eval '(compile-file "meta-equal.lxs")')" = '"meta-equal.lxc"'
cat > contract.lxs <<'LAXIS'
(defn tall (n value) (if (< n 1) value (cons (tall (- n 1) value) nil)))
(list (meta-equal? 1 1) (meta-equal? 1 "1") (meta-equal? 'symbol 'symbol)
      (meta-equal? nil nil) (meta-equal? nil '(x)) (meta-equal? '(x) nil)
      (meta-equal? '(1 (2 . 3) ()) '(1 (2 . 3) ()))
      (meta-equal? '(1 (2 . 3) ()) '(1 (2 . 4) ()))
      (meta-equal? '(one . two) '(one . two))
      (meta-equal? '(one . two) '(other . two))
      (meta-equal? '(one . two) '(one . other))
      (meta-equal? (tall 64 'same) (tall 64 'same))
      (meta-equal? (tall 64 'left) (tall 64 'right))
      (meta-equal? (range 256) (range 256))
      (meta-equal? (range 512) (range 512))
      (meta-equal? (range 2048) (range 2048)))
LAXIS
actual=$("$@" eval '(do (load "meta-equal.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-equal.lxs") (load "contract.lxs"))')
test "$actual" = "$expected"
test "$actual" = '(true false true true false false true false true false false true false true true true)'
test "$("$@" eval '(do (load "meta-equal.lxc") (car (function-info meta-equal?)))')" = native
cat > rejection.lxs <<'LAXIS'
(def calls 0)
(defn cdr (x) (set calls (+ calls 1)) nil)
(list (meta-equal? '(left . tail) '(right . tail))
      (try (meta-equal? '(same . left) '(same . right)) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "meta-equal.lxc") (load "rejection.lxs"))')
case "$rejected" in
    '(false "'*'canonical cdr binding'*' 0)'|'(false "'*'original cdr binding'*' 0)') ;;
    *) printf 'Unexpected tail visitation or rebound cdr result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Meta equality matches sixteen interpreter cases and does not visit tails before equal heads'
