package org.nativelisp.studio;

final class LayoutDrop {
    private final String source;
    LayoutDrop(String source){this.source=source;}
    boolean canDropOn(String target){return !source.equals(target);}
    String argument(String target,boolean container,boolean movable,float fraction){
        return "("+source+" "+target+" "+mode(container,movable,fraction)+")";
    }
    private String mode(boolean container,boolean movable,float fraction){
        if(container&&(!movable||(fraction>=0.25f&&fraction<=0.75f)))return "inside";
        return fraction<0.5f?"before":"after";
    }
}
