# Native Lisp Studio 0.23.4 — native collections

Apply this incremental source update over v0.23.3. No Wiki module files are changed. Native recompilation is required. The previous dictionary and indexed-text primitives are unchanged apart from a more general immutable-data error message.

New native types: vector, tuple, array, hash set (make-set), sorted dictionary (red-black-tree alias), sorted set, doubly-linked-list, circular-list, deque, queue, stack and priority-queue. The existing Lisp list and dictionary remain unchanged. The ordered collections share a persistent left-leaning red-black tree with logarithmic path-copy insertion and deletion. Other functional updates copy their backing storage. Circular-list is a finite opaque wrapping linked sequence, not a cyclic cons chain. See android/app/src/main/assets/docs/collections-guide.txt for the full API, examples, limits, and complexity.

The IDE symbol catalog and integrated assistant documentation include the new primitives. Run `bash scripts/build-graphics-apk.sh` and install the generated `~/storage/downloads/native-lisp-studio-v234-debug.apk` with the original signing key. APK version code 36. Do not clear the app data or existing build directory. The Android packaging script runs the new native test suite before packaging.

Host verification: `ctest --test-dir build --output-on-failure` (including advanced_collections). Standalone: `bash scripts/test-collections.sh build/lisp`. The test includes a deterministic randomized comparison against Python's ordered reference dictionary and red-black invariant checks at each update. Android compilation and rendering must be verified on device.

Compatibility: the old linalg `vector` numeric-list validator is renamed `numeric-vector` so it cannot hide the native `vector` constructor. Arithmetic accepts either representation. Existing project-local copies of linalg are not overwritten. Update custom copies deliberately; use `make-vector` or `list->vector` when an older library shadows `vector`.
