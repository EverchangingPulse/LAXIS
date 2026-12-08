#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn git-network-argv /,$d' "$source_root/lib/git.lxs" > config-argv.lxs
test "$("$@" eval '(compile-file "config-argv.lxs")')" = '"config-argv.lxc"'
cat > contract.lxs <<'LAXIS'
(defn result (x)
    (try (git-config-argv x) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result (list ''author-name "Fixture Author"))
      (result (list ''author-email "fixture@example.invalid"))
      (result (list ''author-name ''Fixture))
      (result (list ''other "placeholder")) (result (list "user.name" "placeholder"))
      (result (list ''other "--flag")) (result (list ''other ""))
      (result (list ''other 42)) (result (list ''author-email ''-flag))
      (result nil) (result (list ''author-name))
      (result (list ''author-name "placeholder" "extra")))
LAXIS
actual=$("$@" eval '(do (load "config-argv.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "config-argv.lxs") (load "contract.lxs"))')
test "${actual//config-argv.lxc/config-argv.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    '(("config" "user.name" "Fixture Author") ("config" "user.email" "fixture@example.invalid") ("config" "user.name" "Fixture") ('*'Expected '*"author-email"*'Use semantic modes, not Git flags'*'Empty Git operand'*'Invalid author configuration'*) ;;
    *) printf 'Unexpected Git config argv result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "config-argv.lxc") (list (car (function-info git-config-argv)) (car (function-info git-mode?)) (car (function-info git-operand))))')" = '(native native native)'
cat > rebind-mode.lxs <<'LAXIS'
(def calls 0)
(defn git-mode? (x mode) (set calls (+ calls 1)) true)
(list (try (git-config-argv (list ''other "")) (catch error c (ex-message c)))
      (try (git-config-argv (list ''author-name "placeholder")) (catch error c (ex-message c))) calls)
LAXIS
cat > rebind-operand.lxs <<'LAXIS'
(def calls 0)
(defn git-operand (x) (set calls (+ calls 1)) "forged")
(list (try (git-config-argv nil) (catch error c (ex-message c)))
      (try (git-config-argv (list ''author-name "placeholder")) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "config-argv.lxc") (load "rebind-mode.lxs"))')
case "$rejected" in
    '("Empty Git operand" "'*'verified native target: git-mode?'*' 0)'|'("Empty Git operand" "'*'original git-mode? binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git mode result: %s\n' "$rejected" >&2; exit 1 ;;
esac
rejected=$("$@" eval '(do (load "config-argv.lxc") (load "rebind-operand.lxs"))')
case "$rejected" in
    '("Invalid author configuration" "'*'verified native target: git-operand'*' 0)'|'("Invalid author configuration" "'*'original git-operand binding'*' 0)') ;;
    *) printf 'Unexpected rebound Git operand result: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Git config argv matches twelve interpreter inputs, conditions and traces, and rejects both replaced dependencies'
