#pragma once
#include "lisp.hpp"

namespace laxis::native::artifact {
inline const lisp::Value& scoped_alien_ordinary_result() {
    static const auto declaration=lisp::read_one(R"LAXIS((defn alien-session-ordinary-result (kind value)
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
                  (let ((deps (alien-scoped-gitdep (at parsed 1))))
                    (if (car deps)
                      (do (set alien-session-graph (append alien-session-graph (list (list alien-session-reading (at deps 1) (car lines) (at stamp 1)))))
                        (set alien-session-queue (alien-distinct (append alien-session-queue (at deps 1))))
                        (set alien-session-scopes (append alien-session-scopes
                          (map (fn (clause) (list alien-session-reading clause)) (at deps 2))))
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

inline bool studio_scoped_alien_definition(const lisp::Value& source) {
    static const lisp::Value declarations[]={
        lisp::read_one(R"LAXIS((defn alien-session-reset ()
  (set alien-session-command "") (set alien-session-conflict "") (set alien-session-queue nil)
  (set alien-session-graph nil) (set alien-session-reading "") (set alien-session-kind "")
  (set alien-session-scopes nil) (set alien-session-scope-queue nil)
  (set alien-session-scope-current nil) (set alien-session-scope-bases nil)
  (set alien-session-scope-side-queue nil) (set alien-session-scope-side-current nil)
  (set alien-session-scope-sides nil)
  (set alien-session-scope-entries nil) (set alien-session-scope-comparison nil)
  (set alien-session-scope-preview nil)
  (set alien-session-root "") (set alien-session-project "")))LAXIS"),
        lisp::read_one(R"LAXIS((defn alien-session-scope-preview-start ()
  (let ((pair (alien-scoped-preview-pair alien-session-base-oid
                 alien-session-scope-entries alien-session-scope-bases)))
    (if (car pair)
      (let ((command (alien-scoped-conflict-command (at pair 1) (at pair 2))))
        (if (car command)
          (do (set alien-session-scope-comparison pair)
            (alien-session-read "alien-scope-conflicts" (at command 1)))
          (alien-session-fail "Could not construct an isolated scoped preview." true)))
      (alien-session-fail (text+ "Cannot preview this scoped composition: " pair) true)))))LAXIS"),
        lisp::read_one(R"LAXIS((defn alien-session-scope-review (preview rows)
  (let ((review (alien-scoped-preview-review preview))
        (apply-plan (alien-scoped-apply-command alien-session-name alien-session-base-oid
                      alien-session-expected alien-session-position alien-session-tip
                      alien-session-scope-entries preview rows)))
    (if (car apply-plan)
      (if (< (text-length review) 125000)
        (do (set alien-session-scope-preview preview)
          (alien-studio-output
            (text+ "Scoped Compose preview (read-only):\n" review "\nNo workspace changes were made."))
          (alien-session-confirm "Apply the reviewed line-by-line preview to the local Alien workspace?"
            (at apply-plan 1)))
        (alien-session-fail "Scoped Compose preview is too large to review in Studio." true))
      (alien-session-fail (text+ "Scoped Compose was not staged: " apply-plan) true)))))LAXIS"),
        lisp::read_one(R"LAXIS((defn alien-session-scope-check-conflicts (left right rows)
  (let ((conflicts (alien-scoped-parse-conflicts left right rows)))
    (if (car conflicts)
      (let ((preview (alien-scoped-compose-preview left right (at conflicts 1)
                       alien-session-scope-bases alien-session-scope-sides)))
        (if (car preview) (alien-session-scope-review (at preview 1) rows)
          (alien-session-fail (text+ "Scoped Compose cannot resolve every conflict: " preview) true)))
      (alien-session-fail (text+ "Invalid isolated merge result: " conflicts) true)))))LAXIS"),
        lisp::read_one(R"LAXIS((defn alien-session-scope-conflict-result (value)
  (if (if (eq? alien-session-kind "compose") (alien-session-valid?) false)
    (if (git-shell-ok? value)
      (alien-session-scope-check-conflicts (at alien-session-scope-comparison 1)
        (at alien-session-scope-comparison 2) (git-result-lines value))
      (alien-session-fail "Isolated Git preview failed; workspace unchanged." true))
    (alien-session-fail "Repository or Compose session changed; no scoped merge was applied." false))))LAXIS"),
        lisp::read_one(R"LAXIS((defn alien-session-scope-side-next ()
  (if (null? alien-session-scope-side-queue)
    (alien-session-scope-preview-start)
    (let ((query (car alien-session-scope-side-queue)))
      (let ((command (alien-scoped-stage-file-command (car query) (at query 1))))
        (if (car command)
          (do (set alien-session-scope-side-queue (cdr alien-session-scope-side-queue))
            (set alien-session-scope-side-current query)
            (alien-session-read "alien-scope-side" (at command 1)))
          (alien-session-fail "Invalid scoped branch snapshot request." true)))))))LAXIS"),
        lisp::read_one(R"LAXIS((defn alien-session-scope-side-result (value)
  (if (if (eq? alien-session-kind "compose") (alien-session-valid?) false)
    (if (git-shell-ok? value)
      (let ((query alien-session-scope-side-current))
        (let ((snapshot (alien-scoped-parse-stage-file (car query) (at query 1) (git-result-lines value))))
          (if (car snapshot)
            (do (set alien-session-scope-sides (append alien-session-scope-sides (list (list query (at snapshot 1)))))
              (alien-session-scope-side-next))
            (alien-session-fail (text+ "Invalid scoped branch snapshot: " snapshot) true))))
      (alien-session-fail "A pinned branch file could not be read; workspace unchanged." true))
    (alien-session-fail "Repository or Compose session changed; no scoped merge was applied." false))))LAXIS"),
        lisp::read_one(R"LAXIS((defn alien-session-scope-base-next ()
  (if (null? alien-session-scope-queue)
    (do (set alien-session-scope-side-queue (alien-scoped-side-queries alien-session-scope-bases))
      (alien-session-scope-side-next))
    (let ((query (car alien-session-scope-queue)))
      (let ((read-plan (alien-scoped-base-command query)))
        (if (car read-plan)
          (do (set alien-session-scope-queue (cdr alien-session-scope-queue))
            (set alien-session-scope-current query)
            (alien-session-read "alien-scope-base" (at read-plan 1)))
          (alien-session-fail (text+ "Invalid scoped dependency read: " read-plan) true)))))))LAXIS"),
        lisp::read_one(R"LAXIS((defn alien-session-scope-start (entries)
  (let ((queries (alien-scoped-prepare-queries alien-session-scopes entries)))
    (if (car queries)
      (do (set alien-session-scope-bases nil)
        (set alien-session-scope-entries entries)
        (set alien-session-scope-queue (at queries 1))
        (alien-session-scope-base-next))
      (alien-session-fail (text+ "Unable to pin scoped dependencies: " queries) true)))))LAXIS"),
        lisp::read_one(R"LAXIS((defn alien-session-scope-result (value)
  (if (if (eq? alien-session-kind "compose") (alien-session-valid?) false)
    (if (git-shell-ok? value)
      (let ((rows (git-result-lines value)) (query alien-session-scope-current))
        (if (if (cons? rows) (text-prefix? (car rows) "T:") false)
          (let ((clause (at query 4)))
            (let ((snapshot (alien-scoped-parse-stage-file (alien-scoped-snapshot-value (car rows))
                              (at clause 2) rows)))
              (if (car snapshot)
                (let ((base (list (car (at snapshot 1)) (at (at snapshot 1) 1))))
                  (let ((verified (alien-scoped-check-base clause base)))
                    (if (car verified)
                      (do (set alien-session-scope-bases
                            (append alien-session-scope-bases (list (list query base (at verified 1)))))
                        (alien-session-scope-base-next))
                      (alien-session-fail (text+ "Invalid scoped dependency anchor: " verified) true))))
                (alien-session-fail (text+ "Invalid scoped merge-base response: " snapshot) true))))
          (alien-session-fail "Invalid scoped merge-base response." true)))
      (alien-session-fail "Scoped merge base could not be pinned uniquely; workspace unchanged." true))
    (alien-session-fail "Repository or Compose session changed; no scoped merge was applied." false))))LAXIS"),
        lisp::read_one(R"LAXIS((defn alien-session-next ()
  (if (null? alien-session-queue)
    (let ((order (alien-session-order alien-session-selected alien-session-graph)))
      (if (car order)
        (let ((entries (map (fn (name) (alien-find name alien-session-graph)) (at order 1))))
          (if (eq? alien-session-base-oid (at (alien-find (text-slice alien-session-base 11 (text-length alien-session-base)) entries) 2))
          (if (null? alien-session-scopes)
            (alien-session-confirm (text+ "Compose " alien-session-name " from " (at order 1) "?")
              (alien-compose-command alien-session-name alien-session-base-oid alien-session-expected alien-session-position alien-session-tip entries))
            (alien-session-scope-start entries))
          (alien-session-fail "Base branch moved while resolving dependencies." false)))
        (alien-session-fail (text+ "Branch dependency conflict: " order) true)))
    (let ((name (car alien-session-queue)))
      (set alien-session-queue (cdr alien-session-queue))
      (if (not (null? (alien-find name alien-session-graph))) (alien-session-next)
        (do (set alien-session-reading name)
          (let ((ref (alien-shell-quote (text+ "refs/heads/" name))))
            (alien-session-read "alien-gitdep"
              (text+ "set -eu; ref=" ref "; git check-ref-format \"$ref\"; oid=$(git rev-parse --verify \"$ref^{commit}\"); printf '%s\\n' \"$oid\"; git show -s --format=%ct \"$oid\"; "
                "if git cat-file -e \"$oid:.gitdep\" 2>/dev/null; then git cat-file blob \"$oid:.gitdep\"; else printf '(depends)\\n'; fi")))))))))LAXIS"),
        lisp::read_one(R"LAXIS((defn alien-session-result (kind value)
  (if (eq? kind "alien-scope-base") (alien-session-scope-result value)
    (if (eq? kind "alien-scope-side") (alien-session-scope-side-result value)
      (if (eq? kind "alien-scope-conflicts") (alien-session-scope-conflict-result value)
        (alien-session-ordinary-result kind value))))))LAXIS"),
    };
    for (const auto& declaration:declarations) if (source==declaration) return true;
    return source==scoped_alien_ordinary_result();
}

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
