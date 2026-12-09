package org.nativelisp.studio;

import java.io.ByteArrayOutputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/** Applies a checked preview to an immutable buffer snapshot; never writes files. */
final class RefactorTextEdits {
    static final class Edit {
        final int start,end;
        final String expected,replacement;
        Edit(int start,int end,String expected,String replacement){
            this.start=start; this.end=end; this.expected=expected; this.replacement=replacement;
        }
    }

    private static byte[] utf8(String value){
        for(int i=0;i<value.length();i++){
            char ch=value.charAt(i);
            if(Character.isHighSurrogate(ch)){
                if(i+1>=value.length()||!Character.isLowSurrogate(value.charAt(++i)))
                    throw new IllegalArgumentException("Invalid Unicode in editor buffer");
            }else if(Character.isLowSurrogate(ch)){
                throw new IllegalArgumentException("Invalid Unicode in editor buffer");
            }
        }
        return value.getBytes(StandardCharsets.UTF_8);
    }

    static int byteOffset(String value,int utf16Offset){
        if(utf16Offset<0||utf16Offset>value.length())throw new IllegalArgumentException("Invalid selection");
        return utf8(value.substring(0,utf16Offset)).length;
    }

    static int utf16Offset(String value,int offset){
        byte[] source=utf8(value);
        if(!boundary(source,offset))throw new IllegalArgumentException("Invalid symbol source position");
        return new String(source,0,offset,StandardCharsets.UTF_8).length();
    }

    private static boolean boundary(byte[] data,int offset){
        return offset>=0&&offset<=data.length&&(offset==data.length||(data[offset]&0xc0)!=0x80);
    }

    static String preview(String original,List<Edit> descending){
        byte[] source=utf8(original);
        int limit=source.length;
        boolean seen=false;
        for(Edit edit:descending){
            if(!boundary(source,edit.start)||!boundary(source,edit.end)||edit.start>edit.end||
                edit.end>limit||(seen&&edit.start==limit))
                throw new IllegalArgumentException("Invalid or overlapping refactor edits");
            if(!new String(source,edit.start,edit.end-edit.start,StandardCharsets.UTF_8).equals(edit.expected))
                throw new IllegalArgumentException("Refactor preview is stale");
            limit=edit.start;
            seen=true;
        }
        List<Edit> ascending=new ArrayList<>(descending);
        Collections.reverse(ascending);
        ByteArrayOutputStream out=new ByteArrayOutputStream(source.length);
        int at=0;
        for(Edit edit:ascending){
            out.write(source,at,edit.start-at);
            byte[] replacement=utf8(edit.replacement);
            out.write(replacement,0,replacement.length);
            at=edit.end;
        }
        out.write(source,at,source.length-at);
        return new String(out.toByteArray(),StandardCharsets.UTF_8);
    }

    private RefactorTextEdits(){}
}
