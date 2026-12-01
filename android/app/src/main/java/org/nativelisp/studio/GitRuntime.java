package org.nativelisp.studio;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.*;

final class GitRuntime {
    private final Path executable,compiler,library;
    private final Map<String,String> environment=new HashMap<>();
    private volatile String githubToken="";
    GitRuntime(Path executable,Path helpers,Path certificate,Path compiler,Path library){
        this.executable=executable;this.compiler=compiler;this.library=library;
        environment.put("GIT_TERMINAL_PROMPT","0");environment.put("GIT_CONFIG_NOSYSTEM","1");environment.put("GIT_CONFIG_GLOBAL","/dev/null");environment.put("GIT_PAGER","cat");environment.put("GIT_EDITOR","false");environment.put("GIT_ATTR_NOSYSTEM","1");environment.put("GIT_CONFIG_COUNT","0");
        if(helpers!=null){environment.put("GIT_EXEC_PATH",helpers.toString());environment.put("PATH",helpers+":/system/bin:/system/xbin");environment.put("LD_LIBRARY_PATH",executable.getParent().toString());}
        if(certificate!=null)environment.put("GIT_SSL_CAINFO",certificate.toString());
    }
    void connect(String token)throws IOException {if(!token.matches("[A-Za-z0-9_]{20,300}"))throw new IOException("Invalid token format");githubToken=token;}
    void disconnect(){githubToken="";}
    boolean connected(){return !githubToken.isEmpty();}
    Map<String,String> shellEnvironment(){Map<String,String> e=new HashMap<>(environment);e.put("NATIVE_GIT",executable.toString());e.put("NATIVE_GIT_LIBRARY",library.toString());return e;}

    static boolean githubApiPath(String path){
        if(!path.matches("/repos/[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+(?:/[A-Za-z0-9_.-]+)+(?:\\?[A-Za-z0-9_=&-]+)?"))return false;
        String[] parts=path.split("[/?]");
        return !Arrays.asList(parts).contains("..")&&!Arrays.asList(parts).contains(".");
    }
    static boolean githubApiAllowed(String method,String path){
        if(!githubApiPath(path))return false;
        String endpoint=path.split("\\?",2)[0].replaceFirst("^/repos/[^/]+/[^/]+","");
        if(method.equals("GET"))return endpoint.matches("/(?:pulls(?:/[0-9]+(?:/files)?)?|issues(?:/[0-9]+(?:/comments)?)?|actions/runs(?:/[0-9]+(?:/jobs)?)?|commits/[0-9a-fA-F]{40,64}/check-runs)");
        if(path.indexOf('?')>=0)return false;
        if(method.equals("POST"))return endpoint.matches("/(?:pulls(?:/[0-9]+/reviews)?|issues(?:/[0-9]+/comments)?|actions/runs/[0-9]+/(?:rerun-failed-jobs|cancel))");
        return method.equals("PUT")&&endpoint.matches("/pulls/[0-9]+/merge");
    }
    String githubRequest(String method,String path,String body)throws IOException{
        if(!githubApiAllowed(method,path)||body.length()>32768)throw new IOException("Invalid GitHub API request");
        String token=githubToken;
        if(!method.equals("GET")&&token.isEmpty())throw new IOException("Connect a repository-scoped GitHub token before changing remote data");
        List<byte[]> args=new ArrayList<>();
        for(String value:Arrays.asList(method,"https://api.github.com"+path,body,"Accept","application/vnd.github+json","X-GitHub-Api-Version","2022-11-28","User-Agent","LAXIS","Content-Type","application/json"))args.add(value.getBytes(StandardCharsets.UTF_8));
        if(!token.isEmpty()){args.add("Authorization".getBytes(StandardCharsets.UTF_8));args.add(("Bearer "+token).getBytes(StandardCharsets.UTF_8));}
        try{
            byte[][] response=NetworkTransport.request(args.toArray(new byte[0][]));
            String payload=new String(response[1],StandardCharsets.UTF_8);
            if(!token.isEmpty())payload=payload.replace(token,"[redacted]");
            return new String(response[0],StandardCharsets.UTF_8)+"\n"+payload;
        }catch(IOException error){throw new IOException("GitHub HTTPS request failed; inspect connectivity and token permissions");}
    }

    private static boolean githubUrl(String s){return s.matches("https://github\\.com/[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+(?:\\.git)?");}
    private static final class Output {final int exit;final String text;Output(int exit,String text){this.exit=exit;this.text=text;}}
    private Output process(Path root,List<String> args,Map<String,String> extra,int limit)throws Exception {
        ProcessBuilder pb=new ProcessBuilder(args).directory(root.toFile()).redirectErrorStream(true);Map<String,String> env=pb.environment();env.keySet().removeIf(k->k.startsWith("GIT_")||k.contains("TOKEN")||k.contains("SECRET")||k.contains("PASSWORD"));env.putAll(environment);env.putAll(extra);env.put("HOME",root.toString());
        Process p=pb.start();p.getOutputStream().close();ByteArrayOutputStream data=new ByteArrayOutputStream();boolean[] capped={false};FutureTask<Void> task=new FutureTask<>(()->{try(InputStream in=p.getInputStream()){byte[] b=new byte[4096];int n;while((n=in.read(b))!=-1){int keep=Math.min(n,Math.max(0,limit-data.size()));data.write(b,0,keep);if(keep<n)capped[0]=true;}}return null;});Thread thread=new Thread(task,"git-output");thread.setDaemon(true);thread.start();
        try{if(!p.waitFor(args.contains("clone")?180:60,TimeUnit.SECONDS))throw new IOException("Git timed out; inspect status before retrying");task.get(3,TimeUnit.SECONDS);return new Output(p.exitValue(),new String(data.toByteArray(),StandardCharsets.UTF_8)+(capped[0]?"\n[output capped]":""));}finally{if(p.isAlive())p.destroyForcibly();task.cancel(true);}
    }
    List<String> compile(Path root,String form)throws Exception {
        if(form.length()>4096||form.indexOf('\0')>=0)throw new IOException("Invalid Git form");
        Output result=process(root,Arrays.asList(compiler.toString(),"git-compile",library.toString(),form),Collections.emptyMap(),16384);
        if(result.exit!=0)throw new IOException(result.text.trim());
        if(!result.text.endsWith("\n")||result.text.contains("[output capped]"))throw new IOException("Invalid compiler output");
        List<String> args=new ArrayList<>(Arrays.asList(result.text.substring(0,result.text.length()-1).split("\n",-1)));validate(args);return args;
    }
    private static void validate(List<String> a)throws IOException {
        if(a.isEmpty()||a.size()>64)throw new IOException("Invalid Git arguments");
        for(String s:a)if(s.indexOf('\0')>=0||s.indexOf('\r')>=0||s.indexOf('\n')>=0||s.length()>2048)throw new IOException("Invalid Git argument");
        String op=a.get(0);List<String> rest=a.subList(1,a.size());boolean ok=false;
        switch(op){
            case "version":case "branch":case "repositories":case "auth-status":ok=rest.isEmpty();break;
            case "init":ok=rest.equals(Arrays.asList("--template=","-b","main"));break;
            case "clone":ok=rest.size()==5&&rest.subList(0,3).equals(Arrays.asList("--no-recurse-submodules","--template=","--"))&&githubUrl(rest.get(3))&&rest.get(4).matches("[A-Za-z0-9][A-Za-z0-9_.-]{0,80}")&&!rest.get(4).equals(".git");break;
            case "status":ok=rest.equals(Collections.singletonList("--short"))||rest.equals(Collections.singletonList("--long"));break;
            case "log":ok=(rest.size()==2||rest.size()==3&&rest.get(2).equals("--oneline"))&&rest.get(0).equals("-n")&&rest.get(1).matches("(?:[1-9][0-9]{0,2}|1000)");break;
            case "diff":ok=rest.isEmpty()||rest.equals(Collections.singletonList("--cached"));break;
            case "add":ok=!rest.isEmpty()&&rest.stream().allMatch(s->s.matches("[A-Za-z0-9_. /-]+")&&!s.startsWith("-")&&!s.startsWith("/")&&!Arrays.asList(s.split("/")).contains(".."));break;
            case "commit":ok=rest.size()==2&&rest.get(0).equals("-m")&&!rest.get(1).isEmpty();break;
            case "switch":ok=(rest.size()==1||rest.size()==2&&rest.get(0).equals("-c"))&&rest.get(rest.size()-1).matches("[A-Za-z0-9][A-Za-z0-9_./-]*")&&!rest.get(rest.size()-1).contains("..");break;
            case "remote":ok=rest.equals(Collections.singletonList("-v"))||rest.size()==3&&Arrays.asList("add","set-url").contains(rest.get(0))&&rest.get(1).equals("origin")&&githubUrl(rest.get(2));break;
            case "config":ok=rest.size()==2&&Arrays.asList("user.name","user.email").contains(rest.get(0))&&!rest.get(1).startsWith("-");break;
            case "pull":if(rest.isEmpty()||!rest.get(0).equals("--ff-only"))break;rest=rest.subList(1,rest.size());
            case "fetch":case "push":ok=rest.equals(Collections.singletonList("origin"))||rest.size()==2&&rest.get(0).equals("origin")&&rest.get(1).matches("[A-Za-z0-9][A-Za-z0-9_./-]*")&&!rest.get(1).contains("..");break;
        }
        if(!ok)throw new IOException("Unsupported Git form or arguments. Consult git-guide.txt. No force pushes, reset or arbitrary config in the dedicated tool.");
    }
    private static boolean repository(Path root){
        return Files.isDirectory(root.resolve(".git"),LinkOption.NOFOLLOW_LINKS)&&!Files.isSymbolicLink(root.resolve(".git"));
    }
    private static void collectRepositories(Path directory,Set<String> results)throws IOException {
        if(!Files.isDirectory(directory,LinkOption.NOFOLLOW_LINKS)||Files.isSymbolicLink(directory))return;
        if(repository(directory))results.add(directory.toString());
        try(DirectoryStream<Path> entries=Files.newDirectoryStream(directory)){
            int inspected=0;
            for(Path child:entries){
                if(++inspected>1000)break;
                if(Files.isDirectory(child,LinkOption.NOFOLLOW_LINKS)&&repository(child))results.add(child.toString());
            }
        }
    }
    private String repositories(Path root)throws IOException {
        Set<String> candidates=new TreeSet<>();
        collectRepositories(root,candidates);
        collectRepositories(root.resolve("projects"),candidates);
        return "Directory: "+root+"\n"+(candidates.isEmpty()?"No repository found at this directory or its immediate children. Select an exact accessible repository directory.":String.join("\n",candidates))+"\n[exit 0]";
    }
    synchronized String execute(Path root,String form)throws Exception {
        if(!Files.isExecutable(executable))throw new IOException("Git executable unavailable; rebuild with Git support");
        List<String> args=compile(root,form);String op=args.get(0);
        if(op.equals("repositories"))return repositories(root);
        if(op.equals("auth-status")){
            Output version=process(root,Arrays.asList(executable.toString(),"--version"),Collections.emptyMap(),4096);
            return "Directory: "+root+"\n"+version.text+"\nRepository: "+(repository(root)?"present":"not found")+"\nGitHub token: "+(connected()?"loaded for this session; fetch verifies authentication":"not connected; public repositories may still be accessible")+"\n[exit "+version.exit+"]";
        }
        Path metadata=root.resolve(".git");
        if(Files.isSymbolicLink(metadata))throw new IOException("Symlink Git metadata rejected: "+root);
        if(!op.equals("init")&&!op.equals("version")&&!op.equals("clone")&&!repository(root))throw new IOException("No self-contained Git repository at "+root+". Use (repositories), choose the actual repository directory, or initialize only if requested. Linked worktrees must have accessible metadata.");
        List<String> command=new ArrayList<>(Arrays.asList(executable.toString(),"--no-pager","-c","safe.directory="+root,"-c","core.hooksPath=/dev/null","-c","credential.helper=","-c","http.extraHeader=","-c","http.followRedirects=false","-c","http.sslVerify=true","-c","protocol.allow=never","-c","protocol.https.allow=always"));
        Map<String,String> extra=new HashMap<>();String token=githubToken,header="";
        if(op.equals("clone")||Arrays.asList("fetch","pull","push").contains(op)){
            String url;
            if(op.equals("clone")){
                url=args.get(4);
                if(Files.exists(root.resolve(args.get(5)),LinkOption.NOFOLLOW_LINKS))throw new IOException("Clone destination already exists; choose a new directory");
            }else{
            List<String> remoteCommand=new ArrayList<>(command);
            remoteCommand.addAll(op.equals("push")?Arrays.asList("remote","get-url","--push","--all","origin"):Arrays.asList("remote","get-url","--all","origin"));
            Output remote=process(root,remoteCommand,Collections.emptyMap(),4096);
            if(remote.exit!=0||!githubUrl(remote.text.trim()))throw new IOException("Configure a single HTTPS GitHub origin first: (remote 'verbose)");
            url=remote.text.trim();
            }
            command.addAll(Arrays.asList("-c","http."+url+".sslVerify=true","-c","http."+url+".followRedirects=false","-c","submodule.recurse=false","-c","fetch.recurseSubmodules=false"));
            if(!token.isEmpty()){header=Base64.getEncoder().encodeToString(("x-access-token:"+token).getBytes(StandardCharsets.UTF_8));extra.put("GIT_CONFIG_COUNT","1");extra.put("GIT_CONFIG_KEY_0","http."+url+".extraHeader");extra.put("GIT_CONFIG_VALUE_0","Authorization: Basic "+header);}
            command.addAll(args);
        }else if(op.equals("version"))command.add("--version");else{command.add(op);if(op.equals("diff"))command.addAll(Arrays.asList("--no-ext-diff","--no-color","--numstat","--patch"));if(op.equals("config"))command.add("--local");command.addAll(args.subList(1,args.size()));}
        Output result=process(root,command,extra,32768);String text=result.text;if(!token.isEmpty())text=text.replace(token,"[redacted]");if(!header.isEmpty())text=text.replace(header,"[redacted]");
        String displayed=String.join(" ",args);if(!token.isEmpty())displayed=displayed.replace(token,"[redacted]");
        text=text.replaceAll("https://[^/@\\s]+@","https://[redacted]@");
        return "Repository: "+root+"\n$ git "+displayed+"\n"+text+"\n[exit "+result.exit+"]";
    }
}
