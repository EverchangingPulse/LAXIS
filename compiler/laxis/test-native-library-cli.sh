#!/usr/bin/env bash
# Accept a command prefix such as qemu-aarch64 followed by the Android CLI.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the Android LAXIS CLI command' >&2; exit 2; }
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
mkdir -p built
printf '(defn answer () (+ 40 2))\n' > library.lxs
printf '(assert-equal 42 (answer))\n' > check.lxs
"$@" compile-library library.lxs built/explicit.lxc
case "$(head -c 8 built/explicit.lxc)" in
    LAXAOT1|LAXAOT2) ;;
    *) echo 'Not a native library image' >&2; exit 1 ;;
esac
"$@" run-compiled library.lxs built/explicit.lxc check.lxs
printf 'NLIR2\0' > built/legacy.lxc
if "$@" run-compiled library.lxs built/legacy.lxc check.lxs > refusal 2>&1; then
    echo 'Legacy library image was accepted' >&2; exit 1
fi
grep -Fq 'expected a saved AOT module set' refusal
printf '(defn answer () (+ 41 2))\n' > changed.lxs
if "$@" run-compiled changed.lxs built/explicit.lxc check.lxs > refusal 2>&1; then
    echo 'Stale library image was accepted' >&2; exit 1
fi
printf '(defun no-such-source-shape)\n' > unsupported.lxs
if "$@" compile-library unsupported.lxs built/unsupported.lxc > refusal 2>&1; then
    echo 'Unsupported source unexpectedly produced an image' >&2; exit 1
fi
test ! -e built/unsupported.lxc
ln library.lxs built/alias.lxc
if "$@" compile-library library.lxs built/alias.lxc > refusal 2>&1; then
    echo 'Source hard link was accepted as an output' >&2; exit 1
fi
grep -Fq 'output cannot replace its own source' refusal
cmp library.lxs built/alias.lxc
echo 'PASS: native library compile and authenticated run; stale, legacy and invalid images rejected'
