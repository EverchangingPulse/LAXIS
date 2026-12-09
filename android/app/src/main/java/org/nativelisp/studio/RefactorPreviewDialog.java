package org.nativelisp.studio;

import android.app.Activity;
import android.app.AlertDialog;
import android.graphics.Typeface;
import android.widget.ScrollView;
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

    private RefactorPreviewDialog(){}
}
