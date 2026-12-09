# Editing, recovery, and tests on Android

## Local History, crash drafts and Undo Refactor

Open **File** or **Edit / Navigate**:

- **Local History** compares a saved revision with the open buffer. Apply a
  reviewed revision to the buffer and save it when ready. The history is
  private to the device and independent of Git. Studio stores up to 12
  revisions per file, with an overall 4 MiB / 128 revision budget.
- **Recover drafts** lists periodically saved unsaved buffers. Studio does
  not replace a source file after a crash. Open the draft's project, compare,
  and explicitly restore it to the editor. It warns if its saved base
  changed. Drafts can also be copied or explicitly discarded without
  changing the source. There are up to 16 protected drafts and a 256 KiB UTF-8
  limit per source; a process kill before the next checkpoint can still
  lose the last keystrokes.
- **Undo last project refactor** previews and reverses the latest committed
  project transaction, including Move to New File. Exact leases protect files
  and project metadata; if any differs the undo is refused. When undoing a
  move, the destination is removed only if it still matches the reviewed
  generated source. This does not undo unrelated Git or terminal activity.
  Restart Studio with no Git, Terminal, or Assistant session using the
  workspace before applying. Single-buffer changes are restored through
  the editor history instead.

## Structural keyboard actions

While editing a `.lxs` file, scroll the accessory row above the Android
keyboard to **Select form**, **Wrap ()**, **Wrap []**, **Form ↑**, and
**Form ↓**. Select repeatedly to go from the token under the caret to its
parent expression. Wrap groups complete forms. Move swaps one form with
an adjacent sibling where the surrounding syntax allows it. The stock
reader validates the resulting text, not just bracket balance. Fixed
positions such as parameters, binders, operators, and condition branches
do not reorder. Ambiguous movement of comments is refused.

## Test Explorer

Open **Tests → Test Explorer** in a named project. Discovery examines saved
configured test files without running them. Rows show pass/fail after a
run. Choose a case to run just that case, or use **Rerun failures** after
seeing at least one failure. Tap a failure location to jump to the exact
saved form; stale source is not highlighted.

A single existing `assert-equal` is a case, and legacy shared-state test files
remain selectable as clearly labeled whole-file suites. To define independent
cases, use ordinary zero-argument functions such as:

```lisp
(defn test-addition ()
  (assert-equal 42 (+ 20 22)))

(defn test-subtraction ()
  (assert-equal 2 (- 7 5)))
```

Optional `test-setup` and `test-teardown` run around each named case in a fresh
runtime with the configured project prelude. If the file cannot be safely
split, Studio retains whole-file behavior rather than claiming to run just
one assertion.

See [Android editor release checks](android-editor-release-checks.md) for
real keyboard, selection, zoom, and bottom-inset verification. Host and QEMU
checks are not Android UI validation.
