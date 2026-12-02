#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
build_enable_diagnostics
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
src=android/app/src/main/java/org/nativelisp/studio
javac -d "$work" "$src/BridgeMemoryBudget.java" tests/chat-tools/org/nativelisp/studio/BridgeMemoryBudgetTest.java "$src/CrashJournal.java" tests/chat-tools/org/nativelisp/studio/CrashJournalTest.java "$src/ProjectTools.java" "$src/DevelopmentTools.java" "$src/EditDiff.java" "$src/PersistentShell.java" "$src/TerminalSessions.java" "$src/FilesystemDiagnostic.java" "$src/ChatJournalStore.java" tests/chat-tools/org/nativelisp/studio/ChatJournalStoreTest.java "$src/ChatRecovery.java" "$src/ChatEvents.java" "$src/ChatStream.java" "$src/LocalBuildService.java" tests/chat-tools/org/nativelisp/studio/ChatRecoveryTest.java tests/chat-tools/org/nativelisp/studio/ChatToolsTest.java tests/chat-tools/org/nativelisp/studio/PersistentShellTest.java tests/chat-tools/org/nativelisp/studio/DevelopmentToolsTest.java tests/chat-tools/org/nativelisp/studio/BuildKitTest.java
java -cp "$work" org.nativelisp.studio.BridgeMemoryBudgetTest
java -cp "$work" org.nativelisp.studio.CrashJournalTest
java -cp "$work" org.nativelisp.studio.ChatJournalStoreTest
java -cp "$work" org.nativelisp.studio.ChatRecoveryTest
java -cp "$work" org.nativelisp.studio.ChatToolsTest
java -cp "$work" org.nativelisp.studio.PersistentShellTest "$@"

java -cp "$work" org.nativelisp.studio.DevelopmentToolsTest "$@"

if [[ $# -gt 0 ]]; then java -cp "$work" org.nativelisp.studio.BuildKitTest "$1"; fi
