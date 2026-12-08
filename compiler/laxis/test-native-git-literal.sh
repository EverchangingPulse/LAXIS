#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-operand /,$d' "$source_root/lib/git.lxs" > literal.lxs
test "$("$@" eval '(compile-file "literal.lxs")')" = '"literal.lxc"'
cat > contract.lxs <<'LAXIS'
(defn result (x)
    (try (git-literal x) (catch error c (list (condition-type c) (ex-message c) (ex-data c)))))
(list (result "hé") (result "") (result "'quoted") (result ''short) (result ''-flag)
      (result 'short) (result '(quote "short")) (result '(quote . short))
      (result '(quote short long)) (result nil) (result 42))
LAXIS
actual=$("$@" eval '(do (load "literal.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "literal.lxs") (load "contract.lxs"))')
test "$actual" = "$expected"
case "$actual" in
    '("hé" "" "'"'"'quoted" "short" "-flag" ('*'Use a quoted symbol or a double-quoted string'*) ;;
    *) printf 'Unexpected Git literal result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "literal.lxc") (list (car (function-info git-literal)) (car (function-info git-quoted-symbol?))))')" = '(native native)'
cat > rejection.lxs <<'LAXIS'
(def calls 0)
(defn git-quoted-symbol? (x) (set calls (+ calls 1)) true)
(list (git-literal "untouched") (try (git-literal ''short) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "literal.lxc") (load "rejection.lxs"))')
case "$rejected" in
    '("untouched" "'*'verified native target: git-quoted-symbol?'*' 0)'|'("untouched" "'*'original git-quoted-symbol? binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git literal result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git literal matches eleven interpreter cases and protects its native predicate dependency'
