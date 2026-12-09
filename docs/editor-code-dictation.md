# Code Dictation in LAXIS Studio

Code Dictation turns an English transcript into a **preview**, not an editor
action. Review the text and choose **Insert** to accept it. Dictation never
evaluates the preview, changes files, or sends a transcript to an AI service.
Speech recognition itself is a separate Android capability.

## Try these phrases

| Say | Preview |
| --- | --- |
| Open paren plus number twenty one number twenty-one close paren | `(+ 21 21)` |
| Open square bracket list number forty two string Hello, world! end string close square bracket | `[list 42 "Hello, world!"]` |
| Define function camel case tally items end name taking x and y returning add x and y | `(defn tallyItems (x y) (+ x y))` |
| Define function answer taking no arguments returning number forty two | `(defn answer () 42)` |
| Call print with string Hello, LAXIS! end string | `(print "Hello, LAXIS!")` |
| Set initialCount to number negative one hundred and twenty-three point zero five | `(set initialCount -123.05)` |
| Call list question mark with single quote open paren number one close paren | `(list? '(1))` |

For several top-level forms, dictate the forms and say **new line** between
them. Say **blank line** for two line breaks. Inside an explicit list,
**new line** indents according to its nesting. Both spoken and typed
parentheses and square brackets work.

- **Names:** Say *camel case*, *snake case*, *kebab case*, or *pascal case*,
  then the component words, then *end name*. Accent-free English letters and
  digits work for this explicit casing command; an existing exact Unicode
  symbol can instead be spoken or typed as one token. Plain symbol casing is
  preserved from the transcript. Say *literal symbol with* if a name is also
  a command word.
- **String literals:** Say *string*, then the content, then *end string*.
  The contained punctuation, accents, and internal spaces are kept exactly
  as recognized. To include the words *end string* inside the string, use a
  typed double-quoted string rather than the spoken boundary.
- **Numbers:** English words from zero to 999 are supported after *number*,
  as are decimal digits and *point* followed by digits. Use digits for larger
  numbers. Say *number* again before the next spoken number.
- **Simple phrases:** *call NAME with EXPR and EXPR*, *define NAME as
  EXPR*, *set NAME to EXPR*, *define function NAME taking X and Y returning
  EXPR*, plus *add A and B*, *subtract A from B*, *multiply A by B*, and
  *divide A by B*. Put nested arguments in explicit parentheses; no implicit
  precedence or arbitrary English-to-code inference is performed.

Unbalanced delimiters, ambiguous word sequences, and reader extensions fail
rather than guessing or invoking a reader. A syntactically valid preview is
not proof that its names are defined or that it is appropriate to run.
