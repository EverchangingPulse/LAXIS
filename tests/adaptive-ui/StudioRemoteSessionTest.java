package org.nativelisp.studio;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.nio.file.attribute.PosixFilePermissions;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;
import java.util.List;
import java.util.concurrent.TimeUnit;
import java.util.stream.Stream;

final class StudioRemoteSessionTest {
    private static final String ID="laxis-0123456789abcdef0123456789abcdef";
    private static final String OTHER="laxis-fedcba9876543210fedcba9876543210";
    private static final String HEADER="LAXIS-REMOTE/1";
    private static int checked;
    interface Test { void run() throws Exception; }

    private static void same(Object expected,Object actual) {
        if(!java.util.Objects.equals(expected,actual))
            throw new AssertionError("Expected "+expected+", got "+actual);
        ++checked;
    }

    private static void rejects(String part,Test test) throws Exception {
        try { test.run(); }
        catch(IOException|IllegalArgumentException expected) {
            if(expected.getMessage().contains(part)){++checked;return;}
            throw new AssertionError("Expected error containing "+part,expected);
        }
        throw new AssertionError("Expected rejection: "+part);
    }

    private static StudioRemoteSession.Result result(StudioRemoteSession.Request request,String line) throws IOException {
        return StudioRemoteSession.parse(request,0,0,"",line+"\n","",false);
    }

    private static String last(List<String> values) { return values.get(values.size()-1); }

    private static String text(InputStream in) throws IOException {
        try(InputStream input=in;ByteArrayOutputStream output=new ByteArrayOutputStream()) {
            byte[] buf=new byte[4096];
            for(int n;(n=input.read(buf))>=0;)output.write(buf,0,n);
            return new String(output.toByteArray(),StandardCharsets.UTF_8);
        }
    }

    private static void commandStub() throws Exception {
        final Path sandbox=Files.createTempDirectory("laxis-remote-stub-");
        try {
            Path bin=Files.createDirectory(sandbox.resolve("bin"));
            Path workspace=Files.createDirectory(sandbox.resolve("remote space; ' ` t $touch not-run"));
            Path state=sandbox.resolve("pane");
            Path fakeTmux=bin.resolve("tmux");
            final String stub=String.join("\n",new String[]{
                "#!/bin/sh","set -eu","[ \"$1\" = -L ] && [ \"$2\" = laxis-studio ]",
                "[ \"$3\" = -f ] && [ \"$4\" = /dev/null ]","shift 4","case \"$1\" in",
                "start-server)",
                "  shift; [ \"$1\" = ';' ]; shift; [ \"$1\" = set-window-option ]; shift",
                "  [ \"$1\" = -g ] && [ \"$2\" = remain-on-exit ] && [ \"$3\" = on ] && [ \"$4\" = ';' ]; shift 4",
                "  [ \"$1\" = new-session ] && [ \"$2\" = -d ] && [ \"$3\" = -x ] && [ \"$5\" = -y ]; shift 6",
                "  [ \"$1\" = -s ] && [ \"$2\" = \"$EXPECTED_ID\" ] && [ \"$3\" = -n ] && [ \"$4\" = task ]; shift 4",
                "  [ \"$#\" = 3 ] && [ \"$1\" = /bin/sh ] && [ \"$2\" = -c ]",
                "  [ ! -e \"$STATE.id\" ] || exit 1",
                "  printf '%s\\n' \"$EXPECTED_ID\" > \"$STATE.id\"",
                "  code=0; \"$@\" > \"$STATE.out\" 2>&1 || code=$?",
                "  printf '1|%s|\\n' \"$code\" > \"$STATE.status\" ;;",
                "has-session)",
                "  [ \"$2\" = -t ] && [ \"$3\" = \"=$EXPECTED_ID\" ]",
                "  if [ -f \"$STATE.deny\" ]; then printf '%s\\n' 'socket: Permission denied' >&2; exit 1; fi",
                "  [ -f \"$STATE.id\" ] || { printf '%s\\n' \"can't find session: $EXPECTED_ID\" >&2; exit 1; } ;;",
                "display-message)",
                "  [ \"$2\" = -p ] && [ \"$3\" = -t ] && [ \"$4\" = \"=$EXPECTED_ID:0.0\" ]",
                "  [ \"$5\" = '#{pane_dead}|#{pane_dead_status}|#{pane_dead_signal}' ]",
                "  cat \"$STATE.status\" ;;",
                "capture-pane)",
                "  [ \"$2\" = -p ] && [ \"$3\" = -J ] && [ \"$4\" = -S ] && [ \"$5\" = -120 ]",
                "  [ \"$6\" = -t ] && [ \"$7\" = \"=$EXPECTED_ID:0.0\" ]; cat \"$STATE.out\" ;;",
                "attach-session)",
                "  [ \"$2\" = -t ] && [ \"$3\" = \"=$EXPECTED_ID\" ] && [ -f \"$STATE.id\" ]",
                "  printf 'attached\\n' ;;",
                "kill-session)",
                "  [ \"$2\" = -t ] && [ \"$3\" = \"=$EXPECTED_ID\" ]; rm \"$STATE.id\" ;;",
                "*) exit 92 ;;","esac",""
            });
            Files.write(fakeTmux,stub.getBytes(StandardCharsets.UTF_8));
            Files.setPosixFilePermissions(fakeTmux,PosixFilePermissions.fromString("rwx------"));
            StudioRemoteSession.Endpoint endpoint=new StudioRemoteSession.Endpoint("localhost",22,"test","key",workspace.toString());
            StudioRemoteSession.Request probe=StudioRemoteSession.probe(endpoint);
            same(StudioRemoteSession.State.READY,runStub(probe,bin,state).state);
            StudioRemoteSession.Request status=StudioRemoteSession.status(endpoint,ID);
            same(StudioRemoteSession.State.MISSING,runStub(status,bin,state).state);
            StudioRemoteSession.Request start=StudioRemoteSession.start(endpoint,ID,"pwd; printf '%s\\n' \"approved ' only\"; exit 7;");
            same(StudioRemoteSession.State.STARTED,runStub(start,bin,state).state);
            StudioRemoteSession.Result finished=runStub(status,bin,state);
            same(StudioRemoteSession.State.EXITED,finished.state);
            same(7,finished.exitCode);
            same(workspace.toString()+"\napproved ' only\n",finished.output);
            Path statusFile=Paths.get(state.toString()+".status");
            Files.write(statusFile,"0||\n".getBytes(StandardCharsets.UTF_8));
            same(StudioRemoteSession.State.RUNNING,runStub(status,bin,state).state);
            char[] log=new char[12000];
            Arrays.fill(log,'x');
            Files.write(Paths.get(state.toString()+".out"),(new String(log)+"end\n").getBytes(StandardCharsets.UTF_8));
            StudioRemoteSession.Result tail=runStub(status,bin,state);
            same(8192,tail.output.length());
            same(true,tail.output.endsWith("end\n"));
            Path deny=Files.createFile(Paths.get(state.toString()+".deny"));
            rejects("Permission denied",()->runStub(status,bin,state));
            Files.delete(deny);
            same(false,Files.exists(workspace.resolve("not-run")));
            same(false,Files.exists(sandbox.resolve("not-run")));
            rejects("SSH exit 1",()->runStub(start,bin,state));
            Process attached=shell(StudioRemoteSession.attach(endpoint,ID),bin,state);
            same("attached\n",text(attached.getInputStream()));
            same(0,attached.waitFor());
            same(StudioRemoteSession.State.CANCELLED,runStub(StudioRemoteSession.cancel(endpoint,ID),bin,state).state);
            same(StudioRemoteSession.State.MISSING,runStub(status,bin,state).state);
            StudioRemoteSession.Endpoint invalidWorkspace=new StudioRemoteSession.Endpoint("localhost",22,"test","key",workspace.resolve("missing").toString());
            rejects("not an accessible directory",()->runStub(StudioRemoteSession.start(invalidWorkspace,ID,"exit 0"),bin,state));
            same(false,Files.exists(Paths.get(state.toString()+".id")));
        } finally {
            List<Path> paths=new ArrayList<>();
            try(Stream<Path> tree=Files.walk(sandbox)){tree.sorted(Comparator.reverseOrder()).forEach(paths::add);}
            for(Path path:paths)Files.delete(path);
        }
    }

    private static Process shell(StudioRemoteSession.Request request,Path bin,Path state) throws IOException {
        ProcessBuilder builder=new ProcessBuilder("/bin/sh","-c",last(request.sshArgs));
        builder.environment().put("PATH",bin+":/bin:/usr/bin");
        builder.environment().put("EXPECTED_ID",ID);
        builder.environment().put("STATE",state.toString());
        builder.directory(state.getParent().toFile());
        return builder.start();
    }

    private static StudioRemoteSession.Result runStub(StudioRemoteSession.Request request,Path bin,Path state) throws Exception {
        Process process=shell(request,bin,state);
        final String stdout=text(process.getInputStream()),stderr=text(process.getErrorStream());
        if(!process.waitFor(5,TimeUnit.SECONDS)) {
            process.destroyForcibly();
            throw new AssertionError("Disposable remote shell stub timed out");
        }
        return StudioRemoteSession.parse(request,process.exitValue(),0,"",stdout,stderr,false);
    }

    private static void openSshFlags(StudioRemoteSession.Request request) throws Exception {
        if(!Files.isExecutable(Paths.get("/usr/bin/ssh")))return;
        List<String> cmd=new ArrayList<>(Arrays.asList("/usr/bin/ssh","-G"));
        cmd.addAll(request.sshArgs);
        ProcessBuilder builder=new ProcessBuilder(cmd);
        builder.redirectErrorStream(true);
        Process process=builder.start(); // -G prints configuration; never connects.
        final String display=text(process.getInputStream());
        if(process.waitFor()!=0)throw new AssertionError("Installed OpenSSH rejected generated flags:\n"+display);
        same(1L,Arrays.stream(display.split("\\n")).filter(line->line.startsWith("identityfile ")).count());
        for(String line:Arrays.asList("stricthostkeychecking true","batchmode yes","forwardagent no",
                "userknownhostsfile "+StudioRemoteSession.TERMUX_HOME+"/.ssh/laxis_known_hosts",
                "globalknownhostsfile /dev/null","identityfile "+StudioRemoteSession.TERMUX_HOME+"/.ssh/laxis_ed25519"))
            same(true,display.contains(line+"\n"));
    }

    public static void main(String[] args) throws Exception {
        StudioRemoteSession.Endpoint endpoint=new StudioRemoteSession.Endpoint("SSH.Example",2222,"davide",
                "laxis_ed25519","agent.sock","/srv/My Remote Project");
        same("ssh.example",endpoint.host);
        same("davide@ssh.example:2222",endpoint.display());
        same("davide@[::1]:22",new StudioRemoteSession.Endpoint("[::1]",22,"davide","key","/").display());
        same(true,StudioRemoteSession.validJobId(StudioRemoteSession.newJobId()));
        same(false,StudioRemoteSession.newJobId().equals(StudioRemoteSession.newJobId()));
        same(false,StudioRemoteSession.validJobId("laxis-|bad"));
        for(String host:Arrays.asList("-F /tmp/config","ssh://example.org","user@localhost","bad host","x;x","-bad.example","bad..example")) {
            rejects("SSH host",()->new StudioRemoteSession.Endpoint(host,22,"davide","key","/srv"));
        }
        rejects("SSH port",()->new StudioRemoteSession.Endpoint("localhost",0,"davide","key","/srv"));
        rejects("SSH login",()->new StudioRemoteSession.Endpoint("localhost",22,"-x","key","/srv"));
        rejects("Identity filename",()->new StudioRemoteSession.Endpoint("localhost",22,"davide","../secret","/srv"));
        rejects("Agent socket",()->new StudioRemoteSession.Endpoint("localhost",22,"davide","key","x/y","/srv"));
        rejects("absolute remote workspace",()->new StudioRemoteSession.Endpoint("localhost",22,"davide","key","../relative"));
        rejects("absolute remote workspace",()->new StudioRemoteSession.Endpoint("localhost",22,"davide","key","/x\n/y"));
        rejects("job ID",()->StudioRemoteSession.status(endpoint,"laxis-$(touch bad)"));
        rejects("nonempty",()->StudioRemoteSession.start(endpoint,ID," \n "));
        rejects("nonempty",()->StudioRemoteSession.start(endpoint,ID,"random\u0000data"));
        rejects("nonempty",()->StudioRemoteSession.start(endpoint,ID,new String(new char[8193]).replace('\0','a')));
        rejects("nonempty",()->StudioRemoteSession.start(endpoint,ID,"\ud800"));
        StudioRemoteSession.Request start=StudioRemoteSession.start(endpoint,ID,"bash ./build.sh");
        for(String expected:Arrays.asList("StrictHostKeyChecking=yes","BatchMode=yes","ForwardAgent=no","ProxyCommand=none",
                "IdentityAgent="+StudioRemoteSession.TERMUX_HOME+"/.ssh/agent.sock","ssh.example","-T","--"))
            same(true,start.sshArgs.contains(expected));
        openSshFlags(start);
        same(true,StudioRemoteSession.attach(endpoint,ID).sshArgs.contains("-tt"));
        same(StudioRemoteSession.State.READY,result(StudioRemoteSession.probe(endpoint),HEADER+" READY").state);
        same(StudioRemoteSession.State.STARTED,result(start,HEADER+" STARTED "+ID).state);
        same(StudioRemoteSession.State.CANCELLED,result(StudioRemoteSession.cancel(endpoint,ID),HEADER+" CANCELLED "+ID).state);
        StudioRemoteSession.Request status=StudioRemoteSession.status(endpoint,ID);
        same(StudioRemoteSession.State.MISSING,result(status,HEADER+" MISSING "+ID).state);
        same(StudioRemoteSession.State.RUNNING,result(status,HEADER+" STATUS "+ID+" 0||").state);
        same(StudioRemoteSession.State.EXITED,result(status,HEADER+" STATUS "+ID+" 1|7|").state);
        same(7,result(status,HEADER+" STATUS "+ID+" 1|7|").exitCode);
        same(15,result(status,HEADER+" STATUS "+ID+" 1||15").signal);
        same(StudioRemoteSession.State.SIGNALLED,result(status,HEADER+" STATUS "+ID+" 1||15").state);
        same(StudioRemoteSession.State.SIGNALLED,result(status,HEADER+" STATUS "+ID+" 1||TERM").state);
        same("TERM",result(status,HEADER+" STATUS "+ID+" 1||TERM").signalName);
        same(StudioRemoteSession.State.ENDED,result(status,HEADER+" STATUS "+ID+" 1||").state);
        rejects("did not match",()->result(status,HEADER+" STATUS "+OTHER+" 0||"));
        rejects("did not match",()->result(status,HEADER+" STATUS "+ID+" 1|999|"));
        rejects("did not match",()->result(start,"foo\n"+HEADER+" STARTED "+ID));
        rejects("authentication failed",()->StudioRemoteSession.parse(start,255,0,"oops","", "Host key verification failed.",false));
        rejects("could not run",()->StudioRemoteSession.parse(start,0,1,"Allow external apps","", "",false));
        rejects("Incomplete",()->StudioRemoteSession.parse(status,0,0,"",HEADER+" STATUS "+ID+" 0||\n","",true));
        same("one\ntwo\n\t😀",StudioRemoteSession.plainOutput("one\r\ntwo\r\t\u001b😀\u202e",8192));
        commandStub();
        System.out.println("Remote SSH/tmux: "+checked+" validation and disposable transport assertions passed");
    }
}
