package org.nativelisp.studio;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;

final class ChatJournalStore {
    private static final int RECORD_LIMIT=32*1024*1024;
    private static final int DIAGNOSTIC_LIMIT=64*1024;
    private final Path root;

    ChatJournalStore(File privateDirectory) {
        root=privateDirectory.toPath().resolve("assistant-journals");
    }

    private Path path(String scope,String extension)throws IOException {
        if(!scope.matches("[A-Za-z0-9_-]{1,128}"))throw new IOException("Invalid conversation scope");
        Files.createDirectories(root);
        if(Files.isSymbolicLink(root))throw new IOException("Invalid journal directory");
        Path file=root.resolve(scope+extension);
        if(Files.isSymbolicLink(file))throw new IOException("Invalid journal path");
        return file;
    }

    private static void recoverTail(RandomAccessFile file)throws IOException {
        long end=file.length();
        if(end==0)return;
        file.seek(end-1);
        if(file.read()=='\n')return;
        byte[] buffer=new byte[8192];
        long position=end;
        while(position>0){
            int count=(int)Math.min(buffer.length,position);
            position-=count;
            file.seek(position);
            file.readFully(buffer,0,count);
            for(int i=count-1;i>=0;i--)if(buffer[i]=='\n'){
                file.setLength(position+i+1);
                file.getFD().sync();
                return;
            }
        }
        file.setLength(0);
        file.getFD().sync();
    }

    synchronized boolean empty(String scope)throws IOException {
        Path file=path(scope,".lisp");
        if(!Files.exists(file,LinkOption.NOFOLLOW_LINKS))return true;
        try(RandomAccessFile out=new RandomAccessFile(file.toFile(),"rw")){
            recoverTail(out);
            return out.length()==0;
        }
    }

    synchronized void append(String scope,String record)throws IOException {
        byte[] bytes=record.getBytes(StandardCharsets.UTF_8);
        if(bytes.length==0||bytes.length>RECORD_LIMIT||record.indexOf('\n')>=0||record.indexOf('\r')>=0)
            throw new IOException("Invalid assistant archive record");
        try(RandomAccessFile out=new RandomAccessFile(path(scope,".lisp").toFile(),"rw")){
            recoverTail(out);
            out.seek(out.length());
            out.write(bytes);
            out.write('\n');
            out.getFD().sync();
        }
    }

    synchronized void diagnostic(String scope,String report)throws IOException {
        byte[] bytes=report.getBytes(StandardCharsets.UTF_8);
        if(bytes.length>DIAGNOSTIC_LIMIT)throw new IOException("Diagnostic exceeds limit");
        Path file=path(scope,".diagnostic"),temp=Files.createTempFile(root,"diagnostic-",".tmp");
        try{
            try(FileOutputStream out=new FileOutputStream(temp.toFile())){out.write(bytes);out.getFD().sync();}
            Files.move(temp,file,StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);
        }finally{Files.deleteIfExists(temp);}
    }

    synchronized String diagnostic(String scope)throws IOException {
        Path file=path(scope,".diagnostic");
        if(!Files.exists(file,LinkOption.NOFOLLOW_LINKS))return "No diagnostic checkpoint has been recorded.";
        if(Files.size(file)>DIAGNOSTIC_LIMIT)throw new IOException("Invalid diagnostic size");
        return new String(Files.readAllBytes(file),StandardCharsets.UTF_8);
    }

    synchronized void exportArchive(String scope,OutputStream output)throws IOException {
        Path file=path(scope,".lisp");
        if(!Files.exists(file,LinkOption.NOFOLLOW_LINKS))throw new IOException("No archive recorded for this conversation");
        try(RandomAccessFile source=new RandomAccessFile(file.toFile(),"rw")){
            recoverTail(source);
            source.seek(0);
            byte[] buffer=new byte[8192];
            for(int count;(count=source.read(buffer))!=-1;)output.write(buffer,0,count);
        }
    }
}
