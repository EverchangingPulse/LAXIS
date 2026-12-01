package org.nativelisp.studio;

import java.util.LinkedHashMap;
import java.util.Map;

final class WorkspaceViewports {
    static final class Position {
        final int start,end,x,y;
        Position(int start,int end,int x,int y){this.start=start;this.end=end;this.x=x;this.y=y;}
    }
    private final Map<String,Position> positions=new LinkedHashMap<String,Position>(32,0.75f,true){
        @Override protected boolean removeEldestEntry(Map.Entry<String,Position> eldest){return size()>256;}
    };
    void save(String file,String text,int start,int end,int x,int y){
        if(file.isEmpty())return;
        positions.put(file,new Position(clamp(start,text.length()),clamp(end,text.length()),Math.max(0,x),Math.max(0,y)));
    }
    Position restore(String file,String text){
        Position p=positions.get(file);if(p==null)return null;
        return new Position(clamp(p.start,text.length()),clamp(p.end,text.length()),p.x,p.y);
    }
    private int clamp(int value,int max){return Math.min(max,Math.max(0,value));}
}
