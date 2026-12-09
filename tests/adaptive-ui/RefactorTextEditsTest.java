package org.nativelisp.studio;

import java.util.Arrays;
import java.util.Collections;
import static org.nativelisp.studio.RefactorTextEdits.Edit;

public final class RefactorTextEditsTest {
    private static void refusals(String text,Edit... edits) {
        try {
            RefactorTextEdits.preview(text,Arrays.asList(edits));
            throw new AssertionError("Invalid refactor preview accepted");
        } catch(IllegalArgumentException expected) {}
    }
    public static void main(String[] args) {
        String source="😀\r\n(defn f (x) (+ x 1))";
        int start=RefactorTextEdits.byteOffset(source,source.indexOf("(+"));
        String result=RefactorTextEdits.preview(source,Arrays.asList(
            new Edit(start,start+7,"(+ x 1)","(bump x)"),
            new Edit(6,6,"","(defn bump (x) (+ x 1))\r\n")));
        if(!result.equals("😀\r\n(defn bump (x) (+ x 1))\r\n(defn f (x) (bump x))"))
            throw new AssertionError(result);
        refusals(source,new Edit(1,2,"",""));
        refusals(source,new Edit(start,start+7,"(+ x 2)","(bump x)"));
        refusals(source,new Edit(start,start+7,"(+ x 1)","(bump x)"),new Edit(start,start,"","unsafe"));
        refusals(source,new Edit(0,0,"","unsafe"),new Edit(start,start+7,"(+ x 1)","(bump x)"));
        refusals("\ud800",new Edit(0,0,"","nothing"));
        if(!source.equals(RefactorTextEdits.preview(source,Collections.emptyList())))
            throw new AssertionError("Empty plan changed the snapshot");
        System.out.println("PASS: UTF-8 refactor splices preserve CRLF, emoji, and unchanged text; stale/overlapping ranges rejected");
    }
}
