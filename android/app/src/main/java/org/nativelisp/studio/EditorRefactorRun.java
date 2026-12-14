package org.nativelisp.studio;

import android.content.res.AssetManager;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.Comparator;
import java.util.Map;
import java.util.List;
import org.json.JSONArray;

/** Transport for authenticated refactor previews on Studio's existing worker thread. */
final class EditorRefactorRun {
    private static final String[] BASE={"editor-refactor-move-native","editor-symbol-native"};
    private final AssetManager assets;
    private final Transport linked;
    interface Transport {
        byte[] request(String event,String argument,String buffer) throws IOException;
    }
    private final byte[][] program=new byte[BASE.length][], image=new byte[BASE.length][];

    static final class Location {
        final String path, source, label;
        final int start, end;
        Location(String path,String source,int start,int end,String name,boolean declaration){
            this.path=path;this.source=source;
            this.start=RefactorTextEdits.utf16Offset(source,start);
            this.end=RefactorTextEdits.utf16Offset(source,end);
            if(this.start>this.end)throw new IllegalArgumentException("Invalid reversed source range");
            int line=1;for(int i=0;i<this.start;i++)if(source.charAt(i)=='\n')line++;
            this.label=path+" : "+line+"  "+name+(declaration?" (definition)":"");
        }
    }

    static final class Preview {
        final String lease,replacement,diff;
        final boolean complete;
        final int route;
        final RefactorFileTransaction.Plan move;
        final List<Location> locations;
        Preview(String lease,String replacement,String diff,boolean complete,int route,RefactorFileTransaction.Plan move) {
            this(lease,replacement,diff,complete,route,move,null);
        }
        Preview(String lease,String replacement,String diff,boolean complete,int route,RefactorFileTransaction.Plan move,List<Location> locations) {
            this.lease=lease; this.replacement=replacement; this.diff=diff; this.complete=complete;
            this.route=route; this.move=move; this.locations=locations;
        }
    }

    EditorRefactorRun(AssetManager assets,Transport linked){this.assets=assets;this.linked=linked;}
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

    private static JSONArray linkedResponse(byte[] bytes) throws Exception {
        JSONArray result=response(bytes);
        if(!result.getBoolean(0))throw new IOException(result.getString(1));
        return result;
    }

    Preview preview(EditorRefactorActions.Kind kind,String path,String source,int start,int end,String name,
                    String additionalName) throws Exception {
        int route;
        switch(kind){
            case FUNCTION: route=0; break;
            case METHOD: route=1; break;
            case CLASS: route=2; break;
            case MOVE: route=3; break;
            case RENAME: route=4; break;
            case USAGES: route=5; break;
            case DEFINITION: route=6; break;
            case SIGNATURE: route=7; break;
            case INLINE: route=8; break;
            case MACRO: route=9; break;
            case DELETE: route=10; break;
            case INSPECT: route=11; break;
            case HIERARCHY: route=12; break;
            case STRUCTURE: route=13; break;
            case IMPLEMENTATIONS: route=14; break;
            default: throw new IOException("Unsupported refactor action");
        }
        int startByte=RefactorTextEdits.byteOffset(source,start),endByte=RefactorTextEdits.byteOffset(source,end);
        final JSONArray result;
        if(route<=2){
            JSONArray fields=new JSONArray().put(path).put(startByte).put(endByte).put(name);
            if(route==2)fields.put(additionalName);
            String event=route==0?"extract-function-preview":route==1?"extract-method-preview":"extract-class-preview";
            result=linkedResponse(linked.request(event,fields.toString(),source)).getJSONArray(1);
        }else{
            byte[] sourceAsset=null, compiledAsset=null;
            if(route<=6){
                int slot=Math.min(route,4)-3;
                if(program[slot]==null)program[slot]=read("docs/"+BASE[slot]+".lxs",64*1024);
                if(image[slot]==null)image[slot]=read("compiled/"+BASE[slot]+".lxc",4*1024*1024);
                sourceAsset=program[slot];compiledAsset=image[slot];
            }
            result=response(nativePreview(sourceAsset,compiledAsset,utf(path),utf(source),
                startByte,endByte,route,utf(name),utf(additionalName)));
        }
        String lease=result.getJSONArray(0).toString();
        JSONArray plan=result.getJSONArray(1);
        String status=plan.getString(0);
        if(!status.equals("ok")&&!(route==10&&status.equals("blocked")))
            throw new IOException(plan.getString(1));
        if(route>=4)return symbolPreview(route,path,source,lease,result.getJSONArray(0),plan);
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

    private static Preview symbolPreview(int route,String active,String edited,String lease,JSONArray scope,
                                         JSONArray plan) throws Exception {
        if(route==9)return new Preview(lease,edited,plan.getString(1),false,route,null);
        Map<String,String> persisted=new LinkedHashMap<>();
        JSONArray files=scope.getJSONArray(2);
        for(int i=0;i<files.length();i++){
            JSONArray row=files.getJSONArray(i);
            if(persisted.put(row.getString(0),row.getString(1))!=null)
                throw new IOException("Duplicate symbol scope file");
        }
        if(route>=11||(route==10&&plan.getString(0).equals("blocked")))
            return navigationPreview(route,active,edited,lease,persisted,plan);
        JSONArray rows=plan.getJSONArray(1);
        if(route==5||route==6){
            int count=Math.min(rows.length(),500);
            List<Location> locations=new ArrayList<>(count);
            for(int i=0;i<count;i++){
                JSONArray row=rows.getJSONArray(i);
                String path=row.getString(0);
                if(!persisted.containsKey(path))throw new IOException("Symbol location outside project scope");
                locations.add(new Location(path,path.equals(active)?edited:persisted.get(path),
                    row.getInt(1),row.getInt(2),row.getString(3),row.getBoolean(4)));
            }
            return new Preview(lease,edited,rows.length()>count?"Showing "+count+" of "+rows.length()+" locations":"",false,route,null,locations);
        }
        Map<String,List<RefactorTextEdits.Edit>> edits=new LinkedHashMap<>();
        if(rows.length()==0)throw new IOException("Nothing would change");
        for(int i=0;i<rows.length();i++){
            JSONArray row=rows.getJSONArray(i);
            String path=row.getString(0);
            if(!persisted.containsKey(path))throw new IOException("Symbol edit outside project scope");
            edits.computeIfAbsent(path,ignored->new ArrayList<>()).add(
                new RefactorTextEdits.Edit(row.getInt(1),row.getInt(2),row.getString(3),row.getString(4)));
        }
        // A single active-buffer edit behaves like Extract Function. If any
        // other file changes, require a saved active buffer before previewing
        // a project write; do not silently save separate unsaved edits.
        boolean disk=edits.size()!=1||!edits.containsKey(active);
        if(disk&&!edited.equals(persisted.get(active)))
            throw new IOException("Save the active file before previewing changes to other files.");
        List<RefactorFileTransaction.Replacement> replacements=new ArrayList<>();
        List<RefactorFileTransaction.Lease> others=new ArrayList<>();
        others.add(new RefactorFileTransaction.Lease(scope.getString(0),scope.getString(1)));
        String replacement=edited;
        StringBuilder diff=new StringBuilder();
        for(Map.Entry<String,String> file:persisted.entrySet()){
            String path=file.getKey(), before=path.equals(active)?edited:file.getValue();
            List<RefactorTextEdits.Edit> patch=edits.get(path);
            if(patch==null){
                others.add(new RefactorFileTransaction.Lease(path,file.getValue()));
                continue;
            }
            patch.sort(Comparator.comparingInt((RefactorTextEdits.Edit edit)->edit.start).reversed());
            String after=RefactorTextEdits.preview(before,patch);
            if(path.equals(active))replacement=after;
            diff.append(EditDiff.between(path,before,after)).append('\n');
            if(disk)replacements.add(new RefactorFileTransaction.Replacement(path,before,after));
        }
        String exact=diff.toString();
        RefactorFileTransaction.Plan transaction=disk?
            RefactorFileTransaction.Plan.forReplacements(replacements,others):null;
        return new Preview(lease,replacement,exact,
            !exact.contains("[diff display truncated; counts include all lines]"),route,transaction);
    }

    private static Location sourceLocation(Map<String,String> persisted,String active,String edited,
                                           String path,int start,int end,String label) throws IOException {
        if(!persisted.containsKey(path))throw new IOException("Location outside the verified project");
        return new Location(path,path.equals(active)?edited:persisted.get(path),start,end,label,false);
    }

    private static String sourceLine(String source,int at){
        int start=source.lastIndexOf('\n',Math.max(-1,at-1))+1;
        int end=source.indexOf('\n',at);
        String line=source.substring(start,end<0?source.length():end).trim();
        return line.length()>120?line.substring(0,120)+"…":line;
    }

    private static Preview navigationPreview(int route,String active,String edited,String lease,
                                              Map<String,String> persisted,JSONArray plan) throws Exception {
        List<Location> locations=new ArrayList<>();
        String summary="";
        if(route==12){
            JSONArray hierarchy=plan.getJSONArray(1);
            JSONArray incoming=hierarchy.getJSONArray(1),outgoing=hierarchy.getJSONArray(2);
            summary=hierarchy.getString(0)+": "+incoming.length()+" incoming, "+outgoing.length()+" outgoing direct calls.";
            if(hierarchy.getInt(3)>0||hierarchy.getInt(4)>0||hierarchy.getBoolean(5))
                summary+=" Some higher-order or rebound targets could not be resolved.";
            for(int direction=0;direction<2;direction++){
                JSONArray rows=direction==0?incoming:outgoing;
                String prefix=direction==0?"Caller: ":"Callee: ";
                for(int i=0;i<rows.length()&&locations.size()<500;i++){
                    JSONArray row=rows.getJSONArray(i);
                    locations.add(sourceLocation(persisted,active,edited,row.getString(0),row.getInt(1),
                        row.getInt(2),prefix+row.getString(3)));
                    if(row.opt(4) instanceof String&&locations.size()<500){
                        locations.add(sourceLocation(persisted,active,edited,row.getString(4),row.getInt(5),
                            row.getInt(6),"↳ Jump to declaration"));
                    }
                }
            }
        }else{
            JSONArray rows=plan.getJSONArray(route==10?2:1);
            if(route==10)summary=plan.getString(1).split("\n",2)[0];
            if(route==11)summary=rows.length()==0?"No issues found in the checked project.":"Open a finding to jump to the source.";
            if(route==13)summary=rows.length()+" structural matches.";
            if(route==14)summary=rows.length()+" method declarations. Runtime dispatch depends on the arguments.";
            for(int i=0;i<rows.length()&&locations.size()<500;i++){
                JSONArray row=rows.getJSONArray(i);
                String path=row.getString(0);
                String label=route==10?"Reference blocks deletion":
                    route==11?(row.getString(3).equals("error")?"Error: ":"Not checked: ")+row.getString(4):
                    route==13?"Match":"";
                if(route==14){
                    JSONArray kinds=row.getJSONArray(3);
                    StringBuilder sig=new StringBuilder("Specializers: (");
                    for(int j=0;j<kinds.length();j++){
                        if(j>0)sig.append(", ");
                        String kind=kinds.getString(j);
                        sig.append(kind.isEmpty()?"any":kind);
                    }
                    label=sig.append(')').toString();
                }
                if(route==13&&persisted.containsKey(path)){
                    String before=path.equals(active)?edited:persisted.get(path);
                    label=sourceLine(before,RefactorTextEdits.utf16Offset(before,row.getInt(1)));
                }
                locations.add(sourceLocation(persisted,active,edited,path,row.getInt(1),row.getInt(2),label));
            }
        }
        if(locations.size()==500)summary+=" Display limited to 500 locations.";
        return new Preview(lease,edited,summary,false,route,null,locations);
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
        if(preview.route<=2){
            String event=preview.route==0?"extract-function-lease":
                preview.route==1?"extract-method-lease":"extract-class-lease";
            return linkedResponse(linked.request(event,path,preview.lease)).getBoolean(1);
        }
        return preview.lease.equals(response(nativeLease(utf(path),preview.route)).toString());
    }
}
