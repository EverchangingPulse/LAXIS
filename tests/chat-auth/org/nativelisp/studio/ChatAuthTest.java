package org.nativelisp.studio;

import java.security.*;
import java.security.interfaces.RSAPublicKey;
import java.nio.charset.StandardCharsets;

public final class ChatAuthTest {
    private static int checks;
    private static void check(boolean value){if(!value)throw new AssertionError("check "+(checks+1));checks++;}
    public static void main(String[] args)throws Exception {
        check(ChatAuthCrypto.challenge("dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk").equals("E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM"));
        String a=ChatAuthCrypto.random(),b=ChatAuthCrypto.random();
        check(a.length()==43&&ChatAuthCrypto.decode(a).length==32);check(!ChatAuthCrypto.same(a,b));check(ChatAuthCrypto.same(a,a));check(!ChatAuthCrypto.same(a,null));
        KeyPairGenerator gen=KeyPairGenerator.getInstance("RSA");gen.initialize(2048);KeyPair pair=gen.generateKeyPair();RSAPublicKey pub=(RSAPublicKey)pair.getPublic();
        Signature signer=Signature.getInstance("SHA256withRSA");signer.initSign(pair.getPrivate());signer.update("test.payload".getBytes(StandardCharsets.US_ASCII));
        String sig=ChatAuthCrypto.encode(signer.sign()),n=ChatAuthCrypto.encode(pub.getModulus().toByteArray()),e=ChatAuthCrypto.encode(pub.getPublicExponent().toByteArray());
        check(ChatAuthCrypto.verifyRsa("test.payload",sig,n,e));check(!ChatAuthCrypto.verifyRsa("test.changed",sig,n,e));
        check(ChatAuthCrypto.lispString("a\"b\\c\n").equals("\"a\\\"b\\\\c\\n\""));
        System.out.println(checks+" ChatGPT authentication helper checks passed (offline)");
    }
}
