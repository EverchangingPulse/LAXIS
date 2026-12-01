package org.nativelisp.studio;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.atomic.AtomicInteger;

public final class BuildKitTest {
    private static int checks;
    private static final int NATIVE_TASK_TIMEOUT = 120;
    private static void check(boolean value,String name){if(!value)throw new AssertionError(name);checks++;System.out.println("PASS "+name);}
    private static void check(boolean value,String name,String transcript){check(value,value?name:name+"\nActual terminal transcript:\n"+transcript);}
    private static boolean passed(String s){return s.endsWith("[exit 0]");}
    private static String text(Path p)throws IOException{return new String(Files.readAllBytes(p),StandardCharsets.UTF_8);}
    public static void main(String[] args)throws Exception{
        if(args.length!=1)throw new IOException("Supply CLI path");
        Path cli=Paths.get(args[0]).toAbsolutePath(),program=Paths.get("android/app/src/main/assets/studio.lisp").toAbsolutePath(),library=Paths.get("lib/build-kit.lisp").toAbsolutePath();
        Path base=Files.createTempDirectory("native-lisp-build-kit"),project=Files.createDirectories(base.resolve("projects/Demo"));
        Files.createDirectories(project.resolve("src"));Files.createDirectories(project.resolve("tests"));
        Files.write(project.resolve("project.lisp"),"(project (name \"Demo\") (version \"1.0.0\") (entry \"src/main.lisp\") (sources (\"src/main.lisp\")) (dependencies ()) (exports ()) (profiles ((Debug mixed) (Release interpreted))) (tests (\"tests/core.lisp\")))".getBytes(StandardCharsets.UTF_8));
        Path source=project.resolve("src/main.lisp");Files.write(source,"(defn answer ((n :i64)) :i64 (+ n 2))\n".getBytes(StandardCharsets.UTF_8));
        Path test=project.resolve("tests/core.lisp");Files.write(test,"(load \"src/main.lisp\") (assert-equal 42 (answer 40))".getBytes(StandardCharsets.UTF_8));
        AtomicInteger calls=new AtomicInteger();String sh=Files.exists(Paths.get("/system/bin/sh"))?"/system/bin/sh":"/bin/sh";
        try(LocalBuildService service=new LocalBuildService((p,s,e,f)->{calls.incrementAndGet();if(!p.equals("Demo")||!s.equals("ide001")||!e.equals("ide/studio.lisp")||!f.equals("Release"))throw new IOException("Bad export arguments");return "PASS Test transport receipt";})){
            Map<String,String> env=new HashMap<>();env.put("NATIVE_LISP_IDE_SOURCE",program.toString());env.put("NATIVE_LISP_BUILD_LIBRARY",library.toString());env.put("NATIVE_LISP_BUILD_PORT",Integer.toString(service.port()));env.put("NATIVE_LISP_BUILD_AUTH",service.credential());
            try(TerminalSessions sessions=new TerminalSessions(base.toFile(),sh,cli,env)){
                String out=sessions.execute("Demo","lbuild help",10);check(passed(out)&&out.contains("lbuild apk"),"command help",out);
                out=sessions.execute("Demo","cd / && lbuild build",NATIVE_TASK_TIMEOUT);check(passed(out)&&out.contains("PHASE Resolve dependencies")&&out.contains("PASS MODULE projects/Demo/project.lisp")&&out.contains("PROGRESS 1/1"),"build uses selected project independent of cwd",out);
                String log=sessions.execute("Demo","lbuild log",NATIVE_TASK_TIMEOUT);check(passed(log)&&log.contains("PASS BUILD")&&log.contains("PASS TASK"),"saved successful build report",log);
                out=sessions.execute("Demo","lbuild build",NATIVE_TASK_TIMEOUT);check(passed(out)&&out.contains("UP-TO-DATE"),"incremental cache reused",out);
                out=sessions.execute("Demo","lbuild clean",NATIVE_TASK_TIMEOUT);check(passed(out)&&out.contains("Build artifacts cleaned"),"clean command",out);
                out=sessions.execute("Demo","lbuild rebuild '' Release",NATIVE_TASK_TIMEOUT);check(passed(out)&&out.contains("Release/interpreted"),"release profile and rebuild",out);
                out=sessions.execute("Demo","lbuild build-file src/main.lisp",NATIVE_TASK_TIMEOUT);check(passed(out)&&out.contains("PASS BUILD FILE"),"file build",out);
                out=sessions.execute("Demo","lbuild test",NATIVE_TASK_TIMEOUT);check(passed(out)&&out.contains("PASS projects/Demo/tests/core.lisp"),"configured tests pass",out);
                Files.write(test,"(load \"src/main.lisp\") (assert-equal 43 (answer 40))".getBytes(StandardCharsets.UTF_8));
                out=sessions.execute("Demo","lbuild test",NATIVE_TASK_TIMEOUT);check(out.endsWith("[exit 1]")&&out.contains("FAIL projects/Demo/tests/core.lisp"),"real failed assertion",out);
                out=sessions.execute("Demo","lbuild log",NATIVE_TASK_TIMEOUT);check(out.endsWith("[exit 1]")&&out.contains("FAIL TASK"),"failed log retains failure status",out);
                Files.write(source,"(defn invalid (".getBytes(StandardCharsets.UTF_8));out=sessions.execute("Demo","lbuild build",NATIVE_TASK_TIMEOUT);check(out.endsWith("[exit 1]")&&out.contains("FAIL MODULE")&&out.contains("parse error"),"parse error fails module and build",out);
                out=sessions.execute("Demo","lbuild check-ide \"$NATIVE_LISP_IDE_SOURCE\"",NATIVE_TASK_TIMEOUT);check(passed(out)&&out.contains("PASS IDE SMOKE CHECK"),"isolated IDE startup check",out);
                Path invalid=base.resolve("bad.lisp");Files.write(invalid,"(defn dispatch (e a b) 42)".getBytes(StandardCharsets.UTF_8));
                out=sessions.execute("Demo","lbuild check-ide "+DevelopmentTools.quote(invalid.toString()),NATIVE_TASK_TIMEOUT);check(out.endsWith("[exit 1]"),"invalid IDE candidate rejected",out);
                out=sessions.execute("Demo","lbuild image \"$NATIVE_LISP_BUILD_LIBRARY\" \"$NATIVE_LISP_WORKSPACE/kit.nlir\"",NATIVE_TASK_TIMEOUT);check(passed(out)&&Files.size(base.resolve("kit.nlir"))>0,"library image generation",out);
                out=sessions.execute("Demo","lbuild apk ide001 ide/studio.lisp Release",NATIVE_TASK_TIMEOUT);check(passed(out)&&out.contains("PASS Test transport receipt")&&calls.get()==1,"Lisp client reaches authenticated platform broker (mock signing handler)",out);
                out=sessions.execute("Demo","NATIVE_LISP_BUILD_AUTH=bad lbuild apk ide001 ide/studio.lisp Release",NATIVE_TASK_TIMEOUT);check(out.endsWith("[exit 1]")&&calls.get()==1,"invalid broker credential rejected",out);
                out=sessions.execute("Demo","lbuild apk studio ide/studio.lisp Release",NATIVE_TASK_TIMEOUT);check(out.endsWith("[exit 1]")&&calls.get()==1,"running package suffix rejected",out);
                Process child=new ProcessBuilder(cli.toString(),"ide-export-plan",base.toString(),program.toString(),"Demo","ide/studio.lisp","Debug","ide001").redirectErrorStream(true).start();
                ByteArrayOutputStream data=new ByteArrayOutputStream();try(InputStream in=child.getInputStream()){byte[] b=new byte[8192];for(int n;(n=in.read(b))!=-1;)data.write(b,0,n);}String plan=data.toString("UTF-8");
                check(child.waitFor()==0&&plan.startsWith("[true,")&&plan.contains("export-apk")&&!plan.contains("projects/Demo/src/main.lisp"),"Lisp clone plan avoids unrelated project files",plan);
            }
        }finally{try(java.util.stream.Stream<Path> paths=Files.walk(base)){for(Path p:paths.sorted(Comparator.reverseOrder()).toArray(Path[]::new))Files.deleteIfExists(p);}}
        System.out.println(checks+" build toolkit integration checks passed");
    }
}
