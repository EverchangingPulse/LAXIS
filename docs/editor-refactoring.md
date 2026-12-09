# Extract Function in Studio

In a single-source LAXIS project, select one complete expression directly in a
plain `defn` body. Choose **Extract function…** from Android's floating
selection menu (under **More** if space is limited). Enter a fresh name and
review the proposed definition and call in the diff. **Apply** edits the open
buffer only after Studio verifies that the file and project haven't changed.
Save the buffer to write it to disk.

This initial implementation recognizes literals, parameter references and
binary arithmetic/comparison with checked bindings. It refuses selections that
require interpreting user macros, nonlocal effects, or guessing about names
from other files. It does not expose unfinished Method, Class, or Move actions.

Native packages also need the exact refactoring image:

```bash
python3 compiler/laxis/stage-native-editor.py --refactor /path/to/assets/compiled -- /path/to/lisp
```
