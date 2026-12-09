package org.nativelisp.studio;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.List;
import java.util.Locale;
import java.util.UUID;
import java.util.regex.Pattern;

/** Plans explicit, single-host actions for a Termux OpenSSH transport. */
final class StudioRemoteSession {
    static final String TERMUX_HOME = "/data/data/com.termux/files/home";
    static final String SSH_EXECUTABLE = "/data/data/com.termux/files/usr/bin/ssh";
    private static final String SOCKET = "laxis-studio";
    private static final String HEADER = "LAXIS-REMOTE/1";
    private static final Pattern USER = Pattern.compile("[a-zA-Z_][a-zA-Z0-9._-]{0,63}");
    private static final Pattern BASENAME = Pattern.compile("[a-zA-Z0-9][a-zA-Z0-9._-]{0,63}");
    private static final Pattern JOB = Pattern.compile("laxis-[0-9a-f]{32}");
    private static final Pattern HOST_LABEL = Pattern.compile("[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?");
    private static final Pattern SIGNAL = Pattern.compile("[A-Z][A-Z0-9+_-]{0,23}");
    private static final Pattern IPV6 = Pattern.compile("[0-9a-fA-F:.]{3,55}");
    private static final int CAPTURE_CHARS = 12288;
    enum Operation { PROBE, START, STATUS, ATTACH, CANCEL }
    enum State { READY, STARTED, RUNNING, EXITED, SIGNALLED, ENDED, MISSING, CANCELLED }

    /** Values are names and paths, not passwords or private-key material. */
    static final class Endpoint {
        final String host, user, keyFile, agentsocket;
        final int port;
        final String workspace;

        Endpoint(String host, int port, String user, String keyFile, String agentSocket,
                 String workspace) {
            this.host = cleanHost(host);
            if(port<1||port>65535)throw new IllegalArgumentException("Invalid SSH port");
            this.port=port;
            if(user==null||!USER.matcher(user).matches())throw new IllegalArgumentException("Invalid SSH login");
            this.user=user;
            this.keyFile=basename(keyFile,"Identity filename");
            this.agentsocket=agentSocket==null||agentSocket.isEmpty()?null:basename(agentSocket,"Agent socket filename");
            if(workspace==null||workspace.isEmpty()||workspace.charAt(0)!='/'||workspace.startsWith("//")
                    ||!safeUnicode(workspace,false)||utf8Length(workspace)>2048)
                throw new IllegalArgumentException("Enter an absolute remote workspace directory");
            this.workspace=workspace;
        }

        Endpoint(String host, int port, String user, String keyFile, String workspace) {
            this(host,port,user,keyFile,null,workspace);
        }

        String display() {
            return user+"@"+(host.contains(":")?"["+host+"]":host)+":"+port;
        }
    }

    static final class Request {
        final Operation operation;
        final Endpoint endpoint;
        final String jobId;
        final List<String> sshArgs;

        private Request(Operation operation,Endpoint endpoint,String jobId,String script) {
            this.operation=operation;
            this.endpoint=endpoint;
            this.jobId=jobId;
            this.sshArgs=Collections.unmodifiableList(sshArgs(endpoint,operation==Operation.ATTACH,script));
        }
    }

    /** Status reflects an observed tmux pane; there is no local or automatic replay. */
    static final class Result {
        final State state;
        final int exitCode;
        final int signal;
        final String signalName;
        final String output;

        private Result(State state,int exitCode,int signal,String output) {
            this(state,exitCode,signal,"",output);
        }

        private Result(State state,int exitCode,int signal,String signalName,String output) {
            this.state=state; this.exitCode=exitCode; this.signal=signal;
            this.signalName=signalName; this.output=output;
        }
    }

    static String newJobId() {
        return "laxis-"+UUID.randomUUID().toString().replace("-","");
    }

    static boolean validJobId(String jobId) { return jobId!=null&&JOB.matcher(jobId).matches(); }

    static Request probe(Endpoint endpoint) {
        return new Request(Operation.PROBE,endpoint,null,
                runStockShell(requireTmux()+checkWorkspace(endpoint.workspace)+
                "printf '%s\\n' "+quote(HEADER+" READY")+"\n"));
    }

    static Request start(Endpoint endpoint,String id,String userCommand) {
        validateId(id);
        if(userCommand==null||userCommand.trim().isEmpty()||!safeUnicode(userCommand,true)||utf8Length(userCommand)>8192)
            throw new IllegalArgumentException("Enter a nonempty remote shell command up to 8192 UTF-8 bytes");
        // Pass a direct executable and one inert argument to tmux. The remote
        // directory is quoted before the approved user command starts.
        String pane="CDPATH= cd -- "+quote(endpoint.workspace)+" || exit 126\n"+userCommand+"\n# end of approved command\n";
        String script=requireTmux()+checkWorkspace(endpoint.workspace)+
                tmux()+" start-server \\; set-window-option -g remain-on-exit on \\; "+
                " new-session -d -x 120 -y 32 -s "+quote(id)+" -n task /bin/sh -c "+quote(pane)+"\n"+
                "printf '%s\\n' "+quote(HEADER+" STARTED "+id)+"\n";
        return new Request(Operation.START,endpoint,id,runStockShell(script));
    }

    static Request status(Endpoint endpoint,String id) {
        validateId(id);
        String target=sessionTarget(id);
        String pane=quote("="+id+":0.0");
        String script=requireTmux()+
                "if ! reason=$(LC_ALL=C "+tmux()+" has-session -t "+target+" 2>&1); then\n"+
                "  case \"$reason\" in\n"+
                "    'no server running on '*|'no sessions'|\"can't find session: \"*|*'(No such file or directory)')\n"+
                "      printf '%s\\n' "+quote(HEADER+" MISSING "+id)+"; exit 0 ;;\n"+
                "    *) printf '%s\\n' \"$reason\" >&2; exit 73 ;;\n  esac\nfi\n"+
                "state=$("+tmux()+" display-message -p -t "+pane+
                " '#{pane_dead}|#{pane_dead_status}|#{pane_dead_signal}')\n"+
                "captured=$("+tmux()+" capture-pane -p -J -S -120 -t "+pane+" && printf .)\n"+
                "printf '%s\\n' "+quote(HEADER+" STATUS "+id+" ")+"\"$state\"\n"+
                "printf '%s' \"${captured%.}\" | tail -c 8192\n";
        return new Request(Operation.STATUS,endpoint,id,runStockShell(script));
    }

    static Request attach(Endpoint endpoint,String id) {
        validateId(id);
        return new Request(Operation.ATTACH,endpoint,id,
                runStockShell(requireTmux()+"exec "+tmux()+" attach-session -t "+sessionTarget(id)+"\n"));
    }

    static Request cancel(Endpoint endpoint,String id) {
        validateId(id);
        return new Request(Operation.CANCEL,endpoint,id,
                runStockShell(requireTmux()+tmux()+" kill-session -t "+sessionTarget(id)+"\n"+
                        "printf '%s\\n' "+quote(HEADER+" CANCELLED "+id)+"\n"));
    }

    static Result parse(Request request,int exitCode,int pluginError,String pluginMessage,
                        String stdout,String stderr,boolean transcriptTruncated) throws IOException {
        if(request.operation==Operation.ATTACH)throw new IOException("Interactive sessions do not return a Studio transcript");
        if(pluginError!=0)
            throw new IOException("Termux could not run OpenSSH"+messageSuffix(pluginMessage));
        if(exitCode!=0)
            throw new IOException(exitCode==255?
                "SSH connection or authentication failed"+messageSuffix(stderr):
                "The remote request did not complete (SSH exit "+exitCode+")"+messageSuffix(stderr));
        if(stdout==null||stdout.length()>CAPTURE_CHARS||transcriptTruncated)
            throw new IOException("Incomplete remote response; use Status before trying another Start");
        int firstEnd=stdout.indexOf('\n');
        if(firstEnd<0)throw new IOException("No verified remote response; check Status before retrying");
        String first=stdout.substring(0,firstEnd);
        String tail=plainOutput(stdout.substring(firstEnd+1),CAPTURE_CHARS);
        if(request.operation==Operation.PROBE&&first.equals(HEADER+" READY"))
            return new Result(State.READY,-1,0,tail);
        if(request.operation==Operation.START&&first.equals(HEADER+" STARTED "+request.jobId))
            return new Result(State.STARTED,-1,0,tail);
        if(request.operation==Operation.CANCEL&&first.equals(HEADER+" CANCELLED "+request.jobId))
            return new Result(State.CANCELLED,-1,0,tail);
        if(request.operation==Operation.STATUS) {
            if(first.equals(HEADER+" MISSING "+request.jobId))return new Result(State.MISSING,-1,0,tail);
            final String prefix=HEADER+" STATUS "+request.jobId+" ";
            if(first.startsWith(prefix)) {
                String[] pane=first.substring(prefix.length()).split("\\|",-1);
                if(pane.length==3) {
                    if(pane[0].equals("0")&&(pane[1].isEmpty()||pane[1].equals("0"))&&
                            (pane[2].isEmpty()||pane[2].equals("0")))
                        return new Result(State.RUNNING,-1,0,tail);
                    if(pane[0].equals("1")) {
                        int signal=decimal(pane[2]), status=decimal(pane[1]);
                        if(signal>0&&signal<=255)return new Result(State.SIGNALLED,-1,signal,pane[2],tail);
                        if(SIGNAL.matcher(pane[2]).matches())
                            return new Result(State.SIGNALLED,-1,0,pane[2],tail);
                        if(pane[2].isEmpty()||signal==0) {
                            if(status>=0&&status<=255)return new Result(State.EXITED,status,0,tail);
                            if(pane[1].isEmpty())return new Result(State.ENDED,-1,0,tail);
                        }
                    }
                }
            }
        }
        throw new IOException("Remote response did not match this request; use Status before another Start");
    }

    /** Discard terminal control characters; render returned text as plain text in the IDE. */
    static String plainOutput(String value,int limit) {
        if(value==null||limit<=0)return "";
        StringBuilder safe=new StringBuilder(Math.min(value.length(),limit));
        for(int i=0;i<value.length()&&safe.length()<limit;) {
            int cp=value.codePointAt(i);
            i+=Character.charCount(cp);
            if(cp=='\r') {
                if(i>=value.length()||value.charAt(i)!='\n')safe.append('\n');
            } else if(cp=='\t'||cp=='\n'||(!Character.isISOControl(cp)&&
                     Character.getType(cp)!=Character.FORMAT&&Character.getType(cp)!=Character.SURROGATE)) {
                if(safe.length()+Character.charCount(cp)<=limit)safe.appendCodePoint(cp);
            }
        }
        return safe.toString();
    }

    private static String messageSuffix(String input) {
        String safe=plainOutput(input,1024).trim();
        return safe.isEmpty()?"":": "+safe;
    }

    private static int decimal(String value) {
        if(value.isEmpty()||value.length()>3)return -1;
        int n=0;
        for(int i=0;i<value.length();++i) {
            char c=value.charAt(i);
            if(c<'0'||c>'9')return -1;
            n=n*10+c-'0';
        }
        return n;
    }

    private static List<String> sshArgs(Endpoint endpoint,boolean interactive,String command) {
        List<String> args=new ArrayList<>(Arrays.asList("-F","/dev/null",interactive?"-tt":"-T"));
        for(String opt:Arrays.asList(
            "StrictHostKeyChecking=yes","UserKnownHostsFile="+TERMUX_HOME+"/.ssh/laxis_known_hosts",
            "GlobalKnownHostsFile=/dev/null","KnownHostsCommand=none","VerifyHostKeyDNS=no","UpdateHostKeys=no",
            "BatchMode=yes","PreferredAuthentications=publickey","PubkeyAuthentication=yes",
            "PasswordAuthentication=no","KbdInteractiveAuthentication=no","NumberOfPasswordPrompts=0",
            "IdentitiesOnly=yes","IdentityFile="+TERMUX_HOME+"/.ssh/"+endpoint.keyFile,
            "CertificateFile=none","IdentityAgent="+(endpoint.agentsocket==null?"none":TERMUX_HOME+"/.ssh/"+endpoint.agentsocket),
            "ForwardAgent=no","ForwardX11=no","ClearAllForwardings=yes","ProxyCommand=none","ProxyJump=none",
            "PermitLocalCommand=no","ControlMaster=no","ControlPath=none","ControlPersist=no",
            "CanonicalizeHostname=no","ConnectTimeout=8","ConnectionAttempts=1","ServerAliveInterval=10",
            "ServerAliveCountMax=2","EscapeChar=none","LogLevel=ERROR")) {
            args.add("-o"); args.add(opt);
        }
        args.addAll(Arrays.asList("-p",Integer.toString(endpoint.port),"-l",endpoint.user,"--",endpoint.host,command));
        return args;
    }

    private static String tmux() { return "tmux -L "+SOCKET+" -f /dev/null"; }
    private static String sessionTarget(String id) { return quote("="+id); }
    private static String requireTmux() {
        return "set -eu\ncommand -v tmux >/dev/null 2>&1 || { printf '%s\\n' 'tmux is required on the SSH host' >&2; exit 69; }\n";
    }

    private static String checkWorkspace(String workspace) {
        return "[ -d "+quote(workspace)+" ] && [ -x "+quote(workspace)+" ] || { "+
                "printf '%s\\n' 'The configured remote workspace is not an accessible directory' >&2; exit 72; }\n";
    }

    private static String runStockShell(String script) { return "exec /bin/sh -c "+quote(script); }
    private static String quote(String value) { return "'"+value.replace("'","'\"'\"'")+"'"; }

    private static void validateId(String id) {
        if(!validJobId(id))throw new IllegalArgumentException("Invalid LAXIS remote job ID");
    }

    private static String basename(String value,String label) {
        if(value==null||!BASENAME.matcher(value).matches())
            throw new IllegalArgumentException(label+" must be a plain name under Termux ~/.ssh");
        return value;
    }

    private static String cleanHost(String input) {
        if(input==null||input.length()>253||input.isEmpty())throw new IllegalArgumentException("Invalid SSH hostname");
        String host=input;
        if(host.startsWith("[")&&host.endsWith("]"))host=host.substring(1,host.length()-1);
        if(host.contains(":")) {
            if(!IPV6.matcher(host).matches())throw new IllegalArgumentException("Invalid SSH host (IPv6)");
        } else {
            for(String label:host.split("\\.",-1))
                if(!HOST_LABEL.matcher(label).matches())throw new IllegalArgumentException("Invalid SSH hostname");
        }
        return host.toLowerCase(Locale.ROOT);
    }

    private static int utf8Length(String value) { return value.getBytes(StandardCharsets.UTF_8).length; }
    private static boolean safeUnicode(String value,boolean allowNewlines) {
        for(int i=0;i<value.length();) {
            int cp=value.codePointAt(i);
            i+=Character.charCount(cp);
            if(allowNewlines&&(cp=='\r'||cp=='\n'||cp=='\t'))continue;
            if(Character.isISOControl(cp)||Character.getType(cp)==Character.SURROGATE||
                    Character.getType(cp)==Character.FORMAT)return false;
        }
        return true;
    }

    private StudioRemoteSession() {}
}
