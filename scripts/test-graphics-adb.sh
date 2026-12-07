#!/usr/bin/env bash
set -Eeuo pipefail
cd "$(dirname "$0")/.."
package=org.nativelisp.studio
component=$package/.GraphicsTestActivity
if ! command -v adb >/dev/null; then echo 'Install adb: pkg install android-tools'; exit 2; fi
ADB=(adb)
if [[ -n ${ANDROID_SERIAL:-} ]]; then ADB+=(-s "$ANDROID_SERIAL"); fi
"${ADB[@]}" get-state | grep -qx device || { echo 'Connect ADB using wireless debugging first.'; exit 2; }
"${ADB[@]}" shell run-as "$package" id || { echo 'Install the debug graphics-host APK first.'; exit 2; }
if (($#)); then cases=("$@"); else cases=(tests/android-graphics/*); fi
stamp=$(date +%Y%m%d-%H%M%S)-$$
out="$PWD/graphics-apk-results/$stamp"
mkdir -p "$out"
exec > >(tee "$out/summary.txt") 2>&1
pass=0; fail=0; index=0
for case_dir in "${cases[@]}"; do
    ((index+=1))
    name=$(basename "$case_dir")
    case "$name" in
        01-primitives) source=draw-primitives.lxs; handler= ;;
        02-images) source=image-clipping.lxs; handler= ;;
        03-button) source=button-click-setup.lxs; handler=assert-button-click.lxs ;;
        04-miss) source=button-miss-setup.lxs; handler=assert-button-miss.lxs ;;
        05-timed-object) source=timed-sprite-setup.lxs; handler=reverse-sprite-motion.lxs ;;
        *) source=source.lxs; handler=handler.lxs ;;
    esac
    [[ -d "$case_dir" && -f "$case_dir/$source" && -f "$case_dir/before.tsv" ]] || { echo "Invalid test directory: $case_dir"; exit 2; }
    id="$stamp-$index"
    remote="files/graphics-tests/$id"
    local_out="$out/$index-$name"
    mkdir -p "$local_out"
    echo "=== $name ==="
    "${ADB[@]}" shell "run-as $package mkdir -p $remote"
    "${ADB[@]}" shell -T "run-as $package sh -c 'cat > $remote/source.lxs'" < "$case_dir/$source"
    if [[ -n "$handler" && -f "$case_dir/$handler" ]]; then
        "${ADB[@]}" shell -T "run-as $package sh -c 'cat > $remote/handler.lxs'" < "$case_dir/$handler"
    fi
    for file in before.tsv after.tsv tap.txt image.ppm; do
        [[ -f "$case_dir/$file" ]] || continue
        "${ADB[@]}" shell -T "run-as $package sh -c 'cat > $remote/$file'" < "$case_dir/$file"
    done
    launch=$("${ADB[@]}" shell am start -W --activity-new-task --activity-clear-task -n "$component" --es run_id "$id" 2>&1) || true
    echo "$launch"
    if grep -qiE 'Error:|Exception|Permission Denial' <<< "$launch"; then echo 'Cannot launch graphics host; check APK version.'; exit 2; fi
    deadline=$((SECONDS+${GRAPHICS_TIMEOUT:-60})); tapped=0; result=TIMEOUT
    while ((SECONDS<deadline)); do
        status=$("${ADB[@]}" exec-out run-as "$package" cat "$remote/status.txt" 2>/dev/null || true)
        case "$status" in
            PASS|FAIL) result=$status; break ;;
            READY\ *)
                if ((tapped==0)); then
                    read -r _ x y extra <<< "$status"
                    [[ "$x" =~ ^[0-9]+$ && "$y" =~ ^[0-9]+$ && -z ${extra:-} ]] || { echo "Invalid tap coordinates: $status"; break; }
                    echo "Injecting touch at $x $y"
                    "${ADB[@]}" shell input tap "$x" "$y"
                    tapped=1
                fi ;;
        esac
        sleep 0.25
    done
    for file in report.txt before.png after.png; do
        if "${ADB[@]}" exec-out run-as "$package" cat "$remote/$file" > "$local_out/$file" 2>/dev/null; then :; else rm -f "$local_out/$file"; fi
    done
    [[ ! -s "$local_out/report.txt" ]] || cat "$local_out/report.txt"
    if [[ "$result" == PASS ]]; then ((pass+=1)); else
        ((fail+=1)); echo "FAIL: $result"
        "${ADB[@]}" logcat -d -t 250 > "$local_out/logcat.txt" 2>&1 || true
    fi
done
printf '\nGraphics APK: %s passed, %s failed\nReports: %s\n' "$pass" "$fail" "$out"
((fail==0))
