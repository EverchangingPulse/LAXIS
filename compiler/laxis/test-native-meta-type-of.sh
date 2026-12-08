#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn meta-typed-code /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-type-of)))')" = native
cat > contract.lxs <<'LAXIS'
(defn result (typed)
    (try (meta-type-of typed) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (result (meta-typed ':i64 '(+ 40 2))) (result '(custom code))
      (result '(false value)) (result '(() code)) (result '(name . code))
      (result nil) (result "no pair") (result 42))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(:i64 custom false () name () "*) ;;
    *) printf 'Unexpected typed accessor result: %s\n' "$actual" >&2; exit 1 ;;
esac
cat > rebind.lxs <<'LAXIS'
(def calls 0)
(defn car (typed) (set calls (+ calls 1)) nil)
(list (try (meta-type-of '(type value)) (catch error c (ex-message c))) calls)
LAXIS
rejected=$("$@" eval '(do (load "meta-prefix.lxc") (load "rebind.lxs"))')
case "$rejected" in
    '("'*'canonical car binding'*' 0)'|'("'*'canonical primitive bindings'*' 0)'|'("'*'original car binding'*' 0)') ;;
    *) printf 'Unexpected rebound typed accessor dependency: %s\n' "$rejected" >&2; exit 1 ;;
esac
echo 'PASS: original Meta type accessor preserves eight interpreter outcomes and rejects rebound car'
