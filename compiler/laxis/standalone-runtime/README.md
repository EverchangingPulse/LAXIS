# Standalone ARM64 runtime (not the Studio runtime yet)

The startup parser needs to retain text and form structure without using the
C++ Value, Reader or memory manager. This ABI provides a bounded, single-owner
arena for a request or a parse. It owns length-delimited text bytes, conses
refer to values by local handle, and handle zero is nil.

- Caller supplies aligned, writable storage. There is no global state or
  dependency on Java. A caller never passes untrusted arena pointers or
  imports handles from another arena. The only native dependency is Android
  system libc for overlap-safe byte copying.
- Each successful allocation advances a cursor. Limits are explicit, failures
  leave both cursors unchanged, and conses only reference already allocated
  handles. Views are borrowed and are invalid after the arena is reset or
  released. Callers must never preserve handles across reset.
- The API is an internal ARM64 ABI, not a wire format, a long-lived object
  heap, or a full LAXIS runtime. Startup can use it for an immutable syntax
  tree, which still needs a LAXIS reader, compiler lowering, layout validation,
  and integration through Studio startup. No APK starts through this file yet.
