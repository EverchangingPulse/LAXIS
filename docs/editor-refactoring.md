# Floating refactor actions in Studio

Long-press and select code in an editable `.lxs` file. Studio adds **Extract
function…**, **Extract method…**, **Extract class…**, and **Move entity to new
file…** to Android's existing selection menu. Look under the menu's overflow
when they don't all fit. Android's editing actions are unchanged.

Each action previews the complete diff before **Apply**. If the selection or
project changes while the preview is open, it asks you to preview again.

- **Extract function:** Select one complete expression directly in a plain
  function. Studio infers captured parameters and inserts the helper in the
  same file.
- **Extract method:** Select one complete expression in a plain method with
  named class specializers. The new helper preserves the original parameter
  and dispatch order. Ordinary slot hooks and next-method calls are refused;
  checked raw slot reads can be extracted.
- **Extract class:** Select the sole expression of a plain function that uses
  at least two of its parameters. Enter fresh class and operation names.
  This version makes a value object from those captures; it doesn't split an
  existing class hierarchy.
- **Move entity to new file:** Select the last complete function in a
  non-entry source that has at least one other function. Use a flat named
  project with explicit source order, interpreted Debug and Release profiles,
  and no modules, project dependencies, tests, or exports. The entry must be
  one closed expression. The original source must be saved and use LF endings.
  Move preserves the executed source order and previews changes to the old
  source, new file, and manifest. To protect these writes, Studio refuses the
  move when a terminal, Git, or assistant session can write to the workspace.

Extraction currently requires a single-source project and changes the editor
buffer; **Save** writes it. Move saves the three reviewed changes together
using staged writes and a recovery journal. It does not expose a half-written
change to another Studio action, and it does not claim atomic visibility to
external processes.

## Quick smoke tests

Use a fresh single-source project for each extraction. For both Function and
Class, select the complete `(+ x (* y 2))` expression in:

```lisp
(defn total (x y)
  (+ x (* y 2)))
```

For Method, use a separate source file and select the whole subtraction:

```lisp
(defclass NumberBox () (n))
(defclass SmallBox (NumberBox) ())
(defgeneric delta-code (x y))
(defmethod delta-code ((x NumberBox) y) y)
(defmethod delta-code ((a NumberBox) (b SmallBox))
  (- (raw-slot a 'n) (raw-slot b 'n)))
```

For Move, make a flat project with `src/helpers.lxs` before `src/project-entry.lxs` in
Sources. Set `(profiles ((Debug interpreted) (Release interpreted)))` and `(tests ())` in the project manifest. Put these two functions in
`src/helpers.lxs` and use `(score 20)` as the sole entry expression in
`src/project-entry.lxs`:

```lisp
(defn increment (x) (+ x 1))
(defn score (x) (* (increment x) 2))
```

Save the files, close the entry tab, and select the entire final `defn score`
form. Choose a new name such as `scores`. The diff should show the old file,
the new `src/scores.lxs`, and the Sources insertion. Run Project should still
produce `42`. If a terminal or Git session has already been used, restart
Studio before trying Move and leave those panels closed for the test.

## Native packaging

Stage the exact editor refactor images alongside the compiled libraries:

```bash
python3 compiler/laxis/stage-native-editor.py --refactor /path/to/assets/compiled -- /path/to/lisp
python3 compiler/laxis/stage-native-editor.py --refactor-method /path/to/assets/compiled -- /path/to/lisp
python3 compiler/laxis/stage-native-editor.py --refactor-class /path/to/assets/compiled -- /path/to/lisp
python3 compiler/laxis/stage-native-editor.py --refactor-move /path/to/assets/compiled -- /path/to/lisp
```
