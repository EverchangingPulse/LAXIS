package org.nativelisp.studio;

import android.content.res.AssetManager;
import org.json.JSONArray;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/** UI transport; discovery and the saved project graph are verified in the worker's native host. */
final class EditorTestExplorer {
    private static native byte[] nativeDiscover();
    private static native byte[] nativeRun(long token,byte[] id);
    private static native byte[] nativeFailedIds(long token,byte[] program,byte[] image);
    final long token;
    final Map<String,Case> cases=new LinkedHashMap<>();
    final Map<String,String> sources=new LinkedHashMap<>();
    final Map<String,Outcome> outcomes=new LinkedHashMap<>();
    final List<String> notes=new ArrayList<>();

    static final class Case {
        final String id,name,file,mode;
        final int first,end;
        Case(JSONArray row)throws Exception{
            id=row.getString(0);name=row.getString(1);file=row.getString(2);
            first=row.getInt(3);end=row.getInt(4);mode=row.getString(5);
        }
    }

    static final class Outcome {
        final boolean passed;
        final String message;
        final List<EditorRefactorRun.Location> locations=new ArrayList<>();
        Outcome(JSONArray report,Map<String,String> sources)throws Exception{
            passed=report.getBoolean(0);message=report.getString(1);
            JSONArray rows=report.getJSONArray(2);
            for(int i=0;i<rows.length();i++){
                JSONArray row=rows.getJSONArray(i);
                String path=row.getString(0),text=sources.get(path);
                if(text!=null)
                    locations.add(new EditorRefactorRun.Location(path,text,row.getInt(1),row.getInt(2),row.getString(3),false));
            }
        }
    }

    private EditorTestExplorer(JSONArray payload)throws Exception{
        token=payload.getLong(0);
        JSONArray discovered=payload.getJSONArray(1);
        JSONArray rows=discovered.getJSONArray(0), skipped=discovered.getJSONArray(1), files=payload.getJSONArray(2);
        for(int i=0;i<rows.length();i++){
            Case test=new Case(rows.getJSONArray(i));
            if(cases.put(test.id,test)!=null)throw new IOException("Duplicate Test Explorer identifier");
        }
        for(int i=0;i<skipped.length();i++){
            JSONArray row=skipped.getJSONArray(i);
            notes.add(row.getString(0)+": "+row.getString(1));
        }
        for(int i=0;i<files.length();i++){
            JSONArray row=files.getJSONArray(i);
            sources.put(row.getString(0),row.getString(1));
        }
    }

    private static JSONArray response(byte[] bytes)throws Exception{
        if(bytes==null)throw new IOException("The native test result is unavailable");
        JSONArray response=new JSONArray(new String(bytes,StandardCharsets.UTF_8));
        if(!response.getBoolean(0))throw new IOException(response.getString(1));
        return response.getJSONArray(1);
    }

    static EditorTestExplorer discover()throws Exception{return new EditorTestExplorer(response(nativeDiscover()));}
    Outcome run(String id)throws Exception{
        if(!cases.containsKey(id))throw new IOException("Refresh Test Explorer before selecting a case.");
        return new Outcome(response(nativeRun(token,id.getBytes(StandardCharsets.UTF_8))),sources);
    }
    List<String> failures(AssetManager assets)throws Exception{
        JSONArray rows=response(nativeFailedIds(token,read(assets,"docs/editor-test-explorer-native.lxs",65536),
            read(assets,"compiled/editor-test-explorer-native.lxc",4*1024*1024)));
        List<String> ids=new ArrayList<>();
        for(int i=0;i<rows.length();i++){
            String id=rows.getString(i);
            if(!cases.containsKey(id)||ids.contains(id))throw new IOException("The failed test selection did not match this project.");
            ids.add(id);
        }
        return ids;
    }

    private static byte[] read(AssetManager assets,String file,int max)throws IOException{
        try(InputStream input=assets.open(file);ByteArrayOutputStream out=new ByteArrayOutputStream()){
            byte[] buf=new byte[4096];
            for(int n;(n=input.read(buf))!=-1;){
                if(n>max-out.size())throw new IOException("Oversized Test Explorer policy");
                out.write(buf,0,n);
            }
            return out.toByteArray();
        }
    }
}
