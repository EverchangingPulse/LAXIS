package org.nativelisp.studio;

public final class SelectionRefreshGateTest {
    private static void expect(boolean expected,boolean actual) {
        if(expected!=actual)throw new AssertionError("selection refresh gate");
    }
    public static void main(String[] args) {
        SelectionRefreshGate gate=new SelectionRefreshGate();
        expect(false,gate.blocks(2,2,1000));
        gate.down();
        expect(true,gate.blocks(2,2,1001)); // Focus/IME resize before long press fires.
        expect(true,gate.blocks(2,7,1600));
        gate.up(1700);
        expect(true,gate.blocks(2,2,1700)); // Insets still settling after release.
        expect(true,gate.blocks(2,2,2049));
        expect(false,gate.blocks(2,2,2050));
        expect(true,gate.blocks(7,2,10000)); // Floating menu and reverse selection.
        expect(false,gate.blocks(-1,-1,10000));
        gate.down();
        gate.up(12000);
        expect(true,gate.blocks(2,2,12001)); // Cancel also lets the input settle.
        expect(false,gate.blocks(2,2,12350));
        expect(true,SelectionRefreshGate.keyboardForCaret(true,true,2,2));
        expect(false,SelectionRefreshGate.keyboardForCaret(true,true,2,7));
        expect(false,SelectionRefreshGate.keyboardForCaret(true,false,2,2));
        expect(false,SelectionRefreshGate.keyboardForCaret(false,true,2,2));
        expect(false,SelectionRefreshGate.keyboardForCaret(true,true,-1,-1));
        System.out.println("PASS: 15 passive refresh, selection and keyboard focus checks");
    }
}
