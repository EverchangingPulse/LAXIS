package org.nativelisp.studio;

import android.app.Activity;
import android.app.AlertDialog;
import android.view.Gravity;
import android.view.View;
import android.widget.*;
import java.util.function.Consumer;
import java.util.function.IntUnaryOperator;

final class AppearanceDialog {
    private final Activity activity;
    private final AppearanceStyle initial;
    private final boolean dark;
    private final int bg,panel,toolbar,ink,edge,success;
    private final IntUnaryOperator dp;
    private final Consumer<AppearanceStyle> apply;
    private final Runnable cancel;
    private final String[] names={"Button radius","Tab radius","Window radius","Control spacing","Border width"};
    private final int[] maxima={24,24,24,6,2};
    private final SeekBar[] sliders=new SeekBar[5];
    private final TextView[] captions=new TextView[5];
    private Spinner colors;
    private CheckBox underline;
    private LinearLayout preview;
    private TextView run,save,activeTab,otherTab;

    AppearanceDialog(Activity activity,AppearanceStyle initial,boolean dark,int bg,int panel,int toolbar,int ink,int edge,int success,IntUnaryOperator dp,Consumer<AppearanceStyle> apply,Runnable cancel){
        this.activity=activity;this.initial=initial;this.dark=dark;this.bg=bg;this.panel=panel;this.toolbar=toolbar;this.ink=ink;this.edge=edge;this.success=success;this.dp=dp;this.apply=apply;this.cancel=cancel;
    }
    private int px(int value){return dp.applyAsInt(value);}
    private TextView text(String value){TextView v=new TextView(activity);v.setText(value);v.setTextColor(ink);return v;}
    private LinearLayout column(){LinearLayout v=new LinearLayout(activity);v.setOrientation(LinearLayout.VERTICAL);return v;}
    private TextView sample(LinearLayout row,String title){TextView v=text(title);v.setGravity(Gravity.CENTER);row.addView(v,new LinearLayout.LayoutParams(0,-1,1));return v;}
    private void addPreview(LinearLayout content){
        preview=column();preview.setPadding(px(8),px(8),px(8),px(8));LinearLayout controls=new LinearLayout(activity);LinearLayout tabs=new LinearLayout(activity);
        preview.addView(controls,new LinearLayout.LayoutParams(-1,px(52)));preview.addView(tabs,new LinearLayout.LayoutParams(-1,px(44)));content.addView(preview,new LinearLayout.LayoutParams(-1,-2));
        run=sample(controls,"Run");save=sample(controls,"Save");activeTab=sample(tabs,"layout.lisp");otherTab=sample(tabs,"main.lisp");
    }
    private int[] values(AppearanceStyle style){return new int[]{style.buttonRadius,style.tabRadius,style.windowRadius,style.gap,style.border};}
    private AppearanceStyle draft(){return new AppearanceStyle(sliders[0].getProgress(),sliders[1].getProgress(),sliders[2].getProgress(),sliders[3].getProgress(),sliders[4].getProgress(),colors.getSelectedItemPosition(),underline.isChecked());}
    private void refresh(){
        AppearanceStyle style=draft();for(int i=0;i<sliders.length;i++)captions[i].setText(names[i]+": "+sliders[i].getProgress()+" dp");
        preview.setBackground(StyleDrawables.surface(panel,edge,AppearanceStyle.Element.WINDOW,style,dp));run.setTextColor(success);save.setTextColor(ink);activeTab.setTextColor(style.accentColor(dark));otherTab.setTextColor(ink);
        run.setBackground(StyleDrawables.control(style.selectedColor(dark),toolbar,edge,dark,AppearanceStyle.Element.BUTTON,true,style,dp));save.setBackground(StyleDrawables.control(toolbar,toolbar,edge,dark,AppearanceStyle.Element.BUTTON,false,style,dp));activeTab.setBackground(StyleDrawables.control(style.selectedColor(dark),toolbar,edge,dark,AppearanceStyle.Element.TAB,true,style,dp));otherTab.setBackground(StyleDrawables.control(toolbar,toolbar,edge,dark,AppearanceStyle.Element.TAB,false,style,dp));
        for(TextView v:new TextView[]{run,save,activeTab,otherTab}){LinearLayout.LayoutParams lp=(LinearLayout.LayoutParams)v.getLayoutParams();lp.setMargins(px(style.gap),px(style.gap),px(style.gap),px(style.gap));v.setLayoutParams(lp);}
    }
    private void preset(AppearanceStyle style){int[] next=values(style);for(int i=0;i<next.length;i++)sliders[i].setProgress(next[i]);colors.setSelection(style.accent);underline.setChecked(style.underline);refresh();}
    void show(){
        ScrollView scroll=new ScrollView(activity);LinearLayout content=column();content.setBackgroundColor(bg);content.setPadding(px(16),px(10),px(16),px(10));scroll.addView(content);
        content.addView(text("Changes affect legacy and adaptive layouts. Preview changes before applying."));addPreview(content);
        int[] start=values(initial);for(int i=0;i<sliders.length;i++){captions[i]=text("");content.addView(captions[i]);SeekBar bar=new SeekBar(activity);bar.setMax(maxima[i]);bar.setProgress(start[i]);bar.setContentDescription(names[i]);sliders[i]=bar;content.addView(bar);}
        colors=new Spinner(activity);ArrayAdapter<String> options=new ArrayAdapter<>(activity,android.R.layout.simple_spinner_item,new String[]{"Blue accent","Green accent","Purple accent","Amber accent"});options.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);colors.setAdapter(options);colors.setSelection(initial.accent);content.addView(colors);
        underline=new CheckBox(activity);underline.setText("Underline selected tabs instead of filling them");underline.setTextColor(ink);underline.setChecked(initial.underline);content.addView(underline);
        for(SeekBar bar:sliders)bar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){public void onProgressChanged(SeekBar b,int v,boolean user){refresh();}public void onStartTrackingTouch(SeekBar b){}public void onStopTrackingTouch(SeekBar b){}});
        colors.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener(){public void onItemSelected(AdapterView<?> p,View v,int pos,long id){refresh();}public void onNothingSelected(AdapterView<?> p){}});underline.setOnCheckedChangeListener((v,checked)->refresh());
        LinearLayout presets=new LinearLayout(activity);content.addView(presets);String[] titles={"Modern","Soft","Classic"};AppearanceStyle[] styles={AppearanceStyle.modern(),AppearanceStyle.soft(),AppearanceStyle.classic()};
        for(int i=0;i<titles.length;i++){Button button=new Button(activity);button.setText(titles[i]);presets.addView(button,new LinearLayout.LayoutParams(0,px(48),1));AppearanceStyle style=styles[i];button.setOnClickListener(v->preset(style));}
        refresh();new AlertDialog.Builder(activity).setTitle("Appearance · adapter 22.2").setView(scroll).setNegativeButton("Cancel",(d,w)->cancel.run()).setPositiveButton("Apply",(d,w)->apply.accept(draft())).show();
    }
}
