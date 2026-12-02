package org.nativelisp.studio;

public final class BridgeMemoryBudgetTest {
    private static void check(boolean value, String message) { if (!value) throw new AssertionError(message); }
    public static void main(String[] args) {
        check(BridgeMemoryBudget.hasRoom(100L*1024*1024, 20L*1024*1024, 5L*1024*1024, 100000), "normal request rejected");
        check(!BridgeMemoryBudget.hasRoom(20L*1024*1024, 20L*1024*1024, 1024, 100000), "low headroom accepted");
        check(!BridgeMemoryBudget.hasRoom(Long.MAX_VALUE, 0, 0, Long.MAX_VALUE), "overflow accepted");
        check(!BridgeMemoryBudget.hasRoom(10, 0, 1, 0), "invalid heap accepted");
        System.out.println("Bridge heap budget boundaries passed");
    }
}
