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

## Symbol actions

Select a name or form in a project `.lxs` file, then open the Android
selection toolbar's **More** menu if the action is not visible.

- **Rename symbol**: select a whole name at its declaration or at a use.
  Preview a fresh lowercase name. References are linked by lexical binding,
  so another variable of the same name, a comment, a string, and quoted
  data are not renamed.
- **Find usages**: select the same name to get clickable project locations.
  The definition is labeled separately.
- **Go to definition**: select a name at a use to jump to the declaration.
- **Change signature**: select a plain top-level function name at its
  declaration or a direct call. Enter the existing parameters in the new
  order, optionally renaming with `old=new`. With
  `(defn difference (left right) (- left right))`,
  `right=rhs, left` updates the declaration, body and provable direct calls.
  It refuses a permutation that could change the order of effects, an
  indirectly used function whose call sites cannot be updated, or comments
  whose attachment cannot be kept.
- **Inline binding or function**: select a read of a never-assigned
  literal-valued `let` binding or a complete direct call to a supported
  function (selecting that call's function name also works). The action
  changes only that use, not the declaration. Checked function inlining
  evaluates every original argument exactly once, left to right.
- **Expand macro here**: select the entire invocation. For example, after
  ``(defmacro twice (x) `(+ ,x ,x))``, select `(twice 21)` to see
  `(+ 21 21)`. It previews one real expansion step without editing files
  or executing arguments or arbitrary macro code. The preview accepts
  checked quote/quasiquote templates; procedural and scope-changing
  transformers are not eligible.

These tools analyze a private named project with at most eight flat
`.lxs` files in `src/` and configured `tests/`, with its entry listed last.
The project may not export bindings or depend on other projects/modules.
Tests use the same project library bindings and do not see the runnable
entry or each other's definitions. Unknown, dynamic or unsupported
constructs cause checked tools to decline instead of guessing.

When only the active file changes, **Apply** edits its buffer and leaves
saving to you. If another file changes, save the active file before
previewing. **Apply** then saves the exact reviewed project changes through
a recoverable journal. Open a fresh Studio session without Git, Terminal,
or Assistant using the workspace before applying multi-file changes.

Native staging for the shared selection-based symbol service:

```sh
python3 compiler/laxis/stage-native-editor.py --refactor-symbols /path/to/assets/compiled -- /path/to/lisp
```

## Analysis and safe cleanup

- **Safe delete**: select a whole plain top-level function or its name.
  Studio shows references that block deletion, including recursive calls
  and references in configured tests. An unused declaration gets a
  reviewable diff; application callbacks, a final result-producing form,
  and ambiguous comments are protected.
- **Inspect code**: select any source text to inspect the checked project.
  Open a finding to jump to the exact parser error, unresolved name, or
  provably wrong arity. “Not checked” means the analyzer cannot prove that
  part of the project, not that it found a compiler error. This release
  reports problems without offering automatic fixes.
- **Call hierarchy**: select a function name to see incoming and outgoing
  direct calls. Jump to the call site or, when known, the other declaration.
  Rebound and indirect targets are shown as incomplete coverage, not
  guessed call edges.
- **Structural search**: select a form and use it as a starting pattern.
  `(+ _ 0)` matches one expression in the wildcard position, including in
  square-bracket lists, regardless of spacing. Quoted data is not searched
  as executable code. Results open the exact matching form.
- **Go to implementations**: select a checked generic/method name or a
  direct generic call. Studio lists the declared methods in source order
  with their ordered specializers; `any` denotes a plain parameter.
  It does not predict the runtime overload or execute project code.
