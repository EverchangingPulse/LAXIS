package org.nativelisp.studio;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;

final class ChatJournalStore {
    private static final int RECORD_LIMIT=32*1024*1024;
    private static final int DIAGNOSTIC_LIMIT=64*1024;
    private static final int CHECKPOINT_LIMIT=8*1024*1024;
    static final String CHECKPOINT_PREFIX="@laxis-checkpoint-v1:";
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

    private void atomicWrite(Path file,byte[] bytes)throws IOException {
        Path temp=Files.createTempFile(root,"checkpoint-",".tmp");
        try{
            try(FileOutputStream out=new FileOutputStream(temp.toFile())){out.write(bytes);out.getFD().sync();}
            Files.move(temp,file,StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);
        }finally{Files.deleteIfExists(temp);}
    }

    private Path checkpointPath(String scope,String reference)throws IOException {
        if(!reference.startsWith(CHECKPOINT_PREFIX))throw new IOException("Invalid checkpoint reference");
        String id=reference.substring(CHECKPOINT_PREFIX.length());
        if(!id.matches("[0-9a-f]{32}"))throw new IOException("Invalid checkpoint generation");
        return path(scope,".checkpoint-"+id);
    }

    synchronized String saveCheckpoint(String scope,String data)throws IOException {
        byte[] bytes=data.getBytes(StandardCharsets.UTF_8);
        if(bytes.length>CHECKPOINT_LIMIT)throw new IOException("Recovery checkpoint exceeds file storage limit");
        String reference=CHECKPOINT_PREFIX+java.util.UUID.randomUUID().toString().replace("-","");
        atomicWrite(checkpointPath(scope,reference),bytes);
        return reference;
    }

    interface ForkGuard { boolean current()throws Exception; }
    interface ForkPublisher { boolean commit(String reference)throws Exception; }
    static final class ForkPublicationUncertain extends IOException {
        ForkPublicationUncertain(Throwable cause){super("Could not confirm the fork was saved",cause);}
    }

    // Only the fresh generation may be removed, and only before publication
    // starts. A false result can already have changed the preference map.
    synchronized boolean commitFork(String scope,byte[] source,ForkGuard guard,ForkPublisher publisher)throws Exception {
        if(source.length==0||source.length>CHECKPOINT_LIMIT)throw new IOException("Invalid fork checkpoint size");
        if(!canStartConversation(scope,false))return false;
        String reference=CHECKPOINT_PREFIX+java.util.UUID.randomUUID().toString().replace("-","");
        Path generation=checkpointPath(scope,reference);
        atomicWrite(generation,source);
        boolean attempted=false;
        try{
            if(!guard.current())return false;
            attempted=true;
            try{
                if(publisher.commit(reference))return true;
            }catch(Exception uncertain){throw new ForkPublicationUncertain(uncertain);}
            throw new ForkPublicationUncertain(null);
        }finally{
            if(!attempted)Files.deleteIfExists(generation);
        }
    }

    synchronized byte[] readForkCheckpoint(String scope,String stored)throws IOException {
        if(stored.startsWith(CHECKPOINT_PREFIX))return readViewCheckpoint(scope,stored,CHECKPOINT_LIMIT);
        if(stored.length()>CHECKPOINT_LIMIT)throw new IOException("Recovery checkpoint exceeds file storage limit");
        java.nio.ByteBuffer encoded=StandardCharsets.UTF_8.newEncoder().encode(java.nio.CharBuffer.wrap(stored));
        if(encoded.remaining()>CHECKPOINT_LIMIT)throw new IOException("Recovery checkpoint exceeds file storage limit");
        byte[] bytes=new byte[encoded.remaining()];
        encoded.get(bytes);
        return bytes;
    }

    synchronized String readCheckpoint(String scope,String stored)throws IOException {
        if(!stored.startsWith(CHECKPOINT_PREFIX))return stored;
        Path file=checkpointPath(scope,stored);
        if(!Files.isRegularFile(file,LinkOption.NOFOLLOW_LINKS)||Files.size(file)>CHECKPOINT_LIMIT)
            throw new IOException("Recovery checkpoint is missing or oversized");
        return new String(Files.readAllBytes(file),StandardCharsets.UTF_8);
    }

    synchronized byte[] readGoalCheckpoint(String scope,String stored)throws IOException {
        return readViewCheckpoint(scope,stored,CHECKPOINT_LIMIT);
    }

    synchronized boolean canStartConversation(String scope,boolean hasReference)throws IOException {
        if(hasReference)return false;
        if(!scope.matches("[A-Za-z0-9_-]{1,128}"))throw new IOException("Invalid conversation scope");
        if(Files.notExists(root,LinkOption.NOFOLLOW_LINKS))return true;
        if(!Files.isDirectory(root,LinkOption.NOFOLLOW_LINKS))throw new IOException("Invalid journal directory");
        try(DirectoryStream<Path> artifacts=Files.newDirectoryStream(root,scope+".*")){
            return !artifacts.iterator().hasNext();
        }
    }

    static final class HistoryPin {
        private final long generation;
        private final String base,stored;
        private final boolean legacy;
        private final byte[] digest;
        HistoryPin(long generation,String base,String stored,boolean legacy,byte[] evidence){
            this.generation=generation;this.base=base;this.stored=stored;this.legacy=legacy;digest=digest(evidence);
        }
        boolean matches(String token,String base,String stored,boolean legacy){
            return token.equals(Long.toString(generation))&&base.equals(this.base)
                &&java.util.Objects.equals(stored,this.stored)&&legacy==this.legacy;
        }
        boolean matchesBytes(byte[] evidence){return java.util.Arrays.equals(digest,digest(evidence));}
        private static byte[] digest(byte[] bytes){
            try{return java.security.MessageDigest.getInstance("SHA-256").digest(bytes);}
            catch(java.security.NoSuchAlgorithmException unavailable){throw new IllegalStateException(unavailable);}
        }
    }

    synchronized byte[] readConversationCatalog(String scope,String stored)throws IOException {
        int limit=1024*1024;
        if(stored.length()>limit)throw new IOException("Local conversation catalog exceeds storage limit");
        if(stored.startsWith(CHECKPOINT_PREFIX))return readViewCheckpoint(scope,stored,limit);
        java.nio.ByteBuffer encoded=StandardCharsets.UTF_8.newEncoder().encode(java.nio.CharBuffer.wrap(stored));
        if(encoded.remaining()>limit)throw new IOException("Local conversation catalog exceeds storage limit");
        byte[] bytes=new byte[encoded.remaining()];
        encoded.get(bytes);
        return bytes;
    }

    synchronized byte[] readMemoryMeter(String scope,String stored)throws IOException {
        return readViewCheckpoint(scope,stored,4096);
    }

    private byte[] readViewCheckpoint(String scope,String stored,int limit)throws IOException {
        if(!stored.startsWith(CHECKPOINT_PREFIX)){
            byte[] bytes=stored.getBytes(StandardCharsets.UTF_8);
            if(bytes.length>limit)throw new IOException("Recovery checkpoint exceeds file storage limit");
            return bytes;
        }
        Path file=checkpointPath(scope,stored);
        if(!Files.isRegularFile(file,LinkOption.NOFOLLOW_LINKS))
            throw new IOException("Recovery checkpoint is missing or is not a regular file");
        try(java.nio.channels.SeekableByteChannel channel=Files.newByteChannel(file,StandardOpenOption.READ,LinkOption.NOFOLLOW_LINKS)){
            long length=channel.size();
            if(length<0||length>limit)throw new IOException("Recovery checkpoint exceeds file storage limit");
            java.nio.ByteBuffer bytes=java.nio.ByteBuffer.allocate((int)length);
            while(bytes.hasRemaining()){
                if(channel.read(bytes)<=0)throw new IOException("Recovery checkpoint changed while reading");
            }
            if(channel.read(java.nio.ByteBuffer.allocate(1))!=-1||channel.size()!=length)
                throw new IOException("Recovery checkpoint changed while reading");
            return bytes.array();
        }
    }

    synchronized void pruneCheckpoints(String scope,String reference)throws IOException {
        Path current=checkpointPath(scope,reference);
        try(DirectoryStream<Path> entries=Files.newDirectoryStream(root,scope+".checkpoint-*")){
            for(Path file:entries)if(!file.equals(current)&&!Files.isSymbolicLink(file))Files.deleteIfExists(file);
        }
    }

    synchronized void diagnostic(String scope,String report)throws IOException {
        byte[] bytes=report.getBytes(StandardCharsets.UTF_8);
        if(bytes.length>DIAGNOSTIC_LIMIT)throw new IOException("Diagnostic exceeds limit");
        atomicWrite(path(scope,".diagnostic"),bytes);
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
