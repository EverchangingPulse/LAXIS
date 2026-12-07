package org.nativelisp.studio;

import java.io.*;
import java.nio.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.*;
import java.util.*;
import java.util.zip.*;

public final class ApkPackagerTest {
    static void check(boolean ok,String name){if(!ok)throw new AssertionError(name);System.out.println("PASS: "+name);}
    static byte[] pool(boolean utf8,String pkg,String label)throws Exception{
        String[] strings={pkg,label,"unrelated"}; ByteArrayOutputStream data=new ByteArrayOutputStream(); int[] offsets=new int[strings.length];
        for(int i=0;i<strings.length;i++){
            offsets[i]=data.size();String s=strings[i];byte[] b=s.getBytes(utf8?StandardCharsets.UTF_8:StandardCharsets.UTF_16LE);
            if(utf8){data.write(s.length());data.write(b.length);data.write(b);data.write(0);}else{data.write(s.length());data.write(0);data.write(b);data.write(0);data.write(0);}
        }
        while(data.size()%4!=0)data.write(0);
        int chunk=28+4*offsets.length+data.size();ByteBuffer xml=ByteBuffer.allocate(8+chunk).order(ByteOrder.LITTLE_ENDIAN);
        xml.putShort((short)3).putShort((short)8).putInt(xml.capacity());xml.putShort((short)1).putShort((short)28).putInt(chunk).putInt(offsets.length).putInt(0).putInt(utf8?256:0).putInt(28+4*offsets.length).putInt(0);
        for(int x:offsets)xml.putInt(x);xml.put(data.toByteArray());return xml.array();
    }
    static void entry(ZipOutputStream zip,String name,byte[] content)throws Exception{zip.putNextEntry(new ZipEntry(name));zip.write(content);zip.closeEntry();}
    static byte[] utf(String value){return value.getBytes(StandardCharsets.UTF_8);}
    public static void main(String[] args)throws Exception{
        Path dir=Path.of(args[0]);KeyStore ks=KeyStore.getInstance("PKCS12");try(InputStream in=Files.newInputStream(dir.resolve("test.p12"))){ks.load(in,"testpass".toCharArray());}
        KeyStore.PrivateKeyEntry key=(KeyStore.PrivateKeyEntry)ks.getEntry("test",new KeyStore.PasswordProtection("testpass".toCharArray()));
        String old="org.nativelisp.studio",pkg="org.nativelisp.test01";
        for(boolean utf8:new boolean[]{true,false}){
            byte[] patched=ApkPackager.patchManifest(pool(utf8,old,"Native Lisp Studio"),old,pkg);
            check(Arrays.equals(patched,pool(utf8,pkg,"Native Lisp test01")),"binary manifest patch "+(utf8?"UTF-8":"UTF-16"));
        }
        try{ApkPackager.patchManifest(pool(true,old,"Native Lisp Studio"),old,"org.nativelisp.longer1");throw new AssertionError("accepted invalid suffix");}catch(IOException expected){check(true,"reject invalid package");}
        try{ApkPackager.patchManifest(pool(true,"unrelated","Native Lisp Studio"),old,pkg);throw new AssertionError("accepted absent package");}catch(IOException expected){check(true,"reject missing package");}
        File template=dir.resolve("template.zip").toFile();try(ZipOutputStream zip=new ZipOutputStream(new FileOutputStream(template))){entry(zip,"AndroidManifest.xml",pool(true,old,"Native Lisp Studio"));entry(zip,"classes.dex",utf("DEX fixture"));entry(zip,"assets/studio.lxs",utf("old source"));entry(zip,"assets/docs/sequence.lxs",utf("old library"));entry(zip,"assets/docs/metaprogramming-roadmap.lxd",utf("data"));entry(zip,"assets/workspace/old.lisp",utf("old file"));entry(zip,"META-INF/OLD.SF",utf("old signature"));entry(zip,"resources.arsc",utf("resource fixture"));byte[] nativeBytes=new byte[2200000];new Random(1234).nextBytes(nativeBytes);entry(zip,"lib/arm64-v8a/liblisp_studio.so",nativeBytes);}
        Map<String,byte[]> files=new LinkedHashMap<>();files.put("src/shared.lisp",utf("(def x 42)"));files.put("ide/studio.lxs",utf("studio route"));files.put("src/lib/sequence.lxs",utf("(def sequence-edited 42)"));byte[] program=utf("(defn dispatch (e a b) 42)");File out=dir.resolve("export.apk").toFile();
        ApkPackager.export(template,out,old,pkg,program,files,key.getPrivateKey(),key.getCertificate());
        try(ZipFile zip=new ZipFile(out)){check(Arrays.equals(zip.getInputStream(zip.getEntry("assets/studio.lxs")).readAllBytes(),program),"entry replacement");check(Arrays.equals(zip.getInputStream(zip.getEntry("assets/docs/sequence.lxs")).readAllBytes(),files.get("src/lib/sequence.lxs")),"edited executable library overlay");check(Arrays.equals(zip.getInputStream(zip.getEntry("assets/docs/metaprogramming-roadmap.lxd")).readAllBytes(),utf("data")),"data asset retained");check(Arrays.equals(zip.getInputStream(zip.getEntry("assets/workspace/src/lib/sequence.lxs")).readAllBytes(),files.get("src/lib/sequence.lxs")),"executable workspace payload");check(Arrays.equals(zip.getInputStream(zip.getEntry("assets/workspace/src/shared.lisp")).readAllBytes(),files.get("src/shared.lisp")),"workspace payload");check(zip.getEntry("META-INF/OLD.SF")==null&&zip.getEntry("assets/workspace/old.lisp")==null,"old signature and workspace removed");check(Arrays.equals(zip.getInputStream(zip.getEntry("AndroidManifest.xml")).readAllBytes(),pool(true,pkg,"Native Lisp test01")),"exported manifest package");check(zip.getEntry("resources.arsc").getMethod()==ZipEntry.STORED,"resources stored");check(zip.getEntry("lib/arm64-v8a/liblisp_studio.so").getSize()==2200000,"runtime retained");}
        try{ApkPackager.export(template,out,old,pkg,program,Map.of("../escape.lisp",utf("unit")),key.getPrivateKey(),key.getCertificate());throw new AssertionError("accepted path traversal");}catch(IOException expected){check(true,"reject traversal");}
    }
}
