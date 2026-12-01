# Alien Git Tools — semantic planning preview

Alien Git Tools is a LAXIS library and LAXIS Studio Git panel extension. Git remains the repository backend. No new C++, assembly or Java primitives are required for this stage.

## Data model

A record is `(id entity parents requires before after)`. IDs are stable symbols or strings assigned by the caller. Parents express causal ancestry; requires expresses explicit prerequisites. A value is `(absent)` or `(present expression)`. A baseline is a list of `(entity value)` entries.

The planner computes prerequisite closure, rejects missing records and cycles, and replays whole-entity transformations with explicit before-value checks. It does not evaluate source expressions. Causal succession is preferred over timestamp ordering; incompatible concurrent changes fail closed. Entity identities, causal relationships and requirements are declared, not inferred.

In the Git panel, choose Alien → Plan inheritance and enter a single data expression:

```lisp
(plan
  ((E1 cache nil nil (absent) (present (def cache 0)))
   (E2 get nil (E1) (absent) (present (defn get () cache))))
  (E2)
  nil)
```

The result contains the ordered edit IDs and projected entity state. This is a read-only preview: no files, indexes or branch refs are changed. Alien → Local branches and worktrees uses the existing repository resolver and Git executor.

For CLI testing:

```sh
build/lisp run lib/alien-git.lisp tests/alien-git.lisp
ctest --test-dir build -R alien_git --output-on-failure
```

## Remaining work

Automatically index and synchronize the immutable history refs; generate stable IDs; capture structural editor changes; infer language-specific dependency edges; handle overlapping subexpression edits; compose actual branch workspaces and stage per branch; materialize selected changes with transactional validation and ref leases. This preview does not implement these operations, automatic application to real branches, or persistent undo/redo.

## Structural merge and persistence

The `structural-plan` form enables conservative three-way expression merging. It merges disjoint changes in lists of equal length whose leading element has not changed. Competing changes to the same subtree, ambiguous shape changes and incompatible operator changes are rejected. This is structural rather than semantic proof: a successful plan must still be compiled and tested. Strict mode is unchanged.

The Git panel can store a validated `(history records)` document as a Git blob under `refs/alien/history/<branch-ref-hash>/<blob-hash>`. The branch key is derived from the exact checked-out branch reference, and the blob hash makes each saved history immutable. Existing history blobs remain reachable through their refs. Saving does not create a source commit. Reading, listing and native two-branch merge previews are also available. Detached HEAD cannot save branch history. History refs require explicit synchronization; normal clones do not fetch them, and hosting servers may restrict custom refs.

The two-branch preview runs `git merge-tree --write-tree` against local branch refs. It can write temporary Git objects but does not update branch refs, the worktree or index. Structural plans are still not automatically materialized into actual source files or committed.

## Line dependency and declaration engine

A line edit is `(id "file" one-based-line "before" "after" (required-anchor ...))`. Each required anchor is `("file" one-based-line "exact required text")`. Identical output anchors discover prerequisite edits; the graph is resolved transitively. `alien-infer-lines` discovers references to changed LAXIS top-level definitions from parsed single-form edits and records dependencies as exact output anchors. It is intentionally limited to explicit static references; quoted data, complex binding forms, macros and dynamic dependencies require explicit anchors. `alien-materialize` validates original and final anchors and returns updated source lines without executing them. It supports line replacements, not line insertion/deletion or relocation.

Declaration merging supports simple positional parameter lists for `defn`, `defmacro` and the `defstatement` data shape. Additions in separate gaps merge automatically. Competing additions in the same gap, parameter removal, reordered existing parameters, duplicate names, and complex/default/rest parameters fail closed. Call sites still require validation. The parameter planner does not prove semantic compatibility.

Branch manifests are root-level `.gitdep` files containing one inert form, for example `(depends "feature/auth" "feature/database")`. The library parses this format and resolves its dependency DAG, rejecting cycles and missing nodes.

## Local composition, materialization and undo/redo

Alien → Compose local workspace accepts `("integration" "main" "feature/auth" "feature/logging")`. It reads committed .gitdep files from the selected local branches recursively, pins their commit IDs, rejects missing branches and cycles, and asks for explicit approval. It composes Git trees using merge-tree and commit-tree without changing checked-out branches. Root .gitdep is branch-specific metadata: it is excluded from the generated composition and a conflict exclusively on that metadata path is ignored. All other Git conflicts stop publication.

Alien → Materialize line edits accepts `(workspace-name base-branch edits selected)`. Use `"@current"` as the base to build on the current composition. The source blobs are read automatically from the pinned base. An optional fifth argument supplies explicit files, where files are `("path" "100644" ("line 1" "line 2"))` entries. The source must be existing regular LF-terminated text, and the complete original bytes and mode must match the base Git blob. Parsed LAXIS edits infer supported static dependencies and validate required exact line anchors; successful projections are written using a temporary index, producing a synthetic Git commit. The user must confirm before execution. Source files in the original working directory are not overwritten. Newline insertion/deletion and non-LAXIS semantic analysis remain unsupported.

The synthetic workspace lives at `refs/alien/workspaces/<name>/current`. It can be inspected with standard Git and checked out separately in a detached worktree. Composition and materialization atomically update the workspace cursor and position/tip and journal refs through git update-ref --stdin, with expected-value leases. Each result is retained under immutable journal refs, with a first-parent transaction history and separate position and tip refs. Undo and redo move only the workspace cursor and transaction position, require confirmation and verify the current transaction. Multi-step traversal is supported; first creation returns to its base rather than deleting the workspace. New transactions after undo truncate the active redo path without deleting its retained journal objects. No original branch or ordinary worktree is changed.

The Ask ChatGPT button appears only after an Alien operation records a conflict. It requires a separate click, chat shell access disabled, no active chat and no attachment. It uses the existing chat connection to request a proposal only. No proposal is automatically applied. The existing chat may retain prior conversation context. This is not a trusted code-validation engine; tests and review remain necessary before publishing a materialized result.

This is a scoped implementation: no live combined IDE working tree or per-branch staging, arbitrary insertions/deletions, automatic call-site rewriting, full static analysis, automatic LLM patch application. Build and runtime verification are still required.

The preview parses projected LAXIS files without executing them. Reader validation is not compilation or behavioral validation. Source and branch snapshots are pinned; final ref transactions verify the source branch tips and cursor leases. Automated regression fixtures exercise cancellation, transitive `.gitdep`, source materialization and two-step undo/redo while the ordinary worktree is dirty.
