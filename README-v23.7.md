# Native Lisp Studio 0.23.7-preview (39)

Cumulative recovery release based on 0.23.6. Adds model screening/routing, local token budget, persistent conversation/checkpoint journals and bounded automatic task continuation. No Wiki module changes. No new Java classes.

## Use

Install the rebuilt APK over the previous signed installation. Connect and choose Auto (Luna screening) or an explicit offered model. Tap Budget to choose the local task token limit. The display reports task consumption/remaining percentage, per-chat input/output/total, aggregate recorded IDE account usage and last-response context headroom for recognized model IDs. Budget choice persists locally. It is not a ChatGPT subscription quota. The public Responses API reports usage and supports max_output_tokens and reasoning effort on documented models; actual eligibility and support through the authenticated plan connection must be verified on device. Missing usage causes a safe pause rather than unlimited requests. The pre-request budget check is a conservative byte estimate and cannot certify a hard provider-side total cap.

Model screening is charged against the same local task budget. Auto uses Luna when offered; otherwise routes through the available catalog. It can escalate after two consecutive tool failures and carry the same task's explicit checkpoint across a model change. Manual mode preserves the selected model. The agent can continue across up to three handoffs and 180 tool calls within budget and cancellation/provider limits; no automatic replay of uncertain tool operations. A saved interrupted task can be resumed by explicitly requesting continuation. It does not silently restart on app launch.

Memory is local app-private, scoped to account/project/permissions. Journals retain up to 100 message records and about 256 KiB of serialized history; only a recent subset enters requests. Checkpoints retain up to 60 clipped tool receipts. The visible restored transcript is also bounded. New chat clears its scope and retains the IDE account usage ledger; logout clears local memory/ledger. No provider-side full-account quota or exact token cost is inferred. The live diagnostic test does not contribute to this local ledger. Storage is not an encrypted journal separate from Android's app-private protections. Do not send secrets to the agent.

## Architecture

`lib/assistant.lisp`: routing, reasoning policy, usage ledger, budget estimation, persistence schema, history retention, checkpointing, recovery and continuation. `studio.lisp`: controls, usage display and restoring UI state. C++: one generic `text-utf8-slice` primitive for safe byte-boundary slicing; no model-specific policy. Existing Android classes: transport usage extraction, private preference access and UI event dispatch only. The existing connection worker and IDE runtime remain independent.

The upgrade uses v237 active/previous checkpoints. If upgrading an initialized v236 workspace, it backs up its editable IDE draft to `ide/studio-live-before-v237.lisp` and starts the bundled v237 IDE. The v236 active/previous checkpoints are retained. Custom v236 IDE edits may need to be merged into the v237 draft; the old live-module manifest and user projects are not deleted.

## Build

```sh
sha256sum -c release-v237.sha256
bash scripts/build-graphics-apk.sh
```

Install `native-lisp-studio-v237-debug.apk`. The build executes the original and new assistant regressions, including compiled-library verification. A fresh Android compile is required for the native primitive and transport adapter. Live Android rendering, real API metering, OAuth plan availability and device persistence remain unverified in the host environment.
