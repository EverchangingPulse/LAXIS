#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
cd "$(dirname "$0")/.."
cli=$(realpath "${1:-build/lisp}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
src=android/app/src/main/java/org/nativelisp/studio
javac -d "$work" "$src/ProjectTools.java" "$src/DevelopmentTools.java" "$src/EditDiff.java" "$src/ProjectSnapshot.java" "$src/GitRuntime.java" "$src/NetworkTransport.java" "$src/PersistentShell.java" tests/chat-tools/org/nativelisp/studio/GitToolsTest.java
java -cp "$work" org.nativelisp.studio.GitToolsTest "$(command -v git)" "$cli" "$PWD/lib/git.lisp"
