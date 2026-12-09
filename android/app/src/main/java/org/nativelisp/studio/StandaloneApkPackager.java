package org.nativelisp.studio;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.ByteBuffer;
import java.nio.charset.CodingErrorAction;
import java.nio.charset.StandardCharsets;
import java.nio.channels.FileChannel;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.nio.file.StandardOpenOption;
import java.security.MessageDigest;
import java.security.PrivateKey;
import java.security.Signature;
import java.security.cert.Certificate;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.Enumeration;
import java.util.HashMap;
import java.util.HashSet;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;
import java.util.regex.Pattern;
import java.util.zip.Adler32;
import java.util.zip.CRC32;
import java.util.zip.DataFormatException;
import java.util.zip.Inflater;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;
import java.util.zip.ZipOutputStream;

/** Builds a permission-free APK from Studio's dedicated, embedded runtime template. */
final class StandaloneApkPackager {
    static final String TEMPLATE_ASSET = "apk-template/laxis-runtime.apk";
    static final String TEMPLATE_PACKAGE = "org.nativelisp.laxis.template";
    static final String TEMPLATE_LABEL = "LAXIS_EXPORT_LABEL";
    static final String TEMPLATE_VERSION = "LAXIS_EXPORT_VERSION";
    static final String LAUNCHER = "org.nativelisp.app.LaxisAppActivity";
    static final String APP_SOURCE = "assets/app.lxs";
    static final String APP_NATIVE = "assets/app.lxc";
    static final String NATIVE_LIB = "lib/arm64-v8a/liblaxis_app.so";
    static final int MAX_SOURCE_BYTES = 256 * 1024;
    private static final String MANIFEST = "AndroidManifest.xml", DEX = "classes.dex", RESOURCES = "resources.arsc";
    private static final String ICON = "res/drawable-nodpi-v4/laxis_icon.png";
    private static final String ICON_PLAIN = "res/drawable-nodpi/laxis_icon.png";
    private static final String PROJECT_ASSETS = "assets/project/";
    private static final int MAX_ICON = 1024 * 1024, MAX_ASSET = 1024 * 1024, MAX_ASSETS = 128;
    private static final int MAX_PROJECT_BYTES = 8 * 1024 * 1024, MAX_NATIVE = 40 * 1024 * 1024;
    private static final int MAX_APP_IMAGE = 4 * 1024 * 1024;
    private static final byte[] AOT1 = "LAXAOT1\n".getBytes(StandardCharsets.US_ASCII),
            AOT2 = "LAXAOT2\n".getBytes(StandardCharsets.US_ASCII);
    private static final int MAX_DEX = 8 * 1024 * 1024, MAX_TEMPLATE = 56 * 1024 * 1024;
    private static final int MAX_METADATA = 128 * 1024, ELF_ALIGNMENT = 16 * 1024;
    private static final int XML = 3, POOL = 1, TABLE = 2, PACKAGE = 0x0200;
    private static final int TYPE_SPEC = 0x0202, TYPE = 0x0201, XML_MAP = 0x0180;
    private static final int NS_START = 0x0100, NS_END = 0x0101, NODE_START = 0x0102, NODE_END = 0x0103;
    private static final int STRING = 3, REFERENCE = 1, INT = 0x10, BOOLEAN = 0x12, ABSENT = -1;
    private static final String ANDROID_URI = "http://schemas.android.com/apk/res/android";
    private static final int ICON_ID = 0x7f010000;
    private static final Pattern PACKAGE_ID = Pattern.compile("[A-Za-z][A-Za-z0-9_]*(?:\\.[A-Za-z][A-Za-z0-9_]*)+");
    private static final Pattern RESOURCE_PATH = Pattern.compile(
            "assets/(?:[a-z0-9][a-z0-9_.-]*/)*[a-z0-9][a-z0-9_.-]*\\.(png|jpg|jpeg|webp|pnm|ppm|txt|json|lxd|csv|wav|ogg)");
    private static final byte[] PNG = {(byte)137,80,78,71,13,10,26,10};
    private static final Set<String> TEMPLATE_FILES = new HashSet<>(Arrays.asList(
            MANIFEST,DEX,RESOURCES,ICON,ICON_PLAIN,APP_SOURCE,NATIVE_LIB));

    static final class Spec {
        final String applicationId,label,versionName;
        final int versionCode;
        Spec(String applicationId,String label,int versionCode,String versionName) throws IOException {
            require(applicationId!=null&&applicationId.length()<=127&&PACKAGE_ID.matcher(applicationId).matches(),
                    "Use a dotted Android application ID of at most 127 ASCII characters");
            String id=applicationId.toLowerCase(java.util.Locale.ROOT);
            require(!inNamespace(id,TEMPLATE_PACKAGE)&&!inNamespace(id,"org.nativelisp.template")&&
                    !inNamespace(id,"org.nativelisp.studio")&&!inNamespace(id,"android")&&
                    !inNamespace(id,"com.android")&&!inNamespace(id,"com.google.android")&&!inNamespace(id,"androidx"),
                    "Choose an application ID outside the reserved Android and Studio namespaces");
            require(versionCode>0,"Android versionCode must be positive");
            checkText(label,96,"Application label");
            checkText(versionName,64,"Version name");
            this.applicationId=applicationId; this.label=label;
            this.versionCode=versionCode; this.versionName=versionName;
        }

        private static boolean inNamespace(String id,String prefix){return id.equals(prefix)||id.startsWith(prefix+".");}
    }

    private static void checkText(String value,int limit,String name) throws IOException {
        require(value!=null&&!value.trim().isEmpty()&&value.length()<=limit,
                name+" must contain 1 to "+limit+" characters");
        for(int offset=0;offset<value.length();){
            int cp=value.codePointAt(offset);
            offset+=Character.charCount(cp);
            int kind=Character.getType(cp);
            require(!Character.isISOControl(cp)&&kind!=Character.SURROGATE&&kind!=Character.FORMAT&&
                    kind!=Character.LINE_SEPARATOR&&kind!=Character.PARAGRAPH_SEPARATOR,
                    name+" contains an unsupported control character");
        }
    }

    static void export(File template,File output,Spec spec,byte[] source,byte[] iconPng,
                       PrivateKey key,Certificate certificate) throws Exception {
        export(template,output,spec,source,Collections.emptyMap(),iconPng,key,certificate);
    }

    /** A null key/certificate pair writes an unsigned APK; the caller owns the signing identity. */
    static void export(File template,File output,Spec spec,byte[] source,Map<String,byte[]> assets,byte[] iconPng,
                       PrivateKey key,Certificate certificate) throws Exception {
        export(template,output,spec,source,null,assets,iconPng,key,certificate);
    }

    /** Package an already-verified image alongside the exact companion source; the runtime revalidates the pair. */
    static void export(File template,File output,Spec spec,byte[] source,byte[] compiledApp,
                       Map<String,byte[]> assets,byte[] iconPng,PrivateKey key,Certificate certificate) throws Exception {
        require(template!=null&&output!=null&&spec!=null,"Missing standalone APK inputs");
        require((key==null)==(certificate==null),"Supply both the APK signing key and certificate, or neither");
        require(source!=null&&source.length>0&&source.length<=MAX_SOURCE_BYTES,
                "Standalone LAXIS source must be 1 byte to 256 KiB");
        byte[] sourceSnapshot=source.clone();
        decode(sourceSnapshot,0,sourceSnapshot.length,true);
        for(byte b:sourceSnapshot)require(b!=0,"Standalone LAXIS source cannot contain NUL bytes");
        byte[] image=compiledApp==null?null:checkedImage(compiledApp);
        Map<String,byte[]> snapshots=assetSnapshots(assets);
        byte[] replacementIcon=iconPng==null?null:checkedPng(iconPng.clone());
        if(key!=null)checkSigner(key,certificate);
        Path target=output.toPath().toAbsolutePath().normalize();
        Path directory=target.getParent();
        require(directory!=null&&Files.isDirectory(directory,LinkOption.NOFOLLOW_LINKS),"APK output directory is missing");
        require(!template.getCanonicalFile().equals(output.getCanonicalFile()),"Cannot overwrite the app template");
        require(Files.notExists(target,LinkOption.NOFOLLOW_LINKS),"APK output already exists");
        require(Files.isRegularFile(template.toPath(),LinkOption.NOFOLLOW_LINKS)&&template.length()<=MAX_TEMPLATE,
                "Missing, oversized or nonregular standalone APK template");
        Path unsigned=Files.createTempFile(directory,".laxis-unsigned-",".tmp");
        Path signed=null;
        try {
            build(template,unsigned,spec,sourceSnapshot,image,snapshots,replacementIcon);
            Path completed=unsigned;
            if(key!=null){
                signed=Files.createTempFile(directory,".laxis-signed-",".tmp");
                ApkPackager.sign(unsigned.toFile(),signed.toFile(),key,certificate);
                completed=signed;
            }
            publish(completed,target);
        } finally {
            if(signed!=null)Files.deleteIfExists(signed);
            Files.deleteIfExists(unsigned);
        }
    }

    private static void checkSigner(PrivateKey key,Certificate cert) throws Exception {
        require("RSA".equalsIgnoreCase(key.getAlgorithm())&&"RSA".equalsIgnoreCase(cert.getPublicKey().getAlgorithm()),
                "The local APK signer requires a matching RSA key and certificate");
        byte[] probe="LAXIS standalone signing identity".getBytes(StandardCharsets.US_ASCII);
        Signature signature=Signature.getInstance("SHA256withRSA");
        signature.initSign(key);
        signature.update(probe);
        byte[] test=signature.sign();
        signature.initVerify(cert.getPublicKey());
        signature.update(probe);
        final boolean matches;
        try{matches=signature.verify(test);}
        catch(java.security.SignatureException mismatch){
            throw new IOException("The APK signing key does not match the certificate",mismatch);
        }
        require(matches,"The APK signing key does not match the certificate");
    }

    private static Map<String,byte[]> assetSnapshots(Map<String,byte[]> inputs) throws IOException {
        require(inputs!=null&&inputs.size()<=MAX_ASSETS,"Too many standalone project assets");
        Map<String,byte[]> files=new TreeMap<>();
        long total=0;
        for(Map.Entry<String,byte[]> item:inputs.entrySet()){
            String path=item.getKey();
            byte[] data=item.getValue();
            require(path!=null&&path.length()<=240&&RESOURCE_PATH.matcher(path).matches(),
                    "Standalone assets must be explicitly selected supported files under assets/");
            for(String segment:path.split("/"))require(!segment.equals(".")&&!segment.equals("..")&&
                    segment.length()<=80&&!segment.endsWith("."),"Invalid standalone asset path");
            require(data!=null&&data.length<=MAX_ASSET,"Standalone asset exceeds 1 MiB");
            total+=data.length;
            require(total<=MAX_PROJECT_BYTES,"Standalone project assets exceed 8 MiB");
            files.put(path,data.clone());
        }
        for(String path:files.keySet()){
            int slash=path.indexOf('/');
            while(slash>=0){
                require(!files.containsKey(path.substring(0,slash)),"Standalone project contains conflicting asset paths");
                slash=path.indexOf('/',slash+1);
            }
        }
        return files;
    }

    private static byte[] checkedImage(byte[] compiledApp) throws IOException {
        require(compiledApp.length>=20&&compiledApp.length<=MAX_APP_IMAGE,"Native app image is outside its size bounds");
        byte[] image=compiledApp.clone();
        // The native runner validates the directory and exact-source trailer,
        // then enforces the raw LAXAOT version's own bound after stripping it.
        require(startsWith(image,AOT1)||startsWith(image,AOT2),
                "Native app image is not a bounded LAXAOT1/LAXAOT2 artifact");
        int units=u32(image,8);
        require(units>=1&&units<=128&&units<=(image.length-12)/8,"Native app image has an invalid unit directory");
        return image;
    }

    private static void build(File template,Path output,Spec spec,byte[] source,byte[] image,
                              Map<String,byte[]> assets,byte[] icon) throws Exception {
        try(ZipFile apk=new ZipFile(template)){
            Map<String,ZipEntry> entries=new LinkedHashMap<>();
            Enumeration<? extends ZipEntry> files=apk.entries();
            while(files.hasMoreElements()){
                ZipEntry entry=files.nextElement();
                require(!entry.isDirectory()&&TEMPLATE_FILES.contains(entry.getName())&&
                        entries.put(entry.getName(),entry)==null,"Unexpected or duplicate entry in standalone APK template");
            }
            String iconPath=entries.containsKey(ICON)?ICON:ICON_PLAIN;
            require(entries.size()==6&&entries.containsKey(MANIFEST)&&entries.containsKey(DEX)&&
                    entries.containsKey(RESOURCES)&&entries.containsKey(NATIVE_LIB)&&entries.containsKey(APP_SOURCE)&&
                    entries.containsKey(iconPath),"Incomplete standalone runtime APK (manifest, DEX, resources, icon, source or ARM64 library)");
            byte[] manifest=patchManifest(read(apk,entries.get(MANIFEST),MAX_METADATA),spec);
            byte[] resources=patchResources(read(apk,entries.get(RESOURCES),MAX_METADATA),spec,iconPath);
            byte[] dex=read(apk,entries.get(DEX),MAX_DEX);
            checkDex(dex);
            byte[] nativeCode=read(apk,entries.get(NATIVE_LIB),MAX_NATIVE);
            checkNative(nativeCode);
            byte[] templateIcon=read(apk,entries.get(iconPath),MAX_ICON);
            require(startsWith(templateIcon,PNG),"Template icon is not a PNG");
            byte[] placeholder=read(apk,entries.get(APP_SOURCE),MAX_SOURCE_BYTES);
            require(placeholder.length!=0,"Standalone runtime source placeholder is empty");
            try(Counted bytes=new Counted(Files.newOutputStream(output)); ZipOutputStream out=new ZipOutputStream(bytes)){
                put(out,bytes,MANIFEST,manifest,0);
                put(out,bytes,DEX,dex,4);
                put(out,bytes,RESOURCES,resources,4);
                put(out,bytes,iconPath,icon==null?templateIcon:icon,0);
                put(out,bytes,NATIVE_LIB,nativeCode,ELF_ALIGNMENT);
                put(out,bytes,APP_SOURCE,source,0);
                if(image!=null)put(out,bytes,APP_NATIVE,image,0);
                for(Map.Entry<String,byte[]> entry:assets.entrySet())
                    put(out,bytes,PROJECT_ASSETS+entry.getKey(),entry.getValue(),0);
            }
        }
    }

    private static byte[] read(ZipFile zip,ZipEntry item,int max) throws IOException {
        long size=item.getSize();
        require(size>=0&&size<=max,"Standalone APK entry exceeds its size bound");
        try(InputStream in=zip.getInputStream(item)){
            byte[] bytes=new byte[(int)size];
            int pos=0;
            while(pos<bytes.length){
                int n=in.read(bytes,pos,bytes.length-pos);
                require(n>0,"Truncated standalone APK entry");
                pos+=n;
            }
            require(in.read()==-1,"Standalone APK entry exceeds its declared size");
            CRC32 crc=new CRC32();
            crc.update(bytes);
            require(crc.getValue()==item.getCrc(),"Standalone APK entry checksum failed");
            return bytes;
        }
    }

    private static final class Counted extends OutputStream {
        final OutputStream target; long size;
        Counted(OutputStream target){this.target=target;}
        @Override public void write(int content)throws IOException{target.write(content);size++;}
        @Override public void write(byte[] buffer,int offset,int length)throws IOException{
            target.write(buffer,offset,length);size+=length;
        }
        @Override public void close()throws IOException{target.close();}
    }

    private static void put(ZipOutputStream out,Counted bytes,String name,byte[] content,int alignment) throws IOException {
        ZipEntry entry=new ZipEntry(name);
        entry.setTime(946684800000L);
        if(alignment!=0){
            CRC32 crc=new CRC32();crc.update(content);
            entry.setMethod(ZipEntry.STORED); entry.setSize(content.length); entry.setCompressedSize(content.leng