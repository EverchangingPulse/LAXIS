#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-clone-argv /,$d' "$source_root/lib/git.lxs" > network-argv.lxs
test "$("$@" eval '(compile-file "network-argv.lxs")')" = '"network-argv.lxc"'
cat > contract.lxs <<'LAXIS'
(defn result (op x)
    (try (git-network-argv op x) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result "pull" nil) (result "fetch" nil) (result "push" (list ''fixture-remote))
      (result "pull" (list "fixture-remote" ''fixture-branch))
      (result "fetch" (list "" "--flag")) (result "fetch" (list "--flag" ""))
      (result "push" (list "fixture-remote" 42))
      (result "pull" (list 42 "--flag" "extra")))
LAXIS
actual=$("$@" eval '(do (load "network-argv.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "network-argv.lxs") (load "contract.lxs"))')
test "${actual//network-argv.lxc/network-argv.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    '(("pull" "--ff-only" "origin") ("fetch" "origin") ("push" "fixture-remote") ("pull" "--ff-only" "fixture-remote" "fixture-branch") ('*'Empty Git operand'*'Use semantic modes, not Git flags'*'Expected optional remote and branch'*) ;;
    *) printf 'Unexpected Git network argv result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "network-argv.lxc") (list (car (function-info git-network-argv)) (car (function-info git-operand))))')" = '(native native)'
cat > rebind-operand.lxs <<'LAXIS'
(def calls 0)
(defn git-operand (x) (set calls (+ calls 1)) "forged")
(list (git-network-argv "pull" nil)
      (try (git-network-argv "fetch" (list "fixture-remote")) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "network-argv.lxc") (load "rebind-operand.lxs"))')
case "$rejected" in
    '(("pull" "--ff-only" "origin") "'*'verified native unary callback'*' 0)'|'(("pull" "--ff-only" "origin") "'*'original git-operand binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git operand result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git network argv matches eight data-only inputs, complete error traces and mapped order, and rejects a replaced operand'
