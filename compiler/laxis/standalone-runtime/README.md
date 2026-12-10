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

## Inline completion lexer

The independently compiled lexer accepts at most 64 KiB of UTF-8 input.
It validates byte offsets, rejects a caret inside a comment or literal,
and returns bounded token spans, opener/closer marks and inert reader
prefix events. It handles incomplete forms without evaluating source or
invoking reader extensions. Its output is usable only on success.

This is the input layer, not a completion engine. A structural and scope
consumer must resolve matching close marks, quote opacity and recognized
lexical positions, then preserve the existing ranked/scaffold behavior.
The Android inline suggestion path has not switched to this lexer.

The compiled inline tree consumes those events using explicit parent, sibling,
and ordered child links. Quote and reader opacity is inherited, mismatched
and dangling prefixes are rejected, and unfinished lists retain their source
end without being marked closed. The separate scope pass checks recognized
binding sites, duplicate declarations, shadowing, and calls through stock
or uniquely declared functions. It can select a unique longer local name.
It does not yet format the result, generate scaffolds, or replace Android's
current inline JNI route.
