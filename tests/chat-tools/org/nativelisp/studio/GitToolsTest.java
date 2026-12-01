package org.nativelisp.studio;

import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.io.*;

public final class GitToolsTest {
    private static int checks;
    private static void check(boolean value,String label){if(!value)throw new AssertionError(label);checks++;System.out.println("PASS "+label);}
    private static void contains(String text,String value,String label){check(text.contains(value),label+" ("+value+")");}
    private static String git(GitRuntime runtime,Path root,String form)throws Exception {String result=runtime.execute(root,form);if(!result.endsWith("[exit 0]"))throw new AssertionError(form+"\n"+result);return result;}
    private static void reject(GitRuntime runtime,Path root,String form)throws Exception {try{runtime.execute(root,form);throw new AssertionError("Accepted: "+form);}catch(IOException expected){check(true,"reject "+form);}}
    public static void main(String[] args)throws Exception {
        Path work=Files.createTempDirectory("native-lisp-git-test-"),root=work.resolve("projects/Demo");Files.createDirectories(root);
        try{
            contains(EditDiff.between("a.lisp","a\nb\nc\n","a\nx\nc\ny\n"),"+2 added | -1 removed","diff counts");
            String diff=EditDiff.between("a.lisp","a\nb\nc\n","a\nx\nc\ny\n");contains(diff,"- 2 | b","old line number");contains(diff,"+ 2 | x","new line number");contains(diff,"+ 4 | y","appended line number");
            contains(EditDiff.between("a","","one\ntwo\n"),"+2 added | -0 removed","new file diff");contains(EditDiff.between("a","one\n",""),"+0 added | -1 removed","deleted file diff");contains(EditDiff.between("a","same\n","same\n"),"+0 added | -0 removed","unchanged file");contains(EditDiff.between("a","one","one\n"),"+1 added | -1 removed","final newline change");
            DevelopmentTools files=new DevelopmentTools(new ProjectTools(work.toFile(),"Demo"));String created=files.write("main.lisp","NEW","(print 41)\n");contains(created,"+1 added | -0 removed","write tool reports diff");String read=files.read("main.lisp",1,20);String hash=read.split("SHA256: ")[1].split("\n")[0];String changed=files.replace("main.lisp",hash,"41","42");contains(changed,"+1 added | -1 removed","replace tool reports diff");contains(changed,"+ 1 | (print 42)","actual edited source");
            if(args.length!=3)throw new AssertionError("Expected Git, Lisp, library paths");
            GitRuntime runtime=new GitRuntime(Paths.get(args[0]),null,null,Paths.get(args[1]),Paths.get(args[2]));
            check(runtime.compile(root,"(commit 'message \"Initial commit\")").equals(Arrays.asList("commit","-m","Initial commit")),"semantic commit arguments");
            check(runtime.compile(root,"(commit 'message 'Fix)").equals(Arrays.asList("commit","-m","Fix")),"quoted single-token message");
            check(runtime.compile(root,"(add 'main.lisp \"with spaces.lisp\")").equals(Arrays.asList("add","main.lisp","with spaces.lisp")),"quoted path and string path");
            check(runtime.compile(root,"(log 'oneline 'limit 1)").equals(Arrays.asList("log","-n","1","--oneline")),"semantic log limit");
            check(runtime.compile(root,"(log 'limit 2 'detailed)").equals(Arrays.asList("log","-n","2")),"order-independent log modes");
            check(runtime.compile(root,"(pull 'origin 'main)").equals(Arrays.asList("pull","--ff-only","origin","main")),"fast-forward-only pull translation");
            reject(runtime,root,"(git status)");reject(runtime,root,"(commit -m \"old syntax\")");reject(runtime,root,"(diff '--cached)");reject(runtime,root,"(add main.lisp)");reject(runtime,root,"(add '-A)");reject(runtime,root,"(log 'limit 0)");reject(runtime,root,"(log 'limit 1 'limit 2)");reject(runtime,root,"(status 'short 'long)");
            check(ProjectTools.gitRoot(work.toFile(),"","",null).equals(work.toRealPath()),"legacy workspace target is available");
            check(ProjectTools.gitRoot(work.toFile(),"","projects/Demo",null).equals(root.toRealPath()),"explicit named repository from legacy workspace");
            check(ProjectTools.gitRoot(work.toFile(),"Demo",".",null).equals(root.toRealPath()),"explicit current project");
            Path shared=Files.createTempDirectory("laxis-shared-test-");
            try{
                check(ProjectTools.gitRoot(work.toFile(),"",shared.toString(),shared).equals(shared.toRealPath()),"authorized external target");
                try{ProjectTools.gitRoot(work.toFile(),"",shared.toString(),null);throw new AssertionError("Unauthorized external directory accepted");}catch(IOException expected){check(true,"external target requires permission");}
            }finally{Files.deleteIfExists(shared);}
            contains(git(runtime,work,"(version)"),"git version","version succeeds without named project or repository");
            contains(git(runtime,work,"(auth-status)"),"not connected","diagnostics succeed without repository");
            contains(git(runtime,work,"(repositories)"),"No repository found","empty repository discovery");
            check(runtime.compile(root,"(clone \"https://github.com/example/example.git\" \"NewRepo\")").equals(Arrays.asList("clone","--no-recurse-submodules","--template=","--","https://github.com/example/example.git","NewRepo")),"semantic GitHub clone translation");
            reject(runtime,root,"(clone \"https://example.com/a/b\" \"NewRepo\")");
            reject(runtime,root,"(clone \"https://github.com/a/b.git\" \"../escape\")");
            contains(git(runtime,root,"(version)"),"git version","actual Git version");
            git(runtime,root,"(init)");check(Files.isDirectory(root.resolve(".git")),"real repository created");
            contains(git(runtime,work,"(repositories)"),root.toString(),"discover named repository without selecting project");
            contains(git(runtime,work,"(auth-status)"),"Repository: not found","diagnostics report exact target");
            contains(git(runtime,ProjectTools.gitRoot(work.toFile(),"","projects/Demo",null),"(status)"),"?? main.lisp","legacy chat targets explicit repository");
            git(runtime,root,"(config 'author-name \"Native Lisp Test\")");git(runtime,root,"(config 'author-email \"test@example.invalid\")");
            contains(git(runtime,root,"(status)"),"?? main.lisp","untracked status");git(runtime,root,"(add 'main.lisp)");contains(git(runtime,root,"(diff 'staged)"),"+(print 42)","staged diff");
            String message="literal ; touch SHOULD_NOT_EXIST";git(runtime,root,"(commit 'message \""+message+"\")");contains(git(runtime,root,"(log)"),message,"literal commit message");contains(git(runtime,root,"(log 'limit 1 'detailed)"),message,"detailed log execution");contains(git(runtime,root,"(status 'long)"),"nothing to commit","long status execution");check(!Files.exists(root.resolve("SHOULD_NOT_EXIST")),"no shell interpolation");
            git(runtime,root,"(switch 'create 'feature)");contains(git(runtime,root,"(branch)"),"* feature","branch selection");
            Files.write(root.resolve("main.lisp"),"(print 43)\n".getBytes(StandardCharsets.UTF_8));String actual=git(runtime,root,"(diff)");contains(actual,"-(print 42)","Git removed line");contains(actual,"+(print 43)","Git added line");
            git(runtime,root,"(remote 'add 'origin \"https://github.com/example/example.git\")");contains(git(runtime,root,"(remote 'verbose)"),"https://github.com/example/example.git","GitHub remote configured (offline)");
            reject(runtime,root,"(push '--force)");reject(runtime,root,"(remote 'add 'origin \"https://example.com/a/b\")");reject(runtime,root,"(add '../outside)");reject(runtime,root,"(reset 'hard)");reject(runtime,root,"(status (print 1))");reject(runtime,root,"(status) (status)");
            try(PersistentShell shell=new PersistentShell(System.getenv("PREFIX")==null?"/bin/sh":System.getenv("PREFIX")+"/bin/sh",root,Paths.get(args[1]),runtime.shellEnvironment())){contains(shell.execute("git status --short",5)," M main.lisp","actual Git in persistent shell");contains(shell.execute("git log -1 --oneline",5),message,"shell sees same repository");contains(shell.execute("gitl \"(status 'short)\"",5)," M main.lisp","Lisp Git form launches actual Git from shell");ProjectSnapshot before=ProjectSnapshot.capture(new ProjectTools(work.toFile(),"Demo"));shell.execute("printf '(print 44)\\n' > main.lisp; printf 'hello\\n' > new.txt",5);List<String> diffs=before.differences(ProjectSnapshot.capture(new ProjectTools(work.toFile(),"Demo")));contains(diffs.toString(),"+ 1 | (print 44)","shell source edit observed");contains(diffs.toString(),"+ 1 | hello","shell new file observed");contains(shell.execute("gitl \"(add 'main.lisp)\"",5),"[exit 0]","semantic staging from shell");contains(shell.execute("gitl \"(commit 'message \\\"Second commit\\\" )\"",5),"[exit 0]","semantic commit from shell");contains(git(runtime,root,"(log 'limit 1)"),"Second commit","dedicated executor sees shell commit");contains(shell.execute("gitl \"(status --short)\"",5),"[exit 1]","shell rejects raw Git flags");}
            check(GitRuntime.githubApiAllowed("GET","/repos/owner/repo/pulls?per_page=20&page=1&state=open"),"GitHub list route accepted");
            check(GitRuntime.githubApiAllowed("PUT","/repos/owner/repo/pulls/4/merge"),"GitHub merge route accepted");
            check(GitRuntime.githubApiAllowed("POST","/repos/owner/repo/actions/runs/42/cancel"),"GitHub cancel route accepted");
            check(!GitRuntime.githubApiAllowed("GET","https://evil.invalid/repos/owner/repo/pulls"),"External host rejected");
            check(!GitRuntime.githubApiAllowed("GET","/repos/owner/../pulls"),"Traversal rejected");
            check(!GitRuntime.githubApiAllowed("POST","/repos/owner/repo/contents/file"),"Unrelated mutation rejected");
            check(!GitRuntime.githubApiAllowed("PUT","/repos/owner/repo/pulls/4/merge?x=y"),"Mutation query rejected");
            try{runtime.githubRequest("POST","/repos/owner/repo/pulls","{}");throw new AssertionError("Anonymous mutation accepted");}
            catch(IOException expected){check(expected.getMessage().contains("token"),"Anonymous mutation rejected before network");}
            runtime.connect("github_pat_testing_only_123456789");check(runtime.connected(),"session token accepted locally (not authenticated)");contains(git(runtime,root,"(auth-status)"),"loaded for this session","token status is reported without exposing token");check(!git(runtime,root,"(auth-status)").contains("testing_only"),"token redacted from diagnostics");check(!runtime.shellEnvironment().toString().contains("testing_only"),"token excluded from shell environment");runtime.disconnect();check(!runtime.connected(),"session token removed");
            System.out.println(checks+" Git and diff checks passed (local Git; no live GitHub)");
        }finally{try(java.util.stream.Stream<Path> paths=Files.walk(work)){paths.sorted(Comparator.reverseOrder()).forEach(p->{try{Files.deleteIfExists(p);}catch(IOException ignored){}});}}
    }
}
