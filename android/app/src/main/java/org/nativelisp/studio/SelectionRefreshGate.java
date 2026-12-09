package org.nativelisp.studio;

/** Passive layout and Git refreshes must not rebuild a selecting editor. */
final class SelectionRefreshGate {
    static final long TOUCH_SETTLE_MS=350;
    private boolean touching;
    private long settleUntil;

    void down(){touching=true;}
    void up(long now){touching=false;settleUntil=now+TOUCH_SETTLE_MS;}

    static boolean keyboardForCaret(boolean enabled,boolean focused,int start,int end){
        return enabled&&focused&&start>=0&&start==end;
    }

    boolean blocks(int start,int end,long now){
        return touching||(start>=0&&end>=0&&start!=end)||now<settleUntil;
    }
}
