#!/usr/bin/env bash
# Offline semantic coverage of the exact LAXIS loops that Studio lowers.
# This does not claim that the Android dispatcher, compiler or APK runs.
set -euo pipefail
if (( $# != 1 )); then echo "Usage: $0 LAXIS_BOOTSTRAP" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
root=$(cd -- "$(dirname -- "$0")"/../.. && pwd)
source_file=$(mktemp --suffix=.lxs)
trap 'rm -f -- "$source_file"' EXIT
cat "$root/lib/alien-git.lxs" "$root/ide/alien-git-scoped-merge.lxs" \
    "$root/compiler/laxis/android-runtime/studio-alien-native.lxs" \
    "$root/tests/alien-git.lxs" "$root/tests/alien-git-scoped-merge.lxs" > "$source_file"
"$bootstrap" run "$source_file"
