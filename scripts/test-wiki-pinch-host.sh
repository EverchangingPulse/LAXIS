#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
src=android/app/src/main/java/org/nativelisp/studio
javac -d "$out" "$src/TwoFingerMotion.java" tests/adaptive-ui/TwoFingerMotionTest.java
java -cp "$out" org.nativelisp.studio.TwoFingerMotionTest
if [[ $# -ge 1 ]]; then
    javac -cp "$1" -d "$out" "$src/TwoFingerMotion.java" "$src/PinchTextGesture.java" "$src/WikiArticleViewport.java" "$src/EditorTextViewport.java"
    echo 'PASS: Android Wiki viewport and touch transport compile'
fi
