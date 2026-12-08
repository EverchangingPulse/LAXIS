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
    private synchronized GitRuntime gitRuntime() throws IOException {
        if(git!=null)return git;
        Path nativeDir=Paths.get(getApplicationInfo().nativeLibraryDir),tools=getFilesDir().toPath().resolve("git-tools");
        Files.createDirectories(tools);
        Path exe=nativeDir.resolve("libnativelisp_git.so"),remote=nativeDir.resolve("libnativelisp_git_https.so");
        if(!Files.isExecutable(exe)||!Files.isExecutable(remote))throw new IOException("Git binaries are missing. Rebuild the APK with Git enabled.");
        linkTool(tools.resolve("git"),exe);linkTool(tools.resolve("git-remote-https"),remote);linkTool(tools.resolve("git-remote-http"),remote);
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
    private TerminalSessions terminals(){
        if(terminals==null){Map<String,String> gitEnv=new java.util.HashMap<>();try{gitEnv.putAll(gitRuntime().shellEnvironment());}catch(IOException ignored){}
            try{Path activeProgram=new File(getFilesDir(),"workspace/ide/studio-active-v239.lisp").toPath();Path program=Files.isRegularFile(activeProgram,LinkOption.NOFOLLOW_LINKS)?activeProgram:copyToolAsset("studio.lxs",getCacheDir().toPath());gitEnv.put("NATIVE_LISP_IDE_SOURCE",program.toString());
                gitEnv.put("NATIVE_LISP_BUILD_LIBRARY",copyToolAsset("docs/build-kit.lxs",getCacheDir().toPath()).toString());
                buildService=new LocalBuildService((project,suffix,entry,profile)->buildFromShell(program,project,suffix,entry,profile));
                gitEnv.put("NATIVE_LISP_BUILD_PORT",Integer.toString(buildService.port()));gitEnv.put("NATIVE_LISP_BUILD_AUTH",buildService.credential());
            }catch(IOException ignored){}
            terminals=new TerminalSessions(new File(getFilesDir(),"workspace"),"/system/bin/sh",new File(getApplicationInfo().nativeLibraryDir,"libnativelisp_cli.so").toPath(),gitEnv);}
        return terminals;
    }
    String gitTask(String project,String repository,String form)throws Exception {
        Path shared=android.os.Environment.isExternalStorageManager()?android.os.Environment.getExternalStorageDirectory().toPath():null;
        Path root=ProjectTools.gitRoot(new File(getFilesDir(),"workspace"),project,repository,shared);
        return gitRuntime().execute(root,form);
    }
    private void runGit(String project,String repository,String form){
        runGitOperation(()->gitTask(project,repository,form));
    }
    private void runGitShell(String project,String command,int captureLimit){
        runGitOperation(()->terminals().execute(project,command,60,captureLimit,null));
    }
    private void runGitOperation(Callable<String> operation){runGitOperation("git-result",operation);}
    private void runGitOperation(String event,Callable<String> operation){
        if(gitBusy||terminalBusy){chatResult(event,"A command is already running.");return;}
        gitBusy=true;if(editor!=null)editor.setEnabled(false);
        terminalWorker.execute(()->{String output;try{output=operation.call();}catch(Exception e){output="Git error: "+e.getMessage();}final String result=output;runOnUiThread(()->{gitBusy=false;chatResult(event,result);});});
    }
    private void runGitHubApi(String method,String path,String body,String requestId){
        if(!requestId.matches("[0-9]{1,20}"))return;
        if(gitBusy||terminalBusy){chatResult("github-result",requestId+"\nA command is already running.");return;}
        runGitOperation("github-result",()->{
            try{return requestId+"\n"+gitRuntime().githubRequest(method,path,body);}
            catch(Exception e){return requestId+"\nGitHub error: "+e.getMessage();}
        });
    }
    private void connectGitHub(){
        final GitRuntime runtime;try{runtime=gitRuntime();}catch(Exception e){chatResult("git-result","Git error: "+e.getMessage());return;}
        EditText token=new EditText(this);token.setSingleLine(true);token.setInputType(android.text.InputType.TYPE_CLASS_TEXT|android.text.InputType.TYPE_TEXT_VARIATION_PASSWORD);token.setHint("Fine-grained GitHub access token");
        new AlertDialog.Builder(this).setTitle("GitHub HTTPS authentication").setMessage("Create a fine-grained token limited to your repository. Enable only the permissions you use: Contents, Pull requests, Issues, Checks or Actions. Paste it here, never in chat. It is held in memory for this IDE session, not written to files. Fetch or push verifies the token. The IDE shell is not a security sandbox.").setView(token).setNegativeButton("Cancel",null).setNeutralButton("Create token",(d,w)->startActivity(new Intent(Intent.ACTION_VIEW,android.net.Uri.parse("https://github.com/settings/personal-access-tokens/new")))).setPositiveButton("Connect",(d,w)->{try{runtime.connect(token.getText().toString().trim());token.setText("");chatResult("git-result","GitHub token loaded for this session; not yet verified. Set HTTPS origin, then fetch.");}catch(IOException e){chatResult("git-result",e.getMessage());}}).show();
    }
    private int[] diffColors(String specification){
        int[] defaults=dark?new int[]{0xff86efac,0xff143322,0xfffca5a5,0xff402025}:new int[]{0xff166534,0xffdcfce7,0xff991b1b,0xfffee2e2};
        String[] parts=specification.split(",",-1);
        if(parts.length!=4)return defaults;
        int[] colors=new int[4];
        try{for(int i=0;i<4;i++){if(!parts[i].matches("#[0-9A-Fa-f]{6}"))return defaults;colors[i]=Color.parseColor(parts[i]);}}catch(IllegalArgumentException ignored){return defaults;}
        return colors;
    }
    private CharSequence colorDiff(String message){return colorDiff(message,false,"");}
    private CharSequence colorDiff(String message,boolean contentOnly,String specification){
        int[] colors=diffColors(specification);
        SpannableString span=new SpannableString(message);int start=0;
        for(String line:message.split("\n",-1)){
            int end=start+line.length();
            if(end>start){
                boolean added=line.startsWith("+")&&(contentOnly||!line.startsWith("+++ "));
                boolean removed=line.startsWith("-")&&(contentOnly||!line.startsWith("--- "));
                if(added||removed){
                    int fg=colors[added?0:2];
                    int fill=colors[added?1:3];
                    span.setSpan(new ForegroundColorSpan(fg),start,end,Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
                    span.setSpan(new BackgroundColorSpan(fill),start,end,Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
                    if(contentOnly)span.setSpan((android.text.style.LineBackgroundSpan)(canvas,paint,left,right,top,baseline,bottom,text,from,to,lineNumber)->{
                        int previous=paint.getColor();
                        paint.setColor(fill);canvas.drawRect(left,top,right,bottom,paint);
                        paint.setColor(fg);canvas.drawRect(left,top,left+dp(2),bottom,paint);
                        paint.setColor(previous);
                    },start,end,Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
                }
            }
            start=end+1;
        }
        return span;
    }
    private View scrollableDiff(String value,String palette){
        TextView code=text(value,"editor",11);
        code.setTypeface(Typeface.MONOSPACE);
        code.setGravity(Gravity.TOP|Gravity.START);
        code.setHoriication){
        int[] colors=diffColors(specification);
        SpannableString span=new SpannableString(message);int start=0;
        for(String line:message.split("\n",-1)){
            int end=start+line.length();
            if(end>start){
                boolean added=line.startsWith("+")&&(contentOnly||!line.startsWith("+++ "));
                boolean removed=line.startsWith("-")&&(contentOnly||!line.startsWith("--- "));
                if(added||removed){
                    int fg=colors[added?0:2];
                    int fill=colors[added?1:3];
                    span.setSpan(new ForegroundColorSpan(fg),start,end,Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
                    span.setSpan(new BackgroundColorSpan(fill),start,end,Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
                    if(contentOnly)span.setSpan((android.text.style.LineBackgroundSpan)(canvas,paint,left,right,top,baseline,bottom,text,from,to,lineNumber)->{
                        int previous=paint.getColor();
                        paint.setColor(fill);canvas.drawRect(left,top,right,bottom,paint);
                        paint.setColor(fg);canvas.drawRect(left,top,left+dp(2),bottom,paint);
                        paint.setColor(previous);
                    },start,end,Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
                }
            }
            start=end+1;
        }
        return span;
    }
    private View scrollableDiff(String value,String palette){
        TextView code=text(value,"editor",11);
        code.setTypeface(Typeface.MONOSPACE);
        code.setGravity(Gravity.TOP|Gravity.START);
        code.setHorizontallyScrolling(true);
        code.setText(colorDiff(value,true,palette));
        code.setTextIsSelectable(true);
        HorizontalScrollView horizontal=new HorizontalScrollView(this);
        horizontal.setFillViewport(true);
        horizontal.setHorizontalScrollBarEnabled(true);
        horizontal.addView(code,new HorizontalScrollView.LayoutParams(-2,-2));
        ScrollView vertical=new ScrollView(this);
        vertical.setFillViewport(true);
        vertical.setTag("paired-code-scroll");
        vertical.setVerticalScrollBarEnabled(true);
        vertical.setBackground(surface(bg));
        vertical.addView(horizontal,new ScrollView.LayoutParams(-1,-2));
        return vertical;
    }
    private void collectCodeScrolls(View view,java.util.List<ScrollView> result){
        if(view instanceof ScrollView&&"paired-code-scroll".equals(view.getTag())){result.add((ScrollView)view);return;}
        if(view instanceof ViewGroup){
            ViewGroup group=(ViewGroup)view;
            for(int i=0;i<group.getChildCount();i++)collectCodeScrolls(group.getChildAt(i),result);
        }
    }
    private void synchronizeCodeScrolls(View view){
        java.util.List<ScrollView> panes=new java.util.ArrayList<>();
        collectCodeScrolls(view,panes);
        if(panes.size()!=2)return;
        boolean[] syncing={false};
        View.OnScrollChangeListener listener=(source,x,y,oldX,oldY)->{
            if(syncing[0]||y==oldY)return;
            syncing[0]=true;
            try{
                for(ScrollView pane:panes)if(pane!=source)pane.scrollTo(pane.getScrollX(),y);
            }finally{syncing[0]=false;}
        };
        for(ScrollView pane:panes)pane.setOnScrollChangeListener(listener);
    }
    private CharSequence colorBuildLog(String message){
        SpannableStringBuilder out=new SpannableStringBuilder();
        for(String line:message.split("\n",-1)){
            String trimmed=line.trim();int start=out.length();int color=ink;boolean trace=trimmed.startsWith("at ")||trimmed.startsWith("Caused by:")||trimmed.startsWith("Traceback")||trimmed.startsWith("STACK ");
            int spaces=0;while(spaces<line.length()&&Character.isWhitespace(line.charAt(spaces)))spaces++;String prefix=line.substring(0,spaces);
            if(trimmed.startsWith("PASS ")||trimmed.startsWith("UP-TO-DATE ")||trimmed.equals("[exit 0]")){color=dark?0xff86efac:0xff166534;out.append(prefix).append("✓ ").append(trimmed);}
            else if(trimmed.startsWith("FAIL ")||trimmed.toLowerCase(java.util.Locale.ROOT).startsWith("error:")||trimmed.startsWith("[exit ")||trimmed.startsWith("[timeout")){color=dark?0xfffca5a5:0xff991b1b;out.append(prefix).append("✗ ").append(trimmed);}
            else if(trimmed.startsWith("WARN ")||trimmed.toLowerCase(java.util.Locale.ROOT).startsWith("warning:")){color=dark?0xfffdba74:0xff9a3412;out.append(prefix).append(trimmed);}
            else if(trimmed.startsWith("PHASE ")||trimmed.startsWith("LIVE PHASE ")){color=accent;out.append(line);}
            else if(trace){out.append(trimmed.startsWith("at ")||trimmed.startsWith("STACK ")?"    ":prefix).append(trimmed);}
            else out.append(line);
            if(out.length()>start){out.setSpan(new ForegroundColorSpan(color),start,out.length(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);if(trace)out.setSpan(new android.text.style.StyleSpan(Typeface.ITALIC),start,out.length(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);}
            out.append('\n');
        }return out;
    }
    private String latestCommand(String message){int start=message.lastIndexOf("\n$ ");return start<0?message:message.substring(start+1);}
    private int[] buildProgress(String message){
        Matcher matcher=Pattern.compile("(?m)^PROGRESS ([0-9]+)/([0-9]+)$").matcher(message);int[] progress={0,0};
        while(matcher.find())try{progress[0]=Integer.parseInt(matcher.group(1));progress[1]=Integer.parseInt(matcher.group(2));}catch(NumberFormatException ignored){}return progress;
    }
    private static boolean containsView(View root,View child){
        for(View current=child;current!=null;){if(current==root)return true;android.view.ViewParent parent=current.getParent();current=parent instanceof View?(View)parent:null;}return false;
    }
    private void findTerminalArea(){
        terminalArea=null;terminalParams=null;
        if(terminalLog==null||terminalInput==null)return;
        View current=terminalLog;
        while(current.getParent() instanceof View){
            if(containsView(current,terminalInput)&&current.getParent() instanceof LinearLayout&&((LinearLayout)current.getParent()).getOrientation()==LinearLayout.VERTICAL&&current.getLayoutParams() instanceof LinearLayout.LayoutParams){
                LinearLayout.LayoutParams params=(LinearLayout.LayoutParams)current.getLayoutParams();
                if(params.weight>0){terminalArea=current;terminalParams=params;terminalNormalWeight=params.weight;break;}
            }
            current=(View)current.getParent();
        }
        resizeTerminal(terminalExpanded);
    }
    private void resizeTerminal(boolean expanded){
        terminalExpanded=expanded;
        if(terminalArea==null||terminalParams==null)return;
        LinearLayout parent=(LinearLayout)terminalArea.getParent();float others=0;
        for(int i=0;i<parent.getChildCount();i++){View v=parent.getChildAt(i);if(v!=terminalArea&&v.getVisibility()!=View.GONE&&v.getLayoutParams() instanceof LinearLayout.LayoutParams)others+=((LinearLayout.LayoutParams)v.getLayoutParams()).weight;}
        terminalParams.weight=expanded?Math.max(terminalNormalWeight,others*2.333333f):terminalNormalWeight;
        terminalArea.setLayoutParams(terminalParams);
    }
    private boolean touchWithin(View v,MotionEvent event){android.graphics.Rect rect=new android.graphics.Rect();return v!=null&&v.getGlobalVisibleRect(rect)&&rect.contains((int)event.getRawX(),(int)event.getRawY());}
    @Override public boolean dispatchKeyEvent(KeyEvent event){
        if(event.getAction()==KeyEvent.ACTION_DOWN&&event.isCtrlPressed()&&editor!=null&&editor.hasFocus()){
            String command=null;switch(event.getKeyCode()){
                case KeyEvent.KEYCODE_S:command=event.isShiftPressed()?"save-all":"save";break;
                case KeyEvent.KEYCODE_F:command="editor-find-prompt";break;
                case KeyEvent.KEYCODE_G:command="editor-line-prompt";break;
                case KeyEvent.KEYCODE_Z:command=event.isShiftPressed()?"editor-redo":"editor-undo";break;
                case KeyEvent.KEYCODE_Y:command="editor-redo";break;
            }if(command!=null){request(command,"");return true;}
        }return super.dispatchKeyEvent(event);
    }
    @Override public boolean dispatchTouchEvent(MotionEvent event){
        boolean up=event.getActionMasked()==MotionEvent.ACTION_UP;
        boolean present=terminalArea!=null;
        boolean inside=present&&touchWithin(terminalArea,event);
        boolean handled=super.dispatchTouchEvent(event);
        if(up&&present&&terminalArea!=null){
            if(inside!=terminalExpanded)resizeTerminal(inside);
            if(!inside&&terminalInput!=null&&terminalInput.hasFocus()){
                terminalInput.clearFocus();shell.requestFocus();
                ((android.view.inputmethod.InputMethodManager)getSystemService(INPUT_METHOD_SERVICE)).hideSoftInputFromWindow(shell.getWindowTokeil.ArrayDeque<String[]> observedEvents=new java.util.ArrayDeque<>();
    private final android.os.Handler eventHandler=new android.os.Handler(android.os.Looper.getMainLooper());
    private boolean drainScheduled=false;
    private String shellWatchProject="",shellWatchCommand="",nextShellWatchProject="",nextShellWatchCommand="";
    private String shellWatchLast=null;
    private boolean shellWatchRunning=false,shellWatchForeground=false;
    private long shellWatchGeneration=0;
    private final Runnable shellWatchTick=this::pollShellWatch;
    private void configureShellWatch(){
        if(shellWatchProject.equals(nextShellWatchProject)&&shellWatchCommand.equals(nextShellWatchCommand))return;
        shellWatchProject=nextShellWatchProject;shellWatchCommand=nextShellWatchCommand;shellWatchLast=null;shellWatchGeneration++;
        eventHandler.removeCallbacks(shellWatchTick);
        scheduleShellWatch();
    }
    private void scheduleShellWatch(){
        if(!shellWatchForeground||shellWatchCommand.isEmpty()||isDestroyed())return;
        eventHandler.removeCallbacks(shellWatchTick);
        eventHandler.postDelayed(shellWatchTick,4000);
    }
    private void pollShellWatch(){
        if(!shellWatchForeground||shellWatchCommand.isEmpty()||isDestroyed())return;
        if(shellWatchRunning||busy||gitBusy||terminalBusy||assistantBusy||!hasWindowFocus()||!observedEvents.isEmpty()){scheduleShellWatch();return;}
        shellWatchRunning=true;
        final long generation=shellWatchGeneration;
        final String project=shellWatchProject,command=shellWatchCommand;
        terminalWorker.execute(()->{
            String output;
            try{output=terminals().probe(project,command,8,PersistentShell.DEFAULT_CAPTURE_LIMIT);}
            catch(Exception e){output="Shell watch error: "+e.getMessage();}
            final String result=output;
            runOnUiThread(()->{
                shellWatchRunning=false;
                if(isDestroyed())return;
                if(shellWatchForeground&&generation==shellWatchGeneration&&hasWindowFocus()&&!busy&&!gitBusy&&!terminalBusy&&!assistantBusy&&observedEvents.isEmpty()){
                    if(!result.equals(shellWatchLast)){
                        shellWatchLast=result;
                        request("git-watch-result",result);
                    }
                }
                scheduleShellWatch();
            });
        });
    }
    private CompletableFuture<String> reloadReply;
    private String reloadForAgent(String operation)throws Exception {
        CompletableFuture<String> reply=new CompletableFuture<>();
        runOnUiThread(()->{
            if(isDestroyed()||reloadReply!=null){reply.complete("Tool error: IDE reload unavailable");return;}
            reloadReply=reply;chatResult("chat-ide-agent-reload",operation);
        });
        return reply.get();
    }
    private void reloadResult(String event,String result){
        if(event.equals("chat-ide-agent-reload")){
            CompletableFuture<String> reply=reloadReply;reloadReply=null;if(reply!=null)reply.complete(result);
        }else if(!result.isEmpty())Toast.makeText(this,result,Toast.LENGTH_LONG).show();
    }

    private String composerDraft="";
    private final java.util.List<android.net.Uri> chatAttachments=new java.util.ArrayList<>();
    private EditText composerInput;
    private ChatScrollView activeChatScroll;
    private Button composerSend;
    private String composerEvent="chat-prompt";
    private boolean composerDisabled=false, steeringSubmissionPending=false;
    private JSONArray renderedTree;
    private java.util.IdentityHashMap<JSONArray,View> renderedViews=new java.util.IdentityHashMap<>();
    private int chatScrollY=0;
    private boolean chatFollow=true;
    private void chatResult(String event,String value){
        if(isDestroyed())return;
        if(event.equals("chat-delta")&&!observedEvents.isEmpty()&&observedEvents.peekLast()[0].equals(event)){
            String[] last=observedEvents.peekLast();last[1]+=value;
        }else observedEvents.addLast(new String[]{event,value});
        scheduleDrain();
    }
    private void scheduleDrain(){
        if(drainScheduled||busy||observedEvents.isEmpty()||isDestroyed())return;
        drainScheduled=true;
        eventHandler.post(()->{drainScheduled=false;if(isDestroyed()||busy)return;String[] next=observedEvents.pollFirst();if(next!=null)request(next[0],next[1]);});
    }
    private void idle(){busy=false;scheduleDrain();shell.post(this::dispatchWindow);}
    private final class ChatScrollView extends ScrollView {
        boolean updating=false;
        ChatScrollView(){super(StudioActivity.this);setImportantForAutofill(View.IMPORTANT_FOR_AUTOFILL_NO_EXCLUDE_DESCENDANTS);}
        @Override public void requestChildFocus(View child,View focused){
            if(!updating)super.requestChildFocus(child,focused);
        }
        @Override public boolean requestChildRectangleOnScreen(View child,android.graphics.Rect rectangle,boolean immediate){
            return !updating&&super.requestChildRectangleOnScreen(child,rectangle,immediate);
        }
    }
    private LinearLayout chatBubble(){
        LinearLayout bubble=new LinearLayout(this);bubble.setOrientation(1);bubble.setPadding(dp(9),dp(5),dp(9),dp(6));
        TextView title=text("","status",11);title.setTypeface(Typeface.DEFAULT,Typeface.BOLD);bubble.addView(title,new LinearLayout.LayoutParams(-1,-2));
        TextView content=text("","editor",14);content.setGravity(Gravity.TOP);content.setTextIsSelectable(true);bubble.addView(content,new LinearLayout.LayoutParams(-1,-2));
        return bubble;
    }
    private void updateChatBubble(LinearLayout bubble,JSONArray item)throws JSONException {
        String role=item.getString(2),message=item.getString(3);
        boolean user=role.equals("user"),activity=role.equals("activity")||role.equals("error")||role.equals("diff");
        TextView title=(TextView)bubble.getChildAt(0),content=(TextView)bubble.getChildAt(1);
        boolean roleChanged=!role.equals(bubble.getTag());
        if(roleChanged){
            bubble.setTag(role);bubble.setBackground(surface(user?selected:activity?bg:panel));
            title.setText(user?"You":role.equals("assistant")?"ChatGPT":role.equals("error")?"Error":role.equals("diff")?"File changes":"Activity");
            title.setTextColor(activity?muted:accent);content.setTextColor(activity?muted:ink);
            content.setTextSize(activity?12:14);content.setTypeface(role.equals("diff")?Typeface.MONOSPACE:Typeface.DEFAULT);
            LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);lp.setMargins(dp(user?38:0),dp(3),dp(user?0:activity?0:22),dp(3));bubble.setLayoutParams(lp);
        }
        String previous=content.getText().toString();
        if(roleChanged||!previous.equals(message)){
            if(role.equals("diff"))content.setText(colorDiff(message));
            else if(!roleChanged&&message.startsWith(previous))content.append(message.substring(previous.length()));
            else content.setText(message);
        }
    }
    private void updateChatLog(ChatScrollView scroll,JSONArray children)throws JSONException {
        LinearLayout messages=(LinearLayout)scroll.getChildAt(0);
        scroll.updating=true;
        try{
            for(int i=0;i<children.length();i++){
                LinearLayout bubble;
                if(i<messages.getChildCount())bubble=(LinearLayout)messages.getChildAt(i);
                else{bubble=chatBubble();messages.addView(bubble,new LinearLayout.LayoutParams(-1,-2));}
                updateChatBubble(bubble,children.getJSONArray(i));
            }
            while(messages.getChildCount()>children.length())messages.removeViewAt(messages.getChildCount()-1);
        }finally{scroll.updating=false;}
    }
    private View chatLog(JSONArray children)throws JSONException {
        ChatScrollView scroll=new ChatScrollView();activeChatScroll=scroll;scroll.setFillViewport(true);scroll.setBackgroundColor(bg);
        LinearLayout messages=new LinearLayout(this);messages.setOrientation(1);messages.setPadding(dp(6),dp(5),dp(6),dp(5));
        scroll.addView(messages,new ScrollView.LayoutParams(-1,-2));updateChatLog(scroll,children);
        final int position=chatScrollY;final boolean follow=chatFollow;
        scroll.post(()->{if(activeChatScroll==scroll)scroll.scrollTo(0,follow?Integer.MAX_VALUE:position);});
        return scroll;
    }
    private void navigateChat(String direction){
        ScrollView scroll=activeChatScroll;
        if(scroll==null)return;
        scroll.post(()->{
            if(scroll!=activeChatScroll||scroll.getChildCount()==0)return;
            LinearLayout messages=(LinearLayout)scroll.getChildAt(0);
            int maximum=Math.max(0,messages.getHeight()-scroll.getHeight()+scroll.getPaddingTop()+scroll.getPaddingBottom());
            int current=scroll.getScrollY(),target=current;
            if(direction.equatring role=item.getString(2),message=item.getString(3);
        boolean user=role.equals("user"),activity=role.equals("activity")||role.equals("error")||role.equals("diff");
        TextView title=(TextView)bubble.getChildAt(0),content=(TextView)bubble.getChildAt(1);
        boolean roleChanged=!role.equals(bubble.getTag());
        if(roleChanged){
            bubble.setTag(role);bubble.setBackground(surface(user?selected:activity?bg:panel));
            title.setText(user?"You":role.equals("assistant")?"ChatGPT":role.equals("error")?"Error":role.equals("diff")?"File changes":"Activity");
            title.setTextColor(activity?muted:accent);content.setTextColor(activity?muted:ink);
            content.setTextSize(activity?12:14);content.setTypeface(role.equals("diff")?Typeface.MONOSPACE:Typeface.DEFAULT);
            LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);lp.setMargins(dp(user?38:0),dp(3),dp(user?0:activity?0:22),dp(3));bubble.setLayoutParams(lp);
        }
        String previous=content.getText().toString();
        if(roleChanged||!previous.equals(message)){
            if(role.equals("diff"))content.setText(colorDiff(message));
            else if(!roleChanged&&message.startsWith(previous))content.append(message.substring(previous.length()));
            else content.setText(message);
        }
    }
    private void updateChatLog(ChatScrollView scroll,JSONArray children)throws JSONException {
        LinearLayout messages=(LinearLayout)scroll.getChildAt(0);
        scroll.updating=true;
        try{
            for(int i=0;i<children.length();i++){
                LinearLayout bubble;
                if(i<messages.getChildCount())bubble=(LinearLayout)messages.getChildAt(i);
                else{bubble=chatBubble();messages.addView(bubble,new LinearLayout.LayoutParams(-1,-2));}
                updateChatBubble(bubble,children.getJSONArray(i));
            }
            while(messages.getChildCount()>children.length())messages.removeViewAt(messages.getChildCount()-1);
        }finally{scroll.updating=false;}
    }
    private View chatLog(JSONArray children)throws JSONException {
        ChatScrollView scroll=new ChatScrollView();activeChatScroll=scroll;scroll.setFillViewport(true);scroll.setBackgroundColor(bg);
        LinearLayout messages=new LinearLayout(this);messages.setOrientation(1);messages.setPadding(dp(6),dp(5),dp(6),dp(5));
        scroll.addView(messages,new ScrollView.LayoutParams(-1,-2));updateChatLog(scroll,children);
        final int position=chatScrollY;final boolean follow=chatFollow;
        scroll.post(()->{if(activeChatScroll==scroll)scroll.scrollTo(0,follow?Integer.MAX_VALUE:position);});
        return scroll;
    }
    private void navigateChat(String direction){
        ScrollView scroll=activeChatScroll;
        if(scroll==null)return;
        scroll.post(()->{
            if(scroll!=activeChatScroll||scroll.getChildCount()==0)return;
            LinearLayout messages=(LinearLayout)scroll.getChildAt(0);
            int maximum=Math.max(0,messages.getHeight()-scroll.getHeight()+scroll.getPaddingTop()+scroll.getPaddingBottom());
            int current=scroll.getScrollY(),target=current;
            if(direction.equals("bottom"))target=maximum;
            else if(direction.equals("previous")){
                target=0;
                for(int i=0;i<messages.getChildCount();i++){
                    View item=messages.getChildAt(i);
                    if(!"user".equals(item.getTag())&&!"assistant".equals(item.getTag()))continue;
                    if(item.getTop()>=current-dp(4))break;
                    target=item.getTop();
                }
            }else if(direction.equals("next")){
                target=maximum;
                for(int i=0;i<messages.getChildCount();i++){
                    View item=messages.getChildAt(i);
                    if(!"user".equals(item.getTag())&&!"assistant".equals(item.getTag()))continue;
                    if(item.getTop()>current+dp(4)){target=item.getTop();break;}
                }
            }
            chatScrollY=Math.max(0,Math.min(maximum,target));chatFollow=chatScrollY>=maximum-dp(4);
            scroll.scrollTo(0,chatScrollY);
        });
    }
    private void configureComposer(String hint,String event,String mode){
        composerEvent=event;composerDisabled=mode.equals("disabled");
        if(!hint.contentEquals(composerInput.getHint()==null?"":composerInput.getHint()))composerInput.setHint(hint);
        composerInput.setEnabled(!composerDisabled);
        composerSend.setText(composerDisabled?"Stop":event.equals("chat-steer")?"Steer":"Send");
        composerSend.setEnabled(!steeringSubmissionPending||composerDisabled);
    }
    private void submitComposer(){
        if(composerDisabled){chatResult("chat-stop","");return;}
        String message=composerInput.getText().toString();
        if(composerEvent.equals("chat-steer")){
            if(steeringSubmissionPending||message.trim().isEmpty())return;
            steeringSubmissionPending=true;composerSend.setEnabled(false);chatResult(composerEvent,message);return;
        }
        if((message.trim().isEmpty()&&chatAttachments.isEmpty())||busy||steeringSubmissionPending)return;
        request(composerEvent,message);
    }
    private View chatComposer(String hint,String event,String mode){
        LinearLayout row=new LinearLayout(this);row.setGravity(Gravity.CENTER_VERTICAL);row.setPadding(dp(4),dp(3),dp(4),dp(3));
        EditText input=new EditText(this);input.setImportantForAutofill(View.IMPORTANT_FOR_AUTOFILL_NO);composerInput=input;input.setSingleLine(false);input.setInputType(android.text.InputType.TYPE_CLASS_TEXT|android.text.InputType.TYPE_TEXT_FLAG_MULTI_LINE);input.setTextSize(14);input.setTextColor(ink);input.setHintTextColor(muted);input.setText(composerDraft);input.setSelection(input.length());input.setMaxLines(5);row.addView(input,new LinearLayout.LayoutParams(0,-1,1));
        input.addTextChangedListener(new TextWatcher(){public void beforeTextChanged(CharSequence s,int start,int count,int after){}public void onTextChanged(CharSequence s,int start,int before,int count){composerDraft=s.toString();}public void afterTextChanged(Editable e){}});
        composerSend=new Button(this);composerSend.setBackground(controlSurface(selected,AppearanceStyle.Element.BUTTON,true,appearance));composerSend.setTextColor(ink);row.addView(composerSend,new LinearLayout.LayoutParams(dp(76),-1));composerSend.setOnClickListener(v->submitComposer());
        configureComposer(hint,event,mode);return row;
    }
    private boolean designerTreeMode=false;
    private String designerSection="";
    private String designerSectionKey(JSONArray section)throws JSONException {
        String path=section.getString(0);return path.substring(1,path.length()-1);
    }
    private String designerSectionLabel(String key){
        switch(key){case "compact":return "Compact · portrait";case "wide":return "Wide · landscape";case "expanded":return "Expanded · tablet";case "root":return "Legacy root";default:return key;}
    }
    private void layoutDesigner(JSONArray action)throws JSONException {
        final JSONArray rows=action.getJSONArray(2),sections=action.getJSONArray(3);
        LinearLayout content=new LinearLayout(this);content.setOrientation(1);content.setPadding(dp(8),dp(6),dp(8),dp(6));
        TextView hint=new TextView(this);hint.setText("Select a layout variant. Long-press to drag; drop before/after or inside a container. Tap to resize (negative dp / positive weight). Move conditional wrappers as a unit.\n"+action.getString(1));content.addView(hint,new LinearLayout.LayoutParams(-1,-2));
        LinearLayout tools=new LinearLayout(this);tools.setOrientation(0);content.addView(tools,new LinearLayout.LayoutParams(-1,-2));
        Button toggle=new Button(this);toggle.setText(designerTreeMode?"Canvas":"Tree");tools.addView(toggle,new LinearLayout.LayoutParams(0,-2,1));
        Spinner section=new Spinner(this);ArrayList<String> names=new ArrayList<>(),keys=new ArrayList<>();
        for(int i=0;i<sections.length();i++){String key=designerSectionKey(sections.getJSONArray(i));keys.add(key);names.add(designerSectionLabel(key));}
        int selectedSection=keys.indexOf(designerSection);if(selectedSection<0)selectedSection=keys.indexOf(layoutVariant.equals("legacy")?"root":layoutVariant);
        ArrayAdapter<String> options=new ArrayAdapter<>(this,android.R.layout.simple_spinner_item,names);options.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);section.setAdapter(options);section.setSelection(Math.max(0,selectedSection));section.setEnabled(!designerTreeMode);tools.addView(section,new LinearLayout.LayoutParams(0,-2,2));
        FrameLayout stage=new FrameLayout(this);content.addView(stage,new LinearLayout.LayoutParams(-1,0,1));
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle("Visual layout designer").setView(content).setNegativeButton("Close / view draft",null).setNeutralButton("Discard preview",(d,w)->request("layout-discard","")).setPositiveButton("Apply",(d,w)->request("layout-apply","")).create();
        JSONArray controls=action.optJSONArray(4);
        if(controls!=null){
            for(int i=0;i<controls.length();i++){
                JSONArray command=controls.getJSONArray(i);String title=command.getString(0),event=command.getString(1);
                Button control=new Button(this);control.setText(title);control.setTextColor(ink);control.setBackground(controlSurface(panel,AppearanceStyle.Element.BUTTON,false,appearance));
                content.addView(control,2+i,new LinearLayout.LayoutParams(-1,dp(48)));control.setOnClickListener(v->{dialog.dismiss();request(event,"");});
            }
        }else{
            Button styleButton=new Button(this);styleButton.setText("Appearance");styleButton.setTextColor(ink);styleButton.setBackground(controlSurface(panel,AppearanceStyle.Element.BUTTON,false,appearance));content.addView(styleButton,2,new LinearLayout.LayoutParams(-1,dp(48)));styleButton.setOnClickListener(v->{dialog.dismiss();request("layout-appearance","");});
            if(!keys.contains("compact")){
                Button upgrade=new Button(this);upgrade.setText("Switch to adaptive default…");upgrade.setBackground(controlSurface(panel,AppearanceStyle.Element.BUTTON,false,appearance));upgrade.setTextColor(ink);content.addView(upgrade,2,new LinearLayout.LayoutParams(-1,dp(48)));
                upgrade.setOnClickListener(v->new AlertDialog.Builder(this).setTitle("Switch to adaptive layout?").setMessage("Both current layout files will be backed up.").setNegativeButton("Cancel",null).setPositiveButton("Switch",(d,w)->{designerSection="";dialog.dismiss();request("layout-switch-adaptive","");}).show());
            }
        }
        final boolean[] treeMode={designerTreeMode};
        class Designer {
            boolean startDrag(View view,String path){
                return view.startDragAndDrop(android.content.ClipData.newPlainText("layout element",path),new View.DragShadowBuilder(view),new LayoutDrop(path),0);
            }
            void resize(TextView target,String path,int currentSize){
                EditText size=new EditText(StudioActivity.this);
                size.setHint("Positive weight or negative dp");size.setText(Integer.toString(currentSize));size.setSelectAllOnFocus(true);
                size.setInputType(android.text.InputType.TYPE_CLASS_NUMBER|android.text.InputType.TYPE_NUMBER_FLAG_SIGNED);
                new android.app.AlertDialog.Builder(StudioActivity.this).setTitle("Resize "+target.getText()).setView(size).setNegativeButton("Cancel",null).setPositiveButton("Resize",(d,w)->{
                    String n=size.getText().toString().trim();
                    if(!n.matches("-?[0-9]{1,4}")){Toast.makeText(StudioActivity.this,"Invalid size",Toast.LENGTH_SHORT).show();return;}
                    dialog.dismiss();request("layout-resize-node","("+path+" "+n+")");
                }).show();
            }
            boolean drop(View view,android.view.DragEvent event,String path,boolean container,boolean movable,boolean horizontal){
                Object local=event.getLocalState();
                if(!(local instanceof LayoutDrop))return false;
                LayoutDrop drag=(LayoutDrop)local;
                switch(event.getAction()){
                    case android.view.DragEvent.ACTION_DRAG_STARTED:return true;
                    case android.view.DragEvent.ACTION_DRAG_ENTERED:view.setBackground(surface(selected));return true;
                    case android.view.DragEvent.ACTION_DRAG_LOCATION:return true;
                    case android.view.DragEvent.ACTION_DRAG_EXITED:
                    case android.view.DragEvent.ACTION_DRAG_ENDED:view.setBackground(surface(panel));return true;
                    case android.view.DragEvent.ACTION_DROP:
                        if(!drag.canDropOn(path))return false;
                        float fraction=horizontal?event.getX()/Math.max(1,view.getWidth()):event.getY()/Math.max(1,view.getHeight());
                        dialog.dismiss();request("layout-drag",drag.argument(path,container,movable,fraction));return true;
                    default:return false;
                }
            }
            void wire(TextView target,String path,boolean container,boolean movable,boolean horizontal,int currentSize){
                if(movable)target.setOnLongClickListener(v->startDrag(v,path));
                target.setOnClickListener(v->resize(target,path,currentSize));
                target.setOnDragListener((v,e)->drop(v,e,path,container,movable,horizontal));
            }
            TextView handle(String label,String path,boolean container,boolean movable,boolean horizontal,int indent,int currentSize){
                TextView t=text((movable?"☰ ":"▣ ")+label,"panel",11);t.setGravity(Gravity.CENTER_VERTICAL);t.setPadding(dp(4+indent),0,dp(3),0);t.setBackground(controlSurface(panel,container?AppearanceStyle.Element.WINDOW:AppearanceStyle.Element.BUTTON,false,appearance));t.setMaxLines(2);t.setEllipsize(TextUtils.TruncateAt.END);t.setContentDescription(label);wire(t,path,container,movable,horizontal,currentSize);return t;
            }
            LinearLayout.LayoutParams scaled(int size,boolean horizontal){
                if(size>0)return horizontal?new LinearLayout.LayoutParams(0,-1,size):new LinearLayout.LayoutParams(-1,0,size);
                int fixed=dp(Math.max(30,Math.min(320,-size)));return horizontal?new LinearLayout.LayoutParams(fixed,-1):new LinearLayout.LayoutParams(-1,fixed);
            }
            View tile(JSONArray node,boolean horizontal)throws JSONException {
                String path=node.getString(0),label=node.getString(1),kind=node.getString(2);boolean container=node.getBoolean(4),movable=node.getBoolean(5);JSONArray children=node.getJSONArray(6);
                TextView title=handle(label,path,container,movable,horizontal,0,node.getInt(3));if(children.length()==0)return title;
                LinearLayout outer=new LinearLayout(StudioActivity.this);outer.setOrientation(1);outer.setPadding(dp(1),dp(1),dp(1),dp(1));outer.setBackground(surface(edge));outer.addView(title,new LinearLayout.LayoutParams(-1,dp(22)));
                LinearLayout inner=new LinearLayout(StudioActivity.this);boolean row=kind.equals("row")||kind.equals("hscroll");inner.setOrientation(row?0:1);outer.addView(inner,new LinearLayout.LayoutParams(-1,0,1));
                for(int i=0;i<children.length();i++){JSONArray child=children.getJSONArray(i);inner.addView(tile(child,row),scaled(child.getInt(3),row));}return outer;
            }
            void show(){stage.removeAllViews();try{
                if(treeMode[0]){ScrollView scroll=new ScrollView(StudioActivity.this);LinearLayout tree=new LinearLayout(StudioActivity.this);tree.setOrientation(1);scroll.addView(tree);for(int i=0;i<rows.length();i++){JSONArray r=rows.getJSONArray(i);tree.addView(handle(r.getString(1),r.getString(0),r.getBoolean(3),r.getBoolean(4),false,Math.min(16,r.getInt(2))*12,r.optInt(5,1)),new LinearLayout.LayoutParams(-1,dp(43)));}stage.addView(scroll,new FrameLayout.LayoutParams(-1,-1));}
                else{int i=Math.max(0,section.getSelectedItemPosition());JSONArray mo