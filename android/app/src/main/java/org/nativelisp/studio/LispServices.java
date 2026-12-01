package org.nativelisp.studio;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.List;
import org.json.JSONArray;

final class LispServices {
    static final class RuntimeFailure extends IOException { RuntimeFailure(String message){super(message);} }
    interface Gateway { Object call(JSONArray arguments) throws Exception; }
    interface Callback { byte[] call(byte[] arguments) throws Exception; }
    private static native byte[] nativeInvoke(byte[] source, byte[] image, byte[] arguments, Callback callback);
    private static byte[] utf(String value) { return value.getBytes(StandardCharsets.UTF_8); }
    static String form(Object value) {
        if(value instanceof String){String s=(String)value;StringBuilder b=new StringBuilder("\"");for(int i=0;i<s.length();i++){char c=s.charAt(i);if(c=='\\'||c=='\"')b.append('\\');b.append(c);}return b.append('"').toString();}
        if(value instanceof Boolean||value instanceof Integer||value instanceof Long)return value.toString();
        if(value instanceof List){StringBuilder b=new StringBuilder("(");for(Object item:(List<?>)value)b.append(form(item)).append(' ');return b.append(')').toString();}
        throw new IllegalArgumentException("Unsupported Lisp service value");
    }
    static JSONArray invoke(String source,byte[] image,List<?> arguments,Gateway gateway)throws Exception {
        byte[] response=nativeInvoke(utf(source),image,utf(form(arguments)),raw->utf(form(gateway.call(new JSONArray(new String(raw,StandardCharsets.UTF_8))))));
        if(response==null)throw new IOException("Lisp service returned no result");
        JSONArray result=new JSONArray(new String(response,StandardCharsets.UTF_8));
        if(!result.getBoolean(0))throw new RuntimeFailure(result.getString(1));
        return result.getJSONArray(1);
    }
}
