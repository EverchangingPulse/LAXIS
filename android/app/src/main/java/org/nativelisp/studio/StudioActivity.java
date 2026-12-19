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
    static native boolean requiresNativeStartup();
    private static long[] studioMemoryWords() {
        DevicePlatform device=deviceBridge.get();
        return device==null ? null : device.studioMemoryWords();
    }
    private static native byte[] nativeStartLinked(byte[] root,byte[] argument,byte[] buffer,long[] token);
    private static native byte[] nativeRequestLinked(long token,byte[] event,byte[] argument,byte[] buffer);
    private static native void nativeCloseLinked(long token);
    private static native int nativeReadWindowPreviewLinked(long token, byte[] destination);
    private static native int nativeWriteWindowPreviewLinked(long token, byte[] packet);
    private static native byte[] nativeReadDiagnosticsLinked(long token,byte[] path,byte[] source);
    // Owned by the existing Studio worker and closed after queued requests.
    private final long[] linkedSession={0};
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
    // Linked Studio builds do not export the legacy MainActivity preview JNI.
    private final boolean legacyPreviewProvider = !requiresNativeStartup();
    private int[] previewFrame;
    private String[] previewButtons;
    private GraphicsSurface.LinkedFrame previewLinkedFrame;
    private long previewLinkedToken;
    // These are worker-only; inactive stock JNI is detected at most once.
    private boolean linkedPreviewEntryMissing, linkedPreviewInputMissing;
    private byte[] linkedPreviewBytes;

    private static boolean containsPreview(JSONArray node) {
        if (node == null) return false;
        if ("preview".equals(node.optString(0))) return true;
        JSONArray children = node.optJSONArray(6);
        if (children != null)
            for (int i = 0; i < children.length(); i++)
                if (containsPreview(children.optJSONArray(i))) return true;
        return false;
    }

    private GraphicsSurface.LinkedFrame readLinkedPreview(JSONArray model) {
        if (model == null || linkedPreviewEntryMissing || linkedSession[0] <= 0 ||
                !containsPreview(model.optJSONArray(1))) {
            linkedPreviewBytes = null;
            return null;
        }
        int capacity = linkedPreviewBytes == null ? 65536 : linkedPreviewBytes.length;
        Runtime runtime = Runtime.getRuntime();
        try {
            while (BridgeMemoryBudget.hasRoom(runtime.maxMemory(), runtime.totalMemory(),
                    runtime.freeMemory(), capacity)) {
                if (linkedPreviewBytes == null || linkedPreviewBytes.length != capacity)
                    linkedPreviewBytes = new byte[capacity];
                int used = nativeReadWindowPreviewLinked(linkedSession[0], linkedPreviewBytes);
                if (used > 0) return GraphicsSurface.LinkedFrame.decode(linkedPreviewBytes, used);
                // The native adapter uses -53 for unavailable staging or too
                // little space. Stop at its capacity ceiling or Java headroom.
                if (used != -53 || capacity == 134217728) break;
                capacity *= 2;
            }
        } catch (UnsatisfiedLinkError unavailable) {
            linkedPreviewEntryMissing = true;
        }
        linkedPreviewBytes = null;
        return null;
    }

    private void postLinkedPreviewInput(long token, byte[] packet) {
        if (packet == null || worker.isShutdown()) return;
        worker.execute(() -> {
            if (linkedSession[0] != token || linkedPreviewInputMissing) return;
            try {
                nativeWriteWindowPreviewLinked(token, packet);
            } catch (UnsatisfiedLinkError unavailable) {
                linkedPreviewInputMissing = true;
            }
        });
    }

    private GraphicsSurface linkedPreviewSurface(GraphicsSurface.LinkedFrame frame, long token) {
        return new GraphicsSurface(this) {
            private int pointer = -1;
            private int lastX, lastY;
            private final java.util.LinkedHashMap<Long, Integer> heldKeys = new java.util.LinkedHashMap<>();

            { setFocusable(false); }

            private long physicalKey(int keyCode, KeyEvent event) {
                return ((long) event.getDeviceId() << 32) | (keyCode & 0xffffffffL);
            }

            @Override public boolean onKeyDown(int keyCode, KeyEvent event) {
                if (!hasFocus() || busy || token <= 0 ||
                        event.getDeviceId() == android.view.KeyCharacterMap.VIRTUAL_KEYBOARD ||
                        !event.isFromSource(android.view.InputDevice.SOURCE_KEYBOARD) ||
                        event.isCtrlPressed() || event.isAltPressed() || event.isMetaPressed())
                    return super.onKeyDown(keyCode, event);
                long id = physicalKey(keyCode, event);
                Integer pressed = heldKeys.get(id);
                if (pressed == null && event.getRepeatCount() != 0)
                    return super.onKeyDown(keyCode, event);
                int codePoint = pressed == null ? event.getUnicodeChar() : pressed;
                byte[] packet = frame.keyPacket(true, codePoint);
                if (packet == null) return super.onKeyDown(keyCode, event);
                heldKeys.put(id, codePoint);
                postLinkedPreviewInput(token, packet);
                return true;
            }

            @Override public boolean onKeyUp(int keyCode, KeyEvent event) {
                Integer pressed = heldKeys.remove(physicalKey(keyCode, event));
                if (pressed == null) return super.onKeyUp(keyCode, event);
                postLinkedPreviewInput(token, frame.keyPacket(false, pressed));
                return true;
            }

            private void releaseKeys() {
                for (int pressed : heldKeys.values())
                    postLinkedPreviewInput(token, frame.keyPacket(false, pressed));
                heldKeys.clear();
            }

            @Override protected void onFocusChanged(boolean focused, int direction, android.graphics.Rect prior) {
                if (!focused) releaseKeys();
                super.onFocusChanged(focused, direction, prior);
            }

            @Override public void onWindowFocusChanged(boolean focused) {
                if (!focused) releaseKeys();
                super.onWindowFocusChanged(focused);
            }

            private void finishTouch(int action) {
                if (pointer == -1) return;
                pointer = -1;
                postLinkedPreviewInput(token, frame.touchPacket(action, lastX, lastY));
                if (action == MotionEvent.ACTION_UP) performClick();
            }

            @Override public boolean onTouchEvent(MotionEvent event) {
                int action = event.getActionMasked();
                if (action == MotionEvent.ACTION_DOWN) {
                    if (busy || token <= 0 || !frame.acceptsTouch() || !hasFrame() ||
                            getWidth() <= 0 || getHeight() <= 0) return false;
                    finishTouch(MotionEvent.ACTION_CANCEL);
                    // Only an intentional tap opts this Preview into keyboard focus.
                    setFocusableInTouchMode(true);
                    requestFocus();
                    pointer = event.getPointerId(0);
                    lastX = logicalX(event.getX());
                    lastY = logicalY(event.getY());
                    postLinkedPreviewInput(token, frame.touchPacket(action, lastX, lastY));
                } else if (pointer == -1) {
                    return false;
                } else if (action == MotionEvent.ACTION_CANCEL) {
                    finishTouch(action);
                } else {
                    int index = event.findPointerIndex(pointer);
                    if (index >= 0) {
                        lastX = logicalX(event.getX(index));
                        lastY = logicalY(event.getY(index));
                        if (action == MotionEvent.ACTION_UP ||
                                (action == MotionEvent.ACTION_POINTER_UP &&
                                        index == event.getActionIndex())) finishTouch(MotionEvent.ACTION_UP);
                    } else {
                        finishTouch(MotionEvent.ACTION_CANCEL);
                    }
                }
                return true;
            }

            @Override protected void onDetachedFromWindow() {
                releaseKeys();
                finishTouch(MotionEvent.ACTION_CANCEL);
                super.onDetachedFromWindow();
            }
        };
    }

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
        LinearLayout view=new LinearLayout(this);
        view.setOrientation(LinearLayout.VERTICAL);view.setPadding(dp(10),0,dp(10),0);
        TextView state=text("Checking debugger…","editor",13);
        view.addView(state,new LinearLayout.LayoutParams(-1,-2));
        LinearLayout row=new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);
        HorizontalScrollView bar=new HorizontalScrollView(this);
        bar.addView(row,new HorizontalScrollView.LayoutParams(-2,-2));
        view.addView(bar,new LinearLayout.LayoutParams(-1,-2));
        ScrollView detailsScroll=new ScrollView(this);
        TextView details=text("","editor",12);details.setTypeface(Typeface.MONOSPACE);details.setTextIsSelectable(true);
        detailsScroll.addView(details,new ScrollView.LayoutParams(-1,-2));
        view.addView(detailsScroll,new LinearLayout.LayoutParams(-1,dp(280)));
        AlertDialog dialog=new AlertDialog.Builder(this).setTitle("Source debugger").setView(view)
            .setNegativeButton("Close controls",null)
            .setNeutralButton("Top-level debugger",(d,w)->request("debug-start","")).create();
        class Controls {
            final java.util.LinkedHashMap<String,TextView> buttons=new java.util.LinkedHashMap<>();
            EditorSourceDebugger.State latest;
            void button(String label,String command){
                TextView button=text(label,"panel",13);
                button.setGravity(Gravity.CENTER);button.setBackground(controlSurface(panel,AppearanceStyle.Element.BUTTON,false,appearance));
                button.setPadding(dp(12),0,dp(12),0);
                button.setOnClickListener(v->run(command));button.setContentDescription(label);
                row.addView(button,new LinearLayout.LayoutParams(-2,dp(42)));
                buttons.put(command,button);
            }
            void apply(EditorSourceDebugger.State value){
                latest=value;
                state.setText(value.status+(value.reason.isEmpty()?"":" · "+value.reason)
                    +(value.line>0?"\n"+value.path+":"+value.line+":"+value.column:""));
                StringBuilder info=new StringBuilder();
                for(int i=0;i<value.frames.length();i++){
                    JSONArray f=value.frames.optJSONArray(i);
                    if(f==null)continue;
                    info.append(i==0?"▶ ":"  ").append(f.optString(0)).append("  ").append(f.optString(1))
                        .append(':').append(f.optInt(2)).append('\n');
                    JSONArray locals=f.optJSONArray(4);
                    if(locals!=null)for(int j=0;j<locals.length();j++){
                        JSONArray local=locals.optJSONArray(j);
                        if(local!=null)info.append("    ").append(local.optString(0)).append(" = ").append(local.optString(1)).append('\n');
                    }
                }
                if(!value.output.isEmpty())info.append("\nConsole\n").append(value.output);
                if(!value.result.isEmpty())info.append("\nResult: ").append(value.result);
                if(info.length()==0)info.append("Tap a line number in a source file to set a breakpoint. Start runs until a breakpoint; Start paused stops at the first executable expression.");
                String update=info.toString();
                if(!update.contentEquals(details.getText()))details.setText(update);
                for(Map.Entry<String,TextView> entry:buttons.entrySet()){
                    String action=entry.getKey();
                    boolean enabled;
                    if(action.startsWith("start"))enabled=!value.active()&&edit!=null&&path.endsWith(".lxs");
                    else if(action.equals("stop"))enabled=value.active();
                    else if(action.equals("source"))enabled=value.paused()&&value.line>0;
                    else enabled=value.paused();
                    entry.getValue().setVisibility(action.startsWith("start")==value.active()?View.GONE:View.VISIBLE);
                    entry.getValue().setEnabled(enabled);
                    entry.getValue().setAlpha(enabled?1f:.42f);
                }
            }
            void run(String command){
                if(debugCommandPending)return;
                final boolean starting=command.startsWith("start");
                if(starting&&(edit==null||editor!=edit||!activeFile.equals(path)||!source.contentEquals(edit.getText()))){
                    refactorNotice("The editor changed. Reopen the debugger to start.");return;
                }
                final EditorSourceDebugger.State atClick=latest;
                debugCommandPending=true;
                worker.execute(()->{
                    try{
                        if(command.equals("source")){
                            EditorRefactorRun.Location location=atClick==null?null:debugger.location(atClick);
                            runOnUiThread(()->{
                                debugCommandPending=false;
                                if(dialog.isShowing()&&location!=null){dialog.dismiss();navigateTestLocation(location);}
                            });
                            return;
                        }
                        EditorSourceDebugger.State result=starting?debugger.start(path,source,command.equals("start-paused")):
                            debugger.command(command);
                        runOnUiThread(()->{
                            debugCommandPending=false;
                            if(dialog.isShowing())apply(result);
                        });
                    }catch(Exception|LinkageError failure){runOnUiThread(()->{
                        debugCommandPending=false;
                        if(!dialog.isShowing())return;
                        if(command.equals("status"))state.setText(refactorFailure(failure));
                        else refactorNotice(refactorFailure(failure));
                    });}
                });
            }
        }
        Controls controls=new Controls();
        controls.button("Next line","step-line");controls.button("Into","step-into");controls.button("Out","step-out");
        controls.button("Continue","continue");controls.button("Stop","stop");controls.button("Go to source","source");
        controls.button("Start","start");controls.button("Start paused","start-paused");
        if(debugPoll!=null)eventHandler.removeCallbacks(debugPoll);
        debugPoll=new Runnable(){@Override public void run(){
            if(!dialog.isShowing()||isDestroyed())return;
            controls.run("status");eventHandler.postDelayed(this,450);
        }};
        final Runnable poll=debugPoll;
        dialog.setOnDismissListener(d->{eventHandler.removeCallbacks(poll);if(debugPoll==poll)debugPoll=null;});
        dialog.show();
        poll.run();
    }

    private static final int DICTATE_CODE=921;
    private String dictatedPath,dictatedBefore;
    private int dictatedStart,dictatedEnd;

    private void beginCodeDictation(){
        if(!(editor instanceof CodeEditor)||!editor.isEnabled()||!activeFile.endsWith(".lxs")){
            refactorNotice("Open an editable LAXIS source before dictating.");return;
        }
        int a=editor.getSelectionStart(),b=editor.getSelectionEnd();
        if(a<0||b<0)return;
        final String path=activeFile,before=editor.getText().toString();
        new AlertDialog.Builder(this).setTitle("Dictate LAXIS code")
            .setMessage("Uses your Android speech provider, which may process audio online. You’ll review the code before inserting it. Try “open paren plus number two number three close paren”.")
            .setNegativeButton("Cancel",null).setPositiveButton("Start speech",(d,w)->{
                if(!historyCurrent(editor,path,before)||editor.getSelectionStart()!=a||editor.getSelectionEnd()!=b)return;
                dictatedPath=path;dictatedBefore=before;dictatedStart=Math.min(a,b);dictatedEnd=Math.max(a,b);
                Intent speech=new Intent(android.speech.RecognizerIntent.ACTION_RECOGNIZE_SPEECH);
                speech.putExtra(android.speech.RecognizerIntent.EXTRA_LANGUAGE_MODEL,android.speech.RecognizerIntent.LANGUAGE_MODEL_FREE_FORM);
                speech.putExtra(android.speech.RecognizerIntent.EXTRA_LANGUAGE,"en-US");
                speech.putExtra(android.speech.RecognizerIntent.EXTRA_PREFER_OFFLINE,true);
                speech.putExtra(android.speech.RecognizerIntent.EXTRA_MAX_RESULTS,1);
                try{startActivityForResult(speech,DICTATE_CODE);}
                catch(android.content.ActivityNotFoundException failure){
                    dictatedPath=null;dictatedBefore=null;refactorNotice("No Android speech recognizer is installed.");
                }
            }).show();
    }

    private void dictatedSpeechResult(int status,Intent data){
        String path=dictatedPath,before=dictatedBefore;int start=dictatedStart,end=dictatedEnd;
        dictatedPath=null;dictatedBefore=null;
        if(status!=RESULT_OK||data==null||path==null||before==null)return;
        ArrayList<String> decoded=data.getStringArrayListExtra(android.speech.RecognizerIntent.EXTRA_RESULTS);
        if(decoded==null||decoded.isEmpty()||decoded.get(0)==null){refactorNotice("No speech was recognized.");return;}
        reviewTranscript(path,before,start,end,decoded.get(0));
    }

    private void reviewTranscript(String path,String before,int start,int end,String transcript){
        EditText edit=editor;
        if(!historyCurrent(edit,path,before)){refactorNotice("The source changed. Dictate again.");return;}
        EditText input=new EditText(this);
        input.setText(transcript.length()>4096?transcript.substring(0,4096):transcript);
        input.setMinLines(2);input.setMaxLines(5);
        new AlertDialog.Builder(this).setTitle("Review transcript").setView(input)
            .setNegativeButton("Cancel",null).setPositiveButton("Preview code",(d,w)->{
                String spoken=input.getText().toString();
                worker.execute(()->{
                    try{
                        byte[] reply=requestNativeStudio("dictation-preview",spoken,"");
                        JSONArray envelope=new JSONArray(new String(reply,StandardCharsets.UTF_8));
                        if(!envelope.getBoolean(0))throw new IOException(envelope.getString(1));
                        JSONArray result=envelope.getJSONArray(1);
                        if(!result.getBoolean(0))throw new IOException(result.getString(1));
                        String code=result.getString(1);
                        runOnUiThread(()->{
                            if(!historyCurrent(edit,path,before)||start<0||end<start||end>edit.length())return;
                            RefactorPreviewDialog.show(this,"Insert dictated code",code,true,
                                ()->historyCurrent(edit,path,before),()->{
                                    edit.beginBatchEdit();
                                    try{edit.getText().replace(start,end,code);edit.setSelection(start+code.length());}
                                    finally{edit.endBatchEdit();}
                                });
                        });
                    }catch(Exception|LinkageError failure){
                        runOnUiThread(()->{
                            if(!historyCurrent(edit,path,before))return;
                            new AlertDialog.Builder(this).setTitle("Dictation could not be converted")
                                .setMessage(refactorFailure(failure)).setNegativeButton("Close",null)
                                .setPositiveButton("Edit transcript",(d2,w2)->reviewTranscript(path,before,start,end,spoken)).show();
                        });
                    }
                });
            }).show();
    }

    private TextView inlineAcceptButton;
    private void updateInlineHints(CodeEditor edit){
        edit.dismissInline();
        if(editor!=edit||!requiresNativeStartup()||!activeFile.endsWith(".lxs")||!EditorOptions.inlineHints(this)||
           !edit.hasFocus()||edit.inlineComposing()||edit.getSelectionStart()!=edit.getSelectionEnd())return;
        final long generation=edit.inlineGeneration;
        final String path=activeFile;
        edit.inlinePending=()->{
            edit.inlinePending=null;
            if(editor!=edit||!activeFile.equals(path)||busy||edit.inlineGeneration!=generation||isDestroyed())return;
            EditorInlineCompletion.Snapshot expected=edit.inlineSnapshot();
            if(!expected.eligible())return;
            String indent=EditorOptions.indentUnit(this);
            worker.execute(()->{
                try{
                    int caret=RefactorTextEdits.byteOffset(expected.text,expected.start);
                    byte[] data=EditorAnalysis.inlineSuggestion(utf(expected.text),caret,utf(indent));
                    if(data==null)return;
                    JSONArray row=new JSONArray(new String(data,StandardCharsets.UTF_8));
                    EditorInlineCompletion offer=EditorInlineCompletion.offer(expected,row.getInt(0),row.getString(1),
                        row.getInt(2),row.getInt(3),row.getString(4));
                    if(offer!=null)runOnUiThread(()->{
                        if(editor==edit&&edit.isEnabled()&&edit.hasFocus()&&offer.render(edit.inlineSnapshot())!=null){
                            edit.inlineOffer=offer;
                            edit.inlineGhost=offer.render(edit.inlineSnapshot());
                            edit.invalidate();
                            if(inlineAcceptButton!=null)inlineAcceptButton.setVisibility(View.VISIBLE);
                        }
                    });
                }catch(Exception|LinkageError ignored){}
            });
        };
        eventHandler.postDelayed(edit.inlinePending,360);
    }

    private TextView caretActionsButton;
    private Runnable pendingCaretActions;
    private EditorStructuralEdit caretCandidate;

    private void updateCaretActions(CodeEditor edit){
        if(pendingCaretActions!=null)eventHandler.removeCallbacks(pendingCaretActions);
        caretCandidate=null;
        if(caretActionsButton==null)return;
        caretActionsButton.setEnabled(false);
        caretActionsButton.setAlpha(.45f);
        if(editor!=edit||!activeFile.endsWith(".lxs")||!keyboardVisible)return;
        int a=edit.getSelectionStart(),b=edit.getSelectionEnd();
        if(a<0||b<0)return;
        final int first=Math.min(a,b),after=Math.max(a,b);
        final String path=activeFile;
        pendingCaretActions=()->{
            pendingCaretActions=null;
            if(editor!=edit||!activeFile.equals(path)||caretActionsButton==null||busy)return;
            final String source=edit.getText().toString();
            if(after>source.length())return;
            worker.execute(()->{
                try{
                    EditorStructuralEdit target=EditorStructuralEdit.plan(source,first,after,"identify-action-target",StudioActivity.this::requestStructuralEdit);
                    if(!actionableCaret(target))return;
                    runOnUiThread(()->{
                        if(!refactorSourceCurrent(edit,path,source)||caretActionsButton==null||
                           edit.getSelectionStart()!=a||edit.getSelectionEnd()!=b)return;
                        caretCandidate=target;
                        caretActionsButton.setEnabled(true);
                        caretActionsButton.setAlpha(1f);
                    });
                }catch(Exception|LinkageError ignored){/* Incomplete input should not interrupt typing. */}
            });
        };
        eventHandler.postDelayed(pendingCaretActions,120);
    }

    private static boolean actionableCaret(EditorStructuralEdit target){
        String selection=target.source.substring(target.start,target.end).trim();
        if(selection.isEmpty()||selection.charAt(0)==';')return false;
        return selection.startsWith("(")||selection.startsWith("[")||
            selection.matches("[A-Za-z_%+*/<>=!?$][^\\s()\\[\\]\\\"';]*");
    }

    private void showCaretActions(View anchor,CodeEditor edit,String path,EditorStructuralEdit target){
        if(!refactorSourceCurrent(edit,path,target.source))return;
        String selection=target.source.substring(target.start,target.end).trim();
        if(!actionableCaret(target))return;
        boolean form=selection.startsWith("(")||selection.startsWith("[");
        android.widget.PopupMenu popup=new android.widget.PopupMenu(this,anchor);
        for(EditorRefactorActions.Kind kind:EditorRefactorActions.Kind.values()){
            boolean aroundForm=kind==EditorRefactorActions.Kind.FUNCTION||kind==EditorRefactorActions.Kind.METHOD||
                kind==EditorRefactorActions.Kind.CLASS||kind==EditorRefactorActions.Kind.MOVE||kind==EditorRefactorActions.Kind.MACRO;
            boolean aroundSymbol=kind==EditorRefactorActions.Kind.RENAME||kind==EditorRefactorActions.Kind.USAGES||
                kind==EditorRefactorActions.Kind.DEFINITION||kind==EditorRefactorActions.Kind.SIGNATURE||
                kind==EditorRefactorActions.Kind.HIERARCHY;
            if((form&&aroundSymbol)||(!form&&aroundForm))continue;
            popup.getMenu().add(0,kind.ordinal()+1,kind.ordinal(),kind.label);
        }
        final int enclosing=EditorRefactorActions.Kind.values().length+1;
        popup.getMenu().add(0,enclosing,0,"Actions for enclosing form…");
        popup.getMenu().add(0,enclosing+1,99,"Language server…");
        popup.setOnMenuItemClickListener(item->{
            if(!refactorSourceCurrent(edit,path,target.source))return true;
            if(item.getItemId()==enclosing+1){showLanguageServer();return true;}
            if(item.getItemId()==enclosing){
                worker.execute(()->{
                    try{
                        EditorStructuralEdit parent=EditorStructuralEdit.plan(target.source,target.start,target.end,"select-enclosing",StudioActivity.this::requestStructuralEdit);
                        runOnUiThread(()->showCaretActions(anchor,edit,path,parent));
                    }catch(Exception|LinkageError failure){runOnUiThread(()->refactorNotice(refactorFailure(failure)));}
                });
            }else{
                EditorRefactorActions.Kind action=EditorRefactorActions.Kind.values()[item.getItemId()-1];
                promptRefactor(action,edit,path,target.source,target.start,target.end);
            }
            return true;
        });
        popup.show();
    }

    private void structuralEdit(String action){
        if(!(editor instanceof CodeEditor)||!editor.isEnabled()||!activeFile.endsWith(".lxs"))return;
        CodeEditor edit=(CodeEditor)editor;
        final String path=activeFile;
        final int a=edit.getSelectionStart(),b=edit.getSelectionEnd();
        if(a<0||b<0)return;
        if(android.view.inputmethod.BaseInputConnection.getComposingSpanStart(edit.getText())>=0){
            refactorNotice("Finish typing the current word before changing the form.");return;
        }
        final String source=edit.getText().toString();
        worker.execute(()->{
            try{
                EditorStructuralEdit plan=EditorStructuralEdit.plan(source,Math.min(a,b),Math.max(a,b),action,StudioActivity.this::requestStructuralEdit);
                runOnUiThread(()->{
                    if(!refactorSourceCurrent(edit,path,source)||edit.getSelectionStart()!=a||edit.getSelectionEnd()!=b||
                       android.view.inputmethod.BaseInputConnection.getComposingSpanStart(edit.getText())>=0)return;
                    edit.beginBatchEdit();
                    try{
                        for(RefactorTextEdits.Edit change:plan.edits){
                            int start=RefactorTextEdits.utf16Offset(source,change.start);
                            int end=RefactorTextEdits.utf16Offset(source,change.end);
                            edit.getText().replace(start,end,change.replacement);
                        }
                        edit.setSelection(plan.start,plan.end);
                    }finally{edit.endBatchEdit();}
                    edit.post(()->{if(editor==edit)edit.bringPointIntoView(plan.start);});
                });
            }catch(Exception|LinkageError failure){
                runOnUiThread(()->refactorNotice(refactorFailure(failure)));
            }
        });
    }
    @Override public void onConfigurationChanged(android.content.res.Configuration configuration){super.onConfigurationChanged(configuration);shell.post(this::updateWindow);}

    private static final int EXPORT_DOCUMENT=903, IMPORT_SOURCE=904, SAVE_SOURCE=905, SHARED_STORAGE_SETTINGS=906, CHAT_ATTACH_DOCUMENT=907;
    private static final int SOURCE_LIMIT=1024*1024;
    private String pendingSource;
    private ChatGptConnection chat;
    private final ExecutorService terminalWorker=Executors.newSingleThreadExecutor();
    private TerminalSessions terminals;
    private LocalBuildService buildService;
    private EditText terminalInput, consoleInput;
    private View terminalLog, terminalArea;
    private LinearLayout.LayoutParams terminalParams;
    private float terminalNormalWeight;
    private boolean terminalExpanded;
    private String terminalDraft="", consoleDraft="";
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
    private ScrollView gitHistoryScroll;
    private final List<FileExplorerScroll> fileExplorerScrolls=new ArrayList<>();
    private int gitHistoryRestoreY;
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
        updateGitProgressVisibility();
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
    private static boolean gitToolbarContainer(JSONArray control){
        if(!"col".equals(control.optString(0)))return false;
        JSONArray children=control.optJSONArray(6);
        if(children==null)return false;
        for(int i=0;i<children.length();i++){
            JSONArray row=children.optJSONArray(i);
            if(row!=null&&gitToolbar(row))return true;
        }
        return false;
    }
    private boolean gitHistoryLogExpanded;
    private LinearLayout gitProgressStrip;
    private boolean gitProgressInHistory;
    private void updateGitProgressVisibility(){
        if(gitProgressStrip==null||gitProgressScroll==null)return;
        boolean success=gitProgressStage.isEmpty()&&"Finished successfully".equals(gitProgressHistory.peekLast());
        boolean collapsed=gitProgressInHistory&&success&&!gitHistoryLogExpanded;
        gitProgressScroll.setVisibility(collapsed?View.GONE:View.VISIBLE);
        android.view.ViewGroup.LayoutParams lp=gitProgressStrip.getLayoutParams();
        if(lp!=null&&lp.height!=dp(collapsed?30:76)){lp.height=dp(collapsed?30:76);gitProgressStrip.setLayoutParams(lp);}
        if(collapsed)gitProgressHeadline.setText("Finished successfully · Show Git log");
    }
    private View gitProgressStrip(boolean history){
        LinearLayout strip=new LinearLayout(this);strip.setOrientation(LinearLayout.VERTICAL);gitProgressStrip=strip;gitProgressInHistory=history;
        gitProgressHeadline=text("","editor",11);gitProgressHeadline.setMaxLines(2);
        strip.addView(gitProgressHeadline,new LinearLayout.LayoutParams(-1,-2));
        if(history)gitProgressHeadline.setOnClickListener(v->{gitHistoryLogExpanded=!gitHistoryLogExpanded;refreshGitProgress(false);});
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
            gitEnv.put("TMPDIR",getCacheDir().getAbsolutePath());
            try{Path linkedProgram=copyToolAsset("studio.lxs",getCacheDir().toPath());gitEnv.put("NATIVE_LISP_IDE_SOURCE",linkedProgram.toString());
                Path activeProgram=new File(getFilesDir(),"workspace/ide/studio-active-v239.lisp").toPath();Path program=Files.isRegularFile(activeProgram,LinkOption.NOFOLLOW_LINKS)?activeProgram:linkedProgram;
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
    private void runLocalGit(String project,String repository,boolean discover){
        runGitOperation(()->{
            Path shared=android.os.Environment.isExternalStorageManager()?android.os.Environment.getExternalStorageDirectory().toPath():null;
            Path root=ProjectTools.gitRoot(new File(getFilesDir(),"workspace"),project,repository,shared);
            Path cli=Paths.get(getApplicationInfo().nativeLibraryDir,"libnativelisp_cli.so");
            return discover?cliOutput(cli,root,"git-local-discover",root.toString()):cliOutput(cli,root,"git-local-branch");
        });
    }
    private void runGitShell(String project,String command,int captureLimit){
        if(gitBusy||terminalBusy){chatResult("git-result","A command is already running.");return;}
        long run=++gitProgressRun;
        updateGitProgress("Waiting for the local shell worker");
        eventHandler.removeCallbacks(gitProgressTick);eventHandler.postDelayed(gitProgressTick,1000);
        runGitOperation(()->{
            java.util.function.Consumer<String> progress=stage->runOnUiThread(()->{if(gitBusy&&run==gitProgressRun)updateGitProgress(stage);});
            progress.accept("Preparing the local Git and shell environment");
            TerminalSessions session=terminals(progress);
            progress.accept("Starting the shell and submitting the Git command");
            return session.executeGit(project,command,60,captureLimit,progress);
        });
    }
    private void runGitOperation(Callable<String> operation){runGitOperation("git-result",operation);}
    private void runGitOperation(String event,Callable<String> operation){
        if(gitBusy||terminalBusy){chatResult(event,"A command is already running.");return;}
        gitBusy=true;if(editor!=null)editor.setEnabled(false);
        terminalWorker.execute(()->{String output;try{output=operation.call();}catch(Exception e){output="Git error: "+e.getMessage();}final String result=output;runOnUiThread(()->{
            gitBusy=false;
            if(!gitProgressStage.isEmpty()){
                updateGitProgress("");
                gitProgressHistory.addLast(result.endsWith("[exit 0]")?"Finished successfully":result.endsWith("[timeout; shell reset]")?"Timed out; shell reset":"Finished with an error; see Git output");
                while(gitProgressHistory.size()>24)gitProgressHistory.removeFirst();
                refreshGitProgress(true);eventHandler.removeCallbacks(gitProgressTick);
            }
            chatResult(event,result);
        });});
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
        if(event.getAction()==KeyEvent.ACTION_DOWN&&!event.isCtrlPressed()&&!event.isAltPressed()&&
           !event.isShiftPressed()&&!event.isMetaPressed()&&editor instanceof CodeEditor&&editor.hasFocus()){
            CodeEditor code=(CodeEditor)editor;
            if(event.getKeyCode()==KeyEvent.KEYCODE_TAB&&code.acceptInline())return true;
            if(event.getKeyCode()==KeyEvent.KEYCODE_ESCAPE&&code.inlineGhost!=null){code.dismissInline();return true;}
        }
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
                terminalInput.clearFocus();
                if(editor instanceof CodeEditor&&editor.isEnabled()&&touchWithin(editor,event)){
                    // A terminal-to-editor tap must not hide the target editor's IME.
                    CodeEditor code=(CodeEditor)editor;
                    code.requestFocus();
                    code.showKeyboardForCaret();
                }else{
                    shell.requestFocus();
                    ((android.view.inputmethod.InputMethodManager)getSystemService(INPUT_METHOD_SERVICE))
                        .hideSoftInputFromWindow(shell.getWindowToken(),0);
                }
            }
        }
        return handled;
    }
    private void submitField(String event,EditText field,boolean executionField){
        String value=field.getText().toString();
        if(!executionField||!value.trim().isEmpty())request(event,value);
    }
    private void runTerminal(String project,String command){
        if(terminalBusy){chatResult("terminal-result","A command is already running.");return;}
        TerminalSessions sessions=terminals();terminalBusy=true;terminalWorker.execute(()->{String output;try{sessions.execute(project,command,command.trim().startsWith("lbuild ")?120:30,partial->runOnUiThread(()->chatResult("terminal-replace",project+"\n"+partial)));output=sessions.display(project);}catch(Exception e){output="Terminal error: "+e.getMessage();}final String result=output;runOnUiThread(()->{terminalBusy=false;chatResult(result.startsWith("Terminal error:")?"terminal-result":"terminal-replace",result.startsWith("Terminal error:")?result:project+"\n"+result);});});
    }
    private void terminalAction(String project,String action){
        try{
            if(action.equals("history")){String[] history=terminals().history(project);if(history.length==0){chatResult("terminal-result","No commands in this session.");return;}new AlertDialog.Builder(this).setTitle("Command history").setItems(history,(d,i)->{if(terminalInput!=null){terminalInput.setText(history[i]);terminalInput.setSelection(terminalInput.length());}}).setNegativeButton("Cancel",null).show();return;}
            String result=terminals().manage(project,action);chatResult(action.equals("stop")?"terminal-result":"terminal-replace",action.equals("stop")?result:project+"\n"+result);
        }catch(Exception e){chatResult("terminal-result","Terminal error: "+e.getMessage());}
    }
    private final java.util.ArrayDeque<String[]> observedEvents=new java.util.ArrayDeque<>();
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
        if(shellWatchRunning||busy||gitBusy||terminalBusy||assistantBusy||!hasWindowFocus()||editorSelecting()||!observedEvents.isEmpty()){scheduleShellWatch();return;}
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
                if(shellWatchForeground&&generation==shellWatchGeneration&&hasWindowFocus()&&!editorSelecting()&&!busy&&!gitBusy&&!terminalBusy&&!assistantBusy&&observedEvents.isEmpty()){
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
        Button editorOptions=new Button(this);
        editorOptions.setText("Editor options");editorOptions.setTextColor(ink);
        editorOptions.setBackground(controlSurface(panel,AppearanceStyle.Element.BUTTON,false,appearance));
        tools.addView(editorOptions,new LinearLayout.LayoutParams(0,-2,2));
        editorOptions.setOnClickListener(v->{dialog.dismiss();showEditorOptions();});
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
                else{int i=Math.max(0,section.getSelectedItemPosition());JSONArray model=sections.getJSONArray(i);String key=designerSectionKey(model);int width=key.equals("expanded")?1000:key.equals("wide")?760:key.equals("compact")?360:Math.max(320,getResources().getConfiguration().screenWidthDp-32);int height=key.equals("expanded")?640:key.equals("wide")?360:key.equals("compact")?760:670;ScrollView scroll=new ScrollView(StudioActivity.this);HorizontalScrollView horizontal=new HorizontalScrollView(StudioActivity.this);horizontal.setFillViewport(false);LinearLayout preview=new LinearLayout(StudioActivity.this);preview.setOrientation(1);preview.addView(tile(model,false),new LinearLayout.LayoutParams(dp(width),dp(height)));horizontal.addView(preview,new HorizontalScrollView.LayoutParams(-2,-2));scroll.addView(horizontal,new ScrollView.LayoutParams(-1,-2));stage.addView(scroll,new FrameLayout.LayoutParams(-1,-1));}
            }catch(JSONException e){Toast.makeText(StudioActivity.this,"Invalid layout model",Toast.LENGTH_LONG).show();}}
        }
        Designer designer=new Designer();toggle.setOnClickListener(v->{treeMode[0]=!treeMode[0];designerTreeMode=treeMode[0];toggle.setText(treeMode[0]?"Canvas":"Tree");section.setEnabled(!treeMode[0]);designer.show();});
        section.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener(){public void onItemSelected(AdapterView<?> parent,View view,int position,long id){designerSection=keys.get(position);if(!treeMode[0])designer.show();}public void onNothingSelected(AdapterView<?> parent){}});
        dialog.show();if(dialog.getWindow()!=null){dialog.getWindow().setLayout(-1,Math.min(dp(790),(int)(getResources().getDisplayMetrics().heightPixels*0.94)));}content.setBackgroundColor(bg);hint.setTextColor(ink);designer.show();
    }
    private void agentFlow(JSONArray action)throws JSONException {
        final JSONArray nodes=action.getJSONArray(1),links=action.getJSONArray(2);
        final int cardWidth=dp(158),cardHeight=dp(80);
        final int[] canvasSize={dp(340),dp(440)};
        final java.util.LinkedHashMap<String,android.graphics.Point> positions=new java.util.LinkedHashMap<>();
        for(int i=0;i<nodes.length();i++){
            JSONArray node=nodes.getJSONArray(i);String id=node.getString(0);int x=dp(node.getInt(4)),y=dp(node.getInt(5));
            positions.put(id,new android.graphics.Point(x,y));canvasSize[0]=Math.max(canvasSize[0],x+cardWidth+dp(24));canvasSize[1]=Math.max(canvasSize[1],y+cardHeight+dp(24));
        }
        LinearLayout content=new LinearLayout(this);content.setOrientation(1);content.setPadding(dp(6),dp(5),dp(6),dp(5));content.setBackgroundColor(bg);
        TextView hint=text("Tap a block to edit its role, model or #commands. Long-press and drag to move it. Switch to Connect mode and drag a caller onto a worker to authorize delegation.","muted",12);content.addView(hint,new LinearLayout.LayoutParams(-1,-2));
        Button mode=new Button(this);mode.setText("Move blocks");content.addView(mode,new LinearLayout.LayoutParams(-1,dp(44)));
        final boolean[] connecting={false};mode.setOnClickListener(v->{connecting[0]=!connecting[0];mode.setText(connecting[0]?"Connect caller → worker":"Move blocks");});
        ScrollView vertical=new ScrollView(this);HorizontalScrollView horizontal=new HorizontalScrollView(this);FrameLayout stage=new FrameLayout(this);
        horizontal.addView(stage,new FrameLayout.LayoutParams(canvasSize[0],canvasSize[1]));vertical.addView(horizontal,new ScrollView.LayoutParams(-1,-2));content.addView(vertical,new LinearLayout.LayoutParams(-1,0,1));
        AlertDialog dialog=new AlertDialog.Builder(this).setTitle("Agent delegation flow").setView(content).setNegativeButton("Close",null).create();
        View arrows=new View(this){
            final android.graphics.Paint paint=new android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG);
            @Override protected void onDraw(android.graphics.Canvas canvas){super.onDraw(canvas);paint.setColor(success);paint.setStrokeWidth(dp(2));
                for(int i=0;i<links.length();i++){
                    JSONArray link=links.optJSONArray(i);if(link==null)continue;android.graphics.Point a=positions.get(link.optString(0)),b=positions.get(link.optString(1));if(a==null||b==null)continue;
                    float x1=a.x+cardWidth/2f,y1=a.y+cardHeight/2f,x2=b.x+cardWidth/2f,y2=b.y+cardHeight/2f,dx=x2-x1,dy=y2-y1;
                    if(Math.abs(dx)+Math.abs(dy)<1)continue;
                    float t=1f/Math.max(Math.abs(dx)/(cardWidth/2f),Math.abs(dy)/(cardHeight/2f));
                    float ax=x2-dx*t,ay=y2-dy*t;canvas.drawLine(x1,y1,ax,ay,paint);
                    double angle=Math.atan2(dy,dx);float len=dp(11);canvas.drawLine(ax,ay,ax-(float)(len*Math.cos(angle-.48)),ay-(float)(len*Math.sin(angle-.48)),paint);canvas.drawLine(ax,ay,ax-(float)(len*Math.cos(angle+.48)),ay-(float)(len*Math.sin(angle+.48)),paint);
                }
            }
        };stage.addView(arrows,new FrameLayout.LayoutParams(-1,-1));
        stage.setOnDragListener((v,e)->{
            if(!(e.getLocalState() instanceof String))return false;
            if(e.getAction()==DragEvent.ACTION_DROP&&!connecting[0]){
                String id=(String)e.getLocalState();float density=getResources().getDisplayMetrics().density;
                int x=Math.max(0,Math.min(1200,Math.round((e.getX()-cardWidth/2f)/density))),y=Math.max(0,Math.min(1200,Math.round((e.getY()-cardHeight/2f)/density)));
                dialog.dismiss();request("chat-agent-move","("+JSONObject.quote(id)+" "+x+" "+y+")");return true;
            }return !connecting[0];
        });
        for(int i=0;i<nodes.length();i++){
            JSONArray node=nodes.getJSONArray(i);String id=node.getString(0);android.graphics.Point point=positions.get(id);String model=node.getString(2);String access=node.getString(3);
            TextView block=text("@"+id+"\n"+model+" · "+access,"panel",12);block.setGravity(Gravity.CENTER);block.setPadding(dp(4),dp(4),dp(4),dp(4));block.setBackground(controlSurface(panel,AppearanceStyle.Element.BUTTON,false,appearance));block.setContentDescription("Agent "+id+", "+model+", "+access);
            FrameLayout.LayoutParams lp=new FrameLayout.LayoutParams(cardWidth,cardHeight);lp.leftMargin=point.x;lp.topMargin=point.y;stage.addView(block,lp);
            block.setOnClickListener(v->{dialog.dismiss();request("chat-agent-edit",id);});
            block.setOnLongClickListener(v->v.startDragAndDrop(android.content.ClipData.newPlainText("agent",id),new View.DragShadowBuilder(v),id,0));
            block.setOnDragListener((v,e)->{
                if(!connecting[0]||!(e.getLocalState() instanceof String))return false;
                String from=(String)e.getLocalState();if(e.getAction()==DragEvent.ACTION_DROP&&!from.equals(id)){
                    dialog.dismiss();request("chat-agent-edge","("+JSONObject.quote(from)+" "+JSONObject.quote(id)+")");return true;
                }return true;
            });
        }
        Button create=new Button(this);create.setText("+ Create new agent");content.addView(create,new LinearLayout.LayoutParams(-1,dp(44)));create.setOnClickListener(v->{dialog.dismiss();request("chat-agent-selected","!create");});
        dialog.show();if(dialog.getWindow()!=null)dialog.getWindow().setLayout(-1,Math.min(dp(790),(int)(getResources().getDisplayMetrics().heightPixels*.94)));
    }
    static boolean sharedStorageGranted(){return android.os.Environment.isExternalStorageManager();}
    private void reportSharedStorage(){String status=sharedStorageGranted()?"All files access: granted":"All files access: not granted";Toast.makeText(this,status,Toast.LENGTH_LONG).show();chatResult("storage-result",status); }
    private void sharedStorageSettings(){
        new android.app.AlertDialog.Builder(this).setTitle("Android shared storage")
            .setMessage((sharedStorageGranted()?"All files access is granted.":"All files access is not granted.")+"\nThis setting permits the IDE shell to access shared files, including Downloads. With assistant shell access enabled, the assistant can also read or modify those files. Other apps' private directories remain protected.")
            .setNegativeButton("Close",(d,w)->reportSharedStorage())
            .setPositiveButton("Open Android settings",(d,w)->{
                try{startActivityForResult(new Intent(android.provider.Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,android.net.Uri.parse("package:"+getPackageName())),SHARED_STORAGE_SETTINGS);}
                catch(android.content.ActivityNotFoundException e){try{startActivityForResult(new Intent(android.provider.Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION),SHARED_STORAGE_SETTINGS);}catch(android.content.ActivityNotFoundException unavailable){chatResult("storage-result","Android storage settings unavailable.");}}
            }).show();
    }
    private void showMemoryStatus(String report){
        new AlertDialog.Builder(this).setTitle("Memory status").setMessage(report).setPositiveButton("Close",null).show();
    }
    @Override public void onTrimMemory(int level){
        super.onTrimMemory(level);
        if(level>=android.content.ComponentCallbacks2.TRIM_MEMORY_RUNNING_LOW && level<=android.content.ComponentCallbacks2.TRIM_MEMORY_RUNNING_CRITICAL){
            android.util.Log.w("LAXIS","Android reports memory pressure level "+level+"; preserve your work");
            if(shellWatchForeground)runOnUiThread(()->Toast.makeText(this,"Memory is low. Save your work and check Memory.",Toast.LENGTH_LONG).show());
        }
    }
    private void showEditorOptions() {
        EditorOptions.show(this, () -> {
            delimiterPalette = EditorOptions.delimiterPalette(this, dark);
            if (editor instanceof CodeEditor) {
                CodeEditor code=(CodeEditor)editor;
                code.repaintDelimiterSpans();
                code.requestEditorAnalysis(-1);
                diagnoseEditor(code);updateInlineHints(code);
            }
        });
    }
    private void platformAction(JSONArray action)throws JSONException {
        switch(action.getString(0)) {
            case "select-range": {
                if(editor==null)return;byte[] bytes=editor.getText().toString().getBytes(StandardCharsets.UTF_8);int start=action.getInt(1),end=action.getInt(2);
                if(start<0||end<start||end>bytes.length)throw new JSONException("Invalid editor selection");
                editor.requestFocus();editor.setSelection(new String(bytes,0,start,StandardCharsets.UTF_8).length(),new String(bytes,0,end,StandardCharsets.UTF_8).length());return;
            }
            case "memory-status": showMemoryStatus(action.getString(1));return;
            case "layout-designer": layoutDesigner(action);return;
            case "agent-flow": agentFlow(action);return;
            case "chat-composer-clear": composerDraft="";if(composerInput!=null)composerInput.setText("");return;
            case "layout-appearance": new AppearanceDialog(this,appearance,dark,bg,panel,toolbar,ink,edge,success,this::dp,style->{saveLegacyAppearance(style);request("ui-note","Legacy appearance applied");},()->{}).show();return;
            case "layout-notice": new AlertDialog.Builder(this).setTitle("LAXIS Studio "+installedVersion()).setMessage(nativeLayoutInfo()+"\n"+action.getString(1)).setPositiveButton("OK",null).show();return;
            case "keyboard-accessory": accessoryEnabled=!accessoryEnabled;getPreferences(MODE_PRIVATE).edit().putBoolean("lispKeys",accessoryEnabled).apply();updateKeyboardChrome();return;
            case "device-permissions": devices.settings();return;
            case "device-capabilities":
                chatResult("device-capabilities-result",new String(devices.studioCapabilitiesResult(),StandardCharsets.UTF_8));return;
            case "storage-settings": sharedStorageSettings();return;
            case "storage-status": reportSharedStorage();return;
            case "git-run": runGit(action.getString(1),action.length()>3?action.getString(2):"",action.getString(action.length()>3?3:2));return;
            case "git-local-branch": runLocalGit(action.getString(1),action.getString(2),false);return;
            case "git-local-discover": runLocalGit(action.getString(1),action.getString(2),true);return;
            case "git-shell": runGitShell(action.getString(1),action.getString(2),action.optInt(3,PersistentShell.DEFAULT_CAPTURE_LIMIT));return;
            case "github-api": runGitHubApi(action.getString(1),action.getString(2),action.getString(3),action.getString(4));return;
            case "git-connect": connectGitHub();return;
            case "git-disconnect": if(git!=null)git.disconnect();chatResult("git-result","GitHub token removed from this session.");return;
            case "terminal-run": runTerminal(action.getString(1),action.getString(2));return;
            case "terminal-manage": terminalAction(action.getString(1),action.getString(2));return;
            case "chat-attach": {
                Intent select=new Intent(Intent.ACTION_OPEN_DOCUMENT);select.addCategory(Intent.CATEGORY_OPENABLE);select.setType("*/*");select.putExtra(Intent.EXTRA_ALLOW_MULTIPLE,true);select.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
                try{startActivityForResult(select,CHAT_ATTACH_DOCUMENT);}catch(android.content.ActivityNotFoundException e){chatResult("chat-attachment-result",attachmentLabel());Toast.makeText(this,"Android file picker unavailable",Toast.LENGTH_LONG).show();}return;
            }
            case "chat-attachments-clear": chatAttachments.clear();chatResult("chat-attachment-result","");return;
            case "chat-scroll": navigateChat(action.getString(1));return;
            case "chat-manage-usage":
                try{startActivity(new Intent(Intent.ACTION_VIEW,android.net.Uri.parse("https://chatgpt.com/#settings/usage")));}
                catch(android.content.ActivityNotFoundException e){Toast.makeText(this,"Open ChatGPT settings to manage usage.",Toast.LENGTH_LONG).show();}return;
            case "chat-input-reset":
                composerDraft="";chatFollow=true;chatScrollY=0;
                if(composerInput!=null)composerInput.setText("");
                chatAttachments.clear();chatResult("chat-attachment-result","");return;
            case "chat-goal-view": case "chat-fork": case "chat-diagnostics-view": case "chat-archive-export": case "chat-status": case "chat-connect": case "chat-models": case "chat-logout": case "chat-send": case "chat-diagnostic": case "chat-clear": case "chat-stop": case "chat-memory-load": case "chat-steer": case "chat-history": case "chat-history-open":
                if(chat==null)chat=new ChatGptConnection(this,this::chatResult,terminals(),this::gitTask,this::reloadForAgent);
                String chatAction=action.getString(0);
                if(chatAction.equals("chat-history-open")){composerDraft="";chatFollow=true;chatScrollY=0;}
                if(chatAction.equals("chat-logout")||chatAction.equals("chat-memory-load")||chatAction.equals("chat-history-open")){chatAttachments.clear();chatResult("chat-attachment-result","");}
                if(chatAction.equals("chat-send")){
                    if(chat.action(action,new java.util.ArrayList<>(chatAttachments))){chatAttachments.clear();chatResult("chat-attachment-result","");composerDraft="";chatFollow=true;if(composerInput!=null)composerInput.setText("");}
                }else if(chatAction.equals("chat-steer")){
                    if(chat.action(action,java.util.Collections.emptyList())&&composerDraft.equals(action.getString(1))){composerDraft="";if(composerInput!=null)composerInput.setText("");}
                }else chat.action(action,java.util.Collections.emptyList());return;
            case "prompt-multiline":
            case "prompt": {
                final String event=action.getString(3);
                EditText field=new EditText(this);boolean multiline=action.getString(0).equals("prompt-multiline");field.setSingleLine(!multiline);if(multiline){field.setInputType(android.text.InputType.TYPE_CLASS_TEXT|android.text.InputType.TYPE_TEXT_FLAG_MULTI_LINE|android.text.InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);field.setTypeface(Typeface.MONOSPACE);field.setGravity(Gravity.TOP|Gravity.START);field.setMinLines(10);field.setMaxLines(20);field.setHorizontallyScrolling(true);}field.setHint(action.getString(2));field.setText(action.getString(4));field.setSelection(field.length());
                LinearLayout content=new LinearLayout(this);content.setPadding(dp(20),dp(8),dp(20),0);content.addView(field,new LinearLayout.LayoutParams(-1,-2));
                android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle(action.getString(1)).setView(content).setNegativeButton("Cancel",null).setPositiveButton("OK",(d,w)->request(event,field.getText().toString())).create();
                dialog.setOnShowListener(d->{field.requestFocus();dialog.getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_VISIBLE);});dialog.show();return;
            }
            case "choose": {
                final String event=action.getString(2);JSONArray choices=action.getJSONArray(3);
                ArrayList<String> labels=new ArrayList<>(), values=new ArrayList<>();
                for(int i=0;i<choices.length();i++){JSONArray item=choices.getJSONArray(i);labels.add(item.getString(0));values.add(item.getString(1));}
                if(event.equals("test-selected")&&requiresNativeStartup()){
                    openTestExplorer(labels,values);return;
                }
                boolean layoutChoices=event.equals("layout-style-choice")
                    || (event.equals("file-command") && values.contains("layout-style-menu") && values.contains("layout-designer"));
                if(layoutChoices){labels.add(0,"Editor options…");values.add(0,"");}
                if(localHistory!=null&&event.equals("file-command")&&(action.getString(1).equals("File")||
                   action.getString(1).equals("Edit / Navigate"))){
                    labels.add(0,"Undo last project refactor…"); values.add(0,"@history-refactor");
                    labels.add(0,"Recover drafts…");values.add(0,"@history-drafts");
                    labels.add(0,"Local History…");values.add(0,"@history-local");
                }
                if(requiresNativeStartup()&&event.equals("file-command")&&
                   (action.getString(1).equals("File")||action.getString(1).equals("Commands"))){
                    labels.add("Source debugger…");values.add("@source-debugger");
                    labels.add("Remote compute…");values.add("@remote-compute");
                    labels.add("Language server…");values.add("@language-server");
                    labels.add(0,"Build standalone APK…");values.add(0,"@standalone-build");
                    labels.add(0,"New Android app…");values.add(0,"@standalone-new");
                }
                if(values.contains("@section")){showGroupedCommands(action.getString(1),event,labels,values);return;}
                android.app.AlertDialog.Builder dialog=new android.app.AlertDialog.Builder(this).setTitle(action.getString(1)).setNegativeButton("Cancel",null);
                if(labels.isEmpty())dialog.setMessage("No matching items.");
                else dialog.setItems(labels.toArray(new String[0]),(d,w)->{
                    String choice=values.get(w);
                    if(layoutChoices&&w==0)showEditorOptions();else dispatchChoice(event,choice);
                });
                dialog.show();return;
            }
            case "open-document": {
                Intent open=new Intent(Intent.ACTION_OPEN_DOCUMENT);open.addCategory(Intent.CATEGORY_OPENABLE);open.setType("*/*");open.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);startActivityForResult(open,IMPORT_SOURCE);return;
            }
            case "save-document": {
                pendingSource=action.getString(2);Intent save=new Intent(Intent.ACTION_CREATE_DOCUMENT);save.addCategory(Intent.CATEGORY_OPENABLE);save.setType("text/plain");save.putExtra(Intent.EXTRA_TITLE,action.getString(1));startActivityForResult(save,SAVE_SOURCE);return;
            }
            case "save-native-build-inputs": {
                String filename=action.getString(1);
                if(!filename.matches("[A-Za-z0-9_-]{1,40}-native-apk-inputs[.]json"))
                    throw new JSONException("Invalid native build inputs filename");
                String snapshot=action.getJSONArray(2).toString();
                if(utf(snapshot).length>2*1024*1024)
                    throw new JSONException("Native build inputs exceed 2 MiB");
                pendingSource=snapshot;
                Intent save=new Intent(Intent.ACTION_CREATE_DOCUMENT);
                save.addCategory(Intent.CATEGORY_OPENABLE);
                save.setType("application/json");
                save.putExtra(Intent.EXTRA_TITLE,filename);
                startActivityForResult(save,SAVE_SOURCE);
                return;
            }
            default: exportApk(action);
        }
    }
    private void openTestExplorer(java.util.List<String> legacyLabels,java.util.List<String> legacyPaths){
        worker.execute(()->{
            try{
                final long owner=linkedSession[0];
                if(owner==0)throw new IOException("Studio session is not ready.");
                EditorTestExplorer explorer=EditorTestExplorer.discover((event,argument,text)->{
                    if(linkedSession[0]!=owner)throw new IOException("Studio session changed. Reopen Test Explorer.");
                    return requestNativeStudio(event,argument,text);
                });
                runOnUiThread(()->{
                    if(!isDestroyed())showTestExplorer(explorer,legacyLabels,legacyPaths);
                });
            }catch(Exception|LinkageError failure){
                runOnUiThread(()->{
                    if(!isDestroyed())new AlertDialog.Builder(this).setTitle("Test Explorer")
                        .setMessage(refactorFailure(failure)).setNegativeButton("Close",null)
                        .setNeutralButton("Select test file",(d,w)->legacyTestFiles(legacyLabels,legacyPaths)).show();
                });
            }
        });
    }

    private void legacyTestFiles(java.util.List<String> labels,java.util.List<String> paths){
        if(labels.isEmpty()){refactorNotice("No matching test files.");return;}
        new AlertDialog.Builder(this).setTitle("Select test file")
            .setItems(labels.toArray(new String[0]),(d,w)->request("test-selected",paths.get(w)))
            .setNegativeButton("Close",null).show();
    }

    private void showTestExplorer(EditorTestExplorer tool,java.util.List<String> legacyLabels,java.util.List<String> legacyPaths){
        java.util.List<EditorTestExplorer.Case> rows=new ArrayList<>(tool.cases.values());
        String[] names=new String[rows.size()];
        boolean hasFailures=false;
        for(int i=0;i<rows.size();i++){
            EditorTestExplorer.Case test=rows.get(i);
            EditorTestExplorer.Outcome outcome=tool.outcomes.get(test.id);
            String status=outcome==null?"○":outcome.passed?"PASS":"FAIL";
            if(outcome!=null&&!outcome.passed)hasFailures=true;
            names[i]=status+"  "+test.name+(test.mode.equals("suite")?"  [whole file]":"")+"\n"+test.file;
        }
        AlertDialog.Builder dialog=new AlertDialog.Builder(this).setTitle("Test Explorer")
            .setNegativeButton("Close",null)
            .setNeutralButton("Select test file",(d,w)->legacyTestFiles(legacyLabels,legacyPaths));
        if(names.length==0)dialog.setMessage("No configured tests detected.");
        else dialog.setItems(names,(d,w)->showTestCase(tool,rows.get(w),legacyLabels,legacyPaths));
        if(hasFailures)dialog.setPositiveButton("Rerun failures",(d,w)->runExplorerTests(tool,null,legacyLabels,legacyPaths));
        dialog.show();
    }

    private void showTestCase(EditorTestExplorer tool,EditorTestExplorer.Case test,
                              java.util.List<String> legacyLabels,java.util.List<String> legacyPaths){
        EditorTestExplorer.Outcome outcome=tool.outcomes.get(test.id);
        AlertDialog.Builder dialog=new AlertDialog.Builder(this).setTitle(test.name)
            .setNegativeButton("Back",(d,w)->showTestExplorer(tool,legacyLabels,legacyPaths))
            .setPositiveButton(test.mode.equals("suite")?"Run file":"Run test",
                (d,w)->runExplorerTests(tool,test.id,legacyLabels,legacyPaths));
        if(outcome==null){
            String explanation=test.mode.equals("suite")?"Runs the complete legacy test file; assertions share setup.":"Runs this test with its configured project setup.";
            dialog.setMessage(explanation);
        }else if(!outcome.locations.isEmpty()){
            ArrayList<String> labels=new ArrayList<>();
            labels.add(outcome.passed?"PASS":outcome.message);
            for(EditorRefactorRun.Location location:outcome.locations)labels.add(location.label);
            dialog.setItems(labels.toArray(new String[0]),(d,w)->{
                if(w==0){showTestCase(tool,test,legacyLabels,legacyPaths);return;}
                navigateTestLocation(outcome.locations.get(w-1));
            });
        }else dialog.setMessage((outcome.passed?"PASS\n\n":"FAIL\n\n")+outcome.message);
        if((outcome==null||outcome.locations.isEmpty())&&test.first<test.end)
            dialog.setNeutralButton("Go to source",(d,w)->{
                String content=tool.sources.get(test.file);
                if(content!=null)navigateTestLocation(new EditorRefactorRun.Location(test.file,content,
                    test.first,test.end,test.name,false));
            });
        dialog.show();
    }

    private void navigateTestLocation(EditorRefactorRun.Location location){
        if(location.path.equals(activeFile)){selectSymbolLocation(location);return;}
        if(busy||gitBusy||assistantBusy){refactorNotice("Wait for the current operation before opening test source.");return;}
        pendingSymbolLocation=location;
        request("open",location.path);
    }

    private void runExplorerTests(EditorTestExplorer tool,String selectedId,
                                  java.util.List<String> legacyLabels,java.util.List<String> legacyPaths){
        if(busy||gitBusy||assistantBusy){refactorNotice("Wait for the current operation before running tests.");return;}
        flushDraft();
        final EditText shown=editor;
        final String path=activeFile,buffer=shown==null?null:shown.getText().toString();
        busy=true;if(shown!=null)shown.setEnabled(false);
        worker.execute(()->{
            try{
                if(localHistory!=null&&buffer!=null&&historyPath(path)){
                    refactorWorkspaceGate.lock();
                    try{
                        if(!buffer.equals(localHistory.readWorkspaceText(historyWorkspace(),path)))
                            throw new IOException("Save the current source, then reopen Test Explorer.");
                    }finally{refactorWorkspaceGate.unlock();}
                }
                List<String> ids=selectedId==null?tool.failures():java.util.Collections.singletonList(selectedId);
                java.util.LinkedHashMap<String,EditorTestExplorer.Outcome> results=new java.util.LinkedHashMap<>();
                for(String id:ids)results.put(id,tool.run(id));
                runOnUiThread(()->{
                    if(isDestroyed())return;idle();if(editor==shown&&shown!=null)shown.setEnabled(!assistantBusy);
                    tool.outcomes.putAll(results);
                    if(selectedId==null)showTestExplorer(tool,legacyLabels,legacyPaths);
                    else showTestCase(tool,tool.cases.get(selectedId),legacyLabels,legacyPaths);
                });
            }catch(Exception|LinkageError failure){
                runOnUiThread(()->{
                    if(isDestroyed())return;idle();if(editor==shown&&shown!=null)shown.setEnabled(!assistantBusy);
                    new AlertDialog.Builder(this).setTitle("Test Explorer").setMessage(refactorFailure(failure))
                        .setNegativeButton("Close",null)
                        .setPositiveButton("Refresh",(d,w)->openTestExplorer(legacyLabels,legacyPaths)).show();
                });
            }
        });
    }

    private StudioUpgrade studioUpgrade;
    private void openStudioUpgrade(){
        if(studioUpgrade==null)studioUpgrade=new StudioUpgrade(this,terminalWorker,line->chatResult("terminal-result",line),
            ()->request("show-terminal",""));
        studioUpgrade.open();
    }
    private StudioStandaloneExport standaloneExporter;
    private StudioStandaloneExport standalone(){
        if(standaloneExporter==null)standaloneExporter=new StudioStandaloneExport(this,worker,new StudioStandaloneExport.Host(){
            @Override public String activeText(){return editor==null?previousBuffer:editor.getText().toString();}
            @Override public boolean beginProjectCreate(){
                if(!exclusiveProjectChange()){
                    refactorNotice("Restart Studio with no Git, Terminal, or Assistant session before creating an app.");
                    return false;
                }
                flushDraft();
                busy=true;
                if(editor!=null)editor.setEnabled(false);
                return true;
            }
            @Override public void finishProjectCreate(JSONArray model,String issue){
                idle();
                if(editor!=null)editor.setEnabled(!assistantBusy);
                if(issue!=null){refactorNotice("App creation: "+issue);return;}
                try{render(model,"standalone-app-created");refactorNotice("Counter project ready. File → Build standalone APK.");}
                catch(Exception failure){refactorNotice("App project saved. Reopen it to refresh the editor.");}
            }
            @Override public void report(String text){refactorNotice(text);}
        });
        return standaloneExporter;
    }
    private void requestStandaloneBuild(){
        if(requiresNativeStartup())request("project-apk","");
        else standalone().showBuild();
    }
    private boolean hasStandaloneProject(){
        String[] parts=activeFile.split("/",3);
        if(parts.length!=3||!parts[0].equals("projects")||!parts[1].matches("[a-z][a-z0-9-]{0,39}"))return false;
        return Files.isRegularFile(historyWorkspace().resolve("projects").resolve(parts[1]).resolve("app.lxd"),LinkOption.NOFOLLOW_LINKS);
    }
    private String documentName(android.net.Uri uri)throws IOException {
        try(android.database.Cursor cursor=getContentResolver().query(uri,new String[]{android.provider.OpenableColumns.DISPLAY_NAME},null,null,null)){
            if(cursor!=null&&cursor.moveToFirst()){String name=cursor.getString(0);if(name!=null&&name.matches("[A-Za-z0-9_][A-Za-z0-9_.-]*\\.lisp")&&name.length()<=100)return name;}
        }
        throw new IOException("Select a .lisp file with an ASCII filename (letters, digits, dot, underscore or hyphen).");
    }
    private void sourceDocumentResult(int requestCode,int resultCode,Intent data){
        final String snapshot=pendingSource;pendingSource=null;
        if(resultCode!=RESULT_OK||data==null||data.getData()==null){request("ui-note","File operation cancelled");return;}
        final android.net.Uri uri=data.getData();busy=true;if(editor!=null)editor.setEnabled(false);
        worker.execute(()->{String event="ui-note",argument;try{
            if(requestCode==IMPORT_SOURCE){String name=documentName(uri);try(InputStream in=getContentResolver().openInputStream(uri);ByteArrayOutputStream out=new ByteArrayOutputStream()){
                if(in==null)throw new IOException("Cannot open source");byte[] bytes=new byte[8192];int n;while((n=in.read(bytes))!=-1){if(out.size()+n>SOURCE_LIMIT)throw new IOException("Source exceeds 1 MiB");out.write(bytes,0,n);}
                String source=StandardCharsets.UTF_8.newDecoder().decode(java.nio.ByteBuffer.wrap(out.toByteArray())).toString();event="import-result";argument=name+"\n"+source;
            }}else{if(snapshot==null)throw new IOException("Save session expired");try(OutputStream out=getContentResolver().openOutputStream(uri,"wt")){if(out==null)throw new IOException("Cannot open destination");out.write(utf(snapshot));}argument="Source exported to Android Files";}
        }catch(Exception e){event="ui-note";argument="File operation failed: "+e.getMessage();}final String resultEvent=event,resultArgument=argument;runOnUiThread(()->{if(isDestroyed())return;idle();if(editor!=null)editor.setEnabled(true);request(resultEvent,resultArgument);});});
    }
    private File pendingApk;
    private String pendingPackage;
    private synchronized KeyStore.PrivateKeyEntry exportKey() throws Exception {
        KeyStore ks=KeyStore.getInstance("AndroidKeyStore");ks.load(null);
        String alias="native-lisp-export-v1";
        if(!ks.containsAlias(alias)){
            KeyPairGenerator generator=KeyPairGenerator.getInstance(KeyProperties.KEY_ALGORITHM_RSA,"AndroidKeyStore");
            generator.initialize(new KeyGenParameterSpec.Builder(alias,KeyProperties.PURPOSE_SIGN|KeyProperties.PURPOSE_VERIFY).setKeySize(2048).setDigests(KeyProperties.DIGEST_SHA256).setSignaturePaddings(KeyProperties.SIGNATURE_PADDING_RSA_PKCS1).build());
            generator.generateKeyPair();
        }
        return (KeyStore.PrivateKeyEntry)ks.getEntry(alias,null);
    }
    private String cliOutput(Path cli,Path workspace,String... arguments)throws Exception {
        java.util.List<String> command=new java.util.ArrayList<>();command.add(cli.toString());Collections.addAll(command,arguments);
        ProcessBuilder builder=new ProcessBuilder(command).directory(workspace.toFile()).redirectErrorStream(true);builder.environment().put("LD_LIBRARY_PATH",cli.getParent().toString());
        Process process=builder.start();process.getOutputStream().close();ByteArrayOutputStream result=new ByteArrayOutputStream();
        FutureTask<String> reader=new FutureTask<>(()->{try(InputStream input=process.getInputStream()){byte[] bytes=new byte[8192];for(int n;(n=input.read(bytes))!=-1;){if(result.size()+n>32*1024*1024)throw new IOException("Build output exceeds 32 MiB");result.write(bytes,0,n);}}return new String(result.toByteArray(),StandardCharsets.UTF_8);});
        Thread thread=new Thread(reader,"lisp-build-output");thread.setDaemon(true);thread.start();
        try{String output=reader.get(60,TimeUnit.SECONDS);if(!process.waitFor(5,TimeUnit.SECONDS))throw new IOException("Build process did not exit");if(process.exitValue()!=0)throw new IOException(output.length()>8000?output.substring(0,8000):output);return output;}
        finally{if(process.isAlive())process.destroyForcibly();reader.cancel(true);}
    }
    private String saveBuildReport(String project,boolean ok,String report){
        try{Path workspace=new File(getFilesDir(),"workspace").toPath();Path target=workspace.resolve("build-cache").resolve(project.isEmpty()?"workspace":"projects/"+project).resolve("last-build.lxd");Files.createDirectories(target.getParent());Path temp=Files.createTempFile(target.getParent(),"report-",".tmp");try{Files.write(temp,utf(LispServices.form(java.util.Arrays.asList(ok,report))));Files.move(temp,target,StandardCopyOption.REPLACE_EXISTING);}finally{Files.deleteIfExists(temp);}return report;}catch(Exception e){return report+"\nWARN Could not save build report: "+e.getMessage();}
    }
    private String buildFromShell(Path program,String project,String suffix,String entry,String profile)throws Exception {
        try{return saveBuildReport(project,true,buildFromShellCore(program,project,suffix,entry,profile));}
        catch(Exception e){String report=saveBuildReport(project,false,"FAIL APK EXPORT: "+e.getMessage());throw new IOException(report,e);}
    }
    private String buildFromShellCore(Path program,String project,String suffix,String entry,String profile)throws Exception {
        if(!sharedStorageGranted())throw new IOException("Grant Android All Files Access before exporting to Downloads");
        String pkg="org.nativelisp."+suffix;if(pkg.equals(getPackageName()))throw new IOException("Cannot export over the running package");
        Path workspace=new File(getFilesDir(),"workspace").toPath();Path cli=new File(getApplicationInfo().nativeLibraryDir,"libnativelisp_cli.so").toPath();
        String check="";
        if(entry.startsWith("ide/")){Path candidate=ProjectTools.ide(workspace.toFile()).resolve(entry.substring(4));check=cliOutput(cli,workspace,"ide-check",workspace.toString(),candidate.toString());}
        String raw=cliOutput(cli,workspace,"ide-export-plan",workspace.toString(),program.toString(),project,entry,profile,suffix);
        JSONArray plan=new JSONArray(raw);if(!plan.getBoolean(0))throw new IOException(plan.getString(1));JSONArray action=plan.getJSONArray(2);
        if(action.getString(0).equals("save-native-build-inputs"))
            throw new IOException("Native APK inputs validated; the shell does not yet have a native packaging route. No APK was built.");
        if(!action.getString(0).equals("export-apk")||!action.getString(1).equals(suffix))throw new IOException("Invalid Lisp export plan");
        JSONArray files=action.getJSONArray(3);java.util.Map<String,byte[]> contents=new java.util.LinkedHashMap<>();for(int i=0;i<files.length();i++){JSONArray item=files.getJSONArray(i);contents.put(item.getString(0),utf(item.getString(1)));}
        File downloads=android.os.Environment.getExternalStoragePublicDirectory(android.os.Environment.DIRECTORY_DOWNLOADS);
        Path output=Files.createTempFile(downloads.toPath(),"native-lisp-"+suffix+"-",".apk");boolean success=false;
        try{KeyStore.PrivateKeyEntry key=exportKey();ApkPackager.export(new File(getApplicationInfo().sourceDir),output.toFile(),getPackageName(),pkg,utf(action.getString(2)),contents,key.getPrivateKey(),key.getCertificate());
            success=true;return check+"PHASE Resolve Lisp export plan\n"+plan.getString(1)+"\nPHASE Android package and signature\nPASS APK written: "+output+" ("+Files.size(output)+" bytes)\nPROGRESS 1/1\nPASS APK EXPORT";
        }finally{if(!success)Files.deleteIfExists(output);}
    }
    private void exportApk(JSONArray action)throws JSONException {
        String op=action.getString(0);if(op.equals("share-prompt")){Intent share=new Intent(Intent.ACTION_SEND);share.setType("text/plain");share.putExtra(Intent.EXTRA_TEXT,action.getString(1));startActivity(Intent.createChooser(share,"Share code for assistance"));return;}if(!op.equals("export-apk"))throw new JSONException("Unknown platform action");
        String suffix=action.getString(1),source=action.getString(2),pkg="org.nativelisp."+suffix;
        if(pkg.equals(getPackageName())){request("build-result","Cannot export over the running package. Choose a different suffix.");return;}
        JSONArray files=action.getJSONArray(3);java.util.Map<String,byte[]> workspace=new java.util.LinkedHashMap<>();for(int i=0;i<files.length();i++){JSONArray item=files.getJSONArray(i);workspace.put(item.getString(0),utf(item.getString(1)));}
        busy=true;if(editor!=null)editor.setEnabled(false);
        worker.execute(()->{try{
            KeyStore.PrivateKeyEntry key=exportKey();File dir=new File(getCacheDir(),"exports");if(!dir.exists()&&!dir.mkdirs())throw new IOException("Cannot create export directory");
            File out=new File(dir,pkg+".apk");ApkPackager.export(new File(getApplicationInfo().sourceDir),out,getPackageName(),pkg,utf(source),workspace,key.getPrivateKey(),key.getCertificate());
            runOnUiThread(()->{if(isDestroyed())return;idle();pendingApk=out;pendingPackage=pkg;if(editor!=null)editor.setEnabled(true);Intent save=new Intent(Intent.ACTION_CREATE_DOCUMENT);save.addCategory(Intent.CATEGORY_OPENABLE);save.setType("application/vnd.android.package-archive");save.putExtra(Intent.EXTRA_TITLE,suffix+".apk");startActivityForResult(save,EXPORT_DOCUMENT);});
        }catch(Exception ex){runOnUiThread(()->{if(isDestroyed())return;idle();if(editor!=null)editor.setEnabled(true);request("build-result","APK export failed: "+ex);});}});
    }
    private String attachmentLabel(){
        java.util.List<String> names=new java.util.ArrayList<>();for(android.net.Uri uri:chatAttachments)names.add(ChatGptConnection.attachmentName(this,uri));return String.join(" • ",names);
    }
    private void chatAttachmentResult(int resultCode,Intent data){
        if(resultCode!=RESULT_OK||data==null||assistantBusy)return;
        java.util.LinkedHashSet<android.net.Uri> selected=new java.util.LinkedHashSet<>(chatAttachments);
        if(data.getClipData()!=null){for(int i=0;i<data.getClipData().getItemCount();i++){android.net.Uri uri=data.getClipData().getItemAt(i).getUri();if(uri!=null&&"content".equals(uri.getScheme()))selected.add(uri);}}
        else if(data.getData()!=null&&"content".equals(data.getData().getScheme()))selected.add(data.getData());
        if(selected.size()>4){Toast.makeText(this,"Select at most four attachments per message",Toast.LENGTH_LONG).show();return;}
        chatAttachments.clear();chatAttachments.addAll(selected);chatResult("chat-attachment-result",attachmentLabel());
    }
    @Override protected void onActivityResult(int requestCode,int resultCode,Intent data){
        super.onActivityResult(requestCode,resultCode,data);
        if(studioUpgrade!=null&&studioUpgrade.result(requestCode,resultCode,data))return;
        if(standaloneExporter!=null&&standaloneExporter.result(requestCode,resultCode,data))return;
        if(requestCode==DICTATE_CODE){dictatedSpeechResult(resultCode,data);return;}
        if(devices!=null&&devices.activityResult(requestCode,resultCode,data))return;
        if(requestCode==CHAT_ATTACH_DOCUMENT){chatAttachmentResult(resultCode,data);return;}
        if(requestCode==ChatGptConnection.ARCHIVE_EXPORT_REQUEST){if(chat!=null)chat.archiveExportResult(resultCode,data);return;}
        if(requestCode==SHARED_STORAGE_SETTINGS){reportSharedStorage();return;}
        if(requestCode==IMPORT_SOURCE||requestCode==SAVE_SOURCE){sourceDocumentResult(requestCode,resultCode,data);return;}
        if(requestCode!=EXPORT_DOCUMENT)return;
        File apk=pendingApk;String pkg=pendingPackage;pendingApk=null;pendingPackage=null;
        if(apk==null){request("build-result","Export session lost; rebuild the APK.");return;}
        if(resultCode!=RESULT_OK||data==null||data.getData()==null){apk.delete();request("build-result","APK save cancelled.");return;}
        busy=true;if(editor!=null)editor.setEnabled(false);
        final android.net.Uri uri=data.getData();worker.execute(()->{String report;try(InputStream in=new FileInputStream(apk);OutputStream out=getContentResolver().openOutputStream(uri,"wt")){
            if(out==null)throw new IOException("Cannot open destination");byte[] bytes=new byte[8192];int n;while((n=in.read(bytes))!=-1)out.write(bytes,0,n);report="APK saved: "+pkg+" ("+apk.length()+" bytes). Open it using Android Files to install.";
        }catch(Exception e){report="APK save failed: "+e;}finally{apk.delete();}final String result=report;runOnUiThread(()->{if(isDestroyed())return;idle();if(editor!=null)editor.setEnabled(true);request("build-result",result);});});
    }
    private int dp(float x){return Math.round(x*getResources().getDisplayMetrics().density);}
    private byte[] utf(String s){return s.getBytes(StandardCharsets.UTF_8);}
    private byte[] requestStructuralEdit(String source,String coordinates)throws IOException {
        return requestNativeStudio("structural-edit",coordinates,source);
    }
    private byte[] requestNativeStudio(String event,String argument,String buffer) throws IOException {
        File workspace=new File(getFilesDir(),"workspace");
        if(event.equals("init")&&requiresNativeStartup()){
            Files.createDirectories(workspace.toPath());
            refactorWorkspaceGate.lock();
            try{
                refactorFiles=new RefactorFileTransaction(workspace.toPath(),getNoBackupFilesDir().toPath(),refactorWorkspaceGate);
                refactorFiles.recover();
                localHistory=new LocalHistoryStore(getNoBackupFilesDir().toPath(),refactorWorkspaceGate);
                try{for(LocalHistoryStore.Draft draft:localHistory.drafts())recoveredDraftPaths.add(draft.path);}
                catch(IOException failure){android.util.Log.w("LAXIS","Local history drafts need review");}
            }finally{refactorWorkspaceGate.unlock();}
        }
        if(event.equals("init")&&linkedSession[0]==0)
            return nativeStartLinked(utf(workspace.getAbsolutePath()),utf(argument),utf(buffer),linkedSession);
        return nativeRequestLinked(linkedSession[0],utf(event),utf(argument),utf(buffer));
    }
    private LocalHistoryStore localHistory;
    private Runnable pendingDraftWrite;
    private final java.util.Set<String> recoveredDraftPaths=new java.util.HashSet<>();
    private boolean draftProblemReported;

    private java.nio.file.Path historyWorkspace(){return new File(getFilesDir(),"workspace").toPath();}
    private boolean historyPath(String p){
        return p.endsWith(".lxs")||p.endsWith(".lxd")||p.endsWith(".lxp")||p.endsWith(".lxw")||p.endsWith(".lisp");
    }

    private void queueDraft(CodeEditor edit){
        if(localHistory==null||editor!=edit||!historyPath(activeFile))return;
        if(pendingDraftWrite!=null)eventHandler.removeCallbacks(pendingDraftWrite);
        final String path=activeFile;
        pendingDraftWrite=()->{
            pendingDraftWrite=null;
            if(editor!=edit||!path.equals(activeFile))return;
            final String content=edit.getText().toString(),base=edit.annotationSource;
            worker.execute(()->{
                refactorWorkspaceGate.lock();
                try{
                    String saved=localHistory.readWorkspaceText(historyWorkspace(),path);
                    if(content.equals(saved)){
                        localHistory.clearDraft(path,saved);
                    }else if(!recoveredDraftPaths.contains(path)){
                        localHistory.saveDraft(path,base,content);
                    }else{
                        runOnUiThread(()->{
                            if(!draftProblemReported){draftProblemReported=true;
                                refactorNotice("This file has a recovery draft. Review it in File → Recover drafts before replacing its snapshot.");}
                        });
                    }
                }catch(IOException|RuntimeException failure){
                    runOnUiThread(()->{
                        if(!draftProblemReported){draftProblemReported=true;refactorNotice("Recovery snapshot not saved: "+refactorFailure(failure));}
                    });
                }finally{refactorWorkspaceGate.unlock();}
            });
        };
        eventHandler.postDelayed(pendingDraftWrite,350);
    }

    private void flushDraft(){
        Runnable pending=pendingDraftWrite;
        if(pending!=null){eventHandler.removeCallbacks(pending);pending.run();}
    }

    private byte[] requestWithHistory(String event,String argument,String buffer,String path) throws IOException {
        if(localHistory==null||!historyPath(path))return requestNativeStudio(event,argument,buffer);
        refactorWorkspaceGate.lock();
        try{
            String before=null;
            try{before=localHistory.readWorkspaceText(historyWorkspace(),path);}catch(IOException ignored){}
            byte[] result=requestNativeStudio(event,argument,buffer);
            try{
                String after=localHistory.readWorkspaceText(historyWorkspace(),path);
                if(after!=null&&!after.equals(before)){
                    if(before!=null)localHistory.capture(path,before);
                    localHistory.capture(path,after);
                }
                if(after!=null&&localHistory.clearDraft(path,after))recoveredDraftPaths.remove(path);
            }catch(IOException|RuntimeException failure){
                android.util.Log.w("LAXIS","Unable to record a local edit checkpoint");
            }
            return result;
        }finally{refactorWorkspaceGate.unlock();}
    }

    private String historyTime(long epoch){
        return android.text.format.DateFormat.getDateFormat(this).format(new java.util.Date(epoch))+" "+
            android.text.format.DateFormat.getTimeFormat(this).format(new java.util.Date(epoch));
    }

    private boolean historyCurrent(EditText edit,String path,String text){
        return !isDestroyed()&&editor==edit&&edit!=null&&edit.isEnabled()&&
            activeFile.equals(path)&&text.contentEquals(edit.getText());
    }

    private void showLocalHistory(){
        if(editor==null||localHistory==null||!historyPath(activeFile)){refactorNotice("Open a workspace source to see its local history.");return;}
        EditText edit=editor;
        String path=activeFile, before=edit.getText().toString();
        worker.execute(()->{
            refactorWorkspaceGate.lock();
            try{
                java.util.List<LocalHistoryStore.Revision> entries=localHistory.revisions(path);
                String saved=localHistory.readWorkspaceText(historyWorkspace(),path);
                runOnUiThread(()->{
                    if(!historyCurrent(edit,path,before))return;
                    if(entries.isEmpty()){refactorNotice("No saved revisions for this file yet.");return;}
                    String[] labels=new String[entries.size()];
                    for(int i=0;i<labels.length;i++)labels[i]=historyTime(entries.get(i).timestamp);
                    new AlertDialog.Builder(this).setTitle("Local History").setItems(labels,(d,which)->{
                        String after=entries.get(which).text;
                        if(after.equals(before)){refactorNotice("This revision matches the editor.");return;}
                        previewHistoryBuffer(edit,path,before,saved,after,null,"Compare local revision","");
                    }).setNegativeButton("Close",null).show();
                });
            }catch(Exception failure){runOnUiThread(()->refactorNotice(refactorFailure(failure)));}
            finally{refactorWorkspaceGate.unlock();}
        });
    }

    private LocalHistoryStore.Draft pendingDraftReview;
    private void showRecoveryDrafts(){
        if(localHistory==null)return;
        worker.execute(()->{
            refactorWorkspaceGate.lock();
            try{
                java.util.List<LocalHistoryStore.Draft> entries=localHistory.drafts();
                runOnUiThread(()->{
                    if(isDestroyed())return;
                    if(entries.isEmpty()){refactorNotice("No recovery drafts.");return;}
                    String[] labels=new String[entries.size()];
                    for(int i=0;i<labels.length;i++)labels[i]=entries.get(i).path+"\n"+historyTime(entries.get(i).timestamp);
                    new AlertDialog.Builder(this).setTitle("Recover drafts").setItems(labels,(d,which)->
                        recoveryDraftActions(entries.get(which))).setNegativeButton("Close",null).show();
                });
            }catch(Exception failure){runOnUiThread(()->refactorNotice(refactorFailure(failure)));}
            finally{refactorWorkspaceGate.unlock();}
        });
    }

    private void recoveryDraftActions(LocalHistoryStore.Draft draft){
        new AlertDialog.Builder(this).setTitle(draft.path)
            .setItems(new String[]{"Compare and restore…","Copy draft text","Discard draft…"},(d,which)->{
                if(which==1){
                    ClipboardManager clipboard=(ClipboardManager)getSystemService(CLIPBOARD_SERVICE);
                    if(clipboard==null){refactorNotice("Android clipboard unavailable.");return;}
                    ClipData content=ClipData.newPlainText("LAXIS recovery draft",draft.text);
                    if(android.os.Build.VERSION.SDK_INT>=33){
                        android.os.PersistableBundle extras=new android.os.PersistableBundle();
                        extras.putBoolean(android.content.ClipDescription.EXTRA_IS_SENSITIVE,true);
                        content.getDescription().setExtras(extras);
                    }
                    clipboard.setPrimaryClip(content);
                    refactorNotice("Draft text copied.");return;
                }
                if(which==2){
                    new AlertDialog.Builder(this).setTitle("Discard recovery draft?")
                        .setMessage("This removes only the saved recovery snapshot, not the workspace file.")
                        .setNegativeButton("Cancel",null).setPositiveButton("Discard",(dd,w)->worker.execute(()->{
                            refactorWorkspaceGate.lock();
                            try{
                                if(!localHistory.clearDraft(draft))throw new IOException("This draft changed. Reopen Recover drafts.");
                                recoveredDraftPaths.remove(draft.path);
                                runOnUiThread(()->refactorNotice("Recovery draft discarded."));
                            }catch(Exception failure){runOnUiThread(()->refactorNotice(refactorFailure(failure)));}
                            finally{refactorWorkspaceGate.unlock();}
                        })).show();
                    return;
                }
                if(draft.path.equals(activeFile)){reviewRecoveredDraft(draft);return;}
                String[] parts=activeFile.split("/",3);
                String owner=parts.length==3&&parts[0].equals("projects")?"projects/"+parts[1]+"/":"#";
                if(draft.path.startsWith("projects/")&&!draft.path.startsWith(owner)){
                    refactorNotice("Open the draft’s project first, then choose Recover drafts.");return;
                }
                if(busy||gitBusy||assistantBusy){refactorNotice("Wait for the current operation before opening a draft.");return;}
                pendingDraftReview=draft;
                request("open",draft.path);
            }).setNegativeButton("Cancel",null).show();
    }

    private void reviewRecoveredDraft(LocalHistoryStore.Draft draft){
        EditText edit=editor;
        if(edit==null||!activeFile.equals(draft.path)){refactorNotice("Open the draft’s original file before restoring it.");return;}
        String before=edit.getText().toString();
        worker.execute(()->{
            refactorWorkspaceGate.lock();
            try{
                String saved=localHistory.readWorkspaceText(historyWorkspace(),draft.path);
                LocalHistoryStore.Draft current=localHistory.draft(draft.path);
                if(current==null||current.id!=draft.id)throw new IOException("The draft changed. Reopen Recover drafts.");
                String warning=java.util.Objects.equals(saved,draft.diskBase)?"":"The saved file changed since this draft. Review the differences before restoring.\n\n";
                runOnUiThread(()->{
                    if(!historyCurrent(edit,draft.path,before))return;
                    if(draft.text.equals(before)){refactorNotice("The draft already matches this buffer.");return;}
                    previewHistoryBuffer(edit,draft.path,before,saved,draft.text,draft,"Review recovery draft",warning);
                });
            }catch(Exception failure){runOnUiThread(()->refactorNotice(refactorFailure(failure)));}
            finally{refactorWorkspaceGate.unlock();}
        });
    }

    private void previewHistoryBuffer(EditText edit,String path,String before,String saved,String after,
                                      LocalHistoryStore.Draft draft,String title,String warning){
        String diff=warning+EditDiff.between(path,before,after);
        RefactorPreviewDialog.show(this,title,diff,!diff.contains("[diff display truncated; counts include all lines]"),
            ()->historyCurrent(edit,path,before),()->worker.execute(()->{
                refactorWorkspaceGate.lock();
                try{
                    if(!java.util.Objects.equals(saved,localHistory.readWorkspaceText(historyWorkspace(),path)))
                        throw new IOException("The saved file changed. Nothing was restored.");
                    if(draft!=null){
                        LocalHistoryStore.Draft current=localHistory.draft(path);
                        if(current==null||current.id!=draft.id)throw new IOException("The draft changed. Nothing was restored.");
                    }
                    runOnUiThread(()->{
                        if(!historyCurrent(edit,path,before)){refactorNotice("The editor changed. Nothing was restored.");return;}
                        if(draft!=null)worker.execute(()->recoveredDraftPaths.remove(path));
                        edit.beginBatchEdit();
                        try{edit.getText().replace(0,edit.length(),after);}finally{edit.endBatchEdit();}
                        refactorNotice("Restored to the editor. Save to write it to disk.");
                    });
                }catch(Exception failure){runOnUiThread(()->refactorNotice(refactorFailure(failure)));}
                finally{refactorWorkspaceGate.unlock();}
            }));
    }

    private boolean exclusiveProjectChange(){
        return activeStudioInstances.get()==1&&!busy&&!terminalBusy&&!gitBusy&&!assistantBusy&&!shellWatchRunning&&
            terminals==null&&git==null&&observedEvents.isEmpty()&&refactorFiles!=null&&localHistory!=null;
    }

    private void showUndoRefactor(){
        if(!exclusiveProjectChange()){
            refactorNotice("Restart Studio with no terminal, Git or assistant activity before undoing a project refactor.");return;
        }
        EditText edit=editor;
        if(edit==null)return;
        String path=activeFile,source=edit.getText().toString();
        worker.execute(()->{
            refactorWorkspaceGate.lock();
            try{
                if(!source.equals(localHistory.readWorkspaceText(historyWorkspace(),path)))
                    throw new IOException("Save your current file before undoing a project refactor.");
                RefactorFileTransaction.Undo undo=refactorFiles.previewUndo();
                StringBuilder diff=new StringBuilder();
                for(RefactorFileTransaction.UndoEdit change:undo.edits)
                    diff.append(EditDiff.between(change.path,change.before,change.remove?"":change.after)).append('\n');
                String shown=diff.toString();
                runOnUiThread(()->{
                    if(!historyCurrent(edit,path,source))return;
                    RefactorPreviewDialog.show(this,"Undo last project refactor",shown,
                        !shown.contains("[diff display truncated; counts include all lines]"),
                        ()->historyCurrent(edit,path,source)&&exclusiveProjectChange(),
                        ()->applyUndoRefactor(edit,path,source,undo));
                });
            }catch(Exception failure){runOnUiThread(()->refactorNotice(refactorFailure(failure)));}
            finally{refactorWorkspaceGate.unlock();}
        });
    }

    private void applyUndoRefactor(EditText edit,String path,String source,RefactorFileTransaction.Undo undo){
        if(!exclusiveProjectChange()||!historyCurrent(edit,path,source))return;
        busy=true;edit.setEnabled(false);
        worker.execute(()->{
            boolean applied=false;
            refactorWorkspaceGate.lock();
            try{
                if(activeStudioInstances.get()!=1||!source.equals(localHistory.readWorkspaceText(historyWorkspace(),path)))
                    throw new IOException("The workspace changed. Nothing was undone.");
                String removed="",fallback="";
                for(RefactorFileTransaction.UndoEdit change:undo.edits){
                    if(change.remove)removed=change.path;
                    else if(fallback.isEmpty()&&change.path.endsWith(".lxs"))fallback=change.path;
                }
                refactorFiles.undoLast(undo);applied=true;
                for(RefactorFileTransaction.UndoEdit change:undo.edits)try{
                    localHistory.capture(change.path,change.before);
                    if(change.after!=null)localHistory.capture(change.path,change.after);
                }catch(IOException ignored){}
                String focus=path.equals(removed)?fallback:path;
                String refresh="("+JSONObject.quote(focus)+" "+JSONObject.quote(removed)+")";
                byte[] reply=requestNativeStudio("refactor-refresh",refresh,"");
                JSONArray result=new JSONArray(new String(reply,StandardCharsets.UTF_8));
                if(!result.getBoolean(0))throw new IOException(result.getString(1));
                JSONArray model=result.getJSONArray(1);
                if(model.length()==2&&"refactor-refresh-error".equals(model.optString(0)))
                    throw new IOException(model.getString(1));
                runOnUiThread(()->{
                    if(isDestroyed())return;
                    idle();
                    try{render(model,"history-undo");refactorNotice("Last project refactor undone.");}
                    catch(Exception failure){refactorNotice("Undo saved. Reopen the project to refresh the editor.");}
                });
            }catch(Exception|LinkageError failure){
                final boolean finished=applied;
                runOnUiThread(()->{
                    if(isDestroyed())return;
                    idle();if(editor==edit)edit.setEnabled(!finished&&!assistantBusy);
                    refactorNotice(finished?"Undo saved. Restart Studio to refresh the editor.":refactorFailure(failure));
                });
            }finally{refactorWorkspaceGate.unlock();}
        });
    }

    private String readAsset() throws IOException {try(InputStream in=getAssets().open("studio.lxs");ByteArrayOutputStream out=new ByteArrayOutputStream()){byte[] b=new byte[4096];int n;while((n=in.read(b))!=-1)out.write(b,0,n);return new String(out.toByteArray(),StandardCharsets.UTF_8);}}
    private void restoreWorkspace(String assetPath,File directory)throws IOException{
        String[] names=getAssets().list(assetPath);if(names==null||names.length==0)return;
        if(!directory.isDirectory()&&!directory.mkdirs())throw new IOException("Cannot create workspace");
        for(String name:names){if(!name.matches("[A-Za-z0-9_-][A-Za-z0-9_.-]*"))throw new IOException("Invalid bundled filename");String path=assetPath+"/"+name;File target=new File(directory,name);String[] descendants=getAssets().list(path);if(descendants!=null&&descendants.length>0){restoreWorkspace(path,target);continue;}if(!name.endsWith(".lisp")||target.exists())continue;try(InputStream in=getAssets().open(path);OutputStream out=new FileOutputStream(target)){byte[] b=new byte[8192];int n;while((n=in.read(b))!=-1)out.write(b,0,n);}}
    }
    private void createNativeWorkspace(){
        apkIdentity=readApkIdentity();shell=new AutofillSafeShell();shell.setOrientation(LinearLayout.VERTICAL);shell.setFocusableInTouchMode(true);
        if (android.os.Build.VERSION.SDK_INT >= 35 && getApplicationInfo().targetSdkVersion >= 35) {
            installInsetContent();
        } else {
            setContentView(shell);
        }
        palette();
    }
    private void installInsetContent() {
        getWindow().setDecorFitsSystemWindows(false);
        windowFrame = new FrameLayout(this);
        windowFrame.addView(shell, new FrameLayout.LayoutParams(-1, -1));
        windowFrame.setOnApplyWindowInsetsListener((view, insets) -> {
            android.graphics.Insets bars = insets.getInsetsIgnoringVisibility(
                WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
            android.graphics.Insets keyboard = insets.getInsets(WindowInsets.Type.ime());
            int left=Math.max(bars.left,keyboard.left), top=Math.max(bars.top,keyboard.top);
            int right=Math.max(bars.right,keyboard.right), bottom=Math.max(bars.bottom,keyboard.bottom);
            if (view.getPaddingLeft()!=left || view.getPaddingTop()!=top ||
                    view.getPaddingRight()!=right || view.getPaddingBottom()!=bottom) {
                view.setPadding(left,top,right,bottom);
            }
            return insets;
        });
        setContentView(windowFrame);
        windowFrame.post(windowFrame::requestApplyInsets);
    }
    private String readApkIdentity(){
        try{android.content.pm.PackageInfo info=getPackageManager().getPackageInfo(getPackageName(),0);return ApkIdentity.label(info.versionName,android.os.Build.VERSION.SDK_INT>=28?info.getLongVersionCode():info.versionCode);}
        catch(android.content.pm.PackageManager.NameNotFoundException e){return "APK version unavailable";}
    }
    private void showPreviousCrash() {
        CrashJournal journal=((LaxisApplication)getApplication()).crashes();
        long modified=journal.modified();
        android.content.SharedPreferences preferences=getPreferences(MODE_PRIVATE);
        if(modified==0 || modified==preferences.getLong("lastShownJavaException",0))return;
        try {
            String report=journal.read();
            if(report.isEmpty())return;
            new AlertDialog.Builder(this).setTitle("Previous app error")
                .setMessage("A Java error report was saved on this device. It may contain private paths or error details.\n\n"+report)
                .setPositiveButton("Share report",(dialog,which)->{
                    Intent share=new Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT,report);
                    startActivity(Intent.createChooser(share,"Share error report"));
                }).setNegativeButton("Close",null).show();
            preferences.edit().putLong("lastShownJavaException",modified).apply();
        } catch(IOException e) { android.util.Log.e("LAXIS","Cannot read saved exception report",e); }
    }
    @Override public void onCreate(Bundle b){super.onCreate(b);activeStudioInstances.incrementAndGet();devices=new DevicePlatform(this);deviceBridge=new java.lang.ref.WeakReference<>(devices);loadLegacyAppearance();createNativeWorkspace();accessoryEnabled=getPreferences(MODE_PRIVATE).getBoolean("lispKeys",true);shell.getViewTreeObserver().addOnGlobalLayoutListener(this::updateWindow);try{program=readAsset();restoreWorkspace("workspace",new File(getFilesDir(),"workspace"));request("init",initialLayoutDimensions());shell.post(this::showPreviousCrash);}catch(IOException e){((LaxisApplication)getApplication()).recordException("studio startup",Thread.currentThread(),e);Toast.makeText(this,e.toString(),Toast.LENGTH_LONG).show();}}
    private String initialLayoutDimensions(){
        if(!program.contains("(defn adaptive-window "))return "";
        android.content.res.Configuration config=getResources().getConfiguration();
        String dimensions="("+Math.max(1,config.screenWidthDp)+" "+Math.max(1,config.screenHeightDp);
        return dimensions+(program.contains("(def runtime-identity ")?" "+org.json.JSONObject.quote(apkIdentity):"")+")";
    }
    private String installedVersion(){
        try{return getPackageManager().getPackageInfo(getPackageName(),0).versionName;}
        catch(android.content.pm.PackageManager.NameNotFoundException e){return "unknown";}
    }
    private void palette(){delimiterPalette=EditorOptions.delimiterPalette(this,dark);bg=Color.parseColor(dark?"#15181E":"#f5f7fa");panel=Color.parseColor(dark?"#1D222B":"#ffffff");toolbar=Color.parseColor(dark?"#252A33":"#e8edf4");ink=Color.parseColor(dark?"#E1E7EF":"#263347");muted=Color.parseColor(dark?"#94A3B8":"#627189");edge=Color.parseColor(dark?"#343942":"#d5dce5");accent=appearance.accentColor(dark);success=Color.parseColor(dark?"#69C995":"#137448");selected=appearance.selectedColor(dark);if(renderPalette!=null){bg=renderPalette[0];panel=renderPalette[1];toolbar=renderPalette[2];ink=renderPalette[3];muted=renderPalette[4];edge=renderPalette[5];success=renderPalette[6];accent=renderPalette[7];selected=renderPalette[8];}applySystemBarAppearance();}
    private void applySystemBarAppearance() {
        if (windowFrame != null) {
            windowFrame.setBackgroundColor(bg);
            WindowInsetsController controller=getWindow().getInsetsController();
            if (controller!=null) {
                int lightBars=WindowInsetsController.APPEARANCE_LIGHT_STATUS_BARS
                    | WindowInsetsController.APPEARANCE_LIGHT_NAVIGATION_BARS;
                controller.setSystemBarsAppearance(dark?0:lightBars,lightBars);
            }
        } else {
            getWindow().setStatusBarColor(bg);
            getWindow().setNavigationBarColor(bg);
            getWindow().getDecorView().setSystemUiVisibility(
                dark?0:View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR|View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR);
        }
    }
    private GradientDrawable surface(int color){return StyleDrawables.surface(color,edge,AppearanceStyle.Element.WINDOW,appearance,this::dp);}
    private android.graphics.drawable.Drawable controlSurface(int color,AppearanceStyle.Element element,boolean active,AppearanceStyle style){return StyleDrawables.control(color,toolbar,edge,dark,element,active,style,accent,this::dp);}
    private int color(String role){if(role.equals("selected"))return selected;if(role.equals("editor"))return bg;if(role.equals("toolbar")||role.equals("activity-rail")||role.equals("navigation"))return toolbar;return panel;}
    private TextView text(String value,String role,int size){TextView t=new TextView(this);t.setText(value);t.setTextSize(size);t.setTextColor(role.equals("muted")?muted:role.equals("status")?accent:ink);t.setPadding(dp(7),dp(3),dp(7),dp(3));t.setGravity(Gravity.CENTER_VERTICAL);if(role.equals("heading"))t.setTypeface(Typeface.DEFAULT,Typeface.BOLD);return t;}
    private LinearLayout.LayoutParams params(int weight,boolean horizontal){if(weight>0)return horizontal?new LinearLayout.LayoutParams(0,-1,weight):new LinearLayout.LayoutParams(-1,0,weight);return horizontal?new LinearLayout.LayoutParams(dp(-weight),-1):new LinearLayout.LayoutParams(-1,dp(-weight));}
    private void request(String event,String arg){if(busy)return;if(gitBusy&&!chatStreamEvent(event)&&!event.equals("chat-ide-agent-reload")&&!event.equals("git-result")&&!event.equals("window-layout")&&!event.equals("window-panel-resize")){Toast.makeText(this,"Wait for Git to finish.",Toast.LENGTH_SHORT).show();return;}if(assistantBusy&&!event.startsWith("chat-")&&!event.equals("git-result")&&!event.equals("terminal-replace")&&!event.equals("terminal-result")&&!event.equals("storage-result")&&!event.equals("window-layout")&&!event.equals("window-panel-resize")&&!event.equals("memory-status")){Toast.makeText(this,"Wait for the assistant or press Stop before changing the workspace.",Toast.LENGTH_SHORT).show();return;}if(event.equals("show-terminal")||(event.equals("panel")&&arg.equals("Terminal"))||event.equals("terminal-run"))terminalExpanded=true;else if(event.equals("panel"))terminalExpanded=false;if(event.equals("terminal-run")&&!arg.trim().isEmpty()&&!terminalBusy)terminalDraft="";if(event.equals("eval")&&!arg.trim().isEmpty())consoleDraft="";if(arg.equals("$selection")){arg="";if(editor!=null&&editor.getSelectionStart()>=0&&editor.getSelectionEnd()>=0){int start=Math.min(editor.getSelectionStart(),editor.getSelectionEnd()),end=Math.max(editor.getSelectionStart(),editor.getSelectionEnd());arg=editor.getText().subSequence(start,end).toString();}}final String argument=arg, historyFile=activeFile;flushDraft();busy=true;String buffer=editor==null?previousBuffer:editor.getText().toString();if(editor!=null){saveViewport();refocusEditor=editor.hasFocus();editor.setEnabled(false);}final String source=buffer;previousBuffer=source;worker.execute(()->{try{Runtime runtime=Runtime.getRuntime();long characters=(long)program.length()+event.length()+argument.length()+source.length();if(!BridgeMemoryBudget.hasRoom(runtime.maxMemory(),runtime.totalMemory(),runtime.freeMemory(),characters))throw new IOException("Not enough Java heap for this request; close other panels and save your work before retrying");byte[] r=requestWithHistory(event,argument,source,historyFile);JSONArray reply=new JSONArray(new String(r,StandardCharsets.UTF_8));final GraphicsSurface.LinkedFrame linkedFrame=!legacyPreviewProvider&&reply.optBoolean(0)?readLinkedPreview(reply.optJSONArray(1)):null;final long previewToken=linkedFrame==null?0:linkedSession[0];final int[] frame=legacyPreviewProvider?MainActivity.nativeFrame():linkedFrame==null?null:linkedFrame.pixels;final String[] buttons=legacyPreviewProvider?MainActivity.nativeButtons():linkedFrame==null?null:linkedFrame.labels;runOnUiThread(()->{if(isDestroyed())return;idle();try{if(!reply.getBoolean(0)){if(event.equals("open")){pendingSymbolLocation=null;pendingDraftReview=null;}if(editor!=null)editor.setEnabled(true);reloadResult(event,"Tool error: "+reply.getString(1));return;}previewFrame=frame;previewButtons=buttons;previewLinkedFrame=linkedFrame;previewLinkedToken=previewToken;JSONArray model=reply.getJSONArray(1);render(model,event,argument);if(event.equals("open")&&pendingSymbolLocation!=null){EditorRefactorRun.Location location=pendingSymbolLocation;pendingSymbolLocation=null;if(location.path.equals(argument))selectSymbolLocation(location);}if(event.equals("open")&&pendingDraftReview!=null){LocalHistoryStore.Draft draft=pendingDraftReview;pendingDraftReview=null;if(draft.path.equals(argument))reviewRecoveredDraft(draft);}if(event.equals("chat-ide-agent-reload"))reloadResult(event,model.optString(11,"Tool error: IDE did not return a reload result"));else if(model.length()>11)reloadResult(event,model.optString(11,""));JSONArray action=model.optJSONArray(2);if(action!=null&&action.length()>0)platformAction(action);}catch(Exception ex){((LaxisApplication)getApplication()).recordException("render event: "+event,Thread.currentThread(),ex);if(editor!=null)editor.setEnabled(true);reloadResult(event,"Tool error: "+ex);}});}catch(Exception ex){((LaxisApplication)getApplication()).recordException("worker event: "+event,Thread.currentThread(),ex);runOnUiThread(()->{idle();if(editor!=null)editor.setEnabled(true);reloadResult(event,"Tool error: "+ex);});}});}
    private boolean chatStreamEvent(String event){
        switch(event){
            case "chat-delta":case "chat-progress":case "chat-segment":case "chat-answer":case "chat-error":
            case "chat-usage":case "chat-diff":case "chat-restored":case "chat-memory-result":
            case "chat-command-proposal":case "chat-attachment-result":case "chat-status-result":case "chat-models-result":
            case "chat-steer":case "chat-stop":case "chat-prompt":case "chat-steer-accepted":case "chat-steer-rejected":case "chat-retry":return true;
            default:return false;
        }
    }
    private boolean layoutNode(JSONArray node){
        String kind=node.optString(0);return kind.equals("col")||kind.equals("row")||kind.equals("scroll")||kind.equals("hscroll");
    }
    private boolean sameHeader(JSONArray before,JSONArray after){
        if(before.length()!=after.length())return false;
        for(int i=0;i<before.length();i++)if(i!=6&&!java.util.Objects.equals(before.opt(i),after.opt(i)))return false;
        return true;
    }
    private boolean sameLeaf(JSONArray before,JSONArray after){
        return sameHeader(before,after)&&before.optJSONArray(6).toString().equals(after.optJSONArray(6).toString());
    }
    private JSONArray findNode(JSONArray node,String kind)throws JSONException {
        if(node.optString(0).equals(kind))return node;
        if(layoutNode(node)){
            JSONArray children=node.getJSONArray(6);
            for(int i=0;i<children.length();i++){JSONArray found=findNode(children.getJSONArray(i),kind);if(found!=null)return found;}
        }
        return null;
    }
    private boolean hasChatControl(JSONArray node)throws JSONException {
        return findNode(node,"chat-log")!=null||findNode(node,"composer")!=null;
    }
    private boolean sameLayout(JSONArray before,JSONArray after)throws JSONException {
        return layoutNode(before)&&sameHeader(before,after)&&before.getJSONArray(6).length()==after.getJSONArray(6).length();
    }
    private boolean canPatchChatTree(JSONArray before,JSONArray after)throws JSONException {
        View view=renderedViews.get(before);if(view==null)return false;
        String oldKind=before.getString(0),newKind=after.getString(0);
        if(oldKind.equals(newKind)&&(oldKind.equals("chat-log")||oldKind.equals("composer")))return true;
        if(sameLayout(before,after)){
            JSONArray a=before.getJSONArray(6),b=after.getJSONArray(6);
            for(int i=0;i<a.length();i++)if(!canPatchChatTree(a.getJSONArray(i),b.getJSONArray(i)))return false;
            return true;
        }
        if(sameLeaf(before,after))return true;
        return (oldKind.equals("label")||oldKind.equals("button"))&&(newKind.equals("label")||newKind.equals("button"))&&view.getParent() instanceof LinearLayout
            &&!before.optString(2).equals("shell-watch")&&!after.optString(2).equals("shell-watch");
    }
    private void bindUnchangedTree(JSONArray before,JSONArray after,java.util.IdentityHashMap<JSONArray,View> previous)throws JSONException {
        View view=previous.get(before);if(view!=null)renderedViews.put(after,view);
        if(layoutNode(before)){
            JSONArray a=before.getJSONArray(6),b=after.getJSONArray(6);
            for(int i=0;i<a.length();i++)bindUnchangedTree(a.getJSONArray(i),b.getJSONArray(i),previous);
        }
    }
    private void patchChatTree(JSONArray before,JSONArray after,String parentKind,String parentRole,java.util.IdentityHashMap<JSONArray,View> previous)throws JSONException {
        View view=previous.get(before);String kind=after.getString(0);
        if(kind.equals("chat-log")&&before.getString(0).equals(kind)){
            updateChatLog((ChatScrollView)view,after.getJSONArray(6));renderedViews.put(after,view);return;
        }
        if(kind.equals("composer")&&before.getString(0).equals(kind)){
            configureComposer(after.getString(3),after.getString(4),after.getString(5));renderedViews.put(after,view);return;
        }
        if(sameLayout(before,after)){
            renderedViews.put(after,view);JSONArray a=before.getJSONArray(6),b=after.getJSONArray(6);
            for(int i=0;i<a.length();i++)patchChatTree(a.getJSONArray(i),b.getJSONArray(i),kind,after.getString(2),previous);
            return;
        }
        if(sameLeaf(before,after)){bindUnchangedTree(before,after,previous);return;}
        if(kind.equals("label")&&before.getString(0).equals(kind)&&before.getInt(1)==after.getInt(1)&&before.getString(2).equals(after.getString(2))){
            ((TextView)view).setText(after.getString(3));renderedViews.put(after,view);return;
        }
        LinearLayout parent=(LinearLayout)view.getParent();int index=parent.indexOfChild(view);
        LinearLayout.LayoutParams lp=params(after.getInt(1),parent.getOrientation()==LinearLayout.HORIZONTAL);
        if(kind.equals("button")||after.getString(2).equals("subwindow")||kind.equals("console")||kind.equals("editor"))lp.setMargins(dp(appearance.gap),dp(appearance.gap),dp(appearance.gap),dp(appearance.gap));
        View replacement=build(after,parentKind,parentRole);parent.removeViewAt(index);parent.addView(replacement,index,lp);
    }
    private boolean renderChatUpdate(JSONArray model)throws JSONException {
        if(activeChatScroll==null||renderedTree==null)return false;
        JSONArray next=model.getJSONArray(1),log=findNode(next,"chat-log");
        if(log==null)return false;
        assistantBusy=model.optBoolean(4,false);if(model.length()>3)previousBuffer=model.getString(3);
        if(!activeFile.equals(model.optString(5,activeFile)))return false;
        refocusEditor=false;
        if(canPatchChatTree(renderedTree,next)){
            java.util.IdentityHashMap<JSONArray,View> previous=renderedViews;renderedViews=new java.util.IdentityHashMap<>();
            patchChatTree(renderedTree,next,"","",previous);renderedTree=next;
        }else return false;
        if(editor!=null)editor.setEnabled(!assistantBusy);
        return true;
    }
    private void render(JSONArray model,String event)throws JSONException {
        render(model,event,"");
    }
    private void render(JSONArray model,String event,String argument)throws JSONException {if(event.equals("wiki-close"))wikiDisplay=null;if(event.equals("chat-steer"))steeringSubmissionPending=false;if(chatStreamEvent(event)&&renderChatUpdate(model))return;gitHistoryRestoreY=gitHistoryScroll!=null&&(event.equals("git-history-select")||event.equals("git-history-clear"))?gitHistoryScroll.getScrollY():0;gitHistoryScroll=null;
        List<FileExplorerScroll.Anchor> folderAnchors=new ArrayList<>();
        if(event.equals("tree-toggle")){
            for(FileExplorerScroll scroll:fileExplorerScrolls)folderAnchors.add(scroll.capture(argument));
        }
        fileExplorerScrolls.clear();
        renderedViews.clear();renderedTree=model.getJSONArray(1);nextShellWatchProject="";nextShellWatchCommand="";if(activeChatScroll!=null){chatScrollY=activeChatScroll.getScrollY();chatFollow=activeChatScroll.getChildCount()==0||activeChatScroll.getChildAt(0).getHeight()-activeChatScroll.getHeight()-chatScrollY<dp(70);activeChatScroll=null;}dark=model.getBoolean(0);assistantBusy=model.optBoolean(4,false);if(model.length()>3)previousBuffer=model.getString(3);readRenderStyle(model);palette();boolean restoreTerminal=terminalInput!=null&&terminalInput.hasFocus()&&terminalExpanded;boolean restoreEditor=refocusEditor||(editor!=null&&editor.hasFocus());refocusEditor=false;boolean restoreComposer=composerInput!=null&&composerInput.hasFocus();boolean restoreConsole=consoleInput!=null&&consoleInput.hasFocus();activeFile=model.optString(5,activeFile);if(languagePanel!=null)languagePanel.fileChanged(activeFile);adaptiveProtocol=model.length()>=8&&program.contains("(defn adaptive-window ");layoutVariant=model.optString(6,"legacy");String notice=model.optString(7,"Layout ready");if(!notice.equals(layoutNotice)&&!notice.equals("Layout ready"))Toast.makeText(this,notice,Toast.LENGTH_LONG).show();layoutNotice=notice;bottomNavigation=null;lispKeys=null;inlineAcceptButton=null;caretActionsButton=null;caretCandidate=null;keyboardAuxiliary.clear();gitProgressText=null;gitProgressHeadline=null;gitProgressScroll=null;shell.removeAllViews();composerInput=null;composerSend=null;terminalInput=null;consoleInput=null;terminalLog=null;terminalArea=null;terminalParams=null;shell.setBackgroundColor(bg);editor=null;shell.addView(build(model.getJSONArray(1)),new LinearLayout.LayoutParams(-1,-1));
        for(int i=0;i<Math.min(folderAnchors.size(),fileExplorerScrolls.size());i++)
            fileExplorerScrolls.get(i).restoreBeforeDraw(folderAnchors.get(i));
        findTerminalArea();configureShellWatch();if(editor!=null)editor.setEnabled(!assistantBusy);if(restoreTerminal&&terminalInput!=null)terminalInput.requestFocus();else if(restoreEditor&&editor!=null)editor.requestFocus();else if(restoreComposer&&composerInput!=null)composerInput.requestFocus();else if(restoreConsole&&consoleInput!=null)consoleInput.requestFocus();initialized=true;updateKeyboardChrome();if(editor instanceof CodeEditor)updateCaretActions((CodeEditor)editor);shell.post(this::updateWindow);}
    private void applyStudioActionIcon(TextView button,String value,String role){
        String label;
        switch(value){
            case "▶\nRun":label="Run";break;
            case "⌕\nSearch":label="Search";break;
            case "🔧\nTools":label="Tools";break;
            case "⎇\nGit":case "⎇":label="Git";break;
            default:return;
        }
        button.setText(value.equals("⎇")?"":label);
        button.setTextSize(10);
        button.setCompoundDrawablePadding(dp(1));
        button.setCompoundDrawables(null,new StudioActionIcon(label,
            role.equals("run")?success:role.equals("selected")?accent:ink,dp(17)),null,null);
    }
    private void dispatchChoice(String event,String choice){
        switch(choice){
            case "@standalone-new":standalone().newCounter();return;
            case "@standalone-build":requestStandaloneBuild();return;
            case "@source-debugger":openSourceDebugger();return;
            case "@remote-compute":StudioRemoteJobsDialog.show(this);return;
            case "@language-server":showLanguageServer();return;
            case "@history-local":showLocalHistory();return;
            case "@history-drafts":showRecoveryDrafts();return;
            case "@history-refactor":showUndoRefactor();return;
            case "@editor-options":showEditorOptions();return;
            case "@editor-enclosing":structuralEdit("select-enclosing");return;
            case "@editor-compile":request("compile-menu","$selection");return;
            case "project-apk":if(hasStandaloneProject()){requestStandaloneBuild();return;}break;
            default:break;
        }
        request(event,choice);
    }

    private void showGroupedCommands(String title,String event,List<String> labels,List<String> choices){
        ScrollView scroll=new ScrollView(this);
        LinearLayout rows=new LinearLayout(this);
        rows.setOrientation(LinearLayout.VERTICAL);
        rows.setPadding(dp(16),dp(4),dp(16),dp(12));
        scroll.addView(rows,new ScrollView.LayoutParams(-1,-2));
        LinearLayout body=new LinearLayout(this);body.setOrientation(LinearLayout.VERTICAL);
        int height=Math.max(dp(120),Math.min(dp(470),shell.getHeight()-dp(200)));
        body.addView(scroll,new LinearLayout.LayoutParams(-1,height));
        AlertDialog dialog=new AlertDialog.Builder(this).setTitle(title).setView(body)
            .setNegativeButton("Close",null).create();

        CodeEditor edit=editor instanceof CodeEditor?(CodeEditor)editor:null;
        final boolean sourceEditor=edit!=null&&edit.isEnabled()&&activeFile.endsWith(".lxs");
        final String path=sourceEditor?activeFile:"", source=sourceEditor?edit.getText().toString():"";
        final int first=sourceEditor?Math.min(edit.getSelectionStart(),edit.getSelectionEnd()):-1;
        final int after=sourceEditor?Math.max(edit.getSelectionStart(),edit.getSelectionEnd()):-1;
        final boolean selected=first>=0&&after>first&&after<=source.length();
        TextView rename=null;
        for(int i=0;i<choices.size();i++){
            final String choice=choices.get(i), caption=labels.get(i);
            boolean section=choice.equals("@section"),symbol=choice.equals("@editor-rename");
            boolean extract=choice.equals("@editor-extract"),all=choice.equals("@editor-refactor-menu");
            TextView row=text(caption,section?"status":"panel",section?11:14);
            row.setGravity(Gravity.CENTER_VERTICAL|Gravity.START);
            row.setMinHeight(dp(section?34:48));
            if(section){if(android.os.Build.VERSION.SDK_INT>=28)row.setAccessibilityHeading(true);}
            else if(symbol){
                rename=row;
                unavailable(row,caption,sourceEditor?"Place the caret on a symbol":"Open a LAXIS source file");
            }else if((extract&&!selected)||(all&&!sourceEditor)||(choice.equals("@editor-enclosing")&&!sourceEditor)){
                unavailable(row,caption,sourceEditor?"Select an expression first":"Open a LAXIS source file");
            }else{
                row.setFocusable(true);
                row.setOnClickListener(v->{
                    dialog.dismiss();
                    if(extract)promptRefactor(EditorRefactorActions.Kind.FUNCTION,edit,path,source,first,after);
                    else if(all)showGroupedRefactors(edit,path,source,first,after);
                    else dispatchChoice(event,choice);
                });
            }
            rows.addView(row,new LinearLayout.LayoutParams(-1,-2));
        }
        dialog.show();
        final TextView symbolRow=rename;
        if(symbolRow!=null&&sourceEditor&&first>=0&&after<=source.length()){
            final String caption=symbolRow.getText().toString().split("\n",2)[0];
            worker.execute(()->{
                try{
                    EditorStructuralEdit target=EditorStructuralEdit.plan(source,first,after,"identify-action-target",StudioActivity.this::requestStructuralEdit);
                    String token=source.substring(target.start,target.end).trim();
                    if(!actionableCaret(target)||token.startsWith("(")||token.startsWith("["))return;
                    runOnUiThread(()->{
                        if(!dialog.isShowing()||!refactorSourceCurrent(edit,path,source))return;
                        symbolRow.setText(caption);symbolRow.setAlpha(1f);symbolRow.setEnabled(true);
                        symbolRow.setFocusable(true);
                        symbolRow.setOnClickListener(view->{
                            dialog.dismiss();
                            promptRefactor(EditorRefactorActions.Kind.RENAME,edit,path,source,target.start,target.end);
                        });
                    });
                }catch(Exception|LinkageError ignored){/* Keep the explanatory disabled action. */}
            });
        }
    }

    private void unavailable(TextView row,String label,String reason){
        row.setText(label+"\n"+reason);
        row.setEnabled(false);
        row.setAlpha(.60f);
    }

    private void showGroupedRefactors(CodeEditor edit,String path,String source,int first,int after){
        if(!refactorSourceCurrent(edit,path,source))return;
        if(first<0||after<=first||after>source.length()){
            refactorNotice("Select a symbol or expression to see the available refactors.");return;
        }
        EditorRefactorActions.Kind[] actions=EditorRefactorActions.Kind.values();
        String[] names=new String[actions.length];
        for(int i=0;i<actions.length;i++)names[i]=actions[i].label;
        new AlertDialog.Builder(this).setTitle("Refactor selection")
            .setItems(names,(dialog,which)->promptRefactor(actions[which],edit,path,source,first,after))
            .setNegativeButton("Close",null).show();
    }

    private String accessibleButton(String value,String event,String arg){
        switch(event){case "chat-attach":return "Attach images or files";case "chat-attachments-clear":return "Clear attached files";case "adaptive-files":return "Files";case "adaptive-editor":return "Editor";case "adaptive-tools":return "Tools";case "adaptive-search":return "Search";case "adaptive-close-sidebar":return "Close sidebar";case "adaptive-close-tool":return "Close tool panel";case "adaptive-unpin-chat":return "Close ChatGPT panel";case "file-menu":if(value.equals("☰"))return "Project and files";break;case "run-mode":if(value.equals("▶")||value.equals("▶\nRun"))return "Run";break;case "more-menu":return "More commands";case "panel":return arg.equals("ChatGPT")&&value.endsWith("\nLLM")?"LLM":arg;default:break;}return value;
    }
    private void addDivider(LinearLayout parent,View dock,LinearLayout.LayoutParams params,String key,boolean horizontal,boolean trailing,int declaredSize){
        String pref=layoutVariant+":"+key+":"+horizontal;
        View handle=new View(this);handle.setBackgroundColor(edge);handle.setContentDescription("Resize "+key);handle.setFocusable(true);
        parent.addView(handle,horizontal?new LinearLayout.LayoutParams(dp(6),-1):new LinearLayout.LayoutParams(-1,dp(6)));
        keyboardAuxiliary.add(handle);
        Runnable restore=()->{
            int available=horizontal?parent.getWidth():parent.getHeight();if(available<=0)return;
            int other=otherDockSize(parent,dock,horizontal);int max=dpFromPx(available-other)-(horizontal?300:180);
            int stored=getPreferences(MODE_PRIVATE).getInt(pref,-1);
            if(stored>0&&max>=120){int target=dp(Math.min(stored,max));params.weight=0;if(horizontal)params.width=target;else params.height=target;dock.setLayoutParams(params);}
        };if(!lispAppearance)parent.post(restore);
        handle.setOnTouchListener(new View.OnTouchListener(){float origin;int initial;
            public boolean onTouch(View v,MotionEvent event){int action=event.getActionMasked();float at=horizontal?event.getRawX():event.getRawY();
                if(action==MotionEvent.ACTION_DOWN){origin=at;initial=horizontal?dock.getWidth():dock.getHeight();parent.requestDisallowInterceptTouchEvent(true);return true;}
                if(action==MotionEvent.ACTION_MOVE){int available=horizontal?parent.getWidth():parent.getHeight();int max=dpFromPx(available-otherDockSize(parent,dock,horizontal))-(horizontal?300:180);if(max<120)return true;int target=dp(Math.max(120,Math.min(max,dpFromPx(initial+Math.round((at-origin)*(trailing?1:-1))))));params.weight=0;if(horizontal)params.width=target;else params.height=target;dock.setLayoutParams(params);return true;}
                if(action==MotionEvent.ACTION_UP||action==MotionEvent.ACTION_CANCEL){parent.requestDisallowInterceptTouchEvent(false);v.performClick();if(action==MotionEvent.ACTION_UP){int size=dpFromPx(horizontal?dock.getWidth():dock.getHeight());if(lispAppearance)request("window-panel-resize","("+layoutVariant+" "+org.json.JSONObject.quote(key)+" "+declaredSize+" "+size+")");else getPreferences(MODE_PRIVATE).edit().putInt(pref,size).apply();}return true;}return false;
            }});
        handle.setOnClickListener(v->{});
    }
    private int declaredDockSize(JSONArray node){try{return Integer.parseInt(node.optString(5,""));}catch(NumberFormatException ignored){return node.optInt(1,1);}}
    private int otherDockSize(LinearLayout parent,View dock,boolean horizontal){
        int sum=0;for(int i=0;i<parent.getChildCount();i++){View v=parent.getChildAt(i);if(v==dock||v.getVisibility()==View.GONE||!(v.getLayoutParams() instanceof LinearLayout.LayoutParams))continue;LinearLayout.LayoutParams p=(LinearLayout.LayoutParams)v.getLayoutParams();if(p.weight==0)sum+=horizontal?v.getWidth():v.getHeight();}return sum;
    }
    private static boolean isStudioSettings(JSONArray children){
        boolean heading=false,appearance=false,device=false;
        for(int i=0;i<children.length();i++){
            JSONArray row=children.optJSONArray(i);if(row==null)continue;
            heading|="label".equals(row.optString(0))&&"SETTINGS".equals(row.optString(3));
            appearance|="layout-style-menu".equals(row.optString(4));
            device|="device-menu".equals(row.optString(4));
        }
        return heading&&appearance&&device;
    }
    private View build(JSONArray n)throws JSONException {return build(n,"","");}
    private View build(JSONArray n,String parentKind,String parentRole)throws JSONException {
        View view=buildNode(n,parentKind,parentRole);renderedViews.put(n,view);return view;
    }
    private View buildNode(JSONArray n,String parentKind,String parentRole)throws JSONException {
        String kind=n.getString(0),role=n.getString(2),value=n.getString(3),event=n.getString(4),arg=n.getString(5);JSONArray children=n.getJSONArray(6);
        if(kind.equals("lisp-keys"))return keyboardKeys();
        if(kind.equals("col")||kind.equals("row")||kind.equals("scroll")||kind.equals("hscroll")){
            boolean horizontal=kind.equals("row")||kind.equals("hscroll");LinearLayout box=new LinearLayout(this);box.setOrientation(horizontal?0:1);box.setBackgroundColor(role.equals("panel")?bg:color(role));
            if(role.equals("subwindow")){box.setBackground(surface(panel));box.setClipToOutline(true);box.setPadding(dp(appearance.gap),dp(appearance.gap),dp(appearance.gap),dp(appearance.gap));}
            if(role.equals("navigation"))bottomNavigation=box;
            for(int i=0;i<children.length();i++){
                JSONArray c=children.getJSONArray(i);View child=build(c,kind,role);LinearLayout.LayoutParams lp=params(c.getInt(1),horizontal);
                if(c.getString(0).equals("button")||c.getString(2).equals("subwindow")||c.getString(0).equals("console")||c.getString(0).equals("editor"))lp.setMargins(dp(appearance.gap),dp(appearance.gap),dp(appearance.gap),dp(appearance.gap));
                boolean dock=c.getString(2).equals("subwindow")&&(layoutVariant.equals("wide")||layoutVariant.equals("expanded"));
                if(dock){String key=c.getString(3);int declaredSize=declaredDockSize(c);if(horizontal&&i>0&&!key.equals("sidebar"))addDivider(box,child,lp,key,true,false,declaredSize);else if(!horizontal&&i>0)addDivider(box,child,lp,key,false,false,declaredSize);}
                if(!horizontal&&gitProgressText==null&&gitToolbarContainer(c)){
                    box.addView(gitProgressStrip(gitHistoryScroll!=null),new LinearLayout.LayoutParams(-1,dp(76)));
                    updateGitProgressVisibility();
                }
                box.addView(child,lp);
                if(dock&&horizontal&&c.getString(3).equals("sidebar"))addDivider(box,child,lp,"sidebar",true,true,declaredDockSize(c));
                if(dock)keyboardAuxiliary.add(child);
            }
            if(!horizontal&&isStudioSettings(children)&&requiresNativeStartup()){
                TextView updates=text("Studio updates…","panel",12);updates.setGravity(Gravity.CENTER);
                updates.setBackground(controlSurface(toolbar,AppearanceStyle.Element.BUTTON,false,appearance));
                updates.setFocusable(true);updates.setOnClickListener(v->openStudioUpgrade());
                LinearLayout.LayoutParams updateParams=new LinearLayout.LayoutParams(-1,dp(48));
                updateParams.setMargins(dp(appearance.gap),dp(appearance.gap),dp(appearance.gap),dp(appearance.gap));
                box.addView(updates,Math.min(1,box.getChildCount()),updateParams);
            }
            if(role.equals("paired-code"))synchronizeCodeScrolls(box);
            if(kind.equals("scroll")){
                Map<String,View> folders=new java.util.HashMap<>();
                for(int i=0;i<children.length();i++){
                    JSONArray item=children.getJSONArray(i);
                    if("tree-toggle".equals(item.getString(4)))
                        folders.put(item.getString(5),renderedViews.get(item));
                }
                ScrollView scroll;
                if(folders.isEmpty())scroll=new ScrollView(this);
                else{
                    FileExplorerScroll explorer=new FileExplorerScroll(this,folders);
                    fileExplorerScrolls.add(explorer);
                    scroll=explorer;
                }
                scroll.setFillViewport(false);
                scroll.addView(box,new ScrollView.LayoutParams(-1,-2));
                if(role.equals("git-history-list")){
                    gitHistoryScroll=scroll;
                    int restore=gitHistoryRestoreY;
                    if(restore>0)scroll.post(()->scroll.scrollTo(0,restore));
                }
                return scroll;
            }
            if(kind.equals("hscroll")){HorizontalScrollView s=new HorizontalScrollView(this);s.setHorizontalScrollBarEnabled(false);s.addView(box,new HorizontalScrollView.LayoutParams(-2,-1));return s;}return box;
        }
        if(kind.equals("label")&&role.equals("shell-watch")){nextShellWatchProject=event;nextShellWatchCommand=arg;return text(value,"muted",11);}
        if(kind.equals("label")){TextView label=text(value,role,12);label.setMaxLines(2);if(role.equals("history-subject")){label.setGravity(Gravity.START|Gravity.CENTER_VERTICAL);label.setTextSize(14);}label.setEllipsize(TextUtils.TruncateAt.END);return label;}
        if(kind.equals("button")){if(event.equals("choose-test")&&requiresNativeStartup())value="Test Explorer…";TextView b=text(value,role,12);b.setGravity(Gravity.CENTER);b.setBackground(controlSurface(role.equals("panel")&&!parentRole.equals("toolbar")?toolbar:color(role),n.optString(7,"").equals("tab")?AppearanceStyle.Element.TAB:AppearanceStyle.control(parentKind,parentRole,event),role.equals("selected"),appearance));if(role.equals("run"))b.setTextColor(success);if(role.equals("selected"))b.setTextColor(accent);if(role.equals("history-link")){
            b.setBackground(null);b.setTextColor(accent);b.setTypeface(Typeface.MONOSPACE);
            b.setPaintFlags(b.getPaintFlags()|android.graphics.Paint.UNDERLINE_TEXT_FLAG);
        }
        if(role.equals("disabled")||role.equals("history-picked")){
            if(role.equals("history-picked")){b.setBackground(controlSurface(selected,AppearanceStyle.Element.BUTTON,true,appearance));b.setTextColor(accent);}
            else b.setAlpha(.5f);
            b.setEnabled(false);b.setClickable(false);b.setFocusable(false);return b;
        }
        if(value.length()<=3)b.setTextSize(19);applyStudioActionIcon(b,value,role);b.setMaxLines(2);b.setEllipsize(TextUtils.TruncateAt.END);b.setTooltipText(value);b.setClickable(true);b.setFocusable(true);b.setContentDescription(accessibleButton(value,event,arg));b.setTooltipText(accessibleButton(value,event,arg));b.setOnClickListener(v->{if(event.equals("debug-start")&&requiresNativeStartup())openSourceDebugger();
            else if(event.equals("build")&&hasStandaloneProject())requestStandaloneBuild();
            else if(event.equals("git-history-copy")&&role.equals("history-link")){
                if(!arg.matches("(?:[0-9a-f]{40}|[0-9a-f]{64})"))return;
                ClipboardManager clipboard=(ClipboardManager)getSystemService(CLIPBOARD_SERVICE);
                if(clipboard!=null){clipboard.setPrimaryClip(ClipData.newPlainText("Git commit SHA",arg));
                    if(android.os.Build.VERSION.SDK_INT<33)Toast.makeText(this,"Copied full SHA",Toast.LENGTH_SHORT).show();}
            }else request(event,arg);});return b;}
        if(kind.equals("field")){
            LinearLayout row=new LinearLayout(this);row.setGravity(Gravity.CENTER_VERTICAL);
            EditText f=new EditText(this);f.setSingleLine(true);
            final boolean terminalField=event.equals("terminal-run"), consoleField=event.equals("eval");
            if(terminalField)terminalInput=f;
            if(consoleField)consoleInput=f;
            f.setTextSize(12);f.setTextColor(ink);f.setHintTextColor(muted);f.setHint(value);
            f.setText(terminalField?terminalDraft:consoleField?consoleDraft:arg);
            if(terminalField||consoleField){
                f.setSelection(f.length());
                f.addTextChangedListener(new TextWatcher(){
                    public void beforeTextChanged(CharSequence s,int st,int c,int a){}
                    public void onTextChanged(CharSequence s,int st,int b,int c){
                        if(terminalField)terminalDraft=s.toString();else consoleDraft=s.toString();
                    }
                    public void afterTextChanged(Editable e){}
                });
            }
            f.setPadding(dp(4),0,dp(2),0);f.setImeOptions(EditorInfo.IME_ACTION_DONE);
            row.addView(f,new LinearLayout.LayoutParams(0,-1,1));
            boolean executionField=terminalField||consoleField;
            TextView go=text(executionField?"Enter":"›","selected",executionField?12:18);
            go.setGravity(Gravity.CENTER);go.setBackground(controlSurface(selected,AppearanceStyle.Element.BUTTON,true,appearance));
            go.setContentDescription(value+" submit");
            row.addView(go,new LinearLayout.LayoutParams(dp(executionField?58:28),-1));
            go.setOnClickListener(v->submitField(event,f,executionField));
            f.setOnEditorActionListener((v,a,e)->{submitField(event,f,executionField);return true;});
            return row;
        }
        if(kind.equals("preview")){
            if(previewFrame==null)return text(value,"muted",12);
            GraphicsSurface view=previewLinkedFrame!=null?linkedPreviewSurface(previewLinkedFrame,previewLinkedToken):new GraphicsSurface(this){@Override public boolean onTouchEvent(MotionEvent e){if(!legacyPreviewProvider||!hasFrame()||busy)return false;int a=e.getActionMasked();if(a!=MotionEvent.ACTION_DOWN&&a!=MotionEvent.ACTION_UP&&a!=MotionEvent.ACTION_CANCEL)return true;int x=logicalX(e.getX()),y=logicalY(e.getY());worker.execute(()->MainActivity.nativeTouch(a,x,y,""));if(a==MotionEvent.ACTION_UP)performClick();return true;}@Override public boolean performClick(){super.performClick();return true;}};
            view.update(previewFrame,previewButtons);view.setContentDescription("Lisp program preview");return view;
        }
        if(kind.equals("image")){
            if(!value.matches("[a-z][a-z0-9_]{0,80}"))throw new JSONException("Invalid drawable resource name");
            int resource=getResources().getIdentifier(value,"drawable",getPackageName());
            if(resource==0)throw new JSONException("Drawable resource not found: "+value);
            ImageView image=new ImageView(this);image.setImageResource(resource);image.setScaleType(ImageView.ScaleType.FIT_CENTER);image.setAdjustViewBounds(true);image.setContentDescription(arg);return image;
        }
        if(kind.equals("chat-log"))return chatLog(children);
        if(kind.equals("wiki-article"))return wikiArticle(value,arg,children);
        if(kind.equals("composer"))return chatComposer(value,event,arg);
        if(kind.equals("console")&&role.equals("diff-content"))return scrollableDiff(value,arg);
        if(kind.equals("console")){ScrollView s=new ScrollView(this);TextView t=text(value,"editor",11);t.setTypeface(Typeface.MONOSPACE);if(role.equals("diff"))t.setText(colorDiff(value,false,arg));if(role.equals("build-log")||role.equals("terminal"))t.setText(colorBuildLog(value));t.setTextIsSelectable(true);t.setGravity(Gravity.TOP);s.setBackground(surface(bg));s.setClipToOutline(true);s.addView(t,new ScrollView.LayoutParams(-1,-2));if(role.equals("terminal")){terminalLog=s;s.post(()->s.fullScroll(View.FOCUS_DOWN));}String currentLog=latestCommand(value);int[] progress=buildProgress(currentLog);if((role.equals("build-log")||role.equals("terminal"))&&progress[1]>0){LinearLayout block=new LinearLayout(this);block.setOrientation(1);ProgressBar bar=new ProgressBar(this,null,android.R.attr.progressBarStyleHorizontal);bar.setMax(progress[1]);bar.setProgress(Math.min(progress[0],progress[1]));boolean failed=currentLog.matches("(?s).*\\bFAIL (TASK|BUILD|TESTS|APK EXPORT)\\b.*")||currentLog.matches("(?s).*\\[exit [1-9][0-9]*\\]\\s*$");bar.setProgressTintList(android.content.res.ColorStateList.valueOf(failed?0xffdc2626:0xff16a34a));block.addView(text("Progress: "+progress[0]+" / "+progress[1]+(failed?" — failed":""),"muted",11),new LinearLayout.LayoutParams(-1,-2));block.addView(bar,new LinearLayout.LayoutParams(-1,dp(8)));block.addView(s,new LinearLayout.LayoutParams(-1,0,1));return block;}return s;}
        if(kind.equals("editor")){LinearLayout row=new LinearLayout(this);row.setBackground(surface(bg));row.setClipToOutline(true);TextView gutter=text("1","muted",11);gutter.setTypeface(Typeface.MONOSPACE);gutter.setGravity(Gravity.TOP|Gravity.RIGHT);gutter.setPadding(dp(2),dp(8),dp(3),0);row.addView(gutter,new LinearLayout.LayoutParams(dp(event.isEmpty()||(event.indexOf('\n')<0&&event.endsWith(":P"))?31:52),-1));TextView blame=null;if(!arg.isEmpty()){blame=text("","muted",13);blame.setTypeface(Typeface.MONOSPACE);blame.setGravity(Gravity.TOP|Gravity.START);blame.setPadding(dp(6),dp(8),dp(4),dp(8));blame.setHorizontallyScrolling(true);blame.setIncludeFontPadding(true);}CodeEditor edit=new CodeEditor(gutter,blame,value,event,arg);java.util.LinkedHashSet<String> unique=new java.util.LinkedHashSet<>();for(int i=0;i<children.length();i++)unique.add(children.getString(i));ArrayAdapter<String> options=new ArrayAdapter<>(this,android.R.layout.simple_dropdown_item_1line,new java.util.ArrayList<>(unique));edit.setAdapter(options);edit.setThreshold(2);edit.setTokenizer(new MultiAutoCompleteTextView.Tokenizer(){private boolean boundary(char c){return Character.isWhitespace(c)||c=='('||c==')'||c=='['||c==']'||c=='"'||c=='\'';}public int findTokenStart(CharSequence t,int c){while(c>0&&!boundary(t.charAt(c-1)))c--;return c;}public int findTokenEnd(CharSequence t,int c){while(c<t.length()&&!boundary(t.charAt(c)))c++;return c;}public CharSequence terminateToken(CharSequence t){return t+" ";}});editor=edit;edit.setText(value);edit.refresh();edit.startAnalysis();installRefactorMenu(edit);WorkspaceViewports.Position position=viewports.restore(activeFile,value);if(position!=null){edit.setSelection(position.start,position.end);edit.post(()->edit.scrollTo(position.x,position.y));}edit.setOnFocusChangeListener((v,focused)->{updateKeyboardChrome();if(!focused){queueSelectionRefresh();edit.dismissInline();}else updateInlineHints(edit);});previousBuffer=value;row.addView(edit,new LinearLayout.LayoutParams(0,-1,1));if(blame!=null)row.addView(blame,new LinearLayout.LayoutParams(dp(140),-1));return row;}
        throw new JSONException("Unknown Lisp UI node: "+kind);
    }
    private EditorRefactorRun.Location pendingSymbolLocation;
    private void installRefactorMenu(CodeEditor edit){
        if(!requiresNativeStartup()||!activeFile.endsWith(".lxs"))return;
        if(editorRefactors==null)editorRefactors=new EditorRefactorRun(getAssets(),this::requestNativeStudio);
        edit.setCustomSelectionActionModeCallback(new EditorRefactorActions(edit,
            kind->editor==edit&&edit.isEnabled(),
            (kind,source,start,end)->promptRefactor(kind,edit,activeFile,source,start,end)));
    }
    private boolean refactorSourceCurrent(CodeEditor edit,String path,String source){
        return !isDestroyed()&&editor==edit&&activeFile.equals(path)&&edit.isEnabled()
            &&source.contentEquals(edit.getText());
    }
    private void promptRefactor(EditorRefactorActions.Kind kind,CodeEditor edit,String path,String source,int start,int end){
        if(!refactorSourceCurrent(edit,path,source))return;
        if(kind==EditorRefactorActions.Kind.USAGES||kind==EditorRefactorActions.Kind.DEFINITION||
           kind==EditorRefactorActions.Kind.INLINE||kind==EditorRefactorActions.Kind.MACRO||
           kind==EditorRefactorActions.Kind.DELETE||kind==EditorRefactorActions.Kind.INSPECT||
           kind==EditorRefactorActions.Kind.HIERARCHY||kind==EditorRefactorActions.Kind.IMPLEMENTATIONS){
            runRefactor(kind,edit,path,source,start,end,"","");
            return;
        }
        EditText name=new EditText(this), extra=new EditText(this);
        boolean isClass=kind==EditorRefactorActions.Kind.CLASS, isMove=kind==EditorRefactorActions.Kind.MOVE,
            isSignature=kind==EditorRefactorActions.Kind.SIGNATURE,
            isStructure=kind==EditorRefactorActions.Kind.STRUCTURE;
        name.setSingleLine(!isStructure);
        name.setHint(isMove?"New file name":isClass?"Class name":kind==EditorRefactorActions.Kind.METHOD?"Method name":
            kind==EditorRefactorActions.Kind.RENAME?"New symbol name":isSignature?"Parameter order / names":
            isStructure?"LAXIS form or symbol pattern":"Function name");
        extra.setSingleLine(true);extra.setHint("Operation name");
        int input=android.text.InputType.TYPE_CLASS_TEXT|android.text.InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS;
        name.setInputType(isStructure?input|android.text.InputType.TYPE_TEXT_FLAG_MULTI_LINE:input);
        extra.setInputType(input);
        LinearLayout fields=new LinearLayout(this);
        fields.setOrientation(LinearLayout.VERTICAL);
        fields.setPadding(dp(16),0,dp(16),0);
        if(isSignature||isStructure){
            TextView guidance=new TextView(this);
            guidance.setText(isStructure?"Use _ to match any one expression. Example: (+ _ 0)":
                "List all existing parameters in the new order. Use old=new to rename one. Example: right=rhs, left");
            fields.addView(guidance);
            if(isStructure&&end-start<=1024)name.setText(source.substring(start,end));
        }
        fields.addView(name);
        if(isClass)fields.addView(extra);
        AlertDialog dialog=new AlertDialog.Builder(this).setTitle(kind.label).setView(fields)
            .setNegativeButton("Cancel",null).setPositiveButton(isStructure?"Search":"Preview",(d,which)->{
                String requested=name.getText().toString().trim();
                String chosen=isMove&&requested.endsWith(".lxs")?requested.substring(0,requested.length()-4):requested;
                runRefactor(kind,edit,path,source,start,end,chosen,isClass?extra.getText().toString().trim():"");
            }).create();
        dialog.setOnShowListener(d->{
            name.requestFocus();
            if(dialog.getWindow()!=null)dialog.getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_VISIBLE);
        });
        dialog.show();
    }

    private void runRefactor(EditorRefactorActions.Kind kind,CodeEditor edit,String path,String source,
                             int start,int end,String chosen,String additional){
        worker.execute(()->{
            try{
                EditorRefactorRun.Preview result=editorRefactors.preview(kind,path,source,start,end,chosen,additional);
                runOnUiThread(()->{
                    if(!refactorSourceCurrent(edit,path,source)){refactorNotice("Source changed. Select it again.");return;}
                    if(result.locations!=null){
                        showSymbolLocations(kind,edit,path,source,result);
                        return;
                    }
                    if(kind==EditorRefactorActions.Kind.MACRO){
                        RefactorPreviewDialog.showMacro(this,source.substring(start,end),result.diff);
                        return;
                    }
                    String diff=result.complete?result.diff:result.diff+"\nThe full diff is too large to apply here.";
                    String title=kind==EditorRefactorActions.Kind.MOVE?"Move to "+chosen+".lxs":
                        kind==EditorRefactorActions.Kind.RENAME?"Rename to "+chosen:
                        kind==EditorRefactorActions.Kind.SIGNATURE?"Change signature":
                        kind==EditorRefactorActions.Kind.INLINE?"Inline at this use":
                        kind==EditorRefactorActions.Kind.DELETE?"Safe delete":"Extract "+chosen;
                    RefactorPreviewDialog.show(this,title,diff,result.complete,
                        ()->refactorSourceCurrent(edit,path,source),()->{
                            if(result.move!=null){applyProjectRefactor(edit,path,source,result);return;}
                            worker.execute(()->{
                                try{
                                    boolean lease=editorRefactors.stillCurrent(path,result);
                                    runOnUiThread(()->{
                                        if(!lease||!refactorSourceCurrent(edit,path,source)){
                                            refactorNotice("Source or project changed. Nothing was applied.");return;
                                        }
                                        replaceRefactorBuffer(edit,result.replacement);
                                        refactorNotice("Refactor applied to the open file. Save to write it to disk.");
                                    });
                                }catch(Exception|LinkageError failure){
                                    runOnUiThread(()->refactorNotice(refactorFailure(failure)));
                                }
                            });
                        });
                });
            }catch(Exception|LinkageError failure){runOnUiThread(()->refactorNotice(refactorFailure(failure)));}
        });
    }

    private static void replaceRefactorBuffer(CodeEditor edit,String replacement){
        if(replacement.contentEquals(edit.getText()))return;
        edit.beginBatchEdit();
        try{edit.getText().replace(0,edit.length(),replacement);}
        finally{edit.endBatchEdit();}
    }

    private void showSymbolLocations(EditorRefactorActions.Kind kind,CodeEditor edit,String path,String source,
                                     EditorRefactorRun.Preview result){
        if(result.locations.isEmpty()){
            new AlertDialog.Builder(this).setTitle(kind.label).setMessage(
                result.diff.isEmpty()?"No matching source locations.":result.diff).setPositiveButton("Close",null).show();
            return;
        }
        if(kind==EditorRefactorActions.Kind.DEFINITION&&result.locations.size()==1){
            navigateToSymbol(edit,path,source,result,result.locations.get(0));
            return;
        }
        String[] labels=new String[result.locations.size()];
        for(int i=0;i<labels.length;i++)labels[i]=result.locations.get(i).label;
        TextView header=new TextView(this);
        header.setText(kind.label+(result.diff.isEmpty()?"":"\n"+result.diff));
        header.setTextSize(17);
        header.setPadding(dp(20),dp(16),dp(20),dp(12));
        new AlertDialog.Builder(this).setCustomTitle(header)
            .setItems(labels,(d,which)->navigateToSymbol(edit,path,source,result,result.locations.get(which)))
            .setNegativeButton("Close",null).show();
    }

    private void navigateToSymbol(CodeEditor edit,String path,String source,EditorRefactorRun.Preview result,
                                  EditorRefactorRun.Location target){
        worker.execute(()->{
            try{
                boolean current=editorRefactors.stillCurrent(path,result);
                runOnUiThread(()->{
                    if(!current||!refactorSourceCurrent(edit,path,source)){
                        refactorNotice("Source or project changed. Run the search again.");return;
                    }
                    if(target.path.equals(path)){selectSymbolLocation(target);return;}
                    if(busy||gitBusy||assistantBusy){
                        refactorNotice("Wait for the current workspace operation and try again.");return;
                    }
                    pendingSymbolLocation=target;
                    request("open",target.path);
                });
            }catch(Exception|LinkageError failure){runOnUiThread(()->refactorNotice(refactorFailure(failure)));}
        });
    }

    private void selectSymbolLocation(EditorRefactorRun.Location location){
        EditText edit=editor;
        if(edit==null||!activeFile.equals(location.path)||!location.source.contentEquals(edit.getText())){
            refactorNotice("The destination changed. Run the search again.");return;
        }
        edit.requestFocus();
        edit.setSelection(location.start,location.end);
        edit.post(()->{if(editor==edit)edit.bringPointIntoView(location.start);});
    }
    private void applyProjectRefactor(CodeEditor edit,String path,String source,EditorRefactorRun.Preview result){
        if(!refactorSourceCurrent(edit,path,source))return;
        if(activeStudioInstances.get()!=1||busy||terminalBusy||gitBusy||assistantBusy||shellWatchRunning||terminals!=null||
            git!=null||!observedEvents.isEmpty()||refactorFiles==null){
            refactorNotice("Restart Studio with no terminal, Git or assistant activity before changing project files.");
            return;
        }
        busy=true;
        edit.setEnabled(false);
        worker.execute(()->{
            try{
                refactorWorkspaceGate.lock();
                try{
                    if(activeStudioInstances.get()!=1||!editorRefactors.stillCurrent(path,result))
                        throw new IOException("Source, project, or workspace session changed. Nothing was moved.");
                    refactorFiles.apply(result.move);
                    if(localHistory!=null)try{
                        for(RefactorFileTransaction.UndoEdit change:refactorFiles.previewUndo().edits){
                            if(change.after!=null)localHistory.capture(change.path,change.after);
                            localHistory.capture(change.path,change.before);
                        }
                    }catch(IOException failure){android.util.Log.w("LAXIS","Unable to index the committed project refactor");}
                }finally{refactorWorkspaceGate.unlock();}
                runOnUiThread(()->{
                    if(isDestroyed())return;
                    idle();
                    if(editor==edit&&activeFile.equals(path)){
                        edit.setEnabled(true);
                        if(source.contentEquals(edit.getText()))replaceRefactorBuffer(edit,result.replacement);
                        request("open",path);
                    }else if(editor!=null)editor.setEnabled(!assistantBusy);
                    refactorNotice(result.route==3?"Moved the definition and saved the source order.":"Refactor applied and saved across the project.");
                });
            }catch(Exception|LinkageError failure){
                runOnUiThread(()->{
                    if(isDestroyed())return;
                    idle();if(editor==edit)edit.setEnabled(!assistantBusy);
                    refactorNotice(refactorFailure(failure));
                });
            }
        });
    }
    private static String refactorFailure(Throwable failure){
        String message=failure.getMessage();
        return message==null||failure instanceof LinkageError?"The native refactoring service is unavailable.":message;
    }
    private void refactorNotice(String message){
        if(!isDestroyed())Toast.makeText(this,message,Toast.LENGTH_LONG).show();
    }
    private static java.util.Map<Integer,String> editorAnnotations(String encoded,char separator){
        java.util.Map<Integer,String> result=new java.util.HashMap<>();
        for(String row:encoded.split("\n",-1)){
            int at=row.indexOf(separator);
            if(at<=0)continue;
            try{int line=Integer.parseInt(row.substring(0,at));if(line>0)result.put(line,row.substring(at+1));}
            catch(NumberFormatException ignored){}
        }
        return result;
    }
    private static final class SyntaxColorSpan extends ForegroundColorSpan {
        SyntaxColorSpan(int color){super(color);}
    }
    private static final class DelimiterColorSpan extends ForegroundColorSpan {
        DelimiterColorSpan(int color){super(color);}
    }
    private static final class EditorDiagnosticSpan extends android.text.style.UnderlineSpan {}
    private static final class EditorDiagnosticLineSpan extends ForegroundColorSpan {
        EditorDiagnosticLineSpan(int color){super(color);}
    }
    private void diagnoseEditor(CodeEditor edit){
        if(edit.pendingDiagnostics!=null)eventHandler.removeCallbacks(edit.pendingDiagnostics);
        edit.clearDiagnostics();
        if(editor!=edit||!requiresNativeStartup()||!activeFile.endsWith(".lxs")||!EditorOptions.liveDiagnostics(this))return;
        final String path=activeFile;
        edit.pendingDiagnostics=()->{
            edit.pendingDiagnostics=null;
            if(editor!=edit||!activeFile.equals(path)||isDestroyed()||busy)return;
            final String source=edit.getText().toString();
            if(source.length()>65536)return;
            worker.execute(()->{
                try{
                    byte[] report=nativeReadDiagnosticsLinked(linkedSession[0],utf(path),utf(source));
                    EditorLiveDiagnostics diagnostics=EditorLiveDiagnostics.decode(path,source,report);
                    runOnUiThread(()->{
                        if(refactorSourceCurrent(edit,path,source)&&EditorOptions.liveDiagnostics(this))
                            edit.displayDiagnostics(diagnostics);
                    });
                }catch(Exception|LinkageError failure){
                    // An unavailable or stale analysis must not interrupt typing or focus.
                }
            });
        };
        eventHandler.postDelayed(edit.pendingDiagnostics,550);
    }

    private final class CodeEditor extends MultiAutoCompleteTextView {
        final TextView gutter,blame;final String annotationSource;final java.util.Map<Integer,String> lineMarkers,blameLines;boolean coloring=false;final Pattern tokens=Pattern.compile(";[^\\n]*|\"(?:\\\\.|[^\"\\\\])*\"|(?<![\\w-])(?:defn|defclass|defmethod|defgeneric|def|set|fn|if|do|let-values|let|parallel|for/list|loop|quote|true|false|nil|unit)(?![\\w-])|(?<![\\w])[-+]?[0-9]+n?|:",Pattern.MULTILINE);
        private int[] delimiterSpans;
        private final SelectionRefreshGate selectionRefresh=new SelectionRefreshGate();
        private final PinchTextGesture pinchGesture=new PinchTextGesture(this);
        private final EditorTextViewport pinchViewport;
        CodeEditor(TextView gutter,TextView blame,String annotationSource,String markers,String blameText){super(StudioActivity.this);setImportantForAutofill(View.IMPORTANT_FOR_AUTOFILL_NO);this.gutter=gutter;this.blame=blame;this.annotationSource=annotationSource;lineMarkers=editorAnnotations(markers,':');blameLines=editorAnnotations(blameText,'\t');setTypeface(Typeface.MONOSPACE);setTextSize(13);setTextColor(ink);setGravity(Gravity.TOP|Gravity.LEFT);setBackgroundColor(bg);setPadding(dp(4),dp(8),dp(5),dp(8));setInputType(android.text.InputType.TYPE_CLASS_TEXT|android.text.InputType.TYPE_TEXT_FLAG_MULTI_LINE|android.text.InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);setSingleLine(false);setFocusable(true);setFocusableInTouchMode(true);setShowSoftInputOnFocus(true);setHorizontallyScrolling(true);setHorizontalScrollBarEnabled(true);setVerticalScrollBarEnabled(true);setIncludeFontPadding(true);gutter.setIncludeFontPadding(true);pinchViewport=new EditorTextViewport(this,gutter,blame,codeEditorSizeSp,size->codeEditorSizeSp=size);addTextChangedListener(new TextWatcher(){
            private int newline=-1;
            public void beforeTextChanged(CharSequence s,int st,int c,int a){}
            public void onTextChanged(CharSequence s,int st,int b,int c){
                newline=analysisReady&&!applyingIndent&&hasFocus()&&c==1&&s.charAt(st)=='\n'?st+1:-1;
            }
            public void afterTextChanged(Editable e){
                refresh();
                int caret=newline; newline=-1;
                if(analysisReady){requestEditorAnalysis(caret);queueDraft(CodeEditor.this);
                    updateCaretActions(CodeEditor.this);diagnoseEditor(CodeEditor.this);updateInlineHints(CodeEditor.this);
                    if(languagePanel!=null&&editor==CodeEditor.this)
                        languagePanel.editorChanged(new StudioLspPanel.Snapshot(activeFile,e.toString(),getSelectionStart(),getSelectionEnd()));}
            }
        });}

        private boolean analysisReady,applyingIndent;
        private Runnable pendingDiagnostics;
        private long inlineGeneration;
        private Runnable inlinePending;
        private EditorInlineCompletion inlineOffer;
        private EditorInlineCompletion.Ghost inlineGhost;
        boolean inlineComposing(){
            return android.view.inputmethod.BaseInputConnection.getComposingSpanStart(getText())>=0;
        }
        EditorInlineCompletion.Snapshot inlineSnapshot(){
            return new EditorInlineCompletion.Snapshot(activeFile,getText().toString(),getSelectionStart(),
                getSelectionEnd(),inlineGeneration,EditorOptions.inlineHints(StudioActivity.this),inlineComposing());
        }
        void dismissInline(){
            ++inlineGeneration;
            if(inlinePending!=null)eventHandler.removeCallbacks(inlinePending);
            inlinePending=null;
            if(inlineOffer!=null)inlineOffer.dismiss();
            inlineOffer=null;
            if(inlineGhost!=null){
                inlineGhost=null;invalidate();
                if(inlineAcceptButton!=null)inlineAcceptButton.setVisibility(View.GONE);
            }
        }
        boolean acceptInline(){
            if(inlineOffer==null||editor!=this||!isEnabled()||!hasFocus())return false;
            EditorInlineCompletion.Edit chosen=inlineOffer.accept(inlineSnapshot());
            dismissInline();
            if(chosen==null)return false;
            beginBatchEdit();
            try{
                getText().insert(chosen.at,chosen.text);
                setSelection(chosen.selectStart,chosen.selectEnd);
            }finally{endBatchEdit();}
            return true;
        }

        @Override protected void onDraw(android.graphics.Canvas canvas){
            super.onDraw(canvas);
            if(inlineGhost==null||!hasFocus()||inlineComposing())return;
            android.text.Layout current=getLayout();
            if(current==null||current.getWidth()<=0)return;
            EditorInlineCompletion.Ghost ghost=inlineGhost;
            int line=current.getLineForOffset(ghost.caret);
            int first=current.getLineStart(line);
            int limit=Math.min(ghost.projectedText.length(),Math.max(ghost.ghostEnd,first+4096));
            if(limit<ghost.projectedText.length()&&Character.isHighSurrogate(ghost.projectedText.charAt(limit-1)))limit--;
            android.text.SpannableString projected=new android.text.SpannableString(ghost.projectedText.substring(first,limit));
            projected.setSpan(new ForegroundColorSpan(dark?0xff94a3b8:0xff53657a),ghost.caret-first,
                ghost.ghostEnd-first,Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
            android.text.TextPaint paint=new android.text.TextPaint(getPaint());
            paint.setColor(getCurrentTextColor());
            android.text.StaticLayout overlay=android.text.StaticLayout.Builder.obtain(projected,0,projected.length(),
                paint,current.getWidth()).setIncludePad(false)
                .setLineSpacing(getLineSpacingExtra(),getLineSpacingMultiplier()).build();
            int left=getCompoundPaddingLeft(),visibleBottom=getScrollY()+getHeight()-getCompoundPaddingBottom();
            int origin=getTotalPaddingTop()+current.getLineBaseline(line)-overlay.getLineBaseline(0);
            float caretX=left+current.getPrimaryHorizontal(ghost.caret);
            int lineBottom=getTotalPaddingTop()+current.getLineBottom(line);
            android.graphics.Path window=new android.graphics.Path();
            window.addRect(Math.max(caretX,getScrollX()+left),Math.max(origin,getScrollY()+getCompoundPaddingTop()),
                getScrollX()+getWidth()-getCompoundPaddingRight(),Math.min(lineBottom,visibleBottom),android.graphics.Path.Direction.CW);
            window.addRect(getScrollX()+left,Math.max(lineBottom,getScrollY()+getCompoundPaddingTop()),
                getScrollX()+getWidth()-getCompoundPaddingRight(),visibleBottom,android.graphics.Path.Direction.CW);
            canvas.save();
            canvas.clipPath(window);canvas.drawColor(bg);canvas.translate(left,origin);overlay.draw(canvas);canvas.restore();
        }

        private EditorLiveDiagnostics live;
        private final java.util.Set<Integer> problemLines=new java.util.HashSet<>();

        void clearDiagnostics(){
            Editable text=getText();
            for(EditorDiagnosticSpan span:text.getSpans(0,text.length(),EditorDiagnosticSpan.class))
                text.removeSpan(span);
            if(!problemLines.isEmpty()){
                problemLines.clear();
                renderAnnotations(text,Math.max(1,getLineCount()));
            }
            live=null;
            gutter.setOnLongClickListener(null);
        }

        void displayDiagnostics(EditorLiveDiagnostics report){
            clearDiagnostics();
            live=report;
            Editable text=getText();
            int errors=0;
            for(EditorLiveDiagnostics.Finding finding:report.findings){
                if(!finding.error)continue;
                errors++;
                int start=finding.location.start,end=finding.location.end;
                int line=1;
                for(int i=0;i<start;i++)if(text.charAt(i)=='\n')line++;
                problemLines.add(line);
                if(start<end)text.setSpan(new EditorDiagnosticSpan(),start,end,Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
                else if(start>0&&!Character.isLowSurrogate(text.charAt(start-1)))
                    text.setSpan(new EditorDiagnosticSpan(),start-1,start,Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
            }
            renderAnnotations(text,Math.max(1,getLineCount()));
            if(!report.findings.isEmpty()){
                gutter.setContentDescription("Line numbers. "+errors+" diagnostics. Hold to inspect. Tap to toggle a breakpoint.");
                gutter.setOnLongClickListener(v->{showLiveDiagnostics();return true;});
            }else gutter.setContentDescription("Line numbers. Tap to toggle a breakpoint.");
        }

        void showLiveDiagnostics(){
            if(live==null||live.findings.isEmpty()||editor!=this)return;
            EditorLiveDiagnostics snapshot=live;
            String[] labels=new String[snapshot.findings.size()];
            for(int i=0;i<labels.length;i++)labels[i]=snapshot.findings.get(i).location.label;
            new AlertDialog.Builder(StudioActivity.this).setTitle(snapshot.completeProject?"Live diagnostics":"Live diagnostics · current file")
                .setItems(labels,(d,which)->selectSymbolLocation(snapshot.findings.get(which).location))
                .setNegativeButton("Close",null).show();
        }

        private long colorRevision;
        private int gutterTouchLine=1;
        private void installBreakpointGutter(){
            if(!requiresNativeStartup()||!activeFile.endsWith(".lxs"))return;
            if(sourceDebugger==null)sourceDebugger=new EditorSourceDebugger(StudioActivity.this);
            gutter.setContentDescription("Line numbers. Tap to toggle a source breakpoint.");
            gutter.setOnTouchListener((v,event)->{
                if(event.getActionMasked()==MotionEvent.ACTION_DOWN&&gutter.getLayout()!=null){
                    int y=(int)event.getY()+gutter.getScrollY()-gutter.getTotalPaddingTop();
                    gutterTouchLine=1+gutter.getLayout().getLineForVertical(y);
                }
                return false;
            });
            gutter.setOnClickListener(v->toggleSourceBreakpoint(this,gutterTouchLine));
        }

        void startAnalysis(){
            analysisReady=true;
            installBreakpointGutter();
            requestEditorAnalysis(-1);
            diagnoseEditor(this);
        }
        private void requestEditorAnalysis(int afterNewline){
            if(editor!=this)return;
            final boolean indentRequested=afterNewline>0&&EditorOptions.autoIndent(StudioActivity.this);
            if(!indentRequested&&delimiterPalette==null){++colorRevision;return;}
            if(editorAnalysis==null)editorAnalysis=new EditorAnalysis(eventHandler);
            final Editable edited=getText();
            final String snapshot=edited.toString();
            final long revision=++colorRevision;
            final String unit=EditorOptions.indentUnit(StudioActivity.this);
            if(indentRequested
                &&android.view.inputmethod.BaseInputConnection.getComposingSpanStart(edited)<0){
                final String preEnter=snapshot.substring(0,afterNewline-1)+snapshot.substring(afterNewline);
                editorAnalysis.request(preEnter,afterNewline-1,unit,(spans,indent)->{
                    if(editor!=this)return;
                    Editable current=getText();
                    int selection=getSelectionStart();
                    if(!indent.isEmpty()&&hasFocus()&&EditorOptions.autoIndent(StudioActivity.this)
                        &&unit.equals(EditorOptions.indentUnit(StudioActivity.this))
                        &&android.view.inputmethod.BaseInputConnection.getComposingSpanStart(current)<0
                        &&EditorAnalysis.canIndent(snapshot,afterNewline,current.toString(),selection,getSelectionEnd())){
                        applyingIndent=true;
                        beginBatchEdit();
                        try{
                            current.insert(afterNewline,indent);
                            setSelection(selection+indent.length());
                        }finally{endBatchEdit();applyingIndent=false;}
                    }else if(revision==colorRevision)requestEditorAnalysis(-1);
                });
            }else{
                editorAnalysis.request(snapshot,-1,unit,(spans,indent)->{
                    if(editor==this&&revision==colorRevision)setDelimiterSpans(spans);
                });
            }
        }
        private void renderAnnotations(CharSequence current,int lines){
            boolean valid=annotationSource.contentEquals(current);
            SpannableStringBuilder numbers=new SpannableStringBuilder();
            StringBuilder authors=new StringBuilder();
            Map<Integer,Boolean> points=sourceDebugger==null?Collections.emptyMap():
                sourceDebugger.markers(activeFile,current.toString());
            for(int i=1;i<=lines;i++){
                if(i>1){numbers.append('\n');authors.append('\n');}
                int from=numbers.length();
                String marker=valid?lineMarkers.get(i):null;
                if("P".equals(marker)){
                    numbers.append(points.containsKey(i)?"▶● ":"▶ ").append(Integer.toString(i));
                    numbers.setSpan(new ForegroundColorSpan(accent),from,numbers.length(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
                }else if(points.containsKey(i)){
                    boolean bound=Boolean.TRUE.equals(points.get(i));
                    numbers.append(bound?"● ":"○ ").append(Integer.toString(i));
                    numbers.setSpan(new ForegroundColorSpan(bound?(dark?0xfffca5a5:0xffb91c1c):
                        (dark?0xfffbbf24:0xff92400e)),from,numbers.length(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
                }else if(marker!=null){
                    int highlight=marker.equals("A")?(dark?0xff86efac:0xff166534):marker.equals("D")?(dark?0xfffca5a5:0xff991b1b):accent;
                    numbers.append("│ ").append(Integer.toString(i));
                    numbers.setSpan(new ForegroundColorSpan(highlight),from,numbers.length(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
                }else numbers.append(Integer.toString(i));
                if(problemLines.contains(i))
                    numbers.setSpan(new EditorDiagnosticLineSpan(dark?0xfffca5a5:0xffb91c1c),
                        from,numbers.length(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
                if(valid&&blameLines.containsKey(i))authors.append(blameLines.get(i));
            }
            gutter.setText(numbers);gutter.scrollTo(0,getScrollY());
            if(blame!=null){blame.setVisibility(valid?View.VISIBLE:View.GONE);blame.setText(authors);blame.scrollTo(0,getScrollY());}
        }
        /** Native analysis sends UTF-16 offsets; its caller guards against stale source. */
        void setDelimiterSpans(int[] offsetDepthPairs){
            delimiterSpans=offsetDepthPairs;repaintDelimiterSpans();
        }
        void repaintDelimiterSpans(){
            Editable text=getText();
            for(DelimiterColorSpan span:text.getSpans(0,text.length(),DelimiterColorSpan.class))
                text.removeSpan(span);
            if(delimiterPalette==null||delimiterSpans==null)return;
            for(int i=0;i+1<delimiterSpans.length;i+=2){
                int offset=delimiterSpans[i],depth=delimiterSpans[i+1];
                if(offset<0||offset>=text.length()||depth< -1)continue;
                char ch=text.charAt(offset);
                if(ch!='('&&ch!=')'&&ch!='['&&ch!=']')continue;
                int color=DelimiterPalette.color(delimiterPalette,dark,depth);
                text.setSpan(new DelimiterColorSpan(color),offset,offset+1,Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
            }
        }
        void refresh(){
            if(coloring)return;
            coloring=true;
            try {
                Editable e=getText();
                for(SyntaxColorSpan span:e.getSpans(0,e.length(),SyntaxColorSpan.class))e.removeSpan(span);
                Matcher m=tokens.matcher(e);
                int stringColor=dark?0xffe6b781:0xff9a4c18,numberColor=dark?0xffa2d4a0:0xff087950;
                while(m.find()){
                    String s=m.group();
                    int color=s.startsWith(";")?muted:s.startsWith("\"")?stringColor:
                        Character.isDigit(s.charAt(s.length()-1))||s.matches("[-+]?[0-9]+n")?numberColor:s.length()==1?muted:accent;
                    e.setSpan(new SyntaxColorSpan(color),m.start(),m.end(),Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
                }
                int lines=1;for(int i=0;i<e.length();i++)if(e.charAt(i)=='\n')lines++;
                renderAnnotations(e,lines);
            } finally {coloring=false;}
        }
        @Override public boolean dispatchTouchEvent(MotionEvent event){
            int action=event.getActionMasked();
            if(action==MotionEvent.ACTION_DOWN)selectionRefresh.down();
            try{
                if(pinchGesture.consume(event,this::forwardTouch,pinchViewport::change))return true;
                return super.dispatchTouchEvent(event);
            }finally{
                if(action==MotionEvent.ACTION_UP||action==MotionEvent.ACTION_CANCEL){
                    selectionRefresh.up(android.os.SystemClock.uptimeMillis());
                    queueSelectionRefresh();
                }
            }
        }
        @Override protected void onSelectionChanged(int start,int end){
            super.onSelectionChanged(start,end);
            if(selectionRefresh!=null&&editor==this){
                if(start==end)queueSelectionRefresh();
                updateCaretActions(this);updateInlineHints(this);
            }
        }
        @Override public boolean performClick(){
            boolean handled=super.performClick();
            showKeyboardForCaret();
            return handled;
        }
        void showKeyboardForCaret(){
            post(()->{
                if(editor!=this||!SelectionRefreshGate.keyboardForCaret(isEnabled(),hasFocus(),
                    getSelectionStart(),getSelectionEnd()))return;
                if(android.os.Build.VERSION.SDK_INT>=30&&getWindowInsetsController()!=null){
                    getWindowInsetsController().show(WindowInsets.Type.ime());
                }else{
                    ((android.view.inputmethod.InputMethodManager)getSystemService(INPUT_METHOD_SERVICE))
                        .showSoftInput(this,android.view.inputmethod.InputMethodManager.SHOW_IMPLICIT);
                }
            });
        }
        private void forwardTouch(MotionEvent event){super.dispatchTouchEvent(event);}
        @Override protected void onLayout(boolean changed,int left,int top,int right,int bottom){
            super.onLayout(changed,left,top,right,bottom);
            if(pinchViewport!=null)pinchViewport.afterLayout();
        }
        @Override protected void onScrollChanged(int x,int y,int ox,int oy){super.onScrollChanged(x,y,ox,oy);if(gutter!=null)gutter.scrollTo(0,y);if(blame!=null)blame.scrollTo(0,y);}
    }
    @Override protected void onResume(){super.onResume();if(devices!=null)devices.resume();shellWatchForeground=true;shellWatchLast=null;scheduleShellWatch();}
    @Override protected void onPause(){flushDraft();shellWatchForeground=false;shellWatchGeneration++;eventHandler.removeCallbacks(shellWatchTick);if(devices!=null)devices.pause();super.onPause();}
    @Override protected void onDestroy(){if(languagePanel!=null)languagePanel.close();activeStudioInstances.decrementAndGet();if(editorAnalysis!=null)editorAnalysis.close();if(deviceBridge.get()==devices)deviceBridge.clear();if(reloadReply!=null){reloadReply.complete("Tool error: Activity destroyed before reload result");reloadReply=null;}if(chat!=null)chat.close();if(git!=null)git.disconnect();eventHandler.removeCallbacksAndMessages(null);observedEvents.clear();if(terminals!=null)terminals.close();if(buildService!=null)buildService.close();terminalWorker.shutdownNow();worker.execute(()->{nativeCloseLinked(linkedSession[0]);linkedSession[0]=0;});worker.shutdown();super.onDestroy();}
}
