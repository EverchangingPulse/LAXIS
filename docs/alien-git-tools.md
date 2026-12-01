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

Persist immutable edit records and history indexes in Git; generate stable IDs; capture structural editor changes; infer language-specific dependency edges; handle overlapping subexpression edits; compose actual branch workspaces and stage per branch; materialize selected changes with transactional validation and ref leases. This preview does not implement these operations, automated merging of real branches, or persistent undo/redo.
