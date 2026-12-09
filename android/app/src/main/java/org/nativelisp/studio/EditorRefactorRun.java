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
    private static final String[] BASE={"editor-refactor-native","editor-refactor-method-native","editor-refactor-class-native","editor-refactor-move-native"};
    private final AssetManager assets;
    private final byte[][] program=new byte[BASE.length][], image=new byte[BASE.length][];

    static final class Preview {
        final String lease,replacement,diff;
        final boolean complete;
        final int route;
        final RefactorFileTransaction.Plan move;
        Preview(String lease,String replacement,String diff,boolean complete,int route,RefactorFileTransaction.Plan move) {
            this.lease=lease; this.replacement=replacement; this.diff=diff; this.complete=complete;
            this.route=route; this.move=move;
        }
    }

    EditorRefactorRun(AssetManager assets){this.assets=assets;}
    private static byte[] utf(String value){return value.getBytes(StandardCharsets.UTF_8);}

    // Studio's JNI host and its active project scope live on the existing
    // serialized IDE worker. These are never called on the Android UI thread.
    private static native byte[] nativePreview(byte[] program,byte[] image,byte[] path,byte[] source,
                                               int start,int end,int kind,byte[] name,byte[] additionalName);
    private static native byte[] nativeLease(byte[] path,int route);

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

    Preview preview(EditorRefactorActions.Kind kind,String path,String source,int start,int end,String name,
                    String additionalName) throws Exception {
        int route;
        switch(kind){
            case FUNCTION: route=0; break;
            case METHOD: route=1; break;
            case CLASS: route=2; break;
            case MOVE: route=3; break;
            default: throw new IOException("Unsupported refactor action");
        }
        if(program[route]==null)program[route]=read("docs/"+BASE[route]+".lxs",64*1024);
        if(image[route]==null)image[route]=read("compiled/"+BASE[route]+".lxc",4*1024*1024);
        int startByte=RefactorTextEdits.byteOffset(source,start),endByte=RefactorTextEdits.byteOffset(source,end);
        JSONArray result=response(nativePreview(program[route],image[route],utf(path),utf(source),
            startByte,endByte,route,utf(name),utf(additionalName)));
        String lease=result.getJSONArray(0).toString();
        JSONArray plan=result.getJSONArray(1);
        if(!plan.getString(0).equals("ok"))throw new IOException(plan.getString(1));
        if(route==3)return movePreview(lease,path,result.getJSONArray(0).getString(0),plan);
        JSONArray edits=plan.getJSONArray(2);
        if(edits.length()!=2)throw new IOException("Unexpected refactor edit count");
        List<RefactorTextEdits.Edit> patch=new ArrayList<>(edits.length());
        for(int i=0;i<edits.length();i++){
            JSONArray row=edits.getJSONArray(i);
            patch.add(new RefactorTextEdits.Edit(row.getInt(0),row.getInt(1),row.getString(2),row.getString(3)));
        }
        String rewritten=RefactorTextEdits.preview(source,patch);
        String diff=EditDiff.between(path,source,rewritten);
        boolean complete=!diff.contains("[diff display truncated; counts include all lines]");
        return new Preview(lease,rewritten,diff,complete,route,null);
    }

    private Preview movePreview(String lease,String origin,String manifest,JSONArray plan) throws Exception {
        JSONArray edits=plan.getJSONArray(1);
        if(edits.length()!=3)throw new IOException("Unexpected project edit count");
        RefactorFileTransaction.Replacement originEdit=null, manifestEdit=null;
        String destination=null, created=null, replacement=null;
        StringBuilder diff=new StringBuilder();
        for(int i=0;i<edits.length();i++){
            JSONArray row=edits.getJSONArray(i);
            String kind=row.getString(0), path=row.getString(1);
            if(kind.equals("create")&&row.length()==3&&destination==null){
                destination=path;created=row.getString(2);diff.append(EditDiff.between(path,"",created)).append('\n');
            }else if(kind.equals("replace")&&row.length()==4){
                String before=row.getString(2), after=row.getString(3);
                RefactorFileTransaction.Replacement edit=new RefactorFileTransaction.Replacement(path,before,after);
                if(path.equals(origin)&&originEdit==null){originEdit=edit;replacement=after;}
                else if(path.equals(manifest)&&manifestEdit==null)manifestEdit=edit;
                else throw new IOException("Unexpected project replacement target");
                diff.append(EditDiff.between(path,before,after)).append('\n');
            }else throw new IOException("Unexpected move edit");
        }
        List<RefactorFileTransaction.Lease> other=new ArrayList<>();
        JSONArray leases=plan.getJSONArray(2);
        for(int i=0;i<leases.length();i++){
            JSONArray row=leases.getJSONArray(i);String path=row.getString(0);
            if(!path.equals(origin))other.add(new RefactorFileTransaction.Lease(path,row.getString(1)));
        }
        if(originEdit==null||manifestEdit==null||destination==null||created==null)
            throw new IOException("Incomplete move preview");
        RefactorFileTransaction.Plan transaction=new RefactorFileTransaction.Plan(
            originEdit,manifestEdit,destination,created,other);
        String exactDiff=diff.toString();
        return new Preview(lease,replacement,exactDiff,
            !exactDiff.contains("[diff display truncated; counts include all lines]"),3,transaction);
    }

    boolean stillCurrent(String path,Preview preview) throws Exception {
        return preview.lease.equals(response(nativeLease(utf(path),preview.route)).toString());
    }
}
