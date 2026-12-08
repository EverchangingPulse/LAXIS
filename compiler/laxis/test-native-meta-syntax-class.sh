#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn meta-syntax-class-pattern? /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-syntax-class?)))')" = native
cat > contract.lxs <<'LAXIS'
(defn result (value class)
    (try (meta-syntax-class? value class) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result 42 ':integer) (result 1.5 ':integer) (result "42" ':integer)
      (result 'word ':symbol) (result "word" ':symbol)
      (result "word" ':string) (result 'word ':string)
      (result '(a b) ':list) (result nil ':list) (result '(a . b) ':list)
      (result '(error "not called") ':expression) (result false ':expression)
      (result 42 ':missing) (result 42 "integer"))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true false false true false true false true true false true true "*) ;;
    *) printf 'Unexpected syntax class outcomes: %s\n' "$actual" >&2; exit 1 ;;
esac
cat > rebind.lxs <<'LAXIS'
(def calls 0)
(defn integer? (value) (set calls (+ calls 1)) nil)
(list (meta-syntax-class? 'name ':symbol)
      (try (meta-syntax-class? 42 ':integer) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "meta-prefix.lxc") (load "rebind.lxs"))')
case "$rejected" in
    '(true "'*'canonical integer? binding'*' 0)'|'(true "'*'canonical primitive bindings'*' 0)'|'(true "'*'original integer? binding'*' 0)') ;;
    *) printf 'Unexpected rebinding outcome: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Meta syntax class preserves fourteen interpreter outcomes and guards only the selected branch'
