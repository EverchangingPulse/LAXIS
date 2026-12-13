package org.nativelisp.studio;

import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.UUID;
import java.util.concurrent.*;

final class LocalBuildService implements AutoCloseable {
    interface Handler { String export(String project,String suffix,String entry,String profile)throws Exception; }
    private final ServerSocket server;
    private final String credential=UUID.randomUUID().toString()+UUID.randomUUID();
    private final ExecutorService worker=Executors.newSingleThreadExecutor();
    private volatile Socket active;
    LocalBuildService(Handler handler)throws IOException {
        server=new ServerSocket();server.bind(new InetSocketAddress(InetAddress.getByName("127.0.0.1"),0),2);
        worker.execute(()->{while(!server.isClosed()){try(Socket client=server.accept()){active=client;serve(client,handler);}catch(IOException ignored){}finally{active=null;}}});
    }
    String credential(){return credential;}
    int port(){return server.getLocalPort();}
    private static String line(InputStream in)throws IOException {
        ByteArrayOutputStream bytes=new ByteArrayOutputStream();
        for(int b;(b=in.read())!=-1;){if(b=='\n')return new String(bytes.toByteArray(),StandardCharsets.UTF_8);if(b<32||bytes.size()>=512)throw new IOException("Invalid request field");bytes.write(b);}
        throw new EOFException("Incomplete request");
    }
    private void serve(Socket client,Handler handler)throws IOException {
        client.setSoTimeout(5000);InputStream in=new BufferedInputStream(client.getInputStream());OutputStream out=client.getOutputStream();
        String response;
        try{
            String supplied=line(in);
            if(!MessageDigest.isEqual(credential.getBytes(StandardCharsets.UTF_8),supplied.getBytes(StandardCharsets.UTF_8)))throw new IOException("Unauthorized local service request");
            String project=line(in),suffix=line(in),entry=line(in),profile=line(in);
            if(!project.matches("[A-Za-z0-9_-]{0,40}")||!suffix.matches("[a-z][a-z0-9]{5}")||suffix.equals("studio")||(!entry.isEmpty()&&!entry.matches("(?:[A-Za-z0-9_-][A-Za-z0-9_.-]*/)*[A-Za-z0-9_-][A-Za-z0-9_.-]*\\.(?:lxs|lisp)"))||!(profile.equals("Debug")||profile.equals("Release")))throw new IOException("Invalid export arguments");
            response="OK\n"+handler.export(project,suffix,entry,profile);
        }catch(Exception e){response="FAIL\nFAIL APK export: "+(e.getMessage()==null?e.getClass().getSimpleName():e.getMessage());}
        out.write(response.getBytes(StandardCharsets.UTF_8));out.flush();
    }
    @Override public void close(){try{server.close();}catch(IOException ignored){}Socket client=active;if(client!=null)try{client.close();}catch(IOException ignored){}worker.shutdownNow();}
}
