package org.nativelisp.studio;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/**
 * Inline ghost text has no span or characters in the editable buffer.
 * A non-editable overlay can lay out Ghost.projectedText and draw only
 * [caret, ghostEnd) in the muted ghost color, mirroring editor scrolling
 * and clipping. The projection shifts existing closers/text to where they
 * will actually appear; do not install it in the document or input method.
 * A hardware Tab or explicit Accept control may call accept; Enter and
 * ordinary edits should never implicitly accept.
 *
 * The UI supplies a document generation which changes on buffer swaps,
 * typing, selection changes, and IME updates. Check on the UI thread again
 * immediately before applying the returned single undoable replacement.
 */
final class EditorInlineCompletion {
    private static final int MAX_INSERT = 1024, MAX_SNAPSHOT = 65536, MAX_ROWS = 8;

    static final class Snapshot {
        final String document, text;
        final int start, end;
        final long generation;
        final boolean enabled, composing;

        Snapshot(String document, String text, int start, int end, long generation, boolean enabled, boolean composing) {
            this.document=document; this.text=text; this.start=start; this.end=end; this.generation=generation;
            this.enabled=enabled; this.composing=composing;
        }

        boolean eligible() {
            return enabled && !composing && document != null && !document.isEmpty()
                    && text != null && text.length() <= MAX_SNAPSHOT
                    && generation >= 0 && start == end && EditorInlineCompletion.boundary(text,start);
        }
    }

    static final class Ghost {
        final int caret, ghostEnd;
        final String label, projectedText;
        final List<String> rows; // just the inserted rows, e.g. for an Accept chip
        Ghost(int caret, int ghostEnd, String label, String projectedText, List<String> rows) {
            this.caret=caret; this.ghostEnd=ghostEnd;
            this.label=label; this.projectedText=projectedText; this.rows=rows;
        }
    }

    static final class Edit {
        final int at, selectStart, selectEnd;
        final String text;
        Edit(int at, String text, int selectStart, int selectEnd) {
            this.at=at; this.text=text; this.selectStart=selectStart; this.selectEnd=selectEnd;
        }
    }

    private final Snapshot expected;
    private final String insertion;
    private final Ghost ghost;
    private final int selectFrom, selectTo;
    private boolean consumed;

    private EditorInlineCompletion(Snapshot expected, String insertion, int from, int to, Ghost ghost) {
        this.expected=expected; this.insertion=insertion; selectFrom=from; selectTo=to;
        this.ghost=ghost;
    }

    /** Validate and convert provider UTF-8 offsets once before painting. */
    static EditorInlineCompletion offer(Snapshot snapshot, int utf8Caret, String insertion,
                                        int utf8From, int utf8To, String label) {
        if(snapshot==null||!snapshot.eligible()||insertion==null||insertion.isEmpty()
                ||insertion.length()>MAX_INSERT||label==null||label.length()>64)return null;
        if(utf16AtUtf8(snapshot.text,utf8Caret)!=snapshot.start)return null;
        int from=utf16AtUtf8(insertion,utf8From), to=utf16AtUtf8(insertion,utf8To);
        if(from<0||to<from)return null;
        for(int i=0;i<label.length();i++)if(Character.isISOControl(label.charAt(i)))return null;

        List<String> rows=new ArrayList<>();
        int first=0;
        for(int i=0;i<insertion.length();i++) {
            char ch=insertion.charAt(i);
            if(ch=='\r'&&(i+1>=insertion.length()||insertion.charAt(i+1)!='\n'))return null;
            if(ch=='\n') {
                int last=i>0&&insertion.charAt(i-1)=='\r'?i-1:i;
                rows.add(insertion.substring(first,last));
                if(rows.size()>=MAX_ROWS)return null;
                first=i+1;
            } else if(Character.isISOControl(ch)&&ch!='\r'&&ch!='\t')return null;
        }
        rows.add(insertion.substring(first));
        String projection=snapshot.text.substring(0,snapshot.start)+insertion+snapshot.text.substring(snapshot.start);
        return new EditorInlineCompletion(snapshot,insertion,from,to,
                new Ghost(snapshot.start,snapshot.start+insertion.length(),label,projection,
                          Collections.unmodifiableList(rows)));
    }

    synchronized Ghost render(Snapshot current) { return current(current)?ghost:null; }

    /** Stale/disabled/composing offers produce neither text nor an undo entry. */
    synchronized Edit accept(Snapshot current) {
        if(!current(current))return null;
        consumed=true;
        return new Edit(current.start,insertion,current.start+selectFrom,current.start+selectTo);
    }

    synchronized void dismiss() { consumed=true; }

    private boolean current(Snapshot actual) {
        return !consumed&&actual!=null&&actual.eligible()
                &&expected.generation==actual.generation&&expected.start==actual.start
                &&expected.document.equals(actual.document)&&expected.text.equals(actual.text);
    }

    private static boolean boundary(String text,int offset) {
        if(offset<0||offset>text.length())return false;
        return offset==0||offset==text.length()
                ||!Character.isLowSurrogate(text.charAt(offset))
                ||!Character.isHighSurrogate(text.charAt(offset-1));
    }

    private static int utf16AtUtf8(String text,int requested) {
        if(requested<0)return -1;
        int found=-1, bytes=0;
        for(int i=0;i<text.length();) {
            if(bytes==requested)found=i;
            char ch=text.charAt(i++);
            if(Character.isHighSurrogate(ch)) {
                if(i==text.length()||!Character.isLowSurrogate(text.charAt(i)))return -1;
                ++i; bytes+=4;
            } else {
                if(Character.isLowSurrogate(ch))return -1;
                bytes+=ch<0x80?1:ch<0x800?2:3;
            }
        }
        return bytes==requested?text.length():found;
    }
}
