package org.nativelisp.studio;

import android.app.Activity;
import android.os.Bundle;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.MotionEvent;
import android.view.View;
import android.widget.*;
import android.text.InputType;
import android.content.Intent;
import android.graphics.BitmapFactory;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public final class MainActivity extends Activity {
    static { System.loadLibrary("lisp_studio"); }
    static native String nativeEval(String source);
    static native String nativeAssembly(String source);
    static native void nativeReset();
    static native int[] nativeFrame();
    static native String[] nativeButtons();
    static native String nativeTouch(int action,int x,int y,String handler);
    private final ExecutorService engine=Executors.newSingleThreadExecutor();
    private EditText editor, handler, repl;
    private TextView console;
    private Preview preview;
    private LinearLayout workspace;
    private boolean busy;
    private final String defaultHandler="(let ((e (window-poll w))) (if (cons? e) (if (= (car e) 'click) (do (set clicks (+ clicks 1)) (draw-circle c 160 110 30 (rgb 30 220 140)) (window-render w) (print clicks)) e) unit))";
    private static final String DEMO="(def c (canvas 320 240 (rgb 19 24 35)))\n(def w (window \"Graphics test\" c))\n(def clicks 0)\n(draw-rect c 10 10 90 40 (rgb 45 110 210))\n(draw-line c 10 60 310 60 (rgb 255 220 80))\n(draw-circle c 160 110 30 (rgb 220 80 80))\n(def img (canvas 24 24 (rgb 90 160 255)))\n(draw-rect img 6 6 12 12 (rgb 255 255 255))\n(draw-image c img 270 85)\n(window-button w \"test\" \"Tap to test\" (center 320 140) 180 140 40)\n(window-render w)\n(assert-equal 16777215 (pixel c 280 95))\n(print \"Graphics ready; tap the button\")";
    private int dp(float v){return Math.round(v*getResources().getDisplayMetrics().density);}
    private EditText field(String hint,int lines){EditText e=new EditText(this);e.setTypeface(android.graphics.Typeface.MONOSPACE);e.setTextSize(13);e.setHint(hint);e.setGravity(48);e.setInputType(InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_FLAG_MULTI_LINE|InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);e.setMinLines(lines);return e;}
    private void label(LinearLayout parent,String text){TextView v=new TextView(this);v.setText(text);v.setPadding(dp(6),dp(8),dp(6),dp(2));parent.addView(v);}
    private Button action(LinearLayout parent,String title,Runnable run){Button b=new Button(this);b.setText(title);b.setAllCaps(false);b.setOnClickListener(v->run.run());parent.addView(b,new LinearLayout.LayoutParams(0,-2,1));return b;}
    private LinearLayout row(){LinearLayout r=new LinearLayout(this);r.setOrientation(LinearLayout.HORIZONTAL);workspace.addView(r);return r;}
    @Override public void onCreate(Bundle b){super.onCreate(b);ScrollView scroll=new ScrollView(this);workspace=new LinearLayout(this);workspace.setOrientation(1);workspace.setPadding(dp(10),dp(30),dp(10),dp(24));scroll.addView(workspace);setContentView(scroll);
        label(workspace,"NATIVE LISP STUDIO / 0.6.1 PREVIEW");
        editor=field("Lisp source",8);editor.setMaxLines(14);editor.setText(getPreferences(0).getString("source",DEMO));workspace.addView(editor,new LinearLayout.LayoutParams(-1,-2));
        LinearLayout tools=row();action(tools,"Run",()->runCode(editor.getText().toString(),false));action(tools,"ARM64",()->runCode(editor.getText().toString(),true));action(tools,"Save",()->{getPreferences(0).edit().putString("source",editor.getText().toString()).apply();log("Saved locally.");});
        tools=row();action(tools,"Graphics demo",()->{editor.setText(DEMO);handler.setText(defaultHandler);runCode(DEMO,false);});action(tools,"Core smoke test",()->runCode("(do (assert-equal 10 (reduce + '(1 2 3 4))) (assert-equal '(4 9) (for/list ((x '(2 3))) (* x x))) (assert-equal 9223372036854775808n (+ 9223372036854775807n 1)) (assert-equal '(30 42) (parallel (+ 10 20) (* 6 7))) (print \"Core smoke test passed\"))",false));action(tools,"Reset",()->submit(()->{nativeReset();return "Runtime reset";}));
        label(workspace,"GRAPHICAL WINDOW");preview=new Preview();workspace.addView(preview,new LinearLayout.LayoutParams(-1,dp(250)));
        tools=row();action(tools,"Import image",()->{Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT);i.setType("image/*");i.addCategory(Intent.CATEGORY_OPENABLE);startActivityForResult(i,42);});
        label(workspace,"Touch handler (evaluated after release)");handler=field("Lisp event handler",2);handler.setMaxLines(5);handler.setText(defaultHandler);workspace.addView(handler);
        label(workspace,"REPL");repl=field("(+ 1 2)",1);workspace.addView(repl);tools=row();action(tools,"Evaluate",()->runCode(repl.getText().toString(),false));action(tools,"Clear console",()->console.setText(""));
        label(workspace,"CONSOLE");console=new TextView(this);console.setTypeface(android.graphics.Typeface.MONOSPACE);console.setTextIsSelectable(true);workspace.addView(console);log("Ready. Run the graphics demo, then tap its button.");
    }
    private void log(String s){if(s!=null&&!s.isEmpty()){console.append(s+"\n");}}
    private interface Operation {String execute() throws Exception;}
    private void submit(Operation op){if(busy){log("Runtime busy");return;}busy=true;engine.execute(()->{String output;int[] frame=null;String[] buttons=new String[0];try{output=op.execute();frame=nativeFrame();buttons=nativeButtons();}catch(Exception e){output="Error: "+e;}final String result=output;final int[] pixels=frame;final String[] labels=buttons;runOnUiThread(()->{busy=false;if(isDestroyed())return;log(result);preview.update(pixels,labels);});});}
    private void runCode(String s,boolean asm){submit(()->asm?nativeAssembly(s):nativeEval(s));}
    @Override protected void onActivityResult(int request,int result,Intent data){super.onActivityResult(request,result,data);if(request!=42||result!=RESULT_OK||data==null||data.getData()==null)return;final android.net.Uri uri=data.getData();submit(()->{BitmapFactory.Options bounds=new BitmapFactory.Options();bounds.inJustDecodeBounds=true;try(InputStream in=getContentResolver().openInputStream(uri)){BitmapFactory.decodeStream(in,null,bounds);}if(bounds.outWidth<=0||bounds.outHeight<=0||bounds.outWidth>4096||bounds.outHeight>4096)throw new IOException("Image dimensions must be 1..4096");Bitmap image;try(InputStream in=getContentResolver().openInputStream(uri)){image=BitmapFactory.decodeStream(in);}if(image==null)throw new IOException("Unsupported image");File f=new File(getFilesDir(),"imported.ppm");try(OutputStream out=new BufferedOutputStream(new FileOutputStream(f))){out.write(("P6\n"+image.getWidth()+" "+image.getHeight()+"\n255\n").getBytes(StandardCharsets.US_ASCII));int[] line=new int[image.getWidth()];for(int y=0;y<image.getHeight();y++){image.getPixels(line,0,line.length,0,y,line.length,1);for(int p:line){out.write(p>>16);out.write(p>>8);out.write(p);}}}finally{image.recycle();}return nativeEval("(def imported-image (load-image \""+f.getAbsolutePath()+"\"))")+"\nUse (draw-image c imported-image 0 0)";});}
    @Override protected void onDestroy(){engine.execute(MainActivity::nativeReset);engine.shutdown();super.onDestroy();}
    private final class Preview extends GraphicsSurface {
        Preview(){super(MainActivity.this);setContentDescription("Lisp graphics preview");}
        @Override public boolean onTouchEvent(MotionEvent e){if(!hasFrame()||busy)return false;int a=e.getActionMasked();if(a!=MotionEvent.ACTION_DOWN&&a!=MotionEvent.ACTION_UP&&a!=MotionEvent.ACTION_CANCEL)return true;int x=logicalX(e.getX()),y=logicalY(e.getY());String h=handler.getText().toString();if(a==MotionEvent.ACTION_DOWN){getParent().requestDisallowInterceptTouchEvent(true);engine.execute(()->nativeTouch(a,x,y,""));}else{getParent().requestDisallowInterceptTouchEvent(false);submit(()->nativeTouch(a,x,y,h));if(a==MotionEvent.ACTION_UP)performClick();}return true;}
        @Override public boolean performClick(){super.performClick();return true;}
    }
}
