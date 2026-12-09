#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
src=android/app/src/main/java/org/nativelisp/studio
javac -d "$out" "$src/ApkIdentity.java" "$src/AppearanceStyle.java" "$src/LayoutDrop.java" "$src/WorkspaceViewports.java" tests/adaptive-ui/AdaptiveUiTest.java
java -cp "$out" org.nativelisp.studio.AdaptiveUiTest

javac -d "$out" "$src/DelimiterPalette.java" tests/adaptive-ui/DelimiterPaletteTest.java
java -cp "$out" org.nativelisp.studio.DelimiterPaletteTest

javac -d "$out" "$src/SelectionRefreshGate.java" tests/adaptive-ui/SelectionRefreshGateTest.java
java -cp "$out" org.nativelisp.studio.SelectionRefreshGateTest

javac -d "$out" "$src/RefactorTextEdits.java" tests/adaptive-ui/RefactorTextEditsTest.java
java -cp "$out" org.nativelisp.studio.RefactorTextEditsTest

javac -d "$out" "$src/RefactorFileTransaction.java" tests/adaptive-ui/RefactorFileTransactionTest.java
java -cp "$out" org.nativelisp.studio.RefactorFileTransactionTest
