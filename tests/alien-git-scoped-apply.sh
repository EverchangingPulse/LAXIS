#!/usr/bin/env bash
# End-to-end scoped Compose in disposable repositories only. Usage:
# bash tests/alien-git-scoped-apply.sh qemu-aarch64 /path/to/lisp
set -euo pipefail
(( $# > 0 ))
cli=("$@")
source_root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
export GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
export GIT_AUTHOR_NAME=Fixture GIT_AUTHOR_EMAIL=fixture@localhost
export GIT_COMMITTER_NAME=Fixture GIT_COMMITTER_EMAIL=fixture@localhost
decode_command() { python3 -c 'import json,sys; print(json.load(sys.stdin))'; }
for format in sha1 sha256; do
  work="$tmp/$format"
  mkdir -p "$work"
  cd "$work"
  git init -q --template= --object-format="$format" .
  printf 'alpha\nbeta\ngamma\n' > demo.lxs
  git add demo.lxs
  git commit -qm base
  base=$(git rev-parse HEAD)
  git switch -q -c left
  printf "ALPHA's edit\nbeta\ngamma\n" > demo.lxs
  git commit -qam left
  left=$(git rev-parse HEAD)
  git switch -q -c right "$base"
  printf 'alpha\nBETA\ngamma\n' > demo.lxs
  printf 'independent file\n' > notes.txt
  git add demo.lxs notes.txt
  git commit -qm right
  right=$(git rev-parse HEAD)
  repo="$work"
  frame() {
    local commit=$1 oid
    oid=$(git rev-parse "$commit:demo.lxs")
    printf 'T:%s\nP:demo.lxs\nM:100644\nB:%s\nN:%s\n' "$commit" "$oid" "$(git cat-file -s "$oid")"
    git cat-file blob "$oid" | sed 's/^/L:/'
  }
  frame "$base" >"$tmp/base.frame"
  frame "$left" >"$tmp/left.frame"
  frame "$right" >"$tmp/right.frame"
  cat >"$tmp/preview.lxs" <<LAXIS
(load "$source_root/lib/alien-git.lxs")
(load "$source_root/ide/alien-git-scoped-merge.lxs")
(def plan (alien-scoped-conflict-command "$left" "$right"))
(assert-equal true (car plan))
(at plan 1)
LAXIS
  "${cli[@]}" eval "(load \"$tmp/preview.lxs\")" | decode_command >"$tmp/preview.sh"
  before=$(git for-each-ref --format='%(refname) %(objectname)')
  before_objects=$(git count-objects -v)
  bash "$tmp/preview.sh" >"$tmp/conflict.frame"
  test "$(git for-each-ref --format='%(refname) %(objectname)')" = "$before"
  test "$(git count-objects -v)" = "$before_objects"
  python3 - "$tmp" >"$tmp/frames.lxs" <<'PY'
import json,pathlib,sys
d=pathlib.Path(sys.argv[1])
for name in ("base","left","right","conflict"):
    rows=(d/f"{name}.frame").read_text().splitlines()
    print(f"(def {name}-frame (list "+" ".join(map(json.dumps,rows))+"))")
PY
  cat >"$tmp/apply.lxs" <<LAXIS
(load "$source_root/lib/alien-git.lxs")
(load "$source_root/ide/alien-git-scoped-merge.lxs")
(load "$tmp/frames.lxs")
(def baked-base (at (alien-scoped-parse-stage-file "$base" "demo.lxs" base-frame) 1))
(def ours (at (alien-scoped-parse-stage-file "$left" "demo.lxs" left-frame) 1))
(def theirs (at (alien-scoped-parse-stage-file "$right" "demo.lxs" right-frame) 1))
(def anchored (list (car baked-base) (at baked-base 1)))
(def contracts (list (list (list "left" "$left" "right" "$right" (list 'line "right" "demo.lxs" (car anchored) 2 "beta")) anchored '((2 "beta")))))
(def sides (list (list (list "$left" "demo.lxs") ours) (list (list "$right" "demo.lxs") theirs)))
(def conflicts (alien-scoped-parse-conflicts "$left" "$right" conflict-frame))
(assert-equal '("demo.lxs") (at conflicts 1))
(def result (alien-scoped-compose-preview "$left" "$right" (at conflicts 1) contracts sides))
(assert-equal true (car result))
(assert-equal '((1 "alpha" "ALPHA's edit") (2 "beta" "BETA")) (at (car (at (at result 1) 2)) 4))
(def entries (list (list "left" '("right") "$left" 1) (list "right" nil "$right" 0)))
(def apply-plan (alien-scoped-apply-command "demo" "$left" "" "" "" entries (at result 1) conflict-frame))
(assert-equal true (car apply-plan))
(at apply-plan 1)
LAXIS
  "${cli[@]}" eval "(load \"$tmp/apply.lxs\")" | decode_command >"$tmp/apply.sh"
  test "$(git count-objects -v)" = "$before_objects"
  test "$(git for-each-ref --format='%(refname) %(objectname)')" = "$before"
  cat >>"$tmp/apply.lxs" <<LAXIS
(def wrong-tree (with-at conflict-frame 2 "T:$left"))
(def wrong-plan (alien-scoped-apply-command "demo" "$left" "" "" "" entries (at result 1) wrong-tree))
(assert-equal true (car wrong-plan))
(at wrong-plan 1)
LAXIS
  "${cli[@]}" eval "(load \"$tmp/apply.lxs\")" | decode_command >"$tmp/wrong-tree.sh"
  if bash "$tmp/wrong-tree.sh" >/dev/null 2>&1; then echo 'mismatched preview tree accepted' >&2; exit 1; fi
  test "$(git count-objects -v)" = "$before_objects"
  test "$(git for-each-ref --format='%(refname) %(objectname)')" = "$before"
  git update-ref refs/heads/right "$base" "$right"
  if bash "$tmp/apply.sh" >/dev/null 2>&1; then echo 'stale source lease accepted' >&2; exit 1; fi
  test -z "$(git for-each-ref refs/alien/workspaces/demo/)"
  git update-ref refs/heads/right "$right" "$base"
  mkdir -p "$tmp/hooks"
  printf '#!/bin/sh\ntouch "%s"\n' "$tmp/hook-ran" >"$tmp/hooks/reference-transaction"
  chmod +x "$tmp/hooks/reference-transaction"
  git config core.hooksPath "$tmp/hooks"
  bash "$tmp/apply.sh" >"$tmp/applied"
  test ! -e "$tmp/hook-ran"
  ref=refs/alien/workspaces/demo/current
  test "$(git rev-parse "$ref^1")" = "$left"
  test "$(git rev-parse "$ref^2")" = "$right"
  test "$(git show "$ref:demo.lxs")" = "$(printf "ALPHA's edit\nBETA\ngamma")"
  test "$(git show "$ref:notes.txt")" = 'independent file'
  test -z "$(git status --porcelain)"
  test "$(git for-each-ref refs/heads --format='%(refname) %(objectname)')" = "$(printf '%s\n' "$before" | grep '^refs/heads/')"
  applied_refs=$(git for-each-ref --format='%(refname) %(objectname)')
  if bash "$tmp/apply.sh" >/dev/null 2>&1; then echo 'stale workspace lease accepted' >&2; exit 1; fi
  test "$(git for-each-ref --format='%(refname) %(objectname)')" = "$applied_refs"
  test ! -e "$tmp/hook-ran"
  printf 'PASS: %s read-only preview, mismatched tree refusal, line-wise apply, unrelated file, single leased transaction and unchanged branches/worktree\n' "$format"
done
mkdir -p "$tmp/inert-studio"
cp "$source_root/lib/alien-git.lxs" "$tmp/inert-studio/"
cp "$source_root/ide/alien-git-scoped-merge.lxs" "$tmp/inert-studio/"
sed -n '/^(def alien-session-root /,/^(defn alien-studio-command /p' \
  "$source_root/android/app/src/main/assets/studio.lxs" | sed '$d' >"$tmp/inert-studio/session.lxs"
cd "$tmp/inert-studio"
"${cli[@]}" run "$source_root/tests/alien-git-scoped-studio-fixture.lxs"
