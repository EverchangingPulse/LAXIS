#pragma once
#include "lisp.hpp"

namespace laxis::native::artifact {
inline const lisp::Value& original_alien_session_result() {
    static const auto declaration=lisp::read_one(R"LAXIS((defn alien-session-result (kind value)
  (if (member? kind '("alien-workspace-state" "alien-gitdep" "alien-source-file" "alien-travel-state" "alien-execute"))
    (if (alien-session-valid?)
      (if (git-shell-ok? value)
        (let ((lines (git-result-lines value)))
          (if (eq? kind "alien-workspace-state")
            (if (if (= (length lines) 4) (if (git-valid-sha? (at lines 3))
                  (alien-all? (fn (line) (if (eq? line "absent") true (git-valid-sha? line))) (take 3 lines)) false) false)
              (do (set alien-session-expected (if (eq? (car lines) "absent") "" (car lines)))
                (set alien-session-position (if (eq? (at lines 1) "absent") "" (at lines 1)))
                (set alien-session-tip (if (eq? (at lines 2) "absent") "" (at lines 2)))
                (set alien-session-base-oid (at lines 3))
                (if (eq? alien-session-kind "compose") (alien-session-next) (alien-session-source-next)))
              (alien-session-fail "Invalid workspace state." false)) unit)
          (if (eq? kind "alien-source-file")
            (if (if (null? lines) false
                  (if (member? (car lines) '("100644" "100755"))
                    (alien-all? (fn (line) (text-prefix? line "L:")) (cdr lines)) false))
              (do (set alien-session-files (append alien-session-files
                    (list (list alien-session-file-path (car lines)
                      (map (fn (line) (text-slice line 2 (text-length line))) (cdr lines))))))
                (alien-session-source-next))
              (alien-session-fail "Invalid source file response." false)) unit)
          (if (eq? kind "alien-gitdep")
            (if (if (> (length lines) 2) (git-valid-sha? (car lines)) false)
              (let ((parsed (host-layout-read (alien-join (cdr (cdr lines)) "\n")))
                    (stamp (host-layout-read (at lines 1))))
                (if (if (car parsed) (if (car stamp) (integer? (at stamp 1)) false) false)
                  (let ((deps (alien-gitdep (at parsed 1))))
                    (if (car deps)
                      (do (set alien-session-graph (append alien-session-graph (list (list alien-session-reading (at deps 1) (car lines) (at stamp 1)))))
                        (set alien-session-queue (alien-distinct (append alien-session-queue (at deps 1))))
                        (alien-session-next))
                      (alien-session-fail (text+ "Invalid .gitdep in " alien-session-reading ": " deps) true)))
                  (alien-session-fail (text+ "Invalid .gitdep in " alien-session-reading) true)))
              (alien-session-fail "Invalid branch snapshot." false)) unit)
          (if (eq? kind "alien-travel-state")
            (if (if (= (length lines) 7)
                  (alien-all? (fn (line) (if (eq? line "absent") true (git-valid-sha? line))) lines) false)
              (let ((redo (eq? alien-session-kind "redo")))
                (alien-session-confirm (text+ (if redo "Redo" "Undo") " workspace " alien-session-name "?")
                  (alien-travel-command alien-session-name (car lines)
                    (if (eq? (at lines 1) "absent") "" (at lines 1)) (at lines 2) (at lines 3)
                    (if (eq? (at lines 4) "absent") "" (at lines 4)) (at lines 5) (at lines 6) redo)))
              (alien-session-fail "Invalid transaction state." false)) unit)
          (if (eq? kind "alien-execute")
            (do (set alien-session-kind "") (set alien-session-conflict "")) unit))
        (alien-session-fail (text+ "Alien operation refused or failed:\n" value) false))
      (alien-session-fail "Repository changed; operation discarded." false)) unit)))LAXIS");
    return declaration;
}
inline const lisp::Value& original_alien_studio_command() {
    static const auto declaration=lisp::read_one(R"LAXIS((defn alien-studio-command (event arg)
  (alien-session-event event arg)
  (if (eq? event "alien-menu")
    (do (alien-studio-focus)
    (choose-action "Alien Git Tools" "alien-choice" '(("Plan inheritance (strict or structural)" "plan") ("Save immutable history to current branch" "save") ("List history references" "list") ("Read history reference" "read") ("Local branches and worktrees" "branches") ("Preview two-branch merge" "merge") ("Compose local workspace (.gitdep)" "compose") ("Materialize line edits" "materialize") ("Undo workspace transaction" "undo") ("Redo workspace transaction" "redo") ("List Alien workspaces" "workspaces")))) unit)
  (if (eq? event "alien-choice")
    (if (eq? arg "plan") (prompt-action "Alien inheritance preview" "(plan edits selected baseline) or (structural-plan edits selected baseline)" "alien-plan" "(structural-plan ((E1 cache nil nil (absent) (present (def cache 0)))) (E1) nil)")
      (if (eq? arg "save") (prompt-action "Save immutable history to checked-out branch" "(history edits); writes a local Git metadata reference" "alien-save-history" "(history ((E1 cache nil nil (absent) (present (def cache 0)))))")
        (if (eq? arg "list") (git-read "display" "git for-each-ref --format='%(refname) %(objectname)' refs/alien/history/")
          (if (eq? arg "read") (prompt-action "Read Alien history" "Exact history reference from List history references" "alien-read-history" "refs/alien/history/")
            (if (eq? arg "merge") (prompt-action "Preview two-branch merge" "(left-branch right-branch) as strings; no ref updates" "alien-merge-preview" "(\"main\" \"feature/example\")")
              (if (eq? arg "branches") (git-read "display" "git branch --list && git worktree list --porcelain") unit)))))) unit)
  (if (eq? event "alien-save-history") (alien-studio-save arg) unit)
  (if (eq? event "alien-read-history")
    (if (alien-studio-history-ref? arg) (git-read "display" (text+ "git check-ref-format " (git-shell-quote arg) " && git cat-file blob " (git-shell-quote arg))) (alien-studio-output "Expected an exact refs/alien/history/ reference.")) unit)
  (if (eq? event "alien-merge-preview")
    (let ((parsed (host-layout-read arg)))
      (if (car parsed)
        (let ((refs (at parsed 1)))
          (if (if (list? refs) (if (= (length refs) 2) (alien-all? string? refs) false) false)
            (let ((left (text+ "refs/heads/" (car refs))) (right (text+ "refs/heads/" (at refs 1))))
              (git-read "display" (text+ "git check-ref-format " (git-shell-quote left) " && git check-ref-format " (git-shell-quote right) " && git merge-tree --write-tree " (git-shell-quote left) " " (git-shell-quote right))))
            (alien-studio-output "Expected exactly two local branch names as strings.")))
        (alien-studio-output (text+ "Invalid branch names: " (at parsed 1))))) unit)
  (if (eq? event "alien-plan")
    (let ((parsed (host-layout-read arg)))
      (alien-studio-output (if (car parsed) (text+ "Alien Git Tools — preview only\n" (alien-plan-form (at parsed 1))) (text+ "Invalid data: " (at parsed 1))))) unit)))LAXIS");
    return declaration;
}
inline const lisp::Value& original_alien_travel_command() {
    static const auto declaration=lisp::read_one(R"LAXIS((defn alien-travel-command (name old position tip log next before after redo)
    (let ((ref (alien-shell-quote (alien-workspace-prefix name))))
        (text+ "set -eu; ref=" ref "; old=" (alien-shell-quote old) "; pos=" (alien-shell-quote position)
            "; tip=" (alien-shell-quote tip) "; log=" (alien-shell-quote log) "; next=" (alien-shell-quote next)
            "; before=" (alien-shell-quote before) "; after=" (alien-shell-quote after) "; "
            "target=" (if redo "$after" "$before") "; "
            "test \"$old\" = " (if redo "\"$before\"" "\"$after\"") "; "
            "if [ -z \"$next\" ]; then movement=\"delete $ref/position $pos\"; elif [ -z \"$pos\" ]; then movement=\"create $ref/position $next\"; else movement=\"update $ref/position $next $pos\"; fi; "
            "printf '%s\\n' start \"verify $ref/tip $tip\" \"verify $ref/journal/$log/before $before\" \"verify $ref/journal/$log/after $after\" "
            "\"update $ref/current $target $old\" \"$movement\" prepare commit | git update-ref --stdin; git rev-parse \"$ref/current\"; "))))LAXIS");
    return declaration;
}
}
