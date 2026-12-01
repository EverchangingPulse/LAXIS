# Native Lisp Studio 0.23.5 — collection architecture refactor

Apply over v0.23.4. No Wiki files or user project files are changed. Public collection operations and naming remain compatible.

`lib/collections.lisp` is the authoritative source for set algebra, collection emptiness predicates, dictionary key/value projections, linked-list reversal, and aliases (including `red-black-tree` and `vector-length`). C++ retains native storage, type checks, memory/size limits, direct traversal, bounded construction, storage-specific updates, heap ordering and tree balancing. Set algebra filters native membership and performs one bulk construction, not repeated immutable insertions. The Lisp operations retain their linear average-time algorithmic complexity, but interpreted dispatch and intermediate lists may increase constant costs.

A small generic runtime bootstrap executes the library's Lisp forms when a Runtime is constructed. CMake embeds the source at build time so existing CLI commands, IDE runtimes, exported applications and macro expansion do not require a separate installation or `load`. The library closures use their own environment. Changing the built-in version requires rebuilding the runtime; application and project libraries may still be written and loaded normally in Lisp. No collection algorithms are implemented in Java. The existing Java assistant documentation catalog and version string are updated only as metadata.

Run `bash scripts/build-graphics-apk.sh` and install `~/storage/downloads/native-lisp-studio-v235-debug.apk` with the original signing key. Version 37. Native recompilation is required. Do not clear the application data. Existing project-local copies of libraries are not overwritten.

Regression checks: `ctest --test-dir build --output-on-failure`, `bash scripts/test-collections.sh build/lisp`, `python3 scripts/test-stdlib-seeds.py`. Android APK signing and device behavior must be checked on the actual device.
