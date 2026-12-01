package org.nativelisp.studio;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.nio.file.attribute.BasicFileAttributes;
import java.util.*;

final class ProjectSnapshot {
    private static final int FILES=128,BYTES=4*1024*1024,FILE_LIMIT=1024*1024;
    private final Map<String,String> contents=new TreeMap<>();
    private boolean complete=true;
    private int bytes;
    static ProjectSnapshot capture(ProjectTools project){
        ProjectSnapshot snapshot=new ProjectSnapshot();Path root=project.rootPath();
        try{Files.walkFileTree(root,new SimpleFileVisitor<Path>(){
            @Override public FileVisitResult preVisitDirectory(Path dir,BasicFileAttributes attrs){
                if(dir.equals(root))return FileVisitResult.CONTINUE;
                String name=root.relativize(dir).toString();
                if(dir.getFileName().toString().startsWith(".")||dir.getFileName().toString().startsWith("build-"))return FileVisitResult.SKIP_SUBTREE;
                try{project.resolve(name);}catch(IOException e){return FileVisitResult.SKIP_SUBTREE;}return FileVisitResult.CONTINUE;
            }
            @Override public FileVisitResult visitFile(Path file,BasicFileAttributes attrs){
                String name=root.relativize(file).toString(),base=file.getFileName().toString();
                if(!attrs.isRegularFile()||base.startsWith(".")||!base.matches("(?i).+\\.(lisp|txt|md|json|xml|yaml|yml|sh|py|c|cpp|h|hpp|java|js|ts|css|html|ini|toml)$"))return FileVisitResult.CONTINUE;
                try{project.resolve(name);}catch(IOException e){return FileVisitResult.CONTINUE;}
                if(snapshot.contents.size()>=FILES||attrs.size()>FILE_LIMIT||snapshot.bytes+attrs.size()>BYTES){snapshot.complete=false;return FileVisitResult.CONTINUE;}
                try{byte[] data=Files.readAllBytes(file);if(data.length>FILE_LIMIT||snapshot.bytes+data.length>BYTES){snapshot.complete=false;return FileVisitResult.CONTINUE;}for(byte b:data)if(b==0){snapshot.complete=false;return FileVisitResult.CONTINUE;}
                    String text=StandardCharsets.UTF_8.newDecoder().decode(java.nio.ByteBuffer.wrap(data)).toString();snapshot.contents.put(name,text);snapshot.bytes+=data.length;
                }catch(IOException e){snapshot.complete=false;}return FileVisitResult.CONTINUE;
            }
            @Override public FileVisitResult visitFileFailed(Path file,IOException error){snapshot.complete=false;return FileVisitResult.CONTINUE;}
        });}catch(IOException|RuntimeException e){snapshot.complete=false;}
        return snapshot;
    }
    List<String> differences(ProjectSnapshot after){
        List<String> out=new ArrayList<>();Set<String> names=new TreeSet<>(contents.keySet());names.addAll(after.contents.keySet());
        if(!complete||!after.complete)out.add("Snapshot incomplete: only matching captured files compared; additions/deletions may be omitted.");
        for(String name:names){String a=contents.get(name),b=after.contents.get(name);if((a==null||b==null)&&(!complete||!after.complete))continue;if(!Objects.equals(a,b)){if(out.size()>=20){out.add("More changed files omitted. Use Git status/diff to inspect.");break;}out.add(EditDiff.between(name,a==null?"":a,b==null?"":b));}}
        return out;
    }
}
