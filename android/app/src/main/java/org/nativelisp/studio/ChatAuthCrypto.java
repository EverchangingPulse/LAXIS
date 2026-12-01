package org.nativelisp.studio;

import java.nio.charset.StandardCharsets;
import java.security.*;
import java.security.spec.RSAPublicKeySpec;
import java.math.BigInteger;
import java.util.Base64;

final class ChatAuthCrypto {
    private static final SecureRandom RANDOM = new SecureRandom();
    static String random() { byte[] b=new byte[32];RANDOM.nextBytes(b);return encode(b); }
    static String encode(byte[] bytes) { return Base64.getUrlEncoder().withoutPadding().encodeToString(bytes); }
    static byte[] decode(String text) { return Base64.getUrlDecoder().decode(text); }
    static String challenge(String verifier) throws GeneralSecurityException {
        return encode(MessageDigest.getInstance("SHA-256").digest(verifier.getBytes(StandardCharsets.US_ASCII)));
    }
    static boolean same(String a,String b) {
        return a!=null&&b!=null&&MessageDigest.isEqual(a.getBytes(StandardCharsets.UTF_8),b.getBytes(StandardCharsets.UTF_8));
    }
    static boolean verifyRsa(String signed,String signature,String n,String e) throws GeneralSecurityException {
        PublicKey key=KeyFactory.getInstance("RSA").generatePublic(new RSAPublicKeySpec(new BigInteger(1,decode(n)),new BigInteger(1,decode(e))));
        Signature check=Signature.getInstance("SHA256withRSA");check.initVerify(key);check.update(signed.getBytes(StandardCharsets.US_ASCII));return check.verify(decode(signature));
    }
    static String lispString(String s) {
        StringBuilder out=new StringBuilder("\"");
        for(int i=0;i<s.length();i++){char c=s.charAt(i);switch(c){case '\\':out.append("\\\\");break;case '"':out.append("\\\"");break;case '\n':out.append("\\n");break;case '\r':out.append("\\r");break;case '\t':out.append("\\t");break;default:if(c>=32)out.append(c);}}
        return out.append('"').toString();
    }
}
