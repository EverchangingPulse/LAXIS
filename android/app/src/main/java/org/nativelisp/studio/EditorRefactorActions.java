package org.nativelisp.studio;

import android.view.ActionMode;
import android.view.Menu;
import android.view.MenuItem;
import android.widget.EditText;
import java.util.function.Predicate;

/** Adds Studio commands to Android's existing floating text-selection menu. */
final class EditorRefactorActions implements ActionMode.Callback {
    enum Kind {
        FUNCTION("Extract function…"), METHOD("Extract method…"),
        CLASS("Extract class…"), MOVE("Move entity to new file…"),
        RENAME("Rename symbol…"), USAGES("Find usages"), DEFINITION("Go to definition"),
        SIGNATURE("Change signature…"), INLINE("Inline binding or function…"), MACRO("Expand macro here"),
        DELETE("Safe delete…"), INSPECT("Inspect code"), HIERARCHY("Call hierarchy"),
        STRUCTURE("Structural search…"), IMPLEMENTATIONS("Go to implementations");

        final String label;
        Kind(String label){this.label=label;}
    }
    interface Launch { void begin(Kind kind, String source, int start, int end); }

    private static final int GROUP=0x4c415800;
    private final EditText editor;
    private final Predicate<Kind> available;
    private final Launch launch;

    EditorRefactorActions(EditText editor, Predicate<Kind> available, Launch launch) {
        this.editor=editor; this.available=available; this.launch=launch;
    }

    private boolean update(Menu menu){
        final int a=editor.getSelectionStart(), b=editor.getSelectionEnd();
        final boolean selected=a>=0&&b>=0&&a!=b;
        boolean changed=false;
        for(Kind kind:Kind.values()){
            int id=GROUP+1+kind.ordinal();
            MenuItem existing=menu.findItem(id);
            if(selected&&available.test(kind)){
                if(existing==null){
                    menu.add(GROUP,id,100+kind.ordinal(),kind.label)
                        .setShowAsAction(MenuItem.SHOW_AS_ACTION_IF_ROOM);
                    changed=true;
                }
            }else if(existing!=null){
                menu.removeItem(id);
                changed=true;
            }
        }
        return changed;
    }

    @Override public boolean onCreateActionMode(ActionMode mode, Menu menu){
        update(menu);
        return true; // Keep Android's normal cut/copy/paste/selection actions.
    }

    @Override public boolean onPrepareActionMode(ActionMode mode, Menu menu){return update(menu);}

    @Override public boolean onActionItemClicked(ActionMode mode, MenuItem item){
        if(item.getGroupId()!=GROUP)return false;
        int offset=item.getItemId()-GROUP-1;
        if(offset<0||offset>=Kind.values().length)return false;
        Kind kind=Kind.values()[offset];
        int a=editor.getSelectionStart(), b=editor.getSelectionEnd();
        String source=editor.getText().toString();
        if(a>=0&&b>=0&&a!=b&&Math.max(a,b)<=source.length()&&available.test(kind)){
            // Snapshot before ActionMode.finish(), which can clear the selection.
            mode.finish();
            launch.begin(kind,source,Math.min(a,b),Math.max(a,b));
        }
        return true;
    }

    @Override public void onDestroyActionMode(ActionMode mode){}
}
