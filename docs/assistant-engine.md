# Assistant execution and recovery

The Native Lisp assistant policy and agent runtime are in `lib/assistant.lisp`. The Android bridge handles authentication, HTTP streaming, platform storage, UI, and terminal I/O. It does not own model routing, goal criteria, budgets, or context compaction.

## Controls

- **Unlimited** disables the cumulative local task token limit (provider entitlements, memory bounds and safety checks still apply). Finite limits remain optional. Unreported token usage is identified explicitly.
- **Economy / Balanced / Maximum quality** adjust local routing and model effort. Explicit model choices are respected. Unknown tasks may still require a model screening request.
- **Continue** or **/resume** resumes a pending objective. It does not blindly repeat uncertain side effects. User steering is retained.
- **Goal** or **/goal** opens saved acceptance criteria without inference. Complex tasks can use `goal_update` to record criteria, reopen them after changes, and attach successful edit/executor evidence. A successful call is not proof of correctness on its own. Open recorded criteria prevent ordinary completion.
- **Diagnostics** or **/status** displays a content-excluding execution checkpoint. **Export archive** requires a user-selected destination and may include private messages, tool output and source code.
- **Fork chat** or **/fork** creates an independent conversation checkpoint; the original conversation remains available in History. Forks share the same project files and account usage meter. The original full archive remains in the parent; the fork starts from a checkpoint rather than copying all historical archive records.
- **Stop** interrupts the active response and assistant-owned terminal shell. Detached child processes may survive, and interrupted side effects are not rolled back.
- **Manage ChatGPT usage** opens the provider's account settings. The connection does not receive a supported exact remaining subscription quota.

## Context and repository intelligence

Ordered API items and tool evidence are retained where compatible. Native Lisp requests provider compaction for supported model candidates; explicit rejection of the optional compaction parameter disables it for that execution. A bounded local handoff remains available. Provider/model compatibility and real token measurements must be checked with a signed-in account.

Repeated observations are referenced only while the identical complete result remains in the active request. Mutable files are revalidated. Immutable documentation can be cached. The repository tools perform bounded lexical analysis of Native Lisp sources; they are not a semantic language server. Exact definitions and candidate references include source locations and SHA256 hashes. Narrow the scope when results are incomplete.

The selected project's root `AGENTS.md`, if present, supplies bounded repository conventions. It cannot grant permissions or supersede the user's instructions. Existing agent graph and custom `#command` workflows remain available.

## Persistence and security

Version 4 journals preserve task objectives, steering, criteria, evidence, recovery state and structured items; older formats are accepted. Atomic file-backed checkpoints use a small preference reference. The append-only archive records new requests, response items, steering, tool results and execution metrics. The historical prefix is stored as exact request deltas, not rewritten summaries. Raw attachments, authorization headers and incomplete streamed response items are not a recoverable full transcript. Data discarded by old releases cannot be recovered. Checkpoints, archives and diagnostics stay in private app storage unless explicitly exported.

## Reproducible verification

```sh
ctest --test-dir build --output-on-failure -R '^(assistant|assistant_budgeted|assistant_efficiency|agent_team|ide_reload)$'
build/lisp run lib/assistant.lisp tests/assistant-efficiency.lisp
bash scripts/compile-libraries.sh build/lisp /tmp/laxis-compiled
bash scripts/test-chat-tools-host.sh build/lisp
bash scripts/test-stdlib-seeds.sh build/lisp
```

The efficiency fixture compares the total serialized input length for twenty requests that repeatedly read identical synthetic source, then checks changed output and context-reset fallback. It is not a live model token benchmark. Execution archive `execution-metrics` records reported usage, cache/reasoning samples, requests, calls, omitted observation length, compactions, handoffs, routes and criteria counts for subsequent controlled comparisons. Do not equate reported tokens with subscription limits. Test the same task and starting workspace across profiles, compare verified outcomes, and exclude incomplete metering from token averages.

The Android debug workflow produces an APK artifact for the exact revision. It uses normal debug signing; installing it over an existing app requires a compatible signature. No release signing key or main-branch change is part of this verification.
