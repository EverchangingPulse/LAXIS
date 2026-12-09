package org.nativelisp.studio;

import android.app.Activity;
import android.app.AlertDialog;
import android.os.Bundle;
import android.content.Intent;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.security.keystore.KeyGenParameterSpec;
import android.security.keystore.KeyProperties;
import java.security.KeyStore;
import java.security.KeyPairGenerator;
import java.security.PrivateKey;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.text.*;
import android.text.style.ForegroundColorSpan;
import android.view.*;
import android.view.inputmethod.EditorInfo;
import android.widget.*;
import org.json.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.Map;
import java.util.List;
import java.util.Collections;
import android.text.style.BackgroundColorSpan;
import java.util.concurrent.*;
import java.util.ArrayList;
import java.util.regex.*;

public final class StudioActivity extends Activity {
    static { System.loadLibrary("lisp_studio"); }
    public static byte[][] networkRequest(byte[][] args) throws IOException { return NetworkTransport.request(args); }
    private static volatile java.lang.ref.WeakReference<DevicePlatform> deviceBridge=new java.lang.ref.WeakReference<>(null);
    private DevicePlatform devices;
    public static byte[] deviceRequest(byte[] args){DevicePlatform d=deviceBridge.get();return d==null?"(false \"Android device bridge unavailable\")".getBytes(StandardCharsets.UTF_8):d.request(args);}
    static native byte[] nativeRequest(byte[] root,byte[] program,byte[] event,byte[] arg,byte[] buffer);
    static native boolean requiresNativeStartup();
    private static native byte[] nativeStartCompiled(byte[] root,byte[] source,byte[] image,
        byte[][] names,byte[][] companions,byte[] argument,byte[] buffer);
    private final ExecutorService worker=Executors.newSingleThreadExecutor();
    private LinearLayout shell;
    private FrameLayout windowFrame;
    private final class AutofillSafeShell extends LinearLayout {
        AutofillSafeShell(){super(StudioActivity.this);}
        // Android can request autofill while a dynamic text layout is being refreshed.
        @Override public void dispatchProvideAutofillStructure(ViewStructure structure,int flags){
            try{super.dispatchProvideAutofillStructure(structure,flags);}
            catch(IndexOutOfBoundsException e){((LaxisApplication)getApplication()).recordException("autofill snapshot",Thread.currentThread(),e);android.util.Log.w("LAXIS", "Unable to collect autofill structure while text is changing",e);}
        }
    }
    
    
    private String apkIdentity="APK version unavailable";
    private EditText editor;
    private EditorAnalysis editorAnalysis;
    private EditorRefactorRun editorRefactors;
    private RefactorFileTransaction refactorFiles;
    private static final java.util.concurrent.locks.ReentrantLock refactorWorkspaceGate=new java.util.concurrent.locks.ReentrantLock();
    private static final java.util.concurrent.atomic.AtomicInteger activeStudioInstances=new java.util.concurrent.atomic.AtomicInteger();
    private int[] previewFrame;
    private String[] previewButtons;
    private String previousBuffer="", program="";
    private boolean dark=true,busy=false;
    private int bg,panel,ink,muted,edge,accent,selected,toolbar,success;
    private AppearanceStyle appearance=AppearanceStyle.classic();
    private int[] renderPalette;
    private int[] delimiterPalette;
    private boolean lispAppearance;
    private AppearanceStyle legacyAppearance=AppearanceStyle.modern();
    private void readRenderStyle(JSONArray model){
        JSONArray style=model.optJSONArray(8);
        lispAppearance=style!=null&&style.length()==7;
        if(lispAppearance)appearance=new AppearanceStyle(style.optInt(0),style.optInt(1),style.optInt(2),style.optInt(3),style.optInt(4),style.optInt(5),style.optInt(6)!=0);
        else appearance=legacyAppearance;
        if(model.length()>10)accessoryEnabled=model.optBoolean(10,true);
        JSONArray colors=model.optJSONArray(9);renderPalette=null;
        if(colors!=null&&colors.length()==9){try{int[] next=new int[9];for(int i=0;i<next.length;i++)next[i]=Color.parseColor(colors.getString(i));renderPalette=next;}catch(IllegalArgumentException|JSONException ignored){renderPalette=null;}}
    }
    private String nativeLayoutInfo(){return apkIdentity+" | "+getPackageName();}
    private void loadLegacyAppearance(){
        android.content.SharedPreferences prefs=getPreferences(MODE_PRIVATE);AppearanceStyle defaults=AppearanceStyle.modern();
        legacyAppearance=new AppearanceStyle(prefs.getInt("style.button",defaults.buttonRadius),prefs.getInt("style.tab",defaults.tabRadius),prefs.getInt("style.window",defaults.windowRadius),prefs.getInt("style.gap",defaults.gap),prefs.getInt("style.border",defaults.border),prefs.getInt("style.accent",defaults.accent),prefs.getBoolean("style.underline",defaults.underline));
    }
    private void saveLegacyAppearance(AppearanceStyle style){
        legacyAppearance=style;getPreferences(MODE_PRIVATE).edit().putInt("style.button",style.buttonRadius).putInt("style.tab",style.tabRadius).putInt("style.window",style.windowRadius).putInt("style.gap",style.gap).putInt("style.border",style.border).putInt("style.accent",style.accent).putBoolean("style.underline",style.underline).apply();
    }
    private final WorkspaceViewports viewports=new WorkspaceViewports();
    private String activeFile="",layoutVariant="legacy",layoutNotice="Layout ready";
    private String lastWindow="";
    private boolean windowPending,keyboardVisible,initialized,adaptiveProtocol;
    private View bottomNavigation,lispKeys;
    private final java.util.List<View> keyboardAuxiliary=new java.util.ArrayList<>();
    private boolean accessoryEnabled=true;
    private boolean refocusEditor;
    private int dpFromPx(int px){return Math.round(px/getResources().getDisplayMetrics().density);}
    private void saveViewport(){if(editor!=null)viewports.save(activeFile,editor.getText().toString(),editor.getSelectionStart(),editor.getSelectionEnd(),editor.getScrollX(),editor.getScrollY());}
    private String stableLayoutDimensions(){
        int width=dpFromPx(shell.getWidth()),height=dpFromPx(shell.getHeight());
        if(android.os.Build.VERSION.SDK_INT>=30){
            // IME changes the visible content height, not the Studio layout class.
            // Rebuilding the editor during that animation drops Android input focus.
            WindowMetrics metrics=getWindowManager().getCurrentWindowMetrics();
            android.graphics.Rect bounds=metrics.getBounds();
            android.graphics.Insets bars=metrics.getWindowInsets().getInsetsIgnoringVisibility(
                WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout());
            width=dpFromPx(bounds.width()-bars.left-bars.right);
            height=dpFromPx(bounds.height()-bars.top-bars.bottom);
        }else if(keyboardVisible)height=Math.max(height,getResources().getConfiguration().screenHeightDp);
        return width>0&&height>0?"("+width+" "+height+")":"";
    }
    private void updateWindow(){
        if(!initialized||!adaptiveProtocol||isDestroyed()||shell.getWidth()==0||shell.getHeight()==0)return;
        android.graphics.Rect visible=new android.graphics.Rect();shell.getWindowVisibleDisplayFrame(visible);
        View decor=getWindow().getDecorView();WindowInsets insets=shell.getRootWindowInsets();
        boolean wasKeyboardVisible=keyboardVisible;
        keyboardVisible=android.os.Build.VERSION.SDK_INT>=30&&insets!=null?insets.isVisible(WindowInsets.Type.ime()):dpFromPx(decor.getHeight()-visible.height())>150;
        updateKeyboardChrome();
        if(wasKeyboardVisible!=keyboardVisible&&editor instanceof CodeEditor)updateCaretActions((CodeEditor)editor);
        String dimensions=stableLayoutDimensions();
        if(!dimensions.isEmpty()&&!dimensions.equals(lastWindow)){windowPending=true;dispatchWindow();}
    }
    private final Runnable resumeSelectionRefresh=this::dispatchWindow;
    private boolean editorSelecting(){
        if(!(editor instanceof CodeEditor))return false;
        int start=editor.hasFocus()?editor.getSelectionStart():-1;
        int end=editor.hasFocus()?editor.getSelectionEnd():-1;
        return ((CodeEditor)editor).selectionRefresh.blocks(start,end,android.os.SystemClock.uptimeMillis());
    }
    private void queueSelectionRefresh(){
        if(!windowPending||isDestroyed())return;
        eventHandler.removeCallbacks(resumeSelectionRefresh);
        eventHandler.postDelayed(resumeSelectionRefresh,SelectionRefreshGate.TOUCH_SETTLE_MS);
    }
    private void dispatchWindow(){
        if(!windowPending||busy||isDestroyed()||editorSelecting())return;
        String next=stableLayoutDimensions();
        if(next.isEmpty())return;
        windowPending=false;
        if(next.equals(lastWindow))return;lastWindow=next;request("window-layout",next);
    }
    private void updateKeyboardChrome(){
        if(bottomNavigation!=null)bottomNavigation.setVisibility(keyboardVisible?View.GONE:View.VISIBLE);
        if(lispKeys!=null)lispKeys.setVisibility(keyboardVisible&&accessoryEnabled&&editor!=null&&editor.hasFocus()?View.VISIBLE:View.GONE);
        boolean constrained=keyboardVisible&&dpFromPx(shell.getHeight())<340;
        for(View auxiliary:keyboardAuxiliary)auxiliary.setVisibility(constrained?View.GONE:View.VISIBLE);
    }
    private View keyboardKeys(){
        HorizontalScrollView scroll=new HorizontalScrollView(this);scroll.setHorizontalScrollBarEnabled(false);
        LinearLayout row=new LinearLayout(this);row.setGravity(Gravity.CENTER_VERTICAL);
        if(requiresNativeStartup()&&activeFile.endsWith(".lxs")){
            TextView actions=text("Actions","editor",13);
            actions.setGravity(Gravity.CENTER);
            actions.setContentDescription("Actions for the symbol or form at the cursor");
            actions.setBackground(controlSurface(panel,AppearanceStyle.Element.BUTTON,false,appearance));
            actions.setEnabled(false);actions.setAlpha(.45f);
            actions.setOnClickListener(v->{
                if(editor instanceof CodeEditor&&caretCandidate!=null)
                    showCaretActions(v,(CodeEditor)editor,activeFile,caretCandidate);
            });
            caretActionsButton=actions;
            row.addView(actions,new LinearLayout.LayoutParams(dp(78),-1));
        }
        if(requiresNativeStartup()&&activeFile.endsWith(".lxs")){
            TextView accept=text("Accept","editor",13);
            accept.setGravity(Gravity.CENTER);accept.setContentDescription("Accept inline suggestion");
            accept.setBackground(controlSurface(panel,AppearanceStyle.Element.BUTTON,false,appearance));
            accept.setVisibility(View.GONE);
            accept.setOnClickListener(v->{if(editor instanceof CodeEditor)((CodeEditor)editor).acceptInline();});
            inlineAcceptButton=accept;
            row.addView(accept,new LinearLayout.LayoutParams(dp(75),-1));
        }
        for(String key:new String[]{"(",")","[","]","'","\"",";","Tab","←","→"}){
            TextView button=text(key,"editor",16);button.setGravity(Gravity.CENTER);button.setBackground(controlSurface(panel,AppearanceStyle.Element.BUTTON,false,appearance));button.setContentDescription(key.equals("Tab")?"Indent":key);
            row.addView(button,new LinearLayout.LayoutParams(dp(48),-1));button.setOnClickListener(v->insertKey(key));
        }
        if(requiresNativeStartup()&&activeFile.endsWith(".lxs")){
            TextView speech=text("Dictate","editor",13);
            speech.setGravity(Gravity.CENTER);speech.setContentDescription("Dictate LAXIS code");
            speech.setBackground(controlSurface(panel,AppearanceStyle.Element.BUTTON,false,appearance));
            speech.setOnClickListener(v->beginCodeDictation());
            row.addView(speech,new LinearLayout.LayoutParams(dp(80),-1));
        }
        if(requiresNativeStartup()&&activeFile.endsWith(".lxs"))for(String[] tool:new String[][]{
            {"Select form","select-enclosing"}, {"Wrap ()","wrap-round"}, {"Wrap []","wrap-square"},
            {"Form ↑","move-up"}, {"Form ↓","move-down"}}){
            TextView button=text(tool[0],"editor",13);
            button.setGravity(Gravity.CENTER);
            button.setContentDescription(tool[0]);
            button.setBackground(controlSurface(panel,AppearanceStyle.Element.BUTTON,false,appearance));
            button.setOnClickListener(v->structuralEdit(tool[1]));
            row.addView(button,new LinearLayout.LayoutParams(dp(96),-1));
        }
        scroll.addView(row,new HorizontalScrollView.LayoutParams(-2,-1));scroll.setVisibility(View.GONE);lispKeys=scroll;return scroll;
    }
    private void insertKey(String key){
        if(editor==null||!editor.isEnabled())return;int start=Math.max(0,editor.getSelectionStart()),end=Math.max(0,editor.getSelectionEnd());
        if(key.equals("←")||key.equals("→")){editor.setSelection(Math.max(0,Math.min(editor.length(),end+(key.equals("←")?-1:1))));return;}
        editor.getText().replace(Math.min(start,end),Math.max(start,end),key.equals("Tab")?"  ":key);
    }
    private StudioLspPanel languagePanel;
    private void showLanguageServer(){
        if(languagePanel==null)languagePanel=new StudioLspPanel(this,new StudioLspPanel.Host(){
            @Override public StudioLspPanel.Snapshot snapshot(){
                if(editor==null||!editor.isEnabled()||!activeFile.endsWith(".lxs"))return null;
                return new StudioLspPanel.Snapshot(activeFile,editor.getText().toString(),
                    editor.getSelectionStart(),editor.getSelectionEnd());
            }
            @Override public void replace(StudioLspPanel.Snapshot expected,int start,int end,String text){
                EditText edit=editor;
                if(edit==null||!expected.same(snapshot())||start<0||end<start||end>edit.length()||
                   android.view.inputmethod.BaseInputConnection.getComposingSpanStart(edit.getText())>=0)return;
                edit.beginBatchEdit();
                try{edit.getText().replace(start,end,text);edit.setSelection(start+text.length());}
                finally{edit.endBatchEdit();}
            }
            @Override public void select(StudioLspPanel.Snapshot expected,int start,int end){
                EditText edit=editor;
                if(edit==null||!expected.same(snapshot())||start<0||end<start||end>edit.length())return;
                edit.requestFocus();edit.setSelection(start,end);
                edit.post(()->{if(editor==edit)edit.bringPointIntoView(start);});
            }
            @Override public void message(String text){refactorNotice(text);}
        });
        languagePanel.show();
    }

    private EditorSourceDebugger sourceDebugger;
    private Runnable debugPoll;
    private boolean debugCommandPending;

    private void toggleSourceBreakpoint(CodeEditor edit,int line){
        if(!requiresNativeStartup()||editor!=edit||!edit.isEnabled()||!activeFile.endsWith(".lxs")||line<1)return;
        final String path=activeFile,source=edit.getText().toString();
        if(sourceDebugger==null)sourceDebugger=new EditorSourceDebugger(this);
        EditorSourceDebugger debugger=sourceDebugger;
        worker.execute(()->{
            try{
                EditorSourceDebugger.Marker marker=debugger.toggle(path,source,line);
                runOnUiThread(()->{
                    if(!refactorSourceCurrent(edit,path,source))return;
                    edit.refresh();
                    refactorNotice(marker.enabled?"Breakpoint on line "+marker.boundLine:marker.detail);
                });
            }catch(Exception|LinkageError failure){runOnUiThread(()->refactorNotice(refactorFailure(failure)));}
        });
    }

    private void openSourceDebugger(){
        if(sourceDebugger==null)sourceDebugger=new EditorSourceDebugger(this);
        final EditorSourceDebugger debugger=sourceDebugger;
        final CodeEditor edit=editor instanceof CodeEditor?(CodeEditor)editor:null;
        final String path=activeFile,source=edit==null?"":edit.getText().toString();
 