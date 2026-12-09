package org.nativelisp.studio;

import java.io.*;
import java.nio.file.*;
import java.security.KeyStore;
import java.util.*;
import java.util.zip.*;

/** End-to-end ZIP and signer fixture using a real Studio APK, never a user's key. */
public final class StudioUpgradeCheck {
    private static void require(boolean actual,String message){if(!actual)throw new AssertionError(message);}
    private static byte[] read(ZipFile zip,String name)throws Exception{
        try(InputStream in=zip.getInputStream(zip.getEntry(name));ByteArrayOutputStream data=new ByteArrayOutputStream()){
            byte[] buf=new byte[16384];for(int n;(n=in.read(buf))!=-1;)data.write(buf,0,n);return data.toByteArray();
        }
    }
    public static void main(String[] args)throws Exception{
        Path work=Paths.get(args[0]);
        String baseline=Files.readAllLines(work.resolve("expected")).get(1);
        require(StudioUpgrade.protectedFingerprint(Files.readAllBytes(work.resolve("tree"))).equals(baseline),"tree parity");
        require(StudioUpgrade.protectedFingerprint(Files.readAllBytes(work.resolve("layout-change"))).equals(baseline),"layout is updatable");
        require(!StudioUpgrade.protectedFingerprint(Files.readAllBytes(work.resolve("code-change"))).equals(baseline),"Android code must invalidate baseline");
        try{StudioUpgrade.protectedFingerprint(Files.readAllBytes(work.resolve("symlink")));
            throw new AssertionError("symlink admitted");}catch(IOException expected){}
        File original=new File(args[1]),unsigned=work.resolve("unsigned.apk").toFile(),signed=work.resolve("signed.apk").toFile();
        String source="assets/studio.lxs",layout="assets/layout.lxd",nativeStart="assets/native-startup/studio.lxc";
        try(ZipFile base=new ZipFile(original)){
            Map<String,byte[]> assets=new LinkedHashMap<>();
            assets.put(source,read(base,source));
            byte[] oldLayout=read(base,layout),changed=Arrays.copyOf(oldLayout,oldLayout.length+1);changed[oldLayout.length]='\n';
            assets.put(layout,changed);assets.put(nativeStart,read(base,nativeStart));
            assets.put("assets/studio-upgrade-baseline",Files.readAllBytes(work.resolve("expected")));
            ApkPackager.upgradeStudio(original,unsigned,assets);
            try(ZipFile next=new ZipFile(unsigned)){
                require(Arrays.equals(read(base,"AndroidManifest.xml"),read(next,"AndroidManifest.xml")),"manifest changed");
                require(Arrays.equals(read(base,"classes.dex"),read(next,"classes.dex")),"DEX changed");
                require(Arrays.equals(changed,read(next,layout)),"layout omitted");
                require(next.getEntry("lib/arm64-v8a/liblisp_studio.so").getMethod()==ZipEntry.STORED,"ELF not stored");
            }
        }
        KeyStore key=KeyStore.getInstance("PKCS12");char[] password="test-fixture".toCharArray();
        try(InputStream input=Files.newInputStream(work.resolve("fixture.p12"))){key.load(input,password);}
        KeyStore.PrivateKeyEntry entry=(KeyStore.PrivateKeyEntry)key.getEntry("fixture",new KeyStore.PasswordProtection(password));
        StandaloneApkPackager.checkSigner(entry.getPrivateKey(),entry.getCertificate());
        ApkPackager.sign(unsigned,signed,entry.getPrivateKey(),entry.getCertificate());
        System.out.println("Studio upgrade fingerprint, safe repack, and local signing passed");
    }
}
