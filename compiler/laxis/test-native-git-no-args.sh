#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-status-argv /,$d' "$source_root/lib/git.lxs" > args.lxs
test "$("$@" eval '(compile-file "args.lxs")')" = '"args.lxc"'
cat > contract.lxs <<'LAXIS'
(defn result (x)
    (try (git-no-args x false) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (git-no-args nil 42) (git-no-args nil false) (git-no-args nil nil)
      (let ((output (cons 'original ()))) (eq? output (git-no-args nil output)))
      (result '(extra)) (result false) (result ""))
LAXIS
actual=$("$@" eval '(do (load "args.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "args.lxs") (load "contract.lxs"))')
test "${actual//args.lxc/args.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    '(42 false () true ('*'Unexpected Git arguments'*'git-no-args'*) ;;
    *) printf 'Unexpected Git argument result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "args.lxc") (car (function-info git-no-args)))')" = native
cat > rejection.lxs <<'LAXIS'
(def calls 0)
(defn error (message) (set calls (+ calls 1)) "forged")
(list (git-no-args nil "untouched")
      (try (git-no-args '(extra) false) (catch :error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "args.lxc") (load "rejection.lxs"))')
case "$rejected" in
    '("untouched" "'*'canonical'*' 0)'|'("untouched" "'*'original'*' 0)') ;;
    *) printf 'Unexpected rebound Git argument result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git no-args matches its values, complete original condition traces, and guarded error behavior'
