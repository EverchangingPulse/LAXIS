#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defmacro defattribute /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-syntax-choose)))')" = native
cat > contract.lxs <<'LAXIS'
(defclass MetaSetterProbe () (value untouched))
(def object (new MetaSetterProbe 10 99))
(def events nil)
(defn receive-object () (set events (cons 'object events)) object)
(defn receive-key () (set events (cons 'key events)) 'value)
(defn receive-value () (set events (cons 'value events)) 42)
(defn bad-setter (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(list (macro? '%setter:slot)
      (macroexpand-1 '(%setter:slot object 'value 41))
      (slot object 'value)
      (set (slot (receive-object) (receive-key)) (receive-value))
      (slot object 'value) (slot object 'untouched) (reverse events)
      (bad-setter '(%setter:slot object 'value))
      (bad-setter '(%setter:slot object 'value 1 2)))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true (set-slot object (quote value) 41) 10 42 42 99 (object key value) "*) ;;
    *) printf 'Unexpected slot setter result: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i '/^(defsetter slot /,$s/(set-slot /(%wrong-setter /' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked slot setter' >&2
    exit 1
fi
echo 'PASS: original Meta slot setter registers its exact template, evaluates operands once in order, and preserves errors'
