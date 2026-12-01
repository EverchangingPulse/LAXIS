# Native Lisp v0.11 — IDE interface correction

This release changes IDE interaction, not language execution semantics. It builds on v0.10; see README-v10.md for the language and standard library reference.

## Build and install on Android

Keep the original v0.6 directory and debug signing key. Extract the new archive into the Termux home directory. From `~/native-lisp-v11`:

```sh
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v11-debug.apk
```

The APK has versionCode 13, versionName 0.11-preview, and the same package identity as the preceding IDE. The builder reuses the established SDK cache and signing key. No ADB is required. Install as an update, not by uninstalling; this preserves the private workspace.

## Changes

- Four sidebar navigation buttons: Files, Search, Build, Settings. Tap the active sidebar again to hide it. All four remain visible without horizontal scrolling.
- Run is a dedicated command in the toolbar. Its adjacent mode selector opens a choice dialog (interpreted or mixed bytecode/interpreted). Changing mode does not execute the program.
- Save is visible in the command toolbar. Save All, Compile, Tests panel, Debug panel, Close tab and output-panel visibility are accessible through More. The File menu includes project and file operations.
- Tests is an output panel; opening it does not execute tests. Use Run all, Select test or Mixed tests. Select test displays actual test filenames from the project.
- New project, new source file, new library and package suffix use modal input dialogs. Open project, open workspace file, build library and APK entry selection use selection dialogs populated from the workspace. No arbitrary path entry is required to select an existing item.
- File > Import from Android Files opens the Storage Access Framework document picker. A selected UTF-8 `.lisp` document is copied to the current project's `src/` directory, then opened in a tab. Names must use ASCII letters/digits/underscore/hyphen/dot; maximum size is 1 MiB. Duplicate names are refused, never overwritten. This is a copy, not direct editing of the external document.
- File > Save As to Android Files opens the system create-document picker and writes the current source snapshot to the selected destination. It leaves the internal workspace file unchanged (ordinary autosave still applies).
- The compiler menu distinguishes build-current-file (all forms), library/project builds and single-expression ARM64 assembly. An editor selection is captured before opening the command menu.
- Explorer entries show filenames, grouped into source/tests/apps and other files. The editor breadcrumb shows the full path. The file explorer and bottom panel can be collapsed independently. This is still a grouped list, not a fully expandable filesystem tree.
- Search retains the last query. Editor font size and touch target sizes have been increased. The current light/dark theme and existing console, debugger, preview and APK export features remain available.
- Existing editable IDE sources are not overwritten on upgrade. If the stored `ide/studio.lisp` differs from the bundled source, the new bundled IDE is seeded as `ide/studio-v11.lisp` if absent, and Build IDE clone defaults to that file.

UI hierarchy, state, menu definitions, selection lists, import policy and command dispatch are written in Native Lisp (`android/app/src/main/assets/studio.lisp`). `StudioActivity.java` implements the generic Android prompt/choice/document-picker primitives. Android file access goes through content URIs rather than unrestricted storage paths.

## Device acceptance checklist

1. Open Files; tap Files again; editor expands. Tap again to restore explorer. Use Hide panel / Show panel.
2. Tap execution mode, choose Mixed. Confirm no program runs until Run is pressed. Switch back to Interpreted.
3. File > New project: a modal dialog appears; create `uitest`. Open project: a list appears. Cancel without changing projects. Select `uitest`.
4. File > New source file: enter `src/example.lisp`. Write `(print 42)`, Save, Run. Open workspace file and select the file from the list.
5. File > Import from Android Files: choose a UTF-8 `.lisp` document in Downloads. Verify source and path, then repeat; second import must refuse to overwrite. Cancel the file picker and verify that the workspace remains intact.
6. File > Save As to Android Files: choose Downloads and a filename; confirm external contents match editor. Cancel another save and check the internal file still exists.
7. More > Compile > Build current file handles multiline sources. Select a single expression and use ARM64 expression / selection; compare output. Build sidebar > Build library lists existing libraries; Select entry lists workspace source files.
8. Open Tests panel without executing; Select test lists only test files. Run it; verify report. Open Debug panel separately.
9. Switch light/dark themes and rotate phone; verify legibility and keyboard operation.
10. Run inherited graphical regression tests from Termux: `bash scripts/test-graphics-apk.sh`.

## Verification boundaries

Host build and all five CTest suites pass, including 120 IDE model checks (36 new checks), 396 core checks, 20 mobile graphics checks and 9 IDE JNI checks. Bundled libraries match their standalone source. All eight production Java files pass JDK syntax parsing, but Android API type checking, the final APK build, Android picker execution and visual layout verification have not been performed on the host. No compiled APK is included. The Android SDK platform JAR and build tools remain unavailable here. The on-device builder is the same established route.

Open project selects an existing internal project; external project directory import and in-place external document editing are not implemented. Modal save/export state is not persisted across process death. Full IDE debugger, native linker, Git, and other previously pending features are not completed by this UI-focused release.
