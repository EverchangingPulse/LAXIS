# Native Lisp v0.12 — Declarative IDE layout

The installed APK now constructs the workspace from a Native Lisp data document. The runtime, language and Android graphical regression host remain unchanged in purpose. See README-v11.md for previous interface corrections and README-v10.md for language and library documentation.

## Build and install

Keep the original v0.6 directory and signing key. Extract the archive in Termux and run:

```sh
cd ~/native-lisp-v12
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v12-debug.apk
```

Install as an update to preserve the workspace. Version code 14, version name 0.12-preview. No ADB is required. The graphical tests are still launched by `bash scripts/test-graphics-apk.sh`.

## Editing the layout

1. Open the IDE APK. Tap **Layout…** in the recovery strip at the top.
2. Select **Edit layout file**. The editor opens the global workspace file `ide/layout.lisp`.
3. Edit it like a Lisp file. The draft is autosaved when you invoke a command. You can also use Save explicitly.
4. Tap Layout > **Preview draft**. The actual workspace model is rebuilt, but the committed layout is not changed.
5. Tap Layout > **Apply draft** to persist it, or **Discard preview** to reload the committed layout.
6. **Restore default (keep draft)** restores the shipped layout without destroying your edits. The always-visible Layout strip is not part of the customizable tree. It also exposes the File menu and file chooser to recover access to project files.

`ide/layout-active.lisp` is the committed snapshot (not listed in the ordinary file picker). `ide/layout.lisp` is the editable draft. Both are stored in the workspace; applying a layout does not rebuild or resign the APK. Layouts are global to the IDE, not per-project. An IDE clone includes the workspace files and committed layout. Save As exports the draft via Android's Files picker.

## Schema

The file contains exactly one `(layout ...)` object with nine named sections: `root`, `files`, `search`, `settings`, `build`, `debug`, `tests`, `console`, `other`. Each section contains one node. The `root` must contain exactly one unconditional `(part size editor)` node. The other sections control the contents of the sidebar and contextual output controls. The object is read and validated, not passed to `eval`.

| Form | Meaning |
| --- | --- |
| `(row size child ...)` | Left-to-right layout |
| `(col size child ...)` | Top-to-bottom layout |
| `(scroll size child ...)` | Vertical scrolling container |
| `(hscroll size child ...)` | Horizontal scrolling container |
| `(when sidebar child)` / `(when bottom child)` | Show child according to existing visibility state; valid in root only |
| `(nav size "Files")` | Sidebar navigation; valid names Files, Search, Build, Settings |
| `(tab size "Console")` | Output tabs: Console, Problems, Output, Tests, Symbols, Preview, Debug, Profile, Build |
| `(file-tabs size horizontal -112)` | Open-file tab strip, fixed 112dp item width |
| `(file-tabs size vertical -40)` | Vertical open-file tab list, fixed 40dp item height |
| `(part size editor)` | Live editor |
| `(part size preview)` | Live graphical preview, independent of active output tab |
| `(part size panel-body)` | Current output content, including graphical Preview when selected |
| `(part size sidebar)` | Current sidebar section |
| `(part size panel-controls)` | Contextual console/debug/test controls |
| `(button size "panel" "Save" "save" "")` | Button with role, visible text, event name and argument |
| `(label size "muted" "Text")` | Static label |
| `(field size "Search" "search")` | Input field with an existing field event |

Sizes are integer relative weights 1–100 or fixed dimensions -1 to -2048 dp. The size is measured along the parent's primary axis: width in rows, height in columns. Use negative fixed child sizes in the scrolling direction of scroll containers. A weight does not mean an absolute coordinate or percentage of the entire screen: it divides the space left after fixed-size siblings. For example, weights 3 and 7 divide remaining space in a 30:70 ratio. The renderer is Android's existing row/column renderer; absolute coordinates, draggable panels and free-form overlay constraints are not implemented.

Dynamic parts: `title`, `theme`, `mode`, `status`, `panel-toggle`, `file-tabs` (legacy horizontal strip), `path`, `editor`, `sidebar`, `panel-body`, `panel-controls`, `preview`, `project-title`, `file-list`, `search-field`, `search-results`, `build-entry`, `package`. Sidebar and panel-controls references are limited to root/conditional nodes to prevent recursive section expansion. The recovery strip and Android system dialogs are deliberately outside the editable layout. Generated file-list entries retain their existing row style; open-file tab item sizes can be configured explicitly.

Roles: `"panel"`, `"selected"`, `"editor"`, `"heading"`, `"muted"`, `"status"`. Button events are allowlisted existing IDE commands. See `layout-events` in `android/app/src/main/assets/studio.lisp` for the full list. Examples: `"file-menu"`, `"run-mode"`, `"save"`, `"save-all"`, `"choose-mode"`, `"more-menu"`, `"show-tests"`, `"show-debug"`, `"build-project"`, `"layout-edit"`. The field events are `"eval"`, `"debug-break"`, `"debug-watch"`, `"search"`. Button `"$selection"` passes the existing editor selection. Layout editing never executes arbitrary expressions from the descriptor.

## Example: move the explorer to the right

In the root, change the central row to:

```lisp
(row 7
    (col 7
        (file-tabs -40 horizontal -112)
        (part -32 path)
        (part 1 editor))
    (when sidebar (part 3 sidebar)))
```

Or move open-file tabs into their own vertical panel:

```lisp
(row 7
    (file-tabs -100 vertical -44)
    (col 7 (part -32 path) (part 1 editor))
    (when sidebar (part 3 sidebar)))
```

Place an independent preview below or next to the editor using `(part 1 preview)` in a row or column. Move or remove individual `nav` and `tab` nodes to choose which panels are accessible from the layout. Move or duplicate allowed command buttons. Retain the single editor node.

## Verification

Host build: 396 language checks, 20 mobile graphics checks, 173 IDE checks (53 new checks), five CTest suites, and nine JNI checks. Tests exercise tab orientation and order, right-side explorer, independent preview, persistent application, preview rollback, malformed layout rejection, duplicate sections, invalid sizes and events, draft preservation, and recovery after corrupt committed data. Invalid draft input never replaces the committed layout. The reader limits input to 32 KiB and nesting to 128; layout validation limits node nesting to 20.

The IDE UI hierarchy and validation, rendering dispatch, state and persistence orchestration are Native Lisp. Two small native host primitives provide bounded parsing and text type checks. No new Android widget renderer was required. The APK has not been built or tested visually on the host. The layout model is verified; Android measuring/rendering must still be checked on the actual device. A valid but excessively cramped layout can still require reset; the fixed recovery strip is designed for that purpose. This is not a complete free-form layout engine, nor does it complete the remaining compiler/debugger/GPU work.
