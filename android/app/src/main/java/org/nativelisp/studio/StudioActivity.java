package org.nativelisp.studio;

import android.app.Activity;
import android.app.AlertDialog;
import android.os.Bundle;
import android.content.Intent;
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
        keyboardVisible=android.os.Build.VERSION.SDK_INT>=30&&insets!=null?insets.isVisible(WindowInsets.Type.ime()):dpFromPx(decor.getHeight()-visible.height())>150;
        updateKeyboardChrome();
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
        for(String key:new String[]{"(",")","[","]","'","\"",";","Tab","←","→"}){
            TextView button=text(key,"editor",16);button.setGravity(Gravity.CENTER);button.setBackground(controlSurface(panel,AppearanceStyle.Element.BUTTON,false,appearance));button.setContentDescription(key.equals("Tab")?"Indent":key);
            row.addView(button,new LinearLayout.LayoutParams(dp(48),-1));button.setOnClickListener(v->insertKey(key));
        }
        scroll.addView(row,new HorizontalScrollView.LayoutParams(-2,-1));scroll.setVisibility(View.GONE);lispKeys=scroll;return scroll;
    }
    private void insertKey(String key){
        if(editor==null||!editor.isEnabled())return;int start=Math.max(0,editor.getSelectionStart()),end=Math.max(0,editor.getSelectionEnd());
        if(key.equals("←")||key.equals("→")){editor.setSelection(Math.max(0,Math.min(editor.length(),end+(key.equals("←")?-1:1))));return;}
        editor.getText().replace(Math.min(start,end),Math.max(start,end),key.equals("Tab")?"  ":key);
    }
    @Override public void onConfigurationChanged(android.content.res.Configuration configuration){super.onConfigurationChanged(configuration);shell.post(this::updateWindow);}

    private static final int EXPORT_DOCUMENT=903, IMPORT_SOURCE=904, SAVE_SOURCE=905, SHARED_STORAGE_SETTINGS=906, CHAT_ATTACH_DOCUMENT=907;
    private static final int SOURCE_LIMIT=1024*1024;
    private String pendingSource;
    private ChatGptConnection chat;
    private final ExecutorService terminalWorker=Executors.newSingleThreadExecutor();
    private TerminalSessions terminals;
    private LocalBuildService buildService;
    private EditText terminalInput;
    private View terminalLog, terminalArea;
    private LinearLayout.LayoutParams terminalParams;
    private float terminalNormalWeight;
    private boolean terminalExpanded;
    private String terminalDraft="";
    private boolean terminalBusy=false;
    private boolean assistantBusy=false;
    private GitRuntime git;
    private boolean gitBusy;
    private JSONObject wikiDisplay;
    private float wikiArticleSizeSp=14f;
    private float codeEditorSizeSp=13f;
    private JSONObject wikiDisplay()throws IOException,JSONException {
        if(wikiDisplay==null){
            try(InputStream in=getAssets().open("docs/wiki-display.json");ByteArrayOutputStream data=new ByteArrayOutputStream()){
                byte[] chunk=new byte[4096];int size;
                while((size=in.read(chunk))!=-1){
                    if(data.size()+size>786432)throw new IOException("Wiki display data is too large");
                    data.write(chunk,0,size);
                }
                wikiDisplay=new JSONObject(new String(data.toByteArray(),StandardCharsets.UTF_8));
            }
        }
        return wikiDisplay;
    }
    private void wikiSpan(SpannableStringBuilder text,Object span,int start){
        if(start<text.length())text.setSpan(span,start,text.length(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
    }
    private void wikiDisplayRuns(SpannableStringBuilder text,JSONArray runs,JSONObject pages)throws JSONException {
        for(int i=0;i<runs.length();i++){
            JSONArray run=runs.getJSONArray(i);int start=text.length();
            text.append(run.getString(0));String target=run.getString(1);
            switch(run.optString(2)){
                case "heading":case "bold":wikiSpan(text,new android.text.style.StyleSpan(Typeface.BOLD),start);break;
                case "code":wikiSpan(text,new android.text.style.TypefaceSpan("monospace"),start);break;
                default:break;
            }
            if(!target.isEmpty()&&pages.has(target))
                wikiSpan(text,new android.text.style.ClickableSpan(){
                    @Override public void onClick(View view){request("wiki-search",target);}
                },start);
        }
    }
    // g-wiki chooses this node and the current query. The Android view paints
    // the packaged LAXIS renderer's text/link/style runs and dispatches its links.
    private View wikiArticle(String fallback,String query,JSONArray forced){
        TextView article=text("","editor",14);article.setPadding(dp(12),dp(8),dp(12),dp(12));
        article.setLinkTextColor(accent);
        article.setMovementMethod(android.text.method.LinkMovementMethod.getInstance());
        try{
            JSONObject catalogue=wikiDisplay(),pages=catalogue.getJSONObject("pages");
            String key=query.toLowerCase(java.util.Locale.ROOT);
            if(!pages.has(key))key=catalogue.getJSONObject("aliases").optString(key,key);
            JSONArray page=pages.optJSONArray(key);
            if(forced.length()>0){
                SpannableStringBuilder styled=new SpannableStringBuilder();
                wikiDisplayRuns(styled,forced,pages);article.setText(styled);
            }else if(page==null)article.setText(fallback);
            else{
                SpannableStringBuilder styled=new SpannableStringBuilder(page.getString(0));
                wikiSpan(styled,new android.text.style.StyleSpan(Typeface.BOLD),0);
                wikiSpan(styled,new android.text.style.RelativeSizeSpan(1.35f),0);
                styled.append("\n\n");
                wikiDisplayRuns(styled,page.getJSONArray(1),pages);
                JSONArray markup=page.optJSONArray(3);
                if(markup!=null){
                    styled.append("\n\n");int start=styled.length();styled.append("Example");
                    wikiSpan(styled,new android.text.style.StyleSpan(Typeface.BOLD),start);
                    styled.append("\n");wikiDisplayRuns(styled,markup,pages);
                }
                wikiDisplayRuns(styled,page.getJSONArray(2),pages);
                article.setText(styled);
            }
        }catch(IOException|JSONException e){
            android.util.Log.w("LAXIS","Packaged Wiki formatting is not available",e);
            article.setText("Wiki formatting is not available.\n\n"+fallback);
        }
        return new WikiArticleViewport(this,article,wikiArticleSizeSp,size->wikiArticleSizeSp=size);
    }
    private TextView gitProgressText;
    private TextView gitProgressHeadline;
    private ScrollView gitProgressScroll;
    private final java.util.ArrayDeque<String> gitProgressHistory=new java.util.ArrayDeque<>();
    private String gitProgressStage="";
    private long gitProgressStarted;
    private long gitProgressRun;
    private final Runnable gitProgressTick=new Runnable(){
        @Override public void run(){if(!gitProgressStage.isEmpty()&&!isDestroyed()){refreshGitProgress(false);eventHandler.postDelayed(this,1000);}}
    };
    private void updateGitProgress(String stage){
        if(isDestroyed())return;
        long now=android.os.SystemClock.elapsedRealtime();
        if(!gitProgressStage.isEmpty()){
            gitProgressHistory.addLast((now-gitProgressStarted)+" ms  "+gitProgressStage);
            while(gitProgressHistory.size()>24)gitProgressHistory.removeFirst();
        }
        gitProgressStage=stage;gitProgressStarted=now;refreshGitProgress(true);
    }
    private void refreshGitProgress(boolean follow){
     