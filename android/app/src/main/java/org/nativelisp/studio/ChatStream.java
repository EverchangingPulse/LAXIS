package org.nativelisp.studio;

final class ChatStream {
    private final ChatEvents events;
    private final StringBuilder pending = new StringBuilder();
    private final StringBuilder summary = new StringBuilder();
    private long last = System.nanoTime();
    ChatStream(ChatEvents events) { this.events = events; }
    void delta(String text) {
        pending.append(text);
        if (System.nanoTime() - last >= 200_000_000L || pending.length() >= 4096) flush();
    }
    void summary(String text) {
        if (summary.length() < 16384) summary.append(text, 0, Math.min(text.length(), 16384 - summary.length()));
    }
    void flushSummary() {
        if (summary.length() > 0) {
            flush();
            events.publish("chat-progress", "Model summary: " + summary);
            summary.setLength(0);
        }
    }
    void flush() {
        if (pending.length() == 0) return;
        events.publish("chat-delta", pending.toString());
        pending.setLength(0);
        last = System.nanoTime();
    }
}
