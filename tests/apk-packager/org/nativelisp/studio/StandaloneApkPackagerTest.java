package org.nativelisp.studio;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.security.KeyPairGenerator;
import java.security.KeyStore;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;
import java.util.zip.ZipOutputStream;

public final class StandaloneApkPackagerTest {
    private static int checked;
    private static final String MANIFEST="AndroidManifest.xml";
    private static final String DEX="classes.dex";
    private static final String NATIVE="lib/arm64-v8a/liblaxis_app.so";
    private static final String APP="assets/app.lxs";
    private static final String ICON="res/drawable-nodpi-v4/laxis_icon.png";
    private static final String LABEL="Notes for Sardinia 🐋";
    private static final String APP_ID="org.example.notebook.demo42";
    private static final int VERSION_CODE=2057;
    private static final String VERSION_NAME="2.57-beta.4";
    private static final byte[] PROGRAM="; New application\n(+ 19 23)\n".getBytes(StandardCharsets.UTF_8);

    interface Test { void run() throws Exception; }
    private static void same(Object expected,Object actual) {
        if(!java.util.Objects.equals(expected,actual))throw new AssertionError("Expected "+expected+", got "+actual);
        ++checked;
    }
    private static void equalBytes(byte[] expected,byte[] actual) { same(true,Arrays.equals(expected,actual)); }
    private static void rejects(String part,Test test) throws Exception {
        try{test.run();}
        catch(IOException e){
            if(e.getMessage()!=null&&e.getMessage().contains(part)){++checked;return;}
            throw new AssertionError("Expected "+part,e);
        }
        throw new AssertionError("Missing rejection: "+part);
    }
    private static byte[] read(InputStream src)throws IOException {
        try(InputStream in=src;ByteArrayOutputStream contents=new ByteArrayOutputStream()){
            byte[] buffer=new byte[4096];
            for(int n;(n=in.read(buffer))!=-1;)contents.write(buffer,0,n);
            return contents.toByteArray();
        }
    }
    private static void writeZip(Path path,Map<String,byte[]> entries)throws IOException{
        try(ZipOutputStream zip=new ZipOutputStream(Files.newOutputStream(path))){
            for(Map.Entry<String,byte[]> entry:entries.entrySet()){
                zip.putNextEntry(new ZipEntry(entry.getKey()));zip.write(entry.getValue());zip.closeEntry();
            }
        }
    }

    private static Map<String,byte[]> readZip(Path path)throws IOException{
        Map<String,byte[]> entries=new LinkedHashMap<>();
        try(ZipFile zip=new ZipFile(path.toFile())){
            for(ZipEntry entry:Collections.list(zip.entries()))
                entries.put(entry.getName(),read(zip.getInputStream(entry)));
        }
        return entries;
    }

    private static Path alter(Path dir,Map<String,byte[]> original,String name,String entry,byte[] value)throws IOException{
        Map<String,byte[]> modifications=new LinkedHashMap<>(original);
        if(value==null)modifications.remove(entry);else modifications.put(entry,value);
        Path path=dir.resolve(name+".apk");writeZip(path,modifications);return path;
    }

    private static void zipalign(Path apk)throws IOException{
        byte[] zip=Files.readAllBytes(apk);
        ByteBuffer data=ByteBuffer.wrap(zip).order(ByteOrder.LITTLE_ENDIAN);
        int position=0,aligned=0;
        while(position<=zip.length-30&&data.getInt(position)==0x04034b50) {
            int method=Short.toUnsignedInt(data.getShort(position+8));
            // DEFLATE entries use a local descriptor, so use central file
            // metadata for the exact compressed length rather than trusting its local header.
            int nameLength=Short.toUnsignedInt(data.getShort(position+26));
            int extraLength=Short.toUnsignedInt(data.getShort(position+28));
            String name=new String(zip,position+30,nameLength,StandardCharsets.UTF_8);
            int start=position+30+nameLength+extraLength;
            try(ZipFile entries=new ZipFile(apk.toFile())){
                ZipEntry entry=entries.getEntry(name);
                if(name.equals(DEX)||name.equals("resources.arsc")||name.equals(NATIVE)){
                    same(0,method);
                    same(0,start%(name.equals(NATIVE)?16384:4));
                    aligned++;
                }
                boolean descriptor=(Short.toUnsignedInt(data.getShort(position+6))&8)!=0;
                position=start+(int)entry.getCompressedSize()+(descriptor?16:0);
            }
        }
        same(3,aligned);
    }

    /** Re-encode the fixture AAPT manifest's index-equivalent pool as UTF-8. */
    private static byte[] utf8Pool(byte[] original)throws IOException{
        ByteBuffer src=ByteBuffer.wrap(original).order(ByteOrder.LITTLE_ENDIAN);
        int root=8;
        same(1,Short.toUnsignedInt(src.getShort(root)));
        int size=src.getInt(root+4), count=src.getInt(root+8), flags=src.getInt(root+16);
        if((flags&0x100)!=0)return original.clone();
        int start=src.getInt(root+20);
        ByteArrayOutputStream strings=new ByteArrayOutputStream();
        int[] offsets=new int[count];
        for(int i=0;i<count;i++){
            int p=root+start+src.getInt(root+28+4*i);
            int chars=Short.toUnsignedInt(src.getShort(p));
            same(true,chars<128);
            String word=new String(original,p+2,2*chars,StandardCharsets.UTF_16LE);
            byte[] bytes=word.getBytes(StandardCharsets.UTF_8);
            offsets[i]=strings.size();
            strings.write(chars);
            if(bytes.length>=128)strings.write(0x80|bytes.length>>>8);
            strings.write(bytes.length);
            strings.write(bytes);
            strings.write(0);
        }
        while((strings.size()&3)!=0)strings.write(0);
        int poolSize=28+4*count+strings.size();
        ByteBuffer dst=ByteBuffer.allocate(original.length-size+poolSize).order(ByteOrder.LITTLE_ENDIAN);
        dst.putShort((short)3).putShort((short)8).putInt(dst.capacity());
        dst.putShort((short)1).putShort((short)28).putInt(poolSize).putInt(count).putInt(0)
                .putInt(0x100).putInt(28+4*count).putInt(0);
        for(int offset:offsets)dst.putInt(offset);
        dst.put(strings.toByteArray());
        dst.put(original,root+size,original.length-root-size);
        return dst.array();
    }

    public static void main(String[] args)throws Exception{
        if(args.length!=1)throw new IllegalArgumentException("Expected fixture directory with standalone-template.apk, icon.png and fixture.p12");
        Path dir=Paths.get(args[0]);
        Path template=dir.resolve("standalone-template.apk");
        Path signed=dir.resolve("signed-export.apk");
        Path unsigned=dir.resolve("unsigned-utf8-export.apk");
        Path reject=dir.resolve("rejected.apk");
        byte[] icon=Files.readAllBytes(dir.resolve("icon.png"));
        KeyStore store=KeyStore.getInstance("PKCS12");
        try(InputStream in=Files.newInputStream(dir.resolve("fixture.p12"))){store.load(in,"fixturepass".toCharArray());}
        KeyStore.PrivateKeyEntry key=(KeyStore.PrivateKeyEntry)store.getEntry("exportfixture",
                new KeyStore.PasswordProtection("fixturepass".toCharArray()));
        Map<String,byte[]> initial=readZip(template);
        StandaloneApkPackager.Spec spec=new StandaloneApkPackager.Spec(APP_ID,LABEL,VERSION_CODE,VERSION_NAME);
        Map<String,byte[]> assets=new LinkedHashMap<>();
        byte[] payload={0,42,1,-1};
        assets.put("assets/images/diagram.pnm",payload);
        assets.put("assets/README_LOWER.txt".toLowerCase(java.util.Locale.ROOT),new byte[0]);
        StandaloneApkPackager.export(template.toFile(),signed.toFile(),spec,PROGRAM,assets,icon,
                key.getPrivateKey(),key.getCertificate());
        Map<String,byte[]> produced=readZip(signed);
        equalBytes(PROGRAM,produced.get(APP));
        equalBytes(payload,produced.get("assets/project/assets/images/diagram.pnm"));
        same(0,produced.get("assets/project/assets/readme_lower.txt").length);
        equalBytes(initial.get(DEX),produced.get(DEX));
        equalBytes(initial.get(NATIVE),produced.get(NATIVE));
        same(false,Arrays.equals(icon,produced.get(ICON)));
        same(false,new String(produced.get(ICON),StandardCharsets.ISO_8859_1).contains("Comment"));
        same(8,produced.size());
        same(false,produced.containsKey("assets/studio.lxs"));
        same(false,produced.containsKey("lib/arm64-v8a/liblisp_studio.so"));
        same(false,produced.containsKey("assets/app.lxc"));
        zipalign(signed);

        char[] repeated=new char[62];
        Arrays.fill(repeated,'語');
        String multibyteLabel=new String(repeated)+" 🧪";
        String longPackage="io."+String.join("",Collections.nCopies(64,"a"))+"."+String.join("",Collections.nCopies(59,"b"));
        same(127,longPackage.length());
        StandaloneApkPackager.Spec extended=new StandaloneApkPackager.Spec(longPackage,multibyteLabel,Integer.MAX_VALUE,"é∞ version");
        Path utf8=alter(dir,initial,"utf8-template",MANIFEST,utf8Pool(initial.get(MANIFEST)));
        StandaloneApkPackager.export(utf8.toFile(),unsigned.toFile(),extended,PROGRAM,null,null,null);
        Map<String,byte[]> unsignedContents=readZip(unsigned);
        equalBytes(initial.get(ICON),unsignedContents.get(ICON));
        same(6,unsignedContents.size());
        zipalign(unsigned);

        rejects("output already exists",()->StandaloneApkPackager.export(template.toFile(),signed.toFile(),spec,PROGRAM,null,null,null));
        rejects("overwrite",()->StandaloneApkPackager.export(template.toFile(),template.toFile(),spec,PROGRAM,null,null,null));
        rejects("reserved",()->new StandaloneApkPackager.Spec("org.nativelisp.studio",LABEL,1,"1"));
        rejects("reserved",()->new StandaloneApkPackager.Spec("com.android.clone",LABEL,1,"1"));
        rejects("dotted",()->new StandaloneApkPackager.Spec("invalid-id",LABEL,1,"1"));
        rejects("positive",()->new StandaloneApkPackager.Spec(APP_ID,LABEL,0,"1"));
        rejects("control character",()->new StandaloneApkPackager.Spec(APP_ID,"\nname",1,"1"));
        rejects("signing key",()->StandaloneApkPackager.export(
                template.toFile(),reject.toFile(),spec,PROGRAM,null,
                KeyPairGenerator.getInstance("RSA").generateKeyPair().getPrivate(),key.getCertificate()));
        rejects("NUL",()->StandaloneApkPackager.export(template.toFile(),reject.toFile(),spec,new byte[]{65,0,66},null,null,null));
        rejects("Input length",()->StandaloneApkPackager.export(template.toFile(),reject.toFile(),spec,new byte[]{(byte)0xff},null,null,null));
        rejects("256 KiB",()->StandaloneApkPackager.export(template.toFile(),reject.toFile(),spec,new byte[256*1024+1],null,null,null));
        rejects("supported files",()->StandaloneApkPackager.export(template.toFile(),reject.toFile(),spec,PROGRAM,
                Collections.singletonMap("assets/../escape.txt",payload),null,null,null));
        rejects("supported files",()->StandaloneApkPackager.export(template.toFile(),reject.toFile(),spec,PROGRAM,
                Collections.singletonMap("src/main.lxs",payload),null,null,null));
        rejects("supported files",()->StandaloneApkPackager.export(template.toFile(),reject.toFile(),spec,PROGRAM,
                Collections.singletonMap("assets/.env",payload),null,null,null));
        Map<String,byte[]> conflict=new LinkedHashMap<>();
        conflict.put("assets/data.txt",payload);conflict.put("assets/data.txt/image.png",payload);
        rejects("conflicting asset",()->StandaloneApkPackager.export(template.toFile(),reject.toFile(),spec,PROGRAM,
                conflict,null,null,null));
        byte[] badPng=icon.clone();badPng[25]^=1;
        rejects("PNG checksum",()->StandaloneApkPackager.export(template.toFile(),reject.toFile(),spec,PROGRAM,badPng,null,null));
        Path dirty=alter(dir,initial,"studio-clone","assets/studio.lxs",PROGRAM);
        rejects("Unexpected",()->StandaloneApkPackager.export(dirty.toFile(),reject.toFile(),spec,PROGRAM,null,null,null));
        Path missing=alter(dir,initial,"incomplete",NATIVE,null);
        rejects("Incomplete",()->StandaloneApkPackager.export(missing.toFile(),reject.toFile(),spec,PROGRAM,null,null,null));
        byte[] corruptedDex=initial.get(DEX).clone();corruptedDex[12]^=1;
        Path wrongDex=alter(dir,initial,"wrong-dex",DEX,corruptedDex);
        rejects("DEX integrity",()->StandaloneApkPackager.export(wrongDex.toFile(),reject.toFile(),spec,PROGRAM,null,null,null));
        byte[] flat=initial.get(NATIVE).clone();ByteBuffer nativeBytes=ByteBuffer.wrap(flat).order(ByteOrder.LITTLE_ENDIAN);
        int ph=(int)nativeBytes.getLong(32);
        for(int i=0;i<Short.toUnsignedInt(nativeBytes.getShort(56));i++){
            int p=ph+i*56;if(nativeBytes.getInt(p)==1){nativeBytes.putLong(p+48,4096);break;}
        }
        Path flatNative=alter(dir,initial,"unaligned-native",NATIVE,flat);
        rejects("16 KiB",()->StandaloneApkPackager.export(flatNative.toFile(),reject.toFile(),spec,PROGRAM,null,null,null));
        Path extraPermission=dir.resolve("with-permission-manifest.bin");
        if(Files.exists(extraPermission)){
            Path badManifest=alter(dir,initial,"permission-template",MANIFEST,Files.readAllBytes(extraPermission));
            rejects("permission-free",()->StandaloneApkPackager.export(badManifest.toFile(),reject.toFile(),spec,PROGRAM,null,null,null));
        }
        Path namedNative=dir.resolve("native-app-export.apk");
        byte[] trailer="disposable exact-source trailer placeholder".getBytes(StandardCharsets.US_ASCII);
        byte[] envelope=ByteBuffer.allocate(20+trailer.length).order(ByteOrder.LITTLE_ENDIAN)
                .put("LAXAOT1\n".getBytes(StandardCharsets.US_ASCII)).putInt(1).putInt(0).putInt(0)
                .put(trailer).array();
        // Packaging preserves the suffix verbatim; companion integrity is checked by the runtime.
        StandaloneApkPackager.export(template.toFile(),namedNative.toFile(),spec,PROGRAM,envelope,
                assets,icon,key.getPrivateKey(),key.getCertificate());
        Map<String,byte[]> nativeContents=readZip(namedNative);
        equalBytes(PROGRAM,nativeContents.get(APP));
        equalBytes(envelope,nativeContents.get("assets/app.lxc"));
        same(produced.size()+1,nativeContents.size());
        same(false,nativeContents.containsKey("assets/project/assets/app.lxc"));
        zipalign(namedNative);
        rejects("size bounds",()->StandaloneApkPackager.export(template.toFile(),reject.toFile(),spec,PROGRAM,
                new byte[1],assets,null,null,null));
        rejects("not a bounded",()->StandaloneApkPackager.export(template.toFile(),reject.toFile(),spec,PROGRAM,
                new byte[20],assets,null,null,null));
        byte[] badUnits=envelope.clone();
        badUnits[8]=0;
        rejects("unit directory",()->StandaloneApkPackager.export(template.toFile(),reject.toFile(),spec,PROGRAM,
                badUnits,assets,null,null,null));
        byte[] oversized=Arrays.copyOf(envelope,4*1024*1024+1);
        rejects("size bounds",()->StandaloneApkPackager.export(template.toFile(),reject.toFile(),spec,PROGRAM,
                oversized,assets,null,null,null));
        byte[] v2=envelope.clone();
        v2[6]='2';
        Path v2Export=dir.resolve("native-app-v2-export.apk");
        StandaloneApkPackager.export(template.toFile(),v2Export.toFile(),spec,PROGRAM,v2,assets,null,null,null);
        equalBytes(v2,readZip(v2Export).get("assets/app.lxc"));
        Path poisoned=alter(dir,initial,"precompiled-template","assets/app.lxc",envelope);
        rejects("Unexpected",()->StandaloneApkPackager.export(poisoned.toFile(),reject.toFile(),spec,PROGRAM,
                envelope,assets,null,null,null));
        same(false,Files.exists(reject));
        try(java.util.stream.Stream<Path> children=Files.list(dir)){
            same(0L,children.filter(p->p.getFileName().toString().startsWith(".laxis-")).count());
        }
        System.out.println("Standalone APK packaging: "+checked+" assertions passed");
    }
}
