package org.nativelisp.studio.releasetest;

import android.accessibilityservice.AccessibilityServiceInfo;
import android.app.Activity;
import android.app.Instrumentation;
import android.app.UiAutomation;
import android.content.ComponentName;
import android.content.Intent;
import android.graphics.Insets;
import android.graphics.PointF;
import android.graphics.Rect;
import android.os.Build;
import android.os.Bundle;
import android.os.SystemClock;
import android.text.Layout;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewConfiguration;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowMetrics;
import android.view.accessibility.AccessibilityNodeInfo;
import android.view.accessibility.AccessibilityWindowInfo;
import android.widget.EditText;
import android.widget.ScrollView;
import android.widget.TextView;

import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardOpenOption;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.stream.Stream;
import java.util.List;
import java.util.UUID;
import java.util.concurrent.Callable;
import java.util.concurrent.atomic.AtomicReference;

/**
 * Uses the installed, unmodified candidate APK. Reflection only arranges a
 * disposable source via Studio's normal open request and observes UI state.
 * All tested taps, holds, key presses and gestures travel through Android.
 */
public final class EditorReleaseInstrumentation extends Instrumentation {
    private static final String TARGET = "org.nativelisp.studio";
    private static final String WORD = "selectiontarget";
    private static final String SOURCE_FIXTURE =
        "; tapmarker selectiontarget afterword\n" +
        "(defn combine (x y) [ + x y ])\n" +
        "(combine 20 22)\n\n" +
        "; Touch release fixture. Do not copy project data into this file.\n";
    private static final String DATA_FIXTURE =
        "; tapmarker selectiontarget afterword\n" +
        "(lxd (kind release-check) (name \"touch\") (payload (20 22)))\n";
    private static final String PASS = "LAXIS_EDITOR_RELEASE_PASS";
    private final StringBuilder log = new StringBuilder();
    private Activity activity;
    private UiAutomation automation;
    private Field editorField, bottomField, activeField, initializedField, busyField;
    private Method dispatch;
    private String expectedNav, sourceKind;

    @Override public void onCreate(Bundle args) {
        super.onCreate(args);
        expectedNav = args == null ? null : args.getString("nav_mode");
        sourceKind = args == null ? "lxs" : args.getString("source_kind","lxs");
        start();
    }

    @Override public void onStart() {
        Bundle report = new Bundle();
        int result = Activity.RESULT_CANCELED;
        Path fixture = null, folders = null;
        try {
            require("gesture".equals(expectedNav) || "three-button".equals(expectedNav),
                "Run in explicit gesture or three-button navigation mode.");
            require(Build.VERSION.SDK_INT >= 30, "API 30 or later required for real IME and system-bar insets.");
            require(TARGET.equals(getTargetContext().getPackageName()), "Wrong instrumentation target.");
            automation = getUiAutomation();
            require(automation != null, "Android UiAutomation service unavailable.");
            AccessibilityServiceInfo info = automation.getServiceInfo();
            info.flags |= AccessibilityServiceInfo.FLAG_RETRIEVE_INTERACTIVE_WINDOWS;
            automation.setServiceInfo(info);

            require("lxs".equals(sourceKind)||"lxd".equals(sourceKind),
                "Use the lxs source or lxd descriptor fixture.");
            String fixtureText = "lxd".equals(sourceKind) ? DATA_FIXTURE : SOURCE_FIXTURE;
            String path = "release-touch-" + UUID.randomUUID().toString() + "." + sourceKind;
            Path workspace = getTargetContext().getFilesDir().toPath().resolve("workspace");
            Files.createDirectories(workspace);
            fixture = workspace.resolve(path);
            Files.write(fixture, fixtureText.getBytes(StandardCharsets.UTF_8), StandardOpenOption.CREATE_NEW,
                StandardOpenOption.WRITE);

            String folderName = "release-tree-" + UUID.randomUUID().toString().substring(0,8);
            folders = workspace.resolve(folderName);
            Path nested = Files.createDirectories(folders.resolve("target"));
            Files.createFile(nested.resolve("sample.lxs"));
            for(int i=0;i<30;i++)Files.createFile(folders.resolve(String.format(java.util.Locale.ROOT,"z%02d.lxs",i)));

            Intent intent = new Intent(Intent.ACTION_MAIN)
                .setComponent(new ComponentName(TARGET, TARGET + ".StudioActivity"))
                .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK);
            activity = startActivitySync(intent);
            require(activity != null, "Installed StudioActivity did not launch.");
            Class<?> type = activity.getClass();
            editorField = field(type, "editor");
            bottomField = field(type, "bottomNavigation");
            activeField = field(type, "activeFile");
            initializedField = field(type, "initialized");
            busyField = field(type, "busy");
            dispatch = type.getDeclaredMethod("request", String.class, String.class);
            dispatch.setAccessible(true);

            await("Studio native startup", 60_000, () -> main(() -> {
                if (!initializedField.getBoolean(activity) || busyField.getBoolean(activity) ||
                    !activity.hasWindowFocus()) return false;
                dispatch.invoke(activity, "open", path);
                return true;
            }));
            await("fixture editor", 12_000, () -> main(() -> path.equals(activeField.get(activity)) &&
                current() != null && current().isShown() && fixtureText.contentEquals(current().getText()) &&
                !busyField.getBoolean(activity)));
            checkNavigationMode();
            log.append("Android API ").append(Build.VERSION.SDK_INT)
                .append(", navigation: ").append(expectedNav).append(", fixture: .").append(sourceKind).append('\n');

            String typed = checkIme(fixtureText);
            hideKeyboard(typed);
            checkSelection(typed, false);
            checkSelection(typed, true);
            hideKeyboard(typed);
            checkPinch(typed);
            checkBottomNavigation(path, typed);
            checkFilesViewport(folderName);
            log.append(PASS).append('\n');
            result = Activity.RESULT_OK;
        } catch (Throwable failure) {
            log.append("LAXIS_EDITOR_RELEASE_FAIL: ").append(failure.getMessage()).append('\n');
            report.putString("failure", android.util.Log.getStackTraceString(failure));
        } finally {
            if (activity != null) {
                try { main(() -> { activity.finish(); return null; }); }
                catch (Exception problem) {
                    result = Activity.RESULT_CANCELED;
                    log.append("Unable to close the test activity: ").append(problem.getMessage()).append('\n');
                }
            }
            if (fixture != null) {
                try { Files.deleteIfExists(fixture); }
                catch (Exception problem) {
                    result = Activity.RESULT_CANCELED;
                    log.append("Unable to remove the disposable source: ").append(problem.getMessage()).append('\n');
                }
            }
            if(folders!=null && Files.exists(folders)){
                try(Stream<Path> entries=Files.walk(folders)){
                    for(Path path : (Iterable<Path>) entries.sorted(Comparator.reverseOrder())::iterator)
                        Files.delete(path);
                }catch(Exception problem){
                    result=Activity.RESULT_CANCELED;
                    log.append("Unable to remove the disposable folder tree: ").append(problem.getMessage()).append('\n');
                }
            }
            report.putString("stream", "\n" + log);
            finish(result, report);
        }
    }

    private static Field field(Class<?> type, String name) throws ReflectiveOperationException {
        Field result = type.getDeclaredField(name);
        result.setAccessible(true);
        return result;
    }

    private <T> T main(Callable<T> read) throws Exception {
        AtomicReference<T> value = new AtomicReference<>();
        AtomicReference<Throwable> problem = new AtomicReference<>();
        runOnMainSync(() -> {
            try { value.set(read.call()); }
            catch (Throwable failure) { problem.set(failure); }
        });
        Throwable failure = problem.get();
        if (failure instanceof Error) throw (Error) failure;
        if (failure instanceof Exception) throw (Exception) failure;
        if (failure != null) throw new IllegalStateException(failure);
        return value.get();
    }

    private static void require(boolean passed, String message) {
        if (!passed) throw new AssertionError(message);
    }

    private static void await(String reason, long duration, Callable<Boolean> condition) throws Exception {
        long through = SystemClock.uptimeMillis() + duration;
        do {
            if (condition.call()) return;
            SystemClock.sleep(60);
        } while (SystemClock.uptimeMillis() < through);
        throw new AssertionError("Timed out waiting for " + reason + ".");
    }

    private EditText current() throws IllegalAccessException { return (EditText) editorField.get(activity); }
    private View bottom() throws IllegalAccessException { return (View) bottomField.get(activity); }

    private boolean imeVisible() {
        WindowInsets insets = activity.getWindow().getDecorView().getRootWindowInsets();
        return insets != null && insets.isVisible(WindowInsets.Type.ime()) &&
            insets.getInsets(WindowInsets.Type.ime()).bottom > 0;
    }

    private void checkNavigationMode() throws Exception {
        main(() -> {
            int id = activity.getResources().getIdentifier("config_navBarInteractionMode", "integer", "android");
            require(id != 0, "Cannot verify actual system navigation mode; run the documented manual check on this OEM.");
            int actual = activity.getResources().getInteger(id);
            require(("gesture".equals(expectedNav) && actual == 2) ||
                    ("three-button".equals(expectedNav) && actual == 0),
                "System navigation is not in the requested " + expectedNav + " mode (system resource " + actual + ").");
            return null;
        });
    }

    private static Rect screenBounds(View view) {
        int[] location = new int[2];
        view.getLocationOnScreen(location);
        return new Rect(location[0], location[1], location[0] + view.getWidth(), location[1] + view.getHeight());
    }

    private PointF pointForOffset(EditText editor, int offset) {
        Layout layout = editor.getLayout();
        require(layout != null, "Editor text has no layout.");
        int line = layout.getLineForOffset(offset);
        Rect frame = screenBounds(editor);
        float x = frame.left + editor.getTotalPaddingLeft() + layout.getPrimaryHorizontal(offset)
            - editor.getScrollX() + 1;
        float y = frame.top + editor.getTotalPaddingTop() +
            (layout.getLineTop(line) + layout.getLineBottom(line)) / 2f - editor.getScrollY();
        Rect visible = new Rect();
        require(editor.getLocalVisibleRect(visible), "Editor is clipped or hidden.");
        visible.offset(frame.left, frame.top);
        require(visible.contains(Math.round(x), Math.round(y)), "Test text is outside the visible editor.");
        return new PointF(x, y);
    }

    private String checkIme(String fixtureText) throws Exception {
        require(main(() -> !imeVisible()), "Keyboard must start hidden for the tap test.");
        EditText first = main(this::current);
        PointF inside = main(() -> pointForOffset(first, fixtureText.indexOf("tapmarker") + 3));
        tap(inside, 50);
        await("real Android IME insets after a tap", 8_000, () -> main(this::imeVisible));
        await("the visible disposable keyboard key", 8_000, () -> imeKey() != null);
        int caret = main(() -> {
            require(current() == first && first.isEnabled() && first.hasFocus(),
                "The editor was replaced, disabled, or lost focus during IME opening.");
            require(first.getSelectionStart() >= 0 && first.getSelectionStart() == first.getSelectionEnd(),
                "Tap did not create an editing caret.");
            return first.getSelectionStart();
        });
        Rect key = imeKey();
        require(key != null, "IME key disappeared before the tap.");
        tap(new PointF(key.exactCenterX(), key.exactCenterY()), 60);
        String expected = fixtureText.substring(0, caret) + ReleaseIme.MARKER + fixtureText.substring(caret);
        await("text committed through the actual IME input connection", 5_000, () ->
            main(() -> current() != null && expected.contentEquals(current().getText())));
        SystemClock.sleep(550);
        require(main(() -> current() == first && first.hasFocus() && imeVisible()
                && first.getSelectionStart() == caret + 1 && first.getSelectionEnd() == caret + 1),
            "Editor focus/IME/caret did not remain stable after typing.");
        log.append("PASS: finger tap opened real IME; tapping its key edited the source.\n");
        return expected;
    }

    private void checkSelection(String typed, boolean startingWithIme) throws Exception {
        require(main(this::imeVisible) == startingWithIme,
            "The IME was not in the expected initial state for long-press.");
        final EditText first = main(this::current);
        final int offset = typed.indexOf(WORD);
        PointF inside = main(() -> pointForOffset(first, offset + 5));
        tap(inside, ViewConfiguration.getLongPressTimeout() + 220L);
        await("Android selection of the word after long-press", 4_000,
            () -> main(() -> first == current() && selectionMatches(first, offset)));
        String copy = activity.getString(android.R.string.copy);
        await("actual Android floating Copy action", 4_000, () -> accessible(copy, false) != null);
        // Well beyond the selection/resize settling interval.
        SystemClock.sleep(1500);
        require(main(() -> current() == first && first.hasFocus() && selectionMatches(first, offset)
                && typed.contentEquals(first.getText())),
            "Long-press highlight was lost after settling.");
        require(accessible(copy, false) != null, "Floating text toolbar vanished before an action could be chosen.");
        log.append("PASS: long-press selection and real floating Copy action survived 1.5 s, IME initially ")
            .append(startingWithIme ? "visible" : "hidden").append(".\n");

        // Return to a caret through a real tap, ready for the next check.
        tap(main(() -> pointForOffset(first, typed.indexOf("afterword") + 3)), 50);
        await("the caret and IME before dismissal", 5_000, () -> main(() ->
            imeVisible() && current() == first && first.getSelectionStart() == first.getSelectionEnd()));
        int caret = main(first::getSelectionStart);
        require(caret >= 0, "Caret was lost after selection dismissal.");
    }

    private void hideKeyboard(String typed) throws Exception {
        require(main(this::imeVisible), "Keyboard must be visible before dismissal.");
        pressBack();
        await("IME dismissal", 6_000, () -> main(() -> !imeVisible()));
        require(main(() -> current() != null && typed.contentEquals(current().getText())),
            "Dismissing the keyboard changed the editor source.");
    }

    private static boolean selectionMatches(EditText editor, int offset) {
        return Math.min(editor.getSelectionStart(),editor.getSelectionEnd()) == offset &&
            Math.max(editor.getSelectionStart(),editor.getSelectionEnd()) == offset + WORD.length();
    }

    private void checkPinch(String typed) throws Exception {
        EditText first = main(this::current);
        float base = main(first::getTextSize);
        pinch(main(() -> screenBounds(first)), true);
        await("editor text becoming larger after two-pointer spread", 5_000,
            () -> main(() -> current() == first && first.getTextSize() > base + 1));
        float zoomed = main(first::getTextSize);
        pinch(main(() -> screenBounds(first)), false);
        await("editor text becoming smaller after two-pointer pinch", 5_000,
            () -> main(() -> current() == first && first.getTextSize() < zoomed - 1));
        require(main(() -> typed.contentEquals(first.getText()) && !imeVisible()),
            "Pinch changed text or opened the keyboard.");
        log.append("PASS: two-pointer gestures enlarged and reduced actual editor glyph size.\n");
        tap(main(() -> pointForOffset(first, typed.indexOf("afterword") + 2)), 50);
        await("a normal tap reopening the IME after pinch", 6_000, () -> main(() ->
            imeVisible() && current() == first && first.getSelectionStart() >= 0 &&
            first.getSelectionStart() == first.getSelectionEnd()));
        hideKeyboard(typed);
        log.append("PASS: a normal tap still opens the IME after both gestures.\n");
    }

    private void checkBottomNavigation(String path, String typed) throws Exception {
        await("visible compact bottom navigation", 6_000, () -> main(() -> bottom() != null && bottom().isShown()));
        PointF tools = main(() -> {
            navPoint("Git"); // Confirm the fifth destination is safe before opening the top Tools button.
            View control=visibleLabel(activity.getWindow().getDecorView(),"Tools");
            require(control!=null&&control.isClickable(),"Tools wrench is not reachable in the header.");
            Rect bar=screenBounds(bottom()),bounds=screenBounds(control);
            require(bounds.bottom<bar.top,"Tools still appears in the bottom navigation.");
            return new PointF(bounds.exactCenterX(),bounds.exactCenterY());
        });
        tap(tools, 60);
        await("Tools destination after a real tap above the system navigation bar", 7_000,
            () -> main(() -> visibleLabel(activity.getWindow().getDecorView(),"Development tools") != null));
        tap(main(() -> navPoint("Editor")), 60);
        await("Editor destination after a real bottom-row tap", 7_000, () -> main(() ->
            path.equals(activeField.get(activity)) && current() != null && current().isShown() &&
            typed.contentEquals(current().getText())));
        log.append("PASS: bottom controls stayed inside usable system-bar bounds; Tools and Editor taps worked.\n");
    }

    private void checkFilesViewport(String folderName) throws Exception {
        tap(main(() -> navPoint("Files")),60);
        PointF folder=main(() -> {
            View row=visibleLabel(activity.getWindow().getDecorView(),"▸ "+folderName);
            if(row==null)return null;
            return reveal(row);
        });
        if(folder==null){
            await("Files workspace tree",7_000,() -> main(() ->
                visibleLabel(activity.getWindow().getDecorView(),"▸ "+folderName)!=null));
            folder=main(() -> reveal(visibleLabel(activity.getWindow().getDecorView(),"▸ "+folderName)));
        }
        tap(folder,60);
        await("parent folder children",7_000,() -> main(() ->
            visibleLabel(activity.getWindow().getDecorView(),"  ▸ target")!=null));
        waitForIdleSync();
        Rect navigation=main(() -> screenBounds(bottom()));
        Rect parent=main(() -> {
            View row=visibleLabel(activity.getWindow().getDecorView(),"  ▸ target");
            reveal(row);
            ScrollView scroll=ancestorScroll(row);
            require(scroll.getScrollY()>0,"Fixture did not exercise a scrolled file tree.");
            return screenBounds(row);
        });
        for(boolean expand : new boolean[]{true,false}){
            tap(new PointF(parent.exactCenterX(),parent.exactCenterY()),60);
            String label=expand?"  ▾ target":"  ▸ target";
            await(expand?"expanded nested folder":"collapsed nested folder",7_000,() -> main(() ->
                visibleLabel(activity.getWindow().getDecorView(),label)!=null && !busyField.getBoolean(activity)));
            waitForIdleSync();
            main(() -> {
                View root=activity.getWindow().getDecorView();
                View row=visibleLabel(root,label);
                require(parent.equals(screenBounds(row)),"Folder row moved after a real tap: "+label);
                View child=visibleLabel(root,"    sample.lxs");
                require(expand?child!=null&&screenBounds(child).top>=parent.bottom:child==null,
                    "Child should appear immediately below its parent only when expanded.");
                require(navigation.equals(screenBounds(bottom())),"Bottom navigation moved on folder toggle.");
                return null;
            });
        }
        log.append("PASS: nested folder expansion and collapse preserve the scrolled row and bottom navigation.\n");
    }

    private static ScrollView ancestorScroll(View row){
        View ancestor=row;
        while(ancestor!=null && !(ancestor instanceof ScrollView))
            ancestor=ancestor.getParent() instanceof View?(View)ancestor.getParent():null;
        require(ancestor!=null,"Folder row is not in a scrollable file tree.");
        return (ScrollView)ancestor;
    }

    private static PointF reveal(View row){
        ScrollView scroll=ancestorScroll(row);
        scroll.scrollTo(0,row.getTop()-scroll.getHeight()/3);
        Rect visible=new Rect();
        require(row.getGlobalVisibleRect(visible),"Cannot place the folder row in the viewport.");
        Rect rect=screenBounds(row);
        return new PointF(rect.exactCenterX(),rect.exactCenterY());
    }

    private PointF navPoint(String label) throws Exception {
        require(!imeVisible(), "Insets test requires the IME hidden.");
        View navigation = bottom();
        require(navigation != null && navigation.isShown(), "Expected the compact bottom row.");
        WindowMetrics metrics = activity.getWindowManager().getCurrentWindowMetrics();
        Insets bars = metrics.getWindowInsets().getInsetsIgnoringVisibility(
            WindowInsets.Type.navigationBars() | WindowInsets.Type.displayCutout());
        require(bars.bottom > 0, "No bottom navigation inset exists in this device/orientation.");
        Rect safe = new Rect(metrics.getBounds());
        safe.set(safe.left + bars.left, safe.top + bars.top, safe.right - bars.right, safe.bottom - bars.bottom);
        require(safe.contains(screenBounds(navigation)), "Studio's bottom row overlaps the system navigation bar.");
        List<View> buttons = new ArrayList<>();
        clickableChildren(navigation,buttons);
        require(buttons.size() >= 3, "Expected several visible bottom menu buttons.");
        for (View button : buttons)
            require(safe.contains(screenBounds(button)),
                "Bottom button overlaps a system-bar or display-cutout inset: " + button.getContentDescription());
        View target = visibleLabel(navigation,label);
        require(target != null && target.isClickable(), "Cannot find enabled bottom control: " + label);
        Rect bounds = screenBounds(target);
        return new PointF(bounds.exactCenterX(), bounds.exactCenterY());
    }

    private static void clickableChildren(View root,List<View> out) {
        if (!root.isShown()) return;
        if (root.isClickable() && root.isEnabled() && root.getWidth()>0 && root.getHeight()>0) out.add(root);
        if (root instanceof ViewGroup) {
            ViewGroup group = (ViewGroup) root;
            for (int i=0;i<group.getChildCount();i++) clickableChildren(group.getChildAt(i),out);
        }
    }

    private static View visibleLabel(View root,String label) {
        if (root == null || !root.isShown() || root.getWidth() == 0 || root.getHeight() == 0) return null;
        if (label.contentEquals(root.getContentDescription() == null ? "" : root.getContentDescription()) ||
            (root instanceof TextView && label.contentEquals(((TextView) root).getText()))) return root;
        if (root instanceof ViewGroup) {
            ViewGroup group = (ViewGroup) root;
            for (int i=0;i<group.getChildCount();i++) {
                View found=visibleLabel(group.getChildAt(i),label);
                if (found != null) return found;
            }
        }
        return null;
    }

    private Rect imeKey() { return accessible(ReleaseIme.KEY, true); }

    private Rect accessible(String label, boolean ime) {
        List<AccessibilityWindowInfo> windows = automation.getWindows();
        for (AccessibilityWindowInfo window : windows) {
            if ((window.getType() == AccessibilityWindowInfo.TYPE_INPUT_METHOD) != ime) continue;
            AccessibilityNodeInfo root = window.getRoot();
            if (root == null) continue;
            List<AccessibilityNodeInfo> matches = root.findAccessibilityNodeInfosByText(label);
            for (AccessibilityNodeInfo node : matches) {
                CharSequence raw = node.getText(), description = node.getContentDescription();
                if (node.isVisibleToUser() &&
                    (label.contentEquals(raw == null ? "" : raw) || label.contentEquals(description == null ? "" : description))) {
                    Rect bounds = new Rect();
                    node.getBoundsInScreen(bounds);
                    if (!bounds.isEmpty()) return bounds;
                }
            }
        }
        if (!ime) {
            AccessibilityNodeInfo root = automation.getRootInActiveWindow();
            if (root != null) {
                for (AccessibilityNodeInfo node : root.findAccessibilityNodeInfosByText(label)) {
                    if (node.isVisibleToUser() && node.getText() != null && label.contentEquals(node.getText())) {
                        Rect bounds = new Rect(); node.getBoundsInScreen(bounds);
                        if (!bounds.isEmpty()) return bounds;
                    }
                }
            }
        }
        return null;
    }

    private void pressBack() {
        long down=SystemClock.uptimeMillis();
        require(automation.injectInputEvent(new KeyEvent(down,down,KeyEvent.ACTION_DOWN,KeyEvent.KEYCODE_BACK,0),true),
            "Android refused the Back key down event.");
        require(automation.injectInputEvent(new KeyEvent(down,SystemClock.uptimeMillis(),KeyEvent.ACTION_UP,KeyEvent.KEYCODE_BACK,0),true),
            "Android refused the Back key up event.");
    }

    private void tap(PointF point, long hold) {
        long down=SystemClock.uptimeMillis();
        motion(down,MotionEvent.ACTION_DOWN,new float[]{point.x}, point.y);
        SystemClock.sleep(hold);
        motion(down,MotionEvent.ACTION_UP,new float[]{point.x}, point.y);
    }

    private void pinch(Rect bounds, boolean spread) {
        require(bounds.width() > 100 && bounds.height() > 80, "Editor is too small for a meaningful two-pointer gesture.");
        float x = bounds.exactCenterX(), y = bounds.exactCenterY();
        float near = bounds.width()*0.10f, far = bounds.width()*0.26f;
        float from = spread ? near : far, to = spread ? far : near;
        long down=SystemClock.uptimeMillis();
        motion(down,MotionEvent.ACTION_DOWN,new float[]{x-from},y);
        SystemClock.sleep(35);
        motion(down,MotionEvent.ACTION_POINTER_DOWN | (1 << MotionEvent.ACTION_POINTER_INDEX_SHIFT),
            new float[]{x-from,x+from},y);
        for (int i=1;i<=8;i++) {
            SystemClock.sleep(28);
            float radius=from+(to-from)*i/8;
            motion(down,MotionEvent.ACTION_MOVE,new float[]{x-radius,x+radius},y);
        }
        motion(down,MotionEvent.ACTION_POINTER_UP | (1 << MotionEvent.ACTION_POINTER_INDEX_SHIFT),
            new float[]{x-to,x+to},y);
        motion(down,MotionEvent.ACTION_UP,new float[]{x-to},y);
    }

    private void motion(long down,int action,float[] xs,float y) {
        MotionEvent.PointerProperties[] properties = new MotionEvent.PointerProperties[xs.length];
        MotionEvent.PointerCoords[] coords = new MotionEvent.PointerCoords[xs.length];
        for (int i=0;i<xs.length;i++) {
            properties[i]=new MotionEvent.PointerProperties();
            properties[i].id=i;
            properties[i].toolType=MotionEvent.TOOL_TYPE_FINGER;
            coords[i]=new MotionEvent.PointerCoords();
            coords[i].x=xs[i]; coords[i].y=y; coords[i].pressure=1; coords[i].size=0.1f;
        }
        MotionEvent event = MotionEvent.obtain(down,SystemClock.uptimeMillis(),action,xs.length,properties,coords,
            0,0,1,1,0,0,InputDevice.SOURCE_TOUCHSCREEN,0);
        try {
            require(automation.injectInputEvent(event,true), "Android refused touchscreen event " + action + ".");
        } finally { event.recycle(); }
    }
}
