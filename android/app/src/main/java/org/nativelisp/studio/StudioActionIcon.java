package org.nativelisp.studio;

import android.graphics.Canvas;
import android.graphics.ColorFilter;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.PixelFormat;
import android.graphics.drawable.Drawable;

/** Platform drawing for the icon-and-label controls supplied by the LAXIS layout. */
final class StudioActionIcon extends Drawable {
    private final String label;
    private final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);

    StudioActionIcon(String label,int color,int size){
        this.label=label;
        paint.setColor(color);
        paint.setStrokeWidth(1.7f);
        paint.setStrokeCap(Paint.Cap.ROUND);
        paint.setStrokeJoin(Paint.Join.ROUND);
        setBounds(0,0,size,size);
    }

    @Override public void draw(Canvas canvas){
        int saved=canvas.save();
        canvas.translate(getBounds().left,getBounds().top);
        canvas.scale(getBounds().width()/24f,getBounds().height()/24f);
        Path path=new Path();
        paint.setStyle(Paint.Style.STROKE);
        switch(label){
            case "Git":
                canvas.drawCircle(6,5,2.4f,paint);
                canvas.drawCircle(6,19,2.4f,paint);
                canvas.drawCircle(18,6,2.4f,paint);
                canvas.drawLine(6,7.4f,6,16.6f,paint);
                path.moveTo(6,13);path.cubicTo(16,13,18,11,18,8.4f);
                break;
            case "Search":
                canvas.drawCircle(10,10,5.7f,paint);
                canvas.drawLine(14.5f,14.5f,20,20,paint);
                break;
            case "Tools":
                path.moveTo(21,5);path.lineTo(17,9);path.lineTo(15,7);path.lineTo(19,3);
                path.cubicTo(14,1,9,5,11,10);path.lineTo(4,17);
                path.cubicTo(2,19,5,22,7,20);path.lineTo(14,13);
                path.cubicTo(19,15,23,9,21,5);
                break;
            case "Run":
                paint.setStyle(Paint.Style.FILL);
                path.moveTo(8,4);path.lineTo(20,12);path.lineTo(8,20);path.close();
                break;
            default:
                break;
        }
        canvas.drawPath(path,paint);
        canvas.restoreToCount(saved);
    }

    @Override public void setAlpha(int alpha){paint.setAlpha(alpha);invalidateSelf();}
    @Override public void setColorFilter(ColorFilter filter){paint.setColorFilter(filter);invalidateSelf();}
    @Override public int getOpacity(){return PixelFormat.TRANSLUCENT;}
}
