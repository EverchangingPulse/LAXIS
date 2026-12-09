package org.nativelisp.studio.releasetest;

import android.inputmethodservice.InputMethodService;
import android.view.View;
import android.view.ViewGroup;
import android.view.inputmethod.InputConnection;
import android.widget.Button;
import android.widget.LinearLayout;

/** A disposable real Android IME, not a call into the target EditText. */
public final class ReleaseIme extends InputMethodService {
    static final String KEY = "Type release marker";
    static final String MARKER = "Z";

    @Override public boolean onEvaluateFullscreenMode() { return false; }
    @Override public boolean onEvaluateInputViewShown() { return true; }

    @Override public View onCreateInputView() {
        LinearLayout panel = new LinearLayout(this);
        panel.setOrientation(LinearLayout.VERTICAL);
        Button key = new Button(this);
        key.setText(KEY);
        key.setContentDescription(KEY);
        key.setOnClickListener(v -> {
            InputConnection connection = getCurrentInputConnection();
            if (connection != null) connection.commitText(MARKER, 1);
        });
        int height = Math.round(120 * getResources().getDisplayMetrics().density);
        panel.addView(key, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, height));
        return panel;
    }
}
