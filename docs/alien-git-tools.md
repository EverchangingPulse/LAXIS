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
