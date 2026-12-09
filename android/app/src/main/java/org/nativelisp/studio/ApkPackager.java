package org.nativelisp.studio;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.security.*;
import java.security.cert.Certificate;
import java.util.*;
import java.util.zip.*;

final class ApkPackager {
    private static final int V2_ID=0x7109871a, ALG=0x0103, CHUNK=1024*1024;
    private static final byte[] MAGIC="APK Sig Block 42".getBytes(StandardCharsets.US_ASCII);
    private static void require(boolean value,String reason) throws IOException {if(!value)throw new IOException(reason);}
    private static int u16(byte[] b,int p){return (b[p]&255)|((b[p+1]&255)<<8);}
    private static int u32(byte[] b,int p){return u16(b,p)|(u16(b,p+2)<<16);}
    private static void set32(byte[] b,int p,int v){for(int i=0;i<4;i++)b[p+i]=(byte)(v>>>(8*i));}
    private static byte[] le32(int v){byte[] b=new byte[4];set32(b,0,v);return b;}
    private static byte[] le64(long v){byte[] b=new byte[8];for(int i=0;i<8;i++)b[i]=(byte)(v>>>(8*i));return b;}
    private static byte[] join(byte[]... parts)throws IOException{ByteArrayOutputStream o=new ByteArrayOutputStream();for(byte[] p:parts)o.write(p);return o.toByteArray();}
    private static byte[] lp(byte[] b)throws IOException{return join(le32(b.length),b);}
    private static byte[] read(InputStream in,int max)throws IOException{try(InputStream src=in;ByteArrayOutputStream o=new ByteArrayOutputStream()){byte[] b=new byte[8192];int n;while((n=src.read(b))!=-1){require(o.size()<=max-n,"APK entry too large");o.write(b,0,n);}return o.toByteArray();}}
    static byte[] patchManifest(byte[] xml,String oldPackage,String newPackage)throws IOException{
        require(oldPackage.matches("org\\.nativelisp\\.[a-z][a-z0-9]{5}")&&newPackage.matches("org\\.nativelisp\\.[a-z][a-z0-9]{5}")&&oldPackage.length()==newPackage.length(),"Invalid export package; use six lowercase letters/digits starting with a letter");
        require(xml.length>=36&&u16(xml,0)==3&&u32(xml,4)==xml.length,"Invalid binary manifest");
        int p=u16(xml,2),matches=0;boolean pool=false;
        while(p<=xml.length-8){int type=u16(xml,p),header=u16(xml,p+2),size=u32(xml,p+4);require(header>=8&&size>=header&&size<=xml.length-p,"Malformed manifest chunk");
            if(type==1){require(!pool&&header>=28,"Invalid string pool");pool=true;int count=u32(xml,p+8),flags=u32(xml,p+16),start=u32(xml,p+20);require(count>=0&&count<=(size-header)/4&&start>=header&&start<=size,"Malformed pool");boolean utf8=(flags&256)!=0;
                for(int i=0;i<count;i++){int off=u32(xml,p+header+4*i);require(off>=0&&off<size-start,"Invalid string offset");int q=p+start+off;int limit=p+size;String s;int data;
                    if(utf8){int a=q;require(a<limit,"Invalid string");a+=((xml[a]&128)!=0?2:1);require(a<limit,"Invalid length");int len=xml[a++]&255;if((len&128)!=0){require(a<limit,"Invalid length");len=((len&127)<<8)|(xml[a++]&255);}data=a;require(len<=limit-data,"Invalid string length");s=new String(xml,data,len,StandardCharsets.UTF_8);}
                    else{require(q<=limit-2,"Invalid UTF16");int len=u16(xml,q);q+=2;if((len&0x8000)!=0){require(q<=limit-2,"Invalid UTF16 length");len=((len&0x7fff)<<16)|u16(xml,q);q+=2;}data=q;require(len<=(limit-data)/2,"Invalid string length");s=new String(xml,data,len*2,StandardCharsets.UTF_16LE);}
                    if(s.equals(oldPackage)){byte[] replacement=newPackage.getBytes(utf8?StandardCharsets.UTF_8:StandardCharsets.UTF_16LE);System.arraycopy(replacement,0,xml,data,replacement.length);matches++;}
                    else if(s.equals("Native Lisp Studio")||s.equals("Native Lisp "+oldPackage.substring(oldPackage.length()-6))){byte[] replacement=("Native Lisp "+newPackage.substring(newPackage.length()-6)).getBytes(utf8?StandardCharsets.UTF_8:StandardCharsets.UTF_16LE);System.arraycopy(replacement,0,xml,data,replacement.length);}
                }
            }p+=size;
        }
        require(p==xml.length&&matches==1,"Expected one exact manifest package string; found "+matches);return xml;
    }
    static void export(File template,File output,String oldPackage,String newPackage,byte[] program,Map<String,byte[]> workspace,PrivateKey key,Certificate certificate)throws Exception{
        require(program.length>0&&program.length<=1024*1024,"Lisp entry must be 1 byte to 1 MiB");require(!template.getCanonicalFile().equals(output.getCanonicalFile()),"Cannot overwrite running APK");
        File unsigned=File.createTempFile("native-lisp-", ".zip",output.getParentFile());
        try{
            boolean manifest=false,source=false;
            long total=0;require(workspace.size()<=500,"Too many workspace files");for(Map.Entry<String,byte[]> item:workspace.entrySet()){require(item.getKey().matches("(?:[A-Za-z0-9_-][A-Za-z0-9_.-]*/)*[A-Za-z0-9_-][A-Za-z0-9_.-]*\\.(?:lisp|lxs)"),"Invalid workspace path");require(item.getValue().length<=1024*1024,"Workspace file too large");total+=item.getValue().length;}require(total<=16*1024*1024,"Workspace bundle exceeds 16 MiB");
            try(ZipFile zip=new ZipFile(template);CountingOutputStream bytesOut=new CountingOutputStream(new FileOutputStream(unsigned));ZipOutputStream out=new ZipOutputStream(bytesOut)){Enumeration<? extends ZipEntry> entries=zip.entries();while(entries.hasMoreElements()){ZipEntry item=entries.nextElement();String name=item.getName();if(name.startsWith("META-INF/")||name.startsWith("assets/workspace/")||item.isDirectory())continue;byte[] bytes=read(zip.getInputStream(item),64*1024*1024);if(name.equals("AndroidManifest.xml")){bytes=patchManifest(bytes,oldPackage,newPackage);manifest=true;}if(name.equals("assets/studio.lxs")){bytes=program;source=true;}if(workspace.containsKey("ide/studio.lxs")&&name.startsWith("assets/docs/")&&name.endsWith(".lxs")){byte[] edited=workspace.get("src/lib/"+name.substring("assets/docs/".length()));if(edited!=null)bytes=edited;}writeEntry(out,bytesOut,name,bytes);}for(Map.Entry<String,byte[]> item:workspace.entrySet())writeEntry(out,bytesOut,"assets/workspace/"+item.getKey(),item.getValue());}
            require(manifest&&source,"Template lacks required manifest or Lisp entry");sign(unsigned,output,key,certificate);
        }finally{unsigned.delete();}
    }
    /** Rebuild an installed Studio package without changing its code, manifest or identity. */
    static void upgradeStudio(File installed,File output,Map<String,byte[]> replacements)throws IOException{
        Set<String> allowed=new HashSet<>(Arrays.asList("assets/studio.lxs","assets/layout.lxd","assets/native-startup/studio.lxc","assets/studio-upgrade-baseline"));
        require(replacements.keySet().equals(allowed),"Unexpected Studio upgrade payload");
        require(new String(replacements.get("assets/studio-upgrade-baseline"),StandardCharsets.US_ASCII)
            .matches("LAXIS-UPGRADE-1\\n[0-9a-f]{64}\\n(?:[0-9a-f]{40}|[0-9a-f]{64})\\n"),"Invalid update provenance");
        require(!installed.getCanonicalFile().equals(output.getCanonicalFile())&&!output.exists(),"Cannot overwrite an APK");
        Set<String> seen=new HashSet<>();
        long total=0;
        try(ZipFile zip=new ZipFile(installed);CountingOutputStream bytes=new CountingOutputStream(new FileOutputStream(output));ZipOutputStream out=new ZipOutputStream(bytes)){
            Enumeration<? extends ZipEntry> entries=zip.entries();
            while(entries.hasMoreElements()){
                ZipEntry entry=entries.nextElement();String name=entry.getName();
                if(entry.isDirectory()||name.equals("stamp-cert-sha256")||name.startsWith("META-INF/"))continue;
                require(seen.size()<2048&&seen.add(name),"Duplicate or excessive APK entries");
                byte[] contents=replacements.containsKey(name)?replacements.get(name):read(zip.getInputStream(entry),48*1024*1024);
                total+=contents.length;
                require(total<=160L*1024*1024,"Upgrade APK exceeds its content limit");
                int alignment=name.startsWith("lib/")&&name.endsWith(".so")?16384:name.equals("resources.arsc")?4:0;
                writeEntry(out,bytes,name,contents,alignment);
            }
            require(seen.containsAll(allowed)&&seen.contains("AndroidManifest.xml")&&seen.contains("resources.arsc")&&seen.contains("classes.dex"),
                "Installed Studio does not contain a complete native upgrade template");
        }
    }
    private static final class CountingOutputStream extends FilterOutputStream {
        long size;
        CountingOutputStream(OutputStream out){super(out);}
        @Override public void write(int v)throws IOException{out.write(v);size++;}
        @Override public void write(byte[] b,int off,int len)throws IOException{out.write(b,off,len);size+=len;}
    }
    private static void writeEntry(ZipOutputStream out,CountingOutputStream counter,String name,byte[] content)throws IOException{
        writeEntry(out,counter,name,content,name.equals("resources.arsc")?4:0);
    }
    private static void writeEntry(ZipOutputStream out,CountingOutputStream counter,String name,byte[] content,int alignment)throws IOException{
        ZipEntry entry=new ZipEntry(name);entry.setTime(946684800000L);
        if(alignment>0){
            CRC32 crc=new CRC32();crc.update(content);entry.setMethod(ZipEntry.STORED);entry.setSize(content.length);entry.setCompressedSize(content.length);entry.setCrc(crc.getValue());
            int padding=(int)((alignment-(counter.size+34+name.getBytes(StandardCharsets.UTF_8).length)%alignment)%alignment);byte[] extra=new byte[4+padding];extra[0]=(byte)0xfe;extra[1]=(byte)0xca;extra[2]=(byte)padding;extra[3]=(byte)(padding>>>8);entry.setExtra(extra);
        }
        out.putNextEntry(entry);out.write(content);out.closeEntry();
    }
    static void sign(File unsigned,File output,PrivateKey key,Certificate certificate)throws Exception{
        byte[] zip=read(new FileInputStream(unsigned),128*1024*1024);int eocd=-1;
        for(int p=zip.length-22;p>=Math.max(0,zip.length-65557);p--)if(u32(zip,p)==0x06054b50&&p+22+u16(zip,p+20)==zip.length){eocd=p;break;}
        require(eocd>=0&&u16(zip,eocd+4)==0&&u16(zip,eocd+6)==0,"Unsupported ZIP structure");int cd=u32(zip,eocd+16);require(cd>=0&&cd<=eocd&&u32(zip,eocd+12)==eocd-cd,"Invalid ZIP central directory");
        MessageDigest sha=MessageDigest.getInstance("SHA-256");ByteArrayOutputStream chunks=new ByteArrayOutputStream();int count=0;
        int[] starts={0,cd,eocd},ends={cd,eocd,zip.length};for(int i=0;i<3;i++)for(int p=starts[i];p<ends[i];){int n=Math.min(CHUNK,ends[i]-p);sha.update((byte)0xa5);sha.update(le32(n));sha.update(zip,p,n);chunks.write(sha.digest());count++;p+=n;}
        sha.update((byte)0x5a);sha.update(le32(count));byte[] digest=sha.digest(chunks.toByteArray());
        byte[] signedData=join(lp(lp(join(le32(ALG),lp(digest)))),lp(lp(certificate.getEncoded())),lp(new byte[0]));
        Signature signer=Signature.getInstance("SHA256withRSA");signer.initSign(key);signer.update(signedData);byte[] signature=signer.sign();
        byte[] value=lp(lp(join(lp(signedData),lp(lp(join(le32(ALG),lp(signature)))),lp(certificate.getPublicKey().getEncoded()))));
        byte[] pair=join(le64(4L+value.length),le32(V2_ID),value);long size=pair.length+24L;byte[] block=join(le64(size),pair,le64(size),MAGIC);
        require(cd<=Integer.MAX_VALUE-block.length,"APK too large");set32(zip,eocd+16,cd+block.length);
        try(OutputStream out=new FileOutputStream(output)){out.write(zip,0,cd);out.write(block);out.write(zip,cd,zip.length-cd);}
    }
}
