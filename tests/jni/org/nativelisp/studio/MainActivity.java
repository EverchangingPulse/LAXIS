package org.nativelisp.studio;
public class MainActivity {
    static { System.loadLibrary("lisp_studio"); }
    private static native String nativeEval(String source);
    private static native String nativeAssembly(String source);
    private static native void nativeReset();
    private static native int[] nativeFrame();
    private static native String[] nativeButtons();
    private static native String nativeTouch(int action,int x,int y,String handler);
    private static void check(boolean yes){if(!yes)throw new AssertionError();}
    public static void main(String[] args) {
        check(nativeEval("(def c (canvas 20 20 0)) (def w (window \"test\" c)) (def n 0) (window-button w \"go\" \"Go\" 0 0 10 10) (draw-pixel c 1 1 16711680) (window-render w)").equals("<window>"));
        int[] frame=nativeFrame();check(frame.length==402&&frame[0]==20&&frame[1]==20&&frame[23]==0xffff0000);
        check(nativeButtons().length==5&&nativeButtons()[0].equals("Go"));
        nativeTouch(0,5,5,"");check(nativeTouch(1,5,5,"(if (= (car (window-poll w)) 'click) (set n (+ n 1)) n)").equals("1"));
        check(nativeEval("n").equals("1"));check(nativeAssembly("(+ 1 2)").contains("lisp_entry"));
        nativeReset();check(nativeFrame()==null);check(nativeEval("(+ 1 2)").equals("3"));
        check(nativeEval("(text-codepoint-length \"📎\")").equals("1"));
        check(nativeEval("(text-grapheme-length \"👩🏽‍💻\")").equals("1"));
        check(nativeEval("(text+ \"日本語\" \"🌍\")").equals("\"日本語🌍\""));
        System.out.println("11 JNI integration checks passed");
    }
}
