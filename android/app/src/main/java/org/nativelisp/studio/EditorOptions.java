package org.nativelisp.studio;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Typeface;
import android.text.Editable;
import android.text.SpannableString;
import android.text.Spanned;
import android.text.TextWatcher;
import android.text.style.ForegroundColorSpan;
import android.view.View;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.CheckBox;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.Spinner;
import android.widget.TextView;

/** Android view and persistence for editor presentation and input preferences. */
final class EditorOptions {
    private static final String[] INDENT_NAMES = {"2 spaces", "4 spaces", "Tab"};
    private static final String[] INDENT_KEYS = {"spaces2", "spaces4", "tab"};
    private static final String[] PALETTE_NAMES = {"Spectrum", "Ocean", "Orchid", "Custom", "No coloring"};

    static SharedPreferences preferences(Context context) {
        return context.getSharedPreferences("laxis-editor-options", Context.MODE_PRIVATE);
    }

    static boolean autoIndent(Context context) {
        return preferences(context).getBoolean("autoIndent", true);
    }

    static boolean liveDiagnostics(Context context) {
        return preferences(context).getBoolean("liveDiagnostics", true);
    }
    static boolean inlineHints(Context context) {
        return preferences(context).getBoolean("inlineHints", false);
    }

    static String indentUnit(Context context) {
        String unit = preferences(context).getString("indentUnit", "spaces2");
        if ("tab".equals(unit)) return "\t";
        return "spaces4".equals(unit) ? "    " : "  ";
    }

    private static String key(boolean dark) { return dark ? "brackets.dark" : "brackets.light"; }
    private static int background(boolean dark) { return dark ? DelimiterPalette.DARK_BACKGROUND : DelimiterPalette.LIGHT_BACKGROUND; }

    static int[] delimiterPalette(Context context, boolean dark) {
        SharedPreferences prefs = preferences(context);
        String key = key(dark);
        int preset = prefs.getInt(key, DelimiterPalette.SPECTRUM);
        int[] colors = DelimiterPalette.preset(dark, preset);
        if (preset == DelimiterPalette.CUSTOM) {
            for (int i = 0; i < colors.length; i++) {
                int color = prefs.getInt(key + "." + i, colors[i]) | 0xff000000;
                if (DelimiterPalette.readable(color, background(dark))) colors[i] = color;
            }
        }
        return colors;
    }

    static void show(Activity activity, Runnable onApply) {
        SharedPreferences prefs = preferences(activity);
        LinearLayout form = column(activity);
        int margin = Math.round(16 * activity.getResources().getDisplayMetrics().density);
        form.setPadding(margin, 0, margin, margin);
        CheckBox indentation = new CheckBox(activity);
        indentation.setText("Auto-indent when pressing Enter");
        indentation.setChecked(autoIndent(activity));
        form.addView(indentation);
        CheckBox diagnostics = new CheckBox(activity);
        diagnostics.setText("Live parser, type and call diagnostics");
        diagnostics.setChecked(liveDiagnostics(activity));
        form.addView(diagnostics);
        CheckBox hints = new CheckBox(activity);
        hints.setText("Inline code suggestions");
        hints.setChecked(inlineHints(activity));
        form.addView(hints);
        TextView indentLabel = heading(activity, form, "Indentation per nesting level");
        Spinner indent = spinner(activity, INDENT_NAMES);
        indentLabel.setLabelFor(indent.getId());
        String current = prefs.getString("indentUnit", "spaces2");
        for (int i = 0; i < INDENT_KEYS.length; i++) if (INDENT_KEYS[i].equals(current)) indent.setSelection(i);
        indent.setEnabled(indentation.isChecked());
        indentation.setOnCheckedChangeListener((control, enabled) -> indent.setEnabled(enabled));
        form.addView(indent);
        PaletteSection light = new PaletteSection(activity, form, prefs, false);
        PaletteSection dark = new PaletteSection(activity, form, prefs, true);
        ScrollView scroll = new ScrollView(activity);
        scroll.addView(form);
        AlertDialog dialog = new AlertDialog.Builder(activity)
            .setTitle("Editor options")
            .setView(scroll).setNegativeButton("Cancel", null)
            .setPositiveButton("Apply", null).create();
        dialog.setOnShowListener(ignored -> dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(v -> {
            SharedPreferences.Editor changes = prefs.edit();
            if (!light.stage(changes) || !dark.stage(changes)) return;
            changes.putBoolean("autoIndent", indentation.isChecked());
            changes.putBoolean("liveDiagnostics", diagnostics.isChecked());
            changes.putBoolean("inlineHints", hints.isChecked());
            changes.putString("indentUnit", INDENT_KEYS[indent.getSelectedItemPosition()]);
            changes.apply();
            dialog.dismiss();
            onApply.run();
        }));
        dialog.show();
    }

    private static final class PaletteSection {
        final boolean dark;
        final Spinner palette;
        final LinearLayout custom;
        final EditText[] fields = new EditText[DelimiterPalette.CYCLE];
        final TextView preview;

        PaletteSection(Activity activity, LinearLayout form, SharedPreferences prefs, boolean dark) {
            this.dark = dark;
            TextView title = heading(activity, form, dark ? "Dark theme bracket colors" : "Light theme bracket colors");
            palette = spinner(activity, PALETTE_NAMES);
            title.setLabelFor(palette.getId());
            int choice = prefs.getInt(key(dark), DelimiterPalette.SPECTRUM);
            palette.setSelection(choice >= 0 && choice < PALETTE_NAMES.length ? choice : DelimiterPalette.SPECTRUM);
            form.addView(palette);
            preview = new TextView(activity);
            preview.setTypeface(Typeface.MONOSPACE);
            preview.setTextSize(24);
            preview.setTextColor(dark ? 0xffe1e7ef : 0xff263347);
            preview.setGravity(android.view.Gravity.CENTER);
            preview.setBackgroundColor(background(dark));
            preview.setContentDescription("Four example delimiter depths");
            form.addView(preview, new LinearLayout.LayoutParams(-1, -2));
            custom = column(activity);
            form.addView(custom);
            int[] defaults = DelimiterPalette.preset(dark, DelimiterPalette.SPECTRUM);
            for (int i = 0; i < fields.length; i++) {
                EditText field = new EditText(activity);
                fields[i] = field;
                field.setId(View.generateViewId());
                field.setSingleLine(true);
                field.setTypeface(Typeface.MONOSPACE);
                field.setInputType(android.text.InputType.TYPE_CLASS_TEXT | android.text.InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);
                field.setText(DelimiterPalette.hex(prefs.getInt(key(dark) + "." + i, defaults[i])));
                TextView label = heading(activity, custom, "Depth " + (i + 1) + " color (#RRGGBB)");
                label.setLabelFor(field.getId());
                custom.addView(field);
                field.addTextChangedListener(new TextWatcher() {
                    public void beforeTextChanged(CharSequence s, int start, int count, int after) {}
                    public void onTextChanged(CharSequence s, int start, int before, int count) {}
                    public void afterTextChanged(Editable s) { field.setError(null); refresh(); }
                });
            }
            palette.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
                public void onItemSelected(AdapterView<?> parent, View view, int pos, long id) { refresh(); }
                public void onNothingSelected(AdapterView<?> parent) {}
            });
            refresh();
        }

        private void refresh() {
            int choice = palette.getSelectedItemPosition();
            custom.setVisibility(choice == DelimiterPalette.CUSTOM ? View.VISIBLE : View.GONE);
            int[] colors = DelimiterPalette.preset(dark, choice);
            if (choice == DelimiterPalette.CUSTOM) {
                for (int i = 0; i < fields.length; i++) {
                    try {
                        int color = DelimiterPalette.parse(fields[i].getText().toString());
                        if (DelimiterPalette.readable(color, background(dark))) colors[i] = color;
                    } catch (IllegalArgumentException ignored) {}
                }
            }
            SpannableString sample = new SpannableString("([([])])");
            if (colors != null) {
                for (int i = 0; i < sample.length(); i++) {
                    int depth = Math.min(i, sample.length() - 1 - i);
                    sample.setSpan(new ForegroundColorSpan(colors[depth]), i, i + 1, Spanned.SPAN_EXCLUSIVE_EXCLUSIVE);
                }
            }
            preview.setText(sample);
        }

        boolean stage(SharedPreferences.Editor changes) {
            int choice = palette.getSelectedItemPosition();
            if (choice == DelimiterPalette.CUSTOM) {
                int[] customColors = new int[fields.length];
                for (int i = 0; i < fields.length; i++) {
                    EditText field = fields[i];
                    try {
                        int color = DelimiterPalette.parse(field.getText().toString());
                        if (!DelimiterPalette.readable(color, background(dark))) {
                            throw new IllegalArgumentException("Pick a color with more contrast against this theme.");
                        }
                        customColors[i] = color;
                    } catch (IllegalArgumentException invalid) {
                        field.setError(invalid.getMessage());
                        field.requestFocus();
                        return false;
                    }
                }
                for (int i = 0; i < customColors.length; i++) changes.putInt(key(dark) + "." + i, customColors[i]);
            }
            changes.putInt(key(dark), choice);
            return true;
        }
    }

    private static LinearLayout column(Activity activity) {
        LinearLayout layout = new LinearLayout(activity);
        layout.setOrientation(LinearLayout.VERTICAL);
        return layout;
    }

    private static TextView heading(Activity activity, LinearLayout container, String label) {
        TextView field = new TextView(activity);
        field.setText(label);
        container.addView(field);
        return field;
    }

    private static Spinner spinner(Activity activity, String[] choices) {
        Spinner control = new Spinner(activity);
        control.setId(View.generateViewId());
        ArrayAdapter<String> rows = new ArrayAdapter<>(activity, android.R.layout.simple_spinner_item, choices);
        rows.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        control.setAdapter(rows);
        return control;
    }

    private EditorOptions() {}
}
