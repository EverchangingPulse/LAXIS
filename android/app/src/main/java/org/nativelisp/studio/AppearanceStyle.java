package org.nativelisp.studio;

final class AppearanceStyle {
    enum Element { BUTTON, TAB, WINDOW }
    final int buttonRadius, tabRadius, windowRadius, gap, border, accent;
    final boolean underline;

    AppearanceStyle(int buttonRadius,int tabRadius,int windowRadius,int gap,int border,int accent,boolean underline){
        this.buttonRadius=clamp(buttonRadius,0,24);
        this.tabRadius=clamp(tabRadius,0,24);
        this.windowRadius=clamp(windowRadius,0,24);
        this.gap=clamp(gap,0,6);
        this.border=clamp(border,0,2);
        this.accent=clamp(accent,0,3);
        this.underline=underline;
    }
    static AppearanceStyle modern(){return new AppearanceStyle(12,10,14,3,1,0,false);}
    static AppearanceStyle classic(){return new AppearanceStyle(0,0,0,0,1,0,false);}
    static AppearanceStyle soft(){return new AppearanceStyle(20,18,20,4,0,0,false);}
    private static int clamp(int value,int min,int max){return Math.max(min,Math.min(max,value));}
    int radius(Element element){switch(element){case TAB:return tabRadius;case WINDOW:return windowRadius;default:return buttonRadius;}}
    static Element control(String parentKind,String parentRole,String event){
        if(parentRole.equals("navigation")||parentRole.equals("activity-rail")||parentKind.equals("hscroll")&&(event.equals("open")||event.equals("panel")||event.equals("toggle-sidebar"))||event.equals("toggle-sidebar"))return Element.TAB;
        return Element.BUTTON;
    }
    int accentColor(boolean dark){return (dark?new int[]{0xff93c5fd,0xff86efac,0xffc4b5fd,0xfffcd34d}:new int[]{0xff245bc8,0xff166534,0xff6d28d9,0xff92400e})[accent];}
    int selectedColor(boolean dark){return (dark?new int[]{0xff274363,0xff214b3a,0xff463662,0xff514324}:new int[]{0xffdbe9ff,0xffdcfce7,0xffede9fe,0xfffef3c7})[accent];}
    String summary(){return "Buttons "+buttonRadius+" dp · tabs "+tabRadius+" dp · windows "+windowRadius+" dp · spacing "+gap+" dp";}
}
