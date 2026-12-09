package org.nativelisp.studio;

import android.content.res.AssetManager;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import org.json.JSONArray;

/** Transport for authenticated refactor previews on Studio's existing worker thread. */
final class EditorRefactorRun {
    private static final String BASE="editor-refactor-native";
    private final AssetManager assets;
    private byte[] program,image;

    static final class Preview {
        final String lease,replacement,diff;
        final boolean complete;
        Preview(String lease,String replacement,String diff,boolean complete) {
            this.lease=lease; this.replacement=replacement; this.diff=diff; this.complete=complete;
        }
    }

    EditorRefactorRun(AssetManager assets){this.assets=assets;}
    private static byte[] utf(String value){return value.getBytes(StandardCharsets.UTF_8);}

    // Studio's JNI host and its active project scope live on the existing
    // serialized IDE worker. These are never called on the Android UI thread.
    private static native byte[] nativePreview(byte[] program,byte[] image,byte[] path,byte[] source,
                                               int start,int end,byte[] name);
    private static native byte[] nativeLease(byte[] path);

    private byte[] read(String path,int limit) throws IOException {
        try(InputStream in=assets.open(path);ByteArrayOutputStream out=new ByteArrayOutputStream()){
            byte[] chunk=new byte[4096];
            for(int count;(count=in.read(chunk))!=-1;){
                if(count>limit-out.size())throw new IOException("Oversized refactoring asset");
                out.write(chunk,0,count);
            }
            return out.toByteArray();
        }
    }

    private static JSONArray response(byte[] bytes) throws Exception {
        if(bytes==null)throw new IOException("No verified refactoring result");
        JSONArray response=new JSONArray(new String(bytes,StandardCharsets.UTF_8));
        if(!response.getBoolean(0))throw new IOException(response.getString(1));
        return response.getJSONArray(1);
    }

    Preview function(String path,String source,int start,int end,String name) throws Exception {
        if(program==null)program=read("docs/"+BASE+".lxs",64*1024);
        if(image==null)image=read("compiled/"+BASE+".lxc",4*1024*1024);
        int startByte=RefactorTextEdits.byteOffset(source,start),endByte=RefactorTextEdits.byteOffset(source,end);
        JSONArray result=response(nativePreview(program,image,utf(path),utf(source),startByte,endByte,utf(name)));
        String lease=result.getJSONArray(0).toString();
        JSONArray plan=result.getJSONArray(1);
        if(!plan.getString(0).equals("ok"))throw new IOException(plan.getString(1));
        JSONArray edits=plan.getJSONArray(2);
        if(edits.length()!=2)throw new IOException("Unexpected Extract Function edit count");
        List<RefactorTextEdits.Edit> patch=new ArrayList<>(edits.length());
        for(int i=0;i<edits.length();i++){
            JSONArray row=edits.getJSONArray(i);
            patch.add(new RefactorTextEdits.Edit(row.getInt(0),row.getInt(1),row.getString(2),row.getString(3)));
        }
        String rewritten=RefactorTextEdits.preview(source,patch);
        String diff=EditDiff.between(path,source,rewritten);
        boolean complete=!diff.contains("[diff display truncated; counts include all lines]");
        return new Preview(lease,rewritten,diff,complete);
    }

    boolean stillCurrent(String path,Preview preview) throws Exception {
        return preview.lease.equals(response(nativeLease(utf(path))).toString());
    }
}
