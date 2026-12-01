#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
javac -d "$work" android/app/src/main/java/org/nativelisp/studio/ChatAuthCrypto.java tests/chat-auth/org/nativelisp/studio/ChatAuthTest.java
java -cp "$work" org.nativelisp.studio.ChatAuthTest
