#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
CLI=${1:-build/lisp}
MODE=${2:-preserve}
case "$MODE" in
    preserve|development) ;;
    *) printf 'Usage: %s [lisp-cli] [preserve|development]\n' "$0" >&2; exit 2 ;;
esac
CLI=$(realpath "$CLI")
STUDIO=android/app/src/main/assets/studio.lisp
BUNDLED=android/app/src/main/assets/docs/assistant.lisp
CANONICAL=lib/assistant.lisp
WORK=$(mktemp -d "$PWD/.assistant-sync.XXXXXX")
trap 'rm -rf "$WORK"' EXIT
cp "$CANONICAL" "$WORK/assistant.lisp"
"$CLI" call-task scripts/test-stdlib-seeds.lisp seed-sync-assistant-emit "$MODE" > "$WORK/studio.lisp"
cmp -s "$CANONICAL" "$WORK/assistant.lisp" || { printf 'Canonical assistant changed during generation\n' >&2; exit 1; }
BYTES=$(wc -c < "$WORK/studio.lisp")
if (( BYTES > 1048576 )); then
    printf 'Generated IDE source exceeds the 1 MiB runtime limit (%s bytes); no files replaced.\n' "$BYTES" >&2
    exit 1
fi
"$CLI" call-task scripts/test-stdlib-seeds.lisp seed-sync-assistant-check "$WORK/studio.lisp"
if ! cmp -s "$STUDIO" "$WORK/studio.lisp"; then
    chmod --reference="$STUDIO" "$WORK/studio.lisp"
    mv "$WORK/studio.lisp" "$STUDIO"
fi
if ! cmp -s "$BUNDLED" "$WORK/assistant.lisp"; then
    chmod --reference="$BUNDLED" "$WORK/assistant.lisp"
    mv "$WORK/assistant.lisp" "$BUNDLED"
fi
"$CLI" call-task scripts/test-stdlib-seeds.lisp seed-check-library assistant.lisp
printf 'Assistant sources synchronized (%s bytes; %s mode)\n' "$BYTES" "$MODE"
