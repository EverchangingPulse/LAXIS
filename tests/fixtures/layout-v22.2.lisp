; Native Lisp Studio layout. This is Lisp data, not executable code.
; Positive sizes are relative weights, negative sizes are fixed dp.
; Android selects compact, wide or expanded from window dp; root remains the legacy fallback.
(layout
  (root
    (col 1
      (row -48 (button -54 "panel" "File" "file-menu" "") (part 1 title) (part -54 theme))
      (row -46 (nav 1 "Files") (nav 1 "Search") (nav 1 "Build") (nav 1 "Settings"))
      (row -48 (button 2 "selected" "▶ Run" "run-mode" "") (part 3 mode)
        (button 2 "panel" "Save" "save" "") (button 2 "panel" "More…" "more-menu" "$selection"))
      (row 7
        (when sidebar (part 3 sidebar))
        (col 7 (file-tabs -40 horizontal -112) (part -32 path) (part 1 editor)))
      (when bottom
        (col 3
          (hscroll -38 (tab -82 "Console") (tab -82 "Problems") (tab -82 "Output")
            (tab -82 "Tests") (tab -82 "Symbols") (tab -82 "Preview") (tab -82 "Debug")
            (tab -82 "Profile") (tab -82 "Build") (tab -100 "ChatGPT") (tab -100 "Terminal") (tab -82 "Git") (tab -100 "Changes"))
          (part 1 panel-body) (part -80 panel-controls)))
      (row -34 (part 1 status) (part -76 panel-toggle))))
  (compact (col 1
    (part -56 adaptive-toolbar)
    (part 1 adaptive-workspace)
    (part -48 lisp-keys)
    (part -60 adaptive-navigation)))
  (wide (col 1
    (part -48 adaptive-toolbar)
    (row 1
      (part -52 adaptive-rail)
      (when dock-sidebar (part -180 adaptive-sidebar))
      (part 1 adaptive-workspace)
      (when dock-right (part -240 adaptive-tool)))
    (part -48 lisp-keys)
    (part -24 status)))
  (expanded (col 1
    (part -48 adaptive-toolbar)
    (row 1
      (part -52 adaptive-rail)
      (when dock-sidebar (part -220 adaptive-sidebar))
      (col 1
        (part 7 adaptive-workspace)
        (part -48 lisp-keys)
        (when dock-bottom (part 3 adaptive-tool)))
      (when dock-right (part -300 adaptive-tool))
      (when dock-chat (part -300 adaptive-chat)))
    (part -28 status)))
  (files (col 1 (part -38 project-title) (button -48 "panel" "Project / File…" "file-menu" "") (part 1 file-list)))
  (search (col 1 (label -34 "heading" "SEARCH") (part -48 search-field) (part 1 search-results)))
  (settings (col 1 (label -34 "heading" "SETTINGS") (part -48 theme)
    (button -48 "panel" "Ask ChatGPT / Share" "ask-chatgpt" "")
    (button -48 "panel" "Appearance…" "layout-appearance" "")
    (button -48 "panel" "Edit IDE layout…" "layout-edit" "") (label -66 "muted" "Local projects / UTF-8")))
  (build (col 1 (label -34 "heading" "APK BUILD") (scroll 1
    (part -48 build-entry) (button -48 "panel" "Select entry…" "choose-entry" "")
    (button -48 "panel" "Use current file" "build-entry" "") (button -48 "panel" "Build IDE clone" "build-clone" "")
    (part -44 package) (button -48 "panel" "Package name…" "package-dialog" "")
    (button -48 "selected" "Export APK" "build" "") (button -48 "panel" "Build current file" "build-file" "")
    (button -48 "panel" "Build library…" "choose-library" "") (button -48 "panel" "Build project" "build-project" ""))))
  (debug (col 1 (row -38 (button 1 "selected" "Start" "debug-start" "")
    (button 1 "panel" "Step" "debug-step" "") (button 1 "panel" "Continue" "debug-continue" "")
    (button 1 "panel" "Stop" "debug-stop" ""))
    (row -40 (field 1 "Toggle form #" "debug-break") (field 1 "Toggle watch" "debug-watch"))))
  (tests (row 1 (button 1 "selected" "Run all" "test" "") (button 1 "panel" "Select test…" "choose-test" "")
    (button 1 "panel" "Mixed tests" "test-mixed" "")))
  (console (field 1 "Lisp REPL expression" "eval"))
  (other (button 1 "panel" "Clear" "clear" ""))
  (chat (col 1
    (row -38 (button 1 "selected" "Connect" "chat-connect" "") (button 1 "panel" "Sign out" "chat-logout" "") (button 1 "panel" "New chat" "chat-clear" ""))
    (row -38 (part 2 chat-model) (button 1 "panel" "Access…" "chat-access" "") (button 1 "panel" "Expand / Back" "chat-focus" "")))))
