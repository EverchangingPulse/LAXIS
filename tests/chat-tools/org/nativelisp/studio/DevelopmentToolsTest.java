package org.nativelisp.studio;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

public final class DevelopmentToolsTest {
    private static int checks;
    private static final int NATIVE_TASK_TIMEOUT = 120;
    private static void check(boolean value,String name){if(!value)throw new AssertionError(name);checks++;System.out.println("PASS "+name);}
    private static void check(boolean value,String name,String transcript){check(value,value?name:name+"\nActual terminal transcript:\n"+transcript);}
    private interface Checked {void run()throws Exception;}
    private static void rejected(Checked action,String name)throws Exception {try{action.run();throw new AssertionError("Expected rejection: "+name);}catch(IOException expected){check(true,name);}}
    private static String digest(Path p)throws Exception{return DevelopmentTools.hash(Files.readAllBytes(p));}
    public static void main(String[] args)throws Exception {
        Path base=Files.createTempDirectory("native-lisp-agent-test");Path workspace=Files.createDirectory(base.resolve("workspace"));
        try{
            Path root=Files.createDirectories(workspace.resolve("projects/Demo"));
            ProjectTools project=new ProjectTools(workspace.toFile(),"Demo");DevelopmentTools dev=new DevelopmentTools(project);
            check(dev.write("src/main.lisp","NEW","(defn answer () 41)\n").startsWith("SAVED"),"create real source file");
            Path source=root.resolve("src/main.lisp");String hash=digest(source);
            check(dev.read("src/main.lisp",1,20).contains("SHA256: "+hash),"read returns version hash");
            rejected(()->dev.write("src/main.lisp","NEW","bad"),"existing-file creation rejected");
            check(dev.replace("src/main.lisp",hash,"41","42").startsWith("SAVED"),"unique exact edit");
            rejected(()->dev.write("src/main.lisp",hash,"stale"),"stale write rejected");
            check(new String(Files.readAllBytes(source),StandardCharsets.UTF_8).contains("42"),"changed bytes on disk");
            rejected(()->dev.replace("src/main.lisp",digest(source),"not present","x"),"missing exact fragment rejected");
            dev.write("src/duplicate.txt","NEW","α α");rejected(()->dev.replace("src/duplicate.txt",digest(root.resolve("src/duplicate.txt")),"α","β"),"ambiguous exact fragment rejected");
            rejected(()->dev.write("../Other/secret.lisp","NEW","x"),"outside project write rejected");
            rejected(()->dev.write("src/binary.txt","NEW","a\0b"),"binary content rejected");
            check(DevelopmentTools.page("one\ntwo\nthree",1,2).equals("1: one\n2: two\nNEXT_LINE 3"),"documentation pagination");
            rejected(()->DevelopmentTools.taskCommand(base,workspace,base,"Demo","test","../secret.lisp","Debug"),"task traversal rejected");
            rejected(()->DevelopmentTools.taskCommand(base,workspace,base,"Demo","exec","","Debug"),"unknown task rejected");
            Path ideRoot=Files.createDirectory(workspace.resolve("ide"));
            String longLine="λ😀"+String.join("",Collections.nCopies(40000,"a"));
            Files.write(ideRoot.resolve("studio.lisp"),longLine.getBytes(StandardCharsets.UTF_8));
            Files.write(ideRoot.resolve("layout.lxd"),"(lxd (kind layout) (name \"studio-layout\") (payload (layout)))".getBytes(StandardCharsets.UTF_8));
            ProjectTools legacy=new ProjectTools(workspace.toFile(),"");
            rejected(()->legacy.list("ide",0),"legacy project does not expose IDE source");
            rejected(()->project.read("../ide/studio.lisp",1,1),"named project cannot escape into IDE source");
            ProjectTools ide=ProjectTools.ide(workspace.toFile());DevelopmentTools ideDev=new DevelopmentTools(ide);
            check(ide.list(".",0).contains("studio.lisp")&&ide.list(".",0).contains("layout.lxd"),"separate IDE source discovery");
            String chunk=ideDev.readChunk("studio.lisp",0,2);
            check(chunk.contains("λ😀\nNEXT_OFFSET 2")&&chunk.contains(digest(ideRoot.resolve("studio.lisp"))),"IDE chunk read Unicode and hash");
            check(ideDev.readChunk("studio.lisp",2,12000).endsWith("NEXT_OFFSET 12002"),"IDE long-line chunk pagination");
            check(ideDev.replace("layout.lxd",digest(ideRoot.resolve("layout.lxd")),"(lxd (kind layout) (name \"studio-layout\") (payload (layout)))","(lxd (kind layout) (name \"studio-layout\") (payload (layout (root))))").contains("EDIT DIFF"),"IDE edit emits diff");
            rejected(()->ideDev.write("../project.lisp","NEW","bad"),"IDE scope traversal rejected");
            rejected(()->ideDev.readChunk("studio.lisp",50000,2),"IDE chunk past end rejected");
            Files.createSymbolicLink(ideRoot.resolve("other"),root);
            rejected(()->ideDev.readChunk("other/src/main.lisp",0,10),"IDE symlink traversal rejected");
            if(args.length>0){
                Path cli=Paths.get(args[0]).toAbsolutePath(),program=Paths.get("android/app/src/main/assets/studio.lisp").toAbsolutePath();
                String sh=Files.exists(Paths.get("/system/bin/sh"))?"/system/bin/sh":"/bin/sh";
                dev.write("project.lisp","NEW","(project (name \"Demo\") (version \"1.0.0\") (entry \"src/main.lisp\") (sources (\"src/main.lisp\")) (dependencies ()) (exports ()) (profiles ((Debug mixed) (Release interpreted))) (tests (\"tests/core.lisp\")))");
                dev.write("tests/core.lisp","NEW","(load \"src/main.lisp\")\n(assert-equal 43 (answer))\n");
                try(TerminalSessions sessions=new TerminalSessions(workspace.toFile(),sh,cli)){
                    String task=DevelopmentTools.taskCommand(cli,workspace,program,"Demo","test","","Debug");
                    String result=sessions.execute("Demo",task,NATIVE_TASK_TIMEOUT);check(result.endsWith("[exit 1]")&&result.contains("FAIL projects/Demo/tests/core.lisp"),"actual failing project test reaches terminal",result);
                    dev.replace("src/main.lisp",digest(source),"42","43");
                    result=sessions.execute("Demo",task,NATIVE_TASK_TIMEOUT);check(result.endsWith("[exit 0]")&&result.contains("1/1 test files passed"),"edit–test–repair loop passed",result);
                    check(sessions.display("Demo").contains("FAIL projects/Demo/tests/core.lisp")&&sessions.display("Demo").contains("PASS projects/Demo/tests/core.lisp"),"both real outcomes retained in terminal transcript");
                    String build=DevelopmentTools.taskCommand(cli,workspace,program,"Demo","build","","Debug");
                    result=sessions.execute("Demo",build,NATIVE_TASK_TIMEOUT);check(result.endsWith("[exit 0]"),"actual manifest build",result);
                    result=sessions.execute("Demo",build,NATIVE_TASK_TIMEOUT);check(result.endsWith("[exit 0]")&&result.contains("UP-TO-DATE projects/Demo/src/main.lisp"),"incremental build cache reused",result);
                    String run=DevelopmentTools.taskCommand(cli,workspace,program,"Demo","run-mixed","tests/core.lisp","Release");
                    result=sessions.execute("Demo",run,NATIVE_TASK_TIMEOUT);check(result.endsWith("[exit 0]"),"actual mixed execution",result);
                    Path test=root.resolve("tests/core.lisp");dev.replace("tests/core.lisp",digest(test),"43","44");
                    result=sessions.execute("Demo",task,NATIVE_TASK_TIMEOUT);check(result.endsWith("[exit 1]"),"regression returns nonzero status",result);
                }
            }
            System.out.println(checks+" development agent checks passed");
        }finally{try(java.util.stream.Stream<Path> paths=Files.walk(base)){for(Path p:paths.sorted(Comparator.reverseOrder()).toArray(Path[]::new))Files.deleteIfExists(p);}}
    }
}
