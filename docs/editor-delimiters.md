# Brackets, indentation, and zoom in Studio

Open **Layout… → Editor options…** to customize bracket colors or disable them.
Light and dark modes can use different presets or four custom `#RRGGBB` colors.
Opening and closing delimiters share the same color; the colors repeat after
four nesting levels. A mismatched closer is marked without changing the stack
of still-open expressions. Delimiters in strings and comments aren't colored.

`[ ]` and `( )` both delimit lists, including forms such as
`[defn total [a b] (+ a b)]`. You can mix pairs while nesting, but an individual
pair must match. Square brackets don't create arrays. Printed values keep the
usual parentheses.

**Auto-indent on Enter** is an independent setting. Use two spaces, four spaces,
or one tab per level. Enter indents inside unfinished forms and aligns a
following matching closer to its opener's depth. It doesn't reformat pasted
blocks or insert characters inside a string. The options persist across
relaunches. Pinch inward or outward to resize Wiki and editor text; the Wiki
also supports a two-finger pan. One-finger scrolling and link taps still work.

## Native packaging

Stage the exact editor service alongside the compiled libraries, for example:

```bash
python3 compiler/laxis/stage-native-editor.py /path/to/assets/compiled -- /path/to/lisp
```

Prefix the candidate with an emulator when cross-building. The APK gate loads
the exact service and verifies native execution with the checked lexical bridge;
it does not substitute an interpreted policy for an invalid native image.
