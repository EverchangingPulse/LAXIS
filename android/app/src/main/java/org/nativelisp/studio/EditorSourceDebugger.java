package org.nativelisp.studio;

import android.content.Context;
import android.content.SharedPreferences;
import org.json.JSONArray;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/** Private launch leases and UI transport for the isolated source debugger. */
final class EditorSourceDebugger {
    private static native byte[] nativeDebug(byte[] command,byte[] path,byte[] source,int line,boolean flag,
                                             byte[][] breakpointPaths,int[] breakpointLines);
    private final SharedPreferences store;
    private final Map<String,String> pinned=new LinkedHashMap<>();
    private final Map<String,String> digests=new LinkedHashMap<>();

    EditorSourceDebugger(Context context){
        store=context.getSharedPreferences("laxis-source-breakpoints",Context.MODE_PRIVATE);
        for(Map.Entry<String,?> entry:store.getAll().entrySet()){
            if(entry.getValue() instanceof String)digests.put(entry.getKey(),(String)entry.getValue());
        }
    }

    static final class State {
        final String status,reason,path,output,result;
        final int line,column;
        final JSONArray frames;
        State(JSONArray row)throws Exception{
            status=row.getString(0);reason=row.getString(1);path=row.getString(2);line=row.getInt(3);
            column=row.getInt(4);frames=row.getJSONArray(5);output=row.getString(6);result=row.getString(7);
        }
        boolean active(){return status.equals("paused")||status.equals("running");}
        boolean paused(){return status.equals("paused");}
    }

    static final class Marker {
        final boolean enabled;
        final int boundLine,column;
        final String detail,status;
        Marker(JSONArray row)throws Exception{
            status=row.getString(0);enabled=row.getBoolean(5);boundLine=row.getInt(3);column=row.getInt(4);detail=row.getString(6);
        }
    }

    private static byte[] utf(String s){return s.getBytes(StandardCharsets.UTF_8);}
    private static JSONArray request(String command,String path,String source,int line,boolean flag,
                                     byte[][] paths,int[] lines)throws Exception{
        byte[] response=nativeDebug(utf(command),utf(path),utf(source),line,flag,paths,lines);
        if(response==null)throw new IOException("No verified debugger response");
        JSONArray wrapped=new JSONArray(new String(response,StandardCharsets.UTF_8));
        if(!wrapped.getBoolean(0))throw new IOException(wrapped.getString(1));
        return wrapped.getJSONArray(1);
    }
    private static String key(String path,int line){return path+"#"+line;}
    private static String digest(String text)throws Exception{
        byte[] value=MessageDigest.getInstance("SHA-256").digest(utf(text));
        StringBuilder out=new StringBuilder(64);
        for(byte b:value){out.append(Character.forDigit((b>>>4)&15,16));out.append(Character.forDigit(b&15,16));}
        return out.toString();
    }

    synchronized Map<Integer,Boolean> markers(String path,String source){
        Map<Integer,Boolean> result=new LinkedHashMap<>();
        String prefix=path+"#";
        try{
            String hash=null;
            for(Map.Entry<String,String> record:digests.entrySet()){
                if(!record.getKey().startsWith(prefix))continue;
                int line=Integer.parseInt(record.getKey().substring(prefix.length()));
                if(hash==null)hash=digest(source);
                result.put(line,hash.equals(record.getValue()));
            }
        }catch(Exception ignored){}
        return result;
    }

    Marker toggle(String path,String source,int line)throws Exception{
        String key=key(path,line);
        String hash=digest(source);
        boolean add;
        synchronized(this){
            add=!hash.equals(digests.get(key));
            if(add&&digests.size()>=64&&!digests.containsKey(key))throw new IOException("Remove a breakpoint before adding more than 64.");
        }
        Marker marker=new Marker(request("breakpoint",path,source,line,add,null,null));
        synchronized(this){
            if(marker.enabled){
                digests.put(key,hash);store.edit().putString(key,hash).apply();
            }else if(!add&&!marker.status.equals("stale")&&!marker.status.equals("unverified")){
                digests.remove(key);store.edit().remove(key).apply();
            }
        }
        return marker;
    }

    State start(String path,String source,boolean pauseAtStart)throws Exception{
        JSONArray opened=request("sources",path,source,0,false,null,null);
        Map<String,String> files=new LinkedHashMap<>();
        for(int i=0;i<opened.length();i++){
            JSONArray row=opened.getJSONArray(i);
            files.put(row.getString(0),row.getString(1));
        }
        Map<String,String> saved;
        synchronized(this){saved=new LinkedHashMap<>(digests);}
        List<byte[]> paths=new ArrayList<>();
        List<Integer> lines=new ArrayList<>();
        for(Map.Entry<String,String> file:files.entrySet()){
            String hash=digest(file.getValue()),prefix=file.getKey()+"#";
            for(Map.Entry<String,String> entry:saved.entrySet()){
                if(entry.getKey().startsWith(prefix)&&entry.getValue().equals(hash)){
                    paths.add(utf(file.getKey()));lines.add(Integer.parseInt(entry.getKey().substring(prefix.length())));
                }
            }
        }
        int[] lineArray=new int[lines.size()];
        for(int i=0;i<lineArray.length;i++)lineArray[i]=lines.get(i);
        State state=new State(request("start",path,source,0,pauseAtStart,paths.toArray(new byte[0][]),lineArray));
        synchronized(this){pinned.clear();pinned.putAll(files);}
        return state;
    }

    State command(String what)throws Exception{
        return new State(request(what,"","",0,false,null,null));
    }

    synchronized EditorRefactorRun.Location location(State state)throws Exception{
        String code=pinned.get(state.path);
        if(code==null||state.line<1||state.column<1)return null;
        int line=1,start=0;
        while(line<state.line){
            int next=code.indexOf('\n',start);
            if(next<0)return null;
            start=next+1;line++;
        }
        int end=code.indexOf('\n',start);
        if(end<0)end=code.length();
        if(state.column-1>code.codePointCount(start,end))return null;
        int point=code.offsetByCodePoints(start,state.column-1);
        int through=point<end?code.offsetByCodePoints(point,1):point;
        return new EditorRefactorRun.Location(state.path,code,RefactorTextEdits.byteOffset(code,point),
            RefactorTextEdits.byteOffset(code,through),"Debug position",false);
    }
}
