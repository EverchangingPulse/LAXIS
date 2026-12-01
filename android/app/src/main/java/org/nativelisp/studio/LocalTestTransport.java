package org.nativelisp.studio;

import java.io.*;
import java.net.*;
import java.util.Arrays;
import java.util.HashSet;
import java.util.Set;
import java.util.zip.*;

final class LocalTestTransport {
    private static final long LIMIT=32L*1024*1024;
    private static final Set<String> INPUTS=new HashSet<>(Arrays.asList("source.lisp","before.tsv","after.tsv","tap.txt","handler.lisp","image.ppm"));
    private final int port;
    final String token;
    LocalTestTransport(int port,String token){
        if(port<1024||port>65535||token==null||!token.matches("[a-f0-9]{64}"))throw new IllegalArgumentException("Invalid local endpoint");
        this.port=port;this.token=token;
    }
    private HttpURLConnection connect(String path)throws IOException{
        HttpURLConnection c=(HttpURLConnection)new URL("http://127.0.0.1:"+port+"/"+token+"/"+path).openConnection(Proxy.NO_PROXY);
        c.setInstanceFollowRedirects(false);c.setConnectTimeout(5000);c.setReadTimeout(15000);return c;
    }
    private static long copy(InputStream in,OutputStream out,long remaining)throws IOException{
        byte[] buffer=new byte[8192];long count=0;int n;
        while((n=in.read(buffer))!=-1){count+=n;if(count>remaining)throw new IOException("Transfer too large");out.write(buffer,0,n);}return count;
    }
    void fetch(int index,File dir)throws IOException{
        if(!dir.mkdirs())throw new IOException("Cannot create fresh case directory");
        HttpURLConnection c=connect("case/"+index);
        try{
            if(c.getResponseCode()!=200)throw new IOException("Case HTTP "+c.getResponseCode());
            try(ZipInputStream zip=new ZipInputStream(c.getInputStream())){
                ZipEntry entry;long total=0;Set<String> seen=new HashSet<>();
                while((entry=zip.getNextEntry())!=null){String name=entry.getName();
                    if(entry.isDirectory()||!INPUTS.contains(name)||!seen.add(name))throw new IOException("Invalid case entry");
                    try(OutputStream out=new FileOutputStream(new File(dir,name))){total+=copy(zip,out,LIMIT-total);}zip.closeEntry();
                }
                if(!seen.contains("source.lisp")||!seen.contains("before.tsv"))throw new IOException("Incomplete case");
            }
        }finally{c.disconnect();}
    }
    void upload(int index,File dir)throws IOException{
        ByteArrayOutputStream bytes=new ByteArrayOutputStream();
        try(ZipOutputStream zip=new ZipOutputStream(bytes)){
            long total=0;
            for(String name:new String[]{"report.txt","status.txt","before.png","after.png"}){
                File file=new File(dir,name);if(!file.isFile())continue;
                zip.putNextEntry(new ZipEntry(name));try(InputStream in=new FileInputStream(file)){total+=copy(in,zip,LIMIT-total);}zip.closeEntry();
            }
        }
        byte[] body=bytes.toByteArray();HttpURLConnection c=connect("result/"+index);
        try{c.setRequestMethod("POST");c.setDoOutput(true);c.setFixedLengthStreamingMode(body.length);c.setRequestProperty("Content-Type","application/zip");
            try(OutputStream out=c.getOutputStream()){out.write(body);}if(c.getResponseCode()!=200)throw new IOException("Result HTTP "+c.getResponseCode());
        }finally{c.disconnect();}
    }
}
