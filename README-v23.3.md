# Native Lisp Studio 0.23.3 — indexed-data dependencies

This update adds general-purpose Native Lisp primitives and module test-path resolution. It does not create, edit, or install a Wiki module. See `android/app/src/main/assets/docs/collections-guide.txt` for the supported API and limits. The integrated assistant's documentation catalog exposes this guide.

The native immutable dictionary supports bulk cons-pair construction, lookup, membership, enumeration, functional updates and deletion. The text line index stores a snapshot and offsets; it does not reread or rescan the entire file on each lookup. `read-text-file` is read-only and host-scoped. No static compiler file access or new arbitrary shell capability is provided.

Apply over v0.23.2 with both prior seed/parser corrections. Run `bash scripts/build-graphics-apk.sh` and install `~/storage/downloads/native-lisp-studio-v233-debug.apk` with the original signing key. APK version code 35. Native recompilation is required. Do not uninstall or clear app data.
