#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-no-args /,$d' "$source_root/lib/git.lxs" > operand.lxs
test "$("$@" eval '(compile-file "operand.lxs")')" = '"operand.lxc"'
cat > contract.lxs <<'LAXIS'
(defn result (x)
    (try (git-operand x) (catch error c (list (condition-type c) (ex-message c) (ex-data c)))))
(list (result "hé") (result "a b") (result ''main)
      (result "") (result "-") (result "--flag") (result ''-flag)
      (result 'main) (result '(quote "main")) (result nil) (result 42))
LAXIS
actual=$("$@" eval '(do (load "operand.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "operand.lxs") (load "contract.lxs"))')
test "$actual" = "$expected"
case "$actual" in
    '("hé" "a b" "main" ('*'Empty Git operand'*'Use semantic modes, not Git flags'*'Use a quoted symbol or a double-quoted string'*) ;;
    *) printf 'Unexpected Git operand result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "operand.lxc") (list (car (function-info git-operand)) (car (function-info git-literal))))')" = '(native native)'
cat > rejection.lxs <<'LAXIS'
(def calls 0)
(defn git-literal (x) (set calls (+ calls 1)) "forged")
(list (try (git-operand "main") (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "operand.lxc") (load "rejection.lxs"))')
case "$rejected" in
    *'verified native target: git-literal'*' 0)'|*'original git-literal binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git operand result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git operand matches eleven interpreter cases and protects its native literal dependency'
