package org.nativelisp.studio;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

public final class ChatToolsTest {
    private static int checks;
    interface Operation { void run() throws Exception; }
    private static void check(boolean value, String name) { if(!value)throw new AssertionError(name);checks++; }
    private static void rejected(Operation op, String name) throws Exception {try{op.run();throw new AssertionError(name);}catch(IOException expected){checks++;}}
    public static void main(String[] args)throws Exception {
        Path base=Files.createTempDirectory("native-lisp-project-tools");
        try {
            String shell=Files.exists(Paths.get("/system/bin/sh"))?"/system/bin/sh":"/bin/sh";
            Path root=Files.createDirectories(base.resolve("projects/Demo"));
            Path src=Files.createDirectories(root.resolve("src"));
            Path other=Files.createDirectories(base.resolve("projects/Other"));
            Files.write(other.resolve("outside.lisp"),"outside".getBytes(StandardCharsets.UTF_8));
            Files.write(src.resolve("main.lisp"),"(print 42)\nαβ\nthird\nfourth".getBytes(StandardCharsets.UTF_8));
            Files.write(root.resolve("project.lisp"),"(project)".getBytes(StandardCharsets.UTF_8));
            Files.write(root.resolve("image.bin"),new byte[]{0,1,2});
            Files.createSymbolicLink(root.resolve("outside"),other);
            ProjectTools project=new ProjectTools(base.toFile(),"Demo");
            String files=project.list(".",0);check(files.contains("src/")&&files.contains("project.lisp"),"project listing");
            check(!files.contains("outside"),"symlink hidden");
            check(project.list("src",0).contains("src/main.lisp"),"nested listing");
            String page=project.read("src/main.lisp",2,2);check(page.contains("2: αβ")&&page.contains("3: third")&&page.contains("NEXT_LINE 4"),"Unicode and paging");
            check(project.read("src/main.lisp",4,2).contains("4: fourth"),"last page");
            check(project.read("src/main.lisp",20,2).equals("(end of file)"),"end of file");
            rejected(()->project.read("../Other/outside.lisp",1,1),"traversal");
            rejected(()->project.read("outside/outside.lisp",1,1),"symlink traversal");
            rejected(()->project.read(other.resolve("outside.lisp").toString(),1,1),"absolute path");
            rejected(()->project.read("image.bin",1,1),"binary file");
            rejected(()->project.read("src/main.lisp",0,1),"invalid line offset");
            rejected(()->project.list(".",-1),"invalid list offset");
            rejected(()->new ProjectTools(base.toFile(),"../Other"),"invalid project");
            String result=project.shell(shell,"pwd; printf 'shell-ok\\n'; exit 7",2);
            check(result.contains(root.toString())&&result.contains("shell-ok")&&result.contains("[exit 7]"),"terminal cwd and exit code");
            check(project.shell(shell,"printf '(print 99)' > src/new.lisp; cat src/new.lisp",2).contains("(print 99)"),"terminal writes project");
            check(project.read("src/new.lisp",1,2).contains("(print 99)"),"read sees terminal changes");
            check(project.shell(shell,"exec sleep 3",1).contains("timeout"),"terminal timeout");
            String capped=project.shell(shell,"head -c 50000 /dev/zero | tr '\\000' x",2);
            check(capped.contains("[output capped]"),"bounded terminal output");
            ProjectTools legacy=new ProjectTools(base.toFile(),"");check(!legacy.list(".",0).contains("projects/"),"legacy scope isolation");
            Path shared=Files.createDirectories(base.resolve("shared/Download/native-lisp-v14"));
            Path nested=Files.createDirectories(shared.resolve("native-lisp-v14"));
            Files.write(nested.resolve("main.lisp"),"(print 42)".getBytes(StandardCharsets.UTF_8));
            check(ProjectTools.listShared(base.resolve("shared"),shared.toString(),0).contains("native-lisp-v14/"),"shared nested directory");
            check(ProjectTools.listShared(base.resolve("shared"),nested.toString(),0).contains("main.lisp"),"shared source discovery");
            Path empty=Files.createDirectories(shared.resolve("empty"));
            check(ProjectTools.listShared(base.resolve("shared"),empty.toString(),0).contains("Visible entries: 0"),"empty directory distinguished");
            rejected(()->ProjectTools.listShared(base.resolve("shared"),root.toString(),0),"shared scope boundary");
            rejected(()->ProjectTools.listShared(base.resolve("shared"),shared.resolve("missing").toString(),0),"missing shared directory distinguished");
            rejected(()->ProjectTools.listShared(base.resolve("shared"),"relative",0),"absolute shared path required");
            Path downloads=base.resolve("shared/Download");
            FilesystemDiagnostic local=new FilesystemDiagnostic(downloads);
            String localResult=FilesystemDiagnostic.run(project,shell,local.command(),30);
            System.out.println("HOST TERMINAL\n"+localResult);
            local.verify(localResult);check(Files.notExists(local.directory),"local filesystem lifecycle and cleanup");
            FilesystemDiagnostic remote=new FilesystemDiagnostic(downloads);
            FilesystemDiagnostic.validateCall(remote.command(),"run_terminal",remote.command(),1);
            String remoteResult=FilesystemDiagnostic.run(project,shell,remote.command());
            System.out.println("HOST TOOL EXECUTOR (not live API)\n"+remoteResult);
            remote.verify(remoteResult);check(Files.notExists(remote.directory),"tool executor lifecycle and cleanup");
            String receipt=FilesystemDiagnostic.receipt();
            FilesystemDiagnostic.verifyReply(remote.payload+" "+receipt,remote.payload,receipt);check(!receipt.equals(remote.payload),"fresh receipt after tool execution");
            rejected(()->FilesystemDiagnostic.verifyReply(remote.payload,remote.payload,receipt),"reject reply without receipt");
            rejected(()->FilesystemDiagnostic.validateCall(remote.command(),"run_terminal","ls",1),"reject altered remote command");
            rejected(()->FilesystemDiagnostic.validateCall(remote.command(),"other",remote.command(),1),"reject other remote tool");
            rejected(()->FilesystemDiagnostic.validateCall(remote.command(),"run_terminal",remote.command(),2),"reject extra arguments");
            rejected(()->remote.verify("$ "+remote.command()+"\n[exit 0]"),"reject exit zero without actual evidence");
            rejected(()->remote.verify(remoteResult.replace("READ "+remote.payload,"READ wrong")),"reject wrong read-back");
            rejected(()->remote.verify(remoteResult.replace("[exit 0]","[exit 1]")),"reject failed shell");
            Files.createDirectory(remote.directory);rejected(()->remote.verify(remoteResult),"reject leftover directory");Files.delete(remote.directory);
            FilesystemDiagnostic missing=new FilesystemDiagnostic(downloads.resolve("missing"));
            String failed=FilesystemDiagnostic.run(project,shell,missing.command());rejected(()->missing.verify(failed),"reject mkdir failure");
            String reportPath=FilesystemDiagnostic.writeReport(downloads,"RESULT PASS\n");check(Files.readAllLines(Paths.get(reportPath)).equals(Collections.singletonList("RESULT PASS")),"report saved");
            ChatEvents events=new ChatEvents();List<String> a=new ArrayList<>(),b=new ArrayList<>();
            ChatEvents.Observer first=(e,v)->a.add(e+":"+v), second=(e,v)->b.add(e+":"+v);
            events.subscribe(first);events.subscribe(second);events.subscribe(first);events.publish("chat-progress","started");
            check(a.size()==1&&a.equals(b),"observer notification and uniqueness");
            events.unsubscribe(second);ChatStream stream=new ChatStream(events);stream.delta("hel");stream.delta("lo");stream.flush();
            check(a.get(a.size()-1).equals("chat-delta:hello"),"stream chunk accumulation");
            check(b.size()==1,"observer unsubscribe");
            stream.delta("working");stream.summary("Public ");stream.summary("summary");stream.flushSummary();
            check(a.get(a.size()-2).equals("chat-delta:working")&&a.get(a.size()-1).equals("chat-progress:Model summary: Public summary"),"stream/summary ordering");
            int n=a.size();stream.flush();stream.flushSummary();check(a.size()==n,"no duplicate events on empty flush");
            events.publish("chat-answer","done");check(a.get(a.size()-1).equals("chat-answer:done"),"completion notification");
            System.out.println(checks+" project access, terminal and observer checks passed");
        }finally{try(java.util.stream.Stream<Path> paths=Files.walk(base)){for(Path p:paths.sorted(Comparator.reverseOrder()).toArray(Path[]::new))Files.deleteIfExists(p);}}
    }
}
