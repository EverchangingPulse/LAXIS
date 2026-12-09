package org.nativelisp.studio;

public final class TwoFingerMotionTest {
    private static void same(float actual,float expected){
        if(!Float.isFinite(actual)||Math.abs(actual-expected)>0.001f)
            throw new AssertionError("Expected "+expected+", got "+actual);
    }

    private static void empty(TwoFingerMotion.Delta result){
        if(result!=null)throw new AssertionError("First motion sample must only establish a baseline");
    }

    public static void main(String[] args) {
        TwoFingerMotion motion=new TwoFingerMotion();
        empty(motion.sample(20,30,40,30));
        TwoFingerMotion.Delta outward=motion.sample(10,30,50,30);
        same(outward.factor,2);
        same(outward.xBefore,30);
        same(outward.xAfter,30);
        same(TwoFingerMotion.resized(14,outward.factor,10,36),28);

        TwoFingerMotion.Delta inward=motion.sample(23,36,43,36);
        same(inward.factor,0.5f);
        same(inward.xAfter-inward.xBefore,3);
        same(inward.yAfter-inward.yBefore,6);
        same(TwoFingerMotion.resized(28,inward.factor,10,36),14);

        TwoFingerMotion.Delta drag=motion.sample(23,41,43,41);
        same(drag.factor,1);
        same(drag.yAfter-drag.yBefore,5);
        same(motion.sample(30,40,31,40).factor,1);
        same(motion.sample(20,40,50,40).factor,1);
        motion.reset();
        empty(motion.sample(300,300,330,300));
        empty(motion.sample(Float.NaN,300,330,300));
        empty(motion.sample(20,30,40,30));

        same(TwoFingerMotion.resized(14,1000,10,36),36);
        same(TwoFingerMotion.resized(14,0.01f,10,36),10);
        same(TwoFingerMotion.resized(14,Float.NaN,10,36),14);
        same(TwoFingerMotion.resized(14,-3,10,36),14);
        System.out.println("PASS: pinch in/out, pan, near-overlap, reset, invalid samples and size bounds");
    }
}
