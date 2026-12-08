#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-diff-argv /,$d' "$source_root/lib/git.lxs" > status-argv.lxs
test "$("$@" eval '(compile-file "status-argv.lxs")')" = '"status-argv.lxc"'
cat > contract.lxs <<'LAXIS'
(defn result (x)
    (try (git-status-argv x) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result nil) (result (list ''short)) (result (list ''long))
      (result (list ''other)) (result (list 'short)) (result (list "short"))
      (result (list ''short ''long)) (result false) (result '(quote . short)))
LAXIS
actual=$("$@" eval '(do (load "status-argv.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "status-argv.lxs") (load "contract.lxs"))')
test "${actual//status-argv.lxc/status-argv.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    '(("status" "--short") ("status" "--short") ("status" "--long") ('*'Expected '*"long"*'Unexpected status arguments'*) ;;
    *) printf 'Unexpected Git status argv result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "status-argv.lxc") (list (car (function-info git-status-argv)) (car (function-info git-mode?))))')" = '(native native)'
cat > rejection.lxs <<'LAXIS'
(def calls 0)
(defn git-mode? (x mode) (set calls (+ calls 1)) true)
(list (git-status-argv nil)
      (try (git-status-argv (list ''short)) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "status-argv.lxc") (load "rejection.lxs"))')
case "$rejected" in
    '(("status" "--short") "'*'verified native target: git-mode?'*' 0)'|'(("status" "--short") "'*'original git-mode? binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git mode result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git status argv matches nine interpreter inputs, conditions and traces, and rejects a replaced mode binding'
