#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
cd "$(dirname "$0")/.."
cli=$(realpath "${1:-build/lisp}")
studio="$PWD/android/app/src/main/assets/studio.lisp"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
project="$work/projects/LAXIS"
mkdir -p "$project/src" "$project/lib" "$project/tests"
cp project.lisp "$project/"
cp src/main.lisp "$project/src/"
cp lib/collections.lisp lib/alien-git.lisp "$project/lib/"
cp tests/laxis-project.lisp tests/unicode.lisp tests/alien-git.lisp "$project/tests/"
for profile in Debug Release; do
    build_step "LAXIS $profile build" "$cli" ide-task "$work" "$studio" LAXIS build '' "$profile"
    build_step "LAXIS $profile tests" "$cli" ide-task "$work" "$studio" LAXIS test '' "$profile"
done
mv "$project/project.lisp" "$project/project.saved"
if "$cli" ide-task "$work" "$studio" LAXIS build '' Debug >"$work/rejection.log" 2>&1; then
    printf '%s\n' 'FAIL: missing project manifest accepted' >&2
    exit 1
fi
if ! grep -Eq 'project does not exist|Manifest not found|Missing manifest' "$work/rejection.log"; then
    printf '%s\n' 'FAIL: missing project manifest rejected for an unexpected reason' >&2
    cat "$work/rejection.log" >&2
    exit 1
fi
printf '%s\n' 'PASS: project without a manifest correctly rejected'
mv "$project/project.saved" "$project/project.lisp"
printf '%s\n' 'PASS: mandatory LAXIS project manifest and both build/test profiles'
