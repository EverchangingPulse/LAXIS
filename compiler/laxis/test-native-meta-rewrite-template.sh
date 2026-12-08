#!/usr/bin/env bash
# Pass the candidate LAXIS command, optionally prefixed by qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
sed '/^(defn meta-integer-op? /,$d' "$source_root/lib/meta.lxs" > meta-prefix.lxs
test "$("$@" eval '(compile-file "meta-prefix.lxs")')" = '"meta-prefix.lxc"'
cat > contract.lxs <<'LAXIS'
(list (car (function-info meta-equal?))
      (macro? 'defrewrite)
      (macroexpand-1 '(defrewrite add-zero (+ ?x 0) ?x))
      (macroexpand-1 '(defrewrite commute (+ ?x ?y) (+ ?y ?x))))
LAXIS
actual=$("$@" eval '(do (load "meta-prefix.lxc") (load "contract.lxs"))')
expected=$("$@" eval '(do (load "meta-prefix.lxs") (load "contract.lxs"))')
test "${actual#(native }" = "${expected#(function }" || {
    printf 'Loaded prefix differs:\n  native: %s\n  source: %s\n' "$actual" "$expected" >&2
    exit 1
}
[[ "$actual" == "(native true (def add-zero "* ]]
sed -i '51,52s/(bindings) true/(bindings) false/' meta-prefix.lxs
if "$@" eval '(load "meta-prefix.lxc")' > changed.log 2>&1; then
    echo 'Changed source must not restore the checked transformer' >&2
    exit 1
fi
echo 'PASS: original Meta rewrite template loads next to native definitions and expands identically'
