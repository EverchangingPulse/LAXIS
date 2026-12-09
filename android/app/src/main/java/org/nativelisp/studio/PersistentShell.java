package org.nativelisp.studio;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.locks.ReentrantLock;

final class PersistentShell implements AutoCloseable {
    static final int DEFAULT_CAPTURE_LIMIT=32768;
    private static final int MAX_CAPTURE_LIMIT=921600;
    private final String executable;
    private final Path root;
    private final Path nativeCli;
    private final Map<String,String> gitEnvironment;
    private final int timeoutLimit;
    private final ReentrantLock commandLock=new ReentrantLock();
    private final Object lifecycle=new Object();
    private Process process;
    private BufferedInputStream output;
    private boolean closed;
    private FutureTask<Integer> activeTask;
    private long generation;
    PersistentShell(String executable,Path root){this(executable,root,null);}
    PersistentShell(String executable,Path root,Path nativeCli){this(executable,root,nativeCli,Collections.emptyMap());}
    PersistentShell(String executable,Path root,Path nativeCli,Map<String,String> gitEnvironment){this(executable,root,nativeCli,gitEnvironment,120);}
    static PersistentShell studioUpgrade(String executable,Path root,Path nativeCli,Map<String,String> gitEnvironment){
        return new PersistentShell(executable,root,nativeCli,gitEnvironment,1800);
    }
    private PersistentShell(String executable,Path root,Path nativeCli,Map<String,String> gitEnvironment,int timeoutLimit){this.executable=executable;this.root=root;this.nativeCli=nativeCli;this.gitEnvironment=new HashMap<>(gitEnvironment);this.timeoutLimit=timeoutLimit;}
    boolean busy(){return commandLock.isLocked();}
    private void start()throws IOException {
        if(closed)throw new IOException("Session closed");
        if(process!=null&&process.isAlive())return;
        ProcessBuilder builder=new ProcessBuilder(executable).directory(root.toFile()).redirectErrorStream(true);
        Map<String,String> env=builder.environment();env.keySet().removeIf(k->{String u=k.toUpperCase(Locale.ROOT);return u.contains("TOKEN")||u.contains("API_KEY")||u.contains("SECRET")||u.contains("PASSWORD");});
        env.put("PWD",root.toString());env.put("HOME",root.toString());env.remove("ENV");env.remove("BASH_ENV");
        if(nativeCli!=null){env.put("NATIVE_LISP_CLI",nativeCli.toString());String libs=nativeCli.getParent().toString();String inherited=env.get("LD_LIBRARY_PATH");env.put("LD_LIBRARY_PATH",libs+(inherited==null||inherited.isEmpty()?"":":"+inherited));}
        env.putAll(gitEnvironment);process=builder.start();output=new BufferedInputStream(process.getInputStream());generation++;
        if(gitEnvironment.containsKey("NATIVE_GIT")){process.getOutputStream().write("git() { \"$NATIVE_GIT\" --no-pager \"$@\"; }\ngitl() { \"$NATIVE_LISP_CLI\" git-run \"$NATIVE_GIT_LIBRARY\" \"$@\"; }\n".getBytes(StandardCharsets.UTF_8));process.getOutputStream().flush();}
        if(nativeCli!=null){process.getOutputStream().write("lisp() { \"$NATIVE_LISP_CLI\" \"$@\"; }\nlbuild() { if [ \"$#\" -eq 0 ] || [ \"$1\" = help ]; then printf '%s\\n' 'lbuild build|rebuild|clean|build-file|test|test-file|run|run-mixed|log [target] [Debug|Release]' 'lbuild expand|origins|ir SOURCE [SOURCE ...]' 'lbuild emit-ir IR_FILE' 'lbuild check-ide [source]' 'lbuild image SOURCE DESTINATION' 'lbuild apk SUFFIX [entry] [Debug|Release]'; return 0; fi; case \"$1\" in expand) shift; \"$NATIVE_LISP_CLI\" expand-macros \"$@\";; origins) shift; \"$NATIVE_LISP_CLI\" expand-origins \"$@\";; ir) shift; \"$NATIVE_LISP_CLI\" native-ir \"$@\";; emit-ir) \"$NATIVE_LISP_CLI\" emit-native-ir \"$2\";; check-ide) candidate=\"$NATIVE_LISP_WORKSPACE/ide/studio.lisp\"; [ ! -f \"$NATIVE_LISP_WORKSPACE/ide/studio-v22.lisp\" ] || candidate=\"$NATIVE_LISP_WORKSPACE/ide/studio-v22.lisp\"; for version in 22.1 22.2 23; do [ ! -f \"$NATIVE_LISP_WORKSPACE/ide/studio-v$version.lisp\" ] || candidate=\"$NATIVE_LISP_WORKSPACE/ide/studio-v$version.lisp\"; done; \"$NATIVE_LISP_CLI\" ide-check \"$NATIVE_LISP_WORKSPACE\" \"${2:-$candidate}\";; image) \"$NATIVE_LISP_CLI\" compile-library \"$2\" \"$3\";; apk) \"$NATIVE_LISP_CLI\" call-task \"$NATIVE_LISP_BUILD_LIBRARY\" kit-apk \"$NATIVE_LISP_BUILD_PORT\" \"$NATIVE_LISP_BUILD_AUTH\" \"$NATIVE_LISP_PROJECT\" \"${2:-}\" \"${3:-}\" \"${4:-Debug}\";; *) \"$NATIVE_LISP_CLI\" ide-task \"$NATIVE_LISP_WORKSPACE\" \"$NATIVE_LISP_IDE_SOURCE\" \"$NATIVE_LISP_PROJECT\" \"$1\" \"${2:-}\" \"${3:-Debug}\";; esac; }\n".getBytes(StandardCharsets.UTF_8));process.getOutputStream().flush();}
    }
    private static String quote(String s){return "'"+s.replace("'","'\\''")+"'";}
    private static String gitProgressScript(String nonce){
        return "laxis_git_step() { command printf '\\036%s:P%s\\037' "
            +quote(nonce)+" \"$1\" >&3; }; "
            +"laxis_git_phase() { while [ \"$#\" -gt 0 ]; do case \"$1\" in "
            +"-C|-c|--git-dir|--work-tree) [ \"$#\" -gt 1 ] || return; shift;; "
            +"--version|version) laxis_git_step 'Checking the installed Git executable'; return;; "
            +"rev-parse) laxis_git_step 'Resolving or validating the local repository'; return;; "
            +"status) laxis_git_step 'Reading tracked and untracked changes'; return;; "
            +"diff|diff-tree|diff-index) laxis_git_step 'Computing the local diff'; return;; "
            +"log|reflog|for-each-ref|show-ref) laxis_git_step 'Reading Git history or references'; return;; "
            +"fetch|pull|push|ls-remote|clone) laxis_git_step 'Running a Git request that may contact the remote'; return;; "
            +"-*) ;; *) laxis_git_step 'Running the requested Git command'; return;; esac; shift; done; }; "
            +"git() { laxis_git_phase \"$@\"; if [ -n \"${NATIVE_GIT:-}\" ]; then \"$NATIVE_GIT\" --no-pager \"$@\"; else command git \"$@\"; fi; }; "
            +"find() { if [ \"$#\" -eq 9 ] && [ \"$1\" = \"${NATIVE_LISP_WORKSPACE:-}\" ] "
            +"&& [ \"$2\" = /storage/emulated/0/Download ] && [ \"$3\" = /storage/emulated/0/Documents ] "
            +"&& [ \"$4\" = -maxdepth ] && [ \"$5\" = 7 ] && [ \"$6\" = -name ] && [ \"$7\" = .git ] "
            +"&& [ \"$8\" = -print ] && [ \"$9\" = -prune ]; then "
            +"laxis_git_step 'Checking workspace only; use Repo to browse shared storage'; "
            +"command find \"$1\" -maxdepth 3 -name .git -print -prune; "
            +"else laxis_git_step 'Scanning local storage for repositories'; command find \"$@\"; fi; }; ";
    }
    private static final class Capture {
        final ByteArrayOutputStream data=new ByteArrayOutputStream();boolean capped;final java.util.function.Consumer<String> observer;long last=0;
        final int limit;
        Capture(int limit,java.util.function.Consumer<String> observer){this.limit=limit;this.observer=observer;}
        void add(int b){String snapshot=null;synchronized(this){if(data.size()<limit)data.write(b);else capped=true;if(observer!=null&&b=='\n'&&System.nanoTime()-last>=200_000_000L){last=System.nanoTime();snapshot=text();}}if(snapshot!=null)try{observer.accept(snapshot);}catch(RuntimeException ignored){}}
        synchronized String text(){return new String(data.toByteArray(),StandardCharsets.UTF_8)+(capped?"\n[output capped]":"");}
    }
    private static int frame(InputStream in,String nonce,Capture capture,java.util.function.Consumer<String> progress)throws IOException {
        byte[] prefix=("\036"+nonce+":").getBytes(StandardCharsets.US_ASCII);int matched=0;
        for(int b;(b=in.read())!=-1;){
            if(b==(prefix[matched]&255)){
                if(++matched==prefix.length){
                    int c=in.read();
                    if(c=='P'&&progress!=null){
                        StringBuilder stage=new StringBuilder();
                        while((c=in.read())!=31){
                            if(c<32||c>126||stage.length()>=120)throw new IOException("Invalid shell progress frame");
                            stage.append((char)c);
                        }
                        progress.accept(stage.toString());matched=0;continue;
                    }
                    StringBuilder status=new StringBuilder();
                    for(;c!=-1;c=in.read()){
                        if(c==31){try{return Integer.parseInt(status.toString());}catch(NumberFormatException e){throw new IOException("Invalid shell status");}}
                        if(c<'0'||c>'9'||status.length()>=3)throw new IOException("Invalid shell frame");
                        status.append((char)c);
                    }
                    throw new EOFException("Shell ended during status frame");
                }
                continue;
            }
            for(int i=0;i<matched;i++)capture.add(prefix[i]&255);matched=0;
            if(b==(prefix[0]&255))matched=1;else capture.add(b);
        }
        for(int i=0;i<matched;i++)capture.add(prefix[i]&255);
        throw new EOFException("Shell exited before completing command");
    }
    String execute(String command,int seconds)throws Exception {return execute(command,seconds,null);}
    String execute(String command,int seconds,java.util.function.Consumer<String> observer)throws Exception {
        return execute(command,seconds,DEFAULT_CAPTURE_LIMIT,observer);
    }
    String execute(String command,int seconds,int captureLimit,java.util.function.Consumer<String> observer)throws Exception {
        return execute(command,seconds,captureLimit,observer,()->false);
    }
    String execute(String command,int seconds,int captureLimit,java.util.function.Consumer<String> observer,java.util.function.BooleanSupplier cancelled)throws Exception {
        return execute(command,seconds,captureLimit,observer,cancelled,null);
    }
    String execute(String command,int seconds,int captureLimit,java.util.function.Consumer<String> observer,
                   java.util.function.BooleanSupplier cancelled,java.util.function.Consumer<String> progress)throws Exception {
        if(captureLimit<1||captureLimit>MAX_CAPTURE_LIMIT)throw new IOException("Invalid shell capture limit");
        if(command.trim().isEmpty()||command.length()>(captureLimit>DEFAULT_CAPTURE_LIMIT?262144:8192)||command.indexOf('\0')>=0||seconds<1||seconds>timeoutLimit)throw new IOException("Invalid command or timeout");
        if(!commandLock.tryLock())throw new IOException("Session busy; wait for its current command");
        Capture capture=new Capture(captureLimit,observer);Process current=null;long id=0;FutureTask<Integer> task=null;
        try {
            synchronized(lifecycle){if(cancelled.getAsBoolean())return transcript(command,capture,"cancelled before execution");start();current=process;id=generation;final InputStream stream=output;final String nonce=UUID.randomUUID().toString();
                task=new FutureTask<>(()->frame(stream,nonce,capture,progress));activeTask=task;Thread reader=new Thread(task,"studio-persistent-shell-reader");reader.setDaemon(true);reader.start();
                String script="eval "+quote(command)+" </dev/null\ncommand printf '\\036%s:%s\\037' "+quote(nonce)+" \"$?\"\n";
                if(progress!=null)script="("+gitProgressScript(nonce)+"eval "+quote(command)+" </dev/null) 3>&2\ncommand printf '\\036%s:%s\\037' "+quote(nonce)+" \"$?\"\n";
                current.getOutputStream().write(script.getBytes(StandardCharsets.UTF_8));current.getOutputStream().flush();}
            try{int status=task.get(seconds,TimeUnit.SECONDS);synchronized(lifecycle){if(id!=generation)return transcript(command,capture,"interrupted; session reset");}return transcript(command,capture,"exit "+status);}
            catch(CancellationException e){return transcript(command,capture,"interrupted; session reset");}
            catch(TimeoutException e){resetIf(id);return transcript(command,capture,"timeout; shell reset");}
            catch(ExecutionException e){synchronized(lifecycle){if(id!=generation)return transcript(command,capture,"interrupted; session reset");}String status=current.isAlive()?"shell protocol ended":"shell exited "+current.exitValue();resetIf(id);return transcript(command,capture,status+"; session reset");}
        }catch(InterruptedException e){resetIf(id);Thread.currentThread().interrupt();throw e;}
        catch(IOException e){resetIf(id);throw e;}
        finally{if(task!=null&&!task.isDone())task.cancel(true);synchronized(lifecycle){if(activeTask==task)activeTask=null;}commandLock.unlock();}
    }
    private static String transcript(String command,Capture data,String status){return "$ "+command+"\n"+data.text()+"\n["+status+"]";}
    private void resetIf(long id){synchronized(lifecycle){if(id==generation)resetLocked();}}
    private void resetLocked(){generation++;if(activeTask!=null)activeTask.cancel(true);Process old=process;process=null;output=null;if(old!=null){old.destroyForcibly();Thread cleanup=new Thread(()->{try{old.getOutputStream().close();}catch(IOException ignored){}try{old.getInputStream().close();}catch(IOException ignored){}},"studio-shell-cleanup");cleanup.setDaemon(true);cleanup.start();}}
    void reset(){synchronized(lifecycle){resetLocked();}}
    @Override public void close(){synchronized(lifecycle){closed=true;resetLocked();}}
}
