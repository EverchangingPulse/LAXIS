package org.nativelisp.studio;

public final class EditorIndentSnapshotTest {
    private static int checked;
    private static void expect(boolean expected,String original,int caret,String current,int start,int end){
        if(expected!=EditorAnalysis.canIndent(original,caret,current,start,end))
            throw new AssertionError("Unexpected indentation snapshot decision at case "+(checked+1));
        checked++;
    }
    public static void main(String[] args){
        expect(true, "(\n)",2,"(\n)",2,2);
        expect(true, "(\n)",2,"(\nhello)",7,7);
        expect(true, "[😀\n]",4,"[😀\n]",4,4);
        expect(true, "\n",1,"\na",2,2);
        expect(false,"(\n)",2,"[\nhello)",7,7);
        expect(false,"(\n)",2,"(\nhello]",7,7);
        expect(false,"(\n)",2,"(\nhello)",0,0);
        expect(false,"(\n)",2,"(\nhello)",2,7);
        expect(false,"(\n)",2,"(\nhello\n)",8,8);
        expect(false,"(\n)",2,"(\nhello\r)",8,8);
        expect(false,"(\n)",2,"(",1,1);
        expect(false,"()",1,"()",1,1);
        expect(false,"(\n)",-1,"(\n)",2,2);
        expect(false,"(\n)",4,"(\n)",2,2);
        System.out.println("PASS: "+checked+" editor Enter snapshot and stale reply cases");
    }
}
