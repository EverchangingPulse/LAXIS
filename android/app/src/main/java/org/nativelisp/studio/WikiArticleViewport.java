package org.nativelisp.studio;

import android.content.Context;
import android.text.Layout;
import android.view.MotionEvent;
import android.widget.ScrollView;
import android.widget.TextView;

/** Android-only scroll and font sizing for the same LAXIS-rendered article. */
final class WikiArticleViewport extends ScrollView {
    interface FontPreference { void update(float sizeSp); }

    private final TextView article;
    private final PinchTextGesture gesture=new PinchTextGesture(this);
    private final FontPreference fontPreference;
    private float sizeSp, fractionalScroll;
    private int anchorOffset=-1;
    private float anchorLineFraction, anchorFocusY;

    WikiArticleViewport(Context context,TextView article,float initialSize,FontPreference fontPreference){
        super(context);
        this.article=article; this.fontPreference=fontPreference;
        sizeSp=initialSize;article.setTextSize(sizeSp);
        addView(article,new LayoutParams(-1,-2));
    }

    @Override public boolean dispatchTouchEvent(MotionEvent event){
        if(gesture.consume(event,this::forwardTouch,this::changeViewport))return true;
        return super.dispatchTouchEvent(event);
    }

    private void forwardTouch(MotionEvent event){super.dispatchTouchEvent(event);}

    private void changeViewport(TwoFingerMotion.Delta delta){
        float next=TwoFingerMotion.resized(sizeSp,delta.factor,10f,36f);
        if(next!=sizeSp){
            if(anchorOffset<0)captureAnchor(delta.yBefore);
            anchorFocusY=delta.yAfter;
            sizeSp=next;article.setTextSize(sizeSp);fontPreference.update(sizeSp);
        }else if(anchorOffset>=0)anchorFocusY=delta.yAfter;
        else {
            // Keep subpixel movement until it accumulates to a whole pixel.
            float scroll=delta.yBefore-delta.yAfter+fractionalScroll;
            int pixels=(int)scroll;fractionalScroll=scroll-pixels;
            if(pixels!=0)scrollBy(0,pixels);
        }
    }

    private void captureAnchor(float focusY){
        Layout layout=article.getLayout();
        if(layout==null||layout.getLineCount()==0)return;
        float within=getScrollY()+focusY-article.getTop()-article.getTotalPaddingTop();
        int line=layout.getLineForVertical((int)within);
        anchorOffset=layout.getLineStart(line);
        int height=layout.getLineBottom(line)-layout.getLineTop(line);
        anchorLineFraction=height<=0?0:Math.max(0,Math.min(1,(within-layout.getLineTop(line))/height));
        fractionalScroll=0;
    }

    @Override protected void onLayout(boolean changed,int left,int top,int right,int bottom){
        super.onLayout(changed,left,top,right,bottom);
        if(anchorOffset<0)return;
        Layout layout=article.getLayout();
        if(layout!=null&&layout.getLineCount()>0){
            int line=layout.getLineForOffset(Math.min(anchorOffset,article.length()));
            int height=layout.getLineBottom(line)-layout.getLineTop(line);
            float within=layout.getLineTop(line)+anchorLineFraction*height;
            int destination=Math.round(article.getTop()+article.getTotalPaddingTop()+within-anchorFocusY);
            scrollTo(0,destination);
        }
        anchorOffset=-1;
    }
}
