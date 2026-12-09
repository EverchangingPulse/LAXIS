# File and line dependencies in Alien Git Compose

A `.gitdep` contains data. Keep existing branch prerequisites as strings, and
add dependencies with a provider branch, file path, and the full object ID of
the **file blob at the shared merge base**:

```lisp
(depends
  "feature/prerequisite"
  (file "feature/provider" "src/demo.lxs" "FULL-BASE-BLOB-ID")
  (line "feature/other" "src/config.lxs" "FULL-BASE-BLOB-ID" 7 "original line"))
```

The example shows the syntax; replace each placeholder with its actual full
blob ID. A line number is one-based and must match the exact original text.
For two pinned commits, obtain the merge base with `git merge-base --all`
and proceed only if it returns one commit. The path's blob ID is the output
of `git rev-parse "$base:$path"`.

File scope is not a request to take one branch's file. The composer still
compares exact individual lines. Separate line edits and identical edits can be
combined. Differing edits to the same line, stale anchors, unsupported paths,
and unresolved conflicts stop the whole plan. The initial implementation
covers two branches and same-length, regular UTF-8 files (up to 64 KiB or
512 lines, whichever limit is reached first), with a pinned mode and a final
newline for nonempty content. A reorder or a balanced insertion/deletion
that makes a changed baseline line reappear at a different changed position
is refused rather than treated as independent replacements. Ordinary
branch-only dependencies retain their existing behavior.

Review the exact before/after lines in Studio, then explicitly apply or cancel.
Before approval the preview does not write objects or change references in your
repository. Apply rechecks the branch and workspace versions, reproduces the
isolated merge tree, and makes one atomic update to the Alien workspace and
its journal. It does not move your branches, touch the checked-out files,
or push to any remote.
