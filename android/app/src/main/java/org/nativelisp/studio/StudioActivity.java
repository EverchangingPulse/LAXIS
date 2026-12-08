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
    private int[] previewFrame;
    private String[] previewButtons;
    private String previousBuffer="", program="";
    private boolean dark=true,busy=false;
    private int bg,panel,ink,muted,edge,accent,selected,toolbar,success;
    private AppearanceStyle appearance=AppearanceStyle.classic();
    private int[] renderPalette;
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
    private void updateWindow(){
        if(!initialized||!adaptiveProtocol||isDestroyed()||shell.getWidth()==0||shell.getHeight()==0)return;
        int width=dpFromPx(shell.getWidth()),height=dpFromPx(shell.getHeight());
        android.content.res.Configuration config=getResources().getConfiguration();
        android.graphics.Rect visible=new android.graphics.Rect();shell.getWindowVisibleDisplayFrame(visible);
        View decor=getWindow().getDecorView();WindowInsets insets=shell.getRootWindowInsets();
        keyboardVisible=android.os.Build.VERSION.SDK_INT>=30&&insets!=null?insets.isVisible(WindowInsets.Type.ime()):dpFromPx(decor.getHeight()-visible.height())>150;
        if(keyboardVisible)height=Math.max(height,config.screenHeightDp);
        String dimensions="("+width+" "+height+")";
        updateKeyboardChrome();
        if(!dimensions.equals(lastWindow)){windowPending=true;dispatchWindow();}
    }
    private void dispatchWindow(){
        if(!windowPending||busy||isDestroyed())return;
        int width=dpFromPx(shell.getWidth()),height=dpFromPx(shell.getHeight());
        if(keyboardVisible)height=Math.max(height,getResources().getConfiguration().screenHeightDp);
        if(width<=0||height<=0)return;
        String next="("+width+" "+height+")";windowPending=false;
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
        if(gitProgressText==null||gitProgressHeadline==null)return;
        String text=String.join("\n",gitProgressHistory);
        gitProgressHeadline.setText(!gitProgressStage.isEmpty()?
            "Running "+((android.os.SystemClock.elapsedRealtime()-gitProgressStarted)/1000)+" s  "+gitProgressStage:
            gitProgressHistory.isEmpty()?"Git process log":gitProgressHistory.getLast());
        gitProgressText.setText(text);
        if(follow&&gitProgressScroll!=null){
            ScrollView view=gitProgressScroll;TextView log=gitProgressText;
            view.post(()->view.scrollTo(0,log.getHeight()));
        }
    }
    private static boolean gitToolbar(JSONArray row){
        if(!"row".equals(row.optString(0)))return false;
        JSONArray children=row.optJSONArray(6);
        if(children==null)return false;
        for(int i=0;i<children.length();i++){
            JSONArray child=children.optJSONArray(i);
            if(child==null||!"button".equals(child.optString(0)))continue;
            switch(child.optString(4)){
                case "git-target":case "git-diff-back":case "git-conflict-close":return true;
                default:break;
            }
        }
        return false;
    }
    private View gitProgressStrip(){
        LinearLayout strip=new LinearLayout(this);strip.setOrientation(LinearLayout.VERTICAL);
        gitProgressHeadline=text("","editor",11);gitProgressHeadline.setMaxLines(2);
        strip.addView(gitProgressHeadline,new LinearLayout.LayoutParams(-1,-2));
        ScrollView view=new ScrollView(this);TextView log=text("","muted",11);
        log.setTypeface(Typeface.MONOSPACE);log.setTextIsSelectable(true);
        view.addView(log,new ScrollView.LayoutParams(-1,-2));gitProgressText=log;gitProgressScroll=view;
        strip.addView(view,new LinearLayout.LayoutParams(-1,0,1));
        refreshGitProgress(true);return strip;
    }
    private GitRuntime gitRuntime() throws IOException {return gitRuntime(stage->{});}
    private synchronized GitRuntime gitRuntime(java.util.function.Consumer<String> progress) throws IOException {
        if(git!=null)return git;
        progress.accept("Checking bundled Git and HTTPS executables");
        Path nativeDir=Paths.get(getApplicationInfo().nativeLibraryDir),tools=getFilesDir().toPath().resolve("git-tools");
        Files.createDirectories(tools);
        Path exe=nativeDir.resolve("libnativelisp_git.so"),remote=nativeDir.resolve("libnativelisp_git_https.so");
        if(!Files.isExecutable(exe)||!Files.isExecutable(remote))throw new IOException("Git binaries are missing. Rebuild the APK with Git enabled.");
        progress.accept("Preparing local Git executable links");
        linkTool(tools.resolve("git"),exe);linkTool(tools.resolve("git-remote-https"),remote);linkTool(tools.resolve("git-remote-http"),remote);
        progress.accept("Copying the bundled Git library and certificate file");
        Path cert=copyToolAsset("git-ca.pem",tools),library=copyToolAsset("docs/git.lxs",tools);
        git=new GitRuntime(exe,tools,cert,nativeDir.resolve("libnativelisp_cli.so"),library);
        return git;
    }
    private static void linkTool(Path link,Path target)throws IOException {
        if(Files.isSymbolicLink(link)&&Files.readSymbolicLink(link).equals(target))return;
        Files.deleteIfExists(link);Files.createSymbolicLink(link,target);
    }
    private Path copyToolAsset(String name,Path dir)throws IOException {
        Path out=dir.resolve(Paths.get(name).getFileName());Path tmp=Files.createTempFile(dir,"asset-",".tmp");
        try(InputStream in=getAssets().open(name)){Files.copy(in,tmp,StandardCopyOption.REPLACE_EXISTING);Files.move(tmp,out,StandardCopyOption.REPLACE_EXISTING);return out;}finally{Files.deleteIfExists(tmp);}
    }
    private TerminalSessions terminals(){return terminals(stage->{});}
    private TerminalSessions terminals(java.util.function.Consumer<String> progress){
        if(terminals==null){Map<String,String> gitEnv=new java.util.HashMap<>();try{gitEnv.putAll(gitRuntime(progress).shellEnvironment());}catch(IOException e){progress.accept("Bundled Git setup failed; falling back to shell PATH");}
            progress.accept("Preparing the local terminal and build environment");
            try{Path activeProgram=new File(getFilesDir(),"workspace/ide/studio-active-v239.lisp").toPath();Path program=Files.isRegularFile(activeProgram,LinkOption.NOFOLLOW_LINKS)?activeProgram:copyToolAsset("studio.lxs",getCacheDir().toPath());gitEnv.put("NATIVE_LISP_IDE_SOURCE",program.toString());
                gitEnv.put("NATIVE_LISP_BUILD_LIBRARY",copyToolAsset("docs/build-kit.lxs",getCacheDir().toPath()).toString());
                buildService=new LocalBuildService((project,suffix,entry,profile)->buildFromShell(program,project,suffix,entry,profile));
                gitEnv.put("NATIVE_LISP_BUILD_PORT",Integer.toString(buildService.port()));gitEnv.put("NATIVE_LISP_BUILD_AUTH",buildService.credential());
            }catch(IOException ignored){}
            terminals=new TerminalSessions(new File(getFilesDir(),"workspace"),"/system/bin/sh",new File(getApplicationInfo().nativeLibraryDir,"libnativelisp_cli.so").toPath(),gitEnv);}
        return terminals;
    }
    String gitTask(String project,String repository,String form)throws Exception {
        Path shared=android.os.Environment.isExternalStorageManager()?android.os.Environment.getExternalStorageDirectory().toP