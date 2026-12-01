# Native Lisp v0.13 — Project system, visual layout designer and ChatGPT connection

Complete source package. Builds the existing Android IDE APK and retains the Termux-controlled graphical test host. This release adds manifest-driven builds, a drag-and-drop layout editor, and an experimental direct ChatGPT account connection. The project system, layout algorithms, IDE event/state model and assistant UI logic are implemented in Native Lisp. Native C++ and Java remain the execution and Android platform boundary.

## Build and install on Android

Retain the original v0.6 directory and debug signing key. Do not uninstall the existing app; install the new APK as an update.

```sh
cd ~
unzip ~/storage/downloads/native-lisp-v13.zip
cd native-lisp-v13
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v13-debug.apk
```

The bootstrap build uses the same Termux dependencies, cached Android SDK JARs, D8, and signing key as v0.12. If needed, install `boost-headers`, `clang`, `cmake`, `ninja`, `python`, `openjdk-21`, `aapt2`, `apksigner`, `zip`, `unzip`, `curl` and `patchelf`. The builder can fall back to API 34 resource linking on older Termux AAPT2. APK version code 15. To exercise the independent graphical regression activity:

```sh
bash scripts/test-graphics-apk.sh
```

No ADB is required. The graphical tests launch the APK from Termux and check PixelCopy and synthetic View events. These existing fixtures do not automate the new IDE's drag gestures or account sign-in.

## Project explorer and setup files

Open **Files** and use **Project commands…**. Folders expand and collapse. A solution file lists projects; the project selector switches the active project tree. Existing projects and flat library files are migrated non-destructively where recognized. Source files are retained. The tree displays the active project, not all project source trees simultaneously.

Example workspace:

```text
solution.lisp
project.lisp
projects/Demo/project.lisp
projects/Demo/src/main.lisp
projects/Demo/apps/main.lisp
projects/Demo/tests/core.lisp
projects/Demo/modules/Physics/module.lisp
projects/Demo/modules/Physics/tests/core.lisp
projects/Demo/src/lib/Physics.lisp
ide/layout.lisp
ide/layout-active.lisp
ide/build-profile.lisp
build-asm/
build-bytecode/
build-cache/
```

Configuration files are S-expression data, not executable configuration scripts. An example solution:

```lisp
(solution
  (name "Workspace")
  (version "1.0.0")
  (projects ("projects/Demo/project.lisp"))
  (startup-project "Demo")
  (profiles (Debug Release)))
```

Project configuration:

```lisp
(project
  (name "Demo")
  (version "1.0.0")
  (entry "apps/main.lisp")
  (sources auto)
  (dependencies (("projects/Demo/modules/Physics/module.lisp" "1.0.0")))
  (exports nil)
  (profiles ((Debug mixed) (Release interpreted)))
  (tests ("tests/core.lisp")))
```

Module/library configuration:

```lisp
(module
  (name "Physics")
  (version "1.0.0")
  (entry "")
  (sources ("src/lib/Physics.lisp"))
  (dependencies ())
  (exports (update-position))
  (profiles ((Debug mixed) (Release mixed)))
  (tests ("modules/Physics/tests/core.lisp")))
```

Source and test paths are relative to the owning project. Dependency manifest paths are relative to the workspace root. Project `sources` can be `auto` (includes project src files not assigned to a module) or an explicit list. Installed modules under a project are included in its build plan; explicit dependencies can pin versions. Dependencies use exact three-component numeric versions, not version ranges. The `exports` field is metadata; namespaces and export visibility enforcement are not implemented. Debug/Release are selectable, persistent execution profiles; they do not yet add native debug symbols or distinct optimizer levels. The target remains Android ARM64. There is no remote package registry, version resolver or multiple simultaneous versions of one module name.

Project/module menus expose configuration source, graphical properties, dependency selection, version changes, pin refresh/removal, Build, Rebuild, Clean and configured tests. Startup project is stored in the solution. A dependency graph is validated before builds; missing sources/manifests, version mismatches, dependency cycles and conflicting names are rejected. Build order is dependency-first. Cached stamps cover manifest, profile, source contents, dependency fingerprints and artifact state. Changed dependencies invalidate dependent artifacts. Builds are sequential in this release; parallel scheduling of independent modules is pending.

## Build applications and clone the IDE inside the APK

After initial installation, no Termux invocation is needed for these operations:

1. Create a project and edit its `apps/main.lisp` entry (it must implement the app's `dispatch(event argument edited)` UI protocol; new projects include a counter example).
2. In **Project commands…**, choose **Build and export project APK**. Use **Build** to set a unique six-character lowercase package suffix first. The project build produces supported ARM64 assembly and/or Lisp bytecode artifacts, validates dependencies, and exports an APK containing the program and the existing runtime.
3. Choose a destination with the Android document picker. Install the exported APK using Android Files. It runs independently of the IDE.
4. For an IDE clone, use **Build > Build IDE clone**, select a distinct six-character package suffix, and export. The current shipped IDE source is available as `ide/studio.lisp` or the versioned `ide/studio-v13.lisp` on upgrades; older customized source is preserved.

The native binary and Java adapter are reused from the installed APK; they are not rebuilt by this exporter. Native linking, native object files inside the APK, arbitrary Android resources/permissions, native debug symbols, and fully self-hosted runtime compilation are not implemented. Project exports embed dependency source; projects using explicit cross-project `load` paths may need adjustment to run in the exported workspace. Export signing and archive construction are platform primitives. The host packager tests use synthetic APK fixtures; actual on-device signing and installation of a v0.13 export have not been verified. Exported applications are limited to the existing platform adapter and supported Lisp UI protocol.

## Visual layout designer

Tap the permanent **Layout…** recovery button, then **Visual layout designer…**. The designer reads the current draft (`ide/layout.lisp`) as data. It has a spatial container preview and a tree mode (toggle **Tree / Canvas**). Select a section in canvas mode; tree mode displays every section. Long-press an element handle and drag to another handle. Drop before/after an element or onto the middle of a row/column/scroll container to insert it inside. For horizontal canvas rows use the left/right edges; for vertical rows/tree use the upper/lower edges. Tap an element to enter a new weight or fixed dp size. The visual preview is a structural approximation with labeled handles; the actual Android IDE behind the dialog is rebuilt after each accepted change. Close / view draft to inspect it. The selected section and designer mode are retained during edits in the current activity.

Accepted moves rewrite the editable draft as formatted Native Lisp and preview it without changing the committed `ide/layout-active.lisp`. Apply commits; Discard preview restores the committed layout but keeps the draft; Restore default (keep draft) restores the shipped layout. Invalid paths, descendant drops, invalid dimensions, moving a section root, unsupported placements and invalid layout trees are rejected. A container cannot be left empty or a single required editor removed. Original source comments are not retained by visual rewrites. The layout remains a row/column constraint tree, not free-form pixel placement or arbitrary overlay. Add/remove elements and change other properties using the Lisp source editor. The fixed recovery strip and native dialogs remain outside the editable descriptor. The new ChatGPT tab is added for fresh and unmodified default v0.12 layouts; customized layouts are retained and can access ChatGPT through the recovery menu, or add `(tab -100 "ChatGPT")` to their tab strip.

See README-v12.md for the full layout grammar. The default v0.13 descriptor is `ide/layout.lisp` in the source package. `ide/layout-designer.lisp`, `ide/project-system.lisp` and `ide/chatgpt.lisp` in the source archive are extracted reference sections; the actual bundled application source is `android/app/src/main/assets/studio.lisp`.

## ChatGPT connection (experimental)

Open the **ChatGPT** output tab, or **Layout… > ChatGPT panel**. On the first visit a connection prompt appears. Use **Continue with ChatGPT** to authorize in the system browser; do not paste a password, API key, browser cookie, or token. Return to the app when the loopback callback completes. Use the model picker to select an eligible model returned by the account's live catalog. **Ask about file…** prompts for a question and requests confirmation before sending the active file and question. Replies are displayed as text; they are not executed or applied automatically. Sign out removes the locally stored credential. Manage/revoke remote authorizations using ChatGPT account settings.

The implementation follows OpenAI's documented open-source client flow (https://developers.openai.com/siwc/token-sharing-open-source): fresh state, OIDC nonce, PKCE S256, dynamic client registration, loopback callback on 127.0.0.1, token exchange and refresh, identity verification using the published JWKS, and granted-scope checks. Credentials are encrypted by an Android Keystore AES-GCM key, outside the Lisp workspace and exported APK assets. The model picker uses `/v1/models` and questions use `/v1/responses`, with streaming parsed through completion. This is a single-account preview; it requires account eligibility and server authorization. It is not a connection to this existing ChatGPT conversation or its memory. It is not the Codex app-server agent harness and cannot autonomously edit the workspace or run tests. Multi-account profiles, conversational history, streaming UI, tool calls and autonomous Codex development remain pending. A real login, model-list request and inference have not been performed in the host environment. Offline tests exercise the UI model and authentication cryptographic helpers only. The Android Java adapter has syntax validation but not Android SDK type checking.

## Host verification and remaining limitations

See the accompanying host report. Core language/graphics/stdlib/bytecode regressions, IDE model, JNI bridge, native cross-assembly, APK packaging, and offline authentication helper tests were executed. Android compilation and the new UI, drag gestures, exported APKs and real account authorization are pending physical-device verification. All higher-level features are Lisp-authored, but the platform/runtime are not fully self-hosted. Full Codex integration, native linker, complete debugger, hardware-accelerated graphics and generational GC remain outstanding.
