# Native Lisp v0.23.1 — Lisp-owned adaptive IDE and style model (preview)

This patch corrects the v0.23 legacy-layout activation and preference migration defect. The running Native Lisp program is the authority for adaptive mode selection, layout defaults, styles, navigation, preferences, and the IDE version. See README-v21.md for the inherited language, compiler and metaprogramming features.

## Upgrade and verification on Android

For the complete appearance, build the bootstrap APK once with the generic renderer update:

```sh
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v231-debug.apk
```

The bootstrap package is `org.nativelisp.studio`, version name `0.23.1-preview`, version code `33`. Use the original signing key and install as an update; do not uninstall or clear data. The signed build checks the packaged Lisp source, layout asset and package metadata. The first Lisp row always shows `IDE 0.23.1 | compact | APK 0.23.1-preview (33)` (wide/expanded/legacy as appropriate). Older adapters may not supply package metadata, so the Lisp row says `APK version unreported by adapter` rather than guessing an APK version. The IDE version identifies the source actually executing, not the native template's version.

### Source-only clone (also works with the v0.21 export protocol)

The optional standalone `studio-v231.lisp` is byte-identical to `android/app/src/main/assets/studio.lisp`. Save it to Android Downloads. In the **existing IDE's integrated Terminal**, select the Workspace project, grant All Files Access if needed, and run:

```sh
mkdir -p "$NATIVE_LISP_WORKSPACE/ide"
cp /storage/emulated/0/Download/studio-v231.lisp "$NATIVE_LISP_WORKSPACE/ide/studio-v231.lisp"
lbuild check-ide "$NATIVE_LISP_WORKSPACE/ide/studio-v231.lisp"
lbuild apk ide231 ide/studio-v231.lisp Release
```

Use a different unused six-character package suffix if `ide231` is already taken. Install and launch the exported clone, not the original app icon. This export copies the existing Java/native runtime; it does not compile Android Java. The source-only path therefore changes layout, navigation, the IDE version and appearance settings immediately, but the actual radii, palette and other renderer properties require an adapter that implements the new style protocol. Old adapters also do not report window metrics, so compact is the safe default and Layout > Layout mode provides manual selection. An older APK may retain its old native version. The preceding v0.23 release exercised the v0.21 CLI export plan on the host. This patch has not independently repeated that export plan or signing/install on a device. If the integrated shell does not have the environment variable, check `pwd` and use the actual workspace directory instead; ordinary Termux cannot directly access another app's private workspace.

## Declarative layout and style source

`ide/layout.lxd` is the editable draft; `ide/layout-active.lxd` is the committed snapshot. A layout uses the declarative `(lxd (kind layout) (name "studio-layout") (payload (layout ...)))` data form; its payload is read without evaluation. The current running Lisp program embeds the version-matched default. A mismatched `ide/layout-bundled.lxd` from an old adapter cannot override it. The standalone default and APK asset are checked for consistency. Previous stock defaults are recognized by parsed data. On the first startup with the version-reporting Android adapter, v0.23.1 backs up a legacy-only layout (draft and active) and selects the adaptive default. A customized adaptive layout is preserved; a stale Legacy mode override is reset to Automatic. This is a one-time migration; subsequent explicit layout choices persist. The numbered backup files can be opened or copied back to ide/layout.lxd and applied to restore the prior custom layout. Layout > Switch to adaptive default creates numbered backups of both draft and active snapshots. Preview and discard do not commit a draft. Invalid documents never replace the last valid layout.

Optional declarative styles are validated as data:

```lisp
(styles ((button-radius 12) (tab-radius 10) (window-radius 14)
         (gap 3) (border 1) (accent 0) (underline 1)))
```

Radii: 0–24 dp; gap: 0–6 dp; border: 0–2 dp; accent: 0 blue, 1 green, 2 purple, 3 amber; underline: 0 off, 1 on. Layout > Appearance uses ordinary Lisp-generated choose/prompt actions. Select a property or preset, preview the draft, and explicitly Apply to persist it. The same menu is linked by the visual designer with the updated adapter. The Lisp render model appends style and palette data without changing existing model fields. Legacy layouts without a styles section inherit the defaults. The adapter retains a legacy fallback for older Lisp programs; new styles are not stored in Android SharedPreferences.

## Adaptive layout and visual editing

The default provides compact, wide and expanded sections, chosen at 600 dp and 840 × 480 dp. The legacy root and original primitives remain supported. Compact starts in the editor even with no window metrics. Its Files, Editor, Console, ChatGPT and Tools navigation uses declarative `destination` nodes. Toolbar, navigation, rail, editor-workspace, tool-launcher and tool-launcher-wide are editable reusable sections. Git and Changes remain accessible. Wide and expanded support independent docks. The sidebar, tools and chat reuse the same runtime state and editor. Positive dimensions are weights; negative dimensions are fixed dp.

Open Layout > Visual layout designer. The designer uses the existing LayoutEdit, LayoutMove and LayoutResize classes and generic methods. It exposes the adaptive fragments, allows structural drag/resize, and preserves style metadata during those operations. Appearance edits and designer structural changes are previewed against the same draft. Apply is explicit. Conditional wrappers must be moved as a unit. The canvas is a structural preview, not a fully interactive runtime editor.

Manual mode and keyboard accessory preferences are persisted in `ide/layout-preferences.lisp`. Preferred dock sizes are persisted in `ide/panel-sizes.lisp`, scoped to the variant, panel and declared size. Changing a declared panel size through the layout editor does not reuse a preference for a different declared size. The native adapter emits physical resize measurements; Lisp owns the persisted preference. The Android adapter handles physical keyboard insets, drawing and editor viewports. Old adapters can use the layout designer to change fixed sizes but cannot gain divider gestures from Lisp alone.

## Verification boundaries

Host regression coverage includes old-protocol startup, stale asset handling, explicit modes, style validation and persistence, fragment editing, drag/resize preservation, panel preference and unsaved-buffer preservation, legacy compatibility, and the existing development tools. Native UI drawing, touch behavior, APK build/signing and installation still require Android SDK/device testing. Compact Files is a dedicated workspace, not a drawer overlay. Full process-death restoration and persistent cross-launch panel selection remain incomplete. See host-test-report.txt for observed results.
