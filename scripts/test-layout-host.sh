#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
javac --release 8 -d "$work" android/app/src/main/java/org/nativelisp/studio/WorkspaceViewports.java tests/layout-host/org/nativelisp/studio/WorkspaceViewportsTest.java
java -cp "$work" org.nativelisp.studio.WorkspaceViewportsTest
