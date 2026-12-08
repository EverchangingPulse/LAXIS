# Graphical Wiki rendering

`(g-wiki "car")` opens the bundled rich article renderer. The catalogue,
inline links and learning sections are produced by the LAXIS renderer. The
Android view displays its text, heading, code and link spans; it does not
choose destinations for catalogue terms.

To override the view for a Console call, pass a LAXIS function:

```lisp
(g-wiki "car"
  (fn (topic explanation)
    (list
      (list "My Wiki view\n\n" "" "heading")
      (list explanation "" "")
      (list "\nSee cdr" "cdr" "bold"))))
```

The function receives the query and its plain explanation. Each run is a
three-string list: text, a canonical Wiki target (or an empty string), and
style (`""`, `"heading"`, `"bold"`, or `"code"`). Links open only known Wiki
entries. Omit the renderer, pass nil, or return nil to use the bundled
renderer. Overrides are per call, not a global preference. Back restores
the previously displayed article.

After changing a Wiki source, regenerate the display asset with
`scripts/build-wiki-display.sh /path/to/host/lisp`. Both Android build paths
reject stale data. The native release test also verifies g-wiki's rich
article node, navigation, a forced renderer, and the next call's default.
