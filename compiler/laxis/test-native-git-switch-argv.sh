#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-remote-argv /,$d' "$source_root/lib/git.lxs" > switch-argv.lxs
test "$("$@" eval '(compile-file "switch-argv.lxs")')" = '"switch-argv.lxc"'
cat > contract.lxs <<'LAXIS'
(defn result (x)
    (try (git-switch-argv x) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result (list "main")) (result (list ''main)) (result (list ''create "hé"))
      (result (list ''create ''feature)) (result (list "--bad"))
      (result (list ''create ''-bad)) (result (list ""))
      (result (list ''create 42)) (result (list ''other "main"))
      (result (list 'create "main")) (result nil)
      (result (list ''create "one" "two")))
LAXIS
actual=$("$@" eval '(do (load "switch-argv.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "switch-argv.lxs") (load "contract.lxs"))')
test "${actual//switch-argv.lxc/switch-argv.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    '(("switch" "main") ("switch" "main") ("switch" "-c" "hé") ("switch" "-c" "feature") ('*'Use semantic modes, not Git flags'*'Empty Git operand'*'Expected (switch branch)'*) ;;
    *) printf 'Unexpected Git switch argv result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "switch-argv.lxc") (list (car (function-info git-switch-argv)) (car (function-info git-mode?)) (car (function-info git-operand))))')" = '(native native native)'
cat > rebind-mode.lxs <<'LAXIS'
(def calls 0)
(defn git-mode? (x mode) (set calls (+ calls 1)) true)
(list (git-switch-argv (list "main"))
      (try (git-switch-argv (list ''create "main")) (catch error c (ex-message c))) calls)
LAXIS
cat > rebind-operand.lxs <<'LAXIS'
(def calls 0)
(defn git-operand (x) (set calls (+ calls 1)) "forged")
(list (try (git-switch-argv (list "main")) (catch error c (ex-message c)))
      (try (git-switch-argv (list ''create "main")) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "switch-argv.lxc") (load "rebind-mode.lxs"))')
case "$rejected" in
    '(("switch" "main") "'*'verified native target: git-mode?'*' 0)'|'(("switch" "main") "'*'original git-mode? binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git mode result: %s\n' "$rejected" >&2; exit 1 ;;
esac
rejected=$("$@" eval '(do (load "switch-argv.lxc") (load "rebind-operand.lxs"))')
case "$rejected" in
    *'verified native target: git-operand'*'verified native target: git-operand'*' 0)'|*'original git-operand binding'*'original git-operand binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git operand result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git switch argv matches twelve interpreter inputs, conditions and traces, and rejects both replaced dependencies'
