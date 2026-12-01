# Native Lisp Studio 0.23.8-preview (40)

Cumulative upgrade from 0.23.7: multimodal chat attachments, Unicode 17 grapheme operations, persistent named agents, graphical delegation and reusable commands. The v0.23.7 token accounting, adaptive routing, persistent journal and live IDE reload remain available.

## Agents and commands

Use the @agent selector above the composer. Its final entry creates a new named agent. Configure role/instructions, model (inherit, Auto, or an offered model), access and reusable commands in its edit menu. The selector persists across restarts. A standalone @name token in a message overrides the selected agent for that message; two different mentions are rejected. Email addresses are not mentions. Unknown named agents or commands produce local errors. Names are case-sensitive ASCII letters, digits, underscore or hyphen (up to 32 bytes). Put a #command at the start of the message, ignoring any routing mention.

For example, select builder, then send `#define build Compile and run tests` to create its command; `#build Release` invokes it. `@reviewer #verify` invokes the reviewer's saved command without changing the selector. `#commands` lists commands, `#remove build` removes one. Agents may also propose a command when requested in natural language; the user reviews and approves it before it is saved. The agent editor can define and edit commands directly.

Open Agents / flow to inspect the directed graph. Tap a block to edit it; long press and drag to reposition. Toggle Connect mode and drag a caller onto a worker to authorize delegation. Edges can be removed in the agent menu. Cycles, self edges, duplicates and unknown targets are rejected by Lisp. Profiles and edges are stored in the workspace under ide/assistant-agents.lisp. The selected agent is stored separately. Up to 12 profiles, 48 edges and 24 custom commands per profile are supported. Delegation is sequential, bounded (12 child calls, 12 rounds per child and shared global tool/budget limits), not concurrent multi-agent execution. A child receives the original task, recent shared conversation and bounded checkpoint, with its configured role and the intersection of caller/chat permissions. It receives no raw attachment contents by default. It returns a result to the caller. Agents share the local usage ledger and current task budget; there are no separate subscription allowances.

## Attachments

Tap the paperclip near the composer to open Android's document picker. Select one or multiple images/files. Names appear above the composer; Clear removes the selection. Send a message or attach files alone. The Android adapter prepares supported image/file content or strict UTF-8 text; file bytes are sent to the configured model endpoint when the message is submitted, not stored in the conversation journal. Reattach the original file if needed in a later task. The local limits are four attachments, 5 MiB per file, 12 MiB combined, 256 KiB for a text file. The conservative token estimate can reject files smaller than those size limits. PNG, JPEG, WebP, PDF, DOCX, XLSX, PPTX and UTF-8 text are accepted by the adapter; provider/model support is not guaranteed. A model incapable of receiving a given file may reject it. No provider-side file upload or extraction has been verified on Android. Use only files you intend to send to the provider.

## Unicode

The reader accepts valid UTF-8 in identifiers and strings, including supplementary-plane characters. It accepts `\\u` (four hex digits), `\\U` (eight hex digits), paired UTF-16 surrogate escapes, backspace and form feed. Invalid sequences and invalid scalar escapes are rejected. Existing `text-length`, `text-slice` and `text-find` retain byte semantics. New primitives: `text-valid-utf8?`, `text-codepoint-length`, `text-codepoint-ref`, `text-codepoint-slice`, `text-grapheme-length`, `text-grapheme-slice`, `text->codepoints`, `codepoints->text`. Code point and grapheme offsets are zero-based, end-exclusive. Grapheme property data is generated from Unicode 17.0.0. Android renders emoji using system fonts and font fallback; no emoji art or fonts are bundled. Actual display coverage depends on the device. Unicode normalization, full case folding, collation, grapheme-aware behavior of every existing IDE command, and Unicode conformance across every subsystem are not asserted.

## Architecture and migration

C++: Unicode scalar encoding, segmentation and reader primitives; correct standard UTF-8/UTF-16 conversion for the graphics JNI adapter. Lisp: agent graph validation, role policy, commands, routing, task/delegation budgets, selector and persistence policy. Existing Java classes: Android document picker/content URI reading, transport adaptation and native drag/drop drawing and event delivery. No new Java application classes. The drag/drop renderer is a platform adapter; Lisp validates and persists graph changes. No Wiki changes. Existing custom v237 live source is backed up as ide/studio-live-before-v238.lisp when upgrading an activated v237 workspace, but must be merged manually if customized. The journal and model connection remain separate from the reloadable IDE runtime.

## Build

From the existing source directory:

```
sha256sum -c release-v238.sha256
bash scripts/build-graphics-apk.sh
```

Install native-lisp-studio-v238-debug.apk over the previous signed release. A rebuild is required for the new native primitives and Android bridge. Host tests use simulated model responses; live Android UI, actual APK compilation, OAuth model eligibility and provider multimodal support are unverified.
