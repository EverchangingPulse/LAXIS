package org.nativelisp.studio;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.charset.CodingErrorAction;
import java.nio.ByteBuffer;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.TimeUnit;

final class ProjectTools {
    private static final int OUTPUT_LIMIT=32768, FILE_LIMIT=1024*1024;
    private final Path root;
    private final boolean legacy;
    ProjectTools(File workspace,String project)throws IOException {
        Path base=workspace.toPath().toRealPath();
        legacy=project.isEmpty();
        if(!legacy&&!project.matches("[A-Za-z0-9_-]{1,40}"))throw new IOException("Invalid project name");
        Path selected=legacy?base:base.resolve("projects").resolve(project);
        if(!legacy){if(Files.isSymbolicLink(base.resolve("projects"))||Files.isSymbolicLink(selected))throw new IOException("Symlink project rejected");}
        root=selected.toRealPath();
        if(!root.startsWith(base)||!Files.isDirectory(root))throw new IOException("Project not available");
    }
    private ProjectTools(Path directory)throws IOException {
        if(Files.isSymbolicLink(directory))throw new IOException("Symlink scope rejected");
        root=directory.toRealPath();legacy=false;
        if(!Files.isDirectory(root))throw new IOException("Directory not available");
    }
    static ProjectTools ide(File workspace)throws IOException {
        return new ProjectTools(workspace.toPath().toRealPath().resolve("ide"));
    }
    Path rootPath(){return root;}
    static Path gitRoot(File workspace,String project,String target,Path sharedRoot)throws IOException {
        if(target.isEmpty()||target.equals("."))return new ProjectTools(workspace,project).rootPath();
        if(target.length()>2048||target.indexOf('\0')>=0||target.indexOf('\n')>=0||target.indexOf('\r')>=0)throw new IOException("Invalid Git repository path");
        Path base=workspace.toPath().toRealPath(),requested=Paths.get(target);
        Path candidate=(requested.isAbsolute()?requested:base.resolve(requested)).toRealPath();
        if(!candidate.startsWith(base)&&(sharedRoot==null||!candidate.startsWith(sharedRoot.toRealPath())))throw new IOException("Repository outside accessible workspace or authorized shared storage");
        if(!Files.isDirectory(candidate,LinkOption.NOFOLLOW_LINKS))throw new IOException("Git repository target is not a directory");
        return candidate;
    }
    private boolean visible(Path path){
        if(path.equals(root))return true;
        for(Path part:root.relativize(path))if(part.toString().equals(".git"))return false;
        String first=root.relativize(path).getName(0).toString();
        return !legacy||!(first.equals("projects")||first.equals("ide")||first.equals("solution.lisp")||first.startsWith("build-"));
    }
    Path resolve(String name)throws IOException {
        Path p=root;
        if(!name.isEmpty()&&!name.equals(".")){
            Path relative=Paths.get(name);
            if(relative.isAbsolute()||name.length()>512)throw new IOException("Use a relative project path");
            for(Path part:relative){String s=part.toString();if(s.equals("..")||s.equals("."))throw new IOException("Path traversal rejected");p=p.resolve(part);if(Files.isSymbolicLink(p))throw new IOException("Symlink rejected");}
        }
        if(!visible(p)||!p.normalize().startsWith(root))throw new IOException("Outside selected project");
        return p;
    }
    private List<String> directoryEntries(String name)throws IOException {
        Path dir=resolve(name);if(!Files.isDirectory(dir,LinkOption.NOFOLLOW_LINKS))throw new IOException("Not a directory");
        List<String> entries=new ArrayList<>();
        try(DirectoryStream<Path> stream=Files.newDirectoryStream(dir)){for(Path p:stream){if(!visible(p)||Files.isSymbolicLink(p))continue;entries.add(root.relativize(p).toString()+(Files.isDirectory(p,LinkOption.NOFOLLOW_LINKS)?"/":""));if(entries.size()>10000)throw new IOException("Directory exceeds 10000 entries");}}
        Collections.sort(entries);return entries;
    }
    List<?> directoryPage(String name,int offset)throws IOException {
        if(offset<0)throw new IOException("Negative offset");
        List<String> entries=directoryEntries(name);
        int start=Math.min(offset,entries.size()),end=Math.min(start+200,entries.size());
        return Arrays.asList(true,new ArrayList<>(entries.subList(start,end)),end<entries.size()?end:-1);
    }
    String list(String name,int offset)throws IOException {
        if(offset<0)throw new IOException("Negative offset");
        List<String> entries=directoryEntries(name);StringBuilder b=new StringBuilder();int i=Math.min(offset,entries.size());for(;i<entries.size()&&i-offset<200;i++){String entry=entries.get(i);if(b.length()+entry.length()>OUTPUT_LIMIT)break;b.append(entry).append('\n');}
        if(i<entries.size())b.append("NEXT_OFFSET ").append(i);return b.length()==0?"(empty directory)":b.toString();
    }
    static String listShared(Path sharedRoot,String name,int offset)throws IOException {
        if(offset<0||name.length()>2048)throw new IOException("Invalid directory or offset");
        Path base=sharedRoot.toRealPath(), requested=Paths.get(name);
        if(!requested.isAbsolute())throw new IOException("Use an absolute shared-storage directory path");
        Path dir=requested.toRealPath();
        if(!dir.startsWith(base))throw new IOException("Outside primary shared storage");
        if(!Files.readAttributes(dir,java.nio.file.attribute.BasicFileAttributes.class).isDirectory())throw new IOException("Not a directory");
        List<String> entries=new ArrayList<>();
        try(DirectoryStream<Path> stream=Files.newDirectoryStream(dir)){
            for(Path child:stream){
                entries.add(child.getFileName().toString()+(Files.isSymbolicLink(child)?" [symlink]":Files.isDirectory(child,LinkOption.NOFOLLOW_LINKS)?"/":""));
                if(entries.size()>10000)throw new IOException("Directory exceeds 10000 entries; inspect a narrower directory");
            }
        }catch(DirectoryIteratorException e){throw e.getCause();}
        Collections.sort(entries);
        StringBuilder out=new StringBuilder("Directory: "+dir+"\nVisible entries: "+entries.size()+"\n");
        int i=Math.min(offset,entries.size());
        for(;i<entries.size()&&i-offset<200;i++){
            String entry=entries.get(i);if(out.length()+entry.length()+1>OUTPUT_LIMIT)break;out.append(entry).append('\n');
        }
        if(i<entries.size())out.append("NEXT_OFFSET ").append(i);
        return out.toString();
    }
    String read(String name,int start,int count)throws IOException {
        if(start<1||count<1||count>400)throw new IOException("Use start_line >=1 and line_count 1..400");
        Path p=resolve(name);if(!Files.isRegularFile(p,LinkOption.NOFOLLOW_LINKS)||Files.size(p)>FILE_LIMIT)throw new IOException("Not a regular text file or larger than 1 MiB");
        byte[] bytes=Files.readAllBytes(p);if(bytes.length>FILE_LIMIT)throw new IOException("File exceeds limit");
        for(byte v:bytes)if(v==0)throw new IOException("Binary file; use a terminal inspection command if enabled");
        String text=StandardCharsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT).onUnmappableCharacter(CodingErrorAction.REPORT).decode(ByteBuffer.wrap(bytes)).toString();
        String[] lines=text.split("\\r?\\n",-1);StringBuilder b=new StringBuilder();int i=Math.min(start-1,lines.length);
        for(;i<lines.length&&i-(start-1)<count;i++){String line=lines[i];if(line.length()>OUTPUT_LIMIT){if(b.length()==0)throw new IOException("Line exceeds output limit; use terminal inspection if enabled");break;}if(b.length()+line.length()+16>OUTPUT_LIMIT)break;b.append(i+1).append(": ").append(line).append('\n');}
        if(i<lines.length)b.append("NEXT_LINE ").append(i+1);return b.length()==0?"(end of file)":b.toString();
    }
    String shell(String executable,String command,int seconds)throws Exception {
        if(command.trim().isEmpty()||command.length()>8192||seconds<1||seconds>30)throw new IOException("Invalid command or timeout");
        ProcessBuilder builder=new ProcessBuilder(executable,"-c",command).directory(root.toFile()).redirectErrorStream(true);
        Map<String,String> env=builder.environment();env.keySet().removeIf(k->{String u=k.toUpperCase(Locale.ROOT);return u.contains("TOKEN")||u.contains("API_KEY")||u.contains("SECRET")||u.contains("PASSWORD");});
        env.put("PWD",root.toString());
        Process proc=builder.start();proc.getOutputStream().close();ByteArrayOutputStream data=new ByteArrayOutputStream();
        Thread reader=new Thread(()->{try(InputStream in=proc.getInputStream()){byte[] buf=new byte[4096];int n;while((n=in.read(buf))!=-1){synchronized(data){int keep=Math.min(n,OUTPUT_LIMIT-data.size());if(keep>0)data.write(buf,0,keep);}}}catch(IOException ignored){}},"studio-terminal-output");reader.setDaemon(true);reader.start();
        boolean done=false;try{done=proc.waitFor(seconds,TimeUnit.SECONDS);}finally{if(!done){proc.destroyForcibly();}reader.join(500);if(reader.isAlive())try{proc.getInputStream().close();}catch(IOException ignored){}}
        synchronized(data){return "$ "+command+"\n"+new String(data.toByteArray(),StandardCharsets.UTF_8)+(data.size()==OUTPUT_LIMIT?"\n[output capped]":"")+"\n["+(done?"exit "+proc.exitValue():"timeout; direct process terminated")+"]";}
    }
}
