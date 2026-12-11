#!/usr/bin/env bash
# Offline extraction and direct ARM64 lowering of a build-owned Studio seed.
set -euo pipefail
profile=0
if [[ ${1:-} == --native-launch ]]; then
    profile=2
    [[ $# == 5 ]] || { echo "Native launch requires an explicit build-owned entry source" >&2; exit 2; }
    entry=$(realpath -- "$2")
    shift 2
elif [[ ${1:-} == --first-stage ]]; then
    profile=1
    shift
fi
if (( $# != 3 )); then echo "Usage: $0 [--first-stage | --native-launch ENTRY_SOURCE] LAXIS_BOOTSTRAP STUDIO_SOURCE OUTPUT_ASSEMBLY" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
source=$(realpath -- "$2")
out=$(realpath -- "$(dirname -- "$3")")/$(basename -- "$3")
root=$(cd -- "$(dirname -- "$0")" && pwd)
managed="$root/integrated/managed"
work=$(mktemp -d)
pending=
trap 'rm -rf -- "$work"; if [[ -n "$pending" ]]; then rm -f -- "$pending"; fi' EXIT
[[ ! -L "$out" && ( ! -e "$out" || -f "$out" ) ]] || exit 2
cd "$work"
head -c 1048577 -- "$source" > studio.lxs
size=$(wc -c < studio.lxs)
(( size > 0 && size <= 1048576 )) || { echo "Studio seed source size limit" >&2; exit 2; }
cp "$root/android-runtime/workspace_seed_policy.lxs" policy.lxs
if (( profile )); then cp "$root/android-runtime/studio_first_stage.lxs" first_stage.lxs; fi
if (( profile==2 )); then
    cp "$root/android-runtime/studio_launch.lxs" launch.lxs
    head -c 262145 -- "$entry" > entry.lxs
    (( $(wc -c < entry.lxs) <= 262144 )) || { echo "Studio entry source size limit" >&2; exit 2; }
fi
{
    for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
        closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
        standalone-reader-backend closed-source-units closed-callbacks closed-startup closed-boxed-startup workspace-seed-producer; do
        cat -- "$managed/arm64-$unit.lxs"; printf '\n'
    done
    cat <<'LXS'
(defn stage-policy ()
    (arm64-standalone-reader-unit (read (text+ "(" (read-text-file "first_stage.lxs") "\n)"))
        '((stage_session_valid 1 "laxis_studio_first_stage_session_valid")
          (stage_fd_valid 1 "laxis_studio_first_stage_fd_valid")
          (stage_activate 2 "laxis_studio_first_stage_activate")
          (stage_seed 1 "laxis_aot_seed_workspace")
          (stage_companions 1 "laxis_aot_seed_companions")
          (stage_report 4 "laxis_studio_first_stage_report"))))
(defn launch-bindings (defs)
    (if (null? defs) nil
        (cons (list (text+ (at (car defs) 1)) 11) (launch-bindings (cdr defs)))))
(defn launch-defaults-match? (forms expected)
    (if (null? forms) false
        (let ((form (car forms)))
            (if (if (arm64-phase-form? form 'def 3)
                    (eq? (at form 1) (at expected 1)) false)
                (eq? (text+ (at form 2)) (text+ (at expected 2)))
                (launch-defaults-match? (cdr forms) expected)))))
(defn launch-has-dispatch? (definitions)
    (if (null? definitions) false
        (if (if (arm64-source-head? (car definitions) 'defn)
                (eq? (at (car definitions) 1) 'studio-dispatch) false) true
            (launch-has-dispatch? (cdr definitions)))))
(defn launch-dispatch (definitions bindings)
    (if (launch-has-dispatch? definitions)
        (let ((form (arm64-boxed-entry-definition definitions "studio-dispatch" nil)))
            (arm64-require (if (list? (at form 2)) (= (length (at form 2)) 3) false)
                "studio-dispatch must take event, argument and edited buffer")
            (text+ (arm64-boxed-linked-entry-with-state form 1 nil bindings)
                ".text\n.global laxis_aot_studio_dispatch\n.hidden laxis_aot_studio_dispatch\n"
                ".type laxis_aot_studio_dispatch,%function\n.set laxis_aot_studio_dispatch,.Llinked_boxed_1\n"))
        ""))
(defn launch-policy (forms)
    (arm64-require (launch-defaults-match? forms '(def layout-mode-override (quote auto)))
        "Studio layout-mode default changed")
    (arm64-require (launch-defaults-match? forms '(def layout-accessory-enabled true))
        "Studio layout-accessory default changed")
    (arm64-require (launch-defaults-match? forms '(def layout-preferences-path "ide/layout-preferences.lxd"))
        "Studio layout preferences path changed")
    (let ((definitions (read (text+ "(" (read-text-file "entry.lxs") "\n)")))
          (bindings (append '(("%studio-workspace-capability" 12)
                               ("layout-mode-override" 11) ("layout-accessory-enabled" 11))
                    (launch-bindings (arm64-workspace-first-defs forms)))))
      (let ((entry (arm64-boxed-entry-definition definitions "studio-entry" nil)))
        (arm64-require (null? (at entry 2)) "studio-entry must take zero arguments")
        (text+
            (arm64-standalone-reader-unit (read (text+ "(" (read-text-file "launch.lxs") "\n)"))
                '((launch_first 3 "laxis_studio_launch_first")
                  (launch_services 6 "laxis_studio_launch_services")
                  (launch_preferences 2 "laxis_studio_launch_preferences")
                  (launch_entry 2 "laxis_studio_launch_entry")
                  (launch_report 4 "laxis_studio_launch_report")))
            (arm64-boxed-linked-entry-with-state entry 0 nil bindings)
            ".text\n.global laxis_aot_studio_entry\n.hidden laxis_aot_studio_entry\n"
            ".type laxis_aot_studio_entry,%function\n.set laxis_aot_studio_entry,.Llinked_boxed_0\n"
            (launch-dispatch definitions bindings)))))
(defn emit (profile)
    (let ((forms (read (text+ "(" (read-text-file "studio.lxs") "\n)"))))
        (list true (text+
            (arm64-standalone-reader-unit (read (text+ "(" (read-text-file "policy.lxs") "\n)")) nil)
            (arm64-workspace-seed forms)
            (if (< 0 (read profile)) (text+ (arm64-workspace-first-state forms) (arm64-workspace-companion-assembly forms) (stage-policy)) "")
            (if (= (read profile) 2) (launch-policy forms) "")))))

LXS
} > compiler.lxs
"$bootstrap" call-task "$work/compiler.lxs" emit "$profile" > generated.S
test -s generated.S
pending=$(mktemp -- "$(dirname -- "$out")/.laxis-seed-assembly.XXXXXXXX")
sed '$ {/^[[:space:]]*$/d;}' generated.S > "$pending"
mv -fT -- "$pending" "$out"
pending=
