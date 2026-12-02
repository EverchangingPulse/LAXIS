package org.nativelisp.studio;

final class BridgeMemoryBudget {
    private static final long RESERVE = 8L * 1024 * 1024;
    private BridgeMemoryBudget() {}
    static boolean hasRoom(long maximum, long allocated, long free, long characters) {
        if (maximum < 0 || allocated < free || free < 0 || characters < 0) return false;
        long used = allocated - free;
        long headroom = Math.max(0, maximum - used);
        if (characters > (Long.MAX_VALUE - RESERVE) / 4) return false;
        return headroom >= RESERVE + characters * 4;
    }
}
