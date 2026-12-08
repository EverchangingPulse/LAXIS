#!/usr/bin/env bash
# Pass the candidate CLI command, optionally prefixed with qemu-aarch64.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
printf '%s\n' '(defn wide (a b c d e f g h i j k l m n o p) (+ a p))' > wide.lxs
test "$("$@" eval '(compile-file "wide.lxs")')" = '"wide.lxc"'
call='(wide 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16)'
test "$("$@" eval "(do (load \"wide.lxc\") $call)")" = "$("$@" eval "(do (load \"wide.lxs\") $call)")"
test "$("$@" eval "(do (load \"wide.lxc\") $call)")" = 17
sed 's/o p)/o p q)/' wide.lxs > too-wide.lxs
if "$@" eval '(compile-file "too-wide.lxs")' > /dev/null 2>&1; then
    echo 'The seventeen-argument entry should have been rejected' >&2
    exit 1
fi
echo 'PASS: sixteen slot-backed native entry parameters; longer signature rejected'
