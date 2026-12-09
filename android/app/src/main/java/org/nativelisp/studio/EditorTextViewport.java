package org.nativelisp.studio;

import android.text.Layout;
import android.widget.TextView;

/** Resize the native text widget without replacing its text, caret or selection. */
final class EditorTextViewport {
    private static final float DEFAULT_SP=13f, MIN_SP=9f, MAX_SP=28f;
    private final TextView editor,gutter,blame;
    interface FontPreference { void update(float sizeSp); }
    private final FontPreference fontPreference;
    private final int gutterWidth;
    private float sizeSp, nextX, nextY;
    private boolean waitingForLayout;

    EditorTextViewport(TextView editor,TextView gutter,TextView blame,float initialSize,FontPreference fontPreference){
        this.editor=editor;this.gutter=gutter;this.blame=blame;this.fontPreference=fontPreference;
        gutterWidth=gutter.getLayoutParams().width;
        applySize(initialSize);
    }

    private void applySize(float next){
        sizeSp=next;
        editor.setTextSize(sizeSp);gutter.setTextSize(sizeSp);
        if(blame!=null)blame.setTextSize(sizeSp);
        // Keep enough room for the line numbers and Git markers at larger sizes.
        int width=Math.max(gutterWidth,Math.round(gutterWidth*sizeSp/DEFAULT_SP));
        if(gutter.getLayoutParams().width!=width){
            android.view.ViewGroup.LayoutParams params=gutter.getLayoutParams();
            params.width=width;gutter.setLayoutParams(params);
        }
    }

    void change(TwoFingerMotion.Delta move){
        float next=TwoFingerMotion.resized(sizeSp,move.factor,MIN_SP,MAX_SP);
        float rate=next/sizeSp;
        if(!waitingForLayout){
            nextX=editor.getScrollX();nextY=editor.getScrollY();
        }
        nextX=shift(nextX,move.xBefore,move.xAfter,editor.getTotalPaddingLeft(),rate);
        nextY=shift(nextY,move.yBefore,move.yAfter,editor.getTotalPaddingTop(),rate);
        if(next!=sizeSp){
            waitingForLayout=true;
            applySize(next);
            fontPreference.update(next);
        }else if(!waitingForLayout)applyScroll();
    }

    private static float shift(float scroll,float before,float after,int padding,float rate){
        // Keep the content beneath the two-finger focal point when panning
        // or scaling. Repeated MOVE events may arrive before Android reflows.
        return (scroll+before-padding)*rate-after+padding;
    }

    void afterLayout(){
        if(waitingForLayout){waitingForLayout=false;applyScroll();}
    }

    private void applyScroll(){
        Layout layout=editor.getLayout();
        if(layout==null)return;
        int contentHeight=layout.getHeight()+editor.getTotalPaddingTop()+editor.getTotalPaddingBottom();
        int maxY=Math.max(0,contentHeight-editor.getHeight());
        int y=Math.max(0,Math.min(maxY,Math.round(nextY)));
        int first=layout.getLineForVertical(y);
        int last=layout.getLineForVertical(y+editor.getHeight());
        float widest=0;
        for(int i=first;i<=last;i++)widest=Math.max(widest,layout.getLineMax(i));
        int contentWidth=(int)Math.ceil(widest)+editor.getTotalPaddingLeft()+editor.getTotalPaddingRight();
        int maxX=Math.max(0,contentWidth-editor.getWidth());
        int x=Math.max(0,Math.min(maxX,Math.round(nextX)));
        editor.scrollTo(x,y);
    }
}
