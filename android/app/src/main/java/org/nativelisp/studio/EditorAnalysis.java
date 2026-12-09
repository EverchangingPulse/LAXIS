package org.nativelisp.studio;

import android.content.res.AssetManager;
import android.os.Handler;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import org.json.JSONArray;

/** Android transport for the checked LAXIS editor service. All analysis is off the UI thread. */
final class EditorAnalysis implements AutoCloseable {
    static final int MAX_SOURCE = 1024 * 1024;
    private static final long COLOR_DELAY_MS = 60;
    private final AssetManager assets;
    private final Handler ui;
    private final ExecutorService worker = Executors.newSingleThreadExecutor();
    private final Runnable submit = this::drain;
    private Request pendingIndent, pendingColors;
    private boolean running, loaded, closed;

    interface Reply {
        void finish(int[] delimiterSpans, String indentation);
    }

    private static final class Request {
        final String text, unit;
        final int caret;
        final Reply reply;
        Request(String text, int caret, String unit, Reply reply) {
            this.text=text; this.caret=caret; this.unit=unit; this.reply=reply;
        }
    }

    EditorAnalysis(AssetManager assets, Handler ui) {
        this.assets=assets; this.ui=ui;
    }

    // Only the worker thread touches the native service instance or loaded state.
    private static native byte[] nativeEditorAnalyze(byte[] module, byte[] image, byte[] input,
                                                     int caret, byte[] indentUnit);
    private static byte[] utf8(String value) { return value.getBytes(StandardCharsets.UTF_8); }

    private byte[] asset(String path, int limit) throws IOException {
        try(InputStream in=assets.open(path); ByteArrayOutputStream out=new ByteArrayOutputStream()){
            byte[] chunk=new byte[4096];
            for(int n;(n=in.read(chunk))!=-1;){
                if(n>limit-out.size())throw new IOException("Oversized editor analysis asset");
                out.write(chunk,0,n);
            }
            return out.toByteArray();
        }
    }

    void request(String text, int caret, String unit, Reply reply) {
        if(closed)return;
        if(text.length()>MAX_SOURCE){ reply.finish(null,""); return; }
        Request req=new Request(text,caret,unit,reply);
        if(caret>=0){pendingIndent=req;pendingColors=null;}
        else pendingColors=req;
        ui.removeCallbacks(submit);
        if(caret>=0)drain();
        else ui.postDelayed(submit,COLOR_DELAY_MS);
    }

    private void drain(){
        if(closed||running)return;
        final Request request=pendingIndent!=null?pendingIndent:pendingColors;
        if(request==null)return;
        if(pendingIndent==request)pendingIndent=null;
        if(pendingColors==request)pendingColors=null;
        running=true;
        worker.execute(()->{
            int[] spans=null;
            String indent="";
            try{
                byte[] module=loaded?null:asset("docs/editor-delimiters.lxs",64*1024);
                byte[] image=loaded||!StudioActivity.requiresNativeStartup()?null:
                    asset("compiled/editor-delimiters.lxc",4*1024*1024);
                byte[] result=nativeEditorAnalyze(module,image,utf8(request.text),request.caret,utf8(request.unit));
                if(result!=null){
                    JSONArray envelope=new JSONArray(new String(result,StandardCharsets.UTF_8));
                    if(envelope.getBoolean(0)){
                        loaded=true;
                        JSONArray analysis=envelope.getJSONArray(1);
                        JSONArray rows=analysis.getJSONArray(0);
                        if(rows.length()>request.text.length())throw new IOException("Invalid delimiter count");
                        spans=new int[rows.length()*2];
                        for(int i=0;i<rows.length();++i){
                            JSONArray row=rows.getJSONArray(i);
                            spans[2*i]=row.getInt(0); spans[2*i+1]=row.getInt(1);
                        }
                        indent=analysis.getString(1);
                        if(indent.length()>MAX_SOURCE||!indent.matches("[ \t]*"))throw new IOException("Invalid indentation");
                    }
                }
            }catch(Exception|LinkageError failure){
                spans=null; indent="";
                android.util.Log.w("LAXIS","Editor analysis was not available",failure);
            }
            final int[] resultSpans=spans;
            final String resultIndent=indent;
            ui.post(()->{
                if(closed)return;
                running=false;
                request.reply.finish(resultSpans,resultIndent);
                drain();
            });
        });
    }

    // If typing continued after Enter, preserve those characters and move the caret with them.
    // A changed prefix/suffix, another newline, or a moved selection makes the old result stale.
    static boolean canIndent(String original, int caret, String current, int start, int end){
        if(caret<=0||caret>original.length()||original.charAt(caret-1)!='\n')return false;
        int extra=current.length()-original.length();
        if(extra<0||start!=end||start<caret||start>caret+extra||
            !current.regionMatches(0,original,0,caret)||
            !current.regionMatches(caret+extra,original,caret,original.length()-caret))return false;
        for(int i=caret;i<caret+extra;++i)
            if(current.charAt(i)=='\n'||current.charAt(i)=='\r')return false;
        return true;
    }

    @Override public void close(){
        closed=true;
        pendingIndent=null; pendingColors=null;
        ui.removeCallbacks(submit);
        worker.shutdownNow();
    }
}
