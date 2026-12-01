#!/usr/bin/env bash
set -Eeuo pipefail

repo=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
cd "$repo"
if [[ -n $(git status --porcelain --untracked-files=normal) ]]; then
    printf '%s\n' 'Local changes exist. Commit or stash them before updating.' >&2
    exit 1
fi
git fetch origin main
git switch main
git merge --ff-only origin/main
[[ $(git rev-parse HEAD) == "$(git rev-parse origin/main)" ]] || {
    printf '%s\n' 'Local main differs from origin/main; refusing to build a mixed source tree.' >&2
    exit 1
}
git log -1 --oneline
bash -n scripts/build-graphics-apk.sh
export BUNDLE_GIT=1
export BUILD_JOBS="${BUILD_JOBS:-2}"
export LISP_KEYSTORE="${LISP_KEYSTORE:-$HOME/native-lisp-v06/android/termux-build/debug.keystore}"
[[ -f "$LISP_KEYSTORE" ]] || {
    printf '%s\n' "Original signing key missing: $LISP_KEYSTORE" >&2
    exit 1
}
exec bash scripts/build-graphics-apk.sh "$@"
