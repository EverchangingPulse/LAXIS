package org.nativelisp.studio;

import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.MotionEvent;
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

    // Android display adapter for the native LAXIS frame wire. The owner
    // determines frame contents and button order; Java just bounds and draws.
    static final class LinkedFrame {
        final int[] pixels;
        final String[] labels;

        private final long epoch, generation;

        private LinkedFrame(int[] pixels, String[] labels, long epoch, long generation) {
            this.pixels = pixels;
            this.labels = labels;
            this.epoch = epoch;
            this.generation = generation;
        }

        boolean acceptsTouch() { return epoch > 0 && generation > 0; }

        byte[] touchPacket(int action, int x, int y) {
            if (!acceptsTouch() || (action != MotionEvent.ACTION_DOWN &&
                    action != MotionEvent.ACTION_UP && action != MotionEvent.ACTION_CANCEL)) return null;
            return java.nio.ByteBuffer.allocate(56).order(java.nio.ByteOrder.LITTLE_ENDIAN)
                    .putLong(1).putLong(epoch).putLong(generation).putLong(1)
                    .putLong(action).putLong(x).putLong(y).array();
        }

        byte[] keyPacket(boolean down, int codePoint) {
            if (!acceptsTouch() || !Character.isValidCodePoint(codePoint) ||
                    Character.isISOControl(codePoint) ||
                    (codePoint >= Character.MIN_SURROGATE && codePoint <= Character.MAX_SURROGATE))
                return null;
            // Each physical key produces one scalar, at most four UTF-8 bytes.
            byte[] key = new String(Character.toChars(codePoint))
                    .getBytes(java.nio.charset.StandardCharsets.UTF_8);
            return java.nio.ByteBuffer.allocate(56 + key.length).order(java.nio.ByteOrder.LITTLE_ENDIAN)
                    .putLong(1).putLong(epoch).putLong(generation).putLong(2)
                    .putLong(down ? 1 : 0).putLong(0).putLong(key.length).put(key).array();
        }

        static LinkedFrame decode(byte[] bytes, int used) {
            if (used < 48 || used > bytes.length || (used & 7) != 0) return null;
            java.nio.ByteBuffer wire = java.nio.ByteBuffer.wrap(bytes, 0, used)
                    .order(java.nio.ByteOrder.LITTLE_ENDIAN);
            if (wire.getLong() != 1) return null;
            long epoch = wire.getLong(), generation = wire.getLong();
            long words = wire.getLong(), count = wire.getLong();
            int width = wire.getInt(), height = wire.getInt();
            if (width < 1 || width > 4096 || height < 1 || height > 4096 ||
                    words != 2L + width * height || count < 0 ||
                    count > (used - 40) / 296) return null;
            int buttonStart = 40 + (((int) words * 4 + 7) & ~7);
            if (buttonStart + count * 296 != used) return null;
            int[] frame = new int[(int) words];
            frame[0] = width;
            frame[1] = height;
            wire.asIntBuffer().get(frame, 2, frame.length - 2);
            String[] labels = new String[(int) count * 5];
            for (int i = 0; i < count; i++) {
                int row = buttonStart + i * 296;
                long x = wire.getLong(row), y = wire.getLong(row + 8);
                long w = wire.getLong(row + 16), h = wire.getLong(row + 24);
                long size = wire.getLong(row + 32);
                if (size < 0 || size > 256 || x < -32767 || x > 32767 ||
                        y < -32767 || y > 32767 || w < 1 || w > 4096 || h < 1 || h > 4096)
                    return null;
                int first = i * 5;
                labels[first] = new String(bytes, row + 40, (int) size, java.nio.charset.StandardCharsets.UTF_8);
                labels[first + 1] = Long.toString(x);
                labels[first + 2] = Long.toString(y);
                labels[first + 3] = Long.toString(w);
                labels[first + 4] = Long.toString(h);
            }
            return new LinkedFrame(frame, labels, epoch, generation);
        }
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
