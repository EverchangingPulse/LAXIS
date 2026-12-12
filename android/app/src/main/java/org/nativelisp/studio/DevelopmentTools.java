package org.nativelisp.studio;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.charset.CodingErrorAction;
import java.nio.ByteBuffer;
import java.nio.file.*;
import java.security.MessageDigest;
import java.util.*;

final class DevelopmentTools {
    private static final int LIMIT=1024*1024;
    private final ProjectTools project;
    DevelopmentTools(ProjectTools project){this.project=project;}
    private static byte[] readBytes(Path path)throws IOException {
        if(!Files.isRegularFile(path,LinkOption.NOFOLLOW_LINKS)||Files.size(path)>LIMIT)throw new IOException("Not a regular text file or larger than 1 MiB");
        byte[] bytes=Files.readAllBytes(path);
        if(bytes.length>LIMIT)throw new IOException("File exceeds limit");
        decode(bytes);return bytes;
    }
    private static String decode(byte[] bytes)throws IOException {
        for(byte b:bytes)if(b==0)throw new IOException("Binary file rejected");
        return StandardCharsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT).onUnmappableCharacter(CodingErrorAction.REPORT).decode(ByteBuffer.wrap(bytes)).toString();
    }
    static String hash(byte[] bytes)throws Exception {
        StringBuilder out=new StringBuilder();for(byte b:MessageDigest.getInstance("SHA-256").digest(bytes))out.append(String.format(Locale.ROOT,"%02x",b&255));return out.toString();
    }
    List<?> sourceSnapshot(String name,String knownHash)throws Exception {
        byte[] bytes=readBytes(project.resolve(name));
        String digest=hash(bytes);
        boolean unchanged=digest.equals(knownHash);
        return Arrays.asList(true,digest,unchanged,unchanged?"":decode(bytes));
    }
    String read(String name,int start,int count)throws Exception {
        Path p=project.resolve(name);String digest=hash(readBytes(p));String result=project.read(name,start,count);
        if(!digest.equals(hash(readBytes(p))))throw new IOException("File changed during read; retry");
        return "Path: "+name+"\nSHA256: "+digest+"\n"+result;
    }
    String readChunk(String name,int offset,int count)throws Exception {
        if(offset<0||count<1||count>12000)throw new IOException("Use offset >=0 and count 1..12000 (Unicode code points)");
        byte[] bytes=readBytes(project.resolve(name));String text=decode(bytes);
        int total=text.codePointCount(0,text.length());if(offset>total)throw new IOException("Offset past end of file");
        int end=offset+Math.min(count,total-offset);
        String chunk=text.substring(text.offsetByCodePoints(0,offset),text.offsetByCodePoints(0,end));
        return "Path: "+name+"\nSHA256: "+hash(bytes)+"\nCode points: "+offset+".."+end+" of "+total+"\n"+chunk+(end<total?"\nNEXT_OFFSET "+end:"");
    }
    private static void validateText(String text)throws IOException {if(text.indexOf('\0')>=0||text.getBytes(StandardCharsets.UTF_8).length>LIMIT)throw new IOException("Invalid text or larger than 1 MiB");}
    private Path editPath(String name)throws IOException {
        if(name.isEmpty()||name.equals(".")||!name.matches("(?:[A-Za-z0-9_-][A-Za-z0-9_. -]*/)*[A-Za-z0-9_-][A-Za-z0-9_. -]*"))throw new IOException("Invalid relative file name");
        if((name.endsWith(".lisp")||name.endsWith(".lxd"))&&name.indexOf(' ')>=0)throw new IOException("IDE Lisp paths cannot contain spaces");
        return project.resolve(name);
    }
    private static void expect(Path path,String expected)throws Exception {
        if("NEW".equals(expected)){if(Files.exists(path,LinkOption.NOFOLLOW_LINKS))throw new IOException("File exists; read it and use its SHA256");}
        else if(!expected.matches("[0-9a-f]{64}")||!expected.equals(hash(readBytes(path))))throw new IOException("File changed or SHA256 mismatch; read again before editing");
    }
    private String save(String name,Path path,String expected,String text)throws Exception {
        validateText(text);expect(path,expected);String before="NEW".equals(expected)?"":decode(readBytes(path));Files.createDirectories(path.getParent());
        project.resolve(name);Path temp=Files.createTempFile(path.getParent(),".assistant-",".tmp");
        try{byte[] bytes=text.getBytes(StandardCharsets.UTF_8);Files.write(temp,bytes);project.resolve(name);expect(path,expected);
            if("NEW".equals(expected))Files.move(temp,path);else Files.move(temp,path,StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);
            return "SAVED "+name+"\nSHA256: "+hash(bytes)+"\nBytes: "+bytes.length+"\n"+EditDiff.between(name,before,text);
        }finally{Files.deleteIfExists(temp);}
    }
    synchronized String write(String name,String expected,String text)throws Exception {return save(name,editPath(name),expected,text);}
    synchronized String replace(String name,String expected,String oldText,String newText)throws Exception {
        if(oldText.isEmpty()||"NEW".equals(expected))throw new IOException("Replace requires existing file hash and nonempty exact old text");
        Path p=editPath(name);expect(p,expected);String original=decode(readBytes(p));int offset=original.indexOf(oldText);
        if(offset<0||original.indexOf(oldText,offset+1)>=0)throw new IOException("Exact old text must occur once; read file and narrow replacement");
        return save(name,p,expected,original.substring(0,offset)+newText+original.substring(offset+oldText.length()));
    }
    static String quote(String s){return "'"+s.replace("'","'\\''")+"'";}
    static String taskCommand(Path cli,Path workspace,Path program,String name,String action,String target,String profile)throws IOException {
        if(!Arrays.asList("build","rebuild","clean","build-file","test","test-file","run","run-mixed","log").contains(action)||!Arrays.asList("Debug","Release").contains(profile))throw new IOException("Invalid task or profile");
        boolean source=Arrays.asList("run","run-mixed","test-file","build-file").contains(action);
        if(source&&target.isEmpty())throw new IOException("Source path required");
        String pathSuffix=source?"lxs":"(?:lxs|lxp|lxd)";
        if(target.length()>240||(!target.isEmpty()&&!target.matches("(?:[A-Za-z0-9_-][A-Za-z0-9_.-]*/)*[A-Za-z0-9_-][A-Za-z0-9_.-]*\\."+pathSuffix)))throw new IOException(source?"Use a project-relative .lxs path":"Use a project-relative source or manifest path");
        return "(cd "+quote(workspace.toString())+" && "+quote(cli.toString())+" ide-task "+quote(workspace.toString())+" "+quote(program.toString())+" "+quote(name)+" "+quote(action)+" "+quote(target)+" "+quote(profile)+")";
    }
    static String page(String text,int start,int count)throws IOException {
        if(start<1||count<1||count>400)throw new IOException("Use start_line >=1 and line_count 1..400");
        String[] lines=text.split("\\r?\\n",-1);StringBuilder out=new StringBuilder();int i=Math.min(start-1,lines.length);
        for(;i<lines.length&&i-(start-1)<count;i++){if(out.length()+lines[i].length()+16>32768){if(out.length()==0)throw new IOException("Documentation line exceeds limit");break;}out.append(i+1).append(": ").append(lines[i]).append('\n');}
        if(i<lines.length)out.append("NEXT_LINE ").append(i+1);return out.length()==0?"(end of documentation)":out.toString();
    }
}
