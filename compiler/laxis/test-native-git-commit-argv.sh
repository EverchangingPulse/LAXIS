#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-switch-argv /,$d' "$source_root/lib/git.lxs" > commit-argv.lxs
test "$("$@" eval '(compile-file "commit-argv.lxs")')" = '"commit-argv.lxc"'
cat > contract.lxs <<'LAXIS'
(defn result (x)
    (try (git-commit-argv x) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result (list ''message "hello world")) (result (list ''message "hé"))
      (result (list ''message ''tag)) (result (list ''message ""))
      (result (list ''message 42)) (result (list ''other "text"))
      (result (list 'message "text")) (result nil)
      (result (list ''message))
      (result (list ''message "text" "extra")))
LAXIS
actual=$("$@" eval '(do (load "commit-argv.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "commit-argv.lxs") (load "contract.lxs"))')
test "${actual//commit-argv.lxc/commit-argv.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    '(("commit" "-m" "hello world") ("commit" "-m" "hé") ("commit" "-m" "tag") ('*'Commit message is empty'*'Use a quoted symbol or a double-quoted string'*'Expected (commit '*'"'*) ;;
    *) printf 'Unexpected Git commit argv result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "commit-argv.lxc") (list (car (function-info git-commit-argv)) (car (function-info git-mode?)) (car (function-info git-literal))))')" = '(native native native)'
cat > rebind-mode.lxs <<'LAXIS'
(def calls 0)
(defn git-mode? (x mode) (set calls (+ calls 1)) true)
(list (try (git-commit-argv (list ''message "text")) (catch error c (ex-message c))) calls)
LAXIS
cat > rebind-literal.lxs <<'LAXIS'
(def calls 0)
(defn git-literal (x) (set calls (+ calls 1)) "forged")
(list (try (git-commit-argv (list ''other "text")) (catch error c (ex-message c)))
      (try (git-commit-argv (list ''message "text")) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "commit-argv.lxc") (load "rebind-mode.lxs"))')
case "$rejected" in
    *'verified native target: git-mode?'*' 0)'|*'original git-mode? binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git mode result: %s\n' "$rejected" >&2; exit 1 ;;
esac
rejected=$("$@" eval '(do (load "commit-argv.lxc") (load "rebind-literal.lxs"))')
case "$rejected" in
    '("Expected '*"message"*'verified native target: git-literal'*' 0)'|'("Expected '*"message"*'original git-literal binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git literal result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git commit argv matches ten interpreter inputs, conditions and traces, and rejects both replaced dependencies'
