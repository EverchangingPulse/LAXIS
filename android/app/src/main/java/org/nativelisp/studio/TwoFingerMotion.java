package org.nativelisp.studio;

/** Viewport transform independent of Android pointer delivery and text layout. */
final class TwoFingerMotion {
    private static final float MIN_GAP = 8f;
    private float x, y, gap;
    private boolean ready;

    static final class Delta {
        final float factor, xBefore, yBefore, xAfter, yAfter;
        Delta(float factor,float xBefore,float yBefore,float xAfter,float yAfter){
            this.factor=factor;this.xBefore=xBefore;this.yBefore=yBefore;
            this.xAfter=xAfter;this.yAfter=yAfter;
        }
    }

    void reset(){ready=false;}

    Delta sample(float x0,float y0,float x1,float y1){
        float nextX=(x0+x1)*0.5f,nextY=(y0+y1)*0.5f;
        float nextGap=(float)Math.hypot(x1-x0,y1-y0);
        if(!Float.isFinite(nextX)||!Float.isFinite(nextY)||!Float.isFinite(nextGap)){
            reset();return null;
        }
        // While contacts nearly overlap, pan can still work, but division
        // close to zero must not create a large zoom when they separate again.
        float factor=ready&&gap>=MIN_GAP&&nextGap>=MIN_GAP?nextGap/gap:1f;
        Delta change=ready?new Delta(factor,x,y,nextX,nextY):null;
        x=nextX;y=nextY;gap=nextGap;ready=true;
        return change;
    }

    static float resized(float current,float factor,float minimum,float maximum){
        if(!Float.isFinite(factor)||factor<=0)return current;
        return Math.max(minimum,Math.min(maximum,current*factor));
    }
}
