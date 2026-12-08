#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn meta-control-marker? /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-typed-expand)))')" = native
cat > contract.lxs <<'LAXIS'
(def meta-typed-match meta-equal?)
(defn bad-typed (form)
    (try (meta-typed-expand form nil nil) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c)))))
(list (meta-typed-expand '(match) nil nil)
      (meta-typed-expand '(match :i64 :bool) '((:i64 :i64) (:bool :bool)) nil)
      (meta-typed-expand '(match :i64 :bool) '((:i64 :bool) (:bool :i64)) nil)
      (meta-typed-expand '(match (+ 1 2)) nil nil)
      (bad-typed '(missing payload)))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true true false false "*) ;;
    *) printf 'Unexpected typed transformer result: %s\n' "$actual" >&2; exit 1 ;;
esac
test "$("$@" eval '(do (load "meta-prefix.lxc")
    (def replaced-calls 0)
    (defn meta-typed-replaced (arguments types) (set replaced-calls (+ replaced-calls 1)))
    (try (meta-typed-expand (quote (replaced)) nil nil) (catch error c
        (list (ex-message c) replaced-calls))))')" = '("compiled forwarding requires an ordinary verified native callable" 0)'
echo 'PASS: original meta-typed-expand preserves inferred argument order and rejects unverified replacement'
