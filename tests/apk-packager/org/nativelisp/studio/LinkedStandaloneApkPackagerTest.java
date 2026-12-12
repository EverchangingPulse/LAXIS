package org.nativelisp.studio;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;
import java.util.zip.ZipOutputStream;

public final class LinkedStandaloneApkPackagerTest {
    private static void check(boolean ok) {
        if (!ok) throw new AssertionError("Linked APK verification failed");
    }

    private static Map<String,byte[]> contents(Path apk) throws IOException {
        Map<String,byte[]> result=new LinkedHashMap<>();
        try(ZipFile zip=new ZipFile(apk.toFile())) {
            for(ZipEntry entry:Collections.list(zip.entries())) {
                try(java.io.InputStream input=zip.getInputStream(entry)) {
                    java.io.ByteArrayOutputStream bytes=new java.io.ByteArrayOutputStream();
                    byte[] temp=new byte[8192];
                    for(int n;(n=input.read(temp))!=-1;)bytes.write(temp,0,n);
                    result.put(entry.getName(),bytes.toByteArray());
                }
            }
        }
        return result;
    }

    private static void write(Path path,Map<String,byte[]> contents) throws IOException {
        try(ZipOutputStream zip=new ZipOutputStream(Files.newOutputStream(path))) {
            for(Map.Entry<String,byte[]> entry:contents.entrySet()) {
                zip.putNextEntry(new ZipEntry(entry.getKey()));
                zip.write(entry.getValue());
                zip.closeEntry();
            }
        }
    }

    private static void rejected(Path template,Path output,StandaloneApkPackager.Spec spec,
                                 byte[] digest,String reason) throws Exception {
        try {
            StandaloneApkPackager.exportLinked(template.toFile(),output.toFile(),spec,digest,
                Collections.emptyMap(),null,null,null);
            throw new AssertionError("Expected blocked export: "+reason);
        } catch(IOException expected) {
            check(expected.getMessage().contains(reason));
            check(!Files.exists(output));
        }
    }

    public static void main(String[] args) throws Exception {
        if(args.length!=3)throw new IllegalArgumentException("Expected linked template, approved library and scratch directory");
        Path template=Paths.get(args[0]), dir=Paths.get(args[2]);
        byte[] library=Files.readAllBytes(Paths.get(args[1]));
        byte[] digest=MessageDigest.getInstance("SHA-256").digest(library);
        StandaloneApkPackager.Spec spec=new StandaloneApkPackager.Spec(
            "org.example.laxislinkedfixture","Linked setup 🧪",7,"2.4");
        Path result=dir.resolve("linked-export.apk"), declined=dir.resolve("declined.apk");
        byte[] payload={0,42,1,-1};
        StandaloneApkPackager.exportLinked(template.toFile(),result.toFile(),spec,digest,
            Collections.singletonMap("assets/help.txt",payload),null,null,null);
        Map<String,byte[]> exported=contents(result);
        check(exported.size()==7);
        check(!exported.containsKey(StandaloneApkPackager.APP_SOURCE));
        check(!exported.containsKey(StandaloneApkPackager.APP_NATIVE));
        check(Arrays.equals(exported.get(StandaloneApkPackager.NATIVE_LIB),library));
        check(Arrays.equals(exported.get("assets/project/assets/help.txt"),payload));
        check(exported.containsKey(StandaloneApkPackager.LINKED_PROFILE));

        byte[] wrong=digest.clone(); wrong[0]^=1;
        rejected(template,declined,spec,wrong,"differs from the verified build");
        rejected(template,declined,spec,new byte[0],"verified linked app library SHA-256");
        Map<String,byte[]> mutated=contents(template);
        byte[] marker=mutated.put(StandaloneApkPackager.LINKED_PROFILE,"different".getBytes(StandardCharsets.US_ASCII));
        Path badMarker=dir.resolve("bad-marker.apk");
        write(badMarker,mutated);
        rejected(badMarker,declined,spec,digest,"Invalid linked standalone profile");

        mutated.put(StandaloneApkPackager.LINKED_PROFILE,marker);
        mutated.put(StandaloneApkPackager.APP_SOURCE,new byte[]{42});
        Path source=dir.resolve("unexpected-source.apk");
        write(source,mutated);
        rejected(source,declined,spec,digest,"Incomplete or incompatible");
        mutated.remove(StandaloneApkPackager.APP_SOURCE);
        mutated.put(StandaloneApkPackager.APP_NATIVE,new byte[]{42});
        Path image=dir.resolve("unexpected-image.apk");
        write(image,mutated);
        rejected(image,declined,spec,digest,"Unexpected or duplicate entry");
        mutated.remove(StandaloneApkPackager.APP_NATIVE);
        byte[] changed=library.clone(); changed[changed.length-1]^=1;
        mutated.put(StandaloneApkPackager.NATIVE_LIB,changed);
        Path badLibrary=dir.resolve("unexpected-library.apk");
        write(badLibrary,mutated);
        rejected(badLibrary,declined,spec,digest,"differs from the verified build");
        System.out.println("PASS: linked standalone packaging pins the library and excludes executable source assets");
    }
}
