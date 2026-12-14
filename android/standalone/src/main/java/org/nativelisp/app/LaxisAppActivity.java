package org.nativelisp.app;

import android.app.Activity;
import android.content.Context;
import android.graphics.Insets;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.system.ErrnoException;
import android.system.Os;
import android.system.OsConstants;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.File;
import java.io.FileDescriptor;
import java.io.IOException;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** Small Android presentation host for an exported LAXIS application. */
public final class LaxisAppActivity extends Activity {
    private static final String BOOT = "init";
    private static final String DURABILITY_WARNING =
        "The new state is visible, but Android could not confirm the final disk sync.";
    // All activity instances in this app process share a single state writer.
    // Leaving or rotating the screen won't cancel a user action already accepted.
    private static final ExecutorService WORKER = Executors.newSingleThreadExecutor(job -> {
        Thread thread = new Thread(job, "laxis-standalone-render");
        thread.setDaemon(true);
        return thread;
    });

    private static volatile boolean nativeLoaded;
    private static native long nativeStartLinkedSession();
    private static native long nativeCloseLinkedSession(long handle);
    private static native byte[] nativeRequestLinkedSession(long handle, byte[] event, byte[] argument,
                                                             byte[] previousState);
    private static native byte[] nativeRenderLinked(byte[] event, byte[] argument, byte[] previousState);
    private static native byte[] nativeRender(byte[] source, byte[] event, byte[] argument, byte[] previousState);
    private static native byte[] nativeRenderCompiled(byte[] source, byte[] image, byte[] event, byte[] argument,
                                                       byte[] previousState);

    private static final StandaloneProgramAssets.Renderer RUNTIME =
        StandaloneBuildProfile.LINKED_ONLY ? null : new StandaloneProgramAssets.Renderer() {
        public byte[] source(byte[] code, byte[] event, byte[] argument, byte[] state) {
            return nativeRender(code,event,argument,state);
        }
        public byte[] compiled(byte[] code, byte[] image, byte[] event, byte[] argument, byte[] state) {
            return nativeRenderCompiled(code,image,event,argument,state);
        }
    };

    private final Handler ui = new Handler(Looper.getMainLooper());
    private FrameLayout stage;
    private TextView status;
    private Button retry;
    private NodeView rendered;
    private boolean destroyed, busy, ready;
    private long request;
    // Accessed only by the serial Android worker, including disposal.
    private long linkedSession;
    // Main-thread state only. The worker receives immutable snapshots.
    private StandaloneProgramAssets program;
    private byte[] diskState;

    @Override public void onCreate(Bundle previous) {
        super.onCreate(previous);
        createScreen();
        run(null);
    }

    @Override public void onDestroy() {
        destroyed = true;
        ui.removeCallbacksAndMessages(null);
        if (StandaloneBuildProfile.RETAINED_SESSION) WORKER.execute(this::closeLinkedSession);
        super.onDestroy();
    }

    private void closeLinkedSession() {
        if (StandaloneBuildProfile.RETAINED_SESSION && linkedSession > 0) {
            long status = nativeCloseLinkedSession(linkedSession);
            if (status != 0) status = nativeCloseLinkedSession(linkedSession);
            if (status == 0) linkedSession = 0;
            else android.util.Log.e("LaxisApp", "Standalone session close failed: " + status);
        }
    }

    private byte[] requestLinkedSession(byte[] event, byte[] argument, byte[] state) throws IOException {
        if (StandaloneBuildProfile.RETAINED_SESSION) {
            if (linkedSession <= 0) {
                long handle = nativeStartLinkedSession();
                if (handle <= 0) throw new IOException("Unable to start the LAXIS session: " + handle);
                linkedSession = handle;
            }
            return nativeRequestLinkedSession(linkedSession, event, argument, state);
        }
        throw new IOException("This APK does not have a retained LAXIS session.");
    }

    private void createScreen() {
        FrameLayout window = new FrameLayout(this);
        if (Build.VERSION.SDK_INT >= 30) {
            getWindow().setDecorFitsSystemWindows(false);
            window.setOnApplyWindowInsetsListener((view, insets) -> {
                Insets bars = insets.getInsetsIgnoringVisibility(
                    WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
                view.setPadding(bars.left, bars.top, bars.right, bars.bottom);
                return insets;
            });
        }
        LinearLayout shell = new LinearLayout(this);
        shell.setOrientation(LinearLayout.VERTICAL);
        window.addView(shell, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                                                           ViewGroup.LayoutParams.MATCH_PARENT));
        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        stage = new FrameLayout(this);
        stage.setPadding(dp(20),dp(20),dp(20),dp(16));
        scroll.addView(stage, new ScrollView.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                                                         ViewGroup.LayoutParams.WRAP_CONTENT));
        shell.addView(scroll, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,0,1));

        status = new TextView(this);
        status.setTextAppearance(android.R.style.TextAppearance_Material_Body1);
        status.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);
        status.setPadding(dp(20), dp(8), dp(20), dp(10));
        shell.addView(status, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                                                           ViewGroup.LayoutParams.WRAP_CONTENT));

        retry = new Button(this);
        retry.setAllCaps(false);
        retry.setMinHeight(dp(48));
        retry.setText("Retry");
        retry.setVisibility(View.GONE);
        retry.setOnClickListener(v -> run(null));
        LinearLayout.LayoutParams retryParams = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT,
                                                                                ViewGroup.LayoutParams.WRAP_CONTENT);
        retryParams.gravity = Gravity.CENTER_HORIZONTAL;
        retryParams.bottomMargin = dp(12);
        shell.addView(retry, retryParams);
        setContentView(window);
        if (Build.VERSION.SDK_INT >= 30) window.requestApplyInsets();
    }

    private void showStatus(String text, boolean retryable) {
        status.setText(text);
        status.setVisibility(text.isEmpty() ? View.GONE : View.VISIBLE);
        retry.setVisibility(retryable ? View.VISIBLE : View.GONE);
    }

    private void run(StandaloneModel.Node pressed) {
        if (destroyed || busy || (pressed != null && !ready)) return;
        busy = true;
        final long ticket = ++request;
        final Context context = getApplicationContext();
        final StandaloneProgramAssets programSnapshot = program;
        final byte[] stateSnapshot = diskState;
        if (pressed == null) showStatus("Starting app…", false);
        else {
            // Keep the focused physical button in place while one action
            // settles. A press never races or overwrites another action.
            ui.postDelayed(() -> {
                if (!destroyed && busy && request == ticket) showStatus("Updating…", false);
            }, 200);
        }
        WORKER.execute(() -> {
            try {
                if (!nativeLoaded) {
                    System.loadLibrary("laxis_app");
                    nativeLoaded = true;
                }
                final StandaloneProgramAssets source;
                if (StandaloneBuildProfile.LINKED_ONLY) {
                    source = null;
                } else {
                    source = programSnapshot != null ? programSnapshot :
                        StandaloneProgramAssets.load(new File(context.getApplicationInfo().sourceDir));
                }
                Path files = context.getFilesDir().toPath();
                StandaloneStateStore store = new StandaloneStateStore(files,LaxisAppActivity::syncDirectory);
                byte[] saved = store.read();
                boolean stale = pressed != null && !Arrays.equals(saved, stateSnapshot);
                String event = pressed == null || stale ? BOOT : pressed.event;
                String argument = pressed == null || stale ? "" : pressed.argument;
                byte[] eventBytes = StandaloneModel.bytes(event, 64);
                byte[] argumentBytes = StandaloneModel.bytes(argument, 4096);
                byte[] previousState = saved == null ? new byte[0] : saved;
                byte[] response = StandaloneBuildProfile.RETAINED_SESSION
                    ? requestLinkedSession(eventBytes, argumentBytes, previousState)
                    : StandaloneBuildProfile.LINKED_ONLY
                        ? nativeRenderLinked(eventBytes, argumentBytes, previousState)
                        : source.render(RUNTIME,eventBytes,argumentBytes,previousState);
                StandaloneModel next = StandaloneModel.decode(response);
                StandaloneStateStore.Save outcome = store.save(saved, next.state);
                String notice = stale ? "App state changed in another window. This action was not applied." : "";
                if (outcome == StandaloneStateStore.Save.RENAMED_NOT_SYNCED)
                    notice = notice.isEmpty() ? DURABILITY_WARNING : notice + " " + DURABILITY_WARNING;
                final String message = notice;
                ui.post(() -> publish(ticket, source, next, message));
            } catch (LinkageError unavailable) {
                ui.post(() -> fail(ticket, "This app’s LAXIS runtime is missing or incompatible."));
            } catch (IOException | RuntimeException error) {
                String explanation = error.getMessage();
                final String message = explanation == null || explanation.trim().isEmpty()
                    ? "The app could not complete this action." : explanation;
                ui.post(() -> fail(ticket, message));
            }
        });
    }

    // Android streams may reject directories before passing an FD to fsync.
    // Use the narrow platform file primitive for the durability barrier.
    private static void syncDirectory(Path directory) throws IOException {
        FileDescriptor descriptor = null;
        try {
            descriptor = Os.open(directory.toString(),OsConstants.O_RDONLY |
                OsConstants.O_NOFOLLOW | OsConstants.O_CLOEXEC,0);
            if (!OsConstants.S_ISDIR(Os.fstat(descriptor).st_mode))
                throw new IOException("The app-private data directory changed unexpectedly.");
            Os.fsync(descriptor);
        } catch (ErrnoException problem) {
            throw new IOException("Android could not flush the app data directory.",problem);
        } finally {
            if (descriptor != null) {
                try { Os.close(descriptor); }
                catch (ErrnoException ignored) { /* fsync above determined durability. */ }
            }
        }
    }

    private void publish(long ticket, StandaloneProgramAssets source, StandaloneModel update, String notice) {
        if (destroyed || request != ticket) return;
        busy = false;
        program = source;
        diskState = update.state;
        try {
            if (rendered != null && rendered.sameShape(update.root)) rendered.update(update.root);
            else {
                NodeView newTree = new NodeView(update.root);
                stage.removeAllViews();
                stage.addView(newTree.widget,new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                                                                          ViewGroup.LayoutParams.WRAP_CONTENT));
                rendered = newTree;
            }
            ready = true;
            showStatus(notice, false);
        } catch (RuntimeException renderFailure) {
            ready = false;
            rendered = null;
            stage.removeAllViews();
            showStatus("State was saved, but this screen could not be displayed. Retry to reopen it.", true);
        }
    }

    private void fail(long ticket, String message) {
        if (destroyed || request != ticket) return;
        busy = false;
        showStatus(message, !ready);
    }

    private int dp(int value) { return Math.round(value * getResources().getDisplayMetrics().density); }

    /**
     * Retain views when only text/actions change. A counter update does not
     * replace a focused button or jump the scroller back to the top.
     */
    private final class NodeView {
        final View widget;
        final List<NodeView> children = new ArrayList<>();
        private StandaloneModel.Node node;

        NodeView(StandaloneModel.Node first) {
            node = first;
            switch (first.kind) {
                case COLUMN: {
                    LinearLayout stack = new LinearLayout(LaxisAppActivity.this);
                    stack.setOrientation(LinearLayout.VERTICAL);
                    for (StandaloneModel.Node child : first.children) {
                        NodeView view = new NodeView(child);
                        children.add(view);
                        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(
                            ViewGroup.LayoutParams.MATCH_PARENT,ViewGroup.LayoutParams.WRAP_CONTENT);
                        p.bottomMargin = dp(8);
                        stack.addView(view.widget,p);
                    }
                    widget = stack;
                    break;
                }
                case LABEL: {
                    TextView text = new TextView(LaxisAppActivity.this);
                    text.setTextAppearance(android.R.style.TextAppearance_Material_Subhead);
                    text.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);
                    text.setText(first.text);
                    widget = text;
                    break;
                }
                case BUTTON: {
                    Button button = new Button(LaxisAppActivity.this);
                    button.setAllCaps(false);
                    button.setMinHeight(dp(48));
                    button.setText(first.text);
                    button.setOnClickListener(view -> {
                        if (widgetAttached(view)) run(node);
                    });
                    widget = button;
                    break;
                }
                default: throw new IllegalStateException("Unsupported LAXIS app view.");
            }
        }

        private boolean widgetAttached(View view) {
            return view.isAttachedToWindow() && isInsideStage(view);
        }

        private boolean isInsideStage(View view) {
            for (android.view.ViewParent parent = view.getParent(); parent != null; parent = parent.getParent())
                if (parent == stage) return true;
            return false;
        }

        boolean sameShape(StandaloneModel.Node next) {
            if (node.kind != next.kind || children.size() != next.children.size()) return false;
            for (int i=0;i<children.size();++i)
                if (!children.get(i).sameShape(next.children.get(i))) return false;
            return true;
        }

        void update(StandaloneModel.Node next) {
            if (widget instanceof TextView && !node.text.equals(next.text)) ((TextView) widget).setText(next.text);
            node = next;
            for (int i=0;i<children.size();++i) children.get(i).update(next.children.get(i));
        }
    }
}
