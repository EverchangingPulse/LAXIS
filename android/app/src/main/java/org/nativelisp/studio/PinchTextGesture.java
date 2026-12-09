package org.nativelisp.studio;

import android.view.MotionEvent;
import android.view.View;
import android.view.ViewParent;
import java.util.function.Consumer;

/** Owns a touch stream after its second contact. Single touches stay with Android. */
final class PinchTextGesture {
    private final View view;
    private final TwoFingerMotion motion=new TwoFingerMotion();
    private int first=-1,second=-1;
    private boolean intercepting;

    PinchTextGesture(View view){this.view=view;}

    boolean consume(MotionEvent event,Consumer<MotionEvent> normal,Consumer<TwoFingerMotion.Delta> onChange){
        switch(event.getActionMasked()){
            case MotionEvent.ACTION_DOWN:
                finish();
                return false;
            case MotionEvent.ACTION_POINTER_DOWN:
                if(!intercepting){
                    intercepting=true;
                    // End the platform widget's active tap, long press, or drag.
                    // A pinch that starts over a Wiki link must never open it.
                    MotionEvent cancel=MotionEvent.obtain(event);
                    cancel.setAction(MotionEvent.ACTION_CANCEL);
                    try{normal.accept(cancel);}finally{cancel.recycle();}
                    askParent(true);
                }
                if(first<0||second<0)choosePair(event,-1);
                return true;
            case MotionEvent.ACTION_MOVE:
                if(!intercepting)return false;
                int a=event.findPointerIndex(first),b=event.findPointerIndex(second);
                if(a<0||b<0)choosePair(event,-1);
                else {
                    TwoFingerMotion.Delta delta=motion.sample(event.getX(a),event.getY(a),event.getX(b),event.getY(b));
                    if(delta!=null)onChange.accept(delta);
                }
                return true;
            case MotionEvent.ACTION_POINTER_UP:
                if(!intercepting)return false;
                int lost=event.getPointerId(event.getActionIndex());
                if(lost==first||lost==second)choosePair(event,event.getActionIndex());
                return true;
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_CANCEL:
                if(!intercepting)return false;
                finish();
                return true;
            default:
                return intercepting;
        }
    }

    private void choosePair(MotionEvent event,int exclude){
        first=second=-1;motion.reset();
        for(int i=0;i<event.getPointerCount();i++){
            if(i==exclude)continue;
            if(first<0)first=event.getPointerId(i);
            else {second=event.getPointerId(i);break;}
        }
        if(second>=0){
            int a=event.findPointerIndex(first),b=event.findPointerIndex(second);
            motion.sample(event.getX(a),event.getY(a),event.getX(b),event.getY(b));
        }
    }

    private void askParent(boolean disallow){
        ViewParent parent=view.getParent();
        if(parent!=null)parent.requestDisallowInterceptTouchEvent(disallow);
    }

    private void finish(){
        if(intercepting)askParent(false);
        intercepting=false;first=second=-1;motion.reset();
    }
}
