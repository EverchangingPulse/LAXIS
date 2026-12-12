package org.nativelisp.studio;

import java.io.*;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.*;

public final class PersistentShellTest {
    private static int checks;
    private static void check(boolean value,String name){if(!value)throw new AssertionError(name);checks++;System.out.println("PASS "+name);}
    private static void ok(String result,String name){check(result.endsWith("[exit 0]"),name+" / "+result.substring(result.lastIndexOf('\n')+1));}
    public static void main(String[] args)throws Exception {
        Path base=Files.createTempDirectory("native-lisp-persistent-test");String sh=Files.exists(Paths.get("/system/bin/sh"))?"/system/bin/sh":"/bin/sh";
        Path root=Files.createDirectories(base.resolve("projects/Demo"));Path other=Files.createDirectories(base.resolve("projects/Other"));Path downloads=Files.createDirectories(base.resolve("Download"));
        ExecutorService worker=Executors.newSingleThreadExecutor();
        try(TerminalSessions sessions=new TerminalSessions(base.toFile(),sh)){
            Path mockCli=base.resolve("mock CLI");
            Files.writeString(mockCli,"#!"+sh+"\nprintf '<%s>\\n' \"$@\"\n");
            check(mockCli.toFile().setExecutable(true,true),"enable mock CLI transport");
            Path linked=base.resolve("packaged Studio.lxs");
            Map<String,String> cliEnv=Map.of("NATIVE_LISP_WORKSPACE",base.toString(),
                "NATIVE_LISP_IDE_SOURCE",linked.toString());
            try(PersistentShell cli=new PersistentShell(sh,root,mockCli,cliEnv)){
                String smoke=cli.execute("lbuild check-ide",3);
                check(smoke.contains("\n<ide-check>\n<"+base+">\n<"+linked+">\n")&&
                    smoke.endsWith("[exit 0]"),"Terminal smoke check defaults to packaged Studio");
                smoke=cli.execute("lbuild check-ide 'custom Studio.lxs'",3);
                check(smoke.contains("\n<ide-check>\n<"+base+">\n<custom Studio.lxs>\n")&&
                    smoke.endsWith("[exit 0]"),"Terminal preserves explicit source as one CLI argument");
            }
            String result=sessions.execute("Demo","pwd",3);check(result.contains("\n"+root+"\n"),"initial directory");
            ok(sessions.execute("Demo","cd ..",3),"cd parent");
            check(sessions.execute("Demo","pwd",3).contains("\n"+root.getParent()+"\n"),"cwd persists across separate calls");
            ok(sessions.execute("Demo","export NL_TEST='α β'; test_function() { printf '%s' \"$NL_TEST\"; }",3),"define variable and function");
            check(sessions.execute("Demo","test_function",3).contains("\nα β\n[exit 0]"),"function and Unicode variable persist");
            check(sessions.execute("Demo","sh -c 'printf %s \"$NL_TEST\"'",3).contains("\nα β\n[exit 0]"),"exported environment inherited");
            check(sessions.execute("Demo","false",3).endsWith("[exit 1]"),"nonzero command preserves session");
            check(sessions.execute("Demo","printf '%s' \"$NL_TEST\"",3).contains("\nα β\n"),"state after failure");
            check(sessions.execute("Demo","printf 'a\\036b\\037c'",3).contains("a\036b\037c"),"unrelated framing bytes preserved");
            check(sessions.execute("Demo","printf 'one'; printf 'two' >&2",3).contains("\nonetwo\n"),"merged output without newline");
            check(sessions.execute("Demo","head -c 50000 /dev/zero | tr '\\000' x",3).contains("[output capped]"),"bounded output and frame drain");
            ok(sessions.execute("Demo","true",3),"session survives capped output");
            check(sessions.history("Demo")[0].equals("true"),"history newest first");
            check(sessions.display("Demo").contains("Shell 1"),"session display");
            check(sessions.manage("Demo","new").contains("Shell 2"),"new independent session");
            check(sessions.execute("Demo","pwd; printf '<%s>' \"$NL_TEST\"",3).contains("\n"+root+"\n<>"),"new session starts clean");
            check(sessions.manage("Demo","next").contains("Shell 1"),"switch back");
            check(sessions.execute("Demo","test_function",3).contains("\nα β\n"),"original session retained");
            CountDownLatch gitStageStarted=new CountDownLatch(1), releaseGitStage=new CountDownLatch(1);
            List<String> gitStages=new CopyOnWriteArrayList<>();
            String gitCommand="laxis_git_step 'Checking local repository'; printf 'LAXIS-REPO:%s\\n' \"$PWD\"; laxis_git_step 'Reading status'; printf 'actual error\\n' >&2; false";
            Future<String> traced=worker.submit(()->sessions.executeGit("Demo",gitCommand,5,131072,stage->{
                gitStages.add(stage);
                if(gitStages.size()==1){gitStageStarted.countDown();try{releaseGitStage.await(3,TimeUnit.SECONDS);}catch(InterruptedException e){Thread.currentThread().interrupt();}}
            }));
            try{
                check(gitStageStarted.await(3,TimeUnit.SECONDS)&&!traced.isDone(),"Git stages arrive before the operation finishes");
            }finally{releaseGitStage.countDown();}
            result=traced.get(3,TimeUnit.SECONDS);
            check(gitStages.equals(List.of("Checking local repository","Reading status")),"Git stages arrive in order");
            check(result.equals("$ "+gitCommand+"\nLAXIS-REPO:"+root.getParent()+"\nactual error\n\n[exit 1]"),"Git progress leaves parser output, stderr and nonzero status intact");
            ok(sessions.execute("Demo","! command -v laxis_git_step",3),"Git progress does not leak into the interactive shell");
            List<String> cappedGitStages=new CopyOnWriteArrayList<>();
            result=sessions.executeGit("Demo","printf '1234567890'; laxis_git_step 'Still working'; true",3,5,cappedGitStages::add);
            check(result.endsWith("[output capped]\n[exit 0]")&&cappedGitStages.equals(List.of("Still working")),"Git progress still arrives after normal output is capped");
            if(new ProcessBuilder(sh,"-c","command -v git >/dev/null").start().waitFor()==0){
                Path fixture=Files.createDirectory(base.resolve("offline-git"));
                check(new ProcessBuilder("git","init","-q",fixture.toString()).start().waitFor()==0,"initialize disposable Git fixture");
                Files.writeString(fixture.resolve("untracked.txt"),"fixture");
                List<String> actualStages=new CopyOnWriteArrayList<>();
                String offline="git --version >/dev/null && found=$(git -C \"$NATIVE_LISP_WORKSPACE/offline-git\" rev-parse --show-toplevel 2>/dev/null) && find \"$found\" -name .git -print -prune && git -C \"$found\" -c color.ui=false status --short";
                result=sessions.executeGit("Demo",offline,5,131072,actualStages::add);
                ok(result,"real offline Git commands complete");
                check(result.contains("\n?? untracked.txt\n"),"real offline Git status output");
                check(actualStages.equals(List.of("Checking the installed Git executable","Resolving or validating the local repository","Scanning local storage for repositories","Reading tracked and untracked changes")),"real Git stages remain visible through shell redirections");
                Path nested=Files.createDirectories(base.resolve("a/b/c/deep-checkout"));
                Files.createDirectory(nested.resolve(".git"));
                List<String> scan=new CopyOnWriteArrayList<>();
                String auto="find \"$NATIVE_LISP_WORKSPACE\" /storage/emulated/0/Download /storage/emulated/0/Documents -maxdepth 7 -name .git -print -prune 2>/dev/null";
                result=sessions.executeGit("Demo",auto,5,131072,scan::add);
                ok(result,"automatic discovery is bounded to the app workspace");
                check(scan.equals(List.of("Checking workspace only; use Repo to browse shared storage")),"automatic discovery skips shared storage");
                check(result.contains(fixture.resolve(".git").toString())&&!result.contains(nested.resolve(".git").toString()),"automatic discovery finds shallow checkouts without walking deep trees");
                result=sessions.executeGit("Demo","find \"$NATIVE_LISP_WORKSPACE\" -maxdepth 7 -name .git -print -prune",5,131072,stage->{});
                check(result.contains(nested.resolve(".git").toString()),"explicit repository search can still find a deeper checkout");
            }
            check(sessions.execute("Other","pwd; printf '<%s>' \"$NL_TEST\"",3).contains("\n"+other+"\n<>"),"project sessions isolated by selection");
            FilesystemDiagnostic local=new FilesystemDiagnostic(downloads);result=sessions.execute("Demo",local.command(),10);local.verify(result);check(Files.notExists(local.directory),"persistent terminal lifecycle 11/11");
            FilesystemDiagnostic remote=new FilesystemDiagnostic(downloads);FilesystemDiagnostic.validateCall(remote.command(),"run_terminal",remote.command(),1);result=sessions.execute("Demo",remote.command(),10);remote.verify(result);check(Files.notExists(remote.directory),"persistent assistant executor lifecycle 11/11 (offline)");
            check(sessions.execute("Demo","test_function",3).contains("\nα β\n"),"diagnostics do not change state");
            CountDownLatch commandVisible=new CountDownLatch(1);
            Future<String> running=worker.submit(()->sessions.execute("Demo","printf 'tab-switch-active\n'; sleep 4",10,
                partial->{if(partial.contains("tab-switch-active"))commandVisible.countDown();}));
            check(commandVisible.await(3,TimeUnit.SECONDS),"terminal command is still streaming");
            check(sessions.manage("Demo","display").contains("tab-switch-active")&&!running.isDone(),
                "reopening the Terminal reads the live transcript without interrupting the shell");
            try{sessions.execute("Demo","pwd",1);throw new AssertionError("concurrent call allowed");}catch(IOException expected){check(expected.getMessage().contains("busy"),"simultaneous calls rejected");}
            sessions.manage("Demo","stop");check(running.get(2,TimeUnit.SECONDS).contains("interrupted"),"stop interrupts waiting command");
            check(sessions.execute("Demo","pwd",3).contains("\n"+root+"\n"),"stop resets directory");
            Object assistantOwner=new Object();
            java.util.concurrent.atomic.AtomicBoolean cancelled=new java.util.concurrent.atomic.AtomicBoolean(false);
            CountDownLatch commandStarted=new CountDownLatch(1);
            Future<String> owned=worker.submit(()->sessions.executeOwned("Demo","printf 'started\\n'; sleep 10",15,PersistentShell.DEFAULT_CAPTURE_LIMIT,partial->commandStarted.countDown(),assistantOwner,cancelled::get));
            check(commandStarted.await(3,TimeUnit.SECONDS),"assistant-owned command started");
            sessions.cancelOwner(new Object());check(!owned.isDone(),"unrelated cancellation leaves command running");
            cancelled.set(true);sessions.cancelOwner(assistantOwner);
            check(owned.get(3,TimeUnit.SECONDS).contains("interrupted"),"assistant cancellation interrupts only its command");
            try{sessions.executeOwned("Demo","touch never-created",3,PersistentShell.DEFAULT_CAPTURE_LIMIT,null,assistantOwner,cancelled::get);throw new AssertionError("cancelled command started");}catch(IOException expected){check(Files.notExists(root.resolve("never-created")),"pre-cancelled command has no side effects");}
            ok(sessions.execute("Demo","true",3),"user terminal remains usable after assistant cancellation");
            check(sessions.execute("Demo","sleep 3",1).contains("timeout"),"timeout resets shell");
            ok(sessions.execute("Demo","true",3),"after timeout shell usable");
            check(sessions.execute("Demo","exit 7",3).contains("session reset"),"explicit exit detected");
            ok(sessions.execute("Demo","true",3),"after exit shell usable");
            check(sessions.manage("Demo","reset").contains("shell reset"),"explicit reset");
            check(sessions.manage("Demo","clear").endsWith("persistent shell\n"),"clear transcript");
            check(sessions.manage("Demo","close").contains("Shell 2"),"close selected session");
            if(args.length>0){try(TerminalSessions cli=new TerminalSessions(base.toFile(),sh,Paths.get(args[0]).toAbsolutePath())){
                Files.write(root.resolve("script test.lisp"),"(print (+ 19 23))".getBytes(java.nio.charset.StandardCharsets.UTF_8));
                check(cli.execute("Demo","lisp run 'script test.lisp'",5).contains("\n42\n"),"bundled Lisp command runs source with spaces in filename");
                check(cli.execute("Demo","lisp eval '(* 6 7)'",5).contains("\n42\n"),"bundled Lisp expression execution");
                check(cli.execute("Demo","lisp run nonexistent.lisp",5).endsWith("[exit 1]"),"Lisp error propagates exit status");
                cli.manage("Demo","reset");check(cli.execute("Demo","lisp eval '(+ 20 22)'",5).contains("\n42\n"),"Lisp command survives reset");
            }}
            System.out.println(checks+" persistent terminal checks passed");
        }finally{worker.shutdownNow();try(java.util.stream.Stream<Path> paths=Files.walk(base)){for(Path p:paths.sorted(Comparator.reverseOrder()).toArray(Path[]::new))Files.deleteIfExists(p);}}
    }
}
