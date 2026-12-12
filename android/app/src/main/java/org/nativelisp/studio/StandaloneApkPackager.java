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
    static final String LINKED_PROFILE = "assets/laxis-linked";
    private static final byte[] LINKED_PROFILE_BYTES = "LAXIS-LINKED-APP-1\n".getBytes(StandardCharsets.US_ASCII);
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
            MANIFEST,DEX,RESOURCES,ICON,ICON_PLAIN,APP_SOURCE,NATIVE_LIB,LINKED_PROFILE));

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
        exportTemplate(template,output,spec,sourceSnapshot,image,null,assets,iconPng,key,certificate);
    }

    /** Package a build-owned linked template. The build supplies the approved
     * digest separately; the template must not contribute executable source. */
    static void exportLinked(File template,File output,Spec spec,byte[] approvedLibrarySha256,
                             Map<String,byte[]> assets,byte[] iconPng,PrivateKey key,
                             Certificate certificate) throws Exception {
        require(approvedLibrarySha256!=null&&approvedLibrarySha256.length==32,
                "A verified linked app library SHA-256 is required");
        exportTemplate(template,output,spec,null,null,approvedLibrarySha256.clone(),assets,iconPng,key,certificate);
    }

    private static void exportTemplate(File template,File output,Spec spec,byte[] sourceSnapshot,
                                       byte[] image,byte[] linkedDigest,Map<String,byte[]> assets,
                                       byte[] iconPng,PrivateKey key,Certificate certificate) throws Exception {
        require(template!=null&&output!=null&&spec!=null,"Missing standalone APK inputs");
        require((key==null)==(certificate==null),"Supply both the APK signing key and certificate, or neither");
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
            build(template,unsigned,spec,sourceSnapshot,image,linkedDigest,snapshots,replacementIcon);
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

    static void checkSigner(PrivateKey key,Certificate cert) throws Exception {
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
                              byte[] linkedDigest,Map<String,byte[]> assets,byte[] icon) throws Exception {
        final boolean linked=linkedDigest!=null;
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
                    entries.containsKey(RESOURCES)&&entries.containsKey(NATIVE_LIB)&&
                    entries.containsKey(linked?LINKED_PROFILE:APP_SOURCE)&&
                    !entries.containsKey(linked?APP_SOURCE:LINKED_PROFILE)&&entries.containsKey(iconPath),
                    "Incomplete or incompatible standalone runtime APK (manifest, DEX, resources, icon, profile or ARM64 library)");
            byte[] manifest=patchManifest(read(apk,entries.get(MANIFEST),MAX_METADATA),spec);
            byte[] resources=patchResources(read(apk,entries.get(RESOURCES),MAX_METADATA),spec,iconPath);
            byte[] dex=read(apk,entries.get(DEX),MAX_DEX);
            checkDex(dex);
            byte[] nativeCode=read(apk,entries.get(NATIVE_LIB),MAX_NATIVE);
            checkNative(nativeCode);
            byte[] templateIcon=read(apk,entries.get(iconPath),MAX_ICON);
            require(startsWith(templateIcon,PNG),"Template icon is not a PNG");
            if(linked) {
                byte[] profile=read(apk,entries.get(LINKED_PROFILE),LINKED_PROFILE_BYTES.length);
                require(Arrays.equals(profile,LINKED_PROFILE_BYTES),"Invalid linked standalone profile");
                require(MessageDigest.isEqual(linkedDigest,MessageDigest.getInstance("SHA-256").digest(nativeCode)),
                        "Linked app library differs from the verified build");
            } else {
                byte[] placeholder=read(apk,entries.get(APP_SOURCE),MAX_SOURCE_BYTES);
                require(placeholder.length!=0,"Standalone runtime source placeholder is empty");
            }
            try(Counted bytes=new Counted(Files.newOutputStream(output)); ZipOutputStream out=new ZipOutputStream(bytes)){
                put(out,bytes,MANIFEST,manifest,0);
                put(out,bytes,DEX,dex,4);
                put(out,bytes,RESOURCES,resources,4);
                put(out,bytes,iconPath,icon==null?templateIcon:icon,0);
                put(out,bytes,NATIVE_LIB,nativeCode,ELF_ALIGNMENT);
                if(linked)put(out,bytes,LINKED_PROFILE,LINKED_PROFILE_BYTES,0);
                else {
                    put(out,bytes,APP_SOURCE,source,0);
                    if(image!=null)put(out,bytes,APP_NATIVE,image,0);
                }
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
            entry.setMethod(ZipEntry.STORED); entry.setSize(content.length); entry.setCompressedSize(content.length);
            entry.setCrc(crc.getValue());
            int pad=(int)((-(bytes.size+30+name.length()))&(alignment-1));
            if(pad!=0){
                if(pad<4)pad+=alignment;
                byte[] extra=new byte[pad];
                set16(extra,0,0xcafe); set16(extra,2,pad-4);
                entry.setExtra(extra);
            }
        }
        out.putNextEntry(entry); out.write(content); out.closeEntry();
    }

    private static void publish(Path completed,Path target) throws IOException {
        // CREATE_NEW is no-clobber on emulated Android storage as well as on
        // ext4. The UI only offers the file once this copy and fsync finish.
        boolean created=false;
        try(InputStream in=Files.newInputStream(completed)){
            try(FileChannel out=FileChannel.open(target,StandardOpenOption.CREATE_NEW,StandardOpenOption.WRITE,
                    LinkOption.NOFOLLOW_LINKS)){
                created=true;
                byte[] buffer=new byte[65536];
                for(int n;(n=in.read(buffer))!=-1;){
                    ByteBuffer chunk=ByteBuffer.wrap(buffer,0,n);
                    while(chunk.hasRemaining())out.write(chunk);
                }
                out.force(true);
            }
        } catch(IOException failure) {
            if(created)try{Files.deleteIfExists(target);}catch(IOException cleanup){failure.addSuppressed(cleanup);}
            throw failure;
        }
    }

    private static void checkDex(byte[] bytes) throws Exception {
        require(bytes.length>=112&&bytes[0]=='d'&&bytes[1]=='e'&&bytes[2]=='x'&&bytes[3]=='\n'&&bytes[7]==0&&
                new String(bytes,4,3,StandardCharsets.US_ASCII).matches("03[5-9]|04[01]")&&
                u32(bytes,32)==bytes.length&&u32(bytes,36)>=112&&u32(bytes,36)<=bytes.length&&
                u32(bytes,40)==0x12345678,"Standalone template does not have a standard DEX header");
        MessageDigest sha=MessageDigest.getInstance("SHA-1");
        sha.update(bytes,32,bytes.length-32);
        Adler32 adler=new Adler32();
        adler.update(bytes,12,bytes.length-12);
        require(Arrays.equals(sha.digest(),Arrays.copyOfRange(bytes,12,32))&&
                (int)adler.getValue()==u32(bytes,8),"Standalone DEX integrity check failed");
    }

    private static void checkNative(byte[] bytes) throws IOException {
        require(bytes.length>=64&&bytes[0]==0x7f&&bytes[1]=='E'&&bytes[2]=='L'&&bytes[3]=='F'&&
                bytes[4]==2&&bytes[5]==1&&bytes[6]==1&&u16(bytes,16)==3&&u16(bytes,18)==183&&u32(bytes,20)==1,
                "Standalone native template is not an ARM64 shared library");
        long table=u64(bytes,32);
        int layout=u16(bytes,54),count=u16(bytes,56),loads=0;
        require(table>=64&&table<=bytes.length&&layout==56&&count>0&&count<=512&&table+layout*(long)count<=bytes.length,
                "Invalid ELF program table");
        for(int i=0;i<count;i++){
            int p=(int)table+i*layout;
            if(u32(bytes,p)!=1)continue;
            loads++;
            long file=u64(bytes,p+8),address=u64(bytes,p+16),size=u64(bytes,p+32),memory=u64(bytes,p+40),align=u64(bytes,p+48);
            require(file>=0&&size>=0&&memory>=size&&file<=bytes.length&&size<=bytes.length-file&&
                    align>=ELF_ALIGNMENT&&(align&(align-1))==0&&(file&(align-1))==(address&(align-1)),
                    "Standalone template's ARM64 load segment is not compatible with Android's 16 KiB pages");
        }
        require(loads>0,"Standalone ARM64 template has no loadable segments");
    }

    private static final class Chunk {
        final int p,type,header,size,end;
        Chunk(byte[] bytes,int p,int limit) throws IOException {
            require(p>=0&&p<=limit-8&&limit<=bytes.length,"Truncated Android binary resource chunk");
            this.p=p;type=u16(bytes,p);header=u16(bytes,p+2);size=u32(bytes,p+4);
            require(header>=8&&header<=size&&size<=limit-p&&(size&3)==0,"Invalid Android binary resource chunk");
            end=p+size;
        }
    }

    private static final class Strings {
        final Chunk chunk;
        final boolean utf8;
        final List<String> values;
        Strings(byte[] bytes,Chunk chunk) throws IOException {
            this.chunk=chunk;
            int p=chunk.p;
            require(chunk.type==POOL&&chunk.header==28,"Invalid Android string pool header");
            int count=u32(bytes,p+8),styles=u32(bytes,p+12),flags=u32(bytes,p+16);
            int start=u32(bytes,p+20),styleOffset=u32(bytes,p+24);
            require(count>=0&&count<=1024&&styles==0&&styleOffset==0&&(flags&~0x101)==0&&
                    start>=28+4*count&&start<=chunk.size,"Unsupported or malformed Android string pool");
            utf8=(flags&0x100)!=0;
            values=new ArrayList<>(count);
            for(int i=0;i<count;i++){
                int offset=u32(bytes,p+28+i*4);
                require(offset>=0&&offset<chunk.size-start,"Invalid Android string offset");
                int[] next={p+start+offset};
                int chars=readLength(bytes,next,chunk.end,utf8);
                int length=utf8?readLength(bytes,next,chunk.end,true):checkedMultiply(chars,2);
                int terminator=utf8?1:2;
                require(length>=0&&next[0]<=chunk.end-terminator&&length<=chunk.end-next[0]-terminator,
                        "Truncated Android string");
                int end=next[0]+length;
                require(bytes[end]==0&&(utf8||bytes[end+1]==0),"Invalid Android string terminator");
                String value=decode(bytes,next[0],length,utf8);
                require(chars==value.length()&&value.indexOf('\0')<0,"Invalid Android string length");
                values.add(value);
            }
        }

        String value(int index) throws IOException {
            require(index>=0&&index<values.size(),"Invalid Android string index");
            return values.get(index);
        }

        void replace(int index,String oldValue,String replacement) throws IOException {
            require(oldValue.equals(value(index)),"Unexpected Android manifest sentinel");
            values.set(index,replacement);
        }

        byte[] encode() throws IOException {
            ByteArrayOutputStream content=new ByteArrayOutputStream();
            int[] offsets=new int[values.size()];
            for(int i=0;i<values.size();i++){
                String value=values.get(i);
                byte[] data=value.getBytes(utf8?StandardCharsets.UTF_8:StandardCharsets.UTF_16LE);
                offsets[i]=content.size();
                writeLength(content,value.length(),utf8);
                if(utf8)writeLength(content,data.length,true);
                content.write(data); content.write(0);
                if(!utf8)content.write(0);
            }
            while((content.size()&3)!=0)content.write(0);
            byte[] output=new byte[28+offsets.length*4+content.size()];
            set16(output,0,POOL);set16(output,2,28);set32(output,4,output.length);
            set32(output,8,values.size());set32(output,16,utf8?0x100:0);
            set32(output,20,28+offsets.length*4);
            for(int i=0;i<offsets.length;i++)set32(output,28+i*4,offsets[i]);
            System.arraycopy(content.toByteArray(),0,output,28+offsets.length*4,content.size());
            return output;
        }
    }

    private static final class Attribute {
        final int p,type,data,raw;
        final String name;
        Attribute(byte[] xml,int p,String name)throws IOException{
            this.p=p;this.name=name;raw=u32(xml,p+8);
            require(u16(xml,p+12)==8&&xml[p+14]==0,"Invalid binary manifest attribute");
            type=xml[p+15]&255;data=u32(xml,p+16);
        }

        String text(Strings pool) throws IOException{
            require(type==STRING&&(raw==ABSENT||raw==data),"Manifest requires a literal string for "+name);
            return pool.value(data);
        }

        int integer(Strings pool)throws IOException{
            require(type==INT&&(raw==ABSENT||Integer.toString(data).equals(pool.value(raw))),
                    "Manifest requires a decimal integer for "+name);
            return data;
        }

        void bool(Strings pool,boolean expected)throws IOException{
            require(type==BOOLEAN&&data==(expected?-1:0)&&(raw==ABSENT||Boolean.toString(expected).equals(pool.value(raw))),
                    "Standalone manifest requires "+name+"="+expected);
        }
    }

    static byte[] patchManifest(byte[] original,Spec spec) throws IOException {
        require(original!=null&&original.length<=MAX_METADATA&&spec!=null,"Invalid standalone binary manifest");
        byte[] xml=original.clone();
        Chunk root=new Chunk(xml,0,xml.length);
        require(root.type==XML&&root.header==8&&root.end==xml.length,"Invalid standalone binary manifest header");
        Strings pool=new Strings(xml,new Chunk(xml,root.header,root.end));
        for(String sentinel:Arrays.asList(TEMPLATE_PACKAGE,TEMPLATE_LABEL,TEMPLATE_VERSION))
            require(Collections.frequency(pool.values,sentinel)==1,"Absent or duplicate Android manifest sentinel");
        Chunk map=new Chunk(xml,pool.chunk.end,root.end);
        require(map.type==XML_MAP&&map.header==8&&(map.size-8)/4<=pool.values.size(),"Invalid manifest resource map");

        int position=map.end;
        Chunk namespace=new Chunk(xml,position,root.end);
        require(namespace.type==NS_START&&namespace.header==16&&namespace.size==24&&
                pool.value(u32(xml,namespace.p+16)).equals("android")&&
                pool.value(u32(xml,namespace.p+20)).equals(ANDROID_URI),"Missing exact Android XML namespace");
        int namespacePrefix=u32(xml,namespace.p+16),namespaceUri=u32(xml,namespace.p+20);
        position=namespace.end;
        String[] opens={"manifest","uses-sdk","/uses-sdk","application","activity","intent-filter","action","/action",
                "category","/category","/intent-filter","/activity","/application","/manifest"};
        for(String name:opens){
            Chunk node=new Chunk(xml,position,root.end);
            boolean ending=name.charAt(0)=='/';
            String tag=ending?name.substring(1):name;
            require(node.type==(ending?NODE_END:NODE_START)&&node.header==16&&node.size>=(ending?24:36)&&
                    u32(xml,node.p+12)==ABSENT&&u32(xml,node.p+16)==ABSENT&&
                    pool.value(u32(xml,node.p+20)).equals(tag),
                    "Standalone APK manifest allows only one permission-free launcher activity");
            if(ending)require(node.size==24,"Invalid manifest element end");
            else validateNode(xml,node,map,pool,namespaceUri,tag,spec);
            position=node.end;
        }
        Chunk end=new Chunk(xml,position,root.end);
        require(end.type==NS_END&&end.header==16&&end.size==24&&end.end==root.end&&
                u32(xml,end.p+16)==namespacePrefix&&u32(xml,end.p+20)==namespaceUri,
                "Unexpected data after standalone manifest launcher");
        byte[] replacement=pool.encode();
        byte[] result=new byte[xml.length-pool.chunk.size+replacement.length];
        System.arraycopy(xml,0,result,0,pool.chunk.p);
        System.arraycopy(replacement,0,result,pool.chunk.p,replacement.length);
        System.arraycopy(xml,pool.chunk.end,result,pool.chunk.p+replacement.length,xml.length-pool.chunk.end);
        set32(result,4,result.length);
        return result;
    }

    private static void validateNode(byte[] xml,Chunk node,Chunk map,Strings pool,int namespace,String tag,Spec spec) throws IOException{
        int p=node.p;
        int count=u16(xml,p+28);
        require(u16(xml,p+24)==20&&u16(xml,p+26)==20&&node.size==36+20*count&&count<=16&&
                u16(xml,p+30)==0&&u16(xml,p+32)==0&&u16(xml,p+34)==0,"Invalid binary manifest attribute layout");
        Map<String,Attribute> children=new HashMap<>();
        for(int i=0;i<count;i++){
            int start=p+36+20*i,ns=u32(xml,start),index=u32(xml,start+4);
            String key=pool.value(index);
            int resource=index<(map.size-8)/4?u32(xml,map.p+8+4*index):0;
            if(ns==namespace)require(resource==attributeId(key)&&resource!=0,"Unrecognized Android manifest attribute "+key);
            else{
                require(ns==ABSENT&&resource==0&&(key.equals("package")||key.equals("platformBuildVersionCode")||
                        key.equals("platformBuildVersionName")),"Unexpected standalone manifest attribute namespace");
                key="/"+key;
            }
            require(children.put(key,new Attribute(xml,start,key))==null,"Duplicate manifest attribute "+key);
        }
        switch(tag){
            case "manifest":{
                Attribute packageName=take(children,"/package");
                require(packageName.text(pool).equals(TEMPLATE_PACKAGE),"Standalone template package sentinel is absent");
                Attribute version=take(children,"versionName");
                require(version.text(pool).equals(TEMPLATE_VERSION),"Standalone version name sentinel is absent");
                Attribute code=take(children,"versionCode");
                require(code.integer(pool)==1,"Standalone version code sentinel is absent");
                optionalApi(children.remove("compileSdkVersion"),pool);
                optionalBuildName(children.remove("compileSdkVersionCodename"),pool);
                optionalApi(children.remove("/platformBuildVersionCode"),pool);
                optionalBuildName(children.remove("/platformBuildVersionName"),pool);
                require(children.isEmpty(),"Unexpected standalone manifest fields");
                pool.replace(packageName.data,TEMPLATE_PACKAGE,spec.applicationId);
                pool.replace(version.data,TEMPLATE_VERSION,spec.versionName);
                set32(xml,code.p+8,ABSENT);set32(xml,code.p+16,spec.versionCode);
                break;
            }
            case "uses-sdk":
                require(take(children,"minSdkVersion").integer(pool)==26&&take(children,"targetSdkVersion").integer(pool)==35,
                        "Standalone APK template must use Android SDK 26–35");
                break;
            case "application":{
                Attribute theme=children.remove("theme");
                if(theme!=null)require(theme.type==REFERENCE&&theme.raw==ABSENT&&theme.data==0x0103022e,
                        "Standalone APK only accepts the fixed platform Material theme");
                Attribute label=take(children,"label");
                require(label.text(pool).equals(TEMPLATE_LABEL),"Standalone label sentinel is absent");
                Attribute icon=take(children,"icon");
                require(icon.type==REFERENCE&&icon.data==ICON_ID&&icon.raw==ABSENT,"Standalone manifest lacks its fixed drawable icon");
                Attribute hasCode=children.remove("hasCode");
                if(hasCode!=null)hasCode.bool(pool,true);
                take(children,"allowBackup").bool(pool,false);
                take(children,"extractNativeLibs").bool(pool,true);
                pool.replace(label.data,TEMPLATE_LABEL,spec.label);
                break;
            }
            case "activity":
                require(take(children,"name").text(pool).equals(LAUNCHER),"Wrong standalone launcher component");
                take(children,"exported").bool(pool,true);
                break;
            case "action":
                require(take(children,"name").text(pool).equals("android.intent.action.MAIN"),"Unexpected launcher intent action");
                break;
            case "category":
                require(take(children,"name").text(pool).equals("android.intent.category.LAUNCHER"),"Unexpected launcher category");
                break;
            default:
                break;
        }
        require(children.isEmpty(),"Unexpected standalone manifest attributes for "+tag);
    }

    private static Attribute take(Map<String,Attribute> fields,String name) throws IOException{
        Attribute attribute=fields.remove(name);
        require(attribute!=null,"Standalone manifest is missing "+name);
        return attribute;
    }

    private static void optionalApi(Attribute attribute,Strings pool) throws IOException{
        if(attribute!=null)require(attribute.integer(pool)==35,"Unsupported standalone compile SDK");
    }

    private static void optionalBuildName(Attribute attribute,Strings pool) throws IOException{
        if(attribute==null)return;
        require(attribute.type==INT?attribute.integer(pool)==15:
                attribute.text(pool).equals("15"),"Unexpected standalone platform build version");
    }

    private static int attributeId(String name){
        switch(name){
            case "theme":return 0x01010000;
            case "label":return 0x01010001;
            case "icon":return 0x01010002;
            case "name":return 0x01010003;
            case "hasCode":return 0x0101000c;
            case "exported":return 0x01010010;
            case "minSdkVersion":return 0x0101020c;
            case "versionCode":return 0x0101021b;
            case "versionName":return 0x0101021c;
            case "targetSdkVersion":return 0x01010270;
            case "allowBackup":return 0x01010280;
            case "extractNativeLibs":return 0x010104ea;
            case "compileSdkVersion":return 0x01010572;
            case "compileSdkVersionCodename":return 0x01010573;
            default:return 0;
        }
    }

    private static byte[] patchResources(byte[] original,Spec spec,String iconPath) throws IOException{
        byte[] bytes=original.clone();
        Chunk table=new Chunk(bytes,0,bytes.length);
        require(table.type==TABLE&&table.header==12&&table.end==bytes.length&&u32(bytes,8)==1,
                "Invalid standalone resource table");
        Strings values=new Strings(bytes,new Chunk(bytes,table.header,table.end));
        require(values.values.equals(Collections.singletonList(iconPath)),"Standalone resource table contains non-icon data");
        Chunk pkg=new Chunk(bytes,values.chunk.end,table.end);
        require(pkg.type==PACKAGE&&pkg.header==288&&pkg.end==table.end&&u32(bytes,pkg.p+8)==0x7f&&
                u32(bytes,pkg.p+284)==0,"Unexpected standalone resource package");
        int nameStart=pkg.p+12;
        String packageName=decode(bytes,nameStart,2*TEMPLATE_PACKAGE.length(),false);
        require(packageName.equals(TEMPLATE_PACKAGE),"Standalone resource package sentinel is absent");
        for(int p=nameStart+2*TEMPLATE_PACKAGE.length();p<nameStart+256;p++)
            require(bytes[p]==0,"Malformed resource package name");
        int typesOffset=u32(bytes,pkg.p+268),keysOffset=u32(bytes,pkg.p+276);
        require(typesOffset==pkg.header&&keysOffset>typesOffset&&keysOffset<pkg.size,"Invalid resource type/key offsets");
        Strings types=new Strings(bytes,new Chunk(bytes,pkg.p+typesOffset,pkg.end));
        Strings keys=new Strings(bytes,new Chunk(bytes,pkg.p+keysOffset,pkg.end));
        require(types.chunk.end==keys.chunk.p&&types.values.equals(Collections.singletonList("drawable"))&&
                keys.values.equals(Collections.singletonList("laxis_icon")),"Unexpected standalone resources");
        Chunk typeSpec=new Chunk(bytes,keys.chunk.end,pkg.end);
        require(typeSpec.type==TYPE_SPEC&&typeSpec.header==16&&typeSpec.size==20&&bytes[typeSpec.p+8]==1&&
                u32(bytes,typeSpec.p+12)==1,"Invalid standalone drawable type specification");
        Chunk type=new Chunk(bytes,typeSpec.end,pkg.end);
        require(type.type==TYPE&&type.header>=24&&type.end==pkg.end&&bytes[type.p+8]==1&&bytes[type.p+9]==0&&
                u32(bytes,type.p+12)==1&&u32(bytes,type.p+16)==type.header+4&&type.size==type.header+20&&
                u32(bytes,type.p+type.header)==0,"Invalid standalone drawable table");
        int entry=type.p+type.header+4;
        require(u16(bytes,entry)==8&&u16(bytes,entry+2)==0&&u32(bytes,entry+4)==0&&
                u16(bytes,entry+8)==8&&bytes[entry+10]==0&&bytes[entry+11]==STRING&&u32(bytes,entry+12)==0,
                "Standalone drawable does not resolve to the fixed PNG");
        Arrays.fill(bytes,nameStart,nameStart+256,(byte)0);
        byte[] name=spec.applicationId.getBytes(StandardCharsets.UTF_16LE);
        System.arraycopy(name,0,bytes,nameStart,name.length);
        return bytes;
    }

    private static byte[] checkedPng(byte[] bytes) throws IOException {
        require(bytes.length<=MAX_ICON&&startsWith(bytes,PNG),"Choose a valid PNG icon of at most 1 MiB");
        ByteArrayOutputStream clean=new ByteArrayOutputStream();
        clean.write(PNG);
        ByteArrayOutputStream idat=new ByteArrayOutputStream();
        int width=0,depth=0,color=-1,channels=0,position=PNG.length,paletteColors=0;
        boolean ended=false,transparency=false,haveData=false,dataEnded=false;
        while(position<bytes.length){
            require(position<=bytes.length-12,"Truncated PNG chunk");
            int size=be32(bytes,position);
            require(size>=0&&size<=bytes.length-position-12,"Invalid PNG chunk length");
            int payload=position+8;
            String name=new String(bytes,position+4,4,StandardCharsets.US_ASCII);
            require(name.matches("[A-Za-z]{4}"),"Invalid PNG chunk name");
            CRC32 crc=new CRC32();crc.update(bytes,position+4,size+4);
            require((int)crc.getValue()==be32(bytes,payload+size),"PNG checksum failed");
            if(width==0)require(name.equals("IHDR"),"PNG icon is missing its header");
            if(haveData&&!name.equals("IDAT"))dataEnded=true;
            switch(name){
                case "IHDR":{
                    require(width==0&&size==13,"Invalid PNG icon header");
                    width=be32(bytes,payload);int height=be32(bytes,payload+4);
                    depth=bytes[payload+8]&255;color=bytes[payload+9]&255;
                    channels=color==0||color==3?1:color==2?3:color==4?2:color==6?4:0;
                    require(width>=32&&width<=1024&&width==height&&channels!=0&&
                            (depth==8||((color==0||color==3)&&(depth==1||depth==2||depth==4)))&&
                            bytes[payload+10]==0&&bytes[payload+11]==0&&bytes[payload+12]==0,
                            "PNG icon must be square 32–1024 pixels, non-interlaced, grayscale, indexed, RGB or RGBA");
                    clean.write(bytes,position,size+12);
                    break;
                }
                case "PLTE":
                    require(!haveData&&paletteColors==0&&size>=3&&size<=768&&size%3==0&&(color==2||color==3||color==6),
                            "Invalid PNG palette");
                    paletteColors=size/3;
                    if(color==3)require(paletteColors<=1<<depth,"PNG palette exceeds its declared bit depth");
                    clean.write(bytes,position,size+12);
                    break;
                case "tRNS":
                    require(!haveData&&!transparency&&((color==0&&size==2)||(color==2&&size==6)||
                            (color==3&&paletteColors!=0&&size>=1&&size<=paletteColors)),"Invalid PNG transparency");
                    transparency=true;
                    clean.write(bytes,position,size+12);
                    break;
                case "IDAT":
                    require(!dataEnded&&(color!=3||paletteColors>0),"PNG image data or palette is invalid");
                    haveData=true;
                    idat.write(bytes,payload,size);
                    clean.write(bytes,position,size+12);
                    break;
                case "IEND":
                    require(haveData&&size==0&&position+12==bytes.length,"Invalid PNG ending or trailing bytes");
                    ended=true;
                    clean.write(bytes,position,size+12);
                    break;
                case "acTL":case "fcTL":case "fdAT":
                    throw new IOException("Animated PNG icons are unsupported");
                default:
                    require(Character.isLowerCase(name.charAt(0)),"Unsupported critical PNG chunk");
                    // Ancillary metadata (e.g. location, comments, ICC) does not belong in the exported app.
                    break;
            }
            position+=size+12;
        }
        require(ended&&idat.size()>0,"PNG icon has no complete image data");
        int row=(width*channels*depth+7)/8+1,expected=row*width,decoded=0;
        Inflater inflater=new Inflater();
        try{
            inflater.setInput(idat.toByteArray());
            byte[] buffer=new byte[4096];
            while(!inflater.finished()){
                int n=inflater.inflate(buffer);
                require(n>0||inflater.finished(),"Invalid compressed PNG pixels");
                require(n<=expected-decoded,"PNG pixels exceed the declared dimensions");
                for(int i=(row-decoded%row)%row;i<n;i+=row)
                    require((buffer[i]&255)<=4,"Invalid PNG row filter");
                decoded+=n;
            }
            require(decoded==expected&&inflater.getRemaining()==0,"PNG pixels do not match the declared dimensions");
        }catch(DataFormatException bad){
            throw new IOException("Invalid compressed PNG pixels",bad);
        }finally{
            inflater.end();
        }
        return clean.toByteArray();
    }

    private static boolean startsWith(byte[] bytes,byte[] prefix){
        if(bytes.length<prefix.length)return false;
        for(int i=0;i<prefix.length;i++)if(bytes[i]!=prefix[i])return false;
        return true;
    }

    private static int checkedMultiply(int a,int b)throws IOException{
        require(a>=0&&a<=Integer.MAX_VALUE/b,"Android string length is too large");
        return a*b;
    }

    private static int readLength(byte[] bytes,int[] index,int end,boolean utf8)throws IOException{
        int p=index[0],length;
        require(p<=end-(utf8?1:2),"Truncated Android string length");
        if(utf8){
            length=bytes[p++]&255;
            if((length&128)!=0){
                require(p<end,"Truncated Android UTF-8 string length");
                length=((length&127)<<8)|(bytes[p++]&255);
            }
        }else{
            length=u16(bytes,p);p+=2;
            if((length&0x8000)!=0){
                require(p<=end-2,"Truncated Android UTF-16 string length");
                length=((length&0x7fff)<<16)|u16(bytes,p);p+=2;
            }
        }
        index[0]=p;
        return length;
    }

    private static void writeLength(ByteArrayOutputStream out,int length,boolean utf8)throws IOException{
        require(length>=0&&length<0x8000,"Android string is too long");
        if(utf8){if(length>=128)out.write((length>>>8)|128);out.write(length);}
        else{out.write(length);out.write(length>>>8);}
    }

    private static String decode(byte[] bytes,int start,int length,boolean utf8)throws IOException{
        return (utf8?StandardCharsets.UTF_8:StandardCharsets.UTF_16LE).newDecoder()
                .onMalformedInput(CodingErrorAction.REPORT).onUnmappableCharacter(CodingErrorAction.REPORT)
                .decode(ByteBuffer.wrap(bytes,start,length)).toString();
    }

    private static int u16(byte[] b,int at){return (b[at]&255)|((b[at+1]&255)<<8);}
    private static int u32(byte[] b,int at){return u16(b,at)|(u16(b,at+2)<<16);}
    private static long u64(byte[] b,int at){return Integer.toUnsignedLong(u32(b,at))|((long)u32(b,at+4)<<32);}
    private static int be32(byte[] b,int at){return Integer.reverseBytes(u32(b,at));}
    private static void set16(byte[] b,int at,int value){b[at]=(byte)value;b[at+1]=(byte)(value>>>8);}
    private static void set32(byte[] b,int at,int value){set16(b,at,value);set16(b,at+2,value>>>16);}
    private static void require(boolean valid,String message)throws IOException{if(!valid)throw new IOException(message);}
    private StandaloneApkPackager(){}
}
