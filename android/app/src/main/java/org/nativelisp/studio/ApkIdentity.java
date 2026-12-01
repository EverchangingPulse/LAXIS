package org.nativelisp.studio;

final class ApkIdentity {
    private ApkIdentity(){}
    static String label(String versionName,long versionCode){
        String version=versionName==null||versionName.trim().isEmpty()?"unknown":versionName;
        return "APK "+version+" ("+versionCode+")";
    }
    static String header(String identity,String variant){
        return identity+"  ·  "+variant;
    }
}
