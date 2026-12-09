package org.nativelisp.studio;

import java.io.ByteArrayOutputStream;
import java.io.EOFException;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.charset.CharacterCodingException;
import java.nio.charset.CodingErrorAction;
import java.nio.charset.StandardCharsets;
import java.util.HashSet;
import java.util.Locale;
import java.util.Set;

/** LSP's byte envelope and UTF-16 document coordinates. No IDE or JSON dependencies. */
final class EditorLspWire {
    static final int MAX_MESSAGE=1024*1024;
    private static final int MAX_HEADER=8192,MAX_JSON_DEPTH=64;
    private EditorLspWire(){}

    static byte[] utf8(String value) throws IOException {
        if(value==null)throw new IOException("Missing LSP text");
        try{
            ByteBuffer encoded=StandardCharsets.UTF_8.newEncoder()
                .onMalformedInput(CodingErrorAction.REPORT)
                .onUnmappableCharacter(CodingErrorAction.REPORT)
                .encode(CharBuffer.wrap(value));
            byte[] result=new byte[encoded.remaining()];
            encoded.get(result);
            return result;
        }catch(CharacterCodingException error){
            throw new IOException("Invalid Unicode in LSP text",error);
        }
    }

    static void send(OutputStream out,String body) throws IOException {
        byte[] bytes=utf8(body);
        if(bytes.length>MAX_MESSAGE)throw new IOException("LSP message exceeds the outbound byte limit");
        out.write(("Content-Length: "+bytes.length+"\r\n\r\n").getBytes(StandardCharsets.US_ASCII));
        out.write(bytes);
        out.flush();
    }

    static String receive(InputStream in) throws IOException {
        int length=-1,total=0;
        Set<String> seen=new HashSet<>();
        for(;;){
            ByteArrayOutputStream line=new ByteArrayOutputStream();
            for(;;){
                int ch=in.read();
                if(ch==-1){
                    if(total==0)return null;
                    throw new EOFException("Incomplete LSP header");
                }
                if(++total>MAX_HEADER)throw new IOException("LSP header exceeds its byte limit");
                if(ch=='\r'){
                    if(in.read()!='\n')throw new IOException("Missing CRLF in LSP header");
                    if(++total>MAX_HEADER)throw new IOException("LSP header exceeds its byte limit");
                    break;
                }
                if(ch<32||ch>126)throw new IOException("Invalid ASCII LSP header");
                line.write(ch);
            }
            if(line.size()==0)break;
            String field=new String(line.toByteArray(),StandardCharsets.US_ASCII);
            int colon=field.indexOf(':');
            if(colon<=0)throw new IOException("Invalid LSP header field");
            String name=field.substring(0,colon).trim().toLowerCase(Locale.ROOT);
            if(name.isEmpty()||!seen.add(name))throw new IOException("Duplicate or empty LSP header field");
            String value=field.substring(colon+1).trim();
            if("content-length".equals(name)){
                if(value.isEmpty()||value.length()>8)throw new IOException("Invalid LSP Content-Length");
                length=0;
                for(int i=0;i<value.length();i++){
                    char ch=value.charAt(i);
                    if(ch<'0'||ch>'9')throw new IOException("Invalid LSP Content-Length");
                    length=length*10+ch-'0';
                    if(length>MAX_MESSAGE)throw new IOException("LSP message exceeds the inbound byte limit");
                }
            }else if("content-type".equals(name)){
                String[] parts=value.split(";");
                for(int i=1;i<parts.length;i++){
                    String[] kv=parts[i].trim().split("=",2);
                    if(!"charset".equalsIgnoreCase(kv[0].trim()))continue;
                    if(kv.length!=2)throw new IOException("Invalid LSP Content-Type charset");
                    String charset=kv[1].trim().replace("\"","");
                    if(!"utf-8".equalsIgnoreCase(charset)&&!"utf8".equalsIgnoreCase(charset))
                        throw new IOException("LSP server did not use UTF-8");
                }
            }
        }
        if(length<0)throw new IOException("LSP response is missing Content-Length");
        byte[] body=new byte[length];
        for(int at=0;at<length;){
            int read=in.read(body,at,length-at);
            if(read<=0)throw new EOFException("Incomplete LSP message body");
            at+=read;
        }
        final String text;
        try{
            text=StandardCharsets.UTF_8.newDecoder()
                .onMalformedInput(CodingErrorAction.REPORT)
                .onUnmappableCharacter(CodingErrorAction.REPORT)
                .decode(ByteBuffer.wrap(body)).toString();
        }catch(CharacterCodingException error){
            throw new IOException("LSP message is not valid UTF-8",error);
        }
        checkJsonEnvelope(text);
        return text;
    }

    // Bound nesting before Android's recursive JSON parser. Accept only the
    // object envelopes LSP defines; do not allow lenient single-quoted strings.
    private static void checkJsonEnvelope(String text) throws IOException {
        char[] closers=new char[MAX_JSON_DEPTH];
        int depth=0;
        boolean quoted=false,escaped=false,started=false,finished=false;
        for(int i=0;i<text.length();i++){
            char ch=text.charAt(i);
            if(quoted){
                if(ch<32)throw new IOException("Invalid LSP JSON string");
                if(escaped)escaped=false;
                else if(ch=='\\')escaped=true;
                else if(ch=='"')quoted=false;
                continue;
            }
            if(ch==' '||ch=='\t'||ch=='\r'||ch=='\n')continue;
            if(finished||!started&&ch!='{')throw new IOException("LSP requires one JSON object per message");
            started=true;
            switch(ch){
                case '"':quoted=true;break;
                case '\'':throw new IOException("Invalid LSP JSON string delimiter");
                case '{':
                case '[':
                    if(depth==MAX_JSON_DEPTH)throw new IOException("Excessive LSP JSON nesting");
                    closers[depth++]=ch=='{'?'}':']';break;
                case '}':
                case ']':
                    if(depth==0||closers[--depth]!=ch)throw new IOException("Mismatched LSP JSON delimiters");
                    finished=depth==0;break;
                default:break;
            }
        }
        if(!finished||quoted)throw new IOException("Incomplete LSP JSON object");
    }

    static final class Position {
        final int line,character;
        Position(int line,int character){this.line=line;this.character=character;}
    }

    static Position position(String text,int offset) throws IOException {
        if(offset<0||offset>text.length()||splitsSurrogate(text,offset))
            throw new IOException("LSP position is outside the text or splits a UTF-16 character");
        int line=0,base=0;
        for(int i=0;i<offset;i++){
            char ch=text.charAt(i);
            if(ch=='\r'){
                if(i+1<text.length()&&text.charAt(i+1)=='\n'){
                    if(i+1==offset)return new Position(line,i-base);
                    ++i;
                }
                line++;base=i+1;
            }else if(ch=='\n'){line++;base=i+1;}
        }
        return new Position(line,offset-base);
    }

    static int offset(String text,int line,int character) throws IOException {
        if(line<0||character<0)throw new IOException("Invalid negative LSP position");
        int at=0;
        while(line>0&&at<text.length()){
            char ch=text.charAt(at++);
            if(ch=='\r'){
                if(at<text.length()&&text.charAt(at)=='\n')++at;
                --line;
            }else if(ch=='\n')--line;
        }
        if(line!=0)throw new IOException("LSP line is outside the document");
        int end=at;
        while(end<text.length()&&text.charAt(end)!='\r'&&text.charAt(end)!='\n')++end;
        int offset=at+Math.min(character,end-at);
        if(splitsSurrogate(text,offset))throw new IOException("LSP range splits a UTF-16 character");
        return offset;
    }

    private static boolean splitsSurrogate(String value,int at){
        return at>0&&at<value.length()&&Character.isHighSurrogate(value.charAt(at-1))&&
            Character.isLowSurrogate(value.charAt(at));
    }
}
