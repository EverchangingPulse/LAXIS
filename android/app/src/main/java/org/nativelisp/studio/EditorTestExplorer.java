package org.nativelisp.studio;

import org.json.JSONArray;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/** UI transport; discovery and the saved project graph are verified in the worker's native host. */
final class EditorTestExplorer {
    interface Transport {
        byte[] request(String event,String argument,String text)throws IOException;
    }
    private final Transport transport;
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

    private EditorTestExplorer(Transport transport,JSONArray payload)throws Exception{
        this.transport=transport;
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
        JSONArray envelope=new JSONArray(new String(bytes,StandardCharsets.UTF_8));
        if(!envelope.getBoolean(0))throw new IOException(envelope.getString(1));
        JSONArray response=envelope.getJSONArray(1);
        if(!response.getBoolean(0))throw new IOException(response.getString(1));
        return response.getJSONArray(1);
    }

    static EditorTestExplorer discover(Transport transport)throws Exception{
        return new EditorTestExplorer(transport,response(transport.request("test-explorer-discover","","")));
    }
    Outcome run(String id)throws Exception{
        if(!cases.containsKey(id))throw new IOException("Refresh Test Explorer before selecting a case.");
        return new Outcome(response(transport.request("test-explorer-run",Long.toString(token),id)),sources);
    }
    List<String> failures()throws Exception{
        JSONArray rows=response(transport.request("test-explorer-failures",Long.toString(token),""));
        List<String> ids=new ArrayList<>();
        for(int i=0;i<rows.length();i++){
            String id=rows.getString(i);
            if(!cases.containsKey(id)||ids.contains(id))throw new IOException("The failed test selection did not match this project.");
            ids.add(id);
        }
        return ids;
    }

}
