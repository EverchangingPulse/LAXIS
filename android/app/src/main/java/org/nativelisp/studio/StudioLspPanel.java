package org.nativelisp.studio;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.net.Uri;
import android.os.Handler;
import android.os.Looper;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.TextView;
import org.json.JSONArray;
import org.json.JSONObject;
import java.io.IOException;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** An explicitly enabled loopback LSP session, scoped to one editor buffer. */
final class StudioLspPanel implements AutoCloseable {
    interface Host {
        Snapshot snapshot();
        void replace(Snapshot expected,int start,int end,String text);
        void select(Snapshot expected,int start,int end);
        void message(String text);
    }
    static final class Snapshot{
        final String path,text;
        final int start,end;
        Snapshot(String path,String text,int start,int end){this.path=path;this.text=text;this.start=start;this.end=end;}
        boolean same(Snapshot other){
            return other!=null&&path.equals(other.path)&&text.equals(other.text)&&start==other.start&&end==other.end;
        }
    }

    private final Activity activity;
    private final Host host;
    private final Handler ui=new Handler(Looper.getMainLooper());
    private final ExecutorService worker=Executors.newSingleThreadExecutor();
    private volatile EditorLspClient connection;
    private volatile long generation;
    private volatile String approvedPath="";
    private String approvedUri="";
    private boolean connecting,disposed;
    private JSONArray diagnostics=new JSONArray();
    private int diagnosticsVersion;
    private Runnable queued;
    private volatile String lastSentText;

    StudioLspPanel(Activity activity,Host host){this.activity=activity;this.host=host;}
    private String problem(Exception e){return e.getMessage()==null?"The language server did not respond.":e.getMessage();}

    void show(){
        if(disposed||activity.isDestroyed())return;
        if(connecting){host.message("Connecting to the language server…");return;}
        if(connection==null){connectForm();return;}
        String diagnosticsLabel="Server diagnostics ("+diagnostics.length()+")";
        new AlertDialog.Builder(activity).setTitle("Language server · current file")
            .setItems(new String[]{diagnosticsLabel,"Completion…","Go to definition","Find references","Disconnect"},(d,which)->{
                if(which==0)showDiagnostics();
                else if(which==4){disconnect();host.message("Language server disconnected.");}
                else query(which);
            }).setNegativeButton("Close",null).show();
    }

    private void connectForm(){
        Snapshot current=host.snapshot();
        if(current==null||!current.path.endsWith(".lxs")){
            host.message("Open a LAXIS source before connecting a language server.");return;
        }
        LinearLayout form=new LinearLayout(activity);
        form.setOrientation(LinearLayout.VERTICAL);
        int pad=(int)(16*activity.getResources().getDisplayMetrics().density);
        form.setPadding(pad,0,pad,0);
        TextView info=new TextView(activity);
        info.setText("Only 127.0.0.1 is allowed. The server on that port will receive this file and later edits while connected. Only connect to a server you started and trust.");
        form.addView(info);
        EditText port=new EditText(activity);
        port.setInputType(android.text.InputType.TYPE_CLASS_NUMBER);port.setSingleLine(true);port.setHint("Local TCP port");
        port.setText(activity.getSharedPreferences("laxis-lsp",Context.MODE_PRIVATE).getString("port","43861"));
        form.addView(port);
        EditText uri=new EditText(activity);uri.setSingleLine(true);uri.setHint("Document URI seen by the server");
        uri.setText("file:///laxis-workspace/"+Uri.encode(current.path,"/"));
        form.addView(uri);
        new AlertDialog.Builder(activity).setTitle("Connect language server")
            .setView(form).setNegativeButton("Cancel",null).setPositiveButton("Connect & share this file",(d,w)->{
                try{
                    int number=Integer.parseInt(port.getText().toString().trim());
                    if(number<1024||number>65535)throw new IllegalArgumentException("Use an unprivileged local port (1024–65535).");
                    String selectedUri=uri.getText().toString().trim();
                    Snapshot again=host.snapshot();
                    if(again==null||!again.path.equals(current.path)){
                        host.message("The active source changed. Open the language server menu again.");return;
                    }
                    activity.getSharedPreferences("laxis-lsp",Context.MODE_PRIVATE).edit().putString("port",Integer.toString(number)).apply();
                    connect(number,selectedUri,again);
                }catch(IllegalArgumentException issue){host.message(problem(issue));}
            }).show();
    }

    private void connect(int port,String uri,Snapshot approved){
        disconnect();
        final long ticket=generation;
        approvedPath=approved.path;approvedUri=uri;connecting=true;
        worker.execute(()->{
            EditorLspClient opened=null;
            try{
                opened=EditorLspClient.connect(port,uri,(where,version,rows)->ui.post(()->{
                    EditorLspClient client=connection;
                    Snapshot current=host.snapshot();
                    if(disposed||ticket!=generation||client==null||version!=client.currentVersion()||
                       !uri.equals(where)||current==null||!approvedPath.equals(current.path)||
                       !current.text.equals(lastSentText))return;
                    diagnostics=rows;diagnosticsVersion=version;
                }));
                if(ticket!=generation){opened.disconnect();return;}
                connection=opened;
                lastSentText=approved.text;
                opened.update(approved.text);
                if(ticket!=generation){opened.disconnect();return;}
                ui.post(()->{
                    if(disposed||ticket!=generation)return;
                    connecting=false;
                    host.message("Language server connected for this file.");
                    editorChanged(host.snapshot());
                });
            }catch(Exception error){
                if(opened!=null)opened.disconnect();
                ui.post(()->{
                    if(disposed||ticket!=generation)return;
                    disconnect();host.message(problem(error));
                });
            }
        });
    }

    void editorChanged(Snapshot source){
        if(disposed||approvedPath.isEmpty())return;
        if(source==null||!approvedPath.equals(source.path)){disconnect();return;}
        if(connection==null||source.text.equals(lastSentText))return;
        diagnostics=new JSONArray();diagnosticsVersion=0;
        if(queued!=null)ui.removeCallbacks(queued);
        final long ticket=generation;
        queued=()->{
            queued=null;
            EditorLspClient client=connection;
            if(client==null||ticket!=generation)return;
            worker.execute(()->{
                try{
                    if(ticket!=generation||source.text.equals(lastSentText))return;
                    lastSentText=source.text;
                    client.update(source.text);
                }catch(Exception error){
                    ui.post(()->{if(!disposed&&ticket==generation){disconnect();host.message(problem(error));}});
                }
            });
        };
        ui.postDelayed(queued,420);
    }

    void fileChanged(String active){
        if(!approvedPath.isEmpty()&&!approvedPath.equals(active))disconnect();
    }

    private void showDiagnostics(){
        Snapshot source=host.snapshot();
        EditorLspClient client=connection;
        if(source==null||client==null||!source.path.equals(approvedPath)||!source.text.equals(lastSentText)||
           diagnosticsVersion!=client.currentVersion()||diagnostics.length()==0){
            host.message("No current diagnostics from the connected server.");return;
        }
        JSONArray shown=diagnostics;
        List<String> labels=new ArrayList<>();
        List<int[]> coordinates=new ArrayList<>();
        for(int i=0;i<shown.length();i++){
            JSONObject row=shown.optJSONObject(i);
            if(row==null)continue;
            int[] range=range(source.text,row.optJSONObject("range"));
            if(range==null)continue;
            labels.add(row.optString("message","Language server diagnostic"));
            coordinates.add(range);
        }
        showLocations("Server diagnostics",source,labels,coordinates);
    }

    private void query(int which){
        final Snapshot source=host.snapshot();
        final EditorLspClient client=connection;
        final long ticket=generation;
        final String uri=approvedUri;
        if(source==null||client==null||!approvedPath.equals(source.path)||source.start<0||source.end!=source.start){
            host.message("Place the cursor in the approved file.");return;
        }
        worker.execute(()->{
            try{
                if(ticket!=generation)return;
                if(!source.text.equals(lastSentText)){lastSentText=source.text;client.update(source.text);}
                JSONArray rows=which==1?client.completion(source.start):which==2?client.definition(source.start):
                    client.references(source.start,true);
                ui.post(()->{
                    if(disposed||ticket!=generation||!source.same(host.snapshot()))return;
                    if(which==1)showCompletions(source,rows);
                    else showReferences(source,uri,which,rows);
                });
            }catch(Exception error){ui.post(()->{if(!disposed&&ticket==generation)host.message(problem(error));});}
        });
    }

    private void showCompletions(Snapshot source,JSONArray rows){
        List<String> labels=new ArrayList<>(), texts=new ArrayList<>();
        List<int[]> positions=new ArrayList<>();
        for(int i=0;i<rows.length();i++){
            JSONObject row=rows.optJSONObject(i);
            if(row==null||row.optInt("insertTextFormat",1)!=1||row.has("additionalTextEdits")||row.has("command"))continue;
            String label=row.optString("label","");
            JSONObject edit=row.optJSONObject("textEdit");
            String next=edit==null?row.optString("insertText",label):edit.optString("newText","");
            int[] range=edit==null?new int[]{source.start,source.end}:range(source.text,edit.optJSONObject("range"));
            if(label.isEmpty()||next.length()>16384||range==null||next.indexOf('\0')>=0)continue;
            labels.add(label);texts.add(next);positions.add(range);
        }
        if(labels.isEmpty()){host.message("No supported plain-text completions.");return;}
        new AlertDialog.Builder(activity).setTitle("Language-server completions")
            .setItems(labels.toArray(new String[0]),(d,w)->{
                if(!source.same(host.snapshot())){host.message("The editor changed. Ask for completions again.");return;}
                int[] point=positions.get(w);
                host.replace(source,point[0],point[1],texts.get(w));
            }).setNegativeButton("Cancel",null).show();
    }

    private void showReferences(Snapshot source,String approved,int which,JSONArray rows){
        List<String> labels=new ArrayList<>();
        List<int[]> coordinates=new ArrayList<>();
        for(int i=0;i<rows.length();i++){
            JSONObject row=rows.optJSONObject(i);
            if(row==null||!approved.equals(row.optString("uri")))continue;
            JSONObject lspRange=row.optJSONObject("range");
            int[] range=range(source.text,lspRange);
            if(range==null)continue;
            int line=lspRange.optJSONObject("start").optInt("line")+1;
            labels.add(source.path+" : "+line);
            coordinates.add(range);
        }
        showLocations(which==2?"Definition":"References",source,labels,coordinates);
    }

    private void showLocations(String title,Snapshot source,List<String> labels,List<int[]> coordinates){
        if(labels.isEmpty()){host.message("No locations in the approved file.");return;}
        new AlertDialog.Builder(activity).setTitle(title).setItems(labels.toArray(new String[0]),(d,w)->{
            if(!source.same(host.snapshot())){host.message("The source changed. Run the language-server request again.");return;}
            int[] match=coordinates.get(w);
            host.select(source,match[0],match[1]);
        }).setNegativeButton("Close",null).show();
    }

    private static int[] range(String source,JSONObject value){
        if(value==null)return null;
        int a=position(source,value.optJSONObject("start")), b=position(source,value.optJSONObject("end"));
        return a<0||b<a?null:new int[]{a,b};
    }
    private static int position(String source,JSONObject position){
        if(position==null)return -1;
        int line=position.optInt("line",-1), column=position.optInt("character",-1);
        if(line<0||column<0)return -1;
        int at=0;
        for(int i=0;i<line;i++){
            int lf=source.indexOf('\n',at);
            if(lf<0)return -1;
            at=lf+1;
        }
        int end=source.indexOf('\n',at);
        if(end<0)end=source.length();
        if(end>at&&source.charAt(end-1)=='\r')end--;
        if(column>end-at)return -1;
        int offset=at+column;
        if(offset>0&&offset<source.length()&&Character.isHighSurrogate(source.charAt(offset-1))&&Character.isLowSurrogate(source.charAt(offset)))return -1;
        return offset;
    }

    private void disconnect(){
        generation++;
        if(queued!=null)ui.removeCallbacks(queued);
        queued=null;connecting=false;approvedPath="";approvedUri="";diagnostics=new JSONArray();diagnosticsVersion=0;
        lastSentText=null;
        EditorLspClient old=connection;
        connection=null;
        if(old!=null)old.disconnect();
    }

    @Override public void close(){
        disposed=true;disconnect();worker.shutdownNow();
    }
}
