#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-commit-argv /,$d' "$source_root/lib/git.lxs" > log-options.lxs
test "$("$@" eval '(compile-file "log-options.lxs")')" = '"log-options.lxc"'
cat > contract.lxs <<'LAXIS'
(defn result (x)
    (try (git-log-options x 'detailed 30 false false) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result nil) (result (list ''oneline)) (result (list ''detailed))
      (result (list ''oneline ''limit 80)) (result (list ''limit 1 ''oneline))
      (result (list ''limit 1000)) (result (list ''limit 0))
      (result (list ''limit 1001)) (result (list ''limit "invalid"))
      (result (list ''limit)) (result (list ''limit 2 ''limit 3))
      (result (list ''oneline ''detailed)) (result (list ''unknown)))
LAXIS
actual=$("$@" eval '(do (load "log-options.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "log-options.lxs") (load "contract.lxs"))')
test "${actual//log-options.lxc/log-options.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    '(("log" "-n" "30") ("log" "-n" "30" "--oneline") ("log" "-n" "30") ("log" "-n" "80" "--oneline") ("log" "-n" "1" "--oneline") ("log" "-n" "1000") ('*'Log limit must be 1..1000'*'Log limit must be an integer'*'Duplicate log style'*) ;;
    *) printf 'Unexpected Git log options result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "log-options.lxc") (list (car (function-info git-log-options)) (car (function-info git-mode?))))')" = '(native native)'
cat > rejection.lxs <<'LAXIS'
(def calls 0)
(defn git-mode? (x mode) (set calls (+ calls 1)) true)
(list (git-log-options nil 'detailed 30 false false)
      (try (git-log-options (list ''oneline) 'detailed 30 false false)
           (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "log-options.lxc") (load "rejection.lxs"))')
case "$rejected" in
    '(("log" "-n" "30") "'*'verified native target: git-mode?'*' 0)'|'(("log" "-n" "30") "'*'original git-mode? binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git mode result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git log options matches thirteen interpreter inputs, conditions and traces, and rejects a replaced mode binding'
