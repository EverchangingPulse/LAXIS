package org.nativelisp.studio;

import org.json.JSONArray;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

/** Maps an exact live source snapshot to UTF-16 Android ranges. */
final class EditorLiveDiagnostics {
    static final class Finding {
        final EditorRefactorRun.Location location;
        final boolean error;
        final String message;
        Finding(EditorRefactorRun.Location location,boolean error,String message){
            this.location=location;this.error=error;this.message=message;
        }
    }

    final List<Finding> findings;
    final boolean completeProject;

    private EditorLiveDiagnostics(List<Finding> findings,boolean completeProject){
        this.findings=findings;this.completeProject=completeProject;
    }
    private static native byte[] nativeAnalyze(byte[] path,byte[] source);

    static EditorLiveDiagnostics analyze(String path,String source)throws Exception {
        byte[] response=nativeAnalyze(path.getBytes(StandardCharsets.UTF_8),source.getBytes(StandardCharsets.UTF_8));
        if(response==null)throw new IOException("Live source diagnostics are unavailable.");
        JSONArray envelope=new JSONArray(new String(response,StandardCharsets.UTF_8));
        if(!envelope.getBoolean(0))throw new IOException(envelope.getString(1));
        JSONArray body=envelope.getJSONArray(1), rows=body.getJSONArray(1);
        List<Finding> findings=new ArrayList<>(Math.min(200,rows.length()));
        for(int i=0;i<rows.length()&&findings.size()<200;i++){
            JSONArray row=rows.getJSONArray(i);
            if(!path.equals(row.getString(0)))continue;
            boolean error=row.getString(3).equals("error");
            String message=row.getString(4);
            findings.add(new Finding(new EditorRefactorRun.Location(path,source,row.getInt(1),row.getInt(2),
                (error?"Error: ":"Not checked: ")+message,false),error,message));
        }
        return new EditorLiveDiagnostics(findings,body.getBoolean(0));
    }
}
