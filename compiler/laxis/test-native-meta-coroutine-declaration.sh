#!/usr/bin/env bash
# Qualify the entire Meta artifact and native coroutine declaration, separate
# from stepping a coroutine whose body was supplied by the Console.
set -euo pipefail
test "$#" -gt 0 || { echo "Usage: $0 [runner] LAXIS-CLI" >&2; exit 2; }
root=$(cd "$(dirname "$0")/../.." && pwd)
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
cp "$root/lib/meta.lxs" .
if [[ -n "${META_IMAGE:-}" ]]; then
    cp "$META_IMAGE" meta.lxc
else
    test "$("$@" eval '(compile-file "meta.lxs")')" = '"meta.lxc"'
fi
cat > checks.lxs <<'LAXIS'
(assert-equal 'native (car (function-info meta-control-marker?)))
(assert-equal 'native (car (function-info meta-coroutine-expression)))
(assert-equal true (meta-control-marker? '(do (yield 42)) 'yield))
(assert-equal false (meta-control-marker? '(do (quote (yield 42))) 'yield))
(assert-equal 'defn (car (macroexpand '(defcoroutine read-two (n) (yield n) (+ n 2)))))
'meta-declaration-pass
LAXIS
test "$("$@" eval '(do (load "meta.lxc") (load "checks.lxs"))')" = 'meta-declaration-pass'
echo 'PASS: full native Meta image, exact source markers, and coroutine declaration'
