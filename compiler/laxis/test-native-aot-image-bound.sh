#!/usr/bin/env bash
# Accept a command prefix such as qemu-aarch64 followed by the candidate CLI.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the candidate LAXIS CLI command' >&2; exit 2; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
python3 - <<'PY'
from pathlib import Path
from struct import pack
mib=1024**2
for name in ("legacy", "compact", "oversized", "oversized-field", "ordinary"):
    Path(name+".lxs").write_text("(+ 40 2)\n")
    ident=b"LAXAOT1\n" if name=="legacy" else b"LAXAOT2\n"
    if name in ("legacy","compact"):
        # The compact reader is allowed to see the over-1-MiB input; it
        # must still reject invalid padding after the zero-entry catalog.
        Path(name+".lxc").write_bytes(ident+pack("<I",0)+bytes(mib))
    elif name=="oversized":
        Path(name+".lxc").write_bytes(ident+pack("<I",0)+bytes(4*mib))
    elif name=="oversized-field":
        Path(name+".lxc").write_bytes(ident+pack("<II",1,mib+1)+bytes(mib+1))
PY
reject() {
    local expression=$1 diagnostic=$2
    shift 2
    if "$@" eval "$expression" >failure.log 2>&1 || ! grep -Fq "$diagnostic" failure.log; then
        cat failure.log >&2
        echo "Expected '$diagnostic' for $expression" >&2
        exit 1
    fi
}
reject '(load "legacy.lxc")' 'expected a saved AOT module set' "$@"
reject '(load "compact.lxc")' 'unexpected trailing AOT bytes' "$@"
reject '(load "oversized.lxc")' 'missing or oversized file' "$@"
reject '(load "oversized-field.lxc")' 'invalid AOT count' "$@"
test "$("$@" eval '(compile-file "ordinary.lxs")')" = '"ordinary.lxc"'
test "$("$@" eval '(load "ordinary.lxc")')" = '42'
test "$(head -c 7 ordinary.lxc)" = 'LAXAOT1'
echo "PASS: compact aggregate can exceed 1 MiB while legacy, fields, and oversized inputs remain bounded"
