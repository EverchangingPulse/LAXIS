# Git panel cumulative source preview — 2026-12-01

Base: feature/persistent-chat-controls (0.23.9-preview). This source checkpoint preserves the shell-backed Git panel and the high- and medium-priority work. It is not a validated Android APK release.

## Changes

- Git repository discovery, history, status, staging, commit, stash and network actions.
- Full-context unified and synchronized split diffs, themed highlights and independent working-tree, file, branch and commit comparison tabs.
- Guarded line/hunk stage, unstage and discard operations; status filters and foreground auto-refresh.
- Selectable commit history, author/message/date/path filtering, file history, blame, upstream divergence and rename/numstat reports.
- Branch rename, non-force deletion and upstream configuration; HTTPS remote management; local tag management.
- Merge, rebase, cherry-pick, revert and amend, with explicit confirmation; sequencer continue/abort.
- Three index-stage conflict inspection, accept either side, manually edit a regular textual result and mark resolved.
- Reflog recovery through new branches; non-overwriting patch export, checked patch import; ignore a selected untracked path.
- Editor gutter, inline blame and explorer status annotations for checkouts mapped to the workspace.

## Architecture

Native Lisp owns the Git commands, parsing, patch construction, application policies, menus, tab state, conflict decisions, editor annotation mapping and view models. Java provides Android rendering, multiline dialogs, shell transport and foreground scheduling. No new C++ application logic is introduced.

## Verification and limitations

23 Phase 1 real-Git smoke checks passed in a disposable local repository. Additional real-Git checks passed for branch, remote and tag management, recovery branch creation, merge, upstream tracking, history, blame, patch roundtrip and index-stage conflict resolution. These check the underlying Git operations, not the complete compiled IDE. Native integration tests are registered in CTest but remain unexecuted. GitHub checkout was unavailable from the execution environment. Android compilation, signing and on-device testing are outstanding. The existing app version and package/signing configuration are unchanged.

History, rename-following file history and reflog now use 50-entry previous/next pages with one-entry lookahead; Refresh restarts at page one. Pagination reflects live refs rather than a frozen snapshot. Incoming/outgoing reports show exact divergence counts and up to 100 selectable commits per direction. The Git panel revision is 6 so old saved IDE source is backed up and refreshed on startup. Real-Git shell checks passed for page boundaries, rename-following file history, reflog paging, literal search and both sides of a 1/1 divergence. File history traverses the rename chain before slicing the requested window because Git's --skip can suppress rename traversal. Native integration fixtures cover these paths but have not been executed in the Native Lisp runtime or on Android. Rename detection and repository-wide per-file statistics are available in a dedicated report; selected-file diff counters are also shown. Conflict resolution uses stage-level choices and manual editing, not a fully aligned per-hunk three-way merge editor. The text editor only annotates workspace-mapped repositories; the selected external checkout remains accessible through the Git panel. Large or unsupported patches and binary conflicts have restrictions. No forced branch deletion, force push or existing-branch reset is introduced.

Build and test from the checked-out source using the repository's existing documented build procedure. Run the native IDE and Git panel CTest targets before distributing an APK. Do not clear existing app data or change the signing key.

## Low-priority phase 1: interactive rebase

Native Lisp provides an editable oldest-first plan for 1–50 linear commits after a selected base SHA: pick, reorder, squash, fixup, edit and drop. A clean worktree, idle sequencer, unchanged HEAD and branch, and a recovery branch are required before execution. No force push is provided. Squash uses Git's combined message; edit pauses for manual amendment and the existing continue/abort controls. Git 2.47.3 shell smoke test passed for reorder, fixup, drop, edit/continue and recovery branch; native UI integration fixture added but not executed. Git panel revision 7 refreshes older saved source.

## Low-priority phases 2–3: bisect and advanced stash management

Bisect: select a known good ancestor and bad descendant, classify each checked-out commit as good/bad/skip, inspect the log, and reset to the original branch. Clean worktree, repository identity, unchanged HEAD and bisect-log fingerprint guards prevent stale classifications. Advanced stash: named tracked/all/staged/keep-index creation, inspect, apply with or without index, pop, confirmed drop, and selective tracked-file patch application. Stash selections pin the object ID and reject a shifted reflog entry. Selective apply does not restore untracked files or index state. Local real-Git smoke checks passed on Git 2.47.3 for bisect start/classification/reset, selective tracked-path stash application, index restoration, stale selection detection and drop. Native integration fixtures added, not executed. Revision 8.

## Low-priority phases 4–5: worktrees and submodules

Worktrees: list, create a sibling checkout on a new branch from the inspected HEAD, select a registered worktree, and remove a clean non-current linked worktree without force or branch deletion. Existing paths are not overwritten. Submodules: inspect status, add a credential-free HTTPS URL, select a stage-zero gitlink for initialization at its pinned commit, synchronize URL, and deinitialize without force. Dirty/ignored content and active sequencers block updates/deinitialization. A clean existing HEAD differing from the pin is preserved in a recovery branch before update; deinitialization still requires the pinned HEAD. Network operations restrict transport to HTTPS, do not recursively initialize dependencies, and do not prompt for credentials. Local Git shell smoke checks passed for worktree creation/list/removal and refusal of dirty removal; submodule listing, sync, deinit, cached initialization and blocked file transport. Actual HTTPS operations and native UI/Android integration have not been tested. Revision 10. A local Git 2.47.3 smoke test also passed for updating an initialized dependency to a newer cached pin while preserving its prior HEAD.

## Low-priority phases 6–7: GitHub API workflows

Preview implementation: list open pull requests and issues and Actions runs with paging; inspect pull requests, changed files, checks, issue comments and run jobs; create same-repository pull requests and issues; submit approvals, change requests and review comments; merge at the inspected head SHA; comment on issues; rerun failed jobs and cancel runs. All remote mutations require confirmation. Native Lisp owns JSON processing, workflow state, endpoint construction, menus and confirmation policy. Existing Java GitRuntime provides only the token-isolated HTTPS transport through NetworkTransport. The session token never enters Lisp, shell arguments or repository files; no redirects; API requests limited to api.github.com repository paths. Additional fine-grained token permissions are necessary for the actions used. Lists of files, checks, comments and jobs show the first 20; issue editing/closing, inline diff reviews, fork PR creation and real API/device verification remain outstanding. Revision 12. HTTP responses carry request identifiers; stale responses are ignored and the Java bridge allowlists the supported repository endpoints and methods. Native JSON fixtures and mocked API workflow fixtures plus Java transport-validation tests are registered/added but not executed.
