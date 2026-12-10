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

## Studio JSON response encoder

The encoder accepts a request-owned arena with distinct kinds for text, cons,
signed 64-bit words and booleans. Nil is serialized as an empty list. A symbol
name travels as text, matching the existing Android response. This is a
bounded transport representation, inspired by the separation between
descriptors and machine words in [SBCL's object representation](https://www.sbcl.org/manual/#Descriptor),
not a general-purpose runtime heap. On failure the caller discards the entire
output. No C# or C++ is linked into the standalone test library.

The test fixture in standalone-proof/studio-startup-model.json is a
historical response produced by the C++ reference host from the repository's
studio.lxs at dcd74cf, on a fresh synthetic workspace at 411 by 800 dp.
The old host is not needed to run the regression. The checked-in signal is
41,500 serialized bytes excluding the fixture's final newline. The standalone
test reconstructs typed values and compares the new encoder's output with
the fixture byte for byte. It does not test the Android launch or claim that
the active app now uses the encoder.

## Live toolbar fragment

The compiled toolbar provider reads the validated selected layout; its output
does not come from the captured comparison fixture. It generates Android's
seven-field widget records using the requested size and current project name,
and preserves the existing event strings and payloads. The ARM64 fixture
compares the shipped toolbar byte for byte, then changes the input layout,
project name and escaped text. It checks bounds and rejects a fragment with
unimplemented dynamic parts instead of dropping those parts silently.

Current scope: explicit toolbar fragment, containers, labels, fields, buttons,
and the title part. Full-frame generation, the other adaptive parts, missing
fragment fallbacks and Android event dispatch are not implemented by this
provider. The application still does not start through this path.

## Adaptive navigation fragment

The separately compiled navigation unit builds compact and rail destination
widgets from the selected layout and presentation state. The offline fixture
matches the shipped navigation strip, then drives its real event names and
checks the selected state. Git, ChatGPT and Terminal service requests are
explicit results, not service execution. This scope does not include freeform
navigation descendants, a missing-fragment fallback, or the real Android
startup/event dispatcher.

## Android inline suggestions

Android AOT Studio calls the compiled editor library for inline suggestions.
The lexer validates at most 64 KiB of UTF-8 and rejects carets inside comments
or literals. The tree preserves ordered child links and quote opacity; the
scope pass admits only recognized lexical positions and an unambiguous local
candidate. The response stage produces the existing insertion/selection
protocol for local names and all five scaffolds. The old Android C++ entry is
disconnected. The ARM64 fixture covers the same JNI direct-buffer entry used
by the application; it does not run Android ART.

## Startup override reconciliation

On Android ARM64 AOT builds, Studio's startup dispatch now calls compiled
LAXIS to decide how to reconcile the saved IDE implementation with the
packaged source. The policy produces the prior revision format from the
exact source bytes, preserves displaced overrides without overwriting an
occupied backup, and advances the marker only after the required writes.
Android workspace operations are rooted at a directory descriptor and use
system libc. The current host only hands off the workspace and authenticated
source on this route; it supplies no file callbacks. The revision is a compatibility
marker, not an authenticity check. Image activation and the rest of startup
still use the existing host.

The ARM64/Bionic fixture uses the shipped source and tests the expected
revision, bounded backup scan, idempotency, and failure before/during each
write, including real fixture directories and no-replace backup publication. It does not claim that a complete APK cold-started.

## Streaming Android replies

The Android response encoder shares the verified scalar escaping and
integer formatting. It consumes typed events directly from the legacy
host's borrowed model cursor, emits punctuation itself, and writes runs
of unchanged text without a second copy of the value tree. The retained
fixed arena encoder serves independent standalone layout proofs and is not
a size limit on Android replies. The native library build and ARM64
startup/navigation response comparison are separate from APK launch.

## Layout reader compatibility and typed transfer

The independent layout reader preserves matching parentheses and brackets,
handles proper dotted tails and `nil`, and uses bounded-stack iteration
across a wide list. It keeps Reader's nesting ceiling. The typed projection
has separate events for lists, symbols, text scalars, integer values and
booleans. It does not hand quoted source back to another reader.

This is still a layout-only prerequisite. The projector is not a general
LAXIS reader: reader prefixes, arbitrary numeric spellings/types outside
layout ranges, and non-ASCII symbols are not a supported interchange.
The current production layout route stays unchanged until the input
capacity, exact layout-validation behavior, and live preview/apply paths
are proved.

## Saved AOT image envelope

The LAXIS reader checks the outer framing of saved AOT v1 and v2 images
without allocation. It reads through a single byte-load adapter and rejects
invalid counts, tags, lengths and trailing bytes. ARM64 Android AOT routes
use its projected unit and action slices instead of the C++ framing loop.
The C++ adapter still converts payloads to runtime values, and the old
runtime still authenticates and activates the image. No Java logic changed.

The offline ARM64/Bionic test regenerates the assembly, verifies the
standalone library has no dynamic dependencies, and reads the real compiled
Studio image and malformed fixtures. Run
`test-standalone-aot-envelope-android.sh` with the SDK LLVM directory,
QEMU executable, offline LAXIS bootstrap and a staged Studio image.
