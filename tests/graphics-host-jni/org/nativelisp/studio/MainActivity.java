package org.nativelisp.studio;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
public class MainActivity {
    static { System.loadLibrary("lisp_studio"); }
    private static native String nativeEval(String source);
    private static native void nativeReset();
    private static native int[] nativeFrame();
    private static native String[] nativeButtons();
    private static native String nativeTouch(int action,int x,int y,String handler);
    private static void equal(Object expected,Object actual){if(!expected.equals(actual))throw new AssertionError(expected+" != "+actual);}
    private static String read(Path file)throws Exception{return new String(Files.readAllBytes(file),StandardCharsets.UTF_8);}
    private static int checkSamples(Path file)throws Exception{
        int checks=0;
        int[] frame=nativeFrame();
        if(frame==null||frame.length!=2+frame[0]*frame[1])throw new AssertionError("Invalid frame");
        for(String line:Files.readAllLines(file)){
            if(line.trim().isEmpty()||line.startsWith("#"))continue;
            String[] parts=line.trim().split("\\s+",4);
            if(parts[3].contains("button")){
                String[] buttons=nativeButtons();equal(5,buttons.length);equal(file.getParent().getFileName().toString().equals("05-timed-object") ? "Reverse" : "Go",buttons[0]);equal("90",buttons[1]);equal("180",buttons[2]);equal("140",buttons[3]);equal("40",buttons[4]);
            }else{
                int x=Integer.parseInt(parts[0]),y=Integer.parseInt(parts[1]);
                equal(Integer.parseInt(parts[2],16),frame[2+y*frame[0]+x]&0xffffff);
            }
            checks++;
        }
        return checks;
    }
    public static void main(String[] args)throws Exception{
        int checks=0;
        for(Path path:Files.list(Paths.get(args[0])).sorted().toArray(Path[]::new)){
            String[] fixture;
            switch (path.getFileName().toString()) {
                case "01-primitives": fixture = new String[]{"draw-primitives.lxs", ""}; break;
                case "02-images": fixture = new String[]{"image-clipping.lxs", ""}; break;
                case "03-button": fixture = new String[]{"button-click-setup.lxs", "assert-button-click.lxs"}; break;
                case "04-miss": fixture = new String[]{"button-miss-setup.lxs", "assert-button-miss.lxs"}; break;
                case "05-timed-object": fixture = new String[]{"timed-sprite-setup.lxs", "reverse-sprite-motion.lxs"}; break;
                default: fixture = new String[]{"source.lxs", "handler.lxs"};
            }
            nativeReset();
            equal("true",nativeEval(read(path.resolve(fixture[0])).replace("@CASE_DIR@",path.toAbsolutePath().toString())).trim());checks++;
            checks+=checkSamples(path.resolve("before.tsv"));
            if(Files.exists(path.resolve("tap.txt"))){
                String[] p=read(path.resolve("tap.txt")).trim().split("\\s+");int x=Integer.parseInt(p[0]),y=Integer.parseInt(p[1]);
                nativeTouch(0,x,y,"");equal("true",nativeTouch(1,x,y,read(path.resolve(fixture[1]))).trim());checks++;
                checks+=checkSamples(path.resolve("after.tsv"));
            }
            System.out.println("PASS native fixture: "+path.getFileName());
        }
        nativeReset();System.out.println(checks+" native fixture checks passed (Android rendering not exercised)");
    }
}
