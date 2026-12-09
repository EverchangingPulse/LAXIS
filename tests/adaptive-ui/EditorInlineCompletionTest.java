package org.nativelisp.studio;

import java.util.Arrays;

final class EditorInlineCompletionTest {
    private static int assertions;
    private static void must(boolean condition,String message) {
        ++assertions;
        if(!condition)throw new AssertionError(message);
    }

    private static EditorInlineCompletion.Snapshot snapshot(String document,String text,int start,int end,
                                                              long revision,boolean enabled,boolean composing) {
        return new EditorInlineCompletion.Snapshot(document,text,start,end,revision,enabled,composing);
    }

    public static void main(String[] args) {
        String document="src/panel.lxs", text="; π 😀\r\n(defn)";
        int cursor=text.indexOf(')'), bytes=text.substring(0,cursor).getBytes(java.nio.charset.StandardCharsets.UTF_8).length;
        String inserted=" function-name (value)\r\n  value";
        EditorInlineCompletion.Snapshot original=snapshot(document,text,cursor,cursor,21,true,false);
        EditorInlineCompletion completion=EditorInlineCompletion.offer(original,bytes,inserted,1,14,"defn scaffold");
        must(completion!=null,"offer captured");
        EditorInlineCompletion.Ghost ghost=completion.render(original);
        must(ghost!=null&&ghost.caret==cursor&&ghost.label.equals("defn scaffold"),"ghost at UTF-16 caret");
        must(ghost.rows.equals(Arrays.asList(" function-name (value)","  value")),"render logical rows without CR");
        must(original.text.equals(text)&&text.charAt(cursor)==')',"render did not touch source");
        must(ghost.projectedText.substring(ghost.caret,ghost.ghostEnd).equals(inserted),
                "projection styles exactly the inserted ghost");
        must(ghost.projectedText.charAt(ghost.ghostEnd)==')',"existing closer shifts in the overlay only");
        try { ghost.rows.set(0,"mutation"); throw new AssertionError("ghost rows mutable"); }
        catch(UnsupportedOperationException expected) { ++assertions; }

        EditorInlineCompletion.Snapshot newer=snapshot(document,text,cursor,cursor,22,true,false);
        EditorInlineCompletion.Snapshot moved=snapshot(document,text,cursor-1,cursor-1,21,true,false);
        EditorInlineCompletion.Snapshot typed=snapshot(document,text+" ",cursor,cursor,21,true,false);
        EditorInlineCompletion.Snapshot another=snapshot("src/other.lxs",text,cursor,cursor,21,true,false);
        EditorInlineCompletion.Snapshot off=snapshot(document,text,cursor,cursor,21,false,false);
        EditorInlineCompletion.Snapshot composing=snapshot(document,text,cursor,cursor,21,true,true);
        EditorInlineCompletion.Snapshot selected=snapshot(document,text,cursor-1,cursor,21,true,false);
        for(EditorInlineCompletion.Snapshot bad:Arrays.asList(newer,moved,typed,another,off,composing,selected)) {
            must(completion.render(bad)==null,"stale or ineligible ghost hidden");
            must(completion.accept(bad)==null,"stale or ineligible acceptance refused");
        }
        EditorInlineCompletion.Edit edit=completion.accept(original);
        must(edit!=null&&edit.at==cursor&&edit.text.equals(inserted),"single edit at original caret");
        String accepted=text.substring(0,edit.at)+edit.text+text.substring(edit.at);
        must(accepted.endsWith("(defn function-name (value)\r\n  value)"),"preserved existing close");
        must(accepted.substring(edit.selectStart,edit.selectEnd).equals("function-name"),"correct placeholder selected");
        must(completion.accept(original)==null&&completion.render(original)==null,"accepted only once");

        must(EditorInlineCompletion.offer(original,bytes-1,inserted,1,14,"x")==null,"wrong byte caret refused");
        must(EditorInlineCompletion.offer(off,bytes,inserted,1,14,"x")==null,"off never captures");
        must(EditorInlineCompletion.offer(composing,bytes,inserted,1,14,"x")==null,"composing never captures");
        must(EditorInlineCompletion.offer(selected,bytes,inserted,1,14,"x")==null,"range selections not captured");
        must(EditorInlineCompletion.offer(original,bytes,"😀",1,4,"x")==null,"mid UTF-8 placeholder refused");
        must(EditorInlineCompletion.offer(original,bytes,"a\rb",0,1,"x")==null,"lone CR refused");
        must(EditorInlineCompletion.offer(original,bytes,"a\u0000b",0,1,"x")==null,"control character refused");
        must(EditorInlineCompletion.offer(original,bytes,inserted,1,14,"label\nx")==null,"control in label refused");
        must(EditorInlineCompletion.offer(original,bytes,"\ud800",0,0,"x")==null,"unpaired surrogate insertion refused");
        must(EditorInlineCompletion.offer(original,bytes,"\n\n\n\n\n\n\n\n\n",0,0,"x")==null,"too many ghost rows refused");
        EditorInlineCompletion.Snapshot malformed=snapshot(document,"\ud800abc",1,1,22,true,false);
        must(EditorInlineCompletion.offer(malformed,1,"x",0,0,"x")==null,"malformed source refused");

        EditorInlineCompletion unicode=EditorInlineCompletion.offer(original,bytes,"😀α\n  value",0,6,"Unicode");
        EditorInlineCompletion.Edit utf=unicode.accept(original);
        must(utf.selectEnd-utf.selectStart==3,"astral plus BMP selections use UTF-16 safely");
        EditorInlineCompletion cancelled=EditorInlineCompletion.offer(original,bytes,inserted,1,14,"x");
        cancelled.dismiss();
        must(cancelled.render(original)==null&&cancelled.accept(original)==null,"Esc/dismiss does not insert");
        System.out.println("Editor inline UI primitives: "+assertions+" checks passed");
    }
}
