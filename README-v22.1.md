# Native Lisp v0.22.1 — adaptive layout activation fix (preview)

This release continues v0.21. See `README-v21.md` for the inherited language, compiler and metaprogramming features.

## Build and install on Termux

```sh
bash scripts/test-android.sh
bash scripts/build-graphics-apk.sh
termux-open ~/storage/downloads/native-lisp-studio-v22.1-debug.apk
```

Keep the original signing key to install as an update. Android SDK compilation, APK packaging, and device interaction tests are required before considering this release production-ready.

## Upgrade recovery

Install the bootstrap APK built by `scripts/build-graphics-apk.sh`, not a clone exported from an older installed IDE. Keep the existing signing key and install as an update; do not uninstall or clear app data. Version name: `0.22.1-preview`, version code: `30`, package: `org.nativelisp.studio`. The build verifies the exact bundled IDE source after signing. The Android adapter sends initial dp dimensions at startup instead of relying exclusively on a later layout callback. Subsequent measured dimensions remain authoritative.

Stock legacy layout recognition compares parsed declarative data, not raw text, so comments and whitespace do not prevent migration. Genuine custom legacy layouts remain active and are identified in the layout status. Choose Layout → Switch to adaptive default (back up both layouts) to replace both active and draft with the adaptive default. Prior versions are saved under `ide/layout-backups/` with distinct numbered names. The same recovery action is offered in the visual designer for legacy drafts, with confirmation. The designer remembers section identifiers rather than positions. `Show layout file status` displays the installed app version, package, active variant and dp dimensions. Older source-only clones cannot acquire the new Java rendering behavior without updating the bootstrap APK.

## Adaptive workspace

The active layout is selected from the available window dimensions: expanded at 840 × 480 dp or greater, wide at 600 dp width or greater, compact otherwise. The initial Android workspace defaults to the editor. Compact navigation switches among Files, Editor, Console, ChatGPT and Tools. Wide windows dock a tool to the right; expanded windows can use a bottom tool and a pinned ChatGPT panel. Tools retains Git and Changes in addition to the requested groups. The overflow retains save, execution configuration, build, IDE layout and other commands. Rounded buttons and subwindows work with both palettes. The optional Lisp keyboard row is configurable through the overflow menu.

Side panels may be hidden independently; drag the dividers to resize them. Preferred divider sizes and keyboard accessory visibility are stored in Android preferences. Window changes use the same Lisp IDE session, with file-specific editor selection and scroll positions cached by the Android adapter. The ordinary editor command history remains bounded and command-based, as in v0.21.

## Declarative layout and designer

`ide/layout.lisp` retains the legacy `root` and original sections. A document may additionally declare all three sections `compact`, `wide`, `expanded`. Each variant must have exactly one unconditional editor or adaptive workspace. Documents without variants continue rendering through the legacy root. Known unmodified earlier defaults are migrated; customized layouts remain untouched. Existing size rules apply (positive weights, negative fixed dp). Adaptive conditions are `dock-sidebar`, `dock-right`, `dock-bottom`, and `dock-chat`. Adaptive parts are `adaptive-toolbar`, `adaptive-workspace`, `adaptive-navigation`, `adaptive-rail`, `adaptive-sidebar`, `adaptive-tool`, `adaptive-chat`, and `lisp-keys`.

Open overflow → IDE layout → Visual layout designer. Select compact, wide, expanded or the legacy root; switch between canvas and tree. The designer previews the structural layout at representative dimensions; its nodes are not live interactive editor or runtime instances. Long-press to move a node, and tap to change size. Move conditional wrappers as a unit. Draft changes are validated before storage, previewed without replacing the active snapshot, and committed only with Apply. Invalid drafts retain the last valid layout; Restore default keeps the draft.

`ide/layout-designer.lisp` is the editable standalone source for the bundled designer. `LayoutEdit`, `LayoutMove` and `LayoutResize` use generic methods for validation and tree transformation. `scripts/test-stdlib-seeds.py` checks that the standalone designer and layout are synchronized with the Android asset.

## Verification boundaries

Host regression coverage includes breakpoint selection, navigation, independent docking, unsaved buffer and REPL preservation, legacy layout compatibility, invalid-layout recovery, and move/resize of adaptive conditional wrappers. Java viewport caching has independent host checks. The host tests do not establish the appearance or touch ergonomics of the native Android views. The designer edits structure and sizes, not the internal controls of atomic adaptive components. Compact Files is a dedicated workspace, not a drawer overlay. Full process-death restoration and persistent cross-launch panel selection are not part of this preview. See `host-test-report.txt` for observed results.
