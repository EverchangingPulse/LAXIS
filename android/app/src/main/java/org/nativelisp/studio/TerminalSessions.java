package org.nativelisp.studio;

import java.io.*;
import java.nio.file.*;
import java.util.*;

final class TerminalSessions implements AutoCloseable {
    private static final int MAX_SESSIONS=8, MAX_HISTORY=100, MAX_TRANSCRIPT=65536;
    private final File workspace;
    private final String executable;
    private final Path nativeCli;
    private final Map<String,String> gitEnvironment;
    private final Map<String,List<Session>> projects=new HashMap<>();
    private final Map<String,Integer> selected=new HashMap<>();
    private boolean closed;
    private static final class Session {
        final PersistentShell shell;final String name;final ArrayDeque<String> history=new ArrayDeque<>();String transcript="",partial="";boolean running;Object owner;
        Session(String name,PersistentShell shell){this.name=name;this.shell=shell;}
        void append(String text){transcript+=(transcript.isEmpty()?"":"\n")+text;if(transcript.length()>MAX_TRANSCRIPT)transcript="[earlier output omitted]\n"+transcript.substring(transcript.length()-MAX_TRANSCRIPT+26);}
    }
    TerminalSessions(File workspace,String executable){this(workspace,executable,null);}
    TerminalSessions(File workspace,String executable,Path nativeCli){this(workspace,executable,nativeCli,Collections.emptyMap());}
    TerminalSessions(File workspace,String executable,Path nativeCli,Map<String,String> gitEnvironment){this.workspace=workspace;this.executable=executable;this.nativeCli=nativeCli;this.gitEnvironment=new HashMap<>(gitEnvironment);}
    private List<Session> sessions(String project)throws IOException {
        if(closed)throw new IOException("Terminal manager closed");
        List<Session> list=projects.get(project);if(list==null){list=new ArrayList<>();list.add(create(project,1));projects.put(project,list);selected.put(project,0);}return list;
    }
    private Session create(String project,int number)throws IOException {
        int total=0;for(List<Session> l:projects.values())total+=l.size();if(total>=MAX_SESSIONS)throw new IOException("Maximum eight open sessions; close one first");
        Map<String,String> environment=new HashMap<>(gitEnvironment);environment.put("NATIVE_LISP_WORKSPACE",workspace.getAbsolutePath());environment.put("NATIVE_LISP_PROJECT",project);
        return new Session("Shell "+number,new PersistentShell(executable,new ProjectTools(workspace,project).rootPath(),nativeCli,environment));
    }
    private Session current(String project)throws IOException{return sessions(project).get(selected.get(project));}
    String execute(String project,String command,int timeout)throws Exception {return execute(project,command,timeout,null);}
    String execute(String project,String command,int timeout,java.util.function.Consumer<String> observer)throws Exception {
        return execute(project,command,timeout,PersistentShell.DEFAULT_CAPTURE_LIMIT,observer);
    }
    String execute(String project,String command,int timeout,int captureLimit,java.util.function.Consumer<String> observer)throws Exception {
        return executeOwned(project,command,timeout,captureLimit,observer,null,()->false);
    }
    String executeOwned(String project,String command,int timeout,int captureLimit,java.util.function.Consumer<String> observer,Object owner,java.util.function.BooleanSupplier cancelled)throws Exception {
        return executeOwned(project,command,timeout,captureLimit,observer,owner,cancelled,null);
    }
    String executeGit(String project,String command,int timeout,int captureLimit,java.util.function.Consumer<String> progress)throws Exception {
        return executeOwned(project,command,timeout,captureLimit,null,null,()->false,progress);
    }
    private String executeOwned(String project,String command,int timeout,int captureLimit,java.util.function.Consumer<String> observer,Object owner,java.util.function.BooleanSupplier cancelled,java.util.function.Consumer<String> progress)throws Exception {
        Session s;synchronized(this){if(cancelled.getAsBoolean())throw new IOException("Command cancelled before execution");s=current(project);if(s.running)throw new IOException("Session busy; wait or press Stop");s.running=true;s.owner=owner;s.history.addLast(command);while(s.history.size()>MAX_HISTORY)s.history.removeFirst();}
        try{String result=s.shell.execute(command,timeout,captureLimit,observer==null?null:partial->{String display;synchronized(this){s.partial="$ "+command+"\n"+partial;display=displaySession(project,s);}observer.accept(display);},cancelled,progress);synchronized(this){s.append(result);s.partial="";}return result;}
        finally{synchronized(this){s.running=false;s.owner=null;s.partial="";}}
    }
    synchronized void cancelOwner(Object owner){
        if(owner==null)return;
        for(List<Session> list:projects.values())for(Session s:list)if(s.running&&s.owner==owner)s.shell.reset();
    }
    String probe(String project,String command,int timeout,int captureLimit)throws Exception {
        Map<String,String> environment=new HashMap<>(gitEnvironment);
        environment.put("NATIVE_LISP_WORKSPACE",workspace.getAbsolutePath());
        environment.put("NATIVE_LISP_PROJECT",project);
        try(PersistentShell shell=new PersistentShell(executable,new ProjectTools(workspace,project).rootPath(),nativeCli,environment)){
            return shell.execute(command,timeout,captureLimit,null);
        }
    }
    synchronized String display(String project)throws IOException {Session s=current(project);return displaySession(project,s);}
    private static String displaySession(String project,Session s){return s.name+" / "+(project.isEmpty()?"Workspace":project)+" — persistent shell\n"+s.transcript+(s.partial.isEmpty()?"":"\n"+s.partial);}
    synchronized String[] history(String project)throws IOException {List<String> items=new ArrayList<>(current(project).history);Collections.reverse(items);return items.toArray(new String[0]);}
    synchronized String manage(String project,String action)throws IOException {
        List<Session> list=sessions(project);Session s=current(project);int index=selected.get(project);
        if(action.equals("stop")){s.shell.reset();return "Stop requested; shell state reset. Child processes may survive.";}
        // Reading the current transcript must not interrupt an active shell.
        if(action.equals("display"))return displaySession(project,s);
        if(s.running)throw new IOException("Session busy; stop or wait before changing sessions");
        switch(action){
            case "new":int n=1;while(hasName(list,"Shell "+n))n++;list.add(create(project,n));selected.put(project,list.size()-1);break;
            case "next":selected.put(project,(index+1)%list.size());break;
            case "close":s.shell.close();list.remove(index);if(list.isEmpty())list.add(create(project,1));selected.put(project,Math.min(index,list.size()-1));break;
            case "reset":s.shell.reset();s.append("[shell reset; directory and environment restored]");break;
            case "clear":s.transcript="";break;
            default:throw new IOException("Unknown terminal action");
        }return display(project);
    }
    private static boolean hasName(List<Session> list,String name){for(Session s:list)if(s.name.equals(name))return true;return false;}
    @Override public synchronized void close(){closed=true;for(List<Session> list:projects.values())for(Session s:list)s.shell.close();projects.clear();selected.clear();}
}
