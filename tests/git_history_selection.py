#!/usr/bin/env python3
"""Exercise Studio's History records against a disposable, real Git repository.

Usage: python3 tests/git_history_selection.py [emulator] path/to/lisp
"""
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
src = (root / "android/app/src/main/assets/studio.lxs").read_text()
chunks = re.split(r"(?m)(?=^\(defn [^\s(]+ \()", src)
defs = {f.split()[1]: f.split("\n(", 1)[0].strip() for f in chunks if f.startswith("(defn ")}
names = """member? git-lines git-result-lines git-valid-sha? git-report-commit
git-report-entries git-report-page-step git-history-page-size git-report-page-result git-history-page-options
git-report-parts git-history-short-id git-history-visible-commit? git-history-index
git-history-neighbors git-history-select git-history-diff git-history-compare
git-history-shortcut git-history-compare-controls git-report-row""".split()
setup = """
(def git-history-selection nil) (def git-history-targets nil)
(def git-history-latest "") (def git-history-page-edges (list "" ""))
(def git-report-items nil) (def git-ready true) (def git-history-page 0)
(def git-history-more false) (def git-compare-kind "") (def git-compare-left "")
(def git-compare-right "") (def compared nil)
(defn sequence-all? (f xs) (if (null? xs) true (if (f (car xs)) (sequence-all? f (cdr xs)) false)))
(defn max (a b) (if (> a b) a b)) (defn min (a b) (if (< a b) a b))
(defn git-tab-new () unit)
(defn git-compare-refresh () (set compared (list git-compare-kind git-compare-left git-compare-right)))
(defn same (a b) (if (eq? (text+ a) (text+ b)) true (error (text+ "Expected " b " but got " a))))
"""

def git(path, *args):
    return subprocess.check_output(["git", "-C", str(path), *args], text=True)

with tempfile.TemporaryDirectory() as work:
    repo = Path(work)
    git(repo, "init", "-q")
    git(repo, "config", "user.name", "Author | punctuation")
    git(repo, "config", "user.email", "test@example.invalid")
    for i in range(52):
        git(repo, "commit", "-q", "--allow-empty", "-m", f"Commit {i} | pipe · Ω")
    ids = git(repo, "log", "--format=%H").splitlines()
    opts = ["log", "--graph", "--no-color", "--date=short",
            "--format=LAXIS-COMMIT:%H %x1f%ad · %an %d%x1f%s"]
    def page(args):
        return json.dumps("$ git log\n" + git(repo, *opts, *args) + "[exit 0]\n", ensure_ascii=False).replace("\\u001f", "\x1f")
    h = [json.dumps(i) for i in ids]
    fixture = "\n".join([str(root / "lib/ui.lxs"), setup, *[defs[n] for n in names]])
    fixture = fixture.replace(str(root / "lib/ui.lxs"), '(load ' + json.dumps(str(root / "lib/ui.lxs")) + ')', 1)
    fixture += f'''
(same (git-history-page-options) " --skip=0 -n 51 ")
(git-report-page-result {page(["-n", "51"])})
(same (length git-report-items) 50)
(same git-history-more true)
(same git-history-latest {h[0]})
(same (car (git-report-parts (car git-report-items))) "Commit 51 | pipe · Ω")
(same (git-history-neighbors {h[0]}) (list {h[1]} "" {h[0]}))
(git-history-select {h[0]})
(same (at (git-history-shortcut {h[0]} "Compare with latest" "latest") 0) "label")
(same (at (git-history-shortcut "" "Compare to following" "following") 0) "label")
(git-history-compare "latest")
(same compared nil)
(set git-history-selection nil)
(same (git-history-neighbors {h[49]}) (list {h[50]} {h[48]} {h[0]}))
(git-history-select {h[49]})
(git-history-select {h[49]})
(same (length git-history-selection) 1)
(set git-history-page 1)
(same (git-history-page-options) " --skip=49 -n 52 ")
(git-report-page-result {page(["--skip=49", "-n", "52"])})
(same (length git-report-items) 2)
(same git-history-more false)
(same (git-history-neighbors {h[50]}) (list {h[51]} {h[49]} {h[0]}))
(same (git-history-neighbors {h[51]}) (list "" {h[50]} {h[0]}))
(git-history-select {h[50]})
(git-history-select {h[51]})
(same (length git-history-selection) 2)
(same (at (at (at (git-report-row (car git-report-items)) 6) 2) 0) "row")
(same (at (at (at (at (at (git-report-row (car git-report-items)) 6) 2) 6) 1) 2) "history-picked")
(same (at (at (at (at (at (git-report-row (at git-report-items 1)) 6) 2) 6) 1) 2) "disabled")
(git-history-compare "latest")
(same compared nil)
(git-history-compare "pair")
(same compared (list "commits" {h[49]} {h[50]}))
(git-history-select {h[51]})
(git-history-compare "previous")
(same compared (list "commits" {h[49]} {h[50]}))
(git-history-compare "following")
(same compared (list "commits" {h[51]} {h[50]}))
(git-history-select {h[50]})
(git-history-compare "previous")
(same compared (list "commits" {h[51]} {h[50]}))
(git-history-select {h[51]})
(git-history-compare "latest")
(same compared (list "commits" {h[51]} {h[0]}))
(print "History selection and comparison checks passed")
'''
    source = repo / "fixture.lxs"
    source.write_text(fixture)
    subprocess.run(sys.argv[1:] + ["run", str(source)], check=True)
