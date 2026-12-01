package org.nativelisp.studio;

public final class WorkspaceViewportsTest {
    private static int checks;
    private static void equal(int expected,int actual){if(expected!=actual)throw new AssertionError(expected+" != "+actual);checks++;}
    private static void absent(Object value){if(value!=null)throw new AssertionError("Unexpected viewport");checks++;}
    public static void main(String[] args){
        WorkspaceViewports positions=new WorkspaceViewports();
        absent(positions.restore("missing",""));
        positions.save("src/main.lisp","abcdef",4,2,12,120);
        positions.save("src/other.lisp","abc",1,3,7,90);
        WorkspaceViewports.Position first=positions.restore("src/main.lisp","abcdef");
        equal(4,first.start);equal(2,first.end);equal(12,first.x);equal(120,first.y);
        WorkspaceViewports.Position second=positions.restore("src/other.lisp","abc");
        equal(1,second.start);equal(3,second.end);equal(7,second.x);equal(90,second.y);
        WorkspaceViewports.Position clipped=positions.restore("src/main.lisp","a");
        equal(1,clipped.start);equal(1,clipped.end);
        positions.save("src/main.lisp","abc",-1,99,-5,-1);
        WorkspaceViewports.Position bounded=positions.restore("src/main.lisp","abc");
        equal(0,bounded.start);equal(3,bounded.end);equal(0,bounded.x);equal(0,bounded.y);
        positions.save("","a",0,1,0,0);absent(positions.restore("","a"));
        System.out.println(checks+" workspace viewport checks passed");
    }
}
