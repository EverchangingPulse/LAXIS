package org.nativelisp.studio;

import android.content.res.ColorStateList;
import android.graphics.Color;
import android.graphics.drawable.Drawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.LayerDrawable;
import android.graphics.drawable.RippleDrawable;
import android.view.Gravity;
import java.util.function.IntUnaryOperator;

final class StyleDrawables {
    private StyleDrawables(){}
    static GradientDrawable surface(int color,int edge,AppearanceStyle.Element element,AppearanceStyle style,IntUnaryOperator dp){
        GradientDrawable shape=new GradientDrawable();shape.setColor(color);
        if(style.border>0)shape.setStroke(dp.applyAsInt(style.border),edge);
        shape.setCornerRadius(dp.applyAsInt(style.radius(element)));return shape;
    }
    static Drawable control(int color,int toolbar,int edge,boolean dark,AppearanceStyle.Element element,boolean active,AppearanceStyle style,IntUnaryOperator dp){return control(color,toolbar,edge,dark,element,active,style,style.accentColor(dark),dp);}
    static Drawable control(int color,int toolbar,int edge,boolean dark,AppearanceStyle.Element element,boolean active,AppearanceStyle style,int accent,IntUnaryOperator dp){
        boolean underlined=active&&element==AppearanceStyle.Element.TAB&&style.underline;
        GradientDrawable base=surface(underlined?toolbar:color,edge,element,style,dp);Drawable content=base;
        if(underlined){
            GradientDrawable line=new GradientDrawable();line.setColor(accent);line.setCornerRadius(dp.applyAsInt(2));
            LayerDrawable layers=new LayerDrawable(new Drawable[]{base,line});layers.setLayerHeight(1,dp.applyAsInt(3));layers.setLayerGravity(1,Gravity.BOTTOM|Gravity.FILL_HORIZONTAL);layers.setLayerInset(1,dp.applyAsInt(5),0,dp.applyAsInt(5),dp.applyAsInt(2));content=layers;
        }
        GradientDrawable mask=new GradientDrawable();mask.setColor(Color.WHITE);mask.setCornerRadius(dp.applyAsInt(style.radius(element)));
        return new RippleDrawable(ColorStateList.valueOf(dark?0x33ffffff:0x22000000),content,mask);
    }
}
