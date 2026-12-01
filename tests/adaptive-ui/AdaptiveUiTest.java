package org.nativelisp.studio;

public final class AdaptiveUiTest {
    private static int checks;
    private static void check(boolean value){if(!value)throw new AssertionError("Check "+(checks+1));checks++;}
    public static void main(String[] args){
        LayoutDrop drag=new LayoutDrop("(wide 3 2)");
        check(!drag.canDropOn("(wide 3 2)"));
        check(drag.canDropOn("(wide 3 3)"));
        check(drag.argument("(wide 3 3)",true,true,0.1f).endsWith(" before)"));
        check(drag.argument("(wide 3 3)",true,true,0.5f).endsWith(" inside)"));
        check(drag.argument("(wide 3 3)",true,true,0.9f).endsWith(" after)"));
        check(drag.argument("(wide)",true,false,0.9f).endsWith(" inside)"));
        check(drag.argument("(wide 3 3)",false,true,0.5f).endsWith(" after)"));
        WorkspaceViewports viewports=new WorkspaceViewports();
        viewports.save("src/a.lisp","abcdef",2,4,11,45);
        viewports.save("src/b.lisp","abc",1,1,0,9);
        WorkspaceViewports.Position a=viewports.restore("src/a.lisp","abcdef");
        check(a.start==2&&a.end==4&&a.x==11&&a.y==45);
        WorkspaceViewports.Position shortA=viewports.restore("src/a.lisp","a");
        check(shortA.start==1&&shortA.end==1);
        check(viewports.restore("src/b.lisp","abc").y==9);
        check(viewports.restore("src/c.lisp","")==null);
        AppearanceStyle modern=AppearanceStyle.modern();
        check(modern.radius(AppearanceStyle.Element.BUTTON)==12);
        check(modern.radius(AppearanceStyle.Element.TAB)==10);
        check(modern.radius(AppearanceStyle.Element.WINDOW)==14);
        check(AppearanceStyle.classic().buttonRadius==0&&AppearanceStyle.soft().buttonRadius==20);
        AppearanceStyle bounded=new AppearanceStyle(-3,50,12,100,-1,20,true);
        check(bounded.buttonRadius==0&&bounded.tabRadius==24&&bounded.gap==6&&bounded.border==0&&bounded.accent==3&&bounded.underline);
        check(AppearanceStyle.control("hscroll","panel","open")==AppearanceStyle.Element.TAB);
        check(AppearanceStyle.control("row","navigation","panel")==AppearanceStyle.Element.TAB);
        check(AppearanceStyle.control("row","panel","save")==AppearanceStyle.Element.BUTTON);
        check(AppearanceStyle.control("scroll","panel","open")==AppearanceStyle.Element.BUTTON);
        check(modern.accentColor(true)!=modern.accentColor(false));
        check(modern.selectedColor(true)!=bounded.selectedColor(true));
        check(ApkIdentity.label("0.22.2-preview",31).equals("APK 0.22.2-preview (31)"));
        check(ApkIdentity.label(null,42).equals("APK unknown (42)"));
        check(ApkIdentity.header(ApkIdentity.label("custom",99),"legacy").equals("APK custom (99)  ·  legacy"));
        System.out.println(checks+" adaptive Java checks passed");
    }
}
