package org.nativelisp.studio;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.util.Date;

final class CrashJournal {
    private static final int LIMIT = 262144;
    private final File directory;
    private final File report;
    CrashJournal(File privateDirectory) {
        directory = new File(privateDirectory, "crash-reports");
        report = new File(directory, "last-java-exception.txt");
    }
    synchronized void record(String context, Thread thread, Throwable error) throws IOException {
        if (!directory.isDirectory() && !directory.mkdirs() && !directory.isDirectory()) throw new IOException("Cannot create crash report directory");
        StringBuilder text = new StringBuilder("LAXIS Java exception report\nTime: ").append(new Date()).append("\nContext: ").append(context).append("\nThread: ").append(thread.getName()).append('\n');
        Throwable current = error;
        for (int cause = 0; current != null && cause < 64 && text.length() < LIMIT - 4096; cause++) {
            text.append(cause == 0 ? "Exception: " : "Caused by: ").append(current.getClass().getName());
            String message = current.getMessage();
            if (message != null) text.append(": ").append(message, 0, Math.min(message.length(), 4000));
            if (message != null && message.length() > 4000) text.append(" [message truncated]");
            text.append('\n');
            StackTraceElement[] frames = current.getStackTrace();
            int i = 0;
            for (; i < frames.length && text.length() < LIMIT - 2048; i++) text.append("  at ").append(frames[i]).append('\n');
            if (i < frames.length) text.append("  [stack trace truncated: ").append(frames.length - i).append(" frames omitted]\n");
            Throwable next = current.getCause();
            if (next == current) break;
            current = next;
        }
        if (current != null) text.append("[additional causes truncated or cyclic]\n");
        if (text.length() > LIMIT) { text.setLength(LIMIT - 30); text.append("\n[report truncated]\n"); }
        File pending = File.createTempFile("exception-", ".pending", directory);
        try {
            try (FileOutputStream stream = new FileOutputStream(pending)) {
                stream.write(text.toString().getBytes(StandardCharsets.UTF_8));
                stream.getFD().sync();
            }
            Files.move(pending.toPath(), report.toPath(), StandardCopyOption.REPLACE_EXISTING);
        } finally { if (pending.exists()) pending.delete(); }
    }
    synchronized String read() throws IOException {
        if (!report.isFile()) return "";
        if (report.length() > LIMIT * 4L) throw new IOException("Crash report exceeds size limit");
        return new String(Files.readAllBytes(report.toPath()), StandardCharsets.UTF_8);
    }
    long modified() { return report.lastModified(); }
}
