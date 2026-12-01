package org.nativelisp.studio;

import android.app.Activity;
import android.app.AlertDialog;
import android.os.SystemClock;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.graphics.Bitmap;
import android.graphics.Rect;
import android.view.MotionEvent;
import android.view.PixelCopy;
import android.view.WindowManager;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public class GraphicsTestActivity extends Activity {
    private final ExecutorService engine = Executors.newSingleThreadExecutor();
    private final Handler ui = new Handler(Looper.getMainLooper());
    private final StringBuilder report = new StringBuilder();
    private File directory;
    private GraphicsSurface surface;
    private TextView heading;
    private List<Sample> before, after;
    private String handler;
    private int[] tap;
    private boolean ready, finished, pressed, destroyed;
    private int checks;
    private LocalTestTransport local;
    private int localIndex, localCount;

    private static final class Sample {
        final int x,y,color;
        final String label;
        Sample(String line) {
            String[] parts=line.trim().split("\\s+",4);
            if(parts.length<3) throw new IllegalArgumentException("Expected x y RRGGBB [label]");
            x=Integer.parseInt(parts[0]);y=Integer.parseInt(parts[1]);
            color=Integer.parseInt(parts[2],16);
            if(color<0||color>0xffffff) throw new IllegalArgumentException("Invalid RGB");
            label=parts.length==4?parts[3]:line;
        }
    }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        String id=getIntent().getStringExtra("run_id");
        boolean localMode=this instanceof LocalGraphicsTestActivity;
        if(!localMode){
            if(id==null||!id.matches("[A-Za-z0-9_-]{1,80}")){finish();return;}
            directory=new File(getFilesDir(),"graphics-tests/"+id);
            if(!directory.isDirectory()){finish();return;}
        }
        LinearLayout root=new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        heading=new TextView(this);heading.setSingleLine(true);heading.setText("Native Lisp graphics test / "+id);heading.setPadding(12,12,12,12);
        root.addView(heading,new LinearLayout.LayoutParams(-1,-2));
        surface=new GraphicsSurface(this){
            @Override public boolean onTouchEvent(MotionEvent event){return handleTouch(event);}
        };
        root.addView(surface,new LinearLayout.LayoutParams(-1,0,1));
        setContentView(root);
        if(localMode){
            try {
                String token=getIntent().getStringExtra("token");
                int port=Integer.parseInt(getIntent().getStringExtra("port"));
                localCount=Integer.parseInt(getIntent().getStringExtra("count"));
                if(localCount<1||localCount>100)throw new IllegalArgumentException("Invalid case count");
                local=new LocalTestTransport(port,token);
                heading.setText("Local graphical test session");
                new AlertDialog.Builder(this).setTitle("Run local Lisp tests?")
                    .setMessage("A local Termux process requests execution of "+localCount+" test cases. Continue only if you just started the trusted test runner.")
                    .setPositiveButton("Run tests",(dialog,which)->nextLocalCase())
                    .setNegativeButton("Cancel",(dialog,which)->finish()).setOnCancelListener(dialog->finish()).show();
            }catch(Exception e){heading.setText("Invalid local test request: "+e);}
        }else startCase();
    }

    private void nextLocalCase(){
        if(destroyed)return;
        if(localIndex>=localCount){heading.setText("All local cases finished; see Termux report");return;}
        finished=false;ready=false;pressed=false;checks=0;tap=null;handler=null;report.setLength(0);
        heading.setText("Loading case "+(localIndex+1)+" / "+localCount);
        directory=new File(getCacheDir(),"local-graphics/"+local.token+"/"+localIndex);
        final int index=localIndex;
        final File target=directory;
        engine.execute(()->{try{local.fetch(index,target);ui.post(()->{if(!destroyed)startCase();});}
            catch(Exception e){ui.post(()->{if(!destroyed)heading.setText("Local transfer failed: "+e);});}});
    }

    private void startCase(){
        try {
            write("status.txt","RUNNING\n");
            before=samples("before.tsv");after=samples("after.tsv");
            if(before.isEmpty()) throw new IOException("before.tsv must contain at least one sample");
            File tapFile=new File(directory,"tap.txt");
            if(tapFile.isFile()){
                String[] xy=read(tapFile).trim().split("\\s+");
                if(xy.length!=2)throw new IOException("tap.txt must contain x y");
                tap=new int[]{Integer.parseInt(xy[0]),Integer.parseInt(xy[1])};
                handler=read(new File(directory,"handler.lisp")).replace("@CASE_DIR@",directory.getAbsolutePath());
                if(after.isEmpty())throw new IOException("Touch test requires after.tsv");
            }
            String source=read(new File(directory,"source.lisp")).replace("@CASE_DIR@",directory.getAbsolutePath());
            engine.execute(()->evaluate(source));
        }catch(Exception e){fail(e.toString());}
    }

    private static String read(File f)throws IOException {
        try(InputStream in=new FileInputStream(f);ByteArrayOutputStream out=new ByteArrayOutputStream()){
            byte[] buf=new byte[8192];int n;while((n=in.read(buf))!=-1)out.write(buf,0,n);
            return new String(out.toByteArray(),StandardCharsets.UTF_8);
        }
    }
    private List<Sample> samples(String name)throws IOException {
        List<Sample> result=new ArrayList<>();File f=new File(directory,name);
        if(!f.isFile())return result;
        for(String line:read(f).split("\\r?\\n"))if(!line.trim().isEmpty()&&!line.trim().startsWith("#"))result.add(new Sample(line));
        return result;
    }
    private void write(String name,String value)throws IOException {
        File tmp=new File(directory,name+".tmp"),dest=new File(directory,name);
        try(OutputStream out=new FileOutputStream(tmp)){out.write(value.getBytes(StandardCharsets.UTF_8));}
        if(!tmp.renameTo(dest))throw new IOException("Cannot publish "+name);
    }
    private void record(String message){report.append(message).append('\n');}
    private void publish(String status){
        try{write("report.txt",report.toString());write("status.txt",status+"\n");}
        catch(IOException e){heading.setText("Report error: "+e);return;}
        if(local!=null&&(status.equals("PASS")||status.equals("FAIL"))){
            final File source=directory;final int index=localIndex;
            engine.execute(()->{try{local.upload(index,source);ui.post(()->{if(!destroyed){localIndex++;nextLocalCase();}});}
                catch(Exception e){ui.post(()->{if(!destroyed)heading.setText("Result transfer failed: "+e);});}});
        }
    }
    private void fail(String message){if(finished||destroyed)return;finished=true;ready=false;record("FAIL: "+message);heading.setText("FAIL: "+message);publish("FAIL");}
    private void pass(){if(finished||destroyed)return;finished=true;ready=false;record("PASS: "+checks+" Android display/input checks");heading.setText("PASS: "+checks+" checks");publish("PASS");}
    private void checkResult(String result){if(!"true".equals(result.trim()))throw new IllegalStateException("Expected true, got "+result);}
    private void evaluate(String source){
        try{
            MainActivity.nativeReset();checkResult(MainActivity.nativeEval(source));
            int[] frame=MainActivity.nativeFrame();String[] buttons=MainActivity.nativeButtons();
            ui.post(()->{if(destroyed)return;record("PASS: Lisp source assertions");checks++;show(frame,buttons,before,false);});
        }catch(Throwable e){ui.post(()->fail(e.toString()));}
    }
    private void show(int[] frame,String[] buttons,List<Sample> samples,boolean afterTouch){
        if(finished||destroyed)return;
        if(frame==null||frame.length<2){fail("No graphical window returned by native runtime");return;}
        surface.update(frame,buttons);
        for(Sample s:samples)if(s.x<0||s.y<0||s.x>=frame[0]||s.y>=frame[1]){fail("Sample outside canvas: "+s.label);return;}
        if(tap!=null&&(tap[0]<0||tap[1]<0||tap[0]>=frame[0]||tap[1]>=frame[1])){fail("Tap outside canvas");return;}
        ui.postDelayed(()->capture(samples,afterTouch,0),250);
    }
    private void capture(List<Sample> samples,boolean afterTouch,int attempt){
        if(finished||destroyed)return;
        int width=surface.getWidth(),height=surface.getHeight();
        if(width<=0||height<=0||!hasWindowFocus()){
            if(attempt>=30){fail("Window did not obtain focus; unlock screen and keep app visible");return;}
            ui.postDelayed(()->capture(samples,afterTouch,attempt+1),200);return;
        }
        int[] loc=new int[2];surface.getLocationInWindow(loc);
        Rect rect=new Rect(loc[0],loc[1],loc[0]+width,loc[1]+height);
        Bitmap screenshot=Bitmap.createBitmap(width,height,Bitmap.Config.ARGB_8888);
        try{
            PixelCopy.request(getWindow(),rect,screenshot,result->{
                if(destroyed||finished){screenshot.recycle();return;}
                if(result!=PixelCopy.SUCCESS){screenshot.recycle();if(attempt>=30){fail("PixelCopy error "+result);return;}ui.postDelayed(()->capture(samples,afterTouch,attempt+1),200);return;}
                try{
                    for(Sample sample:samples){
                        int x=surface.viewX(sample.x),y=surface.viewY(sample.y);
                        int actual=screenshot.getPixel(x,y)&0xffffff;
                        if(!near(actual,sample.color))throw new IllegalStateException(String.format("%s: expected #%06x, got #%06x",sample.label,sample.color,actual));
                        record(String.format("PASS: %s (#%06x)",sample.label,actual));checks++;
                    }
                    try(OutputStream out=new FileOutputStream(new File(directory,afterTouch?"after.png":"before.png"))){if(!screenshot.compress(Bitmap.CompressFormat.PNG,100,out))throw new IOException("PNG encoding failed");}
                    if(afterTouch||tap==null){pass();return;}
                    int[] screen=new int[2];surface.getLocationOnScreen(screen);
                    int x=screen[0]+surface.viewX(tap[0]),y=screen[1]+surface.viewY(tap[1]);
                    ready=true;heading.setText("Ready for test runner touch");record("READY: screen coordinates "+x+" "+y);publish("READY "+x+" "+y);
                    if(local!=null)ui.postDelayed(()->dispatchLocalTap(),100);
                }catch(Exception e){fail(e.toString());}finally{screenshot.recycle();}
            },ui);
        }catch(Exception e){screenshot.recycle();fail(e.toString());}
    }
    private void dispatchLocalTap(){
        if(!ready||finished||destroyed)return;
        long now=SystemClock.uptimeMillis();
        float x=surface.viewX(tap[0]),y=surface.viewY(tap[1]);
        for(int action:new int[]{MotionEvent.ACTION_DOWN,MotionEvent.ACTION_UP}){
            MotionEvent event=MotionEvent.obtain(now,SystemClock.uptimeMillis(),action,x,y,0);
            try{surface.dispatchTouchEvent(event);}finally{event.recycle();}
        }
    }
    private static boolean near(int a,int b){for(int shift=0;shift<=16;shift+=8)if(Math.abs(((a>>shift)&255)-((b>>shift)&255))>8)return false;return true;}
    private boolean handleTouch(MotionEvent e){
        if(!ready||finished||!surface.hasFrame())return true;
        int action=e.getActionMasked(),x=surface.logicalX(e.getX()),y=surface.logicalY(e.getY());
        if(action==MotionEvent.ACTION_DOWN){pressed=true;engine.execute(()->MainActivity.nativeTouch(0,x,y,""));}
        else if(action==MotionEvent.ACTION_CANCEL){pressed=false;engine.execute(()->MainActivity.nativeTouch(3,x,y,""));}
        else if(action==MotionEvent.ACTION_UP&&pressed){
            pressed=false;ready=false;heading.setText("Checking Lisp event and updated display");
            engine.execute(()->{try{
                checkResult(MainActivity.nativeTouch(1,x,y,handler));
                int[] frame=MainActivity.nativeFrame();String[] buttons=MainActivity.nativeButtons();
                ui.post(()->{if(destroyed)return;record(local==null?"PASS: Android system touch -> native event -> Lisp callback":"PASS: synthetic View touch -> native event -> Lisp callback");checks++;show(frame,buttons,after,true);});
            }catch(Throwable ex){ui.post(()->fail(ex.toString()));}});
        }
        return true;
    }
    @Override protected void onDestroy(){destroyed=true;engine.execute(MainActivity::nativeReset);engine.shutdown();super.onDestroy();}
}
