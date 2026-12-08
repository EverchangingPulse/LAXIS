#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-config-argv /,$d' "$source_root/lib/git.lxs" > remote-argv.lxs
test "$("$@" eval '(compile-file "remote-argv.lxs")')" = '"remote-argv.lxc"'
cat > contract.lxs <<'LAXIS'
(defn result (x)
    (try (git-remote-argv x) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result nil) (result (list ''verbose))
      (result (list ''add ''upstream "fixture-repo"))
      (result (list ''change-url "origin" "fixture-new"))
      (result (list ''other "origin" "fixture-repo"))
      (result (list ''other "--flag" "fixture-repo"))
      (result (list ''other "origin" ""))
      (result (list ''add 42 "fixture-repo"))
      (result (list ''add "origin" ''-flag))
      (result (list 'verbose)) (result (list ''add "origin"))
      (result (list ''add "origin" "fixture-repo" "extra")))
LAXIS
actual=$("$@" eval '(do (load "remote-argv.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "remote-argv.lxs") (load "contract.lxs"))')
test "${actual//remote-argv.lxc/remote-argv.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    '(("remote" "-v") ("remote" "-v") ("remote" "add" "upstream" "fixture-repo") ("remote" "set-url" "origin" "fixture-new") ('*'Expected '*"change-url"*'Use semantic modes, not Git flags'*'Empty Git operand'*'Invalid remote arguments'*) ;;
    *) printf 'Unexpected Git remote argv result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "remote-argv.lxc") (list (car (function-info git-remote-argv)) (car (function-info git-mode?)) (car (function-info git-operand))))')" = '(native native native)'
cat > rebind-mode.lxs <<'LAXIS'
(def calls 0)
(defn git-mode? (x mode) (set calls (+ calls 1)) true)
(list (git-remote-argv nil)
      (try (git-remote-argv (list ''verbose)) (catch error c (ex-message c))) calls)
LAXIS
cat > rebind-operand.lxs <<'LAXIS'
(def calls 0)
(defn git-operand (x) (set calls (+ calls 1)) "forged")
(list (git-remote-argv (list ''verbose))
      (try (git-remote-argv (list ''add "origin" "fixture-repo")) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "remote-argv.lxc") (load "rebind-mode.lxs"))')
case "$rejected" in
    '(("remote" "-v") "'*'verified native target: git-mode?'*' 0)'|'(("remote" "-v") "'*'original git-mode? binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git mode result: %s\n' "$rejected" >&2; exit 1 ;;
esac
rejected=$("$@" eval '(do (load "remote-argv.lxc") (load "rebind-operand.lxs"))')
case "$rejected" in
    '(("remote" "-v") "'*'verified native target: git-operand'*' 0)'|'(("remote" "-v") "'*'original git-operand binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git operand result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git remote argv matches twelve interpreter inputs, conditions and traces, and rejects both replaced dependencies'
