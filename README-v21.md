# Native Lisp v0.22 — adaptive Studio workspace (preview)

This release continues v0.21, retaining the existing runtime, libraries, build engine and development tools. See `README-v21.md` and earlier release notes.

## Build and install on Termux

```sh
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v22-debug.apk
```

Keep the previous signing key when installing as an update.

## Adaptive IDE

- Compact: below 600 dp, with one full-width workspace and five bottom destinations. Files, Search, Tools and development panels temporarily replace the editor.
- Wide: at least 600 dp, with a left activity rail and independently collapsible explorer and tool docks. The more recently selected dock wins when both cannot fit.
- Expanded: at least 840 dp wide and 480 dp high, with bottom diagnostics and an optional right tool or pinned ChatGPT panel.
- The window dimensions are supplied by the Android adapter; the Lisp runtime and project state remain shared. The editor restores selection and scroll per file. Dock sizes and the optional keyboard accessory are stored in Android preferences.
- Rounded 10 dp surfaces, selected and execution accents, light and dark themes, and contextual menus.
- Tools retains Console, Terminal, Output, Problems, Tests, Debug, Symbols, Preview, Profile, Build, ChatGPT, Settings, Git and Changes.

## Declarative layout and designer

`ide/layout.lisp` retains the legacy `root` and section syntax. A layout may additionally define all three named sections `compact`, `wide`, and `expanded`, each with one unconditional editor or adaptive workspace. The renderer selects the appropriate section when it receives available window dimensions. `when` accepts the new conditions `dock-sidebar`, `dock-right`, `dock-bottom` and `dock-chat`. Existing `part`, `row`, `col`, `scroll`, `hscroll`, `button`, `file-tabs`, `nav`, `tab`, `label` and `field` remain supported. Positive sizes are weights; negative sizes are fixed dp.

The `adaptive-*` parts are reusable native-model components; they are not arbitrary Lisp expressions evaluated from the layout. `ide/layout-designer.lisp` contains the designer implementation. `LayoutMove` and `LayoutResize` command objects share a tree traversal and document validation/preview pipeline. Android uses `LayoutDrop` to encapsulate the drag origin and drop-zone calculation. The visual designer offers the existing tree and canvas, with selectable adaptive sections and conditional wrappers that move as a unit. The canvas is a structural approximation, not an interactive replica of every native widget. Invalid edits leave the accepted layout unchanged. Apply commits the draft; discard restores the active snapshot; reset restores the default without destroying the draft.

## Verification and limitations

Host CMake/CTest and Android-independent Java tests were executed. Run `bash scripts/test-adaptive-ui-host.sh` for drop-zone and viewport checks. The Android SDK, build tools and emulator/device are unavailable in the verification environment; the Android activity, rotation, window insets, splitter behavior, native keyboard interactions, and APK packaging require on-device verification. See the accompanying host report.

The compact Files action uses a dedicated workspace instead of an overlay drawer; the top-left control opens the existing project/file menu. Icons use text glyphs with accessibility descriptions rather than a new vector icon set. Panel size defaults are used for Lisp docking decisions; persisted splitter sizes are constrained in the Android adapter. Full process-death restoration and arbitrary custom layouts with very large fixed panels are not guaranteed. The current editor implementation and runtime sessions are reused rather than replaced.
