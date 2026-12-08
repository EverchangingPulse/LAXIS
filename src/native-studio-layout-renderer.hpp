#pragma once
#include "lisp.hpp"

#ifdef LAXIS_PORT_AOT
namespace lisp::native_pair {

// The wider plan is reserved for this exact application definition. Native
// lowering and compact artifact admission share one independent source guard.
inline const List& studio_legacy_renderer_definition() {
    static const auto declaration=list(read_one(R"LAXIS((defn layout-legacy-part (size id)
  (if (eq? id 'terminal-controls) (terminal-controls size)
  (if (eq? id 'chat-model) (button size "panel" (if (eq? chat-model "") "Choose model…" chat-model) "chat-select-model" "")
  (if (eq? id 'title)
    (label size "heading" (text+ "LAXIS Studio / " (if (eq? project "") "Workspace" project)))
    (if (eq? id 'theme)
    (button size "panel" (if dark "Light" "Dark") "theme" "")
    (if (eq? id 'mode)
    (button size "panel" execution-mode "choose-mode" "")
    (if (eq? id 'status)
    (label size "status" (text+ "LISP | UTF-8 | " status))
    (if (eq? id 'panel-toggle)
    (button size "panel" (if bottom-visible "Hide panel" "Show panel") "toggle-bottom" "")
    (if (eq? id 'file-tabs)
    (hscroll size (map tab-button tabs))
    (if (eq? id 'path)
    (label size "muted" active)
    (if (eq? id 'editor)
    (git-editor-node size)
    (if (eq? id 'sidebar)
    (let ((section (layout-render-section (layout-sidebar-key) size))) (if (member? (car section) '("col" "row" "scroll" "hscroll")) (with-at (with-at section 2 "subwindow") 3 "legacy-sidebar") section))
    (if (eq? id 'panel-body)
    (if (eq? panel "Git") (git-panel-body size) (if (eq? panel "ChatGPT") (chat-body size) (if (eq? panel "Preview") (node "preview" size "editor" "No rendered window yet" "" "" nil) (node "console" size (if (eq? panel "Terminal") "terminal" (if (member? panel '("Git" "Changes")) "diff" (if (member? panel '("Output" "Tests" "Build" "Problems")) "build-log" "editor"))) (panel-text) "" "" nil))))
    (if (eq? id 'panel-controls)
    (if (eq? panel "Terminal") (terminal-controls size) (if (eq? panel "Git") (git-controls size) (if (eq? panel "Changes") (row size (list (button 1 "panel" "Clear changes" "clear-diffs" "") (button 1 "panel" "Git diff" "git-diff" ""))) (layout-render-section (layout-controls-key) size))))
    (if (eq? id 'preview)
    (node "preview" size "editor" "No rendered window yet" "" "" nil)
    (if (eq? id 'project-title)
    (label size "heading" (text+ "PROJECT: " (if (eq? project "") "Workspace" project)))
    (if (eq? id 'file-list)
    (ps-explorer size)
    (if (eq? id 'search-field)
    (node "field" size "panel" "Search project" "search" query nil)
    (if (eq? id 'search-results)
    (layout-resize (search-results) size)
    (if (eq? id 'build-entry)
    (label size "muted" (text+ "Entry: " build-entry))
    (if (eq? id 'package)
    (label size "muted" (text+ "Package: " package-suffix))
    nil))))))))))))))))))))))LAXIS"));
    return declaration;
}

}
#endif
