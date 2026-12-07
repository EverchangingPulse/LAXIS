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
STUDIO=android/app/src/main/assets/studio.lxs
BUNDLED=android/app/src/main/assets/docs/assistant.lxs
CANONICAL=lib/assistant.lxs
WORK=$(mktemp -d "$PWD/.assistant-sync.XXXXXX")
trap 'rm -rf "$WORK"' EXIT
cp "$CANONICAL" "$WORK/assistant.lxs"
"$CLI" call-task scripts/test-stdlib-seeds.lxs seed-sync-assistant-emit "$MODE" > "$WORK/studio.lxs"
cmp -s "$CANONICAL" "$WORK/assistant.lxs" || { printf 'Canonical assistant changed during generation\n' >&2; exit 1; }
BYTES=$(wc -c < "$WORK/studio.lxs")
if (( BYTES > 1048576 )); then
    printf 'Generated IDE source exceeds the 1 MiB runtime limit (%s bytes); no files replaced.\n' "$BYTES" >&2
    exit 1
fi
"$CLI" call-task scripts/test-stdlib-seeds.lxs seed-sync-assistant-check "$WORK/studio.lxs"
if ! cmp -s "$STUDIO" "$WORK/studio.lxs"; then
    chmod --reference="$STUDIO" "$WORK/studio.lxs"
    mv "$WORK/studio.lxs" "$STUDIO"
fi
if ! cmp -s "$BUNDLED" "$WORK/assistant.lxs"; then
    chmod --reference="$BUNDLED" "$WORK/assistant.lxs"
    mv "$WORK/assistant.lxs" "$BUNDLED"
fi
"$CLI" call-task scripts/test-stdlib-seeds.lxs seed-check-library assistant.lxs
printf 'Assistant sources synchronized (%s bytes; %s mode)\n' "$BYTES" "$MODE"
