package org.nativelisp.studio;

import android.os.Handler;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import org.json.JSONArray;

/** Android transport for the checked LAXIS editor service. All analysis is off the UI thread. */
final class EditorAnalysis implements AutoCloseable {
    static final int MAX_SOURCE = 1024 * 1024;
    private static final long COLOR_DELAY_MS = 60;
    private static final class NativeLibrary {
        static { System.loadLibrary("laxis_editor"); }
        static void ensureLoaded() {}
    }
    private ByteBuffer input,output;
    private final Handler ui;
    private final ExecutorService worker = Executors.newSingleThreadExecutor();
    private final Runnable submit = this::drain;
    private Request pendingIndent, pendingColors;
    private boolean running, closed;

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

    EditorAnalysis(Handler ui) { this.ui=ui; }

    private static native long nativeEditorAnalyze(ByteBuffer input, long inputBytes,
                                                     ByteBuffer output, long outputBytes);

    private static native long nativeInlineSuggestion(ByteBuffer input, long inputBytes,
                                                       ByteBuffer output, long outputBytes);

    // Pack the existing UTF-8 snapshot and caret, then return the service response.
    static byte[] inlineSuggestion(byte[] source, int caret, byte[] indent) {
        if(source.length>65536||caret<=0||caret>source.length||indent.length>8)return null;
        final int size=8+indent.length+source.length;
        ByteBuffer in=ByteBuffer.allocateDirect(size).order(ByteOrder.LITTLE_ENDIAN);
        in.putInt(caret).putInt(indent.length).put(indent).put(source);
        ByteBuffer out=ByteBuffer.allocateDirect(1024);
        NativeLibrary.ensureLoaded();
        long bytes=nativeInlineSuggestion(in,size,out,out.capacity());
        if(bytes<=0||bytes>out.capacity())return null;
        byte[] response=new byte[(int)bytes];
        out.get(response);
        return response;
    }

    // Pack the platform's UTF-16 indices and existing indentation setting.
    private byte[] analyze(Request request) throws IOException {
        final int chars=request.text.length(), inputBytes=8+chars*2;
        final int outputBytes=1024+Math.min(chars,65536)*20;
        if(input==null||input.capacity()<inputBytes)
            input=ByteBuffer.allocateDirect(inputBytes).order(ByteOrder.LITTLE_ENDIAN);
        if(output==null||output.capacity()<outputBytes)output=ByteBuffer.allocateDirect(outputBytes);
        final int indentWidth;
        switch(request.unit){
            case "\t": indentWidth=1; break;
            case "  ": indentWidth=2; break;
            case "    ": indentWidth=4; break;
            default: throw new IOException("Invalid indentation setting");
        }
        input.clear();
        input.putInt(request.caret).putInt(indentWidth);
        input.asCharBuffer().put(request.text);
        output.clear();
        NativeLibrary.ensureLoaded();
        long bytes=nativeEditorAnalyze(input,inputBytes,output,outputBytes);
        if(bytes<=0||bytes>outputBytes)throw new IOException("Invalid native editor response");
        byte[] response=new byte[(int)bytes];
        output.get(response);
        return response;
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
                byte[] result=analyze(request);
                if(result!=null){
                    JSONArray envelope=new JSONArray(new String(result,StandardCharsets.UTF_8));
                    if(envelope.getBoolean(0)){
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
