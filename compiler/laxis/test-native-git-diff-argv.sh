#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-log-options /,$d' "$source_root/lib/git.lxs" > diff-argv.lxs
test "$("$@" eval '(compile-file "diff-argv.lxs")')" = '"diff-argv.lxc"'
cat > contract.lxs <<'LAXIS'
(defn result (x)
    (try (git-diff-argv x) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result nil) (result (list ''staged)) (result (list ''unstaged))
      (result (list ''other)) (result (list 'staged)) (result (list "staged"))
      (result (list ''staged ''unstaged)) (result false) (result '(quote . staged)))
LAXIS
actual=$("$@" eval '(do (load "diff-argv.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "diff-argv.lxs") (load "contract.lxs"))')
test "${actual//diff-argv.lxc/diff-argv.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    '(("diff") ("diff" "--cached") ("diff") ('*'Expected '*"unstaged"*'Unexpected diff arguments'*) ;;
    *) printf 'Unexpected Git diff argv result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "diff-argv.lxc") (list (car (function-info git-diff-argv)) (car (function-info git-mode?))))')" = '(native native)'
cat > rejection.lxs <<'LAXIS'
(def calls 0)
(defn git-mode? (x mode) (set calls (+ calls 1)) true)
(list (git-diff-argv nil)
      (try (git-diff-argv (list ''staged)) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "diff-argv.lxc") (load "rejection.lxs"))')
case "$rejected" in
    '(("diff") "'*'verified native target: git-mode?'*' 0)'|'(("diff") "'*'original git-mode? binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git mode result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git diff argv matches nine interpreter inputs, conditions and traces, and rejects a replaced mode binding'
