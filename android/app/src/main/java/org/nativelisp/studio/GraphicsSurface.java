package org.nativelisp.studio;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.View;

class GraphicsSurface extends View {
    private Bitmap bitmap;
    private String[] buttons = new String[0];
    private final Paint paint = new Paint(3);
    private final RectF area = new RectF();

    GraphicsSurface(Context context) {
        super(context);
        setBackgroundColor(Color.rgb(12, 15, 20));
        setClickable(true);
    }

    void update(int[] frame, String[] labels) {
        if (bitmap != null) { bitmap.recycle(); bitmap = null; }
        if (frame != null && frame.length >= 2) {
            bitmap = Bitmap.createBitmap(frame[0], frame[1], Bitmap.Config.ARGB_8888);
            bitmap.setPixels(frame, 2, frame[0], 0, 0, frame[0], frame[1]);
        }
        buttons = labels == null ? new String[0] : labels;
        layoutImage();
        invalidate();
    }

    boolean hasFrame() { return bitmap != null; }
    int frameWidth() { return bitmap.getWidth(); }
    int frameHeight() { return bitmap.getHeight(); }
    int logicalX(float x) { return (int)Math.floor((x-area.left)*frameWidth()/area.width()); }
    int logicalY(float y) { return (int)Math.floor((y-area.top)*frameHeight()/area.height()); }
    int viewX(int x) { return Math.round(area.left+(x+0.5f)*area.width()/frameWidth()); }
    int viewY(int y) { return Math.round(area.top+(y+0.5f)*area.height()/frameHeight()); }

    private void layoutImage() {
        if (bitmap == null) { area.setEmpty(); return; }
        float scale = Math.min((float)getWidth()/frameWidth(), (float)getHeight()/frameHeight());
        float w=frameWidth()*scale, h=frameHeight()*scale;
        area.set((getWidth()-w)/2,(getHeight()-h)/2,(getWidth()+w)/2,(getHeight()+h)/2);
    }

    @Override protected void onSizeChanged(int w,int h,int oldw,int oldh) {
        super.onSizeChanged(w,h,oldw,oldh);
        layoutImage();
    }

    @Override protected void onDraw(Canvas c) {
        super.onDraw(c);
        if (!hasFrame()) return;
        layoutImage();
        float scale=area.width()/frameWidth();
        c.drawBitmap(bitmap,null,area,paint);
        c.save();
        c.clipRect(area);
        c.translate(area.left,area.top);
        c.scale(scale,scale);
        for (int i=0;i+4<buttons.length;i+=5) {
            int x=Integer.parseInt(buttons[i+1]),y=Integer.parseInt(buttons[i+2]);
            int w=Integer.parseInt(buttons[i+3]),h=Integer.parseInt(buttons[i+4]);
            paint.setColor(Color.rgb(45,100,170));
            c.drawRoundRect(x,y,x+w,y+h,5,5,paint);
            paint.setColor(Color.WHITE);
            paint.setTextSize(Math.min(16,h*.6f));
            paint.setTextAlign(Paint.Align.CENTER);
            c.drawText(buttons[i],x+w/2f,y+h/2f-(paint.ascent()+paint.descent())/2,paint);
        }
        c.restore();
    }
}
