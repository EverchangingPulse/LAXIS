package org.nativelisp.studio;

import java.nio.file.Files;
import java.nio.file.Path;

public final class CrashJournalTest {
    private static void check(boolean value, String message) { if (!value) throw new AssertionError(message); }
    public static void main(String[] args) throws Exception {
        Path directory = Files.createTempDirectory("laxis-crash-test");
        CrashJournal journal = new CrashJournal(directory.toFile());
        check(journal.read().isEmpty(), "new journal must be empty");
        Throwable error = new IllegalStateException("test-message", new IllegalArgumentException("cause-message"));
        journal.record("unit test", Thread.currentThread(), error);
        String report = journal.read();
        check(report.contains("unit test"), "missing context");
        check(report.contains("IllegalStateException: test-message"), "missing exception");
        check(report.contains("IllegalArgumentException: cause-message"), "missing cause");
        check(report.contains("CrashJournalTest.main") && report.contains("CrashJournalTest.java:"), "missing file or line number");
        journal.record("second", Thread.currentThread(), new RuntimeException(new String(new char[40000]).replace('\0', 'x')));
        String second = journal.read();
        check(second.contains("second") && !second.contains("test-message"), "replacement failed");
        check(second.length() <= 262144 && second.contains("[message truncated]"), "report truncation not indicated");
        check(journal.modified() > 0, "missing timestamp");
        System.out.println("Crash journal persistence, causes and limits passed");
    }
}
