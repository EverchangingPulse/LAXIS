package org.nativelisp.studio;

import java.io.File;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.security.KeyStore;

/** Disposable host fixture: emits both upgrade versions with the same test key. */
public final class StandaloneCounterPackages {
    public static void main(String[] args) throws Exception {
        if(args.length!=4)throw new IllegalArgumentException("template.apk source.lxs disposable.p12 output-dir");
        Path dir=Paths.get(args[3]);
        byte[] source=Files.readAllBytes(Paths.get(args[1]));
        KeyStore keys=KeyStore.getInstance("PKCS12");
        char[] testPassword="disposable".toCharArray();
        try(java.io.InputStream input=Files.newInputStream(Paths.get(args[2]))){
            keys.load(input,testPassword);
        }
        KeyStore.PrivateKeyEntry key=(KeyStore.PrivateKeyEntry)keys.getEntry("counter",
            new KeyStore.PasswordProtection(testPassword));
        for(int version=1;version<=2;version++){
            File out=dir.resolve("LAXIS-Counter-v"+version+".apk").toFile();
            StandaloneApkPackager.export(new File(args[0]),out,
                new StandaloneApkPackager.Spec("org.example.laxiscountersmoke","LAXIS Counter",
                    version,version+".0.0"),source,null,key.getPrivateKey(),key.getCertificate());
            System.out.println(out.getName()+" signed with disposable fixture key");
        }
    }
}
