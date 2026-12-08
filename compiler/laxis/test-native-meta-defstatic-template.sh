#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defmacro compile-if /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
test "$("$@" eval '(do (load "meta-prefix.lxc") (car (function-info meta-macro-trace)))')" = native
cat > contract.lxs <<'LAXIS'
(defn bad-static (form)
    (try (macroexpand-1 form) (catch error c
        (list (condition-type c) (ex-message c) (ex-data c) (condition-trace c)))))
(def phase-hits 0)
(defn value-once () (set phase-hits (+ phase-hits 1)) (list 'a 42))
(def before phase-hits)
(def expansion (macroexpand-1 '(defstatic second (value-once))))
(def after-expansion phase-hits)
(defstatic value (value-once))
(list (macro? 'defstatic) before
      (macroexpand-1 '(defstatic sum (+ 40 2)))
      expansion after-expansion value phase-hits
      (bad-static '(defstatic missing)) (bad-static '(defstatic extra 1 2))
      (bad-static '(defstatic failed (error "static expression failed"))))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual//meta-prefix.lxc/meta-prefix.lxs}" = "$expected" || {
    printf 'Native: %s\nInterpreter: %s\n' "$actual" "$expected" >&2
    exit 1
}
case "$actual" in
    "(true 0 (def sum (quote 42)) (def second (quote (a 42))) 1 (a 42) 2 "*) ;;
    *) printf 'Unexpected static expansion: %s\n' "$actual" >&2; exit 1 ;;
esac
sed -i '/^(defmacro defstatic /,$s/(eval expression)/expression/' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked static transformer' >&2
    exit 1
fi
echo 'PASS: original Meta static macro preserves expansion, once-only phase evaluation, and errors'
