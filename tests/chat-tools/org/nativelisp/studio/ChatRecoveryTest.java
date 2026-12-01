package org.nativelisp.studio;

public final class ChatRecoveryTest {
    private static void check(boolean condition) {
        if (!condition) throw new AssertionError();
    }

    public static void main(String[] args) {
        ChatRecovery recovery = new ChatRecovery();
        recovery.started("replace_project_text", "{\"path\":\"wiki.lisp\"}");
        recovery.finished("SAVED wiki.lisp SHA256:abc123");
        recovery.started("ide_task", "test-file wiki.lisp");
        recovery.finished("a" + String.join("", java.util.Collections.nCopies(1000, "x")) + "\nPASS TESTS\n[exit 0]");
        recovery.started("run_terminal", "some command");
        String note = recovery.checkpoint("interrupted");
        check(note.contains("Tool calls returned: 2"));
        check(note.contains("SAVED wiki.lisp SHA256:abc123"));
        check(note.contains("[truncated]") && note.contains("[exit 0]"));
        check(note.contains("Last tool started but outcome unknown: run_terminal"));
        check(note.contains("do not blindly repeat"));
        ChatRecovery full = new ChatRecovery();
        for (int i = 0; i < 60; i++) {
            full.started("tool-" + i, "arguments");
            full.finished("result-" + i);
        }
        String all = full.checkpoint("limit");
        check(all.contains("Tool calls returned: 60") && all.contains("tool-0 ") && all.contains("tool-59 "));
        check(!all.contains("outcome unknown"));
        System.out.println("7 chat recovery checks passed");
    }
}
