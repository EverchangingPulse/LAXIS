package org.nativelisp.studio;

import org.json.JSONArray;
import org.json.JSONObject;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.List;

/** Android UTF-16 transport for checked structural operations. No filesystem access. */
final class EditorStructuralEdit {
    final String source;
    final int start,end;
    final List<RefactorTextEdits.Edit> edits;

    private EditorStructuralEdit(String source,int start,int end,List<RefactorTextEdits.Edit> edits){
        this.source=source;this.start=start;this.end=end;this.edits=edits;
    }

    interface Request { byte[] plan(String source,String coordinates)throws Exception; }

    static EditorStructuralEdit plan(String source,int begin,int end,String action,Request request)throws Exception{
        int first=RefactorTextEdits.byteOffset(source,begin), after=RefactorTextEdits.byteOffset(source,end);
        String coordinates="("+first+" "+after+" "+JSONObject.quote(action)+")";
        byte[] response=request.plan(source,coordinates);
        if(response==null)throw new IOException("Structural editing is unavailable.");
        JSONArray envelope=new JSONArray(new String(response,StandardCharsets.UTF_8));
        if(!envelope.getBoolean(0))throw new IOException(envelope.getString(1));
        JSONArray accepted=envelope.getJSONArray(1);
        if(!accepted.getBoolean(0))throw new IOException(accepted.getString(1));
        JSONArray result=accepted.getJSONArray(1);
        if(!result.getString(0).equals("ok"))throw new IOException("No verified structural edit.");
        JSONArray rows=result.getJSONArray(3);
        if(rows.length()>4)throw new IOException("Too many structural edits.");
        List<RefactorTextEdits.Edit> edits=new ArrayList<>(rows.length());
        for(int i=0;i<rows.length();i++){
            JSONArray row=rows.getJSONArray(i);
            edits.add(new RefactorTextEdits.Edit(row.getInt(0),row.getInt(1),row.getString(2),row.getString(3)));
        }
        edits.sort(Comparator.comparingInt((RefactorTextEdits.Edit e)->e.start).reversed());
        String rewritten=edits.isEmpty()?source:RefactorTextEdits.preview(source,edits);
        int start=RefactorTextEdits.utf16Offset(rewritten,result.getInt(1));
        int finish=RefactorTextEdits.utf16Offset(rewritten,result.getInt(2));
        if(start>finish)throw new IOException("Invalid structural selection.");
        return new EditorStructuralEdit(rewritten,start,finish,edits);
    }
}
