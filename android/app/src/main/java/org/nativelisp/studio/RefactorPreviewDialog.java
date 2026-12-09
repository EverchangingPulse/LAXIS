package org.nativelisp.studio;

import android.app.Activity;
import android.app.AlertDialog;
import android.graphics.Typeface;
import android.widget.ScrollView;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Toast;
import java.util.function.BooleanSupplier;

/** Preview computed edits, then verify the source/project lease again before Apply. */
final class RefactorPreviewDialog {
    interface Apply { void run() throws Exception; }

    static void show(Activity activity,String title,String exactDiff,boolean complete,
                     BooleanSupplier current,Apply apply){
        ScrollView container=new ScrollView(activity);
        TextView text=new TextView(activity);
        int padding=(int)(14*activity.getResources().getDisplayMetrics().density);
        text.setPadding(padding,padding,padding,padding);
        text.setTypeface(Typeface.MONOSPACE);
        text.setTextIsSelectable(true);
        text.setText(exactDiff);
        container.addView(text);
        AlertDialog.Builder builder=new AlertDialog.Builder(activity)
            .setTitle(title).setView(container).setNegativeButton("Cancel",null);
        if(complete)builder.setPositiveButton("Apply",null);
        AlertDialog dialog=builder.create();
        dialog.show();
        if(!complete)return;
        dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(v->{
            if(!current.getAsBoolean()){
                Toast.makeText(activity,"Source changed. Select the expression again.",Toast.LENGTH_LONG).show();
                dialog.dismiss();
                return;
            }
            try{
                apply.run();
                dialog.dismiss();
            }catch(Exception e){
                String message=e.getMessage();
                Toast.makeText(activity,message==null?"Could not apply the refactor":message,Toast.LENGTH_LONG).show();
            }
        });
    }

    static void showMacro(Activity activity,String before,String after){
        ScrollView scroll=new ScrollView(activity);
        LinearLayout panes=new LinearLayout(activity);
        boolean wide=activity.getResources().getConfiguration().screenWidthDp>=600;
        panes.setOrientation(wide?LinearLayout.HORIZONTAL:LinearLayout.VERTICAL);
        for(String[] pane:new String[][]{{"Selected form",before},{"One-step expansion",after}}){
            LinearLayout block=new LinearLayout(activity);
            block.setOrientation(LinearLayout.VERTICAL);
            int pad=(int)(14*activity.getResources().getDisplayMetrics().density);
            block.setPadding(pad,pad,pad,pad);
            TextView label=new TextView(activity);
            label.setText(pane[0]);
            label.setTypeface(null,Typeface.BOLD);
            TextView code=new TextView(activity);
            code.setText(pane[1]);
            code.setTypeface(Typeface.MONOSPACE);
            code.setTextIsSelectable(true);
            block.addView(label,new LinearLayout.LayoutParams(-1,-2));
            block.addView(code,new LinearLayout.LayoutParams(-1,-2));
            panes.addView(block,wide?new LinearLayout.LayoutParams(0,-2,1):new LinearLayout.LayoutParams(-1,-2));
        }
        scroll.addView(panes);
        new AlertDialog.Builder(activity).setTitle("Expand macro").setView(scroll).setPositiveButton("Close",null).show();
    }

    private RefactorPreviewDialog(){}
}
