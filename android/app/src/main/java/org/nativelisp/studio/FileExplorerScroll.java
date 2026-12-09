package org.nativelisp.studio;

import android.content.Context;
import android.view.View;
import android.view.ViewTreeObserver;
import android.widget.ScrollView;
import java.util.Map;

/** Restores the Android viewport after LAXIS inserts or removes a folder's rows. */
final class FileExplorerScroll extends ScrollView {
    private final Map<String,View> folders;

    FileExplorerScroll(Context context,Map<String,View> folders){
        super(context);
        this.folders=folders;
    }

    static final class Anchor {
        final String path;
        final int scrollY;
        final Integer rowOffset;

        Anchor(String path,int scrollY,Integer rowOffset){
            this.path=path;
            this.scrollY=scrollY;
            this.rowOffset=rowOffset;
        }
    }

    Anchor capture(String path){
        View row=folders.get(path);
        int y=getScrollY();
        return new Anchor(path,y,row==null?null:row.getTop()-y);
    }

    void restoreBeforeDraw(Anchor anchor){
        ViewTreeObserver observer=getViewTreeObserver();
        observer.addOnPreDrawListener(new ViewTreeObserver.OnPreDrawListener(){
            @Override public boolean onPreDraw(){
                if(observer.isAlive())observer.removeOnPreDrawListener(this);
                if(!isAttachedToWindow())return true;
                View row=folders.get(anchor.path);
                int y=row==null||anchor.rowOffset==null?anchor.scrollY:row.getTop()-anchor.rowOffset;
                // ScrollView clamps to the shorter content on collapse, rather than adding blank space.
                scrollTo(0,y);
                return true;
            }
        });
    }
}
