# Native Lisp v0.18 — shared development kit (preview)

The Lisp project build engine and task dispatcher are shared by the GUI, CLI and assistant. Shell commands use the actual selected workspace, not the current shell directory. IDE sources and generated portable library images remain separately editable and rebuildable. This is not a fully self-hosted native compiler or a complete desktop IDE.

## Bootstrap on Android / Termux

From the extracted directory, run `bash scripts/test-android.sh`, then `bash scripts/build-graphics-apk.sh`. The output is `~/storage/downloads/native-lisp-studio-v18-debug.apk`. Keep the prior signing key. Install as an update. The original build script performs Android SDK type checking. Run `bash scripts/test-graphics-apk.sh` after installation if desired.

## Shared build CLI

See `android/app/src/main/assets/docs/build-guide.txt` for the full command reference (also available to ChatGPT through read_documentation). `lbuild help` is available inside the IDE. `scripts/lbuild` is the standalone Termux wrapper. Build, rebuild, clean, file build, configured tests, individual tests, interpreted/mixed runs and last-task log retrieval call the same Lisp task dispatcher. Debug and Release are execution profiles, not optimization-level switches. Module paths are relative to the selected project; empty target selects that project. Build artifacts remain assembly/bytecode, not linked ARM64 binaries.

Build progress is emitted during module and test execution. The Android adapter renders success in green with a check mark, warnings in orange, failure in red with an X, and recognized stack-frame lines in italic with indentation. A progress indicator follows completed units. Native Lisp errors do not yet provide full call stacks. External tool output is styled by recognizable markers, not by a general ANSI terminal emulator.

GUI: the normal project build/rebuild/clean commands call the shared task entry point in-process. More also offers Build in terminal, Test in terminal, Last build log and Check IDE source. Module/file commands use the same underlying project engine. The terminal and the assistant use the same persistent session manager.

## Export from the shell

Inside the installed APK, `lbuild check-ide` smoke-checks the current editable candidate in a temporary workspace. Confirm its path with the IDE source tools. For example `lbuild apk ide001 ide/studio-v18.lisp Release` exports the specified Lisp candidate using the existing Android runtime and signing service. On fresh installations the candidate may instead be `ide/studio.lisp`. A distinct six-character package suffix is required. All Files Access is necessary to create the output in Downloads. The broker is loopback-only and authenticated with an ephemeral random token. The live Android signing and install path has not been exercised on the host. The original bootstrap APK builder remains necessary to update the native runtime or Android adapter. The user must install exported APKs; no silent installation.

## Editor and assistant

More → Edit / Navigate contains literal find-next, replace-all, go to line, top-level definition file lookup, close other tabs, and bounded undo/redo (20 snapshots, command-boundary, not per-keystroke). Physical keyboard Ctrl+S, Ctrl+Shift+S, Ctrl+F, Ctrl+G, Ctrl+Z/Y are mapped. History changes are refused on a conflicting buffer. The editor algorithms are in `lib/editor.lisp`.

ChatGPT Access offers explicit remembered shell access per project, session-only access, or read-only access. Read-only revokes saved authorization for the selected project; logout clears remembered grants. Shell access is broad within Android OS permissions, not confined to the selected project. Permission preferences are excluded from IDE clone export. Android storage status is checked on resume. The assistant receives the build guide, tool schemas, actual IDE source paths and task feedback. `lib/assistant.lisp` owns the orchestration; local signing, secure account storage, Android widgets, networking and process primitives still need the host adapter. No live model or Android permission test was run on the host.

## Daily IDE feature audit

The implemented baseline includes project tree, modules, dependencies, profiles, incremental build, tabs, file save/import/export, basic completion and highlighting, project search, literal replace, line navigation, top-level symbol lookup, command-boundary undo, test execution, basic debugger/watches, persistent shell, Git/GitHub, diff display, assistant, graphical preview and layout customization.

Still incomplete: language-aware formatting and indentation, folding, bracket matching, precise definitions and reference navigation, rename/refactoring, regex and project-wide replace, per-keystroke undo, remappable keys and command palette, Problems panel with clickable source locations, function-level debugging and call stacks, coverage and integrated test explorer, full PTY/ANSI and interactive input, robust Git staging/merge/clone/rollback, package management and native assembler/linker, and full Lisp self-hosting. This checklist is informed by the official VS Code, Eclipse, Emacs and Vim editing/build/debug documentation; it does not assert usage frequency for every developer.

Original source libraries live in `lib/`, generated `.nlir` images in `compiled/`. `scripts/compile-libraries.sh` regenerates them. Images skip repeated parsing; they do not prove native-speed execution. See README-v17.1.md and earlier documentation for inherited features and limits.
