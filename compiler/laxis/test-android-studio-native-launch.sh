#!/usr/bin/env bash
set -euo pipefail
root=$(cd -- "$(dirname -- "$0")" && pwd)
studio="$root/../../android/app/src/main/assets/studio.lxs"
if [[ ${1:-} == --verify-android-starter-jni-runtime ]]; then
    (( $# == 5 || $# == 6 )) || { echo "Usage: $0 --verify-android-starter-jni-runtime BOOTSTRAP LLVM_BIN QEMU STUDIO_ARCHIVE_DIR [STOCK_CLI]" >&2; exit 2; }
    B=$(realpath -- "$2"); L=$(realpath -- "$3"); qemu=$(realpath -- "$4"); runtime=$(realpath -- "$5")
    studio_cli=
    if (( $# == 6 )); then studio_cli=$(realpath -- "$6"); fi
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    C="$L/aarch64-linux-android26-clang"
    cd "$work"
    bash "$root/build-native-workspace-seed-assembly.sh" --starter-journal-companion "$B" owner.S abi.S
    bash "$root/build-standalone-aot-envelope-assembly.sh" --studio-preview-starter-jni "$B" jni.S
    # The test seeds an already-live JNI token from the real Studio owner.
    # These aliases are test-only; there is no corresponding Java API.
    cat >> jni.S <<'ASM'
.global proof_sj_slots
.hidden proof_sj_slots
.set proof_sj_slots,laxis_sj_slots
.global proof_sj_starter_slots
.hidden proof_sj_starter_slots
.set proof_sj_starter_slots,laxis_sj_starter_slots
ASM
    cat > probe.S <<'ASM'
.macro addr reg,name
    adrp \reg,\name
    add \reg,\reg,:lo12:\name
.endm
.macro chk code
    mov x28,#\code
    tbnz x0,#63,fail
.endm
.text
.global main
main:
    stp x29,x30,[sp,#-96]!
    stp x19,x20,[sp,#16]
    stp x21,x22,[sp,#32]
    stp x23,x24,[sp,#48]
    stp x25,x26,[sp,#64]
    stp x27,x28,[sp,#80]
    mov x19,x1
    ldr x0,[x19,#8]
    mov w1,#0xc000
    mov w2,#0
    bl open
    sxtw x0,w0
    chk 11
    mov x20,x0
    ldr x0,[x19,#16]
    mov w1,#0xc000
    mov w2,#0
    bl open
    sxtw x0,w0
    chk 12
    mov x21,x0
    mov x0,x20
    mov x1,#0
    mov x2,#0
    mov x3,#0
    mov x4,#0
    addr x5,start_sink
    mov x6,#0
    addr x7,owner_out
    stp xzr,xzr,[sp,#-16]!
    bl laxis_studio_owner_start
    add sp,sp,#16
    chk 13
    bl proof_sj_slots
    mov x22,x0
    addr x23,owner_out
    ldr x23,[x23]
    mov x24,#123
    stp x24,x23,[x22]
    bl proof_sj_starter_slots
    mov x25,x0
    addr x0,jni
    mov x1,#0
    mov x2,x24
    mov x3,#0
    mov x4,x21
    addr x5,arg
    addr x6,empty
    bl Java_org_nativelisp_studio_StudioActivity_nativeStarterRequestLinked
    mov x28,#14
    cbz x0,fail
    ldr x9,[x25]
    cbz x9,fail
    addr x26,out
    mov x0,x26
    addr x1,prefix
    mov x2,#13
    bl memcmp
    mov x28,#15
    cbnz x0,fail
    addr x0,idbytes
    add x1,x26,#13
    mov x2,#32
    bl memcpy
    addr x0,jni
    mov x1,#0
    mov x2,x24
    mov x3,#1
    mov x4,x21
    addr x5,arg
    addr x6,issued
    bl Java_org_nativelisp_studio_StudioActivity_nativeStarterRequestLinked
    mov x28,#16
    cbz x0,fail
    mov x0,x26
    addr x1,committed
    mov x2,#18
    bl memcmp
    mov x28,#17
    cbnz x0,fail
    addr x0,jni
    mov x1,#0
    mov x2,x24
    bl Java_org_nativelisp_studio_StudioActivity_nativeCloseLinked
    mov x28,#18
    ldr x9,[x22]
    cbnz x9,fail
    ldr x9,[x25]
    cbnz x9,fail
    addr x0,jni
    mov x1,#0
    mov x2,x24
    mov x3,#0
    mov x4,x21
    addr x5,arg
    addr x6,empty
    bl Java_org_nativelisp_studio_StudioActivity_nativeStarterRequestLinked
    mov x28,#19
    cbz x0,fail
    mov x0,x26
    addr x1,refused
    mov x2,#7
    bl memcmp
    mov x28,#20
    cbnz x0,fail
    mov x0,#0
    b done
fail:
    mov x0,x28
done:
    ldp x27,x28,[sp,#80]
    ldp x25,x26,[sp,#64]
    ldp x23,x24,[sp,#48]
    ldp x21,x22,[sp,#32]
    ldp x19,x20,[sp,#16]
    ldp x29,x30,[sp],#96
    ret
start_sink:
    mov x0,#0
    ret
get_length:
    ldr x0,[x1]
    ret
new_bytes:
    addr x0,reply
    str x1,[x0]
    ret
get_bytes:
    ldr x1,[x1,#8]
    add x1,x1,x2
    mov x0,x4
    mov x2,x3
    b memcpy
set_bytes:
    ldr x0,[x1,#8]
    add x0,x0,x2
    mov x1,x4
    mov x2,x3
    b memcpy
no_exception:
    mov x0,#0
    ret
.data
.p2align 3
jni: .quad table
table:
    .zero 171*8
    .quad get_length
    .zero (176-172)*8
    .quad new_bytes
    .zero (200-177)*8
    .quad get_bytes
    .zero (208-201)*8
    .quad set_bytes
    .zero (228-209)*8
    .quad no_exception
reply: .quad 0, out
arg: .quad argument_end-argument, argument
issued: .quad 32,idbytes
empty: .quad 0,0
argument: .ascii "(\"jni-starter\" \"JNI Starter\" \"org.example.jnistarter\")"
argument_end:
prefix: .ascii "[true,[true,\""
committed: .ascii "[true,[\"committed\""
refused: .ascii "[false,"
.bss
.p2align 3
owner_out: .zero 8
out: .zero 8192
idbytes: .zero 32
ASM
    "$C" -c jni.S -o jni.o
    "$C" -c owner.S -o owner.o
    "$C" -DLAXIS_STARTER_COMPANION_ONLY -DLAXIS_ENABLE_STARTER_FILESYSTEM -DLAXIS_ENABLE_STARTER_OWNER \
        -DLAXIS_ENABLE_STARTER_OWNER_BRIDGE -DLAXIS_ENABLE_STARTER_JOURNAL_IO -DLAXIS_ENABLE_STARTER_JOURNAL_COMPOSITE \
        -DLAXIS_ENABLE_STARTER_INTENT_DIGEST -DLAXIS_ENABLE_STARTER_OWNER_SERVICE -c abi.S -o abi.o
    "$C" -static -nostdlib++ -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384 \
        -Wl,--wrap=laxis_studio_launch_services,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64 \
        probe.S jni.o owner.o abi.o -Wl,--start-group "$runtime/"liblaxis_*.a -Wl,--end-group -lz -lm -o probe.lxc
    mkdir -m700 workspace storage
    mkdir -m700 workspace/projects
    timeout 120 "$qemu" ./probe.lxc "$work/workspace" "$work/storage"
    test -s workspace/projects/jni-starter/app.lxd
    [[ $(find storage/laxis-starter-journal -maxdepth 1 -type f | wc -l) == 2 ]]
    echo 'PASS: ARM64 JNI issue and publish, retire both native owners, refuse the retired token'
    if [[ -n $studio_cli ]]; then
        fixture="$root/tests/native-named-project-workspace-unit.lxs"
        mkdir -p workspace/projects/cli/src workspace/projects/incomplete
        "$B" call-task "$fixture" emit-native-named-project-workspace-file scalar-project > workspace/projects/cli/cli.lxp
        editor_text=$'; untouched editor buffer\n(+ 19 23)'
        printf '%s' "$editor_text" > workspace/projects/cli/src/main.lxs
        printf '(' > workspace/projects/incomplete/incomplete.lxp
        timeout 120 "$qemu" "$studio_cli" studio-request "$work/workspace" \
            switch-project cli '' file-command choose-project "$editor_text" panel Editor "$editor_text" > chooser.lxd
        cat -- "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
            "$root/../../scripts/linked-standalone-manifest.lxs" "$fixture" > chooser.lxs
        "$B" call-task chooser.lxs verify-native-starter-project-chooser chooser.lxd "$editor_text"
    fi
    exit 0
fi
if [[ ${1:-} == --verify-android-starter-event-routing ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --verify-android-starter-event-routing JAVA ANDROID_JAR READELF LINKED_STUDIO_ELF" >&2; exit 2; }
    java=$(realpath -- "$2"); android_jar=$(realpath -- "$3")
    readelf=$(realpath -- "$4"); linked=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    sources="$root/../../android/app/src/main/java"
    find "$sources" -type f -name '*.java' ! -name EditorSourceDebugger.java -print |
        sort | sed 's/.*/"&"/' > "$work/sources.lxd"
    "$java" -m jdk.compiler/com.sun.tools.javac.Main -Xlint:-options \
        -source 17 -target 17 -cp "$android_jar" -d "$work/classes" @"$work/sources.lxd"
    "$java" -m jdk.jdeps/com.sun.tools.javap.Main -cp "$work/classes" -p -s -c \
        org.nativelisp.studio.StudioActivity org.nativelisp.studio.StudioStandaloneExport > "$work/bytecode.lxd"
    "$readelf" --dyn-syms -W "$linked" > "$work/symbols.lxd"
    if grep -Fq 'nativeNewProject' "$work/bytecode.lxd" ||
       grep -Fq 'Java_org_nativelisp_studio_StudioStandaloneExport_nativeNewProject' "$work/symbols.lxd"; then
        echo 'Android New App still uses the retired C++ creator' >&2
        exit 1
    fi
    grep -A1 -F 'nativeStarterRequestLinked(long, int, int, byte[], byte[]);' "$work/bytecode.lxd" |
        grep -Fq 'descriptor: (JII[B[B)[B'
    grep -Fq 'Method nativeStarterRequestLinked:(JII[B[B)[B' "$work/bytecode.lxd"
    grep -Fq 'InterfaceMethod org/nativelisp/studio/StudioStandaloneExport$Host.reviewStarter' "$work/bytecode.lxd"
    for method in nativeStarterAvailableLinked nativeStarterRequestLinked nativeCloseLinked nativeReadWindowPreviewLinked; do
        grep -Fq "Java_org_nativelisp_studio_StudioActivity_$method" "$work/symbols.lxd"
    done
    echo 'PASS: Android New App uses the optional linked LAXIS route; no legacy creator JNI remains'
    exit 0
fi
if [[ ${1:-} == --verify-android-debug-event-routing || ${1:-} == --verify-android-preview-key-lifecycle ]]; then
    (( $# == 3 )) || { echo "Usage: $0 $1 JAVA ANDROID_JAR" >&2; exit 2; }
    java=$(realpath -- "$2"); android_jar=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    sources="$root/../../android/app/src/main/java"
    # Compile the Android host without the unused legacy source-debugger.
    # This demonstrates that none of the active Java paths need its JNI.
    find "$sources" -type f -name '*.java' ! -name EditorSourceDebugger.java -print |
        sort | sed 's/.*/"&"/' > "$work/sources.lxd"
    "$java" -m jdk.compiler/com.sun.tools.javac.Main -Xlint:-options \
        -source 17 -target 17 -cp "$android_jar" -d "$work/classes" @"$work/sources.lxd"
    if [[ $1 == --verify-android-preview-key-lifecycle ]]; then
        preview=
        # Select the compiled Preview surface by its method set, not by its
        # javac-assigned anonymous-class number.
        for file in "$work"/classes/org/nativelisp/studio/StudioActivity\$*.class; do
            binary=${file#"$work/classes/"}; binary=${binary%.class}; binary=${binary//\//.}
            "$java" -m jdk.jdeps/com.sun.tools.javap.Main -cp "$work/classes" -p -c \
                "$binary" > "$work/candidate.lxd"
            if grep -Fq 'private void releaseKeys();' "$work/candidate.lxd" &&
                grep -Fq 'onKeyUp(int, android.view.KeyEvent);' "$work/candidate.lxd" &&
                grep -Fq 'GraphicsSurface$LinkedFrame.keyPacket:' "$work/candidate.lxd"; then
                preview="$work/candidate.lxd"; break
            fi
        done
        [[ -n $preview ]]
        preview_method() {
            awk -v name="$1" '
                /^  (public|protected|private)/ {
                    if (inside) exit
                    if (index($0, name)) inside=1
                }
                inside { print }
            ' "$preview"
        }
        for method in 'onFocusChanged(boolean, int, android.graphics.Rect)' 'onWindowFocusChanged(boolean)'; do
            preview_method "$method" | awk '
                $2 == "ifne" { skip=$3 }
                /Method releaseKeys:\(\)V/ { called=$1+0 }
                END { exit !(skip > called && called > 0) }
            '
        done
        preview_method 'onDetachedFromWindow()' | grep -Fq 'Method releaseKeys:()V'
        preview_method 'onKeyUp(int, android.view.KeyEvent)' | awk '
            /LinkedHashMap.remove:/ { removed=$1+0 }
            $2 == "ifnonnull" { held=$3 }
            /GraphicsSurface.onKeyUp:/ { fallback=$1+0 }
            /StudioActivity.postLinkedPreviewInput:/ { forwarded=$1+0 }
            END { exit !(removed > 0 && removed < fallback && fallback < held && held < forwarded) }
        '
        preview_method 'releaseKeys()' | awk '
            /GraphicsSurface\$LinkedFrame.keyPacket:/ { packet=$1+0 }
            /StudioActivity.postLinkedPreviewInput:/ { queued=$1+0 }
            /LinkedHashMap.clear:/ { cleared=$1+0 }
            END { exit !(packet > 0 && packet < queued && queued < cleared) }
        '
        echo 'PASS: compiled Android Preview releases held keys on blur and detach, and unmatched key-up falls through'
        exit 0
    fi
    "$java" -m jdk.jdeps/com.sun.tools.javap.Main -cp "$work/classes" -p -c \
        org.nativelisp.studio.StudioActivity 'org.nativelisp.studio.StudioActivity$CodeEditor' > "$work/bytecode.lxd"
    if grep -Eq 'EditorSourceDebugger|openSourceDebugger|debugPoll' "$work/bytecode.lxd"; then
        echo 'Android Studio still references the legacy debugger' >&2
        exit 1
    fi
    # The one host-authored debug-start is the old menu key's translation;
    # normal renderer button events are passed through untouched.
    [[ $(grep -c 'String debug-start$' "$work/bytecode.lxd") == 1 ]]
    grep -A5 'String debug-start$' "$work/bytecode.lxd" | grep -F 'Method request:(Ljava/lang/String;Ljava/lang/String;)V' > /dev/null
    grep -A12 'String debug-source-breakpoint$' "$work/bytecode.lxd" | grep -F 'Method request:(Ljava/lang/String;Ljava/lang/String;)V' > /dev/null
    grep -F 'Method nativeRequestLinked:' "$work/bytecode.lxd" > /dev/null
    echo 'PASS: Android Debug starts through the linked Studio event path without the legacy debugger'
    exit 0
fi
if [[ ${1:-} == --debug-compile-close-latch ]]; then
    (( $# == 6 || $# == 7 )) || {
        echo "Usage: $0 --debug-compile-close-latch BOOTSTRAP LLVM_BIN QEMU STUDIO_BUILD_DIR NINJA [SEED_ASSEMBLY]" >&2
        exit 2
    }
    B=$(realpath -- "$2"); L=$(realpath -- "$3"); q=$(realpath -- "$4")
    build=$(realpath -- "$5"); N=$(realpath -- "$6")
    seed=
    if (( $# == 7 )); then seed=$(realpath -- "$7"); [[ -s "$seed" ]]; fi
    P=$(mktemp -d)
    trap 'rm -rf -- "$P"' EXIT
    C="$L/aarch64-linux-android26-clang"
    # Optional seed reuse must still link/run the matching isolated owner,
    # private boxed adapter and the test-only final-event observation shim.
    if [[ -z ${seed:-} ]]; then
        bash "$root/build-native-workspace-seed-assembly.sh" \
          --production-joint-run-and-tasks --with-stock-project-module-set --with-condition-selected-run \
          --with-window-preview-owner --with-native-random --with-retained-console-roots \
          --with-retained-console-collect --with-debug-compile-only-close-latch-replay \
          "$B" "$studio" "$P/latch-seed.S"
    fi
    "$C" -c "${seed:-$P/latch-seed.S}" -o "$P/laxis_studio_seed-seed.S.o"
    bash "$root/build-standalone-aot-envelope-assembly.sh" --debug-compile-owner-close-latch "$B" "$P/latch-owner.S"
    bash "$root/build-native-callables-assembly.sh" --debug-compile-boxed-close-latch "$B" "$P/latch-boxed.S"
    for file in latch-owner latch-boxed; do "$C" -c "$P/$file.S" -o "$P/$file.o"; done
    "$B" call-task "$root/tests/studio-debug-close-latch-replay-window.lxs" emit-studio-close-latch-window unused > "$P/replay-window.S"
    "$C" -c "$P/replay-window.S" -o "$P/replay-window.o"
    cp --reflink=auto "$build/liblaxis_studio_seed.a" "$P/liblaxis_studio_seed.a"
    "$L/llvm-ar" rcs "$P/liblaxis_studio_seed.a" "$P/laxis_studio_seed-seed.S.o"
    "$N" -C "$build" -t commands lisp | tail -1 > "$P/latch-link.lxd"
    python3 - "$P" "$build" <<'PY'
from pathlib import Path
import shlex,subprocess,sys
p,r=map(Path,sys.argv[1:])
link=shlex.split((p/'latch-link.lxd').read_text())[2:-2]
i=link.index('liblaxis_studio_seed.a')
link[i:i+1]=[str(p/x) for x in ('latch-owner.o','latch-boxed.o','replay-window.o','liblaxis_studio_seed.a')]
link[i:i]=['-Wl,--wrap=laxis_studio_owner_destroy,--wrap=laxis_studio_owner_request_json,--wrap=laxis_reader_debug_compile_boxed_request_close,--wrap=mmap,--wrap=munmap']
link[link.index('-o')+1]=str(p/'studio-latch.lxc')
subprocess.run(link,cwd=r,check=True)
PY
    cli="$P/studio-latch.lxc"
    "$L/llvm-nm" "$cli" | awk '
        $3=="laxis_reader_debug_worker_entry" ||
        $3=="laxis_reader_debug_compile_owner_reaper" ||
        $3=="laxis_reader_debug_close_pump" ||
        $3~/^laxis_reader_debug_compile_boxed_(open_deferred|submit_deferred|request_close)$/ {print $1, $3}
    ' > "$P/addresses.lxd"
    test "$(wc -l < "$P/addresses.lxd")" = 6
    filter=$(cut -d' ' -f1 "$P/addresses.lxd" | sed -E 's/^/0x/;s/$/+1/' | paste -sd,)
    src=$'(defn mark ((n :i64)) :i64\n  n)\n(mark 42)\n(mark 43)\n'
    for i in plain marked console; do
        mkdir -p "$P/replay-$i/src"
        printf %s "$src" > "$P/replay-$i/src/main.lxs"
    done
    for i in plain marked console; do
        case "$i" in
          plain) events=(open src/main.lxs "$src" debug-start '' "$src" debug-continue '' "$src" debug-stop '' "$src");;
          marked) events=(open src/main.lxs "$src" debug-source-breakpoint $'2\nsrc/main.lxs' "$src" debug-start '' "$src" debug-continue '' "$src" debug-continue '' "$src" debug-continue '' "$src" debug-stop '' "$src");;
          console) events=(panel Console '' eval "$src" '');;
        esac
        printf '%s\n' "${events[@]}" > "$P/$i.commands.lxd"
        timeout 90 "$q" -d exec,nochain -dfilter "$filter" -D "$P/$i.entry" -strace "$cli" studio-request "$P/replay-$i" "${events[@]}" > "$P/$i.output" 2> "$P/$i.trace"
    done
    python3 - "$P" <<'PY'
import re,sys,pathlib
p=pathlib.Path(sys.argv[1])
labels={name.removeprefix('laxis_reader_debug_').removeprefix('compile_boxed_'): address
        for address,name in map(str.split,(p/'addresses.lxd').read_text().splitlines())}
for k in ('plain','marked','console'):
    a=(p/f'{k}.output').read_text()
    b=(p/f'{k}.trace').read_text()
    # QEMU syscall records can interleave with a worker thread mid-line.
    # The fixture emits a single write for each matching successful map/unmap.
    maps=list(re.finditer(r'OWNER-MAP ([0-9a-f]{16}) 2170880 (\d+)\n',b))
    owners=list(re.finditer(r'OWNER-UNMAP ([0-9a-f]{16}) 2170880\n',b))
    clones=b.count('clone(')
    entry=(p/f'{k}.entry').read_text()
    entries={name:entry.count('/'+address+'/') for name,address in labels.items()}
    print(k, {s:a.count(s) for s in ('=> 42','=> 43','Paused at source breakpoint.')},clones,entries)
    if k=='plain':
        assert '=> 42' in a and '=> 43' in a and 'Paused at source breakpoint.' not in a, a[-400:]
        assert len(maps)==len(owners)==1 and clones==2, (maps,owners,clones)
        assert maps[0][2]=='3' and maps[0][1]==owners[0][1], (maps[0][0],owners[0][0])
        assert b.count('FINAL-STOP!')==b.count('IDLE-START!')==b.count('IDLE-STOP!')==1
        assert maps[0].start()<b.index('FINAL-STOP!')<owners[0].start()<b.index('IDLE-STOP!')
        assert b.index('FINAL-STOP!')<b.index('IDLE-START!')<b.index('IDLE-STOP!')
        assert b.count("PUBLIC-DEBUG-STOP!")==1 and b.rindex("PUBLIC-OTHER!")<b.index("PUBLIC-DEBUG-STOP!")<b.index("FINAL-STOP!"), b[-3000:]
        commands=(p/'plain.commands.lxd').read_text()
        assert commands.rfind('debug-stop')>commands.rfind('debug-continue')
        assert entries=={'close_pump':1,'open_deferred':1,'submit_deferred':1,'request_close':1,
                         'worker_entry':1,'compile_owner_reaper':1},entries
        thread={name: re.search(r'^Trace (\d+):[^\n]*?/'+address+r'/',entry,re.M)[1]
                for name,address in labels.items()}
        assert thread['request_close']==thread['open_deferred']==thread['submit_deferred']
        assert thread['close_pump']==thread['compile_owner_reaper']
        assert len({thread['request_close'],thread['close_pump'],thread['worker_entry']})==3,thread
        print('  exact owner map:','0x'+maps[0][1], 'retired after final Stop post and before idle ends', thread)
    elif k=='marked':
        assert 'Paused at source breakpoint.' in a and '=> 42' in a
        assert not maps and not owners and not clones and sum(entries.values())==0
    else:
        assert not maps and not owners and not clones and sum(entries.values())==0
print('PASS: exact Studio CLI Debug route posted once, joined and unmapped with no subsequent user event; marked and Console stayed inactive')
PY
    exit 0
fi
if [[ ${1:-} == --editor-completion-wire ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --editor-completion-wire LAXIS_BOOTSTRAP NDK_LLVM_BIN QEMU STUDIO_ARCHIVE_DIR" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4"); build=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
             closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat <<'LXS'
(defn emit-completion-wire-test (source)
    (list true (text+ (arm64-standalone-reader-unit (read source)
        '((native_buffer_capability 0 "")
          (completion_init 4 "laxis_app_arena_init")
          (completion_text 3 "laxis_arena_text")
          (completion_encode 4 "laxis_reader_completion_render_marker")
          (completion_wire_init 3 "laxis_studio_wire_init")
          (completion_memcmp 3 "memcmp")))
        "\n.text\n.global main\n.set main,laxis_reader_completion_wire_main\n")))
LXS
    } > "$work/compiler.lxs"
    "$bootstrap" call-task "$work/compiler.lxs" emit-completion-wire-test \
        "($(cat "$root/tests/studio-editor-completion-wire-unit.lxs"))" > "$work/probe.lxd"
    bash "$root/build-studio-request-json-assembly.sh" "$bootstrap" "$work/reply.S"
    bash "$root/build-studio-source-reader-assembly.sh" "$bootstrap" "$work/source-reader.S"
    (cd "$build"
        "$llvm/aarch64-linux-android26-clang" -static \
            -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384 \
            -Wl,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64,--wrap=laxis_studio_launch_services \
            -x assembler "$work/probe.lxd" -x none "$root/standalone-proof/bionic-test-tls.S" "$work/reply.S" "$work/source-reader.S" \
            -Wl,--start-group liblaxis_*.a -Wl,--end-group -lz -lm -o "$work/probe.lxc")
    timeout 30 "$qemu" "$work/probe.lxc"
    echo 'PASS: completion wire preserves ordered text and duplicates without allocating model cells; non-text items refused'
    exit 0
fi
if [[ ${1:-} == --standalone-export-freshness ]]; then
    (( $# == 2 )) || { echo "Usage: $0 --standalone-export-freshness LAXIS_BOOTSTRAP" >&2; exit 2; }
    bootstrap=$(realpath -- "$2")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" \
        "$root/../../android/app/src/main/assets/docs/standalone-app-plan.lxs" \
        "$root/android-runtime/studio_project_export.lxs" \
        "$root/tests/studio-export-freshness-unit.lxs" > "$work/verify.lxs"
    "$bootstrap" call-task "$work/verify.lxs" verify-studio-export-freshness ""
    exit 0
fi
if [[ ${1:-} == --worker-retained-cleanup ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --worker-retained-cleanup BOOTSTRAP LLVM_BIN QEMU" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); llvm=$(realpath -- "$3"); qemu=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    bash "$root/build-native-callables-assembly.sh" --retained-worker-fixture "$bootstrap" "$work/test.S"
    "$llvm/aarch64-linux-android35-clang" -static "$work/test.S" \
        "$root/standalone-proof/bionic-test-tls.S" -o "$work/test"
    timeout 60 "$qemu" "$work/test"
    echo "PASS: retained workers, reservations, joins, disposal and cleanup"
    exit 0
fi
if [[ ${1:-} == --worker-refused-start ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --worker-refused-start BOOTSTRAP LLVM_BIN QEMU" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); llvm=$(realpath -- "$3"); qemu=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    unit="$root/tests/native-worker-refused-start.lxs"
    {
        for name in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
            cat -- "$root/integrated/managed/arm64-$name.lxs"
            printf '\n'
        done
        cat -- "$unit"
    } > "$work/driver.lxs"
    "$bootstrap" call-task "$work/driver.lxs" emit-worker-refused-start \
        "($(cat -- "$root/android-runtime/native_worker_"{coordinator,transport}.lxs)
)" "($(sed '/^; Compile the production/,$d' "$unit")
)" > "$work/test.S"
    "$llvm/clang" --target=aarch64-linux-gnu -nostdlib -static -fuse-ld=lld \
        "$work/test.S" -o "$work/test"
    "$qemu" "$work/test"
    echo "PASS: refused worker launches preserve peak and started counts"
    exit 0
fi
if [[ ${1:-} == --native-checkpoint-batch-results ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --native-checkpoint-batch-results BOOTSTRAP LLVM_BIN QEMU" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); llvm=$(realpath -- "$3"); qemu=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    unit="$root/tests/native-checkpoint-batch-results-unit.lxs"
    batch="$root/android-runtime/native_checkpoint_batch.lxs"
    {
        for name in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
            cat -- "$root/integrated/managed/arm64-$name.lxs"; printf '\n'
        done
        cat -- "$unit"
    } > "$work/driver.lxs"
    {
        sed -n '/^(defn checkpoint_batch_job /p' "$batch"
        sed -n '/^(defn checkpoint_batch_.*result/,/^; A completed child/{ /^; A completed child/d; p; }' "$batch"
    } > "$work/batch.lxs"
    "$bootstrap" call-task "$work/driver.lxs" emit-checkpoint-batch-results \
        "($(cat -- "$work/batch.lxs")
)" "($(sed '/^(defn emit-checkpoint-batch-results/,$d' "$unit")
)" > "$work/test.lxd"
    "$llvm/clang" --target=aarch64-linux-gnu -nostdlib -static -fuse-ld=lld \
        -x assembler "$work/test.lxd" -o "$work/test.lxc"
    "$qemu" "$work/test.lxc"
    echo "PASS: failed checkpoint batches do not allocate result lists"
    exit 0
fi
if [[ ${1:-} == --verify-project-dependency-buffer ]]; then
    (( $# == 2 )) || { echo "Usage: $0 --verify-project-dependency-buffer LAXIS_BOOTSTRAP" >&2; exit 2; }
    bootstrap=$(realpath -- "$2")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/android-runtime/studio_project_dependency.lxs" \
        "$root/../../tests/studio_project_dependency_buffer.lxs" > "$work/dependency.lxs"
    "$bootstrap" call-task "$work/dependency.lxs" verify-studio-project-dependency-buffer ""
    "$bootstrap" call-task "$work/dependency.lxs" verify-studio-project-dependency-captured ""
    exit 0
fi
if [[ ${1:-} == --verify-workspace-seed-publish-guard ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --verify-workspace-seed-publish-guard BOOTSTRAP LLVM_BIN QEMU STUDIO_ARCHIVE_DIR" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4"); build=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    "$bootstrap" call-task "$root/tests/native-workspace-seed-publish-guard.lxs" \
        emit-native-workspace-seed-publish-guard > "$work/probe.lxd"
    archives=(liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a
        liblaxis_studio_seed_joint_run.a liblaxis_android_data_activation.a
        liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a
        liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a
        liblaxis_studio_seed_boxed_restart_abi_relocations.a liblaxis_android_loader_frames.a)
    for i in "${!archives[@]}"; do
        archives[$i]="$build/${archives[$i]}"
        [[ -s ${archives[$i]} ]] || { echo "Missing native archive: ${archives[$i]}" >&2; exit 1; }
    done
    "$llvm/aarch64-linux-android26-clang" -static \
        -Wl,--no-undefined,--gc-sections,--strip-debug,-z,max-page-size=16384 \
        -Wl,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64,--wrap=laxis_studio_launch_services \
        -x assembler "$work/probe.lxd" -x none "$root/standalone-proof/bionic-test-tls.S" \
        -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$work/probe.lxc"
    mkdir "$work/fixture"
    printf 'sentinel: leave me alone\n' > "$work/fixture/main.lxs"
    timeout 20 "$qemu" "$work/probe.lxc" "$work/fixture"
    printf 'sentinel: leave me alone\n' | cmp - "$work/fixture/original.lxs"
    printf 'laxis-bytes\n' | cmp - "$work/fixture/main.lxs"
    [[ $(find "$work/fixture" -mindepth 1 -maxdepth 1 -printf '.') == '..' ]]
    echo "PASS: ARM64 seed publisher preserves existing bytes, cleans up, and retries"
    exit 0
fi
if [[ ${1:-} == --compiled-class-read-policy || ${1:-} == --compiled-class-inheritance ||
      ${1:-} == --compiled-class-write-policy || ${1:-} == --compiled-class-dispatch ||
      ${1:-} == --compiled-class-binary-dispatch || ${1:-} == --compiled-class-trinary-dispatch ||
      ${1:-} == --compiled-class-inherited-policy || ${1:-} == --compiled-class-paired-policy ||
      ${1:-} == --compiled-class-default-slot || ${1:-} == --compiled-class-instance ||
      ${1:-} == --compiled-class-identity || ${1:-} == --compiled-class-inherited-nil ||
      ${1:-} == --compiled-class-constructor-parent-child ||
      ${1:-} == --compiled-class-reversed-identity || ${1:-} == --compiled-class-quoted-values ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --compiled-class-read-policy|--compiled-class-inheritance|--compiled-class-write-policy|--compiled-class-dispatch|--compiled-class-binary-dispatch|--compiled-class-trinary-dispatch|--compiled-class-inherited-policy|--compiled-class-paired-policy|--compiled-class-default-slot|--compiled-class-instance|--compiled-class-identity|--compiled-class-inherited-nil|--compiled-class-constructor-parent-child|--compiled-class-reversed-identity|--compiled-class-quoted-values BOOTSTRAP LLVM_BIN QEMU STUDIO_ARCHIVE_DIR" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4"); build=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    integrated="$root/integrated"
    {
        while IFS= read -r unit; do
            cat -- "$integrated/${unit%.lxc}.lxs"
            printf '\n'
        done < <(sed -nE 's/^\(load "([^"]+)"\)$/\1/p' "$integrated/load-compiler.lxs")
        for unit in closed-boxed-startup closed-callbacks closed-startup closed-source-units \
            standalone-reader-backend standalone-i64-decisions standalone-workspace \
            independent-ir-program closed-class-module; do
            cat -- "$integrated/managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$integrated"/boxed-restart-{link-plan,text-words}.lxs \
            "$root/tests/closed-class-module.lxs"
    } > "$work/compiler.lxs"
    "$bootstrap" call-task "$work/compiler.lxs" class-module-compiler-checks
    if [[ $1 == --compiled-class-read-policy ]]; then
        verification=class-module-read-policy-checks
        emission=emit-class-module-read-policy
        expected=142
    elif [[ $1 == --compiled-class-quoted-values ]]; then
        verification=class-module-quoted-symbol-checks
        emission=emit-class-module-quoted-symbol
        expected=ready-symbol
    elif [[ $1 == --compiled-class-inheritance ]]; then
        verification=class-module-inheritance-checks
        emission=emit-class-module-inheritance
        expected=39
    elif [[ $1 == --compiled-class-trinary-dispatch ]]; then
        verification=class-module-trinary-checks
        emission=emit-class-module-trinary
        expected=31
    elif [[ $1 == --compiled-class-binary-dispatch ]]; then
        verification=class-module-binary-checks
        emission=emit-class-module-binary
        expected=22
    elif [[ $1 == --compiled-class-dispatch ]]; then
        verification=class-module-compiled-dispatch-checks
        emission=emit-class-module-paired-dispatch
        expected=100
    elif [[ $1 == --compiled-class-inherited-policy ]]; then
        verification=class-module-inherited-policy-checks
        emission=emit-class-module-inherited-read
        expected=160
    elif [[ $1 == --compiled-class-paired-policy ]]; then
        verification=class-module-paired-policy-checks
        emission=emit-class-module-paired-policy
        expected=7
    elif [[ $1 == --compiled-class-reversed-identity ]]; then
        verification=class-module-reversed-class-identity-checks
        emission=emit-class-module-reversed-class-identity
        expected=31
    elif [[ $1 == --compiled-class-identity ]]; then
        verification=class-module-class-identity-checks
        emission=emit-class-module-class-identity
        expected=31
    elif [[ $1 == --compiled-class-constructor-parent-child ]]; then
        verification=class-module-constructor-parent-child-checks
        emission=emit-class-module-constructor-parent-child
        expected=41
    elif [[ $1 == --compiled-class-inherited-nil ]]; then
        verification=class-module-inherited-nil-checks
        emission=emit-class-module-inherited-nil
        expected=77
    elif [[ $1 == --compiled-class-instance ]]; then
        verification=class-module-instance-checks
        emission=emit-class-module-instance
        expected=31
    elif [[ $1 == --compiled-class-default-slot ]]; then
        verification=class-module-default-slot-checks
        emission=emit-class-module-default-slot
        expected=111
    else
        verification=class-module-write-policy-checks
        emission=emit-class-module-write-policy
        expected=122
    fi
    "$bootstrap" call-task "$work/compiler.lxs" "$verification"
    archives=(liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a
        liblaxis_studio_seed_joint_run.a liblaxis_android_data_activation.a
        liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a
        liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a
        liblaxis_studio_seed_boxed_restart_abi_relocations.a liblaxis_android_loader_frames.a)
    for i in "${!archives[@]}"; do
        archives[$i]="$build/${archives[$i]}"
        [[ -s ${archives[$i]} ]] || { echo "Missing native archive: ${archives[$i]}" >&2; exit 1; }
    done
    class_run() {
        local entry=$1 result=$2
        shift 2
        "$bootstrap" call-task "$work/compiler.lxs" "$entry" "$@" > "$work/class-image.lxd"
        "$bootstrap" call-task "$work/compiler.lxs" emit-class-module-runner "$result" > "$work/runner.lxd"
        "$llvm/aarch64-linux-android26-clang" -static \
            -Wl,--no-undefined,--gc-sections,--strip-debug,-z,max-page-size=16384 \
            -Wl,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64,--wrap=laxis_studio_launch_services \
            -x assembler "$work/runner.lxd" "$work/class-image.lxd" \
            -x none "$root/standalone-proof/bionic-test-tls.S" \
            -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$work/policy.lxc"
        timeout 20 "$qemu" "$work/policy.lxc"
        printf 'PASS: %s native ARM64 returned %s\n' "$entry" "$result"
    }
    if [[ $1 == --compiled-class-trinary-dispatch ]]; then
        for direction in forward reverse; do
            class_run "$emission" 31 ranked "$direction"
            class_run "$emission" 31 second-rank "$direction"
            class_run "$emission" 31 third-rank "$direction"
            class_run "$emission" 22 fallthrough "$direction"
            class_run "$emission" no-method miss "$direction"
        done
        "$bootstrap" call-task "$work/compiler.lxs" class-module-third-slot-refusal
        class_run emit-class-module-third-slot 22
        "$bootstrap" call-task "$work/compiler.lxs" class-module-trinary-default-refusals
        for direction in forward reverse; do
            class_run emit-class-module-trinary-default 31 hit "$direction"
            class_run emit-class-module-trinary-default 7 miss "$direction"
        done
        class_run emit-class-module-trinary-default quoted-nil nil forward
        class_run emit-class-module-trinary-default no-method absent forward
        class_run "$emission" 31 replace forward
        class_run "$emission" 11 replace reverse
        exit 0
    fi
    if [[ $1 == --compiled-class-binary-dispatch ]]; then
        class_run "$emission" 22 forward
        class_run "$emission" 22 reverse
        class_run "$emission" 99 tie
        class_run "$emission" 22 tie-reversed
        class_run "$emission" 11 fallthrough
        class_run "$emission" no-method none
        class_run "$emission" 12 slot-bypass
        class_run "$emission" 22 same-object
        class_run "$emission" 11 different-object
        class_run "$emission" 22 default-hit
        class_run "$emission" 22 default-hit-reversed
        class_run "$emission" 7 default-miss
        class_run "$emission" 7 default-miss-reversed
        class_run "$emission" quoted-nil default-nil
        exit 0
    fi
    class_run "$emission" "$expected"
    if [[ $1 == --compiled-class-quoted-values ]]; then
        class_run emit-class-module-quoted-nil quoted-nil
        class_run emit-class-module-quoted-true quoted-true
        class_run emit-class-module-quoted-false quoted-false
        class_run emit-class-module-quoted-i64 quoted-i64
    elif [[ $1 == --compiled-class-read-policy ]]; then
        class_run emit-class-module-result-read 142
        class_run emit-class-module-direct-body 142
        class_run emit-class-module-partial-bindings 142
        class_run emit-class-module-conditional-result 142
        class_run emit-class-module-sequenced-slot 120
        class_run emit-class-module-lexical-let 138
        class_run emit-class-module-lexical-set 242
        class_run emit-class-module-conditional-local-set 64
        "$bootstrap" call-task "$work/compiler.lxs" class-module-cond-result-checks
        class_run emit-class-module-cond-selected 41
        class_run emit-class-module-cond-default 7
        "$bootstrap" call-task "$work/compiler.lxs" class-module-value-equality-checks
        class_run emit-class-module-value-equality 17
        "$bootstrap" call-task "$work/compiler.lxs" class-module-quoted-symbol-checks
        class_run emit-class-module-quoted-symbol ready-symbol
        class_run emit-class-module-inclusive-comparison 143
    elif [[ $1 == --compiled-class-write-policy ]]; then
        "$bootstrap" call-task "$work/compiler.lxs" class-module-write-policy-imports
        class_run emit-class-module-nested-write-policy 244
        class_run emit-class-module-conditional-write-policy 258
        class_run emit-class-module-raw-write 120
    elif [[ $1 == --compiled-class-dispatch ]]; then
        class_run emit-class-module-reverse-paired-dispatch 100
        class_run emit-class-module-paired-redefined 122 parent
        class_run emit-class-module-paired-redefined 142 child
        class_run emit-class-module-root-redefined 32 no-default
        class_run emit-class-module-root-redefined 39 default-first
        class_run emit-class-module-root-redefined 39 default-last
        class_run emit-class-module-root-redefined-policy 142 no-default
        class_run emit-class-module-root-redefined-policy 149 with-default
        class_run emit-class-module-root-redefined-write-policy 27
        "$bootstrap" call-task "$work/compiler.lxs" class-module-root-redefined-checks
        "$bootstrap" call-task "$work/compiler.lxs" class-module-fallback-checks
        class_run emit-class-module-fallback 17
        class_run emit-class-module-reverse-fallback 17
        "$bootstrap" call-task "$work/compiler.lxs" class-module-chain-default-checks
        class_run emit-class-module-chain-default 17
        class_run emit-class-module-three-level-nearest 31
        class_run emit-class-module-three-level-inherited 21
        class_run emit-class-module-chain-redefined 21 leaf
        class_run emit-class-module-chain-redefined 31 root
        class_run emit-class-module-three-level-read 31
        class_run emit-class-module-three-level-cleared-read 21
        class_run emit-class-module-three-level-write 66
        class_run emit-class-module-three-level-cleared-write 46
        "$bootstrap" call-task "$work/compiler.lxs" class-module-chain-boundary-checks
        class_run emit-class-module-chain-depth 31
        "$bootstrap" call-task "$work/compiler.lxs" class-module-local-class-alias-checks
        class_run emit-class-module-local-class-alias 31
        class_run emit-class-module-local-class-alias-shadow 71
    elif [[ $1 == --compiled-class-inherited-policy ]]; then
        class_run emit-class-module-inherited-write 145
        class_run emit-class-module-cleared-policy 238
    elif [[ $1 == --compiled-class-paired-policy ]]; then
        class_run emit-class-module-reverse-paired-policy 7
    fi
    exit 0
fi
if [[ ${1:-} == --stock-class-editor-run || ${1:-} == --stock-class-editor-instance ||
      ${1:-} == --stock-class-editor-identity || ${1:-} == --stock-class-editor-inherited-nil ||
      ${1:-} == --stock-class-editor-constructor-parent-child ||
      ${1:-} == --stock-class-editor-reversed-identity || ${1:-} == --stock-class-editor-cond ||
      ${1:-} == --stock-class-editor-value-equality || ${1:-} == --stock-class-editor-quoted-symbol ||
      ${1:-} == --stock-class-editor-quoted-scalars || ${1:-} == --stock-class-editor-fallback ||
      ${1:-} == --stock-class-editor-chain ||
      ${1:-} == --stock-class-editor-chain-fallback ||
      ${1:-} == --stock-class-editor-root-policy ||
      ${1:-} == --stock-class-editor-binary-dispatch ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --stock-class-editor-run|--stock-class-editor-instance|--stock-class-editor-identity|--stock-class-editor-inherited-nil|--stock-class-editor-constructor-parent-child|--stock-class-editor-reversed-identity|--stock-class-editor-cond|--stock-class-editor-value-equality|--stock-class-editor-quoted-symbol|--stock-class-editor-quoted-scalars|--stock-class-editor-fallback|--stock-class-editor-chain|--stock-class-editor-chain-fallback|--stock-class-editor-root-policy|--stock-class-editor-binary-dispatch LAXIS_BOOTSTRAP QEMU_AARCH64 STOCK_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" "$root/tests/closed-class-module.lxs" \
        "$root/tests/native-class-editor-run.lxs" > "$work/verify.lxs"
    variants=(read lexical-let lexical-set inclusive-comparison conditional-policy conditional-write-policy
        inherit write raw-write dispatch fallback reverse-fallback inherit-read inherit-write clear-policy default-slot sequence
        instance class-identity reversed-class-identity inherited-nil constructor-parent-child invalid-sequence dynamic duplicate)
    if [[ $1 == --stock-class-editor-binary-dispatch ]]; then
        variants=(binary-forward binary-reverse binary-fallthrough binary-fallthrough-reverse
            binary-slot-bypass binary-same-object binary-different-object
            binary-default-hit binary-default-miss binary-default-miss-reversed)
    fi
    if [[ $1 == --stock-class-editor-root-policy ]]; then
        variants=(chain-root-read chain-no-read-policy chain-root-cleared-read chain-no-root-cleared-read chain-root-write chain-no-write-policy)
    fi
    if [[ $1 == --stock-class-editor-chain-fallback ]]; then
        variants=(chain-fallback reverse-chain-fallback)
    fi
    if [[ $1 == --stock-class-editor-chain ]]; then
        variants=(chain-nearest chain-inherited chain-read chain-cleared-read chain-write chain-cleared-write chain-local-alias chain-alias-shadow chain-nested-alias chain-eight)
    fi
    if [[ $1 == --stock-class-editor-instance ]]; then variants=(instance); fi
    if [[ $1 == --stock-class-editor-identity ]]; then variants=(class-identity); fi
    if [[ $1 == --stock-class-editor-reversed-identity ]]; then variants=(reversed-class-identity); fi
    if [[ $1 == --stock-class-editor-cond ]]; then variants=(cond-selected cond-default); fi
    if [[ $1 == --stock-class-editor-value-equality ]]; then variants=(value-equality); fi
    if [[ $1 == --stock-class-editor-quoted-symbol ]]; then variants=(quoted-symbol); fi
    if [[ $1 == --stock-class-editor-quoted-scalars ]]; then variants=(quoted-nil quoted-true quoted-false quoted-i64 invalid-sequence); fi
    if [[ $1 == --stock-class-editor-fallback ]]; then variants=(fallback reverse-fallback invalid-sequence); fi
    if [[ $1 == --stock-class-editor-inherited-nil ]]; then variants=(inherited-nil); fi
    if [[ $1 == --stock-class-editor-constructor-parent-child ]]; then variants=(constructor-parent-child); fi
    for variant in "${variants[@]}"; do
        source=$("$bootstrap" call-task "$work/verify.lxs" class-editor-source "$variant")
        mkdir -- "$work/$variant"
        if [[ $1 == --stock-class-editor-binary-dispatch ]]; then
            "$bootstrap" call-task "$work/verify.lxs" class-editor-binary-oracle-source "$variant" \
                > "$work/$variant/oracle.lxs"
            "$bootstrap" run "$work/$variant/oracle.lxs"
        fi
        requests=(run-mode '' "$source")
        if [[ $variant == sequence ]]; then
            # Reuse the same transcript allocation on the second Run.
            requests+=(run-mode '' "$source")
        fi
        timeout 55 "$qemu" "$cli" studio-request "$work/$variant"             "${requests[@]}" > "$work/reply.lxd"
        "$bootstrap" call-task "$work/verify.lxs" verify-class-editor-run "$work/reply.lxd" "$variant"
    done
    exit 0
fi
if [[ ${1:-} == --stock-graph-key-errors ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --stock-graph-key-errors LAXIS_BOOTSTRAP QEMU_AARCH64 STOCK_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" "$root/tests/native-stock-graph-key-errors.lxs" \
        > "$work/verify.lxs"
    for variant in float-key key-before-receiver wrong-receiver first-class nested-mutable immutable-pair \
            edge-source-first edge-target-before-receiver edge-wrong-receiver \
            neighbors-key-before-receiver neighbors-wrong-receiver edge-order self-loop nil-key mutable-edge-target mutable-neighbors-key; do
        source=$("$bootstrap" call-task "$work/verify.lxs" graph-key-error-source "$variant")
        mkdir -- "$work/$variant"
        timeout 55 "$qemu" "$cli" studio-request "$work/$variant" panel Console '' \
            eval "$source" '' > "$work/reply.lxd"
        "$bootstrap" call-task "$work/verify.lxs" verify-graph-key-error "$work/reply.lxd" "$variant"
    done
    mkdir -- "$work/unsupported-leaf"
    rc=0
    timeout 55 "$qemu" "$cli" studio-request "$work/unsupported-leaf" panel Console '' \
        eval "(try (graph-add-vertex (graph) (cons (graph) 'a)) (catch error c (ex-message c)))" '' \
        > "$work/reply.lxd" 2>"$work/error.lxd" || rc=$?
    [[ $rc == 1 ]]
    grep -Fq 'Compiled Studio request failed (phase 0, status -52)' "$work/error.lxd"
    printf '%s\n' 'PASS: unknown nested key leaves retain the raw refusal'
    exit 0
fi
if [[ ${1:-} == --stock-slot-policy ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --stock-slot-policy LAXIS_BOOTSTRAP QEMU_AARCH64 STOCK_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-stock-slot-policy.lxs" > "$work/verify.lxs"
    for variant in inherit promise dispatch ranks; do
        source=$("$bootstrap" call-task "$work/verify.lxs" stock-slot-policy-form "$variant")
        mkdir -- "$work/$variant"
        timeout 55 "$qemu" "$cli" studio-request "$work/$variant" panel Console '' \
            eval "$source" '' > "$work/reply.lxd"
        "$bootstrap" call-task "$work/verify.lxs" verify-stock-slot-policy "$work/reply.lxd" "$variant"
    done
    exit 0
fi
if [[ ${1:-} == --empty-slot-policy ]]; then
    (( $# == 2 )) || { echo "Usage: $0 --empty-slot-policy LAXIS_BOOTSTRAP" >&2; exit 2; }
    bootstrap=$(realpath -- "$2")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../interpreter/laxis-interpreter.lxs" \
        "$root/tests/native-empty-slot-policy-unit.lxs" > "$work/probe.lxs"
    "$bootstrap" call-task "$work/probe.lxs" probe-stock-slot-policy
    exit 0
fi
if [[ ${1:-} == --native-record-lifetime ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --native-record-lifetime LAXIS_BOOTSTRAP NDK_LLVM_BIN QEMU_AARCH64 STOCK_STUDIO_ARCHIVE_DIR" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); bin=$(realpath -- "$3")
    qemu=$(realpath -- "$4"); archives=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' \
            'control-global-name?' closed-phase closed-source-units independent-ir-program standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/tests/native-record-lifetime-emitter.lxs"
    } > "$work/emit.lxs"
    "$bootstrap" call-task "$work/emit.lxs" emit-record-lifetime-probe \
        "$root/tests/native-record-lifetime-fixture.lxs" > "$work/fixture.lxd"
    (
        cd -- "$archives"
        "$bin/aarch64-linux-android26-clang" -static -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384 \
            -Wl,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64,--wrap=laxis_studio_launch_services \
            -x assembler "$work/fixture.lxd" -x none "$root/standalone-proof/bionic-test-tls.S" \
            -Wl,--start-group liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a liblaxis_studio_seed_joint_run.a \
            liblaxis_android_data_activation.a liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a \
            liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a liblaxis_studio_seed_boxed_restart_abi_relocations.a \
            liblaxis_android_loader_frames.a -Wl,--end-group -lz -lm -o "$work/record.lxc"
    )
    if readelf -l "$work/record.lxc" | grep -q INTERP ||
       readelf -d "$work/record.lxc" | grep -q NEEDED; then
        echo 'Record lifetime fixture must be statically linked' >&2
        exit 1
    fi
    timeout 20 "$qemu" "$work/record.lxc"
    printf '%s\n' 'PASS: production record publish, failed reserve, tail boundary and reuse'
    exit 0
fi
if [[ ${1:-} == --stock-compact-build-cli ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --stock-compact-build-cli LAXIS_BOOTSTRAP QEMU_AARCH64 STOCK_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-stock-console-managed-load.lxs" > "$work/verify.lxs"
    project="$work/workspace/projects/cli"
    mkdir -p -- "$project/src/lib"
    "$bootstrap" call-task "$root/tests/native-stock-project-module-set.lxs" emit-stock-project-module-set-file scalar-project |
        sed 's@src/main.lxs@src/lib/unit.lxs@g' > "$project/cli.lxp"
    source=$'(+ 20 22)\n'
    printf '%s' "$source" > "$project/src/lib/unit.lxs"
    # Multiplication now has a compact image. A bitwise operation remains
    # supported by the assembly preview but not by the compact loader.
    printf '(bit-xor 63 21)\n' > "$project/src/lib/assembly-only.lxs"
    timeout 75 "$qemu" "$cli" studio-request "$work/workspace" switch-project cli '' \
        build-selected projects/cli/src/lib/assembly-only.lxs "$source" \
        build-selected projects/cli/src/lib/unit.lxs "$source" panel Console "$source" \
        eval '(load "src/lib/unit.lxc")' "$source" eval '(+ 1 1)' "$source" > "$work/reply.lxd"
    test -s "$work/workspace/build-asm/projects/cli/src/lib/unit.lxs/module.S"
    test -s "$work/workspace/build-asm/projects/cli/src/lib/assembly-only.lxs/module.S"
    test ! -e "$project/src/lib/assembly-only.lxc"
    test -s "$project/src/lib/unit.lxc"
    "$bootstrap" call-task "$work/verify.lxs" verify-stock-console-managed-load "$work/reply.lxd" build
    managed="$root/integrated/managed"
    while IFS= read -r unit; do
        cat -- "$root/integrated/${unit%.lxc}.lxs"
        printf '\n'
    done < <(sed -nE 's/^\(load "([^"]+)"\)$/\1/p' "$root/integrated/load-compiler.lxs") > "$work/producer.lxs"
    cat -- "$root/integrated/artifact-writer.lxs" "$managed/arm64-studio-scalar-tree.lxs" \
        "$managed/arm64-aot-owned-catalog.lxs" "$root/tests/native-managed-console-verify-producer.lxs" >> "$work/producer.lxs"
    "$bootstrap" call-task "$work/producer.lxs" emit-managed-console-test-image-at src/lib/unit.lxs "$source" |
        while IFS= read -r byte; do
            [[ -n "$byte" ]] || continue
            [[ "$byte" =~ ^[0-9]{1,3}$ ]] && (( 10#$byte < 256 )) || exit 1
            printf -v octal '\\%03o' "$byte"
            printf '%b' "$octal"
        done > "$work/expected.lxc"
    cmp -- "$work/expected.lxc" "$project/src/lib/unit.lxc"
    changed=$'(+ 20 23)\n'
    printf '%s' "$changed" > "$project/src/lib/unit.lxs"
    timeout 60 "$qemu" "$cli" studio-request "$work/workspace" switch-project cli '' panel Console "$changed" \
        eval '(load "src/lib/unit.lxc")' "$changed" eval '(+ 1 1)' "$changed" > "$work/reply.lxd"
    "$bootstrap" call-task "$work/verify.lxs" verify-stock-console-managed-load "$work/reply.lxd" stale
    exit 0
fi
if [[ ${1:-} == --stock-console-managed-named-load ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --stock-console-managed-named-load LAXIS_BOOTSTRAP LLVM_BIN QEMU_AARCH64 STOCK_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4"); cli=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    {
        while IFS= read -r unit; do
            cat -- "$root/integrated/${unit%.lxc}.lxs"
            printf '\n'
        done < <(sed -nE 's/^\(load "([^"]+)"\)$/\1/p' "$root/integrated/load-compiler.lxs")
        cat -- "$root/integrated/artifact-writer.lxs" \
            "$managed/arm64-studio-managed-console-named-compile.lxs" \
            "$root/tests/managed-console-named-compile-unit.lxs"
    } > "$work/compiler.lxs"
    "$bootstrap" call-task "$work/compiler.lxs" emit-staged-named-saved-images "" > "$work/images.lxd"
    "$llvm/aarch64-linux-android26-clang" -c -x assembler "$work/images.lxd" -o "$work/images.lxc"
    "$llvm/llvm-objcopy" \
        --dump-section ".laxis_test_named_source=$work/named.lxs" \
        --dump-section ".laxis_test_named_image=$work/named.lxc" \
        --dump-section ".laxis_test_stale_image=$work/stale.lxc" \
        --dump-section ".laxis_test_multiply_source=$work/multiply.lxs" \
        --dump-section ".laxis_test_multiply_image=$work/multiply.lxc" \
        --dump-section ".laxis_test_add_source=$work/add.lxs" \
        --dump-section ".laxis_test_add_image=$work/add.lxc" \
        "$work/images.lxc" "$work/images-copy.lxc"
    project="$work/workspace/projects/cli"
    mkdir -p -- "$project/src"
    "$bootstrap" call-task "$root/tests/native-stock-project-module-set.lxs" \
        emit-stock-project-module-set-file scalar-project > "$project/cli.lxp"
    printf '(+ 1 1)' > "$project/src/main.lxs"
    cp -- "$work/named.lxs" "$work/named.lxc" "$work/stale.lxc" "$project/"
    cp -- "$work/multiply.lxs" "$work/multiply.lxc" "$project/"
    cp -- "$work/add.lxs" "$work/add.lxc" "$project/"
    cp -- "$work/named.lxs" "$project/stale.lxs"
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-stock-console-managed-load.lxs" > "$work/verify.lxs"
    timeout 75 "$qemu" "$cli" studio-request "$work/workspace" switch-project cli '' panel Console '' \
        eval '(load "named.lxc" 19 7)' '' \
        eval '(load "named.lxc" 7 19)' '' \
        eval '(let ((- (fn (a b) 77))) (load "named.lxc" 19 7))' '' \
        eval '(load "named.lxc" 19 7)' '' \
        eval '(let ((+ (fn (a b) 77))) (load "named.lxc" 19 7))' '' \
        eval '(load "named.lxc" 19 7)' '' \
        eval '(load "stale.lxc" 19 7)' '' \
        eval '(load "named.lxc" true 7)' '' \
        eval '(load "multiply.lxc" 19 7)' '' \
        eval '(let ((* (fn (a b) 77))) (load "multiply.lxc" 19 7))' '' \
        eval '(load "multiply.lxc" 19 7)' '' \
        eval '(load "add.lxc" 19 7)' '' \
        eval '(let ((+ (fn (a b) 77))) (load "add.lxc" 19 7))' '' \
        eval '(load "add.lxc" 19 7)' '' \
        eval '(+ 1 1)' '' > "$work/reply.lxd"
    "$bootstrap" call-task "$work/verify.lxs" verify-stock-console-managed-load "$work/reply.lxd" named
    exit 0
fi
if [[ ${1:-} == --stock-console-managed-load ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --stock-console-managed-load LAXIS_BOOTSTRAP QEMU_AARCH64 STOCK_CLI ARM64_COMPILER_FIXTURE" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3")
    cli=$(realpath -- "$4"); image=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-stock-console-managed-load.lxs" > "$work/verify.lxs"
    manifest="$root/tests/native-stock-project-module-set.lxs"
    for project in cli beta; do
        mkdir -p -- "$work/workspace/projects/$project/src"
        "$bootstrap" call-task "$manifest" emit-stock-project-module-set-file scalar-project |
            sed "s/\"cli\"/\"$project\"/g" > "$work/workspace/projects/$project/$project.lxp"
        printf '(* 6 7)' > "$work/workspace/projects/$project/src/main.lxs"
    done
    project="$work/workspace/projects/cli"
    cp -- "$image" "$project/unit.lxc"
    printf '(+ 20 22)' > "$project/unit.lxs"
    check() {
        local variant=$1
        shift
        timeout 55 "$qemu" "$cli" studio-request "$work/workspace" switch-project cli '' panel Console '' \
            "$@" eval '(+ 1 1)' '' > "$work/reply.lxd"
        "$bootstrap" call-task "$work/verify.lxs" verify-stock-console-managed-load "$work/reply.lxd" "$variant"
    }
    check exact eval '(load "unit.lxc")' ''
    check switch eval '(let ((+ (fn (a b) 77))) (load "unit.lxc"))' '' \
        switch-project beta '' panel Console '' eval '(load "unit.lxc")' ''
    printf '(+ 20 23)' > "$project/unit.lxs"
    check stale eval '(load "unit.lxc")' ''
    exit 0
fi
if [[ ${1:-} == --stock-test-explorer-read-limit ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --stock-test-explorer-read-limit QEMU_AARCH64 STOCK_CLI" >&2; exit 2; }
    qemu=$(realpath -- "$2"); cli=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    for limit in 131072 131073; do
        workspace="$work/$limit"
        project="$workspace/projects/cli"
        mkdir -p "$project/src" "$project/tests"
        cat > "$project/cli.lxp" <<'LXS'
(project (name "cli") (version "1.0.0") (entry "src/main.lxs")
  (sources ("src/main.lxs")) (dependencies ()) (modules ())
  (profiles ((Debug mixed) (Release mixed))) (exports ()) (tests ("tests/core.lxs")))
LXS
        printf '%s\n' '42' > "$project/src/main.lxs"
        test_source="$project/tests/core.lxs"
        printf '%s\n;' '(assert-equal 42 (* 6 7))' > "$test_source"
        padding=$((limit - $(wc -c < "$test_source") - 1))
        {
            printf '%*s' "$((padding / 2))" '' | LC_ALL=C sed 's/ /é/g'
            if (( padding % 2 )); then printf x; fi
            printf '\n'
        } >> "$test_source"
        [[ $(wc -c < "$test_source") == "$limit" ]]
        before=$(sha256sum -- "$test_source")
        timeout 120 "$qemu" "$cli" studio-request "$workspace" \
            switch-project cli '' test-explorer-discover '' '' > "$work/$limit.lxd"
        [[ $(wc -l < "$work/$limit.lxd") == 2 ]]
        [[ $(sha256sum -- "$test_source") == "$before" ]]
    done
    grep -Fq '"projects/cli/tests/core.lxs:#assert-equal"' "$work/131072.lxd"
    if grep -Fq 'Test Explorer reads at most 128 KiB per file.' "$work/131072.lxd"; then exit 1; fi
    grep -Fq 'projects/cli/tests/core.lxs: Test Explorer reads at most 128 KiB per file.' "$work/131073.lxd"
    if grep -Fq '"projects/cli/tests/core.lxs:#assert-equal"' "$work/131073.lxd"; then exit 1; fi
    echo 'PASS: stock Test Explorer accepts exactly 128 KiB of UTF-8, refuses one extra byte, and preserves inputs'
    exit 0
fi
if [[ ${1:-} == --stock-editor-open-exact-cli ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --stock-editor-open-exact-cli LAXIS_BOOTSTRAP QEMU_AARCH64 STOCK_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-stock-editor-open-exact.lxs" > "$work/verify.lxs"
    project="$work/workspace/projects/cli"
    mkdir -p -- "$project/src/one" "$project/src/two"
    cat > "$project/cli.lxp" <<'LXS'
(project (name "cli") (version "1.0.0") (entry "src/main.lxs")
  (sources ("src/main.lxs" "src/one/config.lxs" "src/two/config.lxs"))
  (dependencies nil) (modules nil) (exports nil)
  (profiles ((Debug mixed) (Release mixed))) (tests ()))
LXS
    printf '%s\n' 42 > "$project/src/main.lxs"
    printf '%s\n' '(defn one-file () 1)' > "$project/src/one/config.lxs"
    printf '%s\n' '(defn two-file () 2)' > "$project/src/two/config.lxs"
    timeout 90 "$qemu" "$cli" studio-request "$work/workspace" switch-project cli '' \
        file-command choose-file 42 open projects/cli/src/two/config.lxs 42 > "$work/reply.lxd"
    "$bootstrap" call-task "$work/verify.lxs" verify-stock-editor-open-exact "$work/reply.lxd"
    exit 0
fi
if [[ ${1:-} == --stock-editor-symbol-cli ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --stock-editor-symbol-cli LAXIS_BOOTSTRAP QEMU_AARCH64 STOCK_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-stock-editor-symbol.lxs" > "$work/verify.lxs"
    project="$work/workspace/projects/cli"
    mkdir -p -- "$project/src"
    cat > "$project/cli.lxp" <<'LXS'
(project (name "cli") (version "1.0.0") (entry "src/main.lxs")
  (sources ("src/main.lxs" "src/symbols.lxs")) (dependencies nil) (modules nil)
  (profiles ((Debug mixed) (Release interpreted))) (exports nil) (tests ()))
LXS
    edited='(* 6 7)'
    printf '%s\n' "$edited" > "$project/src/main.lxs"
    cat > "$project/src/symbols.lxs" <<'LXS'
(defn native-symbol-probe () 42)
; (defn comment-only-probe () 1)
'(defn shorthand-quoted-probe () 1)
(quote (defn explicit-quoted-probe () 1))
(defn prefix-probe-long () 1)
(do (defn nested-probe () 2))
LXS
    timeout 90 "$qemu" "$cli" studio-request "$work/workspace" switch-project cli '' \
        editor-symbol-value native-symbol-probe "$edited" \
        editor-symbol-value no-such-symbol "$edited" \
        editor-symbol-value comment-only-probe "$edited" \
        editor-symbol-value shorthand-quoted-probe "$edited" \
        editor-symbol-value explicit-quoted-probe "$edited" \
        editor-symbol-value prefix-probe "$edited" \
        editor-symbol-value nested-probe "$edited" > "$work/reply.lxd"
    "$bootstrap" call-task "$work/verify.lxs" verify-stock-editor-symbol "$work/reply.lxd"
    exit 0
fi
if [[ ${1:-} == --stock-project-test-manifest-edit-cli || ${1:-} == --stock-project-test-order-cli || ${1:-} == --stock-project-module-set-cli || ${1:-} == --stock-project-manifest-read-status || ${1:-} == --stock-project-repeat-cli || ${1:-} == --stock-project-edit-between-runs-cli || ${1:-} == --stock-project-switch-cli || ${1:-} == --stock-project-repair-manifest-cli ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --stock-project-test-manifest-edit-cli|--stock-project-test-order-cli|--stock-project-module-set-cli|--stock-project-manifest-read-status|--stock-project-repeat-cli|--stock-project-edit-between-runs-cli|--stock-project-switch-cli|--stock-project-repair-manifest-cli LAXIS_BOOTSTRAP QEMU_AARCH64 STOCK_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-stock-project-module-set.lxs" > "$work/verify.lxs"
    fixture="$root/tests/native-stock-project-module-set.lxs"
    project="$work/workspace/projects/cli"
    mkdir -p -- "$project/src" "$project/modules/math" "$project/modules/transform"
    write_fixture() { "$bootstrap" call-task "$fixture" emit-stock-project-module-set-file "$1" > "$2"; }
    write_fixture project "$project/cli.lxp"
    write_fixture math-module "$project/modules/math/math.lxd"
    write_fixture transform-module "$project/modules/transform/transform.lxd"
    write_fixture transform "$project/src/transform.lxs"
    write_fixture entry "$project/src/main.lxs"
    if [[ $1 == --stock-project-test-manifest-edit-cli ]]; then
        mkdir -- "$project/tests"
        write_fixture base "$project/src/math.lxs"
        sed -i 's|(tests ())|(tests ("tests/first.lxs"))|' "$project/cli.lxp"
        printf '%s\n' '(assert-equal 42 (main))' > "$project/tests/first.lxs"
        printf '%s\n' '(assert-equal 43 (main))' > "$project/tests/second.lxs"
        sed 's|"tests/first.lxs"|"tests/second.lxs"|' "$project/cli.lxp" > "$work/expected.lxd"
        edited=$(cat -- "$project/src/main.lxs"; printf .); edited=${edited%.}
        manifest=$(cat -- "$work/expected.lxd"; printf .); manifest=${manifest%.}
        expected_inputs=$(sha256sum -- "$project"/src/*.lxs "$project"/tests/*.lxs)
        timeout 120 "$qemu" "$cli" studio-request "$work/workspace" \
            switch-project cli '' project-menu '' "$edited" \
            file-command project-tests "$edited" panel Tests "$edited" \
            open projects/cli/cli.lxp "$edited" save-all '' "$manifest" \
            project-menu '' "$manifest" file-command project-tests "$manifest" \
            panel Tests "$manifest" > "$work/reply.lxd"
        cmp -- "$work/expected.lxd" "$project/cli.lxp"
        [[ $(sha256sum -- "$project"/src/*.lxs "$project"/tests/*.lxs) == "$expected_inputs" ]]
        "$bootstrap" call-task "$work/verify.lxs" verify-stock-project-test-manifest-edit "$work/reply.lxd"
        exit 0
    fi
    if [[ $1 == --stock-project-test-order-cli ]]; then
        mkdir -- "$project/tests"
        write_fixture test-project "$project/cli.lxp"
        write_fixture base "$project/src/math.lxs"
        printf '%s\n' '(assert-equal 43 (main))' > "$project/tests/failing.lxs"
        printf '%s\n' '(assert-equal 42 (main))' > "$project/tests/passing.lxs"
        # Studio may save the active buffer. The fixture checks that the
        # input bytes remain identical, not that no save callback executes.
        input_hashes() {
            (cd "$project"; find . -type f -print0 | sort -z | xargs -0 sha256sum)
        }
        input_hashes > "$work/inputs.lxd"
        edited=$(cat -- "$project/src/main.lxs"; printf .); edited=${edited%.}
        timeout 120 "$qemu" "$cli" studio-request "$work/workspace" \
            switch-project cli '' project-menu '' "$edited" \
            file-command project-tests "$edited" panel Tests "$edited" > "$work/reply.lxd"
        input_hashes > "$work/after.lxd"
        cmp -- "$work/inputs.lxd" "$work/after.lxd"
        "$bootstrap" call-task "$work/verify.lxs" verify-stock-project-test-order "$work/reply.lxd"
        exit 0
    fi
    if [[ $1 == --stock-project-repeat-cli ]]; then
        printf '%s\n' '(defn f () 60)' > "$project/src/math.lxs"
        printf '%s\n' '(load "projects/cli/src/math.lxs")' '(defn g () (f))' > "$project/src/transform.lxs"
        printf '%s\n' '(load "projects/cli/src/transform.lxs")' '(defn main () (g))' > "$project/src/main.lxs"
        edited=$(cat -- "$project/src/main.lxs"; printf .); edited=${edited%.}
        requests=(switch-project cli '' project-menu '' "$edited")
        for ((i=0; i<12; i++)); do
            requests+=(file-command run-project-plan "$edited" panel Console "$edited")
        done
        timeout 120 "$qemu" "$cli" studio-request "$work/workspace" \
            "${requests[@]}" > "$work/reply.lxd"
        "$bootstrap" call-task "$work/verify.lxs" verify-stock-project-repeat "$work/reply.lxd"
        exit 0
    fi
    if [[ $1 == --stock-project-repair-manifest-cli ]]; then
        mv -- "$project/cli.lxp" "$work/valid.lxd"
        write_fixture missing-module-project "$project/cli.lxp"
        write_fixture base "$project/src/math.lxs"
        edited=$(cat -- "$project/src/main.lxs"; printf .); edited=${edited%.}
        valid=$(cat -- "$work/valid.lxd"; printf .); valid=${valid%.}
        timeout 120 "$qemu" "$cli" studio-request "$work/workspace" \
            switch-project cli '' project-menu '' "$edited" \
            file-command run-project-plan "$edited" panel Console "$edited" \
            open projects/cli/cli.lxp "$edited" save-all '' "$valid" \
            switch-project cli "$valid" project-menu '' "$edited" \
            file-command run-project-plan "$edited" panel Console "$edited" > "$work/reply.lxd"
        printf '%s' "$edited" > "$work/expected-main.lxs"
        cmp -- "$work/valid.lxd" "$project/cli.lxp"
        cmp -- "$work/expected-main.lxs" "$project/src/main.lxs"
        "$bootstrap" call-task "$work/verify.lxs" verify-stock-project-repaired-manifest "$work/reply.lxd"
        exit 0
    fi
    if [[ $1 == --stock-project-switch-cli ]]; then
        alternative="$work/workspace/projects/other"
        mkdir -p -- "$alternative/src" "$alternative/modules/math" "$alternative/modules/transform"
        for relative in cli.lxp src/main.lxs src/transform.lxs modules/math/math.lxd modules/transform/transform.lxd; do
            destination=$relative
            if [[ $relative == cli.lxp ]]; then destination=other.lxp; fi
            sed -e 's|projects/cli/|projects/other/|g' -e 's/(name "cli")/(name "other")/' \
                "$project/$relative" > "$alternative/$destination"
        done
        write_fixture base "$project/src/math.lxs"
        write_fixture updated "$alternative/src/math.lxs"
        first=$(cat -- "$project/src/main.lxs"; printf .); first=${first%.}
        second=$(cat -- "$alternative/src/main.lxs"; printf .); second=${second%.}
        timeout 120 "$qemu" "$cli" studio-request "$work/workspace" \
            switch-project cli '' project-menu '' "$first" \
            file-command run-project-plan "$first" panel Console "$first" \
            switch-project other '' project-menu '' "$second" \
            file-command run-project-plan "$second" panel Console "$second" \
            switch-project cli '' project-menu '' "$first" \
            file-command run-project-plan "$first" panel Console "$first" > "$work/reply.lxd"
        "$bootstrap" call-task "$work/verify.lxs" verify-stock-project-switch "$work/reply.lxd"
        exit 0
    fi
    if [[ $1 == --stock-project-edit-between-runs-cli ]]; then
        printf '%s\n' '(defn f () 60)' > "$project/src/math.lxs"
        printf '%s\n' '(load "projects/cli/src/math.lxs")' '(defn g () (f))' > "$project/src/transform.lxs"
        printf '%s\n' '(load "projects/cli/src/transform.lxs")' '(defn main () (g))' > "$project/src/main.lxs"
        edited=$(cat -- "$project/src/main.lxs"; printf .); edited=${edited%.}
        updated=$'(defn f () 61)\n'
        timeout 120 "$qemu" "$cli" studio-request "$work/workspace" \
            switch-project cli '' project-menu '' "$edited" \
            file-command run-project-plan "$edited" panel Console "$edited" \
            open projects/cli/src/math.lxs "$edited" save-all '' "$updated" \
            file-command run-project-plan "$updated" panel Console "$updated" > "$work/reply.lxd"
        "$bootstrap" call-task "$work/verify.lxs" verify-stock-project-edit-between-runs "$work/reply.lxd"
        printf '%s' "$updated" > "$work/expected-math.lxs"
        cmp -- "$work/expected-math.lxs" "$project/src/math.lxs"
        printf '%s' "$edited" > "$work/expected-main.lxs"
        cmp -- "$work/expected-main.lxs" "$project/src/main.lxs"
        echo 'PASS: dependency file retained exact updated bytes'
        exit 0
    fi
    if [[ $1 == --stock-project-manifest-read-status ]]; then
        write_fixture base "$project/src/math.lxs"
        edited=$(cat -- "$project/src/main.lxs"; printf .); edited=${edited%.}
        manifest="$project/modules/math/math.lxd"
        {
            printf '\n;'
            head -c 1048577 /dev/zero | tr '\000' x
            printf '\n'
        } >> "$manifest"
        timeout 120 "$qemu" "$cli" studio-request "$work/workspace" \
            switch-project cli '' project-menu '' "$edited" \
            file-command run-project-plan "$edited" panel Console "$edited" > "$work/reply.lxd"
        [[ $(wc -l < "$work/reply.lxd") == 4 ]]
        grep -Fq 'projects/cli/modules/math/math.lxd: Manifest exceeds the workspace read limit.' "$work/reply.lxd"
        write_fixture math-module "$manifest"
        timeout 120 "$qemu" "$cli" studio-request "$work/workspace" \
            switch-project cli '' project-menu '' "$edited" \
            file-command run-project-plan "$edited" panel Console "$edited" > "$work/reply.lxd"
        "$bootstrap" call-task "$work/verify.lxs" verify-stock-project-module-set "$work/reply.lxd" base
        echo 'PASS: stock Project Run reports oversized manifests without aborting and permits retry'
        {
            printf '\n;'
            head -c 131073 /dev/zero | tr '\000' x
            printf '\n'
        } >> "$project/src/math.lxs"
        timeout 120 "$qemu" "$cli" studio-request "$work/workspace" \
            switch-project cli '' project-menu '' "$edited" \
            file-command run-project-plan "$edited" panel Console "$edited" > "$work/reply.lxd"
        [[ $(wc -l < "$work/reply.lxd") == 4 ]]
        grep -Fq 'projects/cli/src/math.lxs: Project Run input exceeds 128 KiB.' "$work/reply.lxd"
        write_fixture base "$project/src/math.lxs"
        timeout 120 "$qemu" "$cli" studio-request "$work/workspace" \
            switch-project cli '' project-menu '' "$edited" \
            file-command run-project-plan "$edited" panel Console "$edited" > "$work/reply.lxd"
        "$bootstrap" call-task "$work/verify.lxs" verify-stock-project-module-set "$work/reply.lxd" base
        echo 'PASS: stock Project Run distinguishes the source size limit and permits retry'
        # Two individually legal UTF-8 sources contribute exactly 256 KiB
        # of bytes (fewer characters). The manifests exceed the combined budget.
        for source_path in "$project/src/math.lxs" "$project/src/transform.lxs"; do
            source_size=$(wc -c < "$source_path")
            (( source_size < 131069 ))
            padding=$((131072 - source_size - 3))
            {
                printf '\n;'
                printf '%*s' "$((padding / 2))" '' | LC_ALL=C sed 's/ /é/g'
                if (( padding % 2 )); then printf x; fi
                printf '\n'
            } >> "$source_path"
            [[ $(wc -c < "$source_path") == 131072 ]]
        done
        timeout 120 "$qemu" "$cli" studio-request "$work/workspace" \
            switch-project cli '' project-menu '' "$edited" \
            file-command run-project-plan "$edited" panel Console "$edited" > "$work/reply.lxd"
        [[ $(wc -l < "$work/reply.lxd") == 4 ]]
        grep -Fq 'Project Run inputs exceed 256 KiB.' "$work/reply.lxd"
        echo 'PASS: stock Project Run distinguishes the combined limit from two legal sources'
        exit 0
    fi
    for mode in base updated unimported scalar; do
        case "$mode" in
            base|updated) write_fixture "$mode" "$project/src/math.lxs" ;;
            unimported) write_fixture "$mode" "$project/src/transform.lxs" ;;
            scalar)
                write_fixture scalar-project "$project/cli.lxp"
                write_fixture scalar-entry "$project/src/main.lxs" ;;
        esac
        edited=$(cat -- "$project/src/main.lxs"; printf .); edited=${edited%.}
        timeout 120 "$qemu" "$cli" studio-request "$work/workspace" \
            switch-project cli '' project-menu '' "$edited" \
            file-command run-project-plan "$edited" panel Console "$edited" > "$work/reply.lxd"
        "$bootstrap" call-task "$work/verify.lxs" verify-stock-project-module-set "$work/reply.lxd" "$mode"
    done
    exit 0
fi
if [[ ${1:-} == --condition-editor-run-cli ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --condition-editor-run-cli LAXIS_BOOTSTRAP QEMU_AARCH64 SELECTED_CLI STOCK_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3")
    selected=$(realpath -- "$4"); stock=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" > "$work/verify.lxs"
    admitted='(try (error "editor") (catch :error c 73))'
    scalar='(* 6 7)'
    refused='(try (error "editor") (catch :warning c 99))'
    retry='(try (error "editor") (catch :error c 81))'
    for mode in stock selected; do
        mkdir -- "$work/$mode"
        cli=$stock
        if [[ $mode == selected ]]; then cli=$selected; fi
        timeout 120 "$qemu" "$cli" studio-request "$work/$mode" \
            run-mode '' "$admitted" panel Console "$admitted" \
            run-mode '' "$scalar" panel Console "$scalar" \
            run-mode '' "$refused" panel Console "$refused" \
            run-mode '' "$retry" panel Console "$retry" > "$work/reply.lxd"
        "$bootstrap" call-task "$work/verify.lxs" verify-native-condition-editor-run "$work/reply.lxd" "$mode"
    done
    exit 0
fi
if [[ ${1:-} == --condition-product-run ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --condition-product-run JOINT_STUDIO_BUILD LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2; exit 2; }
    build=$(realpath -- "$2"); llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4"); bootstrap=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    fixture="$root/tests/native-condition-product-run.lxs"
    clang="$llvm/aarch64-linux-android26-clang"
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
            standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$fixture"
    } > "$work/driver.lxs"
    "$bootstrap" call-task "$work/driver.lxs" emit-condition-product-run-unit "$fixture" > "$work/runner.lxd"
    archives=(liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a
        liblaxis_studio_seed_joint_run.a liblaxis_android_data_activation.a
        liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a
        liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a
        liblaxis_studio_seed_boxed_restart_abi_relocations.a liblaxis_android_loader_frames.a)
    for i in "${!archives[@]}"; do
        archives[$i]="$build/${archives[$i]}"
        test -s "${archives[$i]}"
    done
    "$llvm/llvm-nm" --defined-only "${archives[0]}" |
        awk '$3 == "laxis_reader_worker_program_allocate" { found = 1 } END { exit !found }' ||
        { echo 'Conditions requires the joint Run archive with native worker allocation' >&2; exit 2; }
    condition_objects=()
    if ! "$llvm/llvm-nm" --defined-only "${archives[0]}" |
        awk '$3 == "laxis_reader_session_condition_selected_run" { found = 1 } END { exit !found }'; then
        # The older, plain joint test archive has no linked Conditions owner.
        for unit in compiler metadata activation runtime; do
            bash "$root/build-native-workspace-seed-assembly.sh" "--condition-$unit-object" \
                "$bootstrap" "$work/$unit.lxd"
            "$clang" -c -x assembler "$work/$unit.lxd" -o "$work/$unit.lxc"
        done
        bash "$root/build-studio-request-json-assembly.sh" --joint-condition-session-owner \
            "$bootstrap" "$work/owner.lxd"
        "$clang" -c -x assembler "$work/owner.lxd" -o "$work/owner.lxc"
        condition_objects=("$work/compiler.lxc" "$work/metadata.lxc" "$work/activation.lxc"
            "$work/runtime.lxc" "$work/owner.lxc")
    fi
    "$clang" -static -Wl,--no-undefined,--gc-sections,--strip-debug,-z,max-page-size=16384 \
        -Wl,--wrap=laxis_studio_launch_services,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64 \
        -x assembler "$work/runner.lxd" "$root/standalone-proof/bionic-test-tls.S" \
        -x none "${condition_objects[@]}" \
        -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$work/run.lxc"
    mkdir -- "$work/workspace"
    timeout 60 "$qemu" "$work/run.lxc" "$work/workspace"
    printf 'PASS: Real retained Conditions run returns committed 42, refuses staged 99 and returns 42 after rollback\n'
    exit 0
fi
if [[ ${1:-} == --unattached-preview-frame ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --unattached-preview-frame LLVM_BIN QEMU_AARCH64 PREVIEW_STUDIO_ARCHIVE_DIR" >&2; exit 2; }
    llvm=$(realpath -- "$2"); qemu=$(realpath -- "$3"); build=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    archives=(liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a
        liblaxis_studio_seed_joint_run.a liblaxis_android_data_activation.a
        liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a
        liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a
        liblaxis_studio_seed_boxed_restart_abi_relocations.a liblaxis_android_loader_frames.a)
    for i in "${!archives[@]}"; do
        archives[$i]="$build/${archives[$i]}"
        [[ -s ${archives[$i]} ]] || { echo "Missing native archive: ${archives[$i]}" >&2; exit 1; }
    done
    # Prove the owner distinguishes no attachment from an attached, empty Preview.
    cat > "$work/frame-probe.lxd" <<'ASM'
.text
.global main
.type main,%function
main:
    stp x19,x20,[sp,#-96]!
    str x30,[sp,#16]
    adrp x0,dir
    add x0,x0,:lo12:dir
    mov x1,#0
    mov x2,#0
    bl open
    tbnz w0,#31,1f
    mov w19,w0
    mov x1,#0
    mov x2,#0
    mov x3,#0
    mov x4,#0
    adr x5,consume
    mov x6,#0
    add x7,sp,#32
    add x9,sp,#40
    sub sp,sp,#16
    str x9,[sp]
    bl laxis_studio_owner_start
    add sp,sp,#16
    mov x20,x0
    mov w0,w19
    bl close
    cbnz x20,2f
    ldr x19,[sp,#32]
    cbz x19,2f
    mov x0,x19
    adrp x1,buf
    add x1,x1,:lo12:buf
    mov x2,#4096
    bl laxis_reader_studio_owner_preview_frame
    cmn x0,#50
    cset w20,ne
    bl check_canaries
    orr w20,w20,w0
    mov x0,x19
    adrp x1,editor_event
    add x1,x1,:lo12:editor_event
    mov x2,#15
    adrp x3,empty
    add x3,x3,:lo12:empty
    mov x4,#0
    mov x5,x3
    mov x6,#0
    adr x7,consume
    sub sp,sp,#16
    str xzr,[sp]
    bl laxis_studio_owner_request
    add sp,sp,#16
    cbnz x0,5f
    mov x0,x19
    adrp x1,buf
    add x1,x1,:lo12:buf
    mov x2,#4096
    bl laxis_reader_studio_owner_preview_frame
    cmp x0,#0
    cset w10,ne
    orr w20,w20,w10
    bl check_canaries
    orr w20,w20,w0
    mov x0,x19
    adrp x1,panel_event
    add x1,x1,:lo12:panel_event
    mov x2,#5
    adrp x3,console_panel
    add x3,x3,:lo12:console_panel
    mov x4,#7
    adrp x5,empty
    add x5,x5,:lo12:empty
    mov x6,#0
    adr x7,consume
    sub sp,sp,#16
    str xzr,[sp]
    bl laxis_studio_owner_request
    add sp,sp,#16
    cbnz x0,5f
    mov x0,x19
    adrp x1,eval_event
    add x1,x1,:lo12:eval_event
    mov x2,#4
    adrp x3,source
    add x3,x3,:lo12:source
    mov x4,#(source_end-source)
    adrp x5,empty
    add x5,x5,:lo12:empty
    mov x6,#0
    adr x7,consume
    sub sp,sp,#16
    str xzr,[sp]
    bl laxis_studio_owner_request
    add sp,sp,#16
    cbnz x0,5f
    mov x0,x19
    adrp x1,buf
    add x1,x1,:lo12:buf
    mov x2,#4096
    bl laxis_reader_studio_owner_preview_frame
    cmp x0,#56
    b.ne 6f
    adrp x9,buf
    add x9,x9,:lo12:buf
    adrp x10,expected
    add x10,x10,:lo12:expected
    mov x11,#56
.Lcompare:
    ldrb w12,[x9],#1
    ldrb w13,[x10],#1
    cmp w12,w13
    cset w12,ne
    orr w20,w20,w12
    subs x11,x11,#1
    b.ne .Lcompare
    mov x11,#505
.Ltail:
    ldr x10,[x9],#8
    cmp x10,#123
    cset w10,ne
    orr w20,w20,w10
    subs x11,x11,#1
    b.ne .Ltail
    // Send an old generation first, then a move to the real Console Window.
    adrp x9,packet
    add x9,x9,:lo12:packet
    mov x10,#2
    str x10,[x9,#16]
    mov x0,x19
    mov x1,x9
    mov x2,#56
    bl laxis_reader_studio_owner_preview_input
    cmn x0,#54
    b.ne .Lreject
    adrp x9,packet
    add x9,x9,:lo12:packet
    mov x10,#1
    str x10,[x9,#16]
    mov x0,x19
    mov x1,x9
    mov x2,#56
    bl laxis_reader_studio_owner_preview_input
    cmp x0,#1
    b.ne .Lreject
    mov x0,x19
    adrp x1,eval_event
    add x1,x1,:lo12:eval_event
    mov x2,#4
    adrp x3,button_source
    add x3,x3,:lo12:button_source
    mov x4,#(button_end-button_source)
    adrp x5,empty
    add x5,x5,:lo12:empty
    mov x6,#0
    adr x7,consume
    sub sp,sp,#16
    str xzr,[sp]
    bl laxis_studio_owner_request
    add sp,sp,#16
    cbnz x0,5f
    // Release outside the button, then click inside it.
    mov x0,#0
    mov x1,#0
    bl button_touch
    cmp x0,#1
    b.ne .Lreject
    mov x0,#1
    mov x1,#1
    bl button_touch
    cmp x0,#1
    b.ne .Lreject
    mov x0,#0
    mov x1,#0
    bl button_touch
    cmp x0,#1
    b.ne .Lreject
    mov x0,#1
    mov x1,#0
    bl button_touch
    cmp x0,#1
    b.ne .Lreject
    mov x0,#1
    bl key_transition
    cmp x0,#1
    b.ne .Lreject
    mov x0,#0
    bl key_transition
    cmp x0,#1
    b.ne .Lreject
    mov x0,x19
    adrp x1,eval_event
    add x1,x1,:lo12:eval_event
    mov x2,#4
    adrp x3,poll_source
    add x3,x3,:lo12:poll_source
    mov x4,#(poll_end-poll_source)
    adrp x5,empty
    add x5,x5,:lo12:empty
    mov x6,#0
    adrp x7,reply
    add x7,x7,:lo12:reply
    bl laxis_studio_owner_request_json
    cbnz x0,.Lreject
    adrp x9,reply
    add x9,x9,:lo12:reply
    ldr x0,[x9]
    ldr x1,[x9,#16]
    adrp x2,expected_event
    add x2,x2,:lo12:expected_event
    mov x3,#(expected_event_end-expected_event)
    bl memmem
    cbz x0,.Lreject
    // Replace the real Window, then deliver a late key-up using its old tuple.
    adrp x0,replace_source
    add x0,x0,:lo12:replace_source
    mov x1,#(replace_end-replace_source)
    bl eval_preview
    cbnz x0,.Lreject
    mov x0,x19
    adrp x1,buf
    add x1,x1,:lo12:buf
    mov x2,#4096
    bl laxis_reader_studio_owner_preview_frame
    cmp x0,#56
    b.ne .Lreject
    adrp x9,buf
    add x9,x9,:lo12:buf
    adrp x10,packet
    add x10,x10,:lo12:packet
    ldr x11,[x9,#16]
    ldr x12,[x10,#16]
    cmp x11,x12
    b.ls .Lreject
    mov x0,#0
    bl key_transition
    cmn x0,#54
    b.ne .Lreject
    // A current key is accepted. Any leaked old key-up changes the result.
    adrp x9,buf
    add x9,x9,:lo12:buf
    adrp x10,packet
    add x10,x10,:lo12:packet
    ldp x11,x12,[x9]
    stp x11,x12,[x10]
    ldr x11,[x9,#16]
    str x11,[x10,#16]
    mov x0,#1
    bl key_transition
    cmp x0,#1
    b.ne .Lreject
    adrp x0,replacement_poll
    add x0,x0,:lo12:replacement_poll
    mov x1,#(replacement_poll_end-replacement_poll)
    bl eval_preview
    cbnz x0,.Lreject
    adrp x9,reply
    add x9,x9,:lo12:reply
    ldr x0,[x9]
    ldr x1,[x9,#16]
    adrp x2,expected_replacement_event
    add x2,x2,:lo12:expected_replacement_event
    mov x3,#(expected_replacement_end-expected_replacement_event)
    bl memmem
    cbz x0,.Lreject
    // One row cannot expose an incorrect stride. Check four distinct pixels
    // and a fresh generation through the same retained Preview owner.
    adrp x9,buf
    add x9,x9,:lo12:buf
    ldr x11,[x9,#16]
    str x11,[sp,#24]
    mov x10,#123
    mov x11,#512
.Lreset_render_buf:
    str x10,[x9],#8
    subs x11,x11,#1
    b.ne .Lreset_render_buf
    adrp x0,render_source
    add x0,x0,:lo12:render_source
    mov x1,#(render_end-render_source)
    bl eval_preview
    cbnz x0,.Lreject
    mov x0,x19
    adrp x1,buf
    add x1,x1,:lo12:buf
    mov x2,#4096
    bl laxis_reader_studio_owner_preview_frame
    cmp x0,#64
    b.ne .Lreject
    adrp x9,buf
    add x9,x9,:lo12:buf
    ldp x10,x11,[x9]
    cmp x10,#1
    b.ne .Lreject
    cmp x11,#1
    b.ne .Lreject
    ldr x10,[x9,#16]
    ldr x11,[sp,#24]
    cmp x10,x11
    b.ls .Lreject
    ldp x10,x11,[x9,#24]
    cmp x10,#6
    b.ne .Lreject
    cbnz x11,.Lreject
    add x0,x9,#40
    adrp x1,expected_render
    add x1,x1,:lo12:expected_render
    mov x2,#24
    bl memcmp
    cbnz w0,.Lreject
    adrp x9,buf
    add x9,x9,:lo12:buf
    add x9,x9,#64
    mov x11,#504
.Lrender_tail:
    ldr x10,[x9],#8
    cmp x10,#123
    b.ne .Lreject
    subs x11,x11,#1
    b.ne .Lrender_tail
    mov x0,x19
    bl laxis_studio_owner_destroy
    cbnz x0,3f
    mov w0,w20
    b 4f
1:  mov w0,#11
    b 4f
2:  mov w0,#12
    b 4f
3:  mov w0,#13
    b 4f
5:  mov w0,#14
    b 4f
6:  mov w0,#15
    b 4f
.Lreject:
    mov w0,#16
4:  ldr x30,[sp,#16]
    ldp x19,x20,[sp],#96
    ret
button_touch:
    adrp x9,packet
    add x9,x9,:lo12:packet
    str x0,[x9,#32]
    str x1,[x9,#40]
    str xzr,[x9,#48]
    mov x0,x19
    mov x1,x9
    mov x2,#56
    b laxis_reader_studio_owner_preview_input
key_transition:
    adrp x9,packet
    add x9,x9,:lo12:packet
    adrp x12,key_packet
    add x12,x12,:lo12:key_packet
    // Reuse the version, epoch and generation already accepted for touch.
    ldp x10,x11,[x9]
    stp x10,x11,[x12]
    ldr x10,[x9,#16]
    str x10,[x12,#16]
    str x0,[x12,#32]
    mov x0,x19
    mov x1,x12
    mov x2,#57
    b laxis_reader_studio_owner_preview_input
eval_preview:
    mov x3,x0
    mov x4,x1
    mov x0,x19
    adrp x1,eval_event
    add x1,x1,:lo12:eval_event
    mov x2,#4
    adrp x5,empty
    add x5,x5,:lo12:empty
    mov x6,#0
    adrp x7,reply
    add x7,x7,:lo12:reply
    b laxis_studio_owner_request_json
check_canaries:
    adrp x9,buf
    add x9,x9,:lo12:buf
    mov x11,#512
    mov w0,#0
.Lcanary:
    ldr x10,[x9],#8
    cmp x10,#123
    cset w10,ne
    orr w0,w0,w10
    subs x11,x11,#1
    b.ne .Lcanary
    ret
consume:
    mov x0,#0
    ret
.section .rodata
dir: .asciz "."
editor_event: .ascii "adaptive-editor"
empty: .asciz ""
eval_event: .ascii "eval"
panel_event: .ascii "panel"
console_panel: .ascii "Console"
source: .ascii "(do (def frame-probe-window (window \"Frame probe\" (canvas 2 1 1122867))) (window-size frame-probe-window))"
source_end:
button_source: .ascii "(window-button frame-probe-window \"tap\" \"Tap\" 0 0 1 1)"
button_end:
poll_source: .ascii "(list (window-poll frame-probe-window) (window-poll frame-probe-window) (window-poll frame-probe-window) (window-poll frame-probe-window) (window-poll frame-probe-window) (window-poll frame-probe-window))"
poll_end:
expected_event: .ascii "\\u000a((pointer-move -3 7) (pointer-up 1 0) (click \\\"tap\\\" 0 0) (key-down \\\"a\\\") (key-up \\\"a\\\") unit)\\u000a"
expected_event_end:
replace_source: .ascii "(do (window-close frame-probe-window) (def next-probe-window (window \"Replacement\" (canvas 2 1 1122867))) (window-size next-probe-window))"
replace_end:
replacement_poll: .ascii "(list (window-poll next-probe-window) (window-poll next-probe-window))"
replacement_poll_end:
expected_replacement_event: .ascii "\\u000a((key-down \\\"a\\\") unit)\\u000a"
expected_replacement_end:
render_source:
    .ascii "(do (window-close next-probe-window)"
    .ascii " (def render-probe-canvas (canvas 2 2 (rgb 17 34 51)))"
    .ascii " (def render-probe-window (window \"Render probe\" render-probe-canvas))"
    .ascii " (draw-pixel render-probe-canvas 0 0 (rgb 255 0 0))"
    .ascii " (draw-pixel render-probe-canvas 1 0 (rgb 0 255 0))"
    .ascii " (draw-pixel render-probe-canvas 0 1 (rgb 0 0 255))"
    .ascii " (draw-pixel render-probe-canvas 1 1 (rgb 255 255 255))"
    .ascii " (window-size render-probe-window))"
render_end:
.p2align 2
expected_render: .word 2,2,0xffff0000,0xff00ff00,0xff0000ff,0xffffffff
.p2align 3
expected:
    .quad 1,1,1,4,0
    .word 2,1,0xff112233,0xff112233
.data
.p2align 3
buf: .fill 512,8,123
packet: .quad 1,1,1,1,2,-3,7
key_packet: .quad 0,0,0,2,0,0,1
    .byte 0x61
.p2align 3
reply: .quad reply_bytes,262144,0
.bss
.p2align 3
reply_bytes: .zero 262144
ASM
    "$llvm/aarch64-linux-android26-clang" -static \
        -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384 \
        -Wl,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64,--wrap=laxis_studio_launch_services \
        -x assembler "$work/frame-probe.lxd" \
        -x none "$root/standalone-proof/bionic-test-tls.S" \
        -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$work/frame-probe.lxc"
    mkdir -- "$work/workspace"
    (cd -- "$work/workspace"; timeout 30 "$qemu" "$work/frame-probe.lxc")
    echo 'PASS: Preview owner refusal, exact 2x1 and asymmetric 2x2 frames, Console input FIFO, and stale key refusal'
    exit 0
fi

if [[ ${1:-} == --condition-selected-owner ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --condition-selected-owner LLVM_BIN LAXIS_BOOTSTRAP" >&2; exit 2; }
    llvm=$(realpath -- "$2"); bootstrap=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    driver="$root/build-studio-request-json-assembly.sh"
    for profile in joint-studio-session-owner joint-condition-session-owner; do
        bash "$driver" "--$profile" "$bootstrap" "$work/$profile.lxd"
        "$llvm/aarch64-linux-android26-clang" -c -x assembler "$work/$profile.lxd" -o "$work/$profile.lxc"
    done
    stock=$("$llvm/llvm-readelf" --symbols --wide "$work/joint-studio-session-owner.lxc")
    selected=$("$llvm/llvm-readelf" --symbols --wide "$work/joint-condition-session-owner.lxc")
    ! grep -q 'laxis_reader_session_condition_' <<< "$stock"
    for entry in selected_run close_attachment original_destroy request_active; do
        awk -v sym="laxis_reader_session_condition_$entry" '
            $8 == sym && $6 == "HIDDEN" && $7 != "UND" { found = 1 }
            END { exit !found }
        ' <<< "$selected"
    done
    for target in condition_outer_enter condition_outer_attach condition_outer_detach condition_outer_retry condition_selected_locked_reply; do
        awk -v sym="laxis_reader_$target" '$8 == sym && $7 == "UND" { found = 1 } END { exit !found }' <<< "$selected"
    done
    ! grep -q 'session_condition_dispatch' <<< "$selected"
    awk '$8 == "laxis_reader_session_owner_request_locked" && $7 != "UND" { found = 1 }
        END { exit !found }' <<< "$selected"
    for entry in session_condition_bytes studio_owner_session_request studio_owner_session_destroy; do
        awk -v sym="laxis_reader_$entry" '$8 == sym && $7 != "UND" { found = 1 } END { exit !found }' <<< "$selected"
    done
    for mode in preview preview-conditions; do
        options=(--joint-window-preview-session-owner)
        if [[ $mode == preview-conditions ]]; then options+=(--with-conditions); fi
        bash "$driver" "${options[@]}" "$bootstrap" "$work/$mode.lxd"
        "$llvm/aarch64-linux-android26-clang" -c -x assembler "$work/$mode.lxd" -o "$work/$mode.lxc"
        # Preserve the exact Preview allocation. Conditions uses its reserved word.
        sed -n '/^laxis_reader_session_owner_bytes:/,/^\.size/p' "$work/$mode.lxd" > "$work/$mode-size.lxd"
        grep -Fq 'bl laxis_reader_session_preview_bytes' "$work/$mode-size.lxd"
    done
    cmp "$work/preview-size.lxd" "$work/preview-conditions-size.lxd"
    "$llvm/llvm-readelf" --symbols --wide "$work/preview-conditions.lxc" |
        awk '
            $8 == "laxis_reader_session_condition_selected_run" && $6 == "HIDDEN" && $7 != "UND" { condition = 1 }
            $8 == "laxis_reader_preview_attached_lease" && $6 == "HIDDEN" && $7 != "UND" { preview = 1 }
            END { exit !(condition && preview) }
        '
    echo "PASS: Conditions owner preserves stock dispatch, private bindings and Preview allocation"
    exit 0
fi
if [[ ${1:-} == --condition-selected-entry ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --condition-selected-entry LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2; exit 2; }
    llvm=$(realpath -- "$2"); qemu=$(realpath -- "$3"); bootstrap=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    fixture="$root/tests/native-condition-selected-entry.lxs"
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
            standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$fixture"
    } > "$work/driver.lxs"
    "$bootstrap" call-task "$work/driver.lxs" emit-condition-selected-entry-unit \
        "$root/android-runtime/studio_session_condition_selected.lxs" "$fixture" > "$work/entry.lxd"
    "$llvm/aarch64-linux-android26-clang" -static -nostdlib -Wl,--no-undefined \
        -x assembler "$work/entry.lxd" -o "$work/entry.lxc"
    timeout 10 "$qemu" "$work/entry.lxc"
    echo "PASS: Selected Condition entry uses only the locked owner's paired sidecar"
    exit 0
fi
# Focused workspace replay through an already-linked ARM64 Studio CLI.
# The stale mode takes the matching test-only freshness-wrap executable.
if [[ ${1:-} == --named-project-workspace-cli ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --named-project-workspace-cli LAXIS_BOOTSTRAP QEMU_AARCH64 STUDIO_CLI MODE" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    fixture="$root/tests/native-named-project-workspace-unit.lxs"
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mode=$5
    case "$mode" in
        stock|native-run|native-stale) entry=zero-entry ;;
        fresh|stale|native-refused) entry=entry ;;
        scalar) entry=scalar-entry ;;
        *) echo "Invalid Named Project replay mode: $mode" >&2; exit 2 ;;
    esac
    project="$work/projects/cli"
    mkdir -p "$project/modules/util" "$project/src"
    write_fixture() { "$bootstrap" call-task "$fixture" emit-native-named-project-workspace-file "$1"; }
    if [[ $mode == scalar ]]; then
        write_fixture scalar-project >"$project/cli.lxp"
    else
        write_fixture project >"$project/cli.lxp"
        write_fixture module >"$project/modules/util/util.lxd"
        write_fixture dependency >"$project/src/util.lxs"
    fi
    content=$(write_fixture "$entry")
    printf '%s' "$content" >"$project/src/main.lxs"
    timeout 120 "$qemu" "$cli" studio-request "$work" switch-project cli '' \
        project-menu '' "$content" file-command run-project-plan "$content" \
        panel Console "$content" >"$work/reply.lxd"
    if [[ $mode == native-stale || $mode == stale ]]; then
        grep -Fxq '; changed after compiling' "$project/src/util.lxs"
    fi
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" "$fixture" >"$work/verify.lxs"
    "$bootstrap" call-task "$work/verify.lxs" verify-native-named-project-workspace "$work/reply.lxd" "$mode"
    exit 0
fi
if [[ ${1:-} == --condition-outer-owner-object ]]; then
    (( $# == 3 || $# == 5 )) || { echo "Usage: $0 --condition-outer-owner-object LLVM_BIN LAXIS_BOOTSTRAP [STUDIO_BUILD QEMU_AARCH64]" >&2; exit 2; }
    llvm=$(realpath -- "$2"); bootstrap=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
            standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/tests/native-condition-outer-owner-emitter.lxs"
    } > "$work/driver.lxs"
    fixture=no
    if (( $# == 5 )); then fixture="$root/tests/native-condition-controller-lock.lxs"; fi
    "$bootstrap" call-task "$work/driver.lxs" emit-condition-outer-owner-proof \
        "$root/android-runtime/native_boxed_condition_outer_owner.lxs" \
        "$root/android-runtime/native_owner_sealed_resource.lxs" \
        "$root/android-runtime/native_boxed_condition_controller_lock.lxs" \
        "$root/android-runtime/native_boxed_condition_transients.lxs" "$fixture" > "$work/owner.lxd"
    "$llvm/aarch64-linux-android26-clang" -c -x assembler "$work/owner.lxd" -o "$work/owner.lxc"
    symbols=$("$llvm/llvm-readelf" --symbols --wide "$work/owner.lxc")
    for entry in allocate attach enter leave borrow_receipt retire_receipt close; do
        awk -v sym="laxis_reader_condition_outer_$entry" '
            $8 == sym && $6 == "HIDDEN" && $7 != "UND" { found = 1 }
            END { exit !found }
        ' <<< "$symbols"
    done
    "$bootstrap" call-task "$work/driver.lxs" emit-condition-controller-compile-proof \
        "$root/android-runtime/native_boxed_condition_controller_compile.lxs" > "$work/compile.lxd"
    "$llvm/aarch64-linux-android26-clang" -c -x assembler "$work/compile.lxd" -o "$work/compile.lxc"
    symbols=$("$llvm/llvm-readelf" --symbols --wide "$work/compile.lxc")
    awk '$8 == "laxis_optin_condition_compile_snapshot" && $7 == "UND" { found = 1 }
        END { exit !found }' <<< "$symbols"
    printf 'PASS: Hidden controller ABI; selected compiler ingress remains explicit and unlinked\n'
    if (( $# == 5 )); then
        build=$(realpath -- "$4"); qemu=$(realpath -- "$5")
        archives=(liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a
            liblaxis_studio_seed_joint_run.a liblaxis_android_data_activation.a
            liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a
            liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a
            liblaxis_studio_seed_boxed_restart_abi_relocations.a liblaxis_android_loader_frames.a)
        for i in "${!archives[@]}"; do
            archives[$i]="$build/${archives[$i]}"
            [[ -s ${archives[$i]} ]] || { echo "Missing built production archive: ${archives[$i]}" >&2; exit 1; }
        done
        "$llvm/aarch64-linux-android26-clang" -static \
            -Wl,--no-undefined,--gc-sections,--strip-debug,-z,max-page-size=16384,--wrap=laxis_studio_launch_services \
            "$work/owner.lxc" "$root/standalone-proof/bionic-test-tls.S" \
            -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$work/lock.lxc"
        mkdir -- "$work/root"
        timeout 10 "$qemu" "$work/lock.lxc" "$work/root"
        printf 'PASS: Real Studio inner lock contention blocks outer close; retry destroys paired owner\n'
    fi
    exit 0
fi
if [[ ${1:-} == --production-condition-profile || ${1:-} == --condition-compile-snapshot ||
      ${1:-} == --condition-product-compiler ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --production-condition-profile|--condition-compile-snapshot|--condition-product-compiler STUDIO_BUILD LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2; exit 2; }
    build=$(realpath -- "$2"); llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4"); bootstrap=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    integrated="$root/integrated"
    runtime="$root/android-runtime"
    {
        while IFS= read -r unit; do
            cat -- "$integrated/${unit%.lxc}.lxs"
            printf '\n'
        done < <(sed -nE 's/^\(load "([^"]+)"\)$/\1/p' "$integrated/load-compiler.lxs")
        for unit in closed-boxed-startup closed-callbacks closed-startup closed-source-units \
            standalone-reader-backend standalone-i64-decisions standalone-workspace \
            independent-ir-program boxed-restart-abi-emitter; do
            cat -- "$integrated/managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$integrated/boxed-restart-link-plan.lxs" "$integrated/boxed-restart-text-words.lxs" \
            "$integrated/boxed-condition-profile.lxs" "$integrated/boxed-condition-profile-build.lxs" \
            "$integrated/managed/arm64-studio-condition-compiler-object.lxs" \
            "$integrated/managed/arm64-studio-condition-objects.lxs" \
            "$root/tests/native-condition-profile-proof-emitter.lxs"
    } > "$work/compiler.lxs"
    if [[ $1 == --condition-product-compiler ]]; then
        managed="$integrated/managed"
        bash "$root/build-native-workspace-seed-assembly.sh" --condition-compiler-object \
            "$bootstrap" "$work/product-source.lxd"
        clang="$llvm/aarch64-linux-android26-clang"
        "$clang" -c -x assembler "$work/product-source.lxd" -o "$work/product-source.lxc"
        symbols=$("$llvm/llvm-readelf" --symbols --wide "$work/product-source.lxc")
        awk '$8 == "laxis_aot_condition_compile_source" && $6 == "HIDDEN" && $7 != "UND" { found = 1 }
            END { exit !found }' <<< "$symbols"
        ! grep -Eq 'laxis_test_owner_|laxis_condition_fixture_source' <<< "$symbols"

        bash "$root/build-native-workspace-seed-assembly.sh" --condition-metadata-object \
            "$bootstrap" "$work/record.lxd"
        "$bootstrap" call-task "$work/compiler.lxs" emit-condition-profile-record-runner no |
            sed 's/bl laxis_condition_fixture_source$/bl laxis_aot_condition_compile_source/' > "$work/runner.lxd"
        archives=(liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a
            liblaxis_studio_seed_joint_run.a liblaxis_android_data_activation.a
            liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a
            liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a
            liblaxis_studio_seed_boxed_restart_abi_relocations.a liblaxis_android_loader_frames.a)
        for i in "${!archives[@]}"; do
            archives[$i]="$build/${archives[$i]}"
            test -s "${archives[$i]}"
        done
        "$clang" -static -Wl,--no-undefined,--gc-sections,--strip-debug,-z,max-page-size=16384 \
            -Wl,--wrap=laxis_studio_launch_services \
            -x assembler "$work/runner.lxd" "$work/record.lxd" \
            -x none "$work/product-source.lxc" "$root/standalone-proof/bionic-test-tls.S" \
            -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$work/product.lxc"
        timeout 30 "$qemu" "$work/product.lxc"
        printf 'PASS: Native Conditions compiler emits exact listing and metadata twice; malformed source leaves output untouched\n'
        exit 0
    fi
    if [[ $1 == --condition-compile-snapshot ]]; then
        cat -- "$integrated/managed/arm64-boxed-compiler-source-pack.lxs" \
            "$root/tests/native-condition-outer-owner-emitter.lxs" >> "$work/compiler.lxs"
        "$bootstrap" call-task "$work/compiler.lxs" emit-condition-profile-build-helpers \
            "$integrated/boxed-restart-link-plan.lxs" "$integrated/managed/arm64-boxed-restart-abi-emitter.lxs" \
            > "$work/qualified.lxs"
        cat -- "$work/qualified.lxs" >> "$work/compiler.lxs"
        "$bootstrap" call-task "$work/compiler.lxs" emit-condition-profile-compiler-proof \
            "$runtime/studio_boxed_selection_catalogue.lxd" "$integrated/managed" \
            "$integrated/boxed-condition-profile.lxs" "$root/tests/native-condition-profile-proof-emitter.lxs" \
            > "$work/compiler-binding.lxd"
        "$bootstrap" call-task "$work/compiler.lxs" emit-studio-condition-metadata-object \
            "$integrated/boxed-restart-link-plan.lxs" "$integrated/boxed-condition-profile-build.lxs" \
            "$work/qualified.lxs" "$runtime/native_boxed_condition_producer.lxs" \
            "$integrated/boxed-condition-profile.lxs" "$integrated/managed" > "$work/metadata.lxd"
        "$bootstrap" call-task "$work/compiler.lxs" emit-condition-outer-owner-proof \
            "$runtime/native_boxed_condition_outer_owner.lxs" "$runtime/native_owner_sealed_resource.lxs" \
            "$runtime/native_boxed_condition_controller_lock.lxs" "$runtime/native_boxed_condition_transients.lxs" \
            "$root/tests/native-condition-compile-snapshot.lxs" \
            > "$work/owner.lxd"
        "$bootstrap" call-task "$work/compiler.lxs" emit-condition-controller-compile-proof \
            "$runtime/native_boxed_condition_controller_compile.lxs" > "$work/ingress.lxd"
        "$bootstrap" call-task "$work/compiler.lxs" emit-condition-snapshot-source \
            "$runtime/native_boxed_condition_source.lxs" > "$work/source.lxd"
        "$bootstrap" call-task "$work/compiler.lxs" emit-condition-snapshot-proof \
            "$runtime/native_boxed_condition_snapshot.lxs" > "$work/snapshot.lxd"
        archives=(liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a
            liblaxis_studio_seed_joint_run.a liblaxis_android_data_activation.a
            liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a
            liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a
            liblaxis_studio_seed_boxed_restart_abi_relocations.a liblaxis_android_loader_frames.a)
        for i in "${!archives[@]}"; do
            archives[$i]="$build/${archives[$i]}"
            [[ -s ${archives[$i]} ]] || { echo "Missing built production archive: ${archives[$i]}" >&2; exit 1; }
        done
        # Keep the optional proof small. No build is started if the shared
        # machine is below the coordination margin.
        available=$(df -PB1 "$work" | awk 'NR == 2 {print $4}')
        (( available >= 314572800 )) || { echo 'Condition snapshot proof requires 300 MiB free' >&2; exit 1; }
        "$llvm/aarch64-linux-android26-clang" -static \
            -Wl,--no-undefined,--gc-sections,--strip-debug,-z,max-page-size=16384,--wrap=laxis_studio_launch_services \
            -x assembler "$work/owner.lxd" "$work/compiler-binding.lxd" "$work/metadata.lxd" \
            "$work/ingress.lxd" "$work/source.lxd" "$work/snapshot.lxd" \
            -x none "$root/standalone-proof/bionic-test-tls.S" \
            -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$work/snapshot.lxc"
        (( $(wc -c < "$work/snapshot.lxc") <= 31457280 )) || {
            echo 'Condition snapshot executable exceeds 30 MiB test budget' >&2; exit 1;
        }
        mkdir -- "$work/workspace"
        timeout 10 "$qemu" "$work/snapshot.lxc" "$work/workspace"
        printf 'PASS: Locked sealed snapshots match both records; compiler and erased work teardown retry without replay\n'
        exit 0
    fi
    cat -- "$integrated/boxed-condition-selected-pack.lxs" >> "$work/compiler.lxs"
    "$bootstrap" call-task "$work/compiler.lxs" emit-condition-selected-source-pack-proof \
        "$runtime/studio_scalar_run.lxs" > "$work/selected-pack.lxd"
    awk '
        /bl \.Llinked_boxed_9101$/ { if (state != 0) exit 1; state = 1 }
        /bl laxis_native_committed_read$/ { if (state == 1) state = 2 }
        /bl \.Llinked_boxed_9102$/ { if (state != 2) exit 1; state = 3 }
        END { if (state != 3) exit 1 }
    ' "$work/selected-pack.lxd"
    "$llvm/aarch64-linux-android26-clang" -c -x assembler "$work/selected-pack.lxd" -o "$work/selected-pack.lxc"
    printf 'PASS: Opt-in selected source pack captures before fixed committed buffer read and stock compiler call\n'
    "$bootstrap" call-task "$work/compiler.lxs" emit-condition-profile-build-helpers \
        "$integrated/boxed-restart-link-plan.lxs" "$integrated/managed/arm64-boxed-restart-abi-emitter.lxs" \
        > "$work/qualified.lxs"
    cat -- "$work/qualified.lxs" >> "$work/compiler.lxs"
    "$bootstrap" call-task "$work/compiler.lxs" emit-condition-profile-proof \
        "$runtime/native_boxed_restart_image.lxs" "$runtime/native_boxed_restart_imports.lxs" \
        "$runtime/native_boxed_condition_owner.lxs" > "$work/proof.lxd"
    archives=(
        liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a
        liblaxis_studio_seed_joint_run.a liblaxis_android_data_activation.a
        liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a
        liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a
        liblaxis_studio_seed_boxed_restart_abi_relocations.a liblaxis_android_loader_frames.a)
    for i in "${!archives[@]}"; do
        archives[$i]="$build/${archives[$i]}"
        [[ -s ${archives[$i]} ]] || { echo "Missing built production archive: ${archives[$i]}" >&2; exit 1; }
    done
    "$llvm/aarch64-linux-android26-clang" -static \
        -Wl,--no-undefined,--gc-sections,--strip-debug,-z,max-page-size=16384 \
        -Wl,--wrap=laxis_studio_launch_services,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64 \
        -x assembler "$work/proof.lxd" -x none "$root/standalone-proof/bionic-test-tls.S" \
        -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$work/proof.lxc"
    symbols=$("$llvm/llvm-nm" --defined-only "$work/proof.lxc")
    for kind in address arity; do
        stock=$(awk -v name="laxis_boxed_restart_import_$kind" '$3 == name {print $1}' <<< "$symbols")
        scoped=$(awk -v name="laxis_condition_profile_$kind" '$3 == name {print $1}' <<< "$symbols")
        [[ -n $stock && -n $scoped && $stock != "$scoped" ]] || {
            echo "Condition profile must not substitute stock import $kind" >&2; exit 1;
        }
    done
    timeout 10 "$qemu" "$work/proof.lxc"
    rm -- "$work/proof.lxc"
    printf 'PASS: isolated condition profile, nine ARM64 cases; no resolver substitutions\n'
    "$bootstrap" call-task "$work/compiler.lxs" emit-condition-profile-reader-proof \
        "$integrated/boxed-condition-profile.lxs" "$integrated/managed/arm64-closed-phase.lxs" \
        "$integrated/managed/arm64-control-name-member?.lxs" "$root/tests/native-condition-profile-proof-emitter.lxs" \
        > "$work/reader-task.lxd"
    "$bootstrap" call-task "$work/compiler.lxs" emit-condition-profile-boxed-runner no > "$work/reader-runner.lxd"
    "$llvm/aarch64-linux-android26-clang" -static \
        -Wl,--no-undefined,--gc-sections,--strip-debug,-z,max-page-size=16384,--wrap=laxis_studio_launch_services \
        -x assembler "$work/reader-runner.lxd" "$work/reader-task.lxd" -x none "$root/standalone-proof/bionic-test-tls.S" \
        -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$work/reader.lxc"
    report=$(timeout 10 "$qemu" "$work/reader.lxc")
    rm -- "$work/reader.lxc"
    [[ $report == $'1\n0\n0\n0\n0\n0\n1' ]]
    printf 'PASS: Studio native reader condition admission and five refusals\n'
    cat -- "$integrated/managed/arm64-boxed-compiler-source-pack.lxs" \
        "$root/tests/native-condition-source-owner.lxs" >> "$work/compiler.lxs"
    "$bootstrap" call-task "$work/compiler.lxs" emit-condition-profile-compiler-proof \
        "$runtime/studio_boxed_selection_catalogue.lxd" "$integrated/managed" \
        "$integrated/boxed-condition-profile.lxs" "$root/tests/native-condition-profile-proof-emitter.lxs" \
        > "$work/profile-compiler.lxd"
    "$llvm/aarch64-linux-android26-clang" -static \
        -Wl,--no-undefined,--gc-sections,--strip-debug,-z,max-page-size=16384,--wrap=laxis_studio_launch_services \
        -x assembler "$work/reader-runner.lxd" "$work/profile-compiler.lxd" -x none "$root/standalone-proof/bionic-test-tls.S" \
        -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$work/profile-compiler.lxc"
    if ! timeout 30 "$qemu" "$work/profile-compiler.lxc" > "$work/native-listing.lxd"; then
        head -n 10 "$work/native-listing.lxd" >&2; exit 1
    fi
    rm -- "$work/profile-compiler.lxc"
    "$bootstrap" call-task "$work/compiler.lxs" condition-profile-reference no | sed '/^$/d' > "$work/reference-listing.lxd"
    cmp -- "$work/reference-listing.lxd" "$work/native-listing.lxd"
    printf 'PASS: Native condition compiler listing matches exact bootstrap reference\n'
    "$bootstrap" call-task "$work/compiler.lxs" emit-studio-condition-metadata-object \
        "$integrated/boxed-restart-link-plan.lxs" "$integrated/boxed-condition-profile-build.lxs" \
        "$work/qualified.lxs" "$runtime/native_boxed_condition_producer.lxs" \
        "$integrated/boxed-condition-profile.lxs" "$integrated/managed" > "$work/profile-record.lxd"
    "$bootstrap" call-task "$work/compiler.lxs" emit-condition-profile-record-runner no > "$work/record-runner.lxd"
    "$llvm/aarch64-linux-android26-clang" -static \
        -Wl,--no-undefined,--gc-sections,--strip-debug,-z,max-page-size=16384,--wrap=laxis_studio_launch_services \
        -x assembler "$work/record-runner.lxd" "$work/profile-record.lxd" "$work/profile-compiler.lxd" -x none "$root/standalone-proof/bionic-test-tls.S" \
        -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$work/profile-record.lxc"
    timeout 10 "$qemu" "$work/profile-record.lxc"
    rm -- "$work/profile-record.lxc"
    printf 'PASS: Two independent condition records match the exact bootstrap reference; malformed source leaves output untouched\n'
    "$bootstrap" call-task "$work/compiler.lxs" condition-source-fixture-emit \
        "$runtime/native_boxed_condition_source.lxs" "$runtime/native_owner_sealed_resource.lxs" \
        "$root/tests/native-condition-source-owner.lxs" \
        > "$work/source-owner.lxd"
    "$bootstrap" call-task "$work/compiler.lxs" emit-condition-profile-record-runner borrowed > "$work/borrowed-runner.lxd"
    "$llvm/aarch64-linux-android26-clang" -static \
        -Wl,--no-undefined,--gc-sections,--strip-debug,-z,max-page-size=16384,--wrap=laxis_studio_dispatch,--wrap=laxis_studio_launch_services \
        -x assembler "$work/source-owner.lxd" "$work/borrowed-runner.lxd" "$work/profile-record.lxd" "$work/profile-compiler.lxd" -x none "$root/standalone-proof/bionic-test-tls.S" \
        -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$work/source-owner.lxc"
    mkdir -- "$work/owner-workspace"
    timeout 10 "$qemu" "$work/source-owner.lxc" "$work/owner-workspace"
    printf 'PASS: Locked Studio Run matches both records; ledger geometry, staged read and teardown checks pass\n'
    exit 0
fi
if [[ ${1:-} == --production-managed-transfer ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --production-managed-transfer LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2; exit 2; }
    llvm=$(realpath -- "$2"); qemu=$(realpath -- "$3"); bootstrap=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    (
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
            standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/tests/aot-compiler-owner-transfer-emitter.lxs"
    ) > "$work/transfer-emitter.lxs"
    (
        sed '/^; Scratch value constructors/,$d' "$root/native_circular_cons.lxs"
        cat -- "$root/android-runtime/native_project_compiler_transfer.lxs" \
            "$root/tests/aot-compiler-owner-transfer.lxs"
    ) > "$work/transfer-source.lxs"
    "$bootstrap" call-task "$work/transfer-emitter.lxs" aot-compiler-owner-transfer-proof \
        "($(cat -- "$work/transfer-source.lxs"))" > "$work/transfer.lxd"
    "$llvm/aarch64-linux-android26-clang" -static -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384 \
        -x assembler "$work/transfer.lxd" -x none "$root/standalone-proof/bionic-test-tls.S" \
        "$root/standalone-runtime/value-arena.S" -o "$work/transfer.lxc"
    generated=$(( $(wc -c < "$work/transfer.lxd") + $(wc -c < "$work/transfer.lxc") ))
    (( generated < 10485760 ))
    timeout 30 "$qemu" "$work/transfer.lxc"
    printf 'Generated ARM64 proof assembly and binary: %s bytes\n' "$generated"
    exit 0
fi
if [[ ${1:-} == --production-managed-compact || ${1:-} == --production-managed-owner-compact ]]; then
    mode=regular
    [[ $1 != --production-managed-owner-compact ]] || mode=transfer
    (( $# == 5 )) || { echo "Usage: $0 [--production-managed-compact|--production-managed-owner-compact] STUDIO_BUILD LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2; exit 2; }
    build=$(realpath -- "$2"); llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4"); bootstrap=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    fixture="$work/compact-fixture.lxs"
    cat -- "$root/tests/aot-compact-owner.lxs" "$root/tests/aot-compact-owner-set.lxs" > "$fixture"
    if [[ $mode == transfer ]]; then
        cat -- "$root/tests/aot-compact-owner-transfer-entry.lxs" >> "$fixture"
    fi
    catalogue="$root/tests/aot-compact-owner-catalogue.lxd"
    (
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
            standalone-reader-backend closed-source-units closed-library-set closed-callbacks closed-startup \
            closed-boxed-startup boxed-compiler-source-pack; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/tests/aot-quoted-spine.lxs" "$fixture"
        if [[ $mode == transfer ]]; then
            cat -- "$root/tests/aot-compiler-owner-transfer-emitter.lxs"
        fi
    ) > "$work/compact-bootstrap.lxs"
    "$bootstrap" call-task "$work/compact-bootstrap.lxs" quote-spine-test no
    "$bootstrap" call-task "$work/compact-bootstrap.lxs" compact-owner-emit \
        "$catalogue" "$root/integrated" "$fixture" "$mode" > "$work/compact-compiler.lxd"
    "$bootstrap" call-task "$fixture" compact-owner-runner "$mode" > "$work/compact-runner.lxd"
    while IFS= read -r unit; do
        cat -- "$root/integrated/${unit%.lxc}.lxs"
        printf '\n'
    done < <(sed -nE 's/^\(load "([^"]+)"\)$/\1/p' "$root/integrated/load-compiler.lxs") > "$work/host-compiler.lxs"
    cat -- "$root/integrated/artifact-writer.lxs" "$managed"/arm64-aot-owned-{plan,catalog,compact-set}.lxs \
        "$fixture" "$root/tests/aot-byte-buffer.lxs" >> "$work/host-compiler.lxs"
    cat >> "$work/host-compiler.lxs" <<'LAXIS'
(def compact-owner-set-read-count 0)
(defn studio-source-forms (text)
    (set compact-owner-set-read-count (+ compact-owner-set-read-count 1))
    (compact-owner-set-fixture-reader text))
LAXIS
    "$bootstrap" call-task "$work/host-compiler.lxs" aot-byte-buffer-test no
    "$bootstrap" call-task "$work/host-compiler.lxs" compact-owner-set-host-checks no
    "$bootstrap" call-task "$work/host-compiler.lxs" compact-owner-set-host-reference no \
        | sed '/^$/d' > "$work/host-set-reference.lxd"
    "$bootstrap" call-task "$work/host-compiler.lxs" compact-owner-set-host-reference large \
        | sed '/^$/d' > "$work/host-large-set-reference.lxd"
    "$bootstrap" call-task "$work/host-compiler.lxs" compact-owner-host-reference '(+ 40 2)' \
        | sed '/^$/d' > "$work/host-reference.lxd"
    archives=(
        liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a
        liblaxis_studio_seed_joint_run.a liblaxis_android_data_activation.a
        liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a
        liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a
        liblaxis_studio_seed_boxed_restart_abi_relocations.a liblaxis_android_loader_frames.a)
    for i in "${!archives[@]}"; do
        archives[$i]="$build/${archives[$i]}"
        [[ -s ${archives[$i]} ]] || { echo "Missing built production archive: ${archives[$i]}" >&2; exit 1; }
    done
    extra_assembly=()
    strip=()
    if [[ $mode == transfer ]]; then
        cat -- "$root/android-runtime/native_project_compiler_transfer.lxs" \
            "$root/tests/aot-compact-owner-transfer-compile.lxs" > "$work/owned-transfer.lxs"
        "$bootstrap" call-task "$work/compact-bootstrap.lxs" aot-compiler-owner-with-compact \
            "($(cat -- "$work/owned-transfer.lxs"))" > "$work/transfer.lxd"
        extra_assembly+=("$work/transfer.lxd")
        strip+=(-Wl,--strip-all)
        free_kib=$(df -Pk "$work" | awk 'NR == 2 {print $4}')
        (( free_kib >= 327680 )) || { echo "Compiler owner fixture needs 320 MiB free before exact relink." >&2; exit 1; }
    fi
    "$llvm/aarch64-linux-android26-clang" -static "${strip[@]}" \
        -Wl,--no-undefined,--wrap=laxis_studio_launch_services,--gc-sections,-z,max-page-size=16384 \
        -x assembler "$work/compact-runner.lxd" "$work/compact-compiler.lxd" "${extra_assembly[@]}" \
        -x none "$root/standalone-proof/bionic-test-tls.S" \
        -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$work/compact-compiler.lxc"
    if [[ $mode == transfer ]]; then
        proof_bytes=$(( $(wc -c < "$work/compact-runner.lxd") + $(wc -c < "$work/compact-compiler.lxd") + \
            $(wc -c < "$work/transfer.lxd") + $(wc -c < "$work/compact-compiler.lxc") ))
        (( proof_bytes <= 31457280 )) || { echo "Compiler owner fixture exceeded 30 MiB generated budget." >&2; exit 1; }
        timeout 30 "$qemu" "$work/compact-compiler.lxc" compile exact captured receipt through copied byte sink \
            > "$work/native-transfer-result.lxd"
        cmp "$work/host-set-reference.lxd" "$work/native-transfer-result.lxd"
        while IFS= read -r byte; do
                [[ -n "$byte" ]] || continue
            printf -v escaped '\\x%02x' "$byte"
            printf '%b' "$escaped"
        done < "$work/native-transfer-result.lxd" | sha256sum | awk '{ print "Raw artifact SHA-256: " $1 }'
        printf 'PASS copied owner produced exact %s LAXAOT2 octets; forged, stale and spent receipts rejected\n' \
            "$(wc -l < "$work/native-transfer-result.lxd")"
        printf 'Temporary generated assembly and stripped ELF: %s bytes\n' "$proof_bytes"
        exit 0
    fi
    timeout 30 "$qemu" "$work/compact-compiler.lxc" > "$work/native-result.lxd"
    [[ $(wc -l < "$work/native-result.lxd") == 120 ]]
    cmp "$work/host-reference.lxd" "$work/native-result.lxd"
    echo 'PASS exact 120 native LAXCE1 octets match original host compiler'
    timeout 30 "$qemu" "$work/compact-compiler.lxc" builtins
    timeout 30 "$qemu" "$work/compact-compiler.lxc" width 256
    timeout 30 "$qemu" "$work/compact-compiler.lxc" set bytes exact > "$work/native-set-result.lxd"
    cmp "$work/host-set-reference.lxd" "$work/native-set-result.lxd"
    timeout 30 "$qemu" "$work/compact-compiler.lxc" set bytes exact at 8192 > "$work/native-small-arena-result.lxd"
    cmp "$work/native-set-result.lxd" "$work/native-small-arena-result.lxd"
    printf 'PASS exact %s native LAXAOT2 octets match host at unchanged 8192 and 16384 slots\n' "$(wc -l < "$work/native-set-result.lxd")"
    timeout 30 "$qemu" "$work/compact-compiler.lxc" reject out of profile
    timeout 30 "$qemu" "$work/compact-compiler.lxc" refuse larger at original 8192 slots
    timeout 30 "$qemu" "$work/compact-compiler.lxc" larger compiles in existing app sized arena > "$work/native-large-set-result.lxd"
    cmp "$work/host-large-set-reference.lxd" "$work/native-large-set-result.lxd"
    printf 'PASS exact %s larger native LAXAOT2 octets match host at unchanged 16384 slots\n' "$(wc -l < "$work/native-large-set-result.lxd")"
    exit 0
fi
if [[ ${1:-} == --production-managed-named-verify ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --production-managed-named-verify STUDIO_BUILD LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2; exit 2; }
    build=$(realpath -- "$2"); llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4"); bootstrap=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    {
        while IFS= read -r unit; do
            cat -- "$root/integrated/${unit%.lxc}.lxs"
            printf '\n'
        done < <(sed -nE 's/^\(load "([^"]+)"\)$/\1/p' "$root/integrated/load-compiler.lxs")
        cat -- "$root/integrated/artifact-writer.lxs" \
            "$managed/arm64-studio-managed-console-named-compile.lxs" \
            "$root/tests/managed-console-named-compile-unit.lxs"
    } > "$work/compiler.lxs"
    "$bootstrap" call-task "$work/compiler.lxs" emit-staged-named-saved-images "" > "$work/images.lxd"
    "$llvm/aarch64-linux-android26-clang" -c -x assembler "$work/images.lxd" -o "$work/images.lxc"
    "$llvm/llvm-objcopy" \
        --dump-section ".laxis_test_named_source=$work/named.lxs" \
        --dump-section ".laxis_test_named_image=$work/named.lxc" \
        --dump-section ".laxis_test_stale_image=$work/stale.lxc" "$work/images.lxc" "$work/images-copy.lxc"
    cp "$work/named.lxs" "$work/stale.lxs"
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/tests/managed-console-named-saved-emitter.lxs"
    } > "$work/emitter.lxs"
    "$bootstrap" call-task "$work/emitter.lxs" emit-staged-named-saved-unit \
        "$root/tests/managed-console-named-saved-unit.lxs" > "$work/runner.lxd"
    archives=(liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a
        liblaxis_studio_seed_joint_run.a liblaxis_android_data_activation.a
        liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a
        liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a
        liblaxis_studio_seed_boxed_restart_abi_relocations.a liblaxis_android_loader_frames.a)
    for i in "${!archives[@]}"; do
        archives[$i]="$build/${archives[$i]}"
        [[ -s ${archives[$i]} ]] || { echo "Missing native archive: ${archives[$i]}" >&2; exit 1; }
    done
    "$llvm/aarch64-linux-android26-clang" -static \
        -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64,--wrap=laxis_studio_launch_services \
        -x assembler "$work/runner.lxd" -x none "$root/standalone-proof/bionic-test-tls.S" \
        -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$work/verify.lxc"
    (cd "$work"; timeout 15 "$qemu" "$work/verify.lxc")
    echo 'PASS: real saved-artifact capture verifies the named native plan and refuses stale bytes without writing output'
    "$bootstrap" call-task "$work/emitter.lxs" emit-staged-named-saved-call-unit "" > "$work/call.lxd"
    "$llvm/aarch64-linux-android26-clang" -static \
        -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64,--wrap=laxis_studio_launch_services,--wrap=laxis_reader_worker_console_heap_roots_add \
        -x assembler "$work/call.lxd" -x none "$root/standalone-proof/bionic-test-tls.S" \
        -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$work/call.lxc"
    (cd "$work"; timeout 15 "$qemu" "$work/call.lxc")
    echo 'PASS: saved artifact compiles, verifies, dispatches through the named owner and roots the result'
    exit 0
fi

if [[ ${1:-} == --production-managed-replay ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --production-managed-replay STUDIO_BUILD LLVM_BIN QEMU_AARCH64 LAXIS_BOOTSTRAP" >&2; exit 2; }
    build=$(realpath -- "$2"); llvm=$(realpath -- "$3")
    qemu=$(realpath -- "$4"); bootstrap=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    fixture="$root/tests/aot-managed-replay-prelinked.lxs"
    archives=(
        liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a
        liblaxis_studio_seed_joint_run.a liblaxis_android_data_activation.a
        liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a
        liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a
        liblaxis_studio_seed_boxed_restart_abi_relocations.a liblaxis_android_loader_frames.a)
    for i in "${!archives[@]}"; do
        archives[$i]="$build/${archives[$i]}"
        [[ -s ${archives[$i]} ]] || { echo "Missing built production archive: ${archives[$i]}" >&2; exit 1; }
    done
    cat "$fixture" > "$work/transport.lxs"
    "$bootstrap" call-task "$work/transport.lxs" replay-test-reader-probe no > "$work/reader.lxd"
    "$bootstrap" call-task "$work/transport.lxs" replay-test-execution-probe no > "$work/runner.lxd"
    link() {
        local out=$1
        shift
        "$llvm/aarch64-linux-android26-clang" -static -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384 \
            -x assembler "$@" -x none "$root/standalone-proof/bionic-test-tls.S" \
            -Wl,--start-group "${archives[@]}" -Wl,--end-group -lz -lm -o "$out"
    }
    link "$work/reader.lxc" "$work/reader.lxd"
    "$qemu" "$work/reader.lxc" > "$work/native-spans.lxd"
    mapfile -t spans < "$work/native-spans.lxd"
    [[ ${#spans[@]} == 8 && ${spans[5]} == 'rows 5' && ${spans[7]} == 'rows 1' ]]
    for i in 0 1 2 3 4 6; do
        [[ ${spans[$i]} =~ ^\([0-9]+\ [0-9]+\)$ ]]
    done
    while IFS= read -r unit; do
        cat -- "$root/integrated/${unit%.lxc}.lxs"
        printf '\n'
    done < <(sed -nE 's/^\(load "([^"]+)"\)$/\1/p' "$root/integrated/load-compiler.lxs") > "$work/compiler.lxs"
    cat "$root/integrated/artifact-writer.lxs" "$managed/arm64-studio-scalar-tree.lxs" \
        "$managed/arm64-aot-owned-catalog.lxs" "$fixture" >> "$work/compiler.lxs"
    cat >> "$work/compiler.lxs" <<LAXIS
(defn fixture-reader-row (source bounds)
   (append bounds (list (read (text-slice source (car bounds) (at bounds 1))))))
(defn studio-source-forms (text)
   (cond
       ((eq? text replay-root) (list true (map (fn (bounds) (fixture-reader-row text bounds))
          '(${spans[0]} ${spans[1]} ${spans[2]} ${spans[3]} ${spans[4]}))))
       ((eq? text replay-child) (list true (list (fixture-reader-row text '${spans[6]}))))
       (else (list false 0))))
LAXIS
    "$bootstrap" call-task "$work/compiler.lxs" replay-test-fixture no > "$work/program.lxd"
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' 'control-global-name?' \
            closed-phase independent-ir-program standalone-i64-decisions standalone-workspace \
            standalone-reader-backend managed-aot-frame-emitter; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        printf '%s\n' '(defn emit (src) (list true (arm64-managed-aot-add-frame (read src))))'
    } > "$work/frame-compiler.lxs"
    "$bootstrap" call-task "$work/frame-compiler.lxs" emit \
        "($(cat "$root/android-runtime/native_managed_aot_frame.lxs"))" > "$work/frame.lxd"
    link "$work/replay.lxc" "$work/runner.lxd" "$work/frame.lxd" "$work/program.lxd"
    trace=$(timeout 30 "$qemu" "$work/replay.lxc")
    [[ "$trace" == '3 -42 11 -42 44 PASS prelinked two-unit managed AOT ordered replay' ]]
    printf '%s\n' "$trace"
    exit 0
fi


if [[ ${1:-} == --native-checkpoint-capture || ${1:-} == --native-checkpoint-prepare ]]; then
    checkpoint=${1#--native-checkpoint-}
    (( $# == 5 )) || { echo "Usage: $0 --native-checkpoint-$checkpoint LAXIS_BOOTSTRAP NDK_LLVM_BIN QEMU_AARCH64 STOCK_STUDIO_ARCHIVE_DIR" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); bin=$(realpath -- "$3"); qemu=$(realpath -- "$4"); archives=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    checkpoint_link=()
    if [[ $checkpoint == prepare ]]; then checkpoint_link+=(-Wl,--wrap=pthread_join,--wrap=laxis_worker_reservation_claim); fi
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' \
            'control-global-name?' closed-phase closed-source-units independent-ir-program standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/tests/native-checkpoint-worker-$checkpoint-emitter.lxs"
    } > "$work/emit.lxs"
    {
        for unit in native_checkpoint_shared native_checkpoint_worker_receipt native_checkpoint_worker_capture; do
            cat -- "$root/android-runtime/$unit.lxs"; printf '\n'
        done
        if [[ $checkpoint == prepare ]]; then
            # Compile the changed child mapping and dispatcher, while
            # linking the real worker launcher and collector from stock.
            # Give recompiled definitions fixture-private labels so the
            # stock archive keeps its ordinary worker definitions too.
            sed -E 's/\b(worker_child_|worker_services_|checkpoint_guest_|checkpoint_owner_role)/fixture_\1/g' \
                "$root/android-runtime/native_worker_environment.lxs" \
                "$root/android-runtime/native_checkpoint_worker_prepare.lxs" \
                "$root/android-runtime/native_checkpoint_worker_collect.lxs" \
                "$root/android-runtime/native_checkpoint_worker_dispatch.lxs" \
                "$root/android-runtime/native_checkpoint_parent.lxs" \
                "$root/android-runtime/native_checkpoint_batch.lxs" \
                "$root/android-runtime/native_checkpoint_console.lxs" \
                "$root/tests/native-checkpoint-worker-launch-fixture.lxs" \
                "$root/tests/native-checkpoint-worker-prepare-fixture.lxs" \
                "$root/tests/native-checkpoint-worker-batch-fixture.lxs"
        else
            cat -- "$root/tests/native-checkpoint-worker-capture-fixture.lxs"
        fi
    } > "$work/capture.lxs"
    "$bootstrap" call-task "$work/emit.lxs" "checkpoint_${checkpoint}_emit" "$work/capture.lxs" > "$work/fixture.lxd"
    "$bin/aarch64-linux-android26-clang" -x assembler -c "$work/fixture.lxd" -o "$work/fixture-object.lxc"
    (
        cd -- "$archives"
        "$bin/aarch64-linux-android26-clang" -static -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384 \
            -Wl,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64,--wrap=laxis_studio_launch_services \
            "${checkpoint_link[@]}" "$work/fixture-object.lxc" "$root/standalone-proof/bionic-test-tls.S" \
            -Wl,--start-group liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a liblaxis_studio_seed_joint_run.a \
            liblaxis_android_data_activation.a liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a \
            liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a liblaxis_studio_seed_boxed_restart_abi_relocations.a \
            liblaxis_android_loader_frames.a -Wl,--end-group -lz -lm -o "$work/capture.lxc"
    )
    if readelf -l "$work/capture.lxc" | grep -q INTERP ||
       readelf -d "$work/capture.lxc" | grep -q NEEDED; then
        echo "Checkpoint $checkpoint fixture must be statically linked" >&2
        exit 1
    fi
    timeout 20 "$qemu" "$work/capture.lxc"
    if [[ $checkpoint == prepare ]]; then
        printf '%s\n' 'PASS: checkpoint preparation, parallel batch, retry, and parent reconciliation'
    else
        printf '%s\n' 'PASS: selected checkpoint capture, worker alias calls, and denied result transfer'
    fi
    exit 0
fi

if [[ ${1:-} == --native-checkpoint-shared ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --native-checkpoint-shared LAXIS_BOOTSTRAP QEMU_AARCH64 ANDROID_ARM64_CLANG" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); clang=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' \
            'control-global-name?' closed-phase closed-source-units independent-ir-program \
            standalone-reader-backend native-checkpoint-emitter worker-reservation-abi; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/tests/native-checkpoint-shared-receipt-emitter.lxs"
    } > "$work/emit.lxs"
    "$bootstrap" call-task "$work/emit.lxs" checkpoint-shared-build \
        "$root/android-runtime/native_checkpoint_shared.lxs" > "$work/shared.lxd"
    for fixture in receipt thread; do
        runner="checkpoint-shared-fixture"
        rounds=1
        if [[ $fixture == thread ]]; then
            runner="checkpoint-shared-thread-fixture"
            rounds=24
        fi
        "$bootstrap" call-task "$root/tests/native-checkpoint-shared-$fixture-fixture.lxs" \
            "$runner" unit > "$work/fixture.lxd"
        "$clang" -static -Wl,--no-undefined,-z,max-page-size=16384 -x assembler \
            "$work/shared.lxd" "$work/fixture.lxd" "$root/standalone-proof/bionic-test-tls.S" \
            -o "$work/checkpoint-$fixture.lxc"
        if readelf -l "$work/checkpoint-$fixture.lxc" | grep -q INTERP ||
           readelf -d "$work/checkpoint-$fixture.lxc" | grep -q NEEDED; then
            echo "Shared checkpoint fixture must be statically linked: $fixture" >&2
            exit 1
        fi
        for ((i=0; i<rounds; i++)); do
            timeout 10 "$qemu" "$work/checkpoint-$fixture.lxc"
        done
    done
    "$bootstrap" call-task "$work/emit.lxs" checkpoint-worker-receipt-build \
        "$root/android-runtime/native_checkpoint_shared.lxs" \
        "$root/android-runtime/native_checkpoint_worker_receipt.lxs" \
        "$root/android-runtime/native_checkpoint_worker_collect.lxs" \
        "$root/android-runtime/native_worker_call.lxs" \
        "$root/tests/native-checkpoint-worker-receipt-fixture.lxs" > "$work/worker-receipt.lxd"
    "$clang" -static -Wl,--no-undefined,-z,max-page-size=16384 -x assembler \
        "$work/worker-receipt.lxd" "$root/standalone-proof/bionic-test-tls.S" \
        -o "$work/checkpoint-worker-receipt.lxc"
    if readelf -l "$work/checkpoint-worker-receipt.lxc" | grep -q INTERP ||
       readelf -d "$work/checkpoint-worker-receipt.lxc" | grep -q NEEDED; then
        echo 'Worker checkpoint receipt fixture must be statically linked' >&2
        exit 1
    fi
    timeout 10 "$qemu" "$work/checkpoint-worker-receipt.lxc"
    printf '%s\n' 'PASS: shared checkpoint, real two-worker arrival, and Studio collector receipt lifecycle'
    exit 0
fi

if [[ ${1:-} == --workspace-source-matches-unit ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --workspace-source-matches-unit LAXIS_BOOTSTRAP NDK_LLVM_BIN QEMU STOCK_ARCHIVE_DIR" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); bin=$(realpath -- "$3")
    qemu=$(realpath -- "$4"); archives=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir -p "$work/project/src"
    python3 - "$work/project/src" <<'PYTHON'
from pathlib import Path
import sys
src = Path(sys.argv[1])
exact = b"A" * 105091
(src / "exact.lxs").write_bytes(exact)
(src / "changed.lxs").write_bytes(exact[:-1] + b"B")
(src / "longer.lxs").write_bytes(exact + b"A")
(src / "link.lxs").symlink_to("exact.lxs")
bundled = b"S" * 731748
(src / "studio.lxs").write_bytes(bundled)
(src / "studio-edit.lxs").write_bytes(bundled[:-1] + b"X")
(src / "empty.lxs").write_bytes(b"")
(src / "at-limit.lxs").write_bytes(b"A" * 1048575 + b"Z")
with (src / "over.lxs").open("wb") as file:
    file.truncate(1048577)
PYTHON
    bash "$root/build-studio-source-reader-assembly.sh" --workspace-enumeration "$bootstrap" "$work/owner.lxd"
    cat > "$work/fixture.lxd" <<'ASM'
.text
.global main
.type main,%function
.macro box_name label
    mov x0,x19
    adrp x1,\label
    add x1,x1,:lo12:\label
    ldr x2,=(\label\()_end-\label)
    bl laxis_arena_text
.endm
.macro linked_path label
    mov x0,x19
    adrp x1,\label
    add x1,x1,:lo12:\label
    ldr x2,=(\label\()_end-\label)
    bl laxis_arena_linked_text
.endm
.macro check label answer failure
    mov w24,#\failure
    box_name \label
    cmp x0,#0
    b.le .Lfail
    mov x1,x0
    mov x0,x20
    mov x2,x21
    bl laxis_native_studio_workspace_source_matches
    mov x1,x0
    mov x0,x19
    bl laxis_arena_scalar_payload
    cmp x0,#\answer
    b.ne .Lfail
.endm
.macro check_bundled label answer failure
    mov w24,#\failure
    box_name \label
    cmp x0,#0
    b.le .Lfail
    mov x1,x0
    mov x0,x20
    bl laxis_native_studio_workspace_bundled_source_matches
    .if \answer >= 0
    mov x1,x0
    mov x0,x19
    bl laxis_arena_scalar_payload
    cmp x0,#\answer
    .else
    cmn x0,#-\answer
    .endif
    b.ne .Lfail
.endm
main:
    stp x19,x20,[sp,#-64]!
    stp x21,x22,[sp,#16]
    stp x23,x30,[sp,#32]
    str x24,[sp,#48]
    mov w24,#51
    adrp x19,arena
    add x19,x19,:lo12:arena
    adrp x20,env
    add x20,x20,:lo12:env
    mov x0,x19
    ldr x1,=(arena_end-arena)
    mov x2,#64
    ldr x3,=105400
    bl laxis_arena_init
    cbnz x0,.Lfail
    str x19,[x20]
    mov w24,#52
    adrp x0,dot
    add x0,x0,:lo12:dot
    mov x1,#0
    bl open
    tbnz w0,#31,.Lfail
    mov x22,x0
    add w0,w0,#1
    str w0,[x20,#120]
    mov w24,#53
    box_name expected
    cmp x0,#0
    b.le .Lfail
    mov x21,x0
    // Keep less than 1 KiB of arena text free; no 105 KiB reread can fit.
    check exact,1,54
    check exact,1,55
    check changed,0,56
    check longer,0,57
    check missing,0,58
    check link,0,59
    mov w24,#60
    ldr x23,[x19,#16]
    box_name exact
    mov x1,x0
    mov x0,x20
    mov x2,x21
    bl laxis_native_studio_workspace_source_matches
    ldr x0,[x19,#16]
    sub x0,x0,x23
    cmp x0,#(exact_end-exact)
    b.ne .Lfail
    mov w24,#61
    box_name exact
    mov x1,x0
    mov x0,x20
    bl laxis_native_studio_workspace_snapshot_read
    mov x1,x0
    mov x0,x19
    bl laxis_arena_scalar_payload
    cmn x0,#53
    b.ne .Lfail
    adrp x0,bundled_source
    add x0,x0,:lo12:bundled_source
    ldr x1,=(bundled_source_end-bundled_source)
    stp x0,x1,[x20,#144]
    check_bundled bundled,1,62
    check_bundled bundled_edit,0,63
    check_bundled longer,0,64
    check_bundled missing,-62,65
    check_bundled link,-63,66
    check_bundled over_limit,-64,67
    mov w24,#68
    ldr x23,[x19,#16]
    check_bundled bundled,1,68
    ldr x0,[x19,#16]
    sub x0,x0,x23
    cmp x0,#(bundled_end-bundled)
    b.ne .Lfail
    // The earlier compare must work with a tight arena. Give the
    // real read path a separate arena with enough room for a 1 MiB value.
    mov w24,#69
    adrp x19,read_arena
    add x19,x19,:lo12:read_arena
    mov x0,x19
    ldr x1,=(read_arena_end-read_arena)
    mov x2,#64
    mov x3,#0x100000
    bl laxis_arena_init
    cbnz x0,.Lfail
    str x19,[x20]
    mov w24,#70
    linked_path empty
    mov x1,x0
    mov x0,x20
    bl laxis_native_studio_workspace_read
    cmp x0,#0
    b.le .Lfail
    mov x1,x0
    mov x0,x19
    bl laxis_arena_text_view
    cbz x0,.Lfail
    cbnz x1,.Lfail
    mov w24,#71
    linked_path at_limit
    mov x1,x0
    mov x0,x20
    bl laxis_native_studio_workspace_read
    cmp x0,#0
    b.le .Lfail
    mov x1,x0
    mov x0,x19
    bl laxis_arena_text_view
    cbz x0,.Lfail
    cmp x1,#0x100,lsl #12
    b.ne .Lfail
    ldrb w9,[x0]
    cmp w9,#65
    b.ne .Lfail
    add x0,x0,x1
    ldurb w9,[x0,#-1]
    cmp w9,#90
    b.ne .Lfail
    mov w24,#72
    linked_path over_limit
    mov x1,x0
    mov x0,x20
    bl laxis_native_studio_workspace_read
    cmn x0,#64
    b.ne .Lfail
    mov x0,x22
    bl close
    cbnz x0,.Lfail
    mov w0,#0
    b .Lreturn
.Lfail:
    mov w0,w24
.Lreturn:
    ldr x24,[sp,#48]
    ldp x23,x30,[sp,#32]
    ldp x21,x22,[sp,#16]
    ldp x19,x20,[sp],#64
    ret
.section .rodata
dot: .asciz "."
exact: .ascii "src/exact.lxs"
exact_end:
changed: .ascii "src/changed.lxs"
changed_end:
longer: .ascii "src/longer.lxs"
longer_end:
missing: .ascii "src/missing.lxs"
missing_end:
link: .ascii "src/link.lxs"
link_end:
expected: .fill 105091,1,65
expected_end:
bundled: .ascii "src/studio.lxs"
bundled_end:
bundled_edit: .ascii "src/studio-edit.lxs"
bundled_edit_end:
empty: .ascii "src/empty.lxs"
empty_end:
at_limit: .ascii "src/at-limit.lxs"
at_limit_end:
over_limit: .ascii "src/over.lxs"
over_limit_end:
bundled_source: .fill 731748,1,83
bundled_source_end:
.bss
.p2align 4
// Include the stock per-owner scalar cache beyond the environment header.
env: .zero 32768
arena: .zero 108000
arena_end:
.p2align 4
read_arena: .zero 1050656
read_arena_end:
.section .note.GNU-stack,"",%progbits
ASM
    (
        cd -- "$archives"
        "$bin/aarch64-linux-android26-clang" -static -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384 \
            -Wl,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64,--wrap=laxis_studio_launch_services \
            -x assembler "$work/owner.lxd" "$work/fixture.lxd" -x none "$root/standalone-proof/bionic-test-tls.S" \
            -Wl,--start-group liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a liblaxis_studio_seed_joint_run.a \
            liblaxis_android_data_activation.a liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a \
            liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a liblaxis_studio_seed_boxed_restart_abi_relocations.a \
            liblaxis_android_loader_frames.a -Wl,--end-group -lz -lm -o "$work/matches.lxc"
    )
    (cd -- "$work/project"; timeout 30 "$qemu" "$work/matches.lxc")
    echo 'PASS: stock workspace compares saved bytes and accepts empty and exact-cap reads; over-cap read refused'
    exit 0
fi

if [[ ${1:-} == --managed-console-verify ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --managed-console-verify LAXIS_BOOTSTRAP NDK_LLVM_BIN QEMU_AARCH64 STOCK_STUDIO_ARCHIVE_DIR" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); bin=$(realpath -- "$3")
    qemu=$(realpath -- "$4"); archives=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' \
            'control-global-name?' closed-phase closed-source-units independent-ir-program standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/tests/native-managed-console-verify-emitter.lxs"
    } > "$work/emit.lxs"
    "$bootstrap" call-task "$work/emit.lxs" emit-managed-console-verify-fixture \
        "$root/tests/native-managed-console-verify-fixture.lxs" > "$work/fixture.lxd"
    bash "$root/build-native-workspace-seed-assembly.sh" --managed-console-compact-compiler "$bootstrap" "$work/compiler.lxd"
    bash "$root/build-studio-source-reader-assembly.sh" --workspace-enumeration "$bootstrap" "$work/owner.lxd"
    bash "$root/build-native-workspace-seed-assembly.sh" --managed-console-owner-assembly "$bootstrap" "$work/project-owner.lxd"
    while IFS= read -r unit; do
        cat -- "$root/integrated/${unit%.lxc}.lxs"
        printf '\n'
    done < <(sed -nE 's/^\(load "([^"]+)"\)$/\1/p' "$root/integrated/load-compiler.lxs") > "$work/producer.lxs"
    cat -- "$root/integrated/artifact-writer.lxs" "$managed/arm64-studio-scalar-tree.lxs" \
        "$managed/arm64-aot-owned-catalog.lxs" "$root/tests/native-managed-console-verify-producer.lxs" >> "$work/producer.lxs"
    (
        cd -- "$archives"
        "$bin/aarch64-linux-android26-clang" -static -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384 \
            -Wl,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64,--wrap=laxis_studio_launch_services \
            -x assembler "$work/owner.lxd" "$work/compiler.lxd" "$work/fixture.lxd" "$work/project-owner.lxd" -x none "$root/standalone-proof/bionic-test-tls.S" \
            -Wl,--start-group liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a liblaxis_studio_seed_joint_run.a \
            liblaxis_android_data_activation.a liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a \
            liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a liblaxis_studio_seed_boxed_restart_abi_relocations.a \
            liblaxis_android_loader_frames.a -Wl,--end-group -lz -lm -o "$work/verify.lxc"
    )
    if readelf -l "$work/verify.lxc" | grep -q INTERP ||
       readelf -d "$work/verify.lxc" | grep -q NEEDED; then
        echo 'Managed verifier fixture must be statically linked' >&2
        exit 1
    fi
    image() {
        "$bootstrap" call-task "$work/producer.lxs" emit-managed-console-test-image "$1" |
            while IFS= read -r byte; do
                [[ -n "$byte" ]] || continue
                [[ "$byte" =~ ^[0-9]{1,3}$ ]] && (( 10#$byte < 256 )) || return 1
                printf -v octal '\\%03o' "$byte"
                printf '%b' "$octal"
            done
    }
    for case_name in exact stale tampered unsupported missing exact-lf mismatched-lf extra-lf; do
        mkdir -- "$work/$case_name"
    done
    printf '(+ 20 22)' > "$work/exact/unit.lxs"
    image '(+ 20 22)' > "$work/exact/unit.lxc"
    image '(+ 20 23)' > "$work/stale/unit.lxc"
    for case_name in stale tampered; do cp -- "$work/exact/unit.lxs" "$work/$case_name/unit.lxs"; done
    for case_name in tampered unsupported missing; do cp -- "$work/exact/unit.lxc" "$work/$case_name/unit.lxc"; done
    size=$(wc -c < "$work/tampered/unit.lxc")
    (( size > 1 ))
    old=$(od -An -tu1 -j "$((size - 1))" -N1 "$work/tampered/unit.lxc")
    printf -v flipped '\\%03o' "$((old ^ 1))"
    printf '%b' "$flipped" | dd of="$work/tampered/unit.lxc" bs=1 seek="$((size - 1))" conv=notrunc status=none
    printf '(* 6 7)' > "$work/unsupported/unit.lxs"
    printf '%s\n' '(+ 20 22)' > "$work/exact-lf/unit.lxs"
    image $'(+ 20 22)\n' > "$work/exact-lf/unit.lxc"
    cp -- "$work/exact-lf/unit.lxs" "$work/mismatched-lf/unit.lxs"
    cp -- "$work/exact/unit.lxc" "$work/mismatched-lf/unit.lxc"
    printf '(+ 20 22)\n\n' > "$work/extra-lf/unit.lxs"
    cp -- "$work/exact-lf/unit.lxc" "$work/extra-lf/unit.lxc"
    verify_case() { timeout 12 "$qemu" "$work/verify.lxc" "$work/$1" unit.lxc "$2"; }
    verify_case exact 0
    verify_case stale -65
    verify_case tampered -65
    verify_case unsupported -66
    verify_case missing -62
    printf '%s\n' 'Checking authenticated final-LF source'
    verify_case exact-lf 0
    verify_case mismatched-lf -65
    verify_case extra-lf -66
    printf '%s\n' 'PASS: compiled managed artifact verification (exact/stale/tampered/unsupported/missing)'
    for check in "exact 0" "stale -65" "tampered -65" "unsupported -66" "missing -62" "exact-lf 0" "mismatched-lf -65" "extra-lf -66"; do
        read -r case_name expected <<< "$check"
        timeout 12 "$qemu" "$work/verify.lxc" "$work/$case_name" unit.lxc "$expected" replay
    done
    printf '%s\n' 'PASS: owner runs exact compiler-emitted ARM64 code only after verification'
    mkdir -p -- "$work/roots/projects"
    for case_name in exact stale tampered unsupported missing exact-lf mismatched-lf extra-lf; do
        cp -R -- "$work/$case_name" "$work/roots/projects/"
    done
    ln -s exact "$work/roots/projects/linked"
    for check in "exact 0" "stale -65" "tampered -65" "unsupported -66" "missing -62" "exact-lf 0" "mismatched-lf -65" "extra-lf -66" "linked -63" ".. -61"; do
        read -r case_name expected <<< "$check"
        timeout 12 "$qemu" "$work/verify.lxc" "$work/roots" unit.lxc "$expected" project "$case_name"
    done
    printf '%s\n' 'PASS: project-rooted compiled Console loader and private compiler ownership'

    for kind in publish-exact publish-lf publish-refused publish-symlink; do
        mkdir -- "$work/roots/projects/$kind"
    done
    cp -- "$work/exact/unit.lxs" "$work/roots/projects/publish-exact/unit.lxs"
    cp -- "$work/exact-lf/unit.lxs" "$work/roots/projects/publish-lf/unit.lxs"
    cp -- "$work/unsupported/unit.lxs" "$work/roots/projects/publish-refused/unit.lxs"
    cp -- "$work/exact/unit.lxs" "$work/roots/projects/publish-symlink/unit.lxs"
    printf 'must not be overwritten' > "$work/symlink-target.lxd"
    ln -s "$work/symlink-target.lxd" "$work/roots/projects/publish-symlink/unit.lxc"
    for check in "publish-exact 0" "publish-lf 0" "publish-refused -66" "publish-symlink -63"; do
        read -r kind expected <<< "$check"
        timeout 12 "$qemu" "$work/verify.lxc" "$work/roots" unit.lxc "$expected" project "$kind" publish
    done
    cmp -- "$work/exact/unit.lxc" "$work/roots/projects/publish-exact/unit.lxc"
    cmp -- "$work/exact-lf/unit.lxc" "$work/roots/projects/publish-lf/unit.lxc"
    [[ ! -e "$work/roots/projects/publish-refused/unit.lxc" ]]
    [[ -L "$work/roots/projects/publish-symlink/unit.lxc" ]]
    [[ $(cat -- "$work/symlink-target.lxd") == 'must not be overwritten' ]]
    printf '%s\n' 'PASS: project-rooted compiler publication, byte identity, and rejected output confinement'

    exit 0
fi

if [[ ${1:-} == --managed-console-capture ]]; then
    (( $# == 5 )) || { echo "Usage: $0 --managed-console-capture LAXIS_BOOTSTRAP NDK_LLVM_BIN QEMU_AARCH64 STOCK_STUDIO_ARCHIVE_DIR" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); bin=$(realpath -- "$3")
    qemu=$(realpath -- "$4"); archives=$(realpath -- "$5")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    managed="$root/integrated/managed"
    {
        for unit in require bits lane 'control-name-member?' 'control-syntax-name?' \
            'control-global-name?' closed-phase closed-source-units independent-ir-program standalone-reader-backend; do
            cat -- "$managed/arm64-$unit.lxs"; printf '\n'
        done
        cat -- "$root/tests/native-managed-console-capture-emitter.lxs"
    } > "$work/emit.lxs"
    "$bootstrap" call-task "$work/emit.lxs" emit-managed-console-capture-fixture \
        "$root/tests/native-managed-console-capture-fixture.lxs" > "$work/fixture.lxd"
    bash "$root/build-studio-source-reader-assembly.sh" --workspace-enumeration "$bootstrap" "$work/owner.lxd"
    (
        cd -- "$archives"
        "$bin/aarch64-linux-android26-clang" -static -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384 \
            -Wl,--wrap=laxis_native_startup_pair,--wrap=laxis_native_cell_new,--wrap=laxis_native_box_i64,--wrap=laxis_studio_launch_services \
            -x assembler "$work/owner.lxd" "$work/fixture.lxd" -x none "$root/standalone-proof/bionic-test-tls.S" \
            -Wl,--start-group liblaxis_studio_seed.a liblaxis_studio_seed_boxed_restart_abi.a liblaxis_studio_seed_joint_run.a \
            liblaxis_android_data_activation.a liblaxis_android_linked_calls.a liblaxis_studio_seed_preferences.a \
            liblaxis_android_native_callables.a liblaxis_android_runtime_bindings.a liblaxis_studio_seed_boxed_restart_abi_relocations.a \
            liblaxis_android_loader_frames.a -Wl,--end-group -lz -lm -o "$work/capture.lxc"
    )
    if readelf -l "$work/capture.lxc" | grep -q INTERP ||
       readelf -d "$work/capture.lxc" | grep -q NEEDED; then
        echo 'Managed capture fixture must be statically linked' >&2
        exit 1
    fi
    a="$work/selected"; b="$work/sibling"
    mkdir -p -- "$a/nested" "$b"
    printf '(+ 20 22)' > "$a/nested/unit.lxs"
    printf '\000\377A\000' > "$a/nested/unit.lxc"
    printf '(+ 20 22)' > "$b/unit.lxs"
    ln -s "$a/nested" "$b/escape"
    ln -s "$a/nested/unit.lxc" "$b/linked.lxc"
    ln -s "$a/nested/unit.lxs" "$b/linked-source.lxs"
    cp -- "$a/nested/unit.lxs" "$b/linked.lxs"
    cp -- "$a/nested/unit.lxc" "$b/linked-source.lxc"
    cp -- "$a/nested/unit.lxs" "$b/fifo.lxs"
    mkfifo -- "$b/fifo.lxc"
    cp -- "$a/nested/unit.lxs" "$b/large.lxs"
    truncate -s 16385 -- "$b/large.lxc"
    truncate -s 65537 -- "$b/large-source.lxs"
    cp -- "$a/nested/unit.lxc" "$b/large-source.lxc"
    capture_case() { timeout 12 "$qemu" "$work/capture.lxc" "$@"; }
    capture_case "$a" nested/unit.lxc 0
    capture_case "$b" unit.lxc -62
    capture_case "$b" escape/unit.lxc -63
    capture_case "$b" linked.lxc -63
    capture_case "$b" linked-source.lxc -63
    capture_case "$b" fifo.lxc -63
    capture_case "$b" large.lxc -64
    capture_case "$b" large-source.lxc -64
    capture_case "$b" ../selected/nested/unit.lxc -61
    capture_case "$a" "$a/nested/unit.lxc" -61
    capture_case "$a" nested/unit.lxs -61
    mkdir -p -- "$work/workspace/projects/alpha" "$work/workspace/projects/beta"
    cp -- "$a/nested/unit.lxc" "$a/nested/unit.lxs" "$work/workspace/projects/alpha/"
    ln -s alpha "$work/workspace/projects/linked"
    mkdir -- "$work/nonworkspace"
    ln -s "$work/workspace/projects" "$work/nonworkspace/projects"
    capture_case "$work/workspace" unit.lxc 0 alpha
    capture_case "$work/workspace" unit.lxc -62 beta
    capture_case "$work/workspace" unit.lxc -63 linked
    capture_case "$work/workspace" unit.lxc -61 ..
    capture_case "$work/workspace" unit.lxc -61 'alpha/../beta'
    capture_case "$work/workspace" unit.lxc -62 missing
    capture_case "$work/nonworkspace" unit.lxc -63 alpha
    printf '%s\n' 'PASS: rooted managed pair capture, raw bytes, sibling isolation, symlinks, and bounds'
    exit 0
fi

if [[ ${1:-} == --managed-console-load-binding ]]; then
    (( $# == 2 )) || { echo "Usage: $0 --managed-console-load-binding LAXIS_BOOTSTRAP" >&2; exit 2; }
    bootstrap=$(realpath -- "$2")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../interpreter/laxis-interpreter.lxs" \
        "$root/tests/native-managed-console-load-binding-unit.lxs" > "$work/frontend.lxs"
    "$bootstrap" call-task "$work/frontend.lxs" managed-load-binding-probe
    "$bootstrap" call-task "$work/frontend.lxs" managed-tagged-load-binding-probe
    "$bootstrap" call-task "$work/frontend.lxs" managed-named-load-binding-probe
    exit 0
fi

if [[ ${1:-} == --console-checkpoint-form ]]; then
    (( $# == 2 )) || { echo "Usage: $0 --console-checkpoint-form LAXIS_BOOTSTRAP" >&2; exit 2; }
    bootstrap=$(realpath -- "$2")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../interpreter/laxis-interpreter.lxs" \
        "$root/tests/native-console-checkpoint-form-unit.lxs" > "$work/frontend.lxs"
    "$bootstrap" call-task "$work/frontend.lxs" checkpoint-frontend-probe
    "$bootstrap" call-task "$work/frontend.lxs" checkpoint-branch-root-scope-probe
    exit 0
fi

if [[ ${1:-} == --production-debug-breakpoint-restart || ${1:-} == --production-debug-breakpoint-cold-start ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-debug-breakpoint-restart|--production-debug-breakpoint-cold-start QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    qemu=$(realpath -- "$2"); cli=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir -p "$work/ws/src" "$work/ws/nested"
    source=$'(defn marked (arg)\n  (+ arg 1))\n(marked 41)\n'
    changed=$'(defn marked (arg)\n  (+ arg 2))\n(marked 41)\n'
    printf '%s' "$source" > "$work/ws/src/main.lxs"
    printf '%s' "$source" > "$work/ws/nested/main.lxs"
    req() { timeout 90 "$qemu" "$cli" studio-request "$work/ws" "$@"; }
    req open src/main.lxs "$source" debug-source-breakpoint $'2\nsrc/main.lxs' "$source" \
        debug-start '' "$source" debug-continue '' "$source" debug-stop '' "$source" > "$work/place.lxd"
    sed -n '2p' "$work/place.lxd" | grep -Fq '"2:B"'
    sed -n '4p' "$work/place.lxd" | grep -Fq 'Paused at source breakpoint.'
    test -s "$work/ws/ide/debug-breakpoints.lxd"
    if grep -Fq 'Could not save breakpoint' "$work/place.lxd"; then exit 1; fi
    if [[ $1 == --production-debug-breakpoint-cold-start ]]; then
        # A zero-event request returns the owner's initial response, not a second init.
        req > "$work/boot.lxd"
        [[ $(wc -l < "$work/boot.lxd") == 1 ]]
        grep -Fq '(+ arg 1)' "$work/boot.lxd" ||
            { echo 'Cold start did not hydrate saved source' >&2; exit 1; }
        grep -Fq '"2:B"' "$work/boot.lxd" ||
            { echo 'Cold start did not restore saved breakpoint marker' >&2; exit 1; }
        echo 'PASS: fresh owner renders saved source and marker before any editor request'
        exit 0
    fi
    req open src/main.lxs "$source" debug-start '' "$source" debug-continue '' "$source" > "$work/reload.lxd"
    sed -n '3p' "$work/reload.lxd" | grep -Fq 'Paused at source breakpoint.'
    echo 'PASS: fresh stock owner restores function-body marker and pauses'
    sed -n '1p' "$work/reload.lxd" | grep -Fq '"2:B"'
    echo 'PASS: fresh Editor already shows marker at Open'
    req adaptive-editor '' "$source" debug-start '' "$source" debug-continue '' "$source" > "$work/initial.lxd"
    sed -n '1p' "$work/initial.lxd" | grep -Fq '"2:B"'
    sed -n '3p' "$work/initial.lxd" | grep -Fq 'Paused at source breakpoint.'
    echo 'PASS: a new Studio session shows the default editor marker before Start'
    req open nested/main.lxs "$source" debug-start '' "$source" debug-continue '' "$source" > "$work/other.lxd"
    sed -n '3p' "$work/other.lxd" | grep -Fq '=> 42'
    if grep -Fq 'Paused at source breakpoint.' "$work/other.lxd"; then exit 1; fi
    printf '%s' "$changed" > "$work/ws/src/main.lxs"
    req open src/main.lxs "$changed" debug-start '' "$changed" debug-continue '' "$changed" > "$work/stale.lxd"
    sed -n '3p' "$work/stale.lxd" | grep -Fq '=> 43'
    if grep -Fq 'Paused at source breakpoint.' "$work/stale.lxd"; then exit 1; fi
    echo 'PASS: changed source and identical source under another path do not inherit marker'
    printf '%s' "$source" > "$work/ws/src/main.lxs"
    req open src/main.lxs "$source" debug-source-breakpoint $'2\nsrc/main.lxs' "$source" > "$work/remove.lxd"
    if sed -n '2p' "$work/remove.lxd" | grep -Fq '"2:B"'; then exit 1; fi
    req open src/main.lxs "$source" debug-start '' "$source" debug-continue '' "$source" > "$work/removed.lxd"
    sed -n '3p' "$work/removed.lxd" | grep -Fq '=> 42'
    if grep -Fq 'Paused at source breakpoint.' "$work/removed.lxd"; then exit 1; fi
    echo 'PASS: removing a saved marker before Start survives another restart'
    printf '%s' '(unrecognized metadata)' > "$work/ws/ide/debug-breakpoints.lxd"
    cp "$work/ws/ide/debug-breakpoints.lxd" "$work/malformed.lxd"
    req open src/main.lxs "$source" debug-source-breakpoint $'2\nsrc/main.lxs' "$source" \
        debug-start '' "$source" debug-continue '' "$source" > "$work/refused.lxd"
    sed -n '2p' "$work/refused.lxd" | grep -Fq 'Could not save breakpoint. No change applied.'
    if sed -n '2p' "$work/refused.lxd" | grep -Fq '"2:B"'; then exit 1; fi
    sed -n '4p' "$work/refused.lxd" | grep -Fq '=> 42'
    cmp "$work/malformed.lxd" "$work/ws/ide/debug-breakpoints.lxd"
    echo 'PASS: malformed metadata stays untouched and does not create a live mark'
    exit 0
fi

if [[ ${1:-} == --production-debug-source-breakpoints ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-debug-source-breakpoints QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    qemu=$(realpath -- "$2"); cli=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    source=$'; é\r\n(def n 41)\n\n(+ n 1)'
    timeout 90 "$qemu" "$cli" studio-request "$work" \
        adaptive-editor '' "$source" debug-source-breakpoint $'4\nsrc/main.lxs' "$source" \
        debug-source-breakpoint $'3\nsrc/main.lxs' "$source" \
        debug-start '' "$source" debug-continue '' "$source" \
        debug-source-breakpoint $'4\nsrc/main.lxs' "$source ; edited" \
        debug-source-breakpoint $'4\nsrc/main.lxs' "$source" debug-continue '' "$source" \
        adaptive-editor '' "$source" \
        debug-start '' "$source" debug-continue '' "$source" > "$work/replies.lxd"
    [[ $(wc -l < "$work/replies.lxd") == 11 ]]
    sed -n '2p' "$work/replies.lxd" | grep -Fq '"4:B"'
    sed -n '3p' "$work/replies.lxd" | grep -Fq 'No original function-body or top-level expression starts on this line.'
    sed -n '5p' "$work/replies.lxd" | grep -Fq 'Paused before form #2'
    sed -n '6p' "$work/replies.lxd" | grep -Fq 'Source changed. Return to the pinned source or restart Debug.'
    sed -n '8p' "$work/replies.lxd" | grep -Fq '=> 42'
    if sed -n '9p' "$work/replies.lxd" | grep -Fq '"4:B"'; then exit 1; fi
    if sed -n '11p' "$work/replies.lxd" | grep -Fq 'Paused before form #2'; then exit 1; fi
    sed -n '11p' "$work/replies.lxd" | grep -Fq '=> 42'
    mkdir -- "$work/already-paused"
    timeout 90 "$qemu" "$cli" studio-request "$work/already-paused" \
        debug-start '' "$source" debug-break '2' "$source" debug-continue '' "$source" \
        debug-source-breakpoint $'4\nsrc/main.lxs' "$source" debug-break '2' "$source" \
        debug-continue '' "$source" adaptive-editor '' "$source" > "$work/already-paused/replies.lxd"
    sed -n '3p' "$work/already-paused/replies.lxd" | grep -Fq 'Paused before form #2'
    sed -n '6p' "$work/already-paused/replies.lxd" | grep -Fq '=> 42'
    sed -n '7p' "$work/already-paused/replies.lxd" | grep -Fq '"4:B"'
    # When two forms start on the same line, the marker belongs to the first.
    mkdir -- "$work/same-line"
    same_line=$'(def left 0)\n(def right 0)\n(do (set left (+ left 1)) 17) (do (set right (+ right 1)) 29)\n(+ (* left 10) right)'
    timeout 90 "$qemu" "$cli" studio-request "$work/same-line" \
        debug-source-breakpoint $'3\nsrc/main.lxs' "$same_line" \
        debug-start '' "$same_line" debug-continue '' "$same_line" \
        debug-watch left "$same_line" debug-watch right "$same_line" \
        debug-continue '' "$same_line" > "$work/same-line/replies.lxd"
    [[ $(wc -l < "$work/same-line/replies.lxd") == 6 ]]
    sed -n '3p' "$work/same-line/replies.lxd" | grep -Fq 'Paused before form #3'
    sed -n '5p' "$work/same-line/replies.lxd" | grep -Fq 'left = 0'
    sed -n '5p' "$work/same-line/replies.lxd" | grep -Fq 'right = 0'
    sed -n '6p' "$work/same-line/replies.lxd" | grep -Fq '=> 11'
    sed -n '6p' "$work/same-line/replies.lxd" | grep -Fq 'left = 1'
    sed -n '6p' "$work/same-line/replies.lxd" | grep -Fq 'right = 1'
    echo 'PASS: stock Editor places an exact top-level breakpoint before Start and adds/removes while paused'
    mkdir -- "$work/if-top"
    if_top='(def conditions 0)
(def calls 0)
(defn child (amount)
  (set calls (+ calls 1))
  (+ amount 1))
(if (do (set conditions (+ conditions 1)) true) (child 41) (child 90))'
    timeout 90 "$qemu" "$cli" studio-request "$work/if-top" \
        adaptive-editor '' "$if_top" debug-source-breakpoint $'4\nsrc/main.lxs' "$if_top" \
        debug-start '' "$if_top" debug-continue '' "$if_top" debug-watch amount "$if_top" \
        debug-continue '' "$if_top" debug-watch conditions "$if_top" debug-watch calls "$if_top" \
        > "$work/if-top/replies.lxd"
    sed -n '2p' "$work/if-top/replies.lxd" | grep -Fq '"4:B"'
    sed -n '5p' "$work/if-top/replies.lxd" | grep -Fq 'amount = 41'
    sed -n '6p' "$work/if-top/replies.lxd" | grep -Fq '=> 42'
    sed -n '8p' "$work/if-top/replies.lxd" | grep -Fq 'conditions = 1'
    sed -n '8p' "$work/if-top/replies.lxd" | grep -Fq 'calls = 1'
    echo 'PASS: a stock top-level if honors only its selected branch breakpoint and resumes once'
    mkdir -- "$work/cond-top"
    cond_top='(def conditions 0)
(def calls 0)
(defn child (amount)
  (set calls (+ calls 1))
  (+ amount 1))
(cond
  ((do (set conditions (+ conditions 1)) false) (child 90))
  ((do (set conditions (+ conditions 1)) true) (child 41))
  (else (child 70)))'
    timeout 90 "$qemu" "$cli" studio-request "$work/cond-top" \
        adaptive-editor '' "$cond_top" debug-source-breakpoint $'4\nsrc/main.lxs' "$cond_top" \
        debug-start '' "$cond_top" debug-continue '' "$cond_top" debug-watch amount "$cond_top" \
        debug-continue '' "$cond_top" debug-watch conditions "$cond_top" debug-watch calls "$cond_top" \
        > "$work/cond-top/replies.lxd"
    sed -n '2p' "$work/cond-top/replies.lxd" | grep -Fq '"4:B"'
    sed -n '5p' "$work/cond-top/replies.lxd" | grep -Fq 'amount = 41'
    sed -n '6p' "$work/cond-top/replies.lxd" | grep -Fq '=> 42'
    sed -n '8p' "$work/cond-top/replies.lxd" | grep -Fq 'conditions = 2'
    sed -n '8p' "$work/cond-top/replies.lxd" | grep -Fq 'calls = 1'
    echo 'PASS: a stock top-level cond reaches the selected clause breakpoint without replay'
    mkdir -- "$work/let-top"
    let_top='(def outer 40)
(def inits 0)
(def calls 0)
(defn child (amount)
  (set calls (+ calls 1))
  (+ amount 1))
(let ((outer (do (set inits (+ inits 1)) 99))
      (answer (child outer)))
  (+ answer 1))'
    timeout 90 "$qemu" "$cli" studio-request "$work/let-top" \
        adaptive-editor '' "$let_top" debug-source-breakpoint $'5\nsrc/main.lxs' "$let_top" \
        debug-start '' "$let_top" debug-continue '' "$let_top" debug-watch amount "$let_top" \
        debug-continue '' "$let_top" debug-watch inits "$let_top" debug-watch calls "$let_top" \
        > "$work/let-top/replies.lxd"
    sed -n '2p' "$work/let-top/replies.lxd" | grep -Fq '"5:B"'
    sed -n '5p' "$work/let-top/replies.lxd" | grep -Fq 'amount = 40'
    sed -n '6p' "$work/let-top/replies.lxd" | grep -Fq '=> 42'
    sed -n '8p' "$work/let-top/replies.lxd" | grep -Fq 'inits = 1'
    sed -n '8p' "$work/let-top/replies.lxd" | grep -Fq 'calls = 1'
    echo 'PASS: stock Debug pauses inside a let initializer, preserving parallel scope and effects'
    mkdir -- "$work/if-predicate"
    if_predicate='(def inits 0)
(def called 0)
(defn predicate (arg)
  (set called (+ called 1))
  (= arg 7))
(if (predicate (do (set inits (+ inits 1)) 7))
  42
  (do (set called 99) 17))'
    timeout 90 "$qemu" "$cli" studio-request "$work/if-predicate" \
        adaptive-editor '' "$if_predicate" debug-source-breakpoint $'4\nsrc/main.lxs' "$if_predicate" \
        debug-start '' "$if_predicate" debug-continue '' "$if_predicate" debug-watch arg "$if_predicate" \
        debug-continue '' "$if_predicate" debug-watch inits "$if_predicate" debug-watch called "$if_predicate" \
        > "$work/if-predicate/replies.lxd"
    sed -n '2p' "$work/if-predicate/replies.lxd" | grep -Fq '"4:B"'
    sed -n '5p' "$work/if-predicate/replies.lxd" | grep -Fq 'arg = 7'
    sed -n '6p' "$work/if-predicate/replies.lxd" | grep -Fq '=> 42'
    sed -n '8p' "$work/if-predicate/replies.lxd" | grep -Fq 'inits = 1'
    sed -n '8p' "$work/if-predicate/replies.lxd" | grep -Fq 'called = 1'
    echo 'PASS: stock Debug pauses in an if predicate before running either arm'
    mkdir -- "$work/cond-predicate"
    cond_predicate='(def inits 0)
(def called 0)
(defn predicate (arg)
  (set called (+ called 1))
  (= arg 9))
(cond
  ((do (set inits (+ inits 1)) false) 17)
  ((predicate 7) (do (set called 99) 18))
  (else 42))'
    timeout 90 "$qemu" "$cli" studio-request "$work/cond-predicate" \
        adaptive-editor '' "$cond_predicate" debug-source-breakpoint $'4\nsrc/main.lxs' "$cond_predicate" \
        debug-start '' "$cond_predicate" debug-continue '' "$cond_predicate" debug-watch arg "$cond_predicate" \
        debug-continue '' "$cond_predicate" debug-watch inits "$cond_predicate" debug-watch called "$cond_predicate" \
        > "$work/cond-predicate/replies.lxd"
    sed -n '2p' "$work/cond-predicate/replies.lxd" | grep -Fq '"4:B"'
    sed -n '5p' "$work/cond-predicate/replies.lxd" | grep -Fq 'arg = 7'
    sed -n '6p' "$work/cond-predicate/replies.lxd" | grep -Fq '=> 42'
    sed -n '8p' "$work/cond-predicate/replies.lxd" | grep -Fq 'inits = 1'
    sed -n '8p' "$work/cond-predicate/replies.lxd" | grep -Fq 'called = 1'
    echo 'PASS: stock Debug pauses in a nonfinal cond predicate and continues once'
    mkdir -- "$work/do-later"
    do_later='(def inits 0)
(def called 0)
(defn marked (arg)
  (set called (+ called 1))
  (+ arg 1))
(do (set inits (+ inits 1)) (marked 41))'
    timeout 90 "$qemu" "$cli" studio-request "$work/do-later" \
        adaptive-editor '' "$do_later" debug-source-breakpoint $'4\nsrc/main.lxs' "$do_later" \
        debug-start '' "$do_later" debug-continue '' "$do_later" debug-watch arg "$do_later" \
        debug-continue '' "$do_later" debug-watch inits "$do_later" debug-watch called "$do_later" \
        > "$work/do-later/replies.lxd"
    sed -n '2p' "$work/do-later/replies.lxd" | grep -Fq '"4:B"'
    sed -n '5p' "$work/do-later/replies.lxd" | grep -Fq 'arg = 41'
    sed -n '6p' "$work/do-later/replies.lxd" | grep -Fq '=> 42'
    sed -n '8p' "$work/do-later/replies.lxd" | grep -Fq 'inits = 1'
    sed -n '8p' "$work/do-later/replies.lxd" | grep -Fq 'called = 1'
    echo 'PASS: stock Debug pauses in a later do form without repeating the prefix'
    mkdir -- "$work/root-operands"
    root_operands='(def inits 0)
(def called 0)
(defn marked (arg)
  (set called (+ called 1))
  arg)
(+ (do (set inits (+ inits 1)) 1) (marked 41))'
    timeout 90 "$qemu" "$cli" studio-request "$work/root-operands" \
        adaptive-editor '' "$root_operands" debug-source-breakpoint $'4\nsrc/main.lxs' "$root_operands" \
        debug-start '' "$root_operands" debug-continue '' "$root_operands" debug-watch arg "$root_operands" \
        debug-continue '' "$root_operands" debug-watch inits "$root_operands" debug-watch called "$root_operands" \
        > "$work/root-operands/replies.lxd"
    sed -n '2p' "$work/root-operands/replies.lxd" | grep -Fq '"4:B"'
    sed -n '5p' "$work/root-operands/replies.lxd" | grep -Fq 'arg = 41'
    sed -n '6p' "$work/root-operands/replies.lxd" | grep -Fq '=> 42'
    sed -n '8p' "$work/root-operands/replies.lxd" | grep -Fq 'inits = 1'
    sed -n '8p' "$work/root-operands/replies.lxd" | grep -Fq 'called = 1'
    echo 'PASS: stock Debug resumes a top-level operand without repeating earlier operands'
    for assignment in def set; do
        dir="$work/assignment-$assignment"
        mkdir -- "$dir"
        source='(def calls 0)
(def result 0)
(defn marked (arg)
  (set calls (+ calls 1))
  arg)'
        source+=$'\n'"($assignment result (marked 42))"$'\nresult'
        timeout 90 "$qemu" "$cli" studio-request "$dir" \
            adaptive-editor '' "$source" debug-source-breakpoint $'4\nsrc/main.lxs' "$source" \
            debug-start '' "$source" debug-continue '' "$source" debug-watch arg "$source" \
            debug-continue '' "$source" debug-watch result "$source" debug-watch calls "$source" \
            > "$dir/replies.lxd"
        sed -n '2p' "$dir/replies.lxd" | grep -Fq '"4:B"'
        sed -n '5p' "$dir/replies.lxd" | grep -Fq 'arg = 42'
        sed -n '6p' "$dir/replies.lxd" | grep -Fq '=> 42'
        sed -n '8p' "$dir/replies.lxd" | grep -Fq 'result = 42'
        sed -n '8p' "$dir/replies.lxd" | grep -Fq 'calls = 1'
        echo "PASS: stock Debug resumes a plain $assignment RHS and mutates once"
    done
    for primitive in map filter reduce; do
        dir="$work/callback-$primitive"
        mkdir -- "$dir"
        case "$primitive" in
            map)
                tail_source='(defn marked (arg)
  (set called (+ called 1))
  arg)
(map marked (quote (41 42)))'
                expected='=> (41 42)' ;;
            filter)
                tail_source='(defn marked (arg)
  (set called (+ called 1))
  (> arg 41))
(filter marked (quote (41 42)))'
                expected='=> (42)' ;;
            reduce)
                tail_source='(defn marked (acc arg)
  (set called (+ called 1))
  (+ acc arg))
(reduce marked (quote (41 42)) 0)'
                expected='=> 83' ;;
        esac
        source=$'(def called 0)\n'"$tail_source"
        timeout 90 "$qemu" "$cli" studio-request "$dir" \
            adaptive-editor '' "$source" debug-source-breakpoint $'3\nsrc/main.lxs' "$source" \
            debug-start '' "$source" debug-continue '' "$source" debug-watch arg "$source" \
            debug-continue '' "$source" debug-watch arg "$source" \
            debug-continue '' "$source" debug-watch called "$source" > "$dir/replies.lxd"
        sed -n '2p' "$dir/replies.lxd" | grep -Fq '"3:B"'
        sed -n '5p' "$dir/replies.lxd" | grep -Fq 'arg = 41'
        # Continue keeps the existing watch; the next watch action toggles it off.
        sed -n '6p' "$dir/replies.lxd" | grep -Fq 'arg = 42'
        if sed -n '7p' "$dir/replies.lxd" | grep -Fq 'arg = 42'; then exit 1; fi
        sed -n '8p' "$dir/replies.lxd" | grep -Fq "$expected"
        sed -n '9p' "$dir/replies.lxd" | grep -Fq 'called = 2'
        echo "PASS: stock Debug steps both $primitive callbacks once"
    done
    for mode in protected handler raised-after-pause; do
        dir="$work/try-$mode"
        mkdir -- "$dir"
        body=arg
        case "$mode" in
            protected)
                tail_source='(try (marked 41) (finally (set cleaned (+ cleaned 1))))'
                watched=41; expected=41 ;;
            handler)
                tail_source='(try (error "raise") (catch condition failure (marked 42)) (finally (set cleaned (+ cleaned 1))))'
                watched=42; expected=42 ;;
            raised-after-pause)
                body='(error "inside")'
                tail_source='(try (marked 43) (catch condition failure 44) (finally (set cleaned (+ cleaned 1))))'
                watched=43; expected=44 ;;
        esac
        source=$'(def called 0)\n(def cleaned 0)\n(defn marked (arg)\n  (set called (+ called 1))\n  '"$body"$')\n'"$tail_source"
        timeout 90 "$qemu" "$cli" studio-request "$dir" \
            adaptive-editor '' "$source" debug-source-breakpoint $'4\nsrc/main.lxs' "$source" \
            debug-start '' "$source" debug-continue '' "$source" debug-watch arg "$source" \
            debug-watch cleaned "$source" debug-continue '' "$source" debug-watch called "$source" > "$dir/replies.lxd"
        sed -n '2p' "$dir/replies.lxd" | grep -Fq '"4:B"'
        sed -n '5p' "$dir/replies.lxd" | grep -Fq "arg = $watched"
        # The child watch must not fall through to Studio's root globals.
        sed -n '6p' "$dir/replies.lxd" | grep -Fq 'cleaned = Unavailable in this frame'
        sed -n '7p' "$dir/replies.lxd" | grep -Fq "=> $expected"
        sed -n '7p' "$dir/replies.lxd" | grep -Fq 'cleaned = 1'
        sed -n '8p' "$dir/replies.lxd" | grep -Fq 'called = 1'
        echo "PASS: stock Debug resumes protected condition path $mode once"
    done
    exit 0
fi

if [[ ${1:-} == --production-debug-secondary-file-breakpoint ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-debug-secondary-file-breakpoint QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    qemu=$(realpath -- "$2"); cli=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir -p -- "$work/src"
    source=$'; helper\r\n(def n 41)\n\n(+ n 1)'
    printf '%s' "$source" > "$work/src/helper.lxs"
    # Identical saved text in another file must not inherit the marker.
    printf '%s' "$source" > "$work/src/main.lxs"
    timeout 90 "$qemu" "$cli" studio-request "$work" \
        open src/helper.lxs '' debug-source-breakpoint $'4\nsrc/helper.lxs' "$source" \
        open src/main.lxs "$source" open src/helper.lxs "$source" \
        debug-start '' "$source" debug-continue '' "$source" debug-continue '' "$source" > "$work/replies.lxd"
    [[ $(wc -l < "$work/replies.lxd") == 7 ]]
    sed -n '2p' "$work/replies.lxd" | grep -Fq '"4:B"'
    if sed -n '3p' "$work/replies.lxd" | grep -Fq '"4:B"'; then exit 1; fi
    sed -n '4p' "$work/replies.lxd" | grep -Fq '"4:B"'
    sed -n '6p' "$work/replies.lxd" | grep -Fq 'Paused before form #2'
    if sed -n '6p' "$work/replies.lxd" | grep -Fq '=> 42'; then exit 1; fi
    sed -n '7p' "$work/replies.lxd" | grep -Fq '=> 42'
    echo 'PASS: top-level breakpoints belong to the exact active file, even with identical saved text'
    exit 0
fi

if [[ ${1:-} == --production-debug-body-breakpoints || ${1:-} == --production-debug-body-preplacement ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-debug-body-breakpoints QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    qemu=$(realpath -- "$2"); cli=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    source='(def effect 0)
(defn child (number) :i64
  (set effect (+ effect 1))
  (+ number 1))
(defn outer () :i64
  (+ (child 19) (child 21)))'
    before=(); after=()
    if [[ $1 == --production-debug-body-preplacement ]]; then
        before=(debug-source-breakpoint $'3\nsrc/main.lxs' "$source")
    else
        after=(debug-source-breakpoint $'3\nsrc/main.lxs' "$source")
    fi
    timeout 90 "$qemu" "$cli" studio-request "$work" "${before[@]}" debug-start '' "$source" \
        debug-step '' "$source" debug-step '' "$source" debug-step '' "$source" \
        debug-enter-call '(outer ())' "$source" "${after[@]}" \
        debug-step '' "$source" debug-watch number "$source" debug-watch effect "$source" \
        debug-continue '' "$source" debug-source-breakpoint $'3\nsrc/main.lxs' "$source" \
        debug-continue '' "$source" > "$work/replies.lxd"
    [[ $(wc -l < "$work/replies.lxd") == 12 ]]
    sed -n '7p' "$work/replies.lxd" | grep -Fq 'Paused at source breakpoint.'
    sed -n '8p' "$work/replies.lxd" | grep -Fq 'number = 19'
    sed -n '9p' "$work/replies.lxd" | grep -Fq 'effect = Unavailable in this frame'
    sed -n '10p' "$work/replies.lxd" | grep -Fq 'number = 21'
    sed -n '10p' "$work/replies.lxd" | grep -Fq 'effect = Unavailable in this frame'
    sed -n '12p' "$work/replies.lxd" | grep -Fq 'Direct call => 42'
    sed -n '12p' "$work/replies.lxd" | grep -Fq 'effect = 2'
    if [[ $1 == --production-debug-body-preplacement ]]; then
        mkdir -- "$work/step-over-operand"
        operand_source='(def operand-count 0)
(def body-count 0)
(defn child (value) :i64
  (set body-count (+ body-count 1))
  (+ (* body-count 100) (+ (* operand-count 10) value)))
(defn outer () :i64
  (child (do (set operand-count (+ operand-count 1)) operand-count)))'
        timeout 90 "$qemu" "$cli" studio-request "$work/step-over-operand" \
            debug-source-breakpoint $'4\nsrc/main.lxs' "$operand_source" \
            debug-start '' "$operand_source" \
            debug-step '' "$operand_source" debug-step '' "$operand_source" \
            debug-step '' "$operand_source" debug-step '' "$operand_source" \
            debug-enter-call '(outer ())' "$operand_source" \
            debug-step '' "$operand_source" debug-watch value "$operand_source" \
            debug-continue '' "$operand_source" > "$work/step-over-operand/replies.lxd"
        [[ $(wc -l < "$work/step-over-operand/replies.lxd") == 10 ]]
        sed -n '8p' "$work/step-over-operand/replies.lxd" | grep -Fq 'Paused at source breakpoint.'
        sed -n '9p' "$work/step-over-operand/replies.lxd" | grep -Fq 'value = 1'
        # Hundreds count body effects, tens count operand effects, units are the passed argument.
        sed -n '10p' "$work/step-over-operand/replies.lxd" | grep -Fq 'Direct call → 111'
    fi
    echo "PASS: $1 stops inside a direct call without replay"
    exit 0
fi

if [[ ${1:-} == --production-project-apk-handoff ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-project-apk-handoff QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    python3 - "$(realpath -- "$2")" "$(realpath -- "$3")" <<'PYTHON'
import json
from pathlib import Path
import subprocess
import sys
import tempfile

qemu, cli = sys.argv[1:]
source = "(defn dispatch (event argument state) state)\n"
with tempfile.TemporaryDirectory() as work:
    for name in ("demo", "ready"):
        root = Path(work, "projects", name)
        (root / "src").mkdir(parents=True)
        (root / f"{name}.lxp").write_text(
            f'(project (name "{name}") (version "1.0.0") (entry "src/main.lxs")'
            ' (sources ("src/main.lxs")) (dependencies nil) (modules nil)'
            ' (profiles ((Debug mixed) (Release interpreted))) (exports nil) (tests nil))\n')
        (root / "src" / "main.lxs").write_text(source)
    Path(work, "projects", "ready", "app.lxd").write_text(
        '(lxd (kind app) (name "ready") (payload (standalone-app'
        ' (id "org.example.ready") (name "Ready") (version "1.0") (version-code 1))))\n')
    events = ("switch-project", "demo", "",
              "file-command", "project-apk", source, "panel", "Build", source,
              "switch-project", "ready", source,
              "file-command", "project-apk", source, "panel", "Build", source)
    replies = [json.loads(row) for row in subprocess.check_output(
        [qemu, cli, "studio-request", work, *events], text=True, timeout=90).splitlines()]
    assert len(replies) == 6 and all(row[0] and row[1][0] for row in replies), replies
    assert replies[1][1][2] == [], replies[1][1][2]
    assert "This project has no app.lxd." in str(replies[2][1][1])
    handoff = replies[4][1][2]
    assert handoff[:2] == ["save-native-build-inputs", "ready-native-apk-inputs.json"], handoff
    tag, version, plan, rows = handoff[2]
    assert (tag, version, plan[1]) == ("LAXIS-STANDALONE-INPUTS", 1, "org.example.ready")
    assert rows == [["projects/ready/src/main.lxs", source]], rows
    assert "No APK has been built." in str(replies[5][1][1])
    for name in ("demo", "ready"):
        assert Path(work, "projects", name, "src", "main.lxs").read_text() == source
print("PASS: native Project APK menu shows the diagnostic or returns exact verified build inputs")
PYTHON
    exit 0
fi

if [[ ${1:-} == --verify-live-source-snapshot ]]; then
    (( $# == 2 )) || { echo "Usage: $0 --verify-live-source-snapshot LAXIS_BOOTSTRAP" >&2; exit 2; }
    bootstrap=$(realpath -- "$2")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    {
        sed -n '/^(defn member? /p; /^(def ide-live-entry /p; /^(def ide-live-modules /p; /^(defn ide-live-module? /,/^(defn ide-live-candidate /{ /^(defn ide-live-candidate /!p; }' "$studio"
        cat "$root/android-runtime/studio_live_source_inputs.lxs" \
            "$root/tests/studio-live-source-inputs-unit.lxs"
    } > "$work/verify.lxs"
    "$bootstrap" call-task "$work/verify.lxs" verify-ide-live-source-snapshot ""
    exit 0
fi

if [[ ${1:-} == --production-live-reload-refusal ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-live-reload-refusal QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    qemu=$(realpath -- "$2"); cli=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    mkdir -p "$work/present/ide" "$work/missing"
    printf '(defn candidate-marker () 19)\n' > "$work/candidate.lxs"
    printf '(defn active-marker () 23)\n' > "$work/active.lxs"
    printf '(defn previous-marker () 41)\n' > "$work/previous.lxs"
    cp "$work/candidate.lxs" "$work/present/ide/studio-live.lxs"
    cp "$work/active.lxs" "$work/present/ide/studio-active-v239.lxs"
    cp "$work/previous.lxs" "$work/present/ide/studio-previous-v239.lxs"
    timeout 90 "$qemu" "$cli" studio-request "$work/present" \
        ide-live-apply '' '' file-command ide-live-rollback '' > "$work/present.lxd"
    [[ $(wc -l < "$work/present.lxd") == 2 ]]
    message='Live Reload requires a verified native Studio image. The running image was not changed.'
    sed -n '1p' "$work/present.lxd" | grep -Fq "$message"
    sed -n '2p' "$work/present.lxd" | grep -Fq "$message"
    cmp "$work/candidate.lxs" "$work/present/ide/studio-live.lxs"
    cmp "$work/active.lxs" "$work/present/ide/studio-active-v239.lxs"
    cmp "$work/previous.lxs" "$work/present/ide/studio-previous-v239.lxs"
    timeout 90 "$qemu" "$cli" studio-request "$work/missing" \
        file-command ide-live-apply '' ide-live-rollback '' '' > "$work/missing.lxd"
    [[ $(wc -l < "$work/missing.lxd") == 2 ]]
    message='No saved IDE source or previous version exists.'
    sed -n '1p' "$work/missing.lxd" | grep -Fq "$message"
    sed -n '2p' "$work/missing.lxd" | grep -Fq "$message"
    test ! -e "$work/missing/ide/studio-active-v239.lxs"
    test ! -e "$work/missing/ide/studio-previous-v239.lxs"
    printf '%s\n' '(' > "$work/present/ide/live-modules.lisp"
    cp "$work/present/ide/live-modules.lisp" "$work/malformed.lxd"
    timeout 90 "$qemu" "$cli" studio-request "$work/present" ide-live-apply '' '' \
        ide-live-rollback '' '' > "$work/malformed-replies.lxd"
    sed -n '1p' "$work/malformed-replies.lxd" | grep -Fq 'Malformed Live Reload module manifest.'
    sed -n '2p' "$work/malformed-replies.lxd" | grep -Fq 'Live Reload requires a verified native Studio image. The running image was not changed.'
    cmp "$work/malformed.lxd" "$work/present/ide/live-modules.lisp"
    printf '%s\n' '("src/not-a-live-module.lxs")' > "$work/present/ide/live-modules.lisp"
    timeout 90 "$qemu" "$cli" studio-request "$work/present" ide-live-apply '' '' > "$work/path-replies.lxd"
    grep -Fq 'Live Reload manifest names an invalid module path.' "$work/path-replies.lxd"
    cmp "$work/candidate.lxs" "$work/present/ide/studio-live.lxs"
    cmp "$work/active.lxs" "$work/present/ide/studio-active-v239.lxs"
    cmp "$work/previous.lxs" "$work/present/ide/studio-previous-v239.lxs"

    for padding in 32766 32767; do
        printf '()%*s' "$padding" '' > "$work/present/ide/live-modules.lisp"
        timeout 90 "$qemu" "$cli" studio-request "$work/present" ide-live-apply '' '' > "$work/limit-$padding.lxd"
    done
    grep -Fq 'Live Reload requires a verified native Studio image.' "$work/limit-32766.lxd"
    grep -Fq 'Live Reload module manifest exceeds 32 KiB.' "$work/limit-32767.lxd"
    # Beyond the general workspace read cap, the request must still reply.
    printf '()%*s' 1048575 '' > "$work/present/ide/live-modules.lisp"
    timeout 90 "$qemu" "$cli" studio-request "$work/present" ide-live-apply '' '' > "$work/over-read-cap.lxd"
    grep -Fq 'Live Reload module manifest exceeds 32 KiB.' "$work/over-read-cap.lxd"
    mkdir -p "$work/present/ide/modules"
    printf '("ide/modules/full.lxs")' > "$work/present/ide/live-modules.lisp"
    printf '()%*s' 131071 '' > "$work/present/ide/modules/full.lxs"
    timeout 90 "$qemu" "$cli" studio-request "$work/present" ide-live-apply '' '' > "$work/normal-source-row.lxd"
    grep -Fq 'Live Reload requires a verified native Studio image.' "$work/normal-source-row.lxd"
    printf '()%*s' 1048575 '' > "$work/present/ide/modules/full.lxs"
    timeout 90 "$qemu" "$cli" studio-request "$work/present" ide-live-apply '' '' > "$work/over-source-row-cap.lxd"
    grep -Fq 'Live Reload source snapshot exceeds 1 MiB.' "$work/over-source-row-cap.lxd"
    cmp "$work/candidate.lxs" "$work/present/ide/studio-live.lxs"
    cmp "$work/active.lxs" "$work/present/ide/studio-active-v239.lxs"
    cmp "$work/previous.lxs" "$work/present/ide/studio-previous-v239.lxs"

    echo 'PASS: stock native Live Reload leaves saved images unchanged on apply and rollback refusal'
    exit 0
fi

if [[ ${1:-} == --production-editor-console-render ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-editor-console-render QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    qemu=$(realpath -- "$2"); cli=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    source=$'; é\r\n(def n 41)\n\n(+ n 1)'
    printf '(defn completion-file-marker () 42)\n' > "$work/visible.lxs"
    printf '()%*s' 1048575 '' > "$work/oversized.lxs"
    timeout 90 "$qemu" "$cli" studio-request "$work" \
        adaptive-editor '' "$source" panel Console '' \
        eval '(do (print 17) 29)' '' eval '(* 6 7)' '' > "$work/replies.lxd"
    [[ $(wc -l < "$work/replies.lxd") == 4 ]]
    sed -n '1p' "$work/replies.lxd" | grep -Fq '["editor",'
    sed -n '1p' "$work/replies.lxd" | grep -Fq '["device-capabilities","device-call","def","defn","fn"'
    sed -n '1p' "$work/replies.lxd" | grep -Fq '"completion-file-marker"'
    sed -n '4p' "$work/replies.lxd" | grep -Fq '> (do (print 17) 29)\u000a17\u000a29\u000a\u000a> (* 6 7)\u000a42\u000a'
    echo 'PASS: Editor completions and the subsequent Console transcript share one Studio owner'
    exit 0
fi

if [[ ${1:-} == --verify-debug-breakpoint-restore ]]; then
    (( $# == 2 )) || { echo "Usage: $0 --verify-debug-breakpoint-restore LAXIS_BOOTSTRAP" >&2; exit 2; }
    bootstrap=$(realpath -- "$2")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    sed -n '/^(defn studio-debug-source-current? /,/^$/p; /^(defn studio-debug-source-point-key? /,/^$/p; /^(defn studio-debug-current-point? /,/^(defn studio-debug-source-breakpoint-request /{ /^(defn studio-debug-source-breakpoint-request /!p; }' \
        "$root/android-runtime/studio_runtime_debug.lxs" > "$work/restore.lxs"
    cat "$root/tests/studio-debug-breakpoint-restore-unit.lxs" >> "$work/restore.lxs"
    "$bootstrap" call-task "$work/restore.lxs" check-restore
    exit 0
fi

if [[ ${1:-} == --production-debug-breakpoint-remove-restore ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-debug-breakpoint-remove-restore QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    qemu=$(realpath -- "$2"); cli=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    source='(def body-effects 0)
(defn child (amount) :i64
  (set body-effects (+ body-effects 1))
  (set body-effects (+ body-effects 1))
  (+ amount 1))
(child 41)
123'
    timeout 90 "$qemu" "$cli" studio-request "$work" \
        debug-source-breakpoint $'3\nsrc/main.lxs' "$source" debug-start '' "$source" \
        debug-step '' "$source" debug-step '' "$source" debug-step '' "$source" \
        debug-source-breakpoint $'4\nsrc/main.lxs' "$source" debug-step '' "$source" \
        debug-source-breakpoint $'4\nsrc/main.lxs' "$source" \
        debug-source-breakpoint $'4\nsrc/main.lxs' "$source" debug-continue '' "$source" \
        debug-watch body-effects "$source" > "$work/replies.lxd"
    [[ $(wc -l < "$work/replies.lxd") == 11 ]]
    sed -n '5p' "$work/replies.lxd" | grep -Fq 'Next: 3 / 4'
    sed -n '5p' "$work/replies.lxd" | grep -Fq 'Paused at source breakpoint.'
    sed -n '7p' "$work/replies.lxd" | grep -Fq 'Next: 3 / 4'
    sed -n '7p' "$work/replies.lxd" | grep -Fq 'Paused at source breakpoint.\u000aPaused at source breakpoint.'
    sed -n "10p" "$work/replies.lxd" | grep -Fq 'Next: 4 / 4'
    sed -n "10p" "$work/replies.lxd" | grep -Fq '=> 42'
    sed -n "11p" "$work/replies.lxd" | grep -Fq 'body-effects = 2'
    before=$(sed -n '7p' "$work/replies.lxd" | grep -o 'Paused at source breakpoint' | wc -l)
    after=$(sed -n '10p' "$work/replies.lxd" | grep -o 'Paused at source breakpoint' | wc -l)
    [[ $before == 2 && $after == "$before" ]]
    echo 'PASS: restoring an already hit child breakpoint continues once'
    exit 0
fi

if [[ ${1:-} == --production-debug-live-breakpoints || ${1:-} == --production-debug-editor-navigation ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-debug-live-breakpoints QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    qemu=$(realpath -- "$2"); cli=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    source='(def body-effects 0)
(defn child (amount) :i64
  (set body-effects (+ body-effects 1))
  (set body-effects (+ body-effects 1))
  (+ amount 1))
(child 41)
123'
    navigation=()
    if [[ $1 == --production-debug-editor-navigation ]]; then
        navigation=(adaptive-editor '' "$source" show-debug '' "$source")
    fi
    extra=$(("${#navigation[@]}" / 3))
    timeout 90 "$qemu" "$cli" studio-request "$work" \
        debug-source-breakpoint $'3\nsrc/main.lxs' "$source" debug-start '' "$source" \
        debug-step '' "$source" debug-step '' "$source" debug-step '' "$source" \
        debug-source-breakpoint $'4\nsrc/main.lxs' "$source" debug-step '' "$source" \
        "${navigation[@]}" debug-source-breakpoint $'4\nsrc/main.lxs' "$source" debug-continue '' "$source" \
        debug-watch body-effects "$source" > "$work/replies.lxd"
    [[ $(wc -l < "$work/replies.lxd") == $((10 + extra)) ]]
    sed -n '5p' "$work/replies.lxd" | grep -Fq 'Next: 3 / 4'
    sed -n '5p' "$work/replies.lxd" | grep -Fq 'Paused at source breakpoint.'
    sed -n '7p' "$work/replies.lxd" | grep -Fq 'Next: 3 / 4'
    sed -n '7p' "$work/replies.lxd" | grep -Fq 'Paused at source breakpoint.\u000aPaused at source breakpoint.'
    sed -n "$((9 + extra))p" "$work/replies.lxd" | grep -Fq 'Next: 4 / 4'
    sed -n "$((9 + extra))p" "$work/replies.lxd" | grep -Fq '=> 42'
    sed -n "$((10 + extra))p" "$work/replies.lxd" | grep -Fq 'body-effects = 2'
    if (( extra )); then
        sed -n '8p' "$work/replies.lxd" | grep -Fq '["device-capabilities","device-call","def","defn","fn"'
        sed -n '8p' "$work/replies.lxd" | grep -Fq '"parallel-filter","curry2","uncurry2"'
    fi
    echo 'PASS: adding and removing body breakpoints on the paused ordinary Studio call preserves effects'
    exit 0
fi

if [[ ${1:-} == --production-debug-top-level-call-breakpoint ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-debug-top-level-call-breakpoint QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    qemu=$(realpath -- "$2"); cli=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    source='(def args-ran 0)
(def body-ran 0)
(defn child (amount) :i64
  (set body-ran (+ body-ran 1))
  (+ amount 1))
(child (do (set args-ran (+ args-ran 1)) 41))
123'
    edited=${source/123/124}
    timeout 90 "$qemu" "$cli" studio-request "$work" debug-source-breakpoint $'4\nsrc/main.lxs' "$source" \
        debug-start '' "$source" debug-step '' "$source" debug-step '' "$source" debug-step '' "$source" \
        debug-step '' "$source" debug-watch amount "$source" debug-continue '' "$edited" debug-continue '' "$source" \
        debug-watch args-ran "$source" debug-watch body-ran "$source" debug-step '' "$source" > "$work/replies.lxd"
    [[ $(wc -l < "$work/replies.lxd") == 12 ]]
    sed -n '6p' "$work/replies.lxd" | grep -Fq 'Paused at source breakpoint.'
    sed -n '6p' "$work/replies.lxd" | grep -Fq 'Next: 4 / 5'
    sed -n '7p' "$work/replies.lxd" | grep -Fq 'amount = 41'
    sed -n '8p' "$work/replies.lxd" | grep -Fq 'Debug source changed. Return to the pinned source or restart Debug.'
    sed -n '8p' "$work/replies.lxd" | grep -Fq 'Next: 4 / 5'
    sed -n '9p' "$work/replies.lxd" | grep -Fq 'Next: 5 / 5'
    sed -n '9p' "$work/replies.lxd" | grep -Fq '=> 42'
    sed -n '11p' "$work/replies.lxd" | grep -Fq 'args-ran = 1'
    sed -n '11p' "$work/replies.lxd" | grep -Fq 'body-ran = 1'
    sed -n '12p' "$work/replies.lxd" | grep -Fq '=> 123'
    echo 'PASS: ordinary Studio Debug retains the paused top-level call, then advances once without replay'
    exit 0
fi

if [[ ${1:-} == --production-debug-operand-step ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-debug-operand-step QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    qemu=$(realpath -- "$2"); cli=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    source='(def early 0)
(def late 0)
(defn child (number) :i64 (+ number 1))
(defn parent () :i64 (+ (child (do (set early (+ early 1)) 19)) (do (set late (+ late 1)) 22)))'
    timeout 90 "$qemu" "$cli" studio-request "$work" debug-start '' "$source" \
        debug-step '' "$source" debug-step '' "$source" debug-step '' "$source" debug-step '' "$source" \
        debug-enter-call '(parent ())' "$source" debug-step-into '' "$source" debug-watch number "$source" \
        debug-resume-call '' "$source" debug-watch early "$source" debug-watch late "$source" \
        > "$work/replies.lxd"
    [[ $(wc -l < "$work/replies.lxd") == 11 ]]
    sed -n '8p' "$work/replies.lxd" | grep -Fq 'number = 19'
    sed -n '9p' "$work/replies.lxd" | grep -Fq 'Direct call → 42'
    sed -n '10p' "$work/replies.lxd" | grep -Fq 'early = 1'
    sed -n '11p' "$work/replies.lxd" | grep -Fq 'late = 1'
    echo 'PASS: stock Studio pauses inside an operand and resumes without replay'
    exit 0
fi

if [[ ${1:-} == --production-debug-nested-do-site ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-debug-nested-do-site QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    qemu=$(realpath -- "$2"); cli=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    source='(defn child (amount) :i64
  (do
    (set amount (+ amount 100))
    amount))
(child 42)'
    timeout 90 "$qemu" "$cli" studio-request "$work" \
        debug-source-breakpoint $'3\nsrc/main.lxs' "$source" debug-start '' "$source" \
        debug-continue '' "$source" debug-watch amount "$source" \
        debug-continue '' "$source" > "$work/replies.lxd"
    [[ $(wc -l < "$work/replies.lxd") == 5 ]]
    sed -n '3p' "$work/replies.lxd" | grep -Fq 'Paused at source breakpoint.'
    sed -n '4p' "$work/replies.lxd" | grep -Fq 'amount = 42'
    sed -n '5p' "$work/replies.lxd" | grep -Fq '=> 142'
    # Distinct digits prove prefix, stopped statement and outer suffix run once in order.
    source='(defn child (n) :i64
  (do
    (set n (+ (* n 10) 1))
    (do
      (set n (+ (* n 10) 2))
      (set n (+ (* n 10) 3)))
    (set n (+ (* n 10) 4))
    n))
(child 0)'
    mkdir "$work/inner"
    timeout 90 "$qemu" "$cli" studio-request "$work/inner" \
        debug-source-breakpoint $'6\nsrc/main.lxs' "$source" debug-start '' "$source" \
        debug-continue '' "$source" debug-watch n "$source" \
        debug-continue '' "$source" > "$work/inner/replies.lxd"
    [[ $(wc -l < "$work/inner/replies.lxd") == 5 ]]
    sed -n '3p' "$work/inner/replies.lxd" | grep -Fq 'Paused at source breakpoint.'
    sed -n '4p' "$work/inner/replies.lxd" | grep -Fq 'n = 12'
    sed -n '5p' "$work/inner/replies.lxd" | grep -Fq '=> 1234'
    source='(defn child (amount) :i64
  (do
    ; intentionally not executable
    (set amount (+ amount 100))
    amount))
(child 42)'
    for line in 3 4; do
        mkdir "$work/site-$line"
        local_replies="$work/site-$line/replies.lxd"
        timeout 90 "$qemu" "$cli" studio-request "$work/site-$line" \
            debug-source-breakpoint "$line"$'\nsrc/main.lxs' "$source" debug-start '' "$source" \
            debug-continue '' "$source" debug-watch amount "$source" \
            debug-continue '' "$source" > "$local_replies"
        [[ $(wc -l < "$local_replies") == 5 ]]
        if [[ $line == 3 ]]; then
            if grep -Fq 'Paused at source breakpoint.' "$local_replies"; then
                echo 'Debug incorrectly paused on a comment line' >&2
                exit 1
            fi
            sed -n '3p' "$local_replies" | grep -Fq '=> 142'
        else
            sed -n '3p' "$local_replies" | grep -Fq 'Paused at source breakpoint.'
            sed -n '4p' "$local_replies" | grep -Fq 'amount = 42'
            sed -n '5p' "$local_replies" | grep -Fq '=> 142'
        fi
    done
    echo 'PASS: Debug stops at the authored nested do statement before its effect'
    exit 0
fi

if [[ ${1:-} == --production-debug-nested-argument-live-remove ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-debug-nested-argument-live-remove QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    qemu=$(realpath -- "$2"); cli=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    # Distinct digits count the left argument, child body and right argument.
    source='(def effects 0)
(defn child (amount) :i64
  (set effects (+ effects 100))
  amount)
(defn outer (a b) :i64 (+ a b))
(outer (do (set effects (+ effects 1)) (child 20))
       (do (set effects (+ effects 10)) 22))'
    breakpoint=$'3\nsrc/main.lxs'
    timeout 90 "$qemu" "$cli" studio-request "$work" \
        debug-source-breakpoint "$breakpoint" "$source" debug-start '' "$source" \
        debug-continue '' "$source" debug-watch amount "$source" \
        debug-source-breakpoint "$breakpoint" "$source" debug-continue '' "$source" \
        debug-watch effects "$source" > "$work/replies.lxd"
    [[ $(wc -l < "$work/replies.lxd") == 7 ]]
    sed -n '3p' "$work/replies.lxd" | grep -Fq 'Paused at source breakpoint.'
    sed -n '4p' "$work/replies.lxd" | grep -Fq 'amount = 20'
    sed -n '6p' "$work/replies.lxd" | grep -Fq '=> 42'
    sed -n '7p' "$work/replies.lxd" | grep -Fq 'effects = 111'
    before=$(sed -n '3p' "$work/replies.lxd" | grep -o 'Paused at source breakpoint' | wc -l)
    after=$(sed -n '6p' "$work/replies.lxd" | grep -o 'Paused at source breakpoint' | wc -l)
    [[ $before == 1 && $after == "$before" ]]
    echo 'PASS: removing a nested argument breakpoint resumes with each side effect once'

    # Step Over must also stop when the marked callee is in a later
    # argument, after executing the first operand without replaying it.
    mkdir -- "$work/later"
    source='(def effects 0)
(defn child (amount) :i64
  (set effects (+ effects 100))
  amount)
(defn outer (a b) :i64 (+ a b))
(outer (do (set effects (+ effects 1)) 22)
       (child (do (set effects (+ effects 10)) 20)))'
    timeout 90 "$qemu" "$cli" studio-request "$work/later" \
        debug-source-breakpoint "$breakpoint" "$source" debug-start '' "$source" \
        debug-break '4' "$source" debug-continue '' "$source" debug-step '' "$source" \
        debug-watch amount "$source" debug-continue '' "$source" debug-watch effects "$source" \
        > "$work/later/replies.lxd"
    [[ $(wc -l < "$work/later/replies.lxd") == 8 ]]
    sed -n '4p' "$work/later/replies.lxd" | grep -Fq 'Paused before form #4'
    if sed -n '4p' "$work/later/replies.lxd" | grep -Fq 'Paused at source breakpoint.'; then
        echo 'Later-argument breakpoint stopped before Step Over' >&2
        exit 1
    fi
    sed -n '5p' "$work/later/replies.lxd" | grep -Fq 'Paused at source breakpoint.'
    sed -n '6p' "$work/later/replies.lxd" | grep -Fq 'amount = 20'
    sed -n '7p' "$work/later/replies.lxd" | grep -Fq '=> 42'
    sed -n '8p' "$work/later/replies.lxd" | grep -Fq 'effects = 111'
    before=$(sed -n '5p' "$work/later/replies.lxd" | grep -o 'Paused at source breakpoint' | wc -l)
    after=$(sed -n '7p' "$work/later/replies.lxd" | grep -o 'Paused at source breakpoint' | wc -l)
    [[ $before == 1 && $after == "$before" ]]
    echo 'PASS: stock Step Over honors a later argument breakpoint without replay'
    exit 0
fi

if [[ ${1:-} == --production-debug-nested-step ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-debug-nested-step QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    qemu=$(realpath -- "$2"); cli=$(realpath -- "$3")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    source='(def operand-count 0)
(def nested-count 0)
(def outer-after false)
(defn nested (value) (set nested-count (+ nested-count 1)) (+ value 1))
(defn outer () (nested (do (set operand-count (+ operand-count 1)) 7)) (do (set outer-after true) 42))'
    timeout 90 "$qemu" "$cli" studio-request "$work" debug-start '' "$source" \
        debug-step '' "$source" debug-step '' "$source" debug-step '' "$source" \
        debug-step '' "$source" debug-step '' "$source" \
        debug-enter-call '(outer ())' "$source" debug-step-into '' "$source" debug-watch value "$source" \
        debug-step '' "$source" debug-step '' "$source" debug-step '' "$source" \
        debug-watch operand-count "$source" debug-watch nested-count "$source" debug-watch outer-after "$source" \
        > "$work/replies.lxd"
    [[ $(wc -l < "$work/replies.lxd") == 15 ]]
    sed -n '7p' "$work/replies.lxd" | grep -Fq 'Paused before function body: outer'
    sed -n '9p' "$work/replies.lxd" | grep -Fq 'value = 7'
    sed -n '12p' "$work/replies.lxd" | grep -Fq 'Direct call → 42'
    sed -n '13p' "$work/replies.lxd" | grep -Fq 'operand-count = 1'
    sed -n '14p' "$work/replies.lxd" | grep -Fq 'nested-count = 1'
    sed -n '15p' "$work/replies.lxd" | grep -Fq 'outer-after = true'
    echo 'PASS: stock Studio nested Step Into, Watch, and no operand replay'
    mkdir -- "$work/editor"
    timeout 90 "$qemu" "$cli" studio-request "$work/editor" debug-start '' "$source" \
        debug-step '' "$source" debug-step '' "$source" debug-step '' "$source" \
        debug-step '' "$source" debug-step '' "$source" debug-enter-call '(outer ())' "$source" \
        adaptive-editor '' "$source" debug-step-into '' "$source" \
        debug-step '' "$source" debug-step '' "$source" debug-step '' "$source" \
        > "$work/editor/replies.lxd"
    sed -n '8p' "$work/editor/replies.lxd" | grep -Fq '"5:P"'
    sed -n '9p' "$work/editor/replies.lxd" | grep -Fq '"4:P"'
    sed -n '12p' "$work/editor/replies.lxd" | grep -Fq '["editor",'
    if sed -n '12p' "$work/editor/replies.lxd" | grep -Eq '"[0-9]+:P"'; then
        echo 'Stale current-line annotation after direct call completed' >&2
        exit 1
    fi
    echo 'PASS: stock Editor displays and clears the current-line annotation'
    mkdir -- "$work/changed"
    edited=${source/42/43}
    timeout 90 "$qemu" "$cli" studio-request "$work/changed" debug-start '' "$source" \
        debug-step '' "$source" debug-step '' "$source" debug-step '' "$source" \
        debug-step '' "$source" debug-step '' "$source" debug-enter-call '(outer ())' "$source" \
        debug-step-into '' "$edited" debug-step-into '' "$source" debug-watch value "$source" \
        > "$work/changed/replies.lxd"
    [[ $(wc -l < "$work/changed/replies.lxd") == 10 ]]
    sed -n '8p' "$work/changed/replies.lxd" | grep -Fq 'Debug source changed. Return to the pinned source or restart Debug.'
    sed -n '10p' "$work/changed/replies.lxd" | grep -Fq 'value = 7'
    echo 'PASS: stale Step Into keeps the paused call until the exact source returns'
    mkdir -- "$work/numbered"
    numbered=$'(def a 41)\n(+ a 1)'
    timeout 25 "$qemu" "$cli" studio-request "$work/numbered" debug-start '' "$numbered" \
        debug-break '2' "$numbered" debug-continue '' "$numbered" debug-continue '' "$numbered" \
        > "$work/numbered/replies.lxd"
    sed -n '3p' "$work/numbered/replies.lxd" | grep -Fq 'Paused before form #2'
    sed -n '4p' "$work/numbered/replies.lxd" | grep -Fq '=> 42'
    echo 'PASS: numbered top-level Studio breakpoint stopped before form 2, then continued to 42'
    mkdir -- "$work/siblings"
    siblings='(def events 0)
(defn child (tag)
  (set events (+ (* events 10) (+ tag 1)))
  events)
(defn outer ()
  (+ (child (do (set events (+ (* events 10) 1)) 1))
     (child (do (set events (+ (* events 10) 3)) 3))))'
    timeout 90 "$qemu" "$cli" studio-request "$work/siblings" debug-start '' "$siblings" \
        debug-step '' "$siblings" debug-step '' "$siblings" debug-step '' "$siblings" \
        debug-enter-call '(outer ())' "$siblings" debug-step-into '' "$siblings" \
        debug-watch tag "$siblings" debug-step '' "$siblings" debug-step-into '' "$siblings" \
        debug-watch tag "$siblings" debug-continue '' "$siblings" debug-watch events "$siblings" \
        > "$work/siblings/replies.lxd"
    sed -n '7p' "$work/siblings/replies.lxd" | grep -Fq 'tag = 1'
    sed -n '9p' "$work/siblings/replies.lxd" | grep -Fq 'tag = 3'
    sed -n '11p' "$work/siblings/replies.lxd" | grep -Fq 'Direct call → 1246'
    sed -n '12p' "$work/siblings/replies.lxd" | grep -Fq 'events = 1234'
    echo 'PASS: stock Studio Step Into pauses in sibling calls without repeating effects'
    mkdir -- "$work/if-arm"
    selected='(def events 0)
(defn child (tag)
  (set events (+ (* events 10) (+ tag 1)))
  events)
(defn choose (flag)
  (+ 10
     (if (do (set events (+ (* events 10) 1)) flag)
         (child (do (set events (+ (* events 10) 2)) 2))
         (child (do (set events (+ (* events 10) 4)) 4)))))'
    timeout 90 "$qemu" "$cli" studio-request "$work/if-arm" debug-start '' "$selected" \
        debug-step '' "$selected" debug-step '' "$selected" debug-step '' "$selected" \
        debug-enter-call '(choose (false))' "$selected" debug-step-into '' "$selected" \
        debug-watch tag "$selected" debug-watch events "$selected" debug-continue '' "$selected" \
        > "$work/if-arm/replies.lxd"
    sed -n '7p' "$work/if-arm/replies.lxd" | grep -Fq 'tag = 4'
    sed -n '8p' "$work/if-arm/replies.lxd" | grep -Fq 'events = Unavailable in this frame'
    sed -n '9p' "$work/if-arm/replies.lxd" | grep -Fq 'Direct call → 155'
    sed -n '9p' "$work/if-arm/replies.lxd" | grep -Fq 'events = 145'
    echo 'PASS: stock Studio Step Into enters only the selected if arm, with no replay'
    exit 0
fi

if [[ ${1:-} == --production-console-parallel-checkpoint ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --production-console-parallel-checkpoint LAXIS_BOOTSTRAP QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-stock-console-checkpoint.lxs" \
        "$root/tests/native-stock-console-parallel-checkpoint.lxs" > "$work/verify.lxs"
    timeout 140 "$qemu" "$cli" studio-request "$work" panel Console '' \
        eval '(parallel 1 2)' '' \
        eval '(parallel-limit 3)' '' \
        eval '(let ((c (checkpoint 2)) (selected-evaluations 0)) (let ((out (parallel-with-checkpoint (do (set selected-evaluations (+ selected-evaluations 1)) c) (do (checkpoint-arrive! c) 17) (do (checkpoint-arrive! c) 25)))) (list selected-evaluations out (checkpoint-await c 0))))' '' \
        eval '(parallel-stats)' '' \
        eval '(let ((c (checkpoint 2)) (other (checkpoint 1))) (parallel-with-checkpoint c (checkpoint-arrive! c) (checkpoint-arrive! other)))' '' \
        eval '(parallel-stats)' '' \
        eval '(let ((c (checkpoint 1))) (if (checkpoint-arrive! c) 42 0))' '' \
        > "$work/reply.lxd"
    "$bootstrap" call-task "$work/verify.lxs" verify-stock-console-parallel-checkpoint "$work/reply.lxd"
    exit 0
fi

if [[ ${1:-} == --production-console-checkpoints ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --production-console-checkpoints LAXIS_BOOTSTRAP QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-stock-console-checkpoint.lxs" > "$work/verify.lxs"
    args=(studio-request "$work" panel Console '')
    args+=(eval '(let ((c (checkpoint 2))) (if (checkpoint-await c 0) 0 (if (checkpoint-arrive! c) 0 (if (checkpoint-arrive! c) (if (checkpoint-await c 0) 42 0) 0))))' '')
    args+=(eval '(do (def held-checkpoint (checkpoint 1)) 17)' '')
    heavy='(do'
    for ((j=0; j<35; j++)); do heavy+=' (* 6 7)'; done
    heavy+=')'
    for ((j=0; j<27; j++)); do args+=(eval "$heavy" ''); done
    args+=(eval '(if (checkpoint-arrive! held-checkpoint) (if (checkpoint-await held-checkpoint 0) 29 0) 0)' '')
    args+=(eval '(try (checkpoint-arrive! held-checkpoint) (catch condition failure (if (eq? (ex-message failure) "checkpoint already complete") 101 0)))' '')
    args+=(eval '(try (checkpoint-await 13 0) (catch condition failure (if (eq? (ex-message failure) "expected checkpoint") 102 0)))' '')
    timeout 120 "$qemu" "$cli" "${args[@]}" > "$work/reply.lxd"
    "$bootstrap" call-task "$work/verify.lxs" verify-stock-console-checkpoint "$work/reply.lxd"
    exit 0
fi

if [[ ${1:-} == --native-decimal-reader-bits ]]; then
    (( $# == 6 )) || { echo "Usage: $0 --native-decimal-reader-bits LAXIS_BOOTSTRAP NDK_LLVM_BIN QEMU_AARCH64 STUDIO_SEED_ARCHIVE ARCHIVE_DIR" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); bin=$(realpath -- "$3")
    qemu=$(realpath -- "$4"); seed=$(realpath -- "$5"); archives=$(realpath -- "$6")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    fixture="$root/tests/native-decimal-reader-bits.lxs"
    "$bootstrap" call-task "$fixture" emit-decimal-reader-bit-probe > "$work/probe.lxd"
    "$bin/aarch64-linux-android26-clang" -static -Wl,--no-undefined,--gc-sections,-z,max-page-size=16384 \
        "$root/standalone-proof/bionic-test-tls.S" -x assembler "$work/probe.lxd" -x none \
        -Wl,--start-group "$seed" "$archives/liblaxis_android_native_callables.a" \
        "$archives/liblaxis_android_runtime_bindings.a" -Wl,--end-group -lz -lm -o "$work/probe.lxc"
    timeout 30 "$qemu" "$work/probe.lxc" '-0.0' \
        '1.00000000000000011102230246251565404236316680908203125' \
        '1.00000000000000011102230246251565404236316680908203126' \
        '1.00000000000000033306690738754696212708950042724609375' \
        '1.7976931348623157e308' '2.2250738585072014e-308' \
        '1e1000' '1e-1000' > "$work/reply.lxd"
    "$bootstrap" call-task "$fixture" verify-decimal-reader-bits "$work/reply.lxd"
    exit 0
fi

if [[ ${1:-} == --retained-console-collector ]]; then
    (( $# == 6 )) || { echo "Usage: $0 --retained-console-collector BOOTSTRAP OBJDUMP QEMU STOCK_CLI COLLECT_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); objdump=$(realpath -- "$3"); qemu=$(realpath -- "$4")
    stock=$(realpath -- "$5"); collect=$(realpath -- "$6")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    "$objdump" -d --disassemble-symbols=laxis_reader_console_window_eval_original "$collect" > "$work/route.lxd"
    "$objdump" -d --disassemble-symbols=laxis_reader_worker_console_eval_rooted_heap "$collect" > "$work/gate.lxd"
    "$objdump" -d --disassemble-symbols=laxis_reader_worker_console_heap_eval_selected "$collect" > "$work/selector.lxd"
    grep -Eq 'bl[[:space:]].*<laxis_reader_worker_console_eval_rooted_heap>' "$work/route.lxd"
    grep -Eq '(bl|b)[[:space:]].*<laxis_reader_worker_console_heap_eval_selected>' "$work/gate.lxd"
    grep -Eq 'bl[[:space:]].*<laxis_worker_console_heap_collect_explicit>' "$work/selector.lxd"
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-retained-console-collect.lxs" > "$work/verify.lxs"
    for profile in stock collect; do
        cli=${!profile}
        mkdir -- "$work/$profile"
        timeout 120 "$qemu" "$cli" studio-request "$work/$profile" panel Console '' \
            eval '(do (def keeper (let ((value 42)) (fn () value))) (keeper))' '' \
            eval '(do (def dropped (let ((value 17)) (fn () value))) (set dropped nil))' '' \
            eval '(def before-collect (heap-scopes))' '' \
            eval '(collect)' '' \
            eval '(< (heap-scopes) before-collect)' '' \
            eval '(keeper)' '' \
            eval '(defn collect () 77)' '' \
            eval '(collect)' '' > "$work/$profile/reply.lxd"
        "$bootstrap" call-task "$work/verify.lxs" verify-retained-console-collect "$work/$profile/reply.lxd" "$profile"
    done
    exit 0
fi
if [[ ${1:-} == --retained-console-roots ]]; then
    (( $# == 6 )) || { echo "Usage: $0 --retained-console-roots BOOTSTRAP LLVM_OBJDUMP QEMU STOCK_CLI ROOTED_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); objdump=$(realpath -- "$3"); qemu=$(realpath -- "$4")
    stock=$(realpath -- "$5"); rooted=$(realpath -- "$6")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    window=laxis_reader_console_window_eval_original
    "$objdump" -d --disassemble-symbols="$window" "$stock" > "$work/stock-route.lxd"
    "$objdump" -d --disassemble-symbols="$window" "$rooted" > "$work/rooted-route.lxd"
    "$objdump" -d --disassemble-symbols=laxis_worker_console_eval_rooted "$rooted" > "$work/rooted-entry.lxd"
    grep -Eq 'bl[[:space:]].*<laxis_worker_console_eval>' "$work/stock-route.lxd"
    grep -Eq 'bl[[:space:]].*<laxis_worker_console_eval_rooted>' "$work/rooted-route.lxd"
    grep -Eq 'bl[[:space:]].*<laxis_aot_studio_retained_console_eval>' "$work/rooted-entry.lxd"
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-retained-console-roots.lxs" > "$work/verify.lxs"
    for variant in stock rooted; do
        cli=${!variant}
        mkdir "$work/$variant"
        timeout 120 "$qemu" "$cli" studio-request "$work/$variant" panel Console '' \
            eval '(do (def rooted-base 40) rooted-base)' '' \
            eval '(+ rooted-base (* 1 2))' '' \
            eval '(map - 10 _ (list 1 2))' '' \
            eval '(list (do (set rooted-base (+ rooted-base 1)) 11) missing-root-operand)' '' \
            eval '(+ rooted-base 3)' '' \
            eval '(collect)' '' \
            eval '(+ rooted-base 4)' '' > "$work/$variant/reply.lxd"
        "$bootstrap" call-task "$work/verify.lxs" verify-retained-console-roots "$work/$variant/reply.lxd"
    done
    exit 0
fi
if [[ ${1:-} == --stock-console-heap-diagnostics ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --stock-console-heap-diagnostics BOOTSTRAP QEMU CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-stock-editor-list-access.lxs" > "$work/verify.lxs"
    growth="(do (def Counted (class 'Counted nil '(value)))
        (let ((before (heap-objects)))
            (def kept (new Counted 42)) (> (heap-objects) before)))"
    timeout 90 "$qemu" "$cli" studio-request "$work" panel Console '' \
        eval '(integer? (heap-objects))' '' eval "$growth" '' \
        eval '(try (do (heap-objects 1) false) (catch condition failure true))' '' > "$work/reply.lxd"
    "$bootstrap" call-task "$work/verify.lxs" verify-stock-console-heap-diagnostics "$work/reply.lxd"
    exit 0
fi
if [[ ${1:-} == --stock-console-heap-scopes ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --stock-console-heap-scopes BOOTSTRAP QEMU CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-stock-editor-list-access.lxs" > "$work/verify.lxs"
    timeout 90 "$qemu" "$cli" studio-request "$work" panel Console '' \
        eval '(integer? (heap-scopes))' '' \
        eval '(do (def before (heap-scopes)) (let ((local 42)) (> (heap-scopes) before)))' '' \
        eval '(= (heap-scopes) before)' '' \
        eval '(do (def keeper (let ((captured 42)) (fn () captured))) (> (heap-scopes) before))' '' \
        eval '(= (funcall keeper) 42)' '' \
        eval '(do (def before-drop (heap-scopes)) (set keeper nil) (= (heap-scopes) before-drop))' '' \
        eval '(try (let ((local 42)) (error "unwind lexical scope")) (catch condition failure true))' '' \
        eval '(= (heap-scopes) before-drop)' '' \
        eval '(try (do (heap-scopes 1) false) (catch condition failure true))' '' > "$work/reply.lxd"
    "$bootstrap" call-task "$work/verify.lxs" verify-stock-console-heap-scopes "$work/reply.lxd"
    exit 0
fi
if [[ ${1:-} == --stock-console-heap-cycle ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --stock-console-heap-cycle BOOTSTRAP QEMU CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-stock-editor-list-access.lxs" > "$work/verify.lxs"
    proof="(do (def Cycle (class 'Cycle nil '(keep value)))
        (def live-cycle (let ((obj (new Cycle nil 42)))
            (let ((cl (fn () (raw-slot obj 'value)))) (raw-set-slot obj 'keep cl) cl)))
        (let ((obj (new Cycle nil 5)))
            (let ((cl (fn () (raw-slot obj 'value)))) (raw-set-slot obj 'keep cl) (cl))))"
    timeout 90 "$qemu" "$cli" studio-request "$work" panel Console '' \
        eval "$proof" '' eval '(live-cycle)' '' > "$work/reply.lxd"
    "$bootstrap" call-task "$work/verify.lxs" verify-stock-console-heap-cycle "$work/reply.lxd"
    exit 0
fi
if [[ ${1:-} == --stock-editor-list-access || ${1:-} == --stock-editor-dictionary-lookup || ${1:-} == --stock-editor-single-map || ${1:-} == --stock-editor-zip-map || ${1:-} == --stock-editor-partial-list-map || ${1:-} == --stock-editor-partial-array-map || ${1:-} == --stock-editor-standard-lists || ${1:-} == --stock-editor-dictionary-suite || ${1:-} == --stock-editor-line-index || ${1:-} == --stock-editor-stepped-range ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --stock-editor-list-access LAXIS_BOOTSTRAP QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-stock-editor-list-access.lxs" > "$work/verify.lxs"
    args=(studio-request "$work")
    if [[ $1 == --stock-editor-dictionary-lookup ]]; then
        verifier=verify-stock-editor-dictionary-lookup
        expressions=('(dictionary-get (dictionary 2 23) 2)' '(null? (dictionary-get (dictionary 2 23) 1))'
            '(dictionary-get (dictionary) 2 17)' '(null? (dictionary-get (dictionary 2 nil) 2 17))')
    elif [[ $1 == --stock-editor-single-map ]]; then
        verifier=verify-stock-editor-single-map
        expressions=('(map (fn (x) (+ x 2)) (list 1 2))'
            '(let ((n 4)) (map (fn (x) (+ x n)) (list 1 2)))'
            '(null? (map (fn (x) (error "not called")) (list)))'
            '(map car (list (list 8) (list 9)))'
            '(let ((car (fn (x) (+ x 10)))) (map car (list 1 2)))')
    elif [[ $1 == --stock-editor-zip-map ]]; then
        verifier=verify-stock-editor-zip-map
        expressions=('(map (fn (a b c) (+ (+ a b) c)) (list 1 2 3) (list 10 20) (list 100 200 300))'
            '(map (fn (a b) (map (fn (x y) (+ (+ a b) (+ x y))) (list 2 3) (list 1 11))) (list 1 3) (list 10 30))'
            '(null? (map (fn (x y) (error "not called")) (list) (list 1 2)))')
    elif [[ $1 == --stock-editor-partial-list-map ]]; then
        verifier=verify-stock-editor-partial-list-map
        expressions=('(map (fn (a b) (- a b)) 10 _ (list 1 2 3))'
            '(map (fn (a b) (- a b)) _ 10 (list 1 2 3))'
            '(map car _ (list (list 8) (list 9)))')
    elif [[ $1 == --stock-editor-partial-array-map ]]; then
        verifier=verify-stock-editor-partial-array-map
        expressions=('(let ((result (map (fn (a b) (- a b)) 10 _ (array 1 2 3)))) (list (array? result) (array->list result)))'
            '(array? (map (fn (x) (error "not called")) _ (array)))'
            '(array->list (map car _ (array (list 8) (list 9))))')
    elif [[ $1 == --stock-editor-standard-lists ]]; then
        verifier=verify-stock-editor-standard-lists
        expressions=('(append (list 1) (list 2 3))' '(reverse (list 1 2 3))'
            '(filter (fn (x) (> x 1)) (list 1 2 3))'
            '(reduce (fn (a b) (+ a b)) (list 1 2 3) 0)' '(range 3)')
    elif [[ $1 == --stock-editor-dictionary-suite ]]; then
        verifier=verify-stock-editor-dictionary-suite
        expressions=('(let ((d (dictionary 2 23))) (list (dictionary? d) (dictionary-size d) (cdr (car (dictionary-items d)))))'
            '(let ((old (dictionary 2 23))) (let ((new (dictionary-set old 2 42))) (list (dictionary-get old 2) (dictionary-get new 2) (dictionary-get (dictionary-remove new 2) 2 17))))'
            '(let ((d (dictionary 2 nil))) (list (dictionary-contains? d 2) (null? (dictionary-get d 2 17)) (dictionary-contains? d 3)))'
            '(dictionary-get (dictionary-from-pairs (list (cons 4 99))) 4)')
    elif [[ $1 == --stock-editor-line-index ]]; then
        verifier=verify-stock-editor-line-index
        expressions=('(let ((i (text-line-index "α\r\nβ\n"))) (list (text-line-index? i) (text-line-count i) (text-line-at i 1) (text-line-at i 2)))'
            '(text-line-count (text-line-index ""))')
    elif [[ $1 == --stock-editor-stepped-range ]]; then
        verifier=verify-stock-editor-stepped-range
        expressions=('(range 2 5)' '(range 7 0 -2)' '(null? (range 1 7 -2))'
            '(range 9223372036854775806 9223372036854775807 2)')
    else
        verifier=verify-stock-editor-list-access
        expressions=('(at (list 8 9) 1)' '(car (list 8 9))' '(cdr (list 8 9))'
            '(length (list 8 9))' '(null? (cdr (list 8)))' '(list? (cons 8 9))')
    fi
    for source in "${expressions[@]}"; do
        args+=(run-mode '' "$source" panel Console "$source")
    done
    timeout 90 "$qemu" "$cli" "${args[@]}" > "$work/reply.lxd"
    "$bootstrap" call-task "$work/verify.lxs" "$verifier" "$work/reply.lxd"
    exit 0
fi

if [[ ${1:-} == --stock-editor-numeric ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --stock-editor-numeric LAXIS_BOOTSTRAP QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-stock-editor-numeric.lxs" > "$work/verify.lxs"
    timeout 90 "$qemu" "$cli" studio-request "$work" \
        run-mode '' '(+ 9223372036854775808n 2n)' panel Console '(+ 9223372036854775808n 2n)' \
        run-mode '' '(if (> 1.5 0) 42 0)' panel Console '(if (> 1.5 0) 42 0)' \
        run-mode '' '(bigint "+012")' panel Console '(bigint "+012")' \
        run-mode '' '(random 1n)' panel Console '(random 1n)' \
        run-mode '' '(+ 19 24)' panel Console '(+ 19 24)' \
        run-mode '' '(if (>= 9223372036854775808n 9223372036854775808n) (if (<= 7n 8) 44 0) 0)' panel Console '(if (>= 9223372036854775808n 9223372036854775808n) (if (<= 7n 8) 44 0) 0)' \
        run-mode '' '(if (bigint? 9223372036854775808n) (if (number? 7.0) (if (float? .5) (if (integer? 7) 45 0) 0) 0) 0)' panel Console '(if (bigint? 9223372036854775808n) (if (number? 7.0) (if (float? .5) (if (integer? 7) 45 0) 0) 0) 0)' > "$work/reply.lxd"
    "$bootstrap" call-task "$work/verify.lxs" verify-stock-editor-numeric "$work/reply.lxd"
    exit 0
fi

if [[ ${1:-} == --production-console-float-display ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --production-console-float-display LAXIS_BOOTSTRAP QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-stock-console-float-display.lxs" > "$work/verify.lxs"
    args=(studio-request "$work" panel Console '')
    args+=(eval '1.5' '' eval '0.1' '' eval '-0.0' '' eval '0.0001' '' eval '0.00001' '')
    args+=(eval '1e16' '' eval '1e17' '' eval '1.7976931348623157e308' '' eval '2.2250738585072014e-308' '')
    args+=(eval '1.00000000000000011102230246251565404236316680908203125' '')
    args+=(eval '1.00000000000000011102230246251565404236316680908203126' '')
    args+=(eval '(list 7.0 -0.5 10 0.125)' '' eval '(print (+ 1.0 0.5))' '')
    timeout 90 "$qemu" "$cli" "${args[@]}" > "$work/reply.lxd"
    "$bootstrap" call-task "$work/verify.lxs" verify-stock-console-float-display "$work/reply.lxd"
    exit 0
fi

if [[ ${1:-} == --production-console-decimal-reader ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --production-console-decimal-reader LAXIS_BOOTSTRAP QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-stock-console-decimal-reader.lxs" > "$work/verify.lxs"
    args=(studio-request "$work" panel Console '')
    args+=(eval '(if (= 7.0 7) 961 0)' '')
    args+=(eval '(if (float? .5) (if (= .5 0.5) 962 0) 0)' '')
    args+=(eval '(if (float? 1.) (if (= 1. 1) 963 0) 0)' '')
    args+=(eval '(if (float? -0.0) (if (= -0.0 0) 964 0) 0)' '')
    args+=(eval '(if (= 00.0100E+5 1000) 965 0)' '')
    args+=(eval '(if (= 1.00000000000000011102230246251565404236316680908203125 1) 966 0)' '')
    args+=(eval '(if (> 1.00000000000000011102230246251565404236316680908203126 1) 967 0)' '')
    args+=(eval '(if (= 9007199254740993.0 9007199254740992) 968 0)' '')
    args+=(eval '(if (> 1.7976931348623157e308 1e308) 969 0)' '')
    args+=(eval '(if (> 2.2250738585072014e-308 0) 970 0)' '')
    args+=(eval '(if (= (+ 0xE 7n) 21n) 971 0)' '')
    timeout 90 "$qemu" "$cli" "${args[@]}" > "$work/reply.lxd"
    "$bootstrap" call-task "$work/verify.lxs" verify-stock-console-decimal-reader "$work/reply.lxd"
    for token in '1e99999' '1e-99999' '1.7976931348623159e308'; do
        status=0
        timeout 20 "$qemu" "$cli" studio-request "$work" panel Console '' \
            eval "(if (float? $token) 1 0)" '' > "$work/range.lxd" 2>&1 || status=$?
        [[ $status == 1 ]]
        grep -Fq 'Compiled Studio request failed (phase 0, status -52)' "$work/range.lxd"
    done
    exit 0
fi

if [[ ${1:-} == --production-console-bigint-quotient-digits ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --production-console-bigint-quotient-digits LAXIS_BOOTSTRAP QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-stock-console-bigint-quotient-digits.lxs" > "$work/verify.lxs"
    for ((first=0; first<20; first+=4)); do
        mkdir -- "$work/$first"
        args=(studio-request "$work/$first" panel Console '')
        for ((index=first; index<first+4; index++)); do
            source=$("$bootstrap" call-task "$work/verify.lxs" quotient-digit-fixture-form "$index")
            args+=(eval "$source" '')
        done
        timeout 40 "$qemu" "$cli" "${args[@]}" > "$work/reply.lxd"
        "$bootstrap" call-task "$work/verify.lxs" verify-stock-console-bigint-quotient-digits "$work/reply.lxd" "$first" 4
    done
    exit 0
fi

if [[ ${1:-} == --production-console-bigint-division ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --production-console-bigint-division LAXIS_BOOTSTRAP QEMU_AARCH64 LINKED_STUDIO_CLI" >&2; exit 2; }
    bootstrap=$(realpath -- "$2"); qemu=$(realpath -- "$3"); cli=$(realpath -- "$4")
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    printf -v wide '1%04095d' 0
    printf -v negative '%s' "-${wide:0:4095}"
    printf -v quotient '1%04094d' 0
    # Small markers isolate the arithmetic from the large-value display.
    args=(studio-request "$work" panel Console '')
    args+=(eval "(if (= (% ${wide}n 3) 1n) 941 0)" '')
    args+=(eval "(if (= (/ ${wide}n 10) ${quotient}n) 942 0)" '')
    args+=(eval "(if (= (% ${negative}n -3) -1n) 943 0)" '')
    args+=(eval "(if (= (/ ${negative}n -1) ${negative:1}n) 944 0)" '')
    args+=(eval "(if (= (% ${negative}n 10) 0n) 945 0)" '')
    args+=(eval "(try (% ${wide}n 0) (catch division-by-zero failure 946))" '')
    args+=(eval '(if (= (% -100n 3) -1n) 947 0)' '')
    args+=(eval "(if (= (% ${wide}n 36028797018963968) 0n) 948 0)" '')
    args+=(eval "(if (= (/ ${wide}n -10) -${quotient}n) 949 0)" '')
    args+=(eval "(if (= (% (+ ${wide}n 9223372036854775807) 36028797018963968) 36028797018963967n) 950 0)" '')
    args+=(eval "(if (= (% (- ${negative}n 9223372036854775807) -36028797018963968) -36028797018963967n) 951 0)" '')
    printf -v medium '1%01535d' 0
    args+=(eval "(if (= (% ${wide}n 3n) 1n) 952 0)" '')
    args+=(eval "(if (= (/ ${wide}n 10n) ${quotient}n) 953 0)" '')
    args+=(eval "(if (= (% ${negative}n -3n) -1n) 954 0)" '')
    args+=(eval "(let ((n ${medium}n)) (if (= (/ (* n 9223372036854775808n) -9223372036854775808) (- 0n n)) 955 0))" '')
    args+=(eval "(try (% ${medium}n 0n) (catch division-by-zero failure 956))" '')
    args+=(eval '(if (= (% 100n -32768n) 100n) 957 0)' '')
    timeout 110 "$qemu" "$cli" "${args[@]}" > "$work/reply.lxd"
    cat "$root/../../lib/sequence.lxs" "$root/../../lib/laxon.lxs" \
        "$root/../../scripts/linked-standalone-manifest.lxs" \
        "$root/tests/native-named-project-workspace-unit.lxs" \
        "$root/tests/native-condition-editor-run.lxs" \
        "$root/tests/native-stock-console-bigint-division.lxs" > "$work/verify.lxs"
    "$bootstrap" call-task "$work/verify.lxs" verify-stock-console-bigint-division "$work/reply.lxd"
    mkdir "$work/limit-workspace"
    limit_status=0
    timeout 20 "$qemu" "$cli" studio-request "$work/limit-workspace" panel Console '' \
        eval "(% ${wide}n ${medium}n)" '' > "$work/limit.lxd" 2>&1 || limit_status=$?
    [[ $limit_status == 1 ]]
    grep -Fq 'Compiled Studio request failed (phase 0, status -53)' "$work/limit.lxd"
    exit 0
fi

if [[ ${1:-} == --production-console-retirement ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-console-retirement LINKED_STUDIO_CLI QEMU_AARCH64" >&2; exit 2; }
    python3 - "$(realpath -- "$3")" "$(realpath -- "$2")" <<'PYTHON'
import json
import subprocess
import sys
import tempfile

qemu, cli = sys.argv[1:]
workload = "(do" + " (* 6 7)" * 35 + ")"
register = ("(do (def seen 0) "
            "(def scheduled (after-ms 9 (let ((v 42)) (fn (due) (set seen v))))) scheduled)")
deliver = "(list (advance-time-ms 9) seen)"
requests = [register] + [workload] * 27 + [deliver, "(do (print 17) 29)", "(* 6 7)"]

def consoles(model):
    if isinstance(model, list):
        if len(model) > 3 and model[0] == "console" and isinstance(model[3], str):
            yield model[3]
        else:
            for child in model:
                yield from consoles(child)

with tempfile.TemporaryDirectory() as work:
    args = [qemu, cli, "studio-request", work, "panel", "Console", ""]
    for source in requests:
        args += ["eval", source, ""]
    run = subprocess.run(args, text=True, capture_output=True, timeout=90)
    assert run.returncode == 0, (run.returncode, run.stderr)
    outputs = [json.loads(row) for row in run.stdout.splitlines()]
    assert len(outputs) == len(requests) + 1, len(outputs)
    for model in outputs[2:29]:
        assert any(text.endswith("\n42\n") for text in consoles(model)), model
    expected = (f"> {deliver}\n(1 42)\n\n"
                "> (do (print 17) 29)\n17\n29\n\n> (* 6 7)\n42\n")
    assert any(text.endswith(expected) for text in consoles(outputs[-1])), outputs[-1]
print("PASS: Console reuses temporary slots while preserving capture and output")
PYTHON
    exit 0
fi

if [[ ${1:-} == --production-console-timer-ranges ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-console-timer-ranges LINKED_STUDIO_CLI QEMU_AARCH64" >&2; exit 2; }
    python3 - "$(realpath -- "$3")" "$(realpath -- "$2")" <<'PYTHON'
import json
import subprocess
import sys
import tempfile

qemu, cli = sys.argv[1:]
batch, rounds = 24, 6
setup = """(do (def seen 0) (def next-delay 1) (def last-due 0)
(def timer-cb (fn (due) (do
  (if (= due (+ last-due 1)) (set last-due due) (error "timer deadline out of order"))
  (set seen (+ seen 1))))) seen)"""
fill = f"""(let ((n 0) (last-id 0)) (do
(loop (< n {batch}) (do (set last-id (after-ms next-delay timer-cb))
(set next-delay (+ next-delay 1)) (set n (+ n 1)))) last-id))"""
deliver = f"(list (advance-time-ms {batch}) seen last-due)"
final = "(list (clock-ms) seen last-due)"
requests = [setup] + [fill] * rounds + [deliver] * rounds + [final]

def consoles(model):
    if isinstance(model, list):
        if len(model) > 3 and model[0] == "console" and isinstance(model[3], str):
            yield model[3]
        else:
            for child in model:
                yield from consoles(child)

with tempfile.TemporaryDirectory() as work:
    args = [qemu, cli, "studio-request", work, "panel", "Console", ""]
    for source in requests:
        args += ["eval", source, ""]
    run = subprocess.run(args, text=True, capture_output=True, timeout=160)
    assert run.returncode == 0, (run.returncode, run.stderr.strip())
    outputs = [json.loads(row) for row in run.stdout.splitlines()][1:]
    assert len(outputs) == len(requests), (len(outputs), len(requests))
    expected = (["0"] + [str(batch * i) for i in range(1, rounds + 1)]
                + [f"({batch} {batch * i} {batch * i})" for i in range(1, rounds + 1)]
                + [f"({batch * rounds} {batch * rounds} {batch * rounds})"])
    for step, (model, want) in enumerate(zip(outputs, expected), start=1):
        output = list(consoles(model))
        value = output[-1].strip().splitlines()[-1] if output and output[-1].strip() else ""
        assert value == want, (step, want, value)

print(f"PASS: Studio Console fired {batch * rounds} retained timers in deadline order")
PYTHON
    exit 0
fi

if [[ ${1:-} == --linked-move-preview-replay ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --linked-move-preview-replay LINKED_STUDIO_CLI QEMU_AARCH64" >&2; exit 2; }
    python3 - "$(realpath -- "$3")" "$(realpath -- "$2")" <<'PYTHON'
import json
import pathlib
import subprocess
import sys
import tempfile

qemu, cli = sys.argv[1:]
prefix = "projects/move/"
origin = prefix + "src/helper.lxs"
target = prefix + "src/offset.lxs"
main = prefix + "src/main.lxs"
manifest = prefix + "move.lxp"
manifest_text = ('(project (name "move") (version "1.0.0") (entry "src/main.lxs")\n'
                 '  (sources ("src/helper.lxs" "src/main.lxs")) (dependencies nil) (modules nil)\n'
                 '  (profiles ((Debug interpreted) (Release interpreted))) (exports nil) (tests nil))\n')
head = "; keep π\r\n(defn base (x) (+ x 1))\r\n"
picked = "(defn offset (x) (+ (base x) 1))"
source = head + picked + "\n"
initial = {origin: source, main: "(offset 40)\n", manifest: manifest_text}
start = len(head.encode("utf-8"))
argument = json.dumps([origin, start, start + len(picked), "src/offset.lxs"])

def run(work, event, edited):
    # Open carries the outgoing entry buffer, not the target text.
    result = subprocess.run([qemu, cli, "studio-request", str(work),
                             "switch-project", "move", "",
                             "open", origin, initial[main],
                             event, argument, edited],
                            text=True, capture_output=True, timeout=90)
    assert result.returncode == 0, (result.returncode, result.stdout, result.stderr)
    lines = result.stdout.splitlines()
    assert len(lines) == 3, (result.stdout, result.stderr)
    return json.loads(lines[-1])

with tempfile.TemporaryDirectory() as tmp:
    work = pathlib.Path(tmp)
    (work / origin).parent.mkdir(parents=True)
    for path, contents in initial.items():
        (work / path).write_bytes(contents.encode())
    good = run(work, "move-entity-preview", source)
    assert good[0] is True and good[1][0] is True, good
    plan = good[1][1]
    assert plan[0] == "ok" and len(plan[1]) == 3, plan
    assert [row[1] for row in plan[1]] == [origin, manifest, target], plan
    updated_manifest = manifest_text.replace('"src/helper.lxs"', '"src/helper.lxs" "src/offset.lxs"', 1)
    assert plan[1] == [
        ["replace", origin, source, head[:-1]],
        ["replace", manifest, manifest_text, updated_manifest],
        ["create", target, picked + "\n"],
    ], plan
    # The loader inserts LF after each companion. The CRLF split must
    # reproduce the exact compiler input, even with a multibyte comment.
    assert plan[1][0][3] + "\n" + plan[1][2][2] == source, plan
    assert plan[2] == [[origin, source], [main, initial[main]]], plan
    unsaved = run(work, "move-entity-preview", source + "; unsaved")
    assert unsaved[0] is True and unsaved[1][0] is False and "Save" in unsaved[1][1], unsaved
    refusal = run(work, "move-entity-apply", source)
    assert refusal[0] is True and refusal[1][0] is False, refusal
    assert not (work / target).exists()
    (work / target).write_text("; occupied")
    occupied = run(work, "move-entity-preview", source)
    assert occupied[0] is True and occupied[1][0] is False and "target" in occupied[1][1], occupied
    assert (work / target).read_text() == "; occupied"
    for path, contents in initial.items():
        assert (work / path).read_bytes() == contents.encode(), path
print("PASS: native Move dispatcher previews exact saved files and refuses unsaved, occupied or Apply requests")
PYTHON
    exit 0
fi
if [[ ${1:-} == --production-extract-method ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-extract-method LINKED_STUDIO_CLI QEMU_AARCH64" >&2; exit 2; }
    python3 - "$(realpath -- "$3")" "$(realpath -- "$2")" <<'PYTHON'
import json
import pathlib
import subprocess
import sys
import tempfile

qemu, cli = sys.argv[1:]
manifest = '''(project (name "method") (version "1.0.0") (entry "src/main.lxs")
  (sources ("src/main.lxs")) (dependencies nil) (modules nil)
  (profiles ((Debug mixed) (Release interpreted))) (exports nil) (tests nil))
'''
source = ("; Héllo\r\n(defclass item () (key))\r\n(defgeneric rank (x y))\r\n"
          "(defmethod rank ((x item) (y item))\r\n"
          "  [+ (raw-slot x 'key) (raw-slot y 'key)])\r\n")
selected = "[+ (raw-slot x 'key) (raw-slot y 'key)]"
path = "projects/method/src/main.lxs"
manifest_path = "projects/method/method.lxp"

def run(*events, opened=source):
    args = [qemu, cli, "studio-request", str(work), "switch-project", "method", "",
            "open", path, opened]
    for event in events:
        args.extend(event)
    result = subprocess.run(args, text=True, capture_output=True, timeout=90)
    if result.returncode:
        raise AssertionError((result.returncode, result.stdout, result.stderr))
    lines = result.stdout.splitlines()
    assert len(lines) == len(events) + 2, lines
    return [json.loads(row) for row in lines[-len(events):]]

def compact(obj):
    return json.dumps(obj, separators=(",", ":"), ensure_ascii=False)

def fields(text):
    raw = text.encode("utf-8")
    first = raw.index(selected.encode())
    return compact([path, first, first + len(selected.encode()), "extract-rank"])

with tempfile.TemporaryDirectory() as tmp:
    work = pathlib.Path(tmp)
    root = work / path
    root.parent.mkdir(parents=True)
    (work / manifest_path).write_bytes(manifest.encode())
    root.write_bytes(source.encode())
    good, = run(("extract-method-preview", fields(source), source))
    assert good[0] is True and good[1][0] is True, good
    receipt, plan = good[1][1]
    assert receipt == [manifest_path, manifest, path, source], receipt
    assert plan[0] == "ok" and plan[1] == ["x", "y"], plan
    left, right = plan[2]
    first = source.encode().index(selected.encode())
    end = first + len(selected.encode())
    assert left == [end + 1, end + 1, "",
                    "\r\n\r\n(defgeneric extract-rank (x y))\r\n"
                    "(defmethod extract-rank ((x item) (y item))\r\n  " + selected + ")"], left
    assert right == [first, end, selected, "[extract-rank x y]"], right
    edited = "; unsaved\r\n" + source
    same, unsaved = run(("extract-method-lease", path, compact(receipt)),
                         ("extract-method-preview", fields(edited), edited))
    assert same == [True, [True, True]], same
    assert unsaved[0] is True and unsaved[1][0] is True, unsaved
    unsaved_lease, unsaved_plan = unsaved[1][1]
    shift = len("; unsaved\r\n".encode())
    assert unsaved_lease == receipt and root.read_bytes() == source.encode(), unsaved
    assert unsaved_plan[2][1][:2] == [first + shift, end + shift], unsaved
    modified = source.replace("  [+ ", "  (set raw-slot x)\r\n  [+ ")
    root.write_bytes(modified.encode())
    stale, unsafe = run(("extract-method-lease", path, compact(receipt)),
                        ("extract-method-preview", fields(modified), modified), opened=modified)
    assert stale[1][0] is False and "changed" in stale[1][1], stale
    assert unsafe[1][0] is False and "bindings" in unsafe[1][1], unsafe
    computed = source.replace("((x item) (y item))", "((x (factory)) (y item))")
    computed_reply, = run(("extract-method-preview", fields(computed), computed), opened=modified)
    assert computed_reply[0] is True and computed_reply[1][0] is False, computed_reply
print("PASS: linked Method preview, exact UTF-8/CRLF edits, unsaved buffer, stale lease and unsafe declaration refusals")
PYTHON
    exit
fi

if [[ ${1:-} == --production-extract-class ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-extract-class LINKED_STUDIO_CLI QEMU_AARCH64" >&2; exit 2; }
    python3 - "$(realpath -- "$3")" "$(realpath -- "$2")" <<'PYTHON'
import json
import pathlib
import subprocess
import sys
import tempfile

qemu, cli = sys.argv[1:]
manifest = '''(project (name "classify") (version "1.0.0") (entry "src/main.lxs")
  (sources ("src/main.lxs")) (dependencies nil) (modules nil)
  (profiles ((Debug mixed) (Release interpreted))) (exports nil) (tests nil))
'''
source = "; Héllo 👋\r\n(defn calculate (left right)\r\n  [+ left right])\r\n"
selected = "[+ left right]"
path = "projects/classify/src/main.lxs"
manifest_path = "projects/classify/classify.lxp"

def run(*events, opened=source):
    args = [qemu, cli, "studio-request", str(work), "switch-project", "classify", "", "open", path, opened]
    for event in events:
        args.extend(event)
    result = subprocess.run(args, text=True, capture_output=True, timeout=90)
    if result.returncode:
        raise AssertionError((result.returncode, result.stdout[-800:], result.stderr))
    lines = result.stdout.splitlines()
    assert len(lines) == len(events) + 2, lines[-5:]
    return [json.loads(row) for row in lines[-len(events):]]

def compact(obj):
    return json.dumps(obj, separators=(",", ":"), ensure_ascii=False)

def fields(text, class_name="SumRecord", operation="sum-result"):
    raw = text.encode("utf-8")
    first = raw.index(selected.encode())
    return compact([path, first, first + len(selected.encode()), class_name, operation])

def console(text):
    # Evaluate in a separate request workspace; switching panels can save the
    # current editor buffer in a Studio session that has an open project.
    with tempfile.TemporaryDirectory() as isolated:
        result = subprocess.run(
            [qemu, cli, "studio-request", isolated, "panel", "Console", "",
             "eval", "(do " + text + "\n(calculate 19 23))", ""],
            text=True, capture_output=True, timeout=90,
        )
        assert result.returncode == 0, (result.returncode, result.stdout[-800:], result.stderr)
        replies = [json.loads(row) for row in result.stdout.splitlines()]
        assert len(replies) == 2, replies
    def panels(node):
        if not isinstance(node, list):
            return []
        if len(node) >= 4 and node[0] == "console":
            return [node[3]]
        return sum((panels(child) for child in node), [])
    return panels(replies[-1])[-1].strip().splitlines()[-1]

with tempfile.TemporaryDirectory() as tmp:
    work = pathlib.Path(tmp)
    root = work / path
    root.parent.mkdir(parents=True)
    (work / manifest_path).write_bytes(manifest.encode())
    root.write_bytes(source.encode())
    good, = run(("extract-class-preview", fields(source), source))
    assert good[0] is True and good[1][0] is True, good
    receipt, plan = good[1][1]
    assert receipt == [manifest_path, manifest, path, source], receipt
    assert plan[0] == "ok" and plan[1] == ["left", "right"], plan
    replace, insert = plan[2]
    first = source.encode().index(selected.encode())
    end = first + len(selected.encode())
    assert replace == [first, end, selected, "[sum-result [new SumRecord left right]]"], replace
    assert insert[0] == insert[1] and insert[2] == "", insert
    assert insert[3].startswith("(defclass SumRecord () (left right))\r\n"), insert
    assert "(raw-slot extract-class-receiver 'left)" in insert[3], insert
    assert (insert[3].replace("\r\n", "")).find("\n") == -1, insert
    rewritten = source.encode()
    for lo,hi,before,after in sorted(plan[2],reverse=True):
        assert rewritten[lo:hi] == before.encode()
        rewritten=rewritten[:lo]+after.encode()+rewritten[hi:]
    assert console(rewritten.decode()) == console(source) == "42"
    assert root.read_bytes() == source.encode()
    edited = "; unsaved\r\n" + source
    same, unsaved = run(("extract-class-lease", path, compact(receipt)),
                         ("extract-class-preview", fields(edited), edited))
    assert same == [True, [True, True]], same
    assert unsaved[0] is True and unsaved[1][0] is True, unsaved
    unsaved_lease, unsaved_plan = unsaved[1][1]
    shift = len("; unsaved\r\n".encode())
    assert unsaved_lease == receipt and root.read_bytes() == source.encode(), unsaved
    assert unsaved_plan[2][0][:2] == [first + shift, end + shift], unsaved
    broken = source.replace("(left right)", "(left right new)")
    shadow, = run(("extract-class-preview", fields(broken), broken))
    assert shadow[1][0] is False and "constructor" in shadow[1][1], shadow
    collision, = run(("extract-class-preview", fields(source, "SumRecord", "calculate"), source))
    assert collision[1][0] is False and "fresh" in collision[1][1], collision
    modified = "; changed on disk\r\n" + source
    root.write_bytes(modified.encode())
    stale, = run(("extract-class-lease", path, compact(receipt)), opened=modified)
    assert stale[1][0] is False and "changed" in stale[1][1], stale
print("PASS: Extract Class result parity, Unicode/CRLF, unsaved preview, name and constructor refusal, and stale lease")
PYTHON
    exit
fi

if [[ ${1:-} == --production-joint-run ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-joint-run STATIC_LINKED_STUDIO_CLI QEMU_AARCH64" >&2; exit 2; }
    cli=$(realpath -- "$2")
    qemu=$(realpath -- "$3")
    [[ $(readelf -h "$cli" | awk '/Type:/ { print $2 }') == EXEC ]] ||
        { echo 'Joint Run trace needs a fixed-address static Studio CLI' >&2; exit 2; }
    if ! read -r address width < <(readelf -Ws "$cli" | awk '$8=="laxis_reader_studio_owner_joint_listing" && !found { print $2,$3; found=1 }') ||
            [[ ! $address =~ ^[[:xdigit:]]+$ || ! $width =~ ^[1-9][0-9]*$ ]]; then
        echo 'The linked Studio CLI lacks the private joint Run entry' >&2
        exit 1
    fi
    w=$(mktemp -d)
    trap 'rm -rf -- "$w"' EXIT
    capture="(let ((emit emit-event) (post after-ms))
        (restart-case (do (on-event 'fixture (fn (payload) (invoke-restart 'rescue payload)))
                          (post 1 (fn (due) (emit 'fixture (+ due 40))))
                          (advance-time-ms 1) 7)
            (rescue (value) (+ value 1))))"
    wrong="(let ((emit emit-event) (post after-ms))
        (restart-case (do (on-event 'fixture (fn (payload) (invoke-restart 'rescue)))
                          (post 1 (fn (due) (emit 'fixture due)))
                          (advance-time-ms 1) 7)
            (rescue (value) value)))"
    stock="(restart-case (do (after-ms 1 (fn (due) (invoke-restart 'rescue)))
                            (advance-time-ms 1) 7) (rescue () 41))"
    run=(-d in_asm -dfilter "0x${address}+${width}")
    timeout 90 "$qemu" "${run[@]}" -D "$w/joint.log" "$cli" studio-request "$w" \
        run-mode '' "$capture" run-mode '' "$wrong" run-mode '' "$capture" > "$w/joint.lxd"
    sed -n '1p' "$w/joint.lxd" | grep -Fq '\u000a42\u000a'
    sed -n '2p' "$w/joint.lxd" | grep -Fq 'incorrect restart argument count'
    sed -n '3p' "$w/joint.lxd" | grep -Fq '\u000a42\u000a'
    grep -Eq '^[[:space:]]*0x[[:xdigit:]]+:' "$w/joint.log"
    timeout 60 "$qemu" "${run[@]}" -D "$w/stock.log" "$cli" studio-request "$w" \
        run-mode '' "$stock" run-mode '' '(+ 42 1)' > "$w/stock.lxd"
    sed -n '1p' "$w/stock.lxd" | grep -Fq '\u000a41\u000a'
    sed -n '2p' "$w/stock.lxd" | grep -Fq '\u000a43\u000a'
    if grep -Eq '^[[:space:]]*0x[[:xdigit:]]+:' "$w/stock.log"; then
        echo 'Ordinary Studio Run entered the combined owner' >&2
        exit 1
    fi
    echo 'PASS: combined native Run enters the private session owner; stock Run does not'
    exit
fi

if [[ ${1:-} == --production-layout-preferences ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-layout-preferences LINKED_STUDIO_CLI QEMU_AARCH64" >&2; exit 2; }
    cli=$(realpath -- "$2")
    qemu=$(realpath -- "$3")
    w=$(mktemp -d)
    trap 'rm -rf -- "$w"' EXIT
    for mode in auto compact wide expanded legacy unknown; do
        for enabled in true false; do
            workspace="$w/$mode-$enabled"
            mkdir -p -- "$workspace/ide"
            printf '(lxd (kind layout-preferences) (name "layout-preferences") (payload (%s %s)))\n' \
                "$mode" "$enabled" > "$workspace/ide/layout-preferences.lxd"
            opposite=true
            if [[ $enabled == true ]]; then opposite=false; fi
            expected="$mode"
            if [[ $mode == unknown ]]; then expected=auto; fi
            timeout 30 "$qemu" "$cli" studio-request "$workspace" layout-status '' '' \
                keyboard-accessory '' '' layout-status '' '' > "$workspace/replies.lxd"
            mapfile -t reply < "$workspace/replies.lxd"
            [[ ${#reply[@]} == 3 && ${reply[0]} == *"override: $expected |"* ]]
            [[ ${reply[0]} == *",$enabled]]" && ${reply[2]} == *",$opposite]]" ]]
            grep -Fq -- "(payload ($expected $opposite))" "$workspace/ide/layout-preferences.lxd"
        done
    done
    form='(lxd (kind layout-preferences) (name "layout-preferences") (payload (wide false)))'
    for kind in absent empty extra truncated exactly too-big; do
        workspace="$w/$kind"
        mkdir -p -- "$workspace/ide"
        prefs="$workspace/ide/layout-preferences.lxd"
        expected=auto
        enabled=true
        case "$kind" in
            empty) : > "$prefs" ;;
            extra) printf '%s nil' "$form" > "$prefs" ;;
            truncated) printf '%s' "${form%?}" > "$prefs" ;;
            exactly) printf '%s%*s' "$form" "$((32768-${#form}))" '' > "$prefs"
                expected=wide; enabled=false ;;
            too-big) printf '%s%*s' "$form" "$((32769-${#form}))" '' > "$prefs" ;;
        esac
        timeout 30 "$qemu" "$cli" studio-request "$workspace" layout-status '' '' > "$workspace/replies.lxd"
        mapfile -t reply < "$workspace/replies.lxd"
        [[ ${#reply[@]} == 1 && ${reply[0]} == *"override: $expected |"* && ${reply[0]} == *",$enabled]]" ]]
    done
    mkdir -p "$w/projection/ide"
    stock="$(dirname "$studio")/layout.lxd"
    draft="$w/projection/ide/layout.lxd"
    active="$w/projection/ide/layout-active.lxd"
    cp -- "$stock" "$active"
    printf '(broken\n' > "$draft"
    timeout 30 "$qemu" "$cli" studio-request "$w/projection" file-command layout-apply '' \
        layout-status '' '' > "$w/layout-replies.lxd"
    grep -Fq 'Layout rejected: Expected one valid layout datum' "$w/layout-replies.lxd"
    cmp -- "$stock" "$active"
    printf '%s\n' '[lxd [kind layout] [name "empty"] [payload []]]' > "$draft"
    timeout 30 "$qemu" "$cli" studio-request "$w/projection" file-command layout-apply '' \
        layout-status '' '' > "$w/layout-replies.lxd"
    grep -Fq 'Layout rejected: Invalid layout document; see layout schema' "$w/layout-replies.lxd"
    cmp -- "$stock" "$active"
    cp -- "$stock" "$draft"
    timeout 30 "$qemu" "$cli" studio-request "$w/projection" file-command layout-apply '' \
        layout-status '' '' > "$w/layout-replies.lxd"
    grep -Fq 'Layout applied |' "$w/layout-replies.lxd"
    cmp -- "$stock" "$active"
    echo "PASS: native saved layout preferences, 32 KiB limit, checked application, and rejection without publication"
    exit 0
fi

if [[ ${1:-} == --production-wiki-catalogue ]]; then
    if (( $# != 3 )); then echo "Usage: $0 --production-wiki-catalogue LINKED_STUDIO_CLI QEMU_AARCH64" >&2; exit 2; fi
    cli=$(realpath -- "$2")
    qemu=$(realpath -- "$3")
    w=$(mktemp -d)
    trap 'rm -rf -- "$w"' EXIT
    mkdir -p "$w"/{first,second}/lib
    poison='not a Wiki catalogue; external file access must not override linked assets'
    for workspace in first second; do
        printf '%s\n' "$poison" > "$w/$workspace/lib/wiki-entries.lxd"
        printf '%s\n' "$poison" > "$w/$workspace/lib/wiki-terms.lxd"
    done
    cd "$w/first"
    timeout 30 "$qemu" "$cli" studio-request "$w/first" \
        wiki-search 'code as data' '' wiki-close '' '' \
        wiki-search delay '' wiki-markup '' '' wiki-topic force '' wiki-back '' '' \
        wiki-close '' '' > "$w/first.lxd"
    mapfile -t reply < "$w/first.lxd"
    [[ ${#reply[@]} == 7 ]]
    # These phrases come from the authoritative catalogue, not the reduced
    # compatibility literals in studio.lxs. Verify engine, views, and both
    # real regressions: the richer search and rendering again after Close.
    [[ ${reply[0]} == *'The second returns the structured form'* ]]
    [[ ${reply[1]} != *'The second returns the structured form'* ]]
    [[ ${reply[2]} == *'Use delay when producing a value is expensive'* ]]
    [[ ${reply[2]} == *'"wiki-topic","force"'* && ${reply[2]} == *'"wiki-markup"'* ]]
    [[ ${reply[3]} == *'`(force (delay (+ 2 3)))` returns 5.'* ]]
    [[ ${reply[4]} == *'Evaluates an ordinary promise on demand'* ]]
    [[ ${reply[5]} == *'Use delay when producing a value is expensive'* ]]
    [[ ${reply[2]} != "${reply[4]}" ]]
    [[ ${reply[6]} != *'Use delay when producing a value is expensive'* ]]
    cd "$w/second"
    timeout 30 "$qemu" "$cli" studio-request "$w/second" \
        wiki-back '' '' wiki-search 'lexical scope' '' > "$w/second.lxd"
    mapfile -t reply < "$w/second.lxd"
    [[ ${#reply[@]} == 2 && ${reply[0]} != *'Use delay when producing a value is expensive'* ]]
    [[ ${reply[1]} == *'A new lexical frame holds the local names'* ]]
    for workspace in first second; do
        grep -Fxq -- "$poison" "$w/$workspace/lib/wiki-entries.lxd"
        grep -Fxq -- "$poison" "$w/$workspace/lib/wiki-terms.lxd"
    done
    echo "PASS: authoritative linked Wiki catalogue, same-session navigation and isolated cold reload"
    exit 0
fi

if [[ ${1:-} == --emit-memory-owner-probe ]]; then
    (( $# == 3 )) || { echo 'Usage: --emit-memory-owner-probe LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY' >&2; exit 2; }
    fixture="$root/tests/studio-memory-owner.lxs"
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root"/integrated/managed/arm64-*.lxs "$fixture" > "$work/driver.lxs"
    "$2" call-task "$work/driver.lxs" memory-fixture-emit \
        "($(sed '/^; Fixture driver:/,$d' "$fixture"))" > "$3"
    test -s "$3"
    exit
fi
if [[ ${1:-} == --emit-watch-owner-probe ]]; then
    (( $# == 3 )) || { echo 'Usage: --emit-watch-owner-probe LAXIS_BOOTSTRAP OUTPUT_ASSEMBLY' >&2; exit 2; }
    fixture="$root/tests/studio-debug-watch-owner.lxs"
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    cat "$root"/integrated/managed/arm64-*.lxs "$fixture" > "$work/driver.lxs"
    "$2" call-task "$work/driver.lxs" emit-fixture \
        "($(sed '/^; Fixture driver:/,$d' "$fixture"))" > "$3"
    test -s "$3"
    exit
fi
if [[ ${1:-} == --production-console-assets ]]; then
    (( $# == 3 )) || { echo "Usage: $0 --production-console-assets LINKED_STUDIO_CLI QEMU_AARCH64" >&2; exit 2; }
    cli=$(realpath -- "$2")
    qemu=$(realpath -- "$3")
    python3 - "$qemu" "$cli" <<'PYTHON'
import json
import pathlib
import subprocess
import sys
import tempfile

qemu, cli = sys.argv[1:]
def consoles(model):
    if isinstance(model, list):
        if len(model) > 3 and model[0] == "console" and isinstance(model[3], str):
            yield model[3]
        else:
            for child in model:
                yield from consoles(child)
def run(work, *events):
    args = [qemu, cli, "studio-request", str(work)]
    for event in events:
        args.extend(event)
    result = subprocess.run(args, text=True, capture_output=True, timeout=90)
    assert result.returncode == 0, (result.returncode, result.stdout, result.stderr)
    replies = [json.loads(row) for row in result.stdout.splitlines()]
    assert len(replies) == len(events), replies
    return replies
def last(model):
    return [log.splitlines()[-1:] for log in consoles(model)]
def check(model, expected):
    assert [expected] in last(model), (expected, last(model), model)
def check_error(model, substring):
    assert any(line.lstrip().startswith("Error: ") and substring in line
               for log in consoles(model) for line in log.splitlines()), (substring, list(consoles(model)))
def choice(name):
    return ("switch-project", name, "")
def read(path):
    return f'(pixel (load-image "{path}") 0 0)'
def eval_source(source):
    return ("eval", source, "")
def eval_image(path):
    return eval_source(read(path))
def make_project(work, name, pixel):
    root = work / "projects" / name
    (root / "src").mkdir(parents=True)
    (root / "assets").mkdir()
    (root / "src" / "main.lxs").write_text("(* 6 7)\n")
    (root / (name+".lxp")).write_text(f'''(project (name "{name}") (version "1.0.0") (entry "src/main.lxs")
       (sources ("src/main.lxs")) (dependencies nil) (modules nil)
       (profiles ((Debug mixed) (Release interpreted))) (exports nil) (tests nil))
    ''')
    (root / "assets" / "rgb.ppm").write_bytes(b"P6\n1 1\n255\n"+bytes(pixel))
with tempfile.TemporaryDirectory() as temp:
    root = pathlib.Path(temp)
    work = root / "workspace"
    make_project(work, "pixels", [1,2,3])
    make_project(work, "second", [4,5,6])
    outside = root / "outside.ppm"
    outside.write_bytes(b"P6\n1 1\n255\n"+bytes([242,233,224]))
    (work / "projects/pixels/assets/external.ppm").symlink_to(outside)
    main = "projects/pixels/assets/rgb.ppm"
    other = "projects/second/assets/rgb.ppm"
    panel = ("panel", "Console", "")
    joint = "(let ((emit emit-event) (post after-ms)) (restart-case (do (on-event 'fixture (fn (payload) (invoke-restart 'rescue payload))) (post 1 (fn (due) (emit 'fixture (+ due 40)))) (advance-time-ms 1) 0) (rescue (value) (+ value 1))))"
    mixed_allowed_only_for_scalar = "(do (parallel-limit 2) (parallel (+ 19 23) (* 6 7)))"
    r = run(work, choice("pixels"), panel, eval_image(main), eval_image(other),
            eval_image("projects/pixels/assets/../assets/rgb.ppm"),
            eval_image("projects/pixels/assets/external.ppm"), eval_image(main))
    check(r[2], "66051")
    check_error(r[3], "not a PPM asset in the active project")
    check_error(r[4], "not a PPM asset in the active project")
    check_error(r[5], "Could not read the project image asset")
    check(r[6], "66051")
    r = run(work, choice("pixels"), panel, eval_image(main), choice("second"), panel,
            eval_image(main), eval_image(other))
    check(r[2], "66051")
    check_error(r[5], "not a PPM asset in the active project")
    check(r[6], "263430")
    r = run(work, choice("pixels"), panel, eval_image(main),
            ("run-mixed", "", read(main)), ("run-mixed", "", mixed_allowed_only_for_scalar),
            ("run-mode", "", joint))
    check(r[2], "66051")
    check_error(r[3], "file capability not granted: load-image")
    check(r[4], "(42 42)")
    check(r[5], "42")
print("PASS: native scoped PPM load, denial/recovery, project switch, isolated Mixed and native joint Run")
PYTHON
    exit 0
fi

if [[ ${1:-} == --production-cli ]]; then
    if (( $# != 3 )); then echo "Usage: $0 --production-cli LINKED_STUDIO_CLI QEMU_AARCH64" >&2; exit 2; fi
    cli=$(realpath -- "$2")
    qemu=$(realpath -- "$3")
    w=$(mktemp -d)
    trap 'rm -rf -- "$w"' EXIT
    mkdir -p "$w/projects/cli/src" "$w/projects/cli/tests"
    cat > "$w/projects/cli/cli.lxp" <<'LXS'
(project (name "cli") (version "1.0.0") (entry "src/main.lxs")
  (sources ("src/main.lxs")) (dependencies nil) (modules nil)
  (profiles ((Debug mixed) (Release interpreted))) (exports nil) (tests ("tests/core.lxs")))
LXS
    printf '%s\n' '(* 6 7)' > "$w/projects/cli/src/main.lxs"
    printf '%s\n' '(assert-equal 42 (* 6 7))' > "$w/projects/cli/tests/core.lxs"
    printf '%s\n' '(text+ "mixed " "interpreter")' > "$w/projects/cli/src/mixed.lxs"
    timeout 90 "$qemu" "$cli" studio-request "$w" panel Console '' \
        eval '(try (canvas 0 1) (catch error c (ex-message c)))' '' \
        eval '(do (def cv (canvas 2 2)) (draw-pixel cv 1 1 (rgb 1 2 3)) (pixel cv 1 1))' '' \
        eval '(* 6 8)' '' > "$w/canvas-conditions.out"
    python3 - "$w/canvas-conditions.out" <<'PYTHON'
import json
from pathlib import Path
import sys
def consoles(item):
    if isinstance(item, list):
        if len(item) > 3 and item[0] == "console" and isinstance(item[3], str):
            yield item[3]
        else:
            for child in item:
                yield from consoles(child)
models = [json.loads(row) for row in Path(sys.argv[1]).read_text().splitlines()]
expected = ['"canvas dimensions must be 1..4096"', "66051", "48"]
assert len(models) == len(expected) + 1, models
for model, result in zip(models[1:], expected):
    assert any(log.splitlines()[-1:] == [result] for log in consoles(model)), model
PYTHON
    echo "PASS: Canvas range error is catchable and Console survives in the same owner"
    task() { timeout 30 "$qemu" "$cli" ide-task "$w" "$studio" cli "$@"; }
    task build '' Debug > "$w/build.out"
    test -f "$w/build-asm/projects/cli/src/main.lxs/module.S"
    task test '' Debug > "$w/test.out"
    grep -Fxq '1 native assertions passed' "$w/test.out"
    task clean '' Debug > "$w/clean.out"
    test ! -e "$w/build-asm/projects/cli/src/main.lxs/module.S"
    task run src/main.lxs Debug > "$w/run.out"
    grep -Fxq 42 "$w/run.out"
    task log '' Debug > "$w/log.out"
    cmp -- "$w/run.out" "$w/log.out"
    task run-mixed src/mixed.lxs Debug > "$w/mixed.out"
    grep -Fxq '"mixed interpreter"' "$w/mixed.out"
    status=0
    task run src/mixed.lxs Debug > "$w/reject.out" || status=$?
    test "$status" -eq 1
    grep -Fxq 'FAIL TASK' "$w/reject.out"
    restart_source="(let ((x 12)) (restart-case (invoke-restart 'retry (+ x 5)) (retry (n) (* n 2))))"
    printf '%s\n' "$restart_source" > "$w/projects/cli/src/restart.lxs"
    task run src/restart.lxs Debug > "$w/restart-task.out"
    grep -Fxq 34 "$w/restart-task.out"
    timeout 30 "$qemu" "$cli" studio-request "$w" run-mode '' "$restart_source" > "$w/restart-editor.out"
    python3 - "$w/restart-editor.out" <<'PYTHON'
import json
from pathlib import Path
import sys
def strings(item):
    if isinstance(item, str):
        yield item
    elif isinstance(item, list):
        for child in item:
            yield from strings(child)
result = [part for line in Path(sys.argv[1]).read_text().splitlines()
          for part in strings(json.loads(line))]
assert any("\n34\n" in part for part in result), result
PYTHON
    for name in quoted private; do
        if [[ $name == quoted ]]; then
            printf "'%s\n" "$restart_source" > "$w/projects/cli/src/$name.lxs"
        else
            printf '%s\n' '(restart-case (studio-run-owned-restart-listing "raw") (retry () 0))' \
                > "$w/projects/cli/src/$name.lxs"
        fi
        status=0
        task run "src/$name.lxs" Debug > "$w/$name.out" || status=$?
        test "$status" -eq 1
        grep -Fxq 'FAIL TASK' "$w/$name.out"
        ! grep -Fxq 34 "$w/$name.out"
    done
    echo "PASS: editor Run and project task Run activate closed native restarts and reject raw/quoted forms"
    error_source=$(printf '(+ 1 1)\r\n"é"   (error "row-check")')
    timeout 30 "$qemu" "$cli" studio-request "$w" run-mixed '' "$error_source" > "$w/mixed-location.out"
    grep -Fq 'Error: row-check' "$w/mixed-location.out"
    grep -Fq 'While evaluating a top-level form at input line 2, byte column 8.' "$w/mixed-location.out"
    invalid_source=$(printf '(+ 1 1)\n  (')
    timeout 30 "$qemu" "$cli" studio-request "$w" run-mixed '' "$invalid_source" > "$w/mixed-no-location.out"
    ! grep -Fq 'While evaluating a top-level form' "$w/mixed-no-location.out"
    echo "PASS: Mixed Run reports original input line and UTF-8 byte column without labelling parse failures"
    worker_mixed="(do (def seen 0) (every-ms 2 (fn (due) (set seen (+ seen due)))) (on-event 'pulse (fn (x) (+ x seen))) (list (run-for-ms 5) (clock-ms) seen (emit-event 'pulse 10)))"
    timeout 90 "$qemu" "$cli" studio-request "$w" run-mixed '' "$worker_mixed" \
        run-mixed '' '(do (parallel-limit 2) (parallel (+ 19 23) (* 6 7)))' \
        run-mixed '' '(do (parallel-limit 2) (parallel (clock-ms) (+ 1 1)))' \
        run-mixed '' '(do (parallel-limit 2) (parallel (after-ms 2 (fn (due) due)) (+ 1 1)))' \
        run-mixed '' "(do (parallel-limit 2) (parallel (emit-event 'pulse 1) (+ 1 1)))" \
        run-mixed '' '(clock-ms)' > "$w/mixed-worker-services.out"
    python3 - "$w/mixed-worker-services.out" <<'PYTHON'
import json
from pathlib import Path
import sys
def strings(value):
    if isinstance(value, str):
        yield value
    elif isinstance(value, list):
        for child in value:
            yield from strings(child)
models = [list(strings(json.loads(row))) for row in Path(sys.argv[1]).read_text().splitlines()]
expected = ('(2 5 6 (16))', '(42 42)', 'Error: clock unavailable inside parallel branch',
            'Error: timers are not allowed in parallel branches',
            'Error: events are not allowed in parallel branches', '0')
assert len(models) == len(expected), models
for model, result in zip(models, expected):
    assert any(value == result or value.startswith(result + "\n") for value in model), model
PYTHON
    echo "PASS: Mixed Run owns its wall clock, and private parallel branches cannot use timers or events"

    debug_source=$(printf '; comment\r\n(def debug-probe 11)\r\n"é"   (error "debug-location")')
    replacement='(error "changed-editor-not-snapshot")'
    timeout 90 "$qemu" "$cli" studio-request "$w" debug-start '' "$debug_source" \
        debug-step '' "$replacement" debug-watch debug-probe "$replacement" \
        debug-step '' "$replacement" debug-step '' "$replacement" \
        debug-start '' '(' debug-step '' "$replacement" > "$w/debug-origin.out"
    sed -n '3p' "$w/debug-origin.out" | grep -Fq 'debug-probe = 11'
    sed -n '5p' "$w/debug-origin.out" | grep -Fq 'Debug snapshot line 3, byte column 8.'
    sed -n '5p' "$w/debug-origin.out" | grep -Fq 'Error: debug-location'
    sed -n '6p' "$w/debug-origin.out" | grep -Fq 'debug-probe = No debug session'
    ! sed -n '6,7p' "$w/debug-origin.out" | grep -Fq 'Debug snapshot line 3, byte column 8.'
    ! grep -Fq '=> Error: changed-editor-not-snapshot' "$w/debug-origin.out"
    echo "PASS: Debug reports the original snapshot location and clears stale Watch on failed Start"

    watch_source=$'(def watch-scope 41)\nwatch-scope\nwatch-scope'
    timeout 90 "$qemu" "$cli" studio-request "$w" debug-start '' "$watch_source" \
        debug-step '' "$watch_source" debug-watch missing-watch-name "$watch_source" \
        debug-watch '(set watch-scope 999)' "$watch_source" \
        debug-watch '  watch-scope ; name only' "$watch_source" \
        debug-step '' "$watch_source" > "$w/debug-watch.out"
    sed -n '3p' "$w/debug-watch.out" | grep -Fq 'missing-watch-name = Unavailable in this frame'
    sed -n '4p' "$w/debug-watch.out" | grep -Fq '(set watch-scope 999) = Watch must be a variable name'
    sed -n '5p' "$w/debug-watch.out" | grep -Fq 'watch-scope ; name only = 41'
    sed -n '6p' "$w/debug-watch.out" | grep -Fq '=> 41'
    ! grep -Fq '=> 999' "$w/debug-watch.out"
    echo "PASS: Debug Watch reads an existing frame name, rejects expressions, and does not change the debugged value"
    register="(do (def seen 0) (every-ms 2 (fn (due) (set seen (+ seen due)))) (on-event 'pulse (fn (x) (+ x seen))) (clock-ms))"
    tick="(list (advance-time-ms 5) (clock-ms) seen (emit-event 'pulse 10))"
    wall="(do (cancel-timer 1) (after-ms 4 (fn (due) (set seen (+ seen due)))) (list (run-for-ms 20) (clock-ms) seen))"
    timeout 90 "$qemu" "$cli" studio-request "$w" panel Console '' \
        eval "$register" '' eval "$tick" '' eval "$wall" '' > "$w/interpreter-wall.out"
    python3 - "$w/interpreter-wall.out" <<'PYTHON'
import json
from pathlib import Path
import sys
def consoles(item):
    if isinstance(item, list):
        if len(item) > 3 and item[0] == "console" and isinstance(item[3], str):
            yield item[3]
        else:
            for child in item:
                yield from consoles(child)
models = [json.loads(row) for row in Path(sys.argv[1]).read_text().splitlines()]
assert len(models) == 4, models
for model, expected in zip(models[1:], ("0", "(2 5 6 (16))", "(1 25 15)")):
    assert any(value.rstrip().splitlines()[-1] == expected
               for value in consoles(model) if value.strip()), model
PYTHON
    echo "PASS: Console persists LAXIS timers/events and waits using the private relative wall clock"
    for ms in 5 6; do
        virtual_timer="(let ((x 2)) (after-ms 2 (fn (due) (after-ms (+ x due) (fn (next) next)))) (advance-time-ms $ms))"
        if [[ $ms == 5 ]]; then expected=1; else expected=2; fi
        printf '%s\n' "$virtual_timer" > "$w/projects/cli/src/virtual-timer.lxs"
        task run src/virtual-timer.lxs Debug > "$w/timer-task.out"
        grep -Fxq "$expected" "$w/timer-task.out"
        timeout 30 "$qemu" "$cli" studio-request "$w" run-mode '' "$virtual_timer" > "$w/timer-editor.out"
        python3 - "$w/timer-editor.out" "$expected" <<'PYTHON'
import json
from pathlib import Path
import sys
def strings(item):
    if isinstance(item, str):
        yield item
    elif isinstance(item, list):
        for child in item:
            yield from strings(child)
result = [part for line in Path(sys.argv[1]).read_text().splitlines()
          for part in strings(json.loads(line))]
assert any("\n"+sys.argv[2]+"\n" in part for part in result), result
PYTHON
    done
    periodic_source='(let ((id (every-ms 2 (fn (due) (clock-ms))))) (let ((n (advance-time-ms 6))) (cancel-timer id) (+ (* n 100) (clock-ms))))'
    printf '%s\n' "$periodic_source" > "$w/projects/cli/src/periodic-timer.lxs"
    task run src/periodic-timer.lxs Debug > "$w/periodic-task.out"
    grep -Fxq '306' "$w/periodic-task.out"
    timeout 30 "$qemu" "$cli" studio-request "$w" run-mode '' "$periodic_source" > "$w/periodic-editor.out"
    python3 - "$w/periodic-editor.out" <<'PYTHON'
import json
from pathlib import Path
import sys
def strings(item):
    if isinstance(item, str):
        yield item
    elif isinstance(item, list):
        for child in item:
            yield from strings(child)
result = [part for line in Path(sys.argv[1]).read_text().splitlines()
          for part in strings(json.loads(line))]
assert any("\n306\n" in part for part in result), result
PYTHON
    event_source="(do (on-event 'tick (fn (x) (do (off-event 2) (on-event 'tick (fn (y) (+ y 10))) (+ x 1)))) (on-event 'tick (fn (x) (+ x 100))) (list (emit-event 'tick 2) (emit-event 'tick 3)))"
    printf '%s\n' "$event_source" > "$w/projects/cli/src/owned-event.lxs"
    task run src/owned-event.lxs Debug > "$w/event-task.out"
    grep -Fxq '((3) (4 13))' "$w/event-task.out"
    printf '%s\n' '(off-event 1)' > "$w/projects/cli/src/owned-event-bool.lxs"
    task run src/owned-event-bool.lxs Debug > "$w/event-task-bool.out"
    grep -Fxq false "$w/event-task-bool.out"
    timeout 30 "$qemu" "$cli" studio-request "$w" run-mode '' "$event_source" > "$w/event-editor.out"
    python3 - "$w/event-editor.out" <<'PYTHON'
import json
from pathlib import Path
import sys
def strings(item):
    if isinstance(item, str):
        yield item
    elif isinstance(item, list):
        for child in item:
            yield from strings(child)
result = [part for line in Path(sys.argv[1]).read_text().splitlines()
          for part in strings(json.loads(line))]
assert any("\n((3) (4 13))\n" in part for part in result), result
PYTHON
    # Exercise the actual authenticated editor and CLI producers without
    # synthetically adding a restart or mentioning the opposite service.
    for service in timer event; do
        if [[ $service == timer ]]; then
            operation='(after-ms 1000 callback)'
        else
            operation="(on-event 'pulse callback)"
        fi
        wide_source="(let ((callback (fn (x) x)) (id 0)) (loop (< id 65) (set id $operation)) id)"
        for variant in plain restart; do
            source="$wide_source"
            if [[ $variant == restart ]]; then
                source="(restart-case (let ((id $source)) (invoke-restart 'retry id)) (retry (id) id))"
            fi
            stem="$service-wide-$variant"
            printf '%s\n' "$source" > "$w/projects/cli/src/$stem.lxs"
            task run "src/$stem.lxs" Debug > "$w/$stem-task.lxd"
            grep -Fxq 65 "$w/$stem-task.lxd"
            timeout 30 "$qemu" "$cli" studio-request "$w" run-mode '' "$source" \
                run-mode '' '(+ 20 22)' > "$w/$stem-editor.lxd"
            mapfile -t replies < "$w/$stem-editor.lxd"
            [[ ${#replies[@]} == 2 &&
                ${replies[0]} == '[true,'*'\n65\n'* &&
                ${replies[1]} == '[true,'*'\n42\n'* ]]
        done
    done
    echo "PASS: authenticated editor and CLI Run admit 65 timers and 65 subscriptions with or without a restart; same session recovers"
    # Closed, sealed Editor Run must present the operation-specific conditions,
    # without depending on additional literal or alias lowering.
    while IFS='|' read -r source message; do
        timeout 30 "$qemu" "$cli" studio-request "$w" run-mode '' "$source" > "$w/event-error.out"
        grep -Fq "$message" "$w/event-error.out"
    done <<'EVENT_ERRORS'
(emit-event false 41)|expected symbol
(off-event false)|expected integer
(on-event 'tick 42)|expected event callback
(do (on-event 'tick (fn (x y) y)) (emit-event 'tick 41))|incorrect argument count
EVENT_ERRORS
    wall_source='(let ((x 2)) (after-ms 2 (fn (due) (after-ms (+ x due) (fn (next) next)))) (let ((count (run-for-ms 20))) (+ (* count 100) (clock-ms))))'
    printf '%s\n' "$wall_source" > "$w/projects/cli/src/owned-wall.lxs"
    task run src/owned-wall.lxs Debug > "$w/wall-task.out"
    grep -Fxq '220' "$w/wall-task.out"
    timeout 30 "$qemu" "$cli" studio-request "$w" run-mode '' "$wall_source" > "$w/wall-editor.out"
    python3 - "$w/wall-editor.out" <<'PYTHON'
import json
from pathlib import Path
import sys
def consoles(item):
    if isinstance(item, list):
        if len(item) > 3 and item[0] == "console" and isinstance(item[3], str):
            yield item[3]
        else:
            for child in item:
                yield from consoles(child)
model = json.loads(Path(sys.argv[1]).read_text().splitlines()[-1])
assert any("\n220\n" in text for text in consoles(model)), model
PYTHON
    combined_source="(let ((extra 1)) (on-event 'from-timer (fn (v) (do (off-event 1) (cancel-timer 2) (after-ms (+ extra v) (fn (when) when))))) (after-ms 2 (fn (due) (emit-event 'from-timer due))) (after-ms 3 (fn (due) due)) (list (advance-time-ms 2) (advance-time-ms 3) (clock-ms) (cancel-timer 2) (emit-event 'from-timer 2)))"
    printf '%s\n' "$combined_source" > "$w/projects/cli/src/owned-combined.lxs"
    task run src/owned-combined.lxs Debug > "$w/combined-task.out"
    grep -Fxq '(1 1 5 false ())' "$w/combined-task.out"
    timeout 30 "$qemu" "$cli" studio-request "$w" run-mode '' "$combined_source" > "$w/combined-editor.out"
    python3 - "$w/combined-editor.out" <<'PYTHON'
import json
from pathlib import Path
import sys
def consoles(item):
    if isinstance(item, list):
        if len(item) > 3 and item[0] == "console" and isinstance(item[3], str):
            yield item[3]
        else:
            for child in item:
                yield from consoles(child)
model = json.loads(Path(sys.argv[1]).read_text().splitlines()[-1])
assert any("\n(1 1 5 false ())\n" in text for text in consoles(model)), model
PYTHON
    decision_source="(do (on-event 'tick (fn (x) x)) (after-ms 2 (fn (due) (emit-event 'tick due))) (advance-time-ms 2) (if (cancel-timer 1) 7 (if true 115 8)))"
    printf '%s\n' "$decision_source" > "$w/projects/cli/src/owned-decision.lxs"
    task run src/owned-decision.lxs Debug > "$w/owned-decision.out"
    grep -Fxq '115' "$w/owned-decision.out"
    for name in invalid-wall wrong-event-arity wrong-event-topic nested-event-limit cross-callback-arity nested-timer-from-event; do
        case "$name" in
            invalid-wall) source='(run-for-ms -1)';;
            wrong-event-arity) source="(do (on-event 'tick (fn (x y) y)) (emit-event 'tick 1))";;
            wrong-event-topic) source="(emit-event 1 1)";;
            cross-callback-arity) source="(do (on-event 'tick (fn (x y) y)) (after-ms 2 (fn (due) (emit-event 'tick due))) (advance-time-ms 5))";;
            nested-timer-from-event) source="(do (on-event 'tick (fn (x) (advance-time-ms 1))) (after-ms 2 (fn (due) (emit-event 'tick due))) (advance-time-ms 5))";;
            nested-event-limit) source="(do (on-event 'deep (fn (x) (emit-event 'deep x))) (emit-event 'deep 1))";;
        esac
        printf '%s\n' "$source" > "$w/projects/cli/src/$name.lxs"
        status=0
        task run "src/$name.lxs" Debug > "$w/$name.out" || status=$?
        test "$status" -eq 1
        grep -Fxq 'FAIL TASK' "$w/$name.out"
    done
    task run src/owned-combined.lxs Debug > "$w/combined-fresh.out"
    grep -Fxq '(1 1 5 false ())' "$w/combined-fresh.out"
    echo "PASS: Native Run owns timer/event cross-callbacks together, rejects nested advancement and protects restart ownership"
    timer_restart="(restart-case (do (after-ms 1 (fn (due) (invoke-restart 'rescue))) (advance-time-ms 1) 7) (rescue () 42))"
    timeout 40 "$qemu" "$cli" studio-request "$w" run-mode '' "$timer_restart" \
        run-mode '' '(do (after-ms 1 (fn (due) due)) (list (advance-time-ms 1) (clock-ms)))' \
        > "$w/timer-restart-run.out"
    sed -n '1p' "$w/timer-restart-run.out" | grep -Fq '\u000a42\u000a'
    sed -n '2p' "$w/timer-restart-run.out" | grep -Fq '(1 1)'
    timeout 30 "$qemu" "$cli" studio-request "$w" panel Console '' eval "$timer_restart" '' \
        > "$w/timer-restart-console.out"
    grep -Fq '\u000a42\u000a' "$w/timer-restart-console.out"
    timeout 30 "$qemu" "$cli" studio-request "$w" compile "$timer_restart" '' \
        > "$w/timer-restart-compile.out"
    grep -Fq 'LAXIS unlinked boxed restart and timer assembly' "$w/timer-restart-compile.out"
    echo "PASS: a native timer callback invokes the active restart; the next run has a clean child"
    event_restart="(restart-case (do (on-event 'fixture (fn (value) (invoke-restart 'rescue value))) (emit-event 'fixture 40) 7) (rescue (x) (+ x 2)))"
    event_restart_failure='(restart-case (do (on-event (quote failure-fixture) (fn (value) (error "restart-event-callback-failed"))) (emit-event (quote failure-fixture) 40)) (rescue () 42))'
    event_restart_clean="(restart-case (emit-event 'fixture 40) (rescue () 42))"
    timeout 50 "$qemu" "$cli" studio-request "$w" run-mode '' "$event_restart" \
        run-mode '' "$event_restart_failure" run-mode '' "$event_restart_clean" \
        > "$w/event-restart-run.out"
    sed -n '1p' "$w/event-restart-run.out" | grep -Fq '\u000a42\u000a'
    sed -n '2p' "$w/event-restart-run.out" | grep -Fq 'restart-event-callback-failed'
    sed -n '3p' "$w/event-restart-run.out" | grep -Fq '\u000a()\u000a'
    timeout 30 "$qemu" "$cli" studio-request "$w" panel Console '' eval "$event_restart" '' \
        eval "$event_restart_failure" '' > "$w/event-restart-console.out"
    grep -Fq '\u000a42\u000a' "$w/event-restart-console.out"
    grep -Fq 'Error: restart-event-callback-failed' "$w/event-restart-console.out"
    timeout 30 "$qemu" "$cli" studio-request "$w" compile "$event_restart" '' \
        > "$w/event-restart-compile.out"
    grep -Fq 'LAXIS unlinked boxed restart and event assembly' "$w/event-restart-compile.out"
    echo "PASS: a native event callback invokes the active restart; callback failures and fresh children are isolated"
    scheduler_restart="(restart-case (do (on-event 'relay (fn (value) (invoke-restart 'rescue value))) (after-ms 1 (fn (due) (emit-event 'relay due))) (advance-time-ms 1) 7) (rescue (due) (+ due 41)))"
    scheduler_failure='(restart-case (do (on-event (quote failed-relay) (fn (value) (error "restart-scheduler-callback-failed"))) (after-ms 1 (fn (due) (emit-event (quote failed-relay) due))) (advance-time-ms 1)) (rescue () 42))'
    scheduler_clean="(restart-case (list (clock-ms) (emit-event 'relay 40)) (rescue () 42))"
    timeout 50 "$qemu" "$cli" studio-request "$w" run-mode '' "$scheduler_restart" \
        run-mode '' "$scheduler_failure" run-mode '' "$scheduler_clean" \
        > "$w/scheduler-restart-run.out"
    sed -n '1p' "$w/scheduler-restart-run.out" | grep -Fq '\u000a42\u000a'
    sed -n '2p' "$w/scheduler-restart-run.out" | grep -Fq 'restart-scheduler-callback-failed'
    sed -n '3p' "$w/scheduler-restart-run.out" | grep -Fq '\u000a(0 ())\u000a'
    timeout 30 "$qemu" "$cli" studio-request "$w" panel Console '' eval "$scheduler_restart" '' \
        eval "$scheduler_failure" '' > "$w/scheduler-restart-console.out"
    grep -Fq '\u000a42\u000a' "$w/scheduler-restart-console.out"
    grep -Fq 'Error: restart-scheduler-callback-failed' "$w/scheduler-restart-console.out"
    timeout 30 "$qemu" "$cli" studio-request "$w" compile "$scheduler_restart" '' \
        > "$w/scheduler-restart-compile.out"
    grep -Fq 'LAXIS unlinked boxed restart, timer and event assembly' "$w/scheduler-restart-compile.out"
    echo "PASS: the native timer-to-event-to-restart chain preserves callbacks, errors and fresh children"
    # A terminating native loop produces a same-arena unit value before the
    # final result; it must not be rejected by the closed import verifier.
    timer_loop='(let ((n 0) (cb (fn (x) x))) (loop (< n 64) (after-ms 1 cb) (set n (+ n 1))) (list n (advance-time-ms 1)))'
    event_loop="(let ((n 0) (cb (fn (x) x))) (loop (< n 64) (on-event 'fixture cb) (set n (+ n 1))) (list n (off-event n)))"
    timeout 35 "$qemu" "$cli" studio-request "$w" run-mode '' "$timer_loop" \
        run-mode '' "$event_loop" > "$w/owned-service-loops.out"
    sed -n '1p' "$w/owned-service-loops.out" | grep -Fq '(64 64)'
    sed -n '2p' "$w/owned-service-loops.out" | grep -Fq '(64 true)'
    echo "PASS: native timer and event loops use their own immutable unit value"
    # Both real front doors must accept shared mutable lexical captures.
    # Run starts an independent child; Console retains its interpreter owner.
    for capture in unsubscribe periodic conditional-periodic; do
        case "$capture" in
            unsubscribe)
                program="(let ((later 0)) (on-event 'cut (fn (v) (off-event later) (on-event 'cut (fn (x) 99)) v)) (set later (on-event 'cut (fn (v) 98))) (list (emit-event 'cut 4) (emit-event 'cut 5) (off-event later)))"
                expected='((4) (5 99) false)';;
            periodic)
                program="(let ((pid 0)) (set pid (every-ms 2 (fn (due) (cancel-timer pid)))) (list (advance-time-ms 8) (clock-ms) (cancel-timer pid)))"
                expected='(1 8 false)';;
            conditional-periodic)
                program="(let ((pid 0) (seen 0)) (set pid (every-ms 2 (fn (due) (set seen (+ seen due)) (if (= due 4) (cancel-timer pid) true)))) (after-ms 2 (fn (due) (set seen (+ seen 10)))) (list (advance-time-ms 8) (clock-ms) seen (cancel-timer pid)))"
                expected='(3 8 16 false)';;
        esac
        timeout 30 "$qemu" "$cli" studio-request "$w" run-mode '' "$program" > "$w/capture-$capture-run.out"
        timeout 30 "$qemu" "$cli" studio-request "$w" panel Console '' eval "$program" '' > "$w/capture-$capture-console.out"
        grep -Fq -- "$expected" "$w/capture-$capture-run.out"
        grep -Fq -- "$expected" "$w/capture-$capture-console.out"
    done
    for compare in '<' '>'; do
        program="(do (every-ms 2 (fn (due) ($compare due 4))) (list (advance-time-ms 8) (clock-ms)))"
        timeout 30 "$qemu" "$cli" studio-request "$w" run-mode '' "$program" > "$w/capture-compare.out"
        grep -Fq '(4 8)' "$w/capture-compare.out"
    done
    guarded_slot="(do (after-ms 1 (fn (due) due)) (raw-slot 1 'value))"
    timeout 30 "$qemu" "$cli" studio-request "$w" run-mode '' "$guarded_slot" > "$w/capture-restricted-import.out"
    grep -Fq 'Native Run rejected an unsupported virtual timer form or runtime dependency.' "$w/capture-restricted-import.out"
    echo "PASS: Console and Native Run share language behavior for captured set, recurring cancellation and ordered unsubscribe"
    for callback in timer event; do
        message="$callback-owned-error"
        if [[ $callback == timer ]]; then
            printf -v program '(do (after-ms 1 (fn (due) (error "%s"))) (advance-time-ms 1))' "$message"
        else
            printf -v program '(do (on-event (quote fixture) (fn (value) (error "%s"))) (emit-event (quote fixture) 42))' "$message"
        fi
        timeout 40 "$qemu" "$cli" studio-request "$w" run-mode '' "$program" \
            run-mode '' '(do (after-ms 1 (fn (due) due)) (list (advance-time-ms 1) (clock-ms)))' \
            > "$w/callback-error-run.out"
        sed -n '1p' "$w/callback-error-run.out" | grep -Fq -- "$message"
        ! sed -n '1p' "$w/callback-error-run.out" | grep -Fq 'unsupported virtual timer'
        sed -n '2p' "$w/callback-error-run.out" | grep -Fq '(1 1)'
        timeout 30 "$qemu" "$cli" studio-request "$w" panel Console '' eval "$program" '' \
            > "$w/callback-error-console.out"
        grep -Fq -- "Error: $message" "$w/callback-error-console.out"
    done
    echo "PASS: intentional callback condition messages reach both Studio front doors; a new native child remains usable"
    alias_source="(let ((subscribe on-event) (unsubscribe off-event) (publish emit-event) (once after-ms) (every every-ms) (cancel cancel-timer) (advance advance-time-ms) (wait run-for-ms) (now clock-ms)) (let ((id (apply subscribe 'pulse (list (fn (payload) (+ payload 2))))) (periodic (every 1 (fn (due) due)))) (once 2 (fn (due) (publish 'pulse due))) (let ((ticks (funcall advance 2)) (results (apply publish (list 'pulse 40)))) (cancel periodic) (wait 1) (unsubscribe id) (list ticks (now) results (publish 'pulse 99)))))"
    printf '%s\n' "$alias_source" > "$w/projects/cli/src/service-aliases.lxs"
    task run src/service-aliases.lxs Debug > "$w/service-alias-task.out"
    grep -Fxq '(3 3 (42) ())' "$w/service-alias-task.out"
    timeout 30 "$qemu" "$cli" studio-request "$w" run-mode '' "$alias_source" > "$w/service-alias-editor.out"
    grep -Fq '(3 3 (42) ())' "$w/service-alias-editor.out"
    printf '%s\n' '(let ((clock-ms (fn () 7))) (funcall clock-ms))' > "$w/projects/cli/src/service-shadow.lxs"
    task run src/service-shadow.lxs Debug > "$w/service-shadow.out"
    grep -Fxq '7' "$w/service-shadow.out"
    for alias in '(let ((clock clock-ms)) (clock 1))' '(list clock-ms)' "(let ((publish emit-event)) (apply publish 'pulse (cons 40 77)))"; do
        printf '%s\n' "$alias" > "$w/projects/cli/src/bad-alias.lxs"
        status=0
        task run src/bad-alias.lxs Debug > "$w/bad-alias.out" || status=$?
        test "$status" -eq 1
        grep -Fxq 'FAIL TASK' "$w/bad-alias.out"
    done
    echo "PASS: Studio Run invokes all nine first-class timer/event aliases and rejects arity, escape, and improper apply"
    printf -v clock_padding ' (clock-ms)%.0s' {1..16}
    timeout 30 "$qemu" "$cli" studio-request "$w" run-mode '' "(do${clock_padding} $alias_source)" > "$w/service-alias-long.out"
    grep -Fq '(3 3 (42) ())' "$w/service-alias-long.out"
    printf -v clock_padding ' (clock-ms)%.0s' {1..40}
    oversized_source="(do${clock_padding} $alias_source)"
    timeout 30 "$qemu" "$cli" studio-request "$w" run-mode '' "$oversized_source" > "$w/service-alias-limit-run.out"
    timeout 30 "$qemu" "$cli" studio-request "$w" compile "$oversized_source" '' > "$w/service-alias-limit-compile.out"
    grep -Fq 'Boxed do needs 1..32 expressions, got 41' "$w/service-alias-limit-run.out"
    grep -Fq 'Boxed do needs 1..32 expressions, got 41' "$w/service-alias-limit-compile.out"
    echo "PASS: longer native Editor Run succeeds and over-limit Run and Compile Selection report the same diagnostic"
    # Open Project commands, select its offered file-command, then render the Console.
    for case_name in one-shot periodic event wall combined aliases; do
        case "$case_name" in
            one-shot) menu_source=$virtual_timer; expected=2;;
            periodic) menu_source=$periodic_source; expected=306;;
            event) menu_source=$event_source; expected='((3) (4 13))';;
            wall) menu_source=$wall_source; expected=220;;
            combined) menu_source=$combined_source; expected='(1 1 5 false ())';;
            aliases) menu_source=$alias_source; expected='(3 3 (42) ())';;
        esac
        printf '%s\n' "$menu_source" > "$w/projects/cli/src/main.lxs"
        timeout 90 "$qemu" "$cli" studio-request "$w" switch-project cli '' \
            project-menu '' "$menu_source" file-command run-project-plan "$menu_source" \
            panel Console "$menu_source" > "$w/timer-project-menu.out"
        python3 - "$w/timer-project-menu.out" "$expected" <<'PYTHON'
import json
from pathlib import Path
import sys
def contains(item, value):
    return item == value or (isinstance(item, list) and any(contains(child, value) for child in item))
def consoles(item):
    if isinstance(item, list):
        if len(item) > 3 and item[0] == "console" and isinstance(item[3], str):
            yield item[3]
        else:
            for child in item:
                yield from consoles(child)
models = [json.loads(row) for row in Path(sys.argv[1]).read_text().splitlines()]
assert len(models) == 4 and contains(models[1], "Run project with dependencies"), models
assert any(text.strip() == sys.argv[2] for text in consoles(models[-1])), models[-1]
PYTHON
    done
    printf '%s\n' '(* 6 7)' > "$w/projects/cli/src/main.lxs"
    echo "PASS: Project menu runs one-shot, periodic, event, wall-clock, combined and first-class flows in a single-file project"
    status=0
    task run ../out.lxs Debug > "$w/reject.out" || status=$?
    test "$status" -eq 1
    grep -Fxq 'FAIL Invalid project-relative path' "$w/reject.out"
    status=0
    task run 'src/evil") (host-write "pwn" "oops") ("suffix.lxs' Debug > "$w/reject.out" || status=$?
    test "$status" -eq 1
    test ! -e "$w/pwn"
    printf '%s\n' '(host-write "pwn" "bad")' > "$w/other.lxs"
    ln -s "$studio" "$w/symlink.lxs"
    mkdir "$w/rejected-workspace"
    for candidate in "$w/other.lxs" "$w/symlink.lxs"; do
        status=0
        timeout 30 "$qemu" "$cli" ide-task "$w/rejected-workspace" "$candidate" cli run src/main.lxs Debug \
            > "$w/reject.out" 2> "$w/reject.err" || status=$?
        test "$status" -eq 1
        test ! -s "$w/reject.out"
        test -z "$(ls -A -- "$w/rejected-workspace")"
        grep -Fxq 'IDE source does not match the linked Studio build' "$w/reject.err"
    done
    test ! -e "$w/pwn"
    timeout 30 "$qemu" "$cli" studio-request "$w" > "$w/request.out"
    grep -Fq '[true,' "$w/request.out"
    mkdir "$w/check-workspace"
    printf '%s\n' 'existing workspace contents' > "$w/check-workspace/user.lxs"
    cp -- "$studio" "$w/linked-studio.lxs"
    timeout 30 "$qemu" "$cli" ide-check "$w/check-workspace" "$w/linked-studio.lxs" > "$w/check.out"
    printf '%s\n' 'PHASE Initialize candidate IDE in isolated scratch workspace' \
        'PASS IDE startup and root view' 'PROGRESS 1/1' 'PASS IDE SMOKE CHECK' > "$w/check.expected"
    cmp -- "$w/check.expected" "$w/check.out"
    status=0
    timeout 30 "$qemu" "$cli" ide-check "$w/check-workspace" "$w/other.lxs" \
        > "$w/reject.out" 2> "$w/reject.err" || status=$?
    test "$status" -eq 1
    test ! -s "$w/reject.out"
    grep -Fxq 'IDE check requires the linked Studio source; custom candidates are not supported' "$w/reject.err"
    test "$(ls -A -- "$w/check-workspace")" = user.lxs
    grep -Fxq 'existing workspace contents' "$w/check-workspace/user.lxs"
    mkdir -p "$w/stock-workspace"
    timeout 30 "$qemu" "$cli" studio-request "$w/stock-workspace" \
        test-selected tests/core.lxs '' test-selected tests/core.lxs '' > "$w/stock-tests.out"
    python3 - "$w/stock-tests.out" <<'PYTHON'
import json
from pathlib import Path
import sys
def strings(value):
    if isinstance(value, str):
        yield value
    elif isinstance(value, list):
        for child in value:
            yield from strings(child)
models = [json.loads(row) for row in Path(sys.argv[1]).read_text().splitlines()]
assert len(models) == 2, models
assert all("PASS tests/core.lxs\ntrue" in strings(model) for model in models), models
PYTHON
    timeout 70 "$qemu" "$cli" studio-request "$w/stock-workspace" panel Console '' \
        eval "$register" '' test-selected tests/core.lxs '' panel Console '' eval "$tick" '' > "$w/stock-scoped.out"
    sed -n '3p' "$w/stock-scoped.out" | grep -Fq 'PASS tests/core.lxs\u000atrue'
    sed -n '5p' "$w/stock-scoped.out" | grep -Fq '(2 5 6 (16))'
    cp -- "$w/stock-workspace/tests/core.lxs" "$w/stock-source.lxs"
    # Same-length edits must fail the exact-byte gate, not just its size check.
    sed 's/(sum 20 22)/(sum 21 21)/' "$w/stock-source.lxs" > "$w/stock-workspace/tests/core.lxs"
    if cmp -s -- "$w/stock-source.lxs" "$w/stock-workspace/tests/core.lxs"; then
        echo 'Missing expected stock Test fixture expression' >&2
        exit 1
    fi
    timeout 30 "$qemu" "$cli" studio-request "$w/stock-workspace" \
        test-selected tests/core.lxs '' > "$w/stale-stock-source.out"
    grep -Fq 'Bundled native test image is unavailable or out of date.' "$w/stale-stock-source.out"
    cp -- "$w/stock-source.lxs" "$w/stock-workspace/tests/core.lxs"
    printf '\n; stale dependency for bundled Test verification\n' >> "$w/stock-workspace/src/native.lxs"
    timeout 30 "$qemu" "$cli" studio-request "$w/stock-workspace" \
        test-selected tests/core.lxs '' > "$w/stale-stock-test.out"
    grep -Fq 'Bundled native test image is unavailable or out of date.' "$w/stale-stock-test.out"
    echo "PASS: Studio runs the bundled native Test twice and rejects changed source and dependency"
    echo "PASS: production CLI uses compiled Studio for Build/Test/Clean/Run/Mixed Run/Log and rejects untrusted input"
    echo "PASS: production IDE smoke check validates the linked startup view and leaves the workspace unchanged"
    timeout 30 "$qemu" "$cli" studio-request "$w" memory-status '' '' > "$w/stock-memory.out"
    grep -Fq 'Memory information is unavailable: Android memory service is unavailable' "$w/stock-memory.out"
    echo "PASS: linked CLI without an Android memory provider reports unavailability"
    exit 0
fi

if (( $# != 3 )); then echo "Usage: $0 LAXIS_BOOTSTRAP SDK_LLVM_BIN QEMU_AARCH64" >&2; exit 2; fi
bootstrap=$(realpath -- "$1")
llvm=$(realpath -- "$2")
qemu=$(realpath -- "$3")
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$w"
"$root/build-studio-layout-preferences-assembly.sh" "$bootstrap" preferences.S
bash "$root/build-studio-source-reader-assembly.sh" "$bootstrap" source-reader.S
bash "$root/build-studio-source-reader-assembly.sh" --scalar-owner "$bootstrap" scalar-owner.S
bash "$root/build-studio-source-reader-assembly.sh" --workspace-enumeration "$bootstrap" workspace-enumeration.S
bash "$root/build-studio-stock-test-assembly.sh" "$bootstrap" "$studio" stock-test.S
printf '%s\n' '(defn studio-entry () (list tabs active dark (+ (advance-time-ms 42) (clock-ms)) (if (host-file-present? "ide/layout-preferences.lxd") (host-read "ide/layout-preferences.lxd") nil) (host-file-present? "ide/panel-sizes.lxd") (studio-layout-preferences (host-read "ide/layout-preferences.lxd"))))' > good.lxs
printf '%s\n' '(defn studio-entry () (car (clock-ms)))' > fail.lxs
printf '%s\n' '(defn studio-entry (value) value)' > wrong-arity.lxs
if "$root/build-native-workspace-seed-assembly.sh" --native-launch wrong-arity.lxs "$bootstrap" "$studio" wrong.S > wrong.log 2>&1; then
    echo "Expected compilation to reject a nonzero-arity entry" >&2
    exit 1
fi
grep -Fq 'studio-entry must take zero arguments' wrong.log
test ! -e wrong.S
printf '%s\n' '(defn studio-entry () unknown-root-binding)' > unknown.lxs
if "$root/build-native-workspace-seed-assembly.sh" --native-launch unknown.lxs "$bootstrap" "$studio" unknown.S > unknown.log 2>&1; then
    echo "Expected compilation to reject an unknown boot binding" >&2
    exit 1
fi
grep -Fq 'Boxed initializer needs an earlier binding: unknown-root-binding' unknown.log
test ! -e unknown.S
cat > dispatch.lxs <<'LXS'
(defn studio-entry () true)
(defn verify-native-nontail (n)
    (if (= n 0) 0 (+ 1 (verify-native-nontail (- n 1)))))
(defn verify-native-nontail-error (n)
    (if (= n 0) (error "recursive failure") (+ 1 (verify-native-nontail-error (- n 1)))))
(defn verify-trace-leaf () (error "bad input"))
(defn verify-trace-middle () (verify-trace-leaf))
(defn verify-trace-normal () 42)
(defn verify-finally-condition-cause ()
    (try (try (error "protected") (finally (error "cleanup")))
         (catch error c
            (list (eq? (ex-message c) "cleanup")
                  (eq? (ex-message (ex-cause c)) "protected")
                  (not (null? (condition-trace c)))))))
(defn verify-finally-condition-explicit ()
    (try (try (error "protected")
              (finally (throw (ex-info "cleanup" 'data (condition ':error "explicit")))))
         (catch exception-info c
            (list (eq? (ex-message (ex-cause c)) "explicit") (eq? (ex-data c) 'data)))))
(defn verify-finally-unwind-policies ()
    (list
        (try (try (error "protected") (catch error c 42) (finally (error "cleanup")))
             (catch error c (null? (ex-cause c))))
        (try (unwind-protect (error "protected") (error "cleanup"))
             (catch error c (null? (ex-cause c))))
        (= (try 42 (finally 17)) 42)))

(defn verify-trace-inner-catch ()
    (try (verify-trace-middle) (catch error c c)))
(defn verify-source-picker (kind)
    (do (cond ((eq? kind "open") (choose-file))
              ((eq? kind "entry") (choose-entry))
              ((eq? kind "library") (choose-library))
              (else (choose-test)))
        build-action))
(defn verify-scalar-ir (kind)
    (studio-scalar-preview-source
        (cond ((eq? kind "constant") "(+ 9223372036854775807 1)")
              ((eq? kind "function") "(defn inc ((value :i64)) :i64 (+ value -65537))")
              ((eq? kind "sum") (host-read "src/native.lxs"))
              ((eq? kind "tree") "(defn combine ((a :i64) (b :i64) (c :i64) (d :i64) (e :i64) (f :i64) (g :i64) (h :i64)) :i64 (- (* (+ a b) (+ c d)) (- h e)))")
              ((eq? kind "duplicate") "(defn invalid ((n :i64) (n :i64)) :i64 n)")
              (else "(+ true 2)"))))
(defn verify-project-data (kind)
    (cond ((eq? kind "workspace") (ps-workspace-read))
          ((eq? kind "choose") (do (studio-profile-choose) build-action))
          ((eq? kind "current") profile)
          (else (do (studio-profile-set kind) profile))))
(defn verify-git-data-dispatch (event argument edited)
    (cond
        ((eq? event "ui-git-tabs")
            (do (git-tab-new)
                (set git-file "first.lxs") (set git-patch "first patch") (set git-file-filter "staged")
                (git-tab-new)
                (set git-file "second.lxs") (set git-patch "second patch") (set git-file-filter "unstaged")
                (git-tab-save)
                (git-tab-restore "1")
                (let ((first (list git-file git-patch git-file-filter)))
                    (git-tab-close)
                    (list first git-file git-patch git-file-filter git-diff-tab (length git-diff-tabs)))))
        ((eq? event "ui-git-repository")
            (do (set project "planner") (set git-target "/tmp/old-repo") (set git-ready false)
                (set git-admin-kind "bisect") (set git-deferred (list "compare-diff" "git diff"))
                (set git-file "selected.lxs") (set git-patch "old patch")
                (git-repository-result "selected-repository"
                    (if (eq? argument "ready") "Git fixture\nLAXIS-REPO:/tmp/New repository\n[exit 0]"
                        "Git fixture\nLAXIS-REPO:/tmp/Invalid repository\n[output capped]\n[exit 0]"))
                (list git-ready git-target git-admin-kind git-pending git-file git-patch git-deferred build-action)))
        ((eq? event "ui-git-editor")
            (do (set active "src/git-editor-fixture.lxs")
                (set buffer (if (eq? argument "stale") "Unsaved change" (host-read active)))
                (set git-ready true) (set git-editor-enabled true) (set git-auto-refresh true)
                (set git-editor-blame-enabled true)
                (git-editor-watch-result (text+
                    "Git fixture\nLAXIS-EDITOR-PREFIX:\nLAXIS-EDITOR-ACTIVE:src/git-editor-fixture.lxs\n"
                    "LAXIS-EDITOR-STATUS\n M src/git-editor-fixture.lxs\nLAXIS-EDITOR-HUNKS\n"
                    (if (eq? argument "overflow") "@@ -0,0 +1,9223372036854775808 @@\n" "@@ -0,0 +1,2 @@\n")
                    "LAXIS-EDITOR-BLAME\nabcdef1234567890 1 1 1\nauthor Sam 🐋\n[exit 0]"))
                (list git-editor-active git-editor-markers git-editor-blame)))
        ((eq? event "ui-git-conflict")
            (do (set project "planner") (set git-target "/tmp/Verified repository") (set git-ready true)
                (git-conflict-menu)
                (git-conflict-event "git-conflict-selected" "src/fixture.lxs")
                (git-conflict-result "conflict-snapshot" (text+
                    "Git fixture\nLAXIS-PATCH-HASH:0123456789abcdef0123456789abcdef01234567\n"
                    "100644 aa01 1\tsrc/fixture.lxs\n100644 aa02 2\tsrc/fixture.lxs\n"
                    "100644 aa03 3\tsrc/fixture.lxs\n[exit 0]"))
                (git-conflict-result "conflict-base" "Git fixture\nbase text\n[exit 0]")
                (git-conflict-result "conflict-ours" "Git fixture\nour text\n[exit 0]")
                (git-conflict-result "conflict-theirs" "Git fixture\ntheir text\n[exit 0]")
                (git-conflict-result "conflict-worktree" "Git fixture\nworking text\n[exit 0]")
                (if (eq? argument "stale") (set git-target "/tmp/Another repository") unit)
                (set build-action nil)
                (git-conflict-event "git-conflict-resolve" "ours")
                (list git-conflict-active git-conflict-base git-conflict-ours git-conflict-theirs
                    git-conflict-worktree build-action git-admin-command git-output)))
        ((eq? event "ui-valid-utf8") (text-valid-utf8? argument))
        ((eq? event "ui-laxon-string") (laxon-read-string argument 1))
        ((eq? event "ui-laxon-number") (laxon-read-number argument 1))
        ((eq? event "ui-laxon-roundtrip") (laxon-stringify (laxon-parse argument)))
        ((eq? event "ui-laxon-forged-number") (laxon-stringify (list 'json-number argument)))
        ((eq? event "ui-laxon-dom")
            (let ((document (laxon-parse argument)))
                (list (laxon-get document "id" nil)
                    (laxon-items (laxon-get document "items" nil))
                    (laxon-get document "mixed" "fallback")
                    (laxon-get document "missing" "fallback"))))
        ((eq? event "ui-git-admin-guarded")
            (do (set project "planner") (set git-target "/tmp/Verified repository") (set git-ready true)
                (git-admin-action "branch-management")
                (git-admin-branch-action "delete")
                (git-admin-branch-selected "refs/heads/topic")
                (let ((approval build-action) (command git-admin-command))
                    (git-admin-confirmed "no")
                    (set build-action nil)
                    (git-admin-confirmed "yes")
                    (let ((cancelled build-action))
                        (git-admin-remote-action "add")
                        (git-admin-name "origin")
                        (set build-action nil)
                        (git-admin-url "https://user:placeholder@github.com/account/repo.git")
                        (let ((unsafe build-action) (notice git-output))
                            (git-admin-url "https://github.com/account/repo.git")
                            (list approval command cancelled unsafe notice build-action git-admin-command))))))
        ((eq? event "ui-github-response")
            (do (set project "planner") (set git-target "/tmp/Verified repository") (set git-ready true)
                (github-open)
                (github-origin-result "Git fixture\nhttps://github.com/account/repo.git\n[exit 0]")
                (github-event "github-menu-action" "issues")
                (set build-action nil)
                (github-event "github-result" "999\n200\n[{\"number\":99,\"title\":\"stale\"}]")
                (let ((stale build-action))
                    (github-event "github-result" "1\n200\n[{\"number\":17,\"title\":\"Café\"}]")
                    (let ((entries github-entries) (listed build-action))
                        (github-event "github-selected" "17")
                        (github-event "github-result" "2\n200\n{\"title\":\"Café\",\"state\":\"open\"}")
                        (github-event "github-issue-comment" "Café \"quote\"\n")
                        (let ((approval build-action) (request github-confirmation))
                            (github-event "github-confirmed" "no")
                            (list stale entries listed approval request github-confirmation
                                (github-limit "A🧪éZ" 3)))))))
        ((eq? event "ui-git-origin-stash")
            (do (set project "planner") (set git-target "/tmp/Verified repository") (set git-ready true)
                (github-open)
                (set build-action nil)
                (github-origin-result (text+ "Git fixture\n"
                    (if (eq? argument "unsafe") "https://github.com/account/repo.git?token=placeholder"
                        "https://github.com/account/repo.git") "\n[exit 0]"))
                (let ((repository github-repository) (origin-action build-action))
                    (git-stash-menu "stash-pop")
                    (git-stash-list-result (text+
                        "Git fixture\nstash@{0} 0123456789abcdef Saved work\n"
                        "stash@{wrong} abcdef0123456789 Invalid ref\n[exit 0]"))
                    (set build-action nil)
                    (git-stash-selection "pop" "stash@{0}")
                    (list repository origin-action git-stash-entries build-action git-admin-command))))
        ((eq? event "ui-git-dependencies")
            (do (set project "planner") (set git-target "/tmp/Verified repository") (set git-ready true)
                (git-worktree-action "remove")
                (git-worktree-result "worktree-list" (text+
                    "Git fixture\nLAXIS-WORKTREES:0123456789abcdef\n"
                    "worktree /tmp/Verified repository\nworktree /tmp/Other worktree\nworktree relative\n[exit 0]"))
                (let ((worktrees git-admin-choices))
                    (git-worktree-selected "/tmp/Other worktree")
                    (let ((worktree-confirm build-action) (worktree-command git-admin-command))
                        (git-submodule-action "update")
                        (git-submodule-result (text+
                            "Git fixture\n160000 abcdef0123456789 0\tdeps/valid\n"
                            "160000 abcdef0123456789 0\t../outside\n"
                            "160000 abcdef0123456789 1\tdeps/unmerged\n[exit 0]"))
                        (let ((submodules git-admin-choices))
                            (set build-action nil)
                            (if (eq? argument "stale") (set git-target "/tmp/Other repository") unit)
                            (git-submodule-selected "deps/valid")
                            (list worktrees worktree-confirm worktree-command
                                submodules build-action git-admin-command))))))
        ((eq? event "ui-git-sequencer")
            (do (set project "planner") (set git-target "/tmp/Verified repository") (set git-ready true)
                (git-rebase-start)
                (git-rebase-plan-result (text+
                    "Git fixture\nLAXIS-BASE:1111111111111111\nLAXIS-HEAD:abcdef0123456789\n"
                    "LAXIS-BRANCH:refs/heads/topic\nLAXIS-COMMIT:1234567890abcdef First\n"
                    "LAXIS-COMMIT:abcdef0123456789 Second\n[exit 0]"))
                (git-rebase-selection "1")
                (git-rebase-edit "fixup")
                (git-rebase-review)
                (let ((approval build-action) (command git-admin-command) (todo (git-rebase-todo)))
                    (set build-action nil)
                    (if (eq? argument "stale") (set git-target "/tmp/Other repository") unit)
                    (git-admin-confirmed "yes")
                    (let ((confirmed build-action) (notice git-output))
                        (set git-target "/tmp/Verified repository")
                        (git-bisect-open)
                        (git-bisect-state-result (text+
                            "Git fixture\nLAXIS-HEAD:abcdef0123456789\n"
                            "LAXIS-BISECT:0123456789abcdef\n[exit 0]"))
                        (git-bisect-action "skip")
                        (list approval command todo confirmed notice build-action git-admin-command)))))
        ((eq? event "ui-git-history-report")
            (do (set project "planner") (set git-target "/tmp/Verified repository") (set git-ready true)
                (git-history-browser)
                (git-admin-result "history-browser" (text+
                    "Git fixture\n* LAXIS-COMMIT:abcdef0123456789 Newest\n"
                    "* LAXIS-COMMIT:1234567890abcdef Previous\n[exit 0]"))
                (git-history-select "1234567890abcdef")
                (git-history-select "unknown")
                (git-history-select "1234567890abcdef")
                (let ((targets git-history-targets) (selection git-history-selection))
                    (git-history-compare "latest")
                    (list git-history-latest selection targets git-compare-left git-compare-right build-action))))
        ((eq? event "ui-git-partial")
            (do (set project "planner") (set git-target "/tmp/Verified repository") (set git-ready true)
                (set git-diff-tab "1") (set git-file "src/fixture.lxs")
                (set git-files (list (list " M src/fixture.lxs" "src/fixture.lxs")))
                (git-partial-start "revert")
                (git-partial-result "partial-source" (text+
                    "Git fixture\nLAXIS-PATCH-HASH:0123456789abcdef0123456789abcdef01234567\n"
                    "diff --git a/src/fixture.lxs b/src/fixture.lxs\nindex 12345..abcd0 100644\n"
                    "--- a/src/fixture.lxs\n+++ b/src/fixture.lxs\n@@ -1,2 +1,2 @@\n-old\n+new\n context\n[exit 0]"))
                (git-partial-command "git-partial-hunk-selected" "0")
                (set build-action nil)
                (if (eq? argument "stale") (set git-diff-tab "2") unit)
                (git-partial-command "git-partial-line-selected" "1")
                (let ((confirm build-action))
                    (if (eq? argument "stale") unit (git-partial-command "git-partial-confirm" "yes"))
                    (list confirm git-partial-selected build-action git-output))))
        ((eq? event "ui-git-comparison")
            (do (set project "planner") (set git-target "/tmp/Verified repository") (set git-ready true)
                (if (eq? argument "valid")
                    (do (git-compare-command "git-compare-kind" "commits")
                        (git-compare-command "git-compare-before" "1234")
                        (git-compare-command "git-compare-after" "abcd")
                        (git-compare-result "compare-files" "Git fixture\nM\t\"src/🧪 q\\\"uote.lxs\"\n[exit 0]")
                        (let ((path (at (car git-files) 1)))
                            (git-file-diff path)
                            (list path git-pending git-compare-left git-compare-right build-action)))
                    (do (set git-compare-kind "files") (set build-action nil)
                        (git-compare-command "git-compare-before" "../escape.lxs")
                        (list git-compare-left git-output build-action)))))
        ((eq? event "ui-git-routing")
            (do (set project "planner") (set git-target "/tmp/O’Neil's repository")
                (cond
                    ((eq? argument "quote") (git-shell-quote "notes/🧪 O'Reilly.lxs"))
                    ((eq? argument "unready")
                        (do (set build-action nil) (set git-ready false)
                            (git-write "git add -- README.lxs") (list build-action git-output)))
                    (else (do (set git-ready true) (git-read "display" (git-status-command))
                        (list build-action git-pending))))))
        (else (list event argument edited (host-read "ide/layout-preferences.lxd")))))
(defn fixture-callback-a () 42)
(defn fixture-callback-b () 43)
(defn verify-build-dispatch (event argument edited)
    (cond
        ((eq? event "ui-callable-slots")
            (list (eq? fixture-callback-a fixture-callback-a)
                  (eq? fixture-callback-a fixture-callback-b)
                  (funcall fixture-callback-a) (funcall fixture-callback-b)))
        ((eq? event "ui-device-capabilities")
            (do (studio-device-event "device-list" "")
                (let ((request build-action))
                    (studio-device-event "device-capabilities-result"
                        "(true ((\"camera-photo\" \"permission-required\" \"JPEG snapshot\")))")
                    (let ((valid build-action))
                        (studio-device-event "device-capabilities-result"
                            "(true ((\"camera-photo\" true \"wrong shape\")))")
                        (list request valid build-action)))))
        ((eq? event "ui-layout-edits")
            (let ((document '(layout (root (col 1 (label -10 "A")
                (when sidebar (label -20 "Conditional")) (label -30 "C"))))))
                (let ((element (ld-find document '(root 2))))
                    (let ((moved (ld-transform-document (list 'move '(root 2) '(root 4) 'after element) document))
                          (resized (ld-transform-document '(resize (root 3) -44) document)))
                        (list (studio-ld-move-error document '(root 2) '(root 4) 'after)
                            (studio-ld-move-error document '(root 3 2) '(root 4) 'before)
                            (studio-ld-move-error document '(root 3) '(root 3 2) 'before)
                            (studio-ld-resize-error document '(root 3) 0)
                            (at (ld-find moved '(root 3)) 2)
                            (at (ld-find moved '(root 4)) 2)
                            (ld-effective-size (ld-find resized '(root 3)))
                            (ld-effective-size (ld-find document '(root 3))))))))
        ((eq? event "ui-layout-style-route")
            (do (studio-layout-initialize)
                (if (eq? argument "designer") (do (ld-designer) build-action)
                    (let ((draft (host-read layout-path))
                          (saved (host-read layout-active-path)))
                        (layout-style-choice "gap")
                        (layout-style-change "7")
                        (let ((invalid layout-message) (same-draft (eq? draft (host-read layout-path))))
                            (layout-style-change "4")
                            (list invalid same-draft
                                (layout-style-value layout-current 'gap) layout-preview
                                (eq? saved (host-read layout-active-path))))))))
        ((eq? event "ui-layout-draft-route")
            (do (studio-layout-initialize)
                (let ((active-layout (host-read layout-active-path))
                      (draft (text+ "; Draft fixture only\n" (host-read layout-path))))
                    (host-write layout-path draft)
                    (layout-command "layout-preview")
                    (let ((preview layout-preview)
                          (kept (eq? active-layout (host-read layout-active-path))))
                        (host-write layout-path "(")
                        (layout-command "layout-apply")
                        (let ((invalid layout-message)
                              (still-kept (eq? active-layout (host-read layout-active-path))))
                            (host-write layout-path draft)
                            (layout-command "layout-apply")
                            (list preview kept still-kept invalid layout-preview
                                (eq? draft (host-read layout-active-path))))))))
        ((eq? event "ui-project-data") (verify-project-data argument))
        ((eq? event "ui-project-plan") (ps-plan argument))
        ((eq? event "ui-workspace-build") (do (ps-build-solution) (list output status panel)))
        ((eq? event "ui-module-build")
            (list (ps-build "projects/planner/modules/base/base.lxd" (eq? argument "force"))
                  output status panel))
        ((eq? event "ui-module-clean")
            (list (ps-clean "projects/planner/modules/base/base.lxd") status panel))
        ((eq? event "agent-task") (studio-agent-task-request argument))
        ((eq? event "standalone-native-plan") (studio-project-export-plan argument))
        ((eq? event "standalone-native-inputs") (studio-project-export-inputs argument))
        ((eq? event "project-apk") (do (set project argument) (ps-project-apk) (list build-action status)))
        ((eq? event "ui-numeric-functions")
            (let ((add +) (subtract -) (product *) (lt <) (gt >) (le <=) (ge >=) (equal =))
                (list (eq? add +) (funcall add 6 7) (funcall subtract 3 8)
                      (funcall product 7 9) (funcall lt 1 2) (funcall gt 1 2)
                      (funcall le 2 2) (funcall ge 9007199254740993 9007199254740992.0)
                      (funcall equal 42 42))))
        ((eq? event "ui-native-bounded-queue")
            (let ((new-queue bounded-queue) (push bounded-queue-enqueue!)
                  (pop-item bounded-queue-dequeue!))
                (cond
                  ((eq? argument "capacity")
                    (try (funcall new-queue 0) (catch error c (ex-message c))))
                  ((eq? argument "capacity-type")
                    (try (funcall new-queue "2") (catch error c (ex-message c))))
                  ((eq? argument "type")
                    (try (funcall pop-item (array 1)) (catch error c (ex-message c))))
                  ((eq? argument "size")
                    (try (funcall new-queue 1000001) (catch error c (ex-message c))))
                  (else
                    (let ((queue (funcall new-queue 2)))
                        (list (funcall push queue 'a)
                              (bounded-queue-enqueue! queue 'b)
                              (not (funcall push queue 'c))
                              (eq? (funcall pop-item queue) 'a)
                              (funcall push queue 'c)
                              (eq? (bounded-queue-dequeue! queue) 'b)
                              (eq? (funcall pop-item queue) 'c)
                              (try (funcall pop-item queue) (catch error c
                                  (eq? (ex-message c) "empty collection")))
                              (funcall push queue nil)
                              (null? (funcall pop-item queue))
                              (try (funcall push queue (list (array-list 1))) (catch error c
                                  (eq? (ex-message c) "collection values must contain only immutable data")))))))))
        ((eq? event "ui-native-array-list")
            (let ((new-buffer array-list) (add array-list-add!) (reserve array-list-reserve!))
                (cond
                  ((eq? argument "bounds") (array-list-ref (array-list 1) 1))
                  ((eq? argument "pop") (array-list-pop! (array-list)))
                  ((eq? argument "kind") (array-list-size (array 1)))
                  ((eq? argument "mutable") (array (array-list 1)))
                  ((eq? argument "improper") (list->array-list (cons 1 2)))
                  ((eq? argument "reserve") (array-list-reserve! (array-list) -1))
                  ((eq? argument "growth")
                    (let ((buffer (array-list)) (counter 0))
                        (loop (< counter 1024) (array-list-add! buffer counter) (set counter (+ counter 1)))
                        (list (= (array-list-size buffer) 1024)
                              (= (array-list-ref buffer 511) 511)
                              (= (array-list-pop! buffer) 1023)
                              (= (array-list-size buffer) 1023))))
                  (else
                    (let ((buffer (funcall new-buffer 3 nil)))
                        (let ((alias buffer))
                            (let ((reserved (funcall reserve buffer 16))
                                  (copied (list->array-list (array-list->list buffer))))
                                (let ((added (funcall add alias 9))
                                      (changed (array-list-set! buffer 0 42)))
                                    (list (unit? reserved) (unit? added) (unit? changed)
                                          (array-list? buffer) (not (array-list? (array 1)))
                                          (= (array-list-size alias) 3)
                                          (= (array-list-ref alias 0) 42)
                                          (= (array-list-ref copied 0) 3)
                                          (null? (array-list-ref buffer 1))
                                          (= (at (array-list->list alias) 2) 9))))))))))
        ((eq? event "ui-native-indexed")
            (let ((make-array array) (make-list-vector list->vector) (access vector-ref))
                (cond
                  ((eq? argument "bounds") (vector-ref (vector 1) 1))
                  ((eq? argument "negative") (array-ref (array 1) -1))
                  ((eq? argument "kind") (vector-ref (array 1) 0))
                  ((eq? argument "improper") (funcall make-list-vector (cons 1 2)))
                  ((eq? argument "managed") (vector (list (fn () 1))))
                  ((eq? argument "arity") (make-vector))
                  ((eq? argument "overflow") (make-vector 1000001))
                  ((eq? argument "empty-pop") (array-pop (array)))
                  ((eq? argument "edit-bounds") (array-insert (array 1) 2 3))
                  ((eq? argument "edits")
                    (let ((original (array 1 4)) (append-item array-append))
                        (let ((inserted (array-insert original 1 3))
                              (extended (funcall append-item original 6)))
                            (list (= (array-ref inserted 0) 1) (= (array-ref inserted 1) 3)
                                  (= (array-ref inserted 2) 4) (= (array-ref extended 2) 6)
                                  (= (array-ref (array-remove inserted 0) 0) 3)
                                  (= (array-ref (array-remove inserted 1) 1) 4)
                                  (= (array-ref (array-insert original 2 8) 2) 8)
                                  (array-empty? (array-pop (array 1)))
                                  (= (array-size (array-pop extended)) 2)
                                  (= (array-size original) 2)))))

                  (else
                    (let ((original (funcall make-list-vector (list 7 nil 9)))
                          (items (funcall make-array 4 5))
                          (filled (make-vector 1024 31)))
                        (let ((changed (vector-set original 0 42))
                              (other (array-set items 1 11)))
                            (list (vector? original) (array? items) (not (array? original))
                                  (not (vector? items)) (eq? vector-size vector-length)
                                  (= (vector-size original) 3) (vector-empty? (vector))
                                  (array-empty? (list->array nil))
                                  (null? (funcall access original 1))
                                  (= (vector-ref original 0) 7) (= (vector-ref changed 0) 42)
                                  (= (at (vector->list changed) 2) 9)
                                  (= (at (array->list other) 1) 11) (= (array-ref items 1) 5)
                                  (null? (vector-ref (make-vector 1) 0))
                                  (= (vector-size filled) 1024) (= (vector-ref filled 1023) 31)
                                  (eq? (dictionary-get (dictionary 'array items) 'array) items))))))))
        ((eq? event "ui-native-codepoints")
            (let ((count text-codepoint-length) (ref text-codepoint-ref) (slice text-codepoint-slice))
                (cond
                  ((eq? argument "malformed") (funcall ref (text-slice "Aé" 0 2) 0))
                  ((eq? argument "bounds") (text-codepoint-slice "é" 0 2))
                  ((eq? argument "negative") (text-codepoint-ref "é" -1))
                  ((eq? argument "type") (funcall count 42))
                  ((eq? argument "arity") (funcall slice "é" 0))
                  ((eq? argument "empty") (funcall slice "é" 1 1))
                  (else (list (text-codepoint-length "Aé水😀#")
                              (funcall count "") (funcall ref "Aé水😀#" 3)
                              (text-codepoint-ref "Aé水😀#" 4)
                              (funcall slice "Aé水😀#" 1 4))))))
        ((eq? event "ui-native-gensym")
            (let ((fresh gensym))
                (cond
                  ((eq? argument "arity") (funcall fresh 1))
                  ((eq? argument "next") (text+ (funcall fresh)))
                  (else
                    (let ((first (gensym)) (second (funcall fresh)))
                        (let ((names (dictionary first 9 second 10 '%generated-1 11)))
                            (list (symbol? first) (not (eq? first second))
                                  (eq? (text+ first) "%generated-1")
                                  (not (eq? first '%generated-1))
                                  (not (eq? '%generated-1 first))
                                  (not (syntax-contextual? first))
                                  (eq? (syntax->datum first) first)
                                  (= (dictionary-get names first) 9)
                                  (= (dictionary-get names second) 10)
                                  (= (dictionary-get names '%generated-1) 11))))))))
        ((eq? event "ui-native-nontail")
            (cond
              ((eq? argument "limit") (verify-native-nontail 200))
              ((eq? argument "error")
                (try (verify-native-nontail-error 5) (catch error c (condition-trace c))))
              (else (verify-native-nontail 24))))
        ((eq? event "ui-native-try-cleanup")
            (let ((ticking false) (order 0))
                (cond
                  ((eq? argument "replacement")
                    (try (try (error "original") (finally (error "cleanup failed")))
                         (catch error c (ex-message c))))
                  ((eq? argument "abi")
                    (try (car 42) (finally (set status "native cleanup ran"))))
                  ((eq? argument "status") status)
                  (else
                    (let ((value (try (set order 1) 7 (finally (set order (+ order 1))))))
                        (let ((after (handler-case
                                    (try (set ticking true) (error "clock failed")
                                         (finally (set ticking false) (set order (+ order 1))))
                                    (warning () 99)
                                    (error (c) (list (ex-message c) ticking order)))))
                            (list value after
                                  (try (throw (condition ':warning "matched"))
                                       (catch error c "wrong")
                                       (catch warning c (ex-message c))
                                       (finally (set order (+ order 1))))
                                  order)))))))
        ((eq? event "ui-native-forwarding")
            (let ((forward apply) (invoke funcall) (pred function?) (order 0) (offset 10))
                (let ((add-offset (fn (x y) (+ offset (+ x y)))))
                    (cond
                      ((eq? argument "improper") (apply add-offset (cons 1 2)))
                      ((eq? argument "overflow") (apply values (range 33)))
                      ((eq? argument "wrong-arity") (funcall forward add-offset nil))
                      ((eq? argument "callee") (apply 9 nil))
                      (else
                        (let ((sum (apply add-offset (do (set order (+ (* order 10) 1)) 2)
                                            (do (set order (+ (* order 10) 2)) '(3)))))
                            (list sum order (funcall invoke + 3 4)
                                  (apply apply (list + '(8 9)))
                                  (apply (fn () 77) nil)
                                  (funcall pred add-offset) (function? forward)
                                  (not (function? '(+)))
                                  (eq? forward apply) (eq? invoke funcall))))))))
        ((eq? event "ui-native-syntax-map")
            (let ((map-syntax syntax-map))
                (cond
                  ((eq? argument "plain") (syntax-map '(plain (nested))))
                  ((eq? argument "arity") (funcall map-syntax))
                  ((eq? argument "limit")
                    (syntax-map (studio-syntax-with-source (range 512) "large.lxs" "x" 0 1)))
                  ((eq? argument "depth")
                    (let ((remaining 128) (form 'leaf))
                        (loop (> remaining 0)
                            (set form (list form))
                            (set remaining (- remaining 1)))
                        (syntax-map form)))
                  (else
                    (let ((child (studio-syntax-with-source (cons 7 8) "child.lxs" "(7 . 8)" 0 7)))
                        (funcall map-syntax (studio-syntax-with-source (list 'root child)
                            "root.lxs" "(root x)" 0 8)))))))
        ((eq? event "ui-native-syntax-origin")
            (let ((data (list 'list 42)) (syntax-p syntax?) (location syntax-location))
                (cond
                  ((eq? argument "bad-start") (studio-syntax-with-source data "macro.lxs" "αx" 1 3))
                  ((eq? argument "bad-end") (studio-syntax-with-source data "macro.lxs" "αx" 0 1))
                  (else
                    (let ((original (studio-syntax-with-source data "macro.lxs" "α\r\n (list 42)\n" 5 14))
                          (transformed (list 'list 99)))
                        (let ((copy (%guest-syntax-origin transformed original)))
                            (list (funcall location copy)
                                  (syntax? original) (funcall syntax-p copy)
                                  (not (syntax? transformed)) (not (syntax? data))
                                  (not (syntax? (syntax->datum copy)))
                                  (not (syntax? (%guest-syntax-origin copy transformed)))
                                  (not (syntax-contextual? copy))
                                  (= (at copy 1) 99))))))))
        ((eq? event "ui-native-values")
            (let ((x 99) (build-values values) (order 0))
                (cond
                  ((eq? argument "too-many") (let-values (((a) (values 1 2))) a))
                  ((eq? argument "too-few") (let-values (((a b) (values 1))) a))
                  ((eq? argument "improper") (let-values (((a) (cons 1 2))) a))
                  (else
                    (let-values (((x z) (funcall build-values
                                  (do (set order (+ (* order 10) 1)) 2)
                                  (do (set order (+ (* order 10) 2)) 3)))
                                 ((y) (values (do (set order (+ (* order 10) 3)) x)))
                                 (() (values)))
                      (let ((reader (fn () z)))
                        (list x (funcall reader) y order
                              (eq? build-values values) (not (eq? build-values list))
                              (null? (funcall build-values)))))))))
        ((eq? event "ui-native-condition-handlers")
            (cond
              ((eq? argument "invalid") (handler-bind ((condition 7)) 0))
              ((eq? argument "replacement")
                (try (handler-bind ((error (fn (caught) (error "replacement")))) (error "original"))
                     (catch error c (ex-message c))))
              (else
                (let ((order 0) (notify signal))
                    (let ((outcome (handler-bind
                            ((condition (fn (payload) (set order (+ (* order 10) (ex-data payload))))))
                            (handler-bind
                              ((warning (fn (payload)
                                  (set order (+ (* order 10) 1))
                                  (funcall notify (condition ':warning "nested" 2))))
                               (error (fn (payload) (set order 9999)))
                               (warning (fn (payload) (set order (+ (* order 10) 3)))))
                              (signal (condition ':warning "original" 4))))))
                        (list order (null? outcome)
                              (null? (signal (condition ':warning "outside" 5)))
                              (eq? notify signal)))))))
        ((eq? event "ui-native-syntax-scope")
            (let ((owner (new (class 'fixture-macro-owner nil nil))))
                (let ((a (%guest-syntax-scope owner)) (b (%guest-syntax-scope owner)))
                    (let ((id (%guest-syntax-tag 'counter a))
                          (same (%guest-syntax-tag 'counter a))
                          (other (%guest-syntax-tag 'counter b))
                          (contextual syntax-contextual?)
                          (datum syntax->datum))
                        (cond
                          ((eq? argument "bad-scope") (%guest-syntax-tag 'counter owner))
                          ((eq? argument "scoped-key") (dictionary id 5))
                          (else
                            (let ((tree (cons 9 (cons id 'tail))))
                                (list (symbol? id) (funcall contextual tree)
                                      (not (syntax-contextual? 'counter))
                                      (not (eq? 'counter id))
                                      (eq? id same) (not (eq? id other))
                                      (not (eq? id 'counter))
                                      (eq? (%guest-syntax-owner id) owner)
                                      (null? (%guest-syntax-owner 'counter))
                                      (eq? (funcall datum id) 'counter)
                                      (eq? (car (cdr (funcall datum tree))) 'counter)
                                      (eq? (cdr (cdr (funcall datum tree))) 'tail)
                                      (not (eq? (funcall datum tree) tree))))))))))
        ((eq? event "ui-native-condition-trace")
            (cond
              ((eq? argument "fresh") (condition-trace (condition ':error "unraised")))
              ((eq? argument "lambda")
                (try (funcall (fn () (error "lambda error")))
                     (catch error c (condition-trace c))))
              (else
                (do (verify-trace-normal)
                    (let ((fn-trace condition-trace) (original (verify-trace-inner-catch)))
                        (try (throw original)
                             (catch error c (funcall fn-trace c))))))))
        ((eq? event "ui-native-condition-cleanup")
            (append (verify-finally-condition-cause) (verify-finally-condition-explicit)
                    (verify-finally-unwind-policies)))
        ((eq? event "ui-native-condition-values")
            (let ((make condition) (info ex-info) (raise throw) (is-condition condition?))
                (let ((cause (funcall make ':error "cause"))
                      (type-of condition-type) (msg ex-message) (data ex-data) (cause-of ex-cause))
                    (cond
                      ((eq? argument "arity") (funcall make ':error))
                      ((eq? argument "bad-cause") (funcall info "invalid" nil 42))
                      (else
                        (let ((outer (funcall info "outer" '(one two) cause))
                              (other (ex-info "direct" 'payload)))
                            (list (eq? make condition) (eq? info ex-info)
                                  (funcall is-condition outer) (not (funcall is-condition "text"))
                                  (eq? (funcall type-of outer) ':exception-info)
                                  (eq? (funcall msg outer) "outer")
                                  (eq? (car (funcall data outer)) 'one)
                                  (eq? (funcall cause-of outer) cause)
                                  (null? (funcall cause-of other))
                                  (try (funcall raise other)
                                       (catch exception-info c (eq? c other))))))))))
        ((eq? event "ui-native-dictionary")
            (let ((make dictionary) (lookup dictionary-get) (update dictionary-set)
                  (has dictionary-contains?))
                (let ((base (funcall make 1 'integer true 'boolean "one" nil 'one 4)))
                    (cond
                      ((eq? argument "odd") (funcall make 'key))
                      ((eq? argument "duplicate") (funcall make 1000 2 (+ 999 1) 3))
                      ((eq? argument "arity") (funcall lookup base))
                      ((eq? argument "mutable") (funcall update base 'key (fn () 2)))
                      (else
                        (let ((next (funcall update base "one" 2))
                              (extended (dictionary-set (funcall make) -9223372036854775808 8)))
                            (list (eq? make dictionary)
                                  (eq? (funcall lookup base (+ 0 1)) 'integer)
                                  (eq? (funcall lookup base true) 'boolean)
                                  (funcall has base (text+ "o" "ne"))
                                  (null? (funcall lookup base "one" 99))
                                  (= (funcall lookup base 'one) 4)
                                  (= (funcall lookup next "one") 2)
                                  (= (funcall lookup next 'missing 99) 99)
                                  (= (dictionary-get extended -9223372036854775808) 8))))))))
        ((eq? event "ui-first-class-error")
            (let ((raise error) (original (condition (quote :error) "original" 'payload)))
                (cond
                  ((eq? argument "arity") (funcall raise))
                  ((eq? argument "type") (funcall raise 42))
                  (else (list (eq? raise error)
                              (try (funcall raise "native text")
                                   (catch error c (eq? (ex-message c) "native text")))
                              (try (funcall raise original)
                                   (catch error c
                                       (if (eq? c original) (eq? (ex-data c) 'payload) false))))))))
        ((eq? event "ui-native-bigint")
            (let ((wide bigint))
                (cond
                  ((eq? argument "bad") (funcall wide "12x"))
                  ((eq? argument "sign") (funcall wide "+"))
                  ((eq? argument "float") (funcall wide 2.5))
                  (else (list (eq? wide bigint) (bigint? (funcall wide 0))
                              (= (funcall wide -9223372036854775808) -9223372036854775808n)
                              (= (funcall wide "+000") 0n)
                              (= (bigint "-340282366920938463463374607431768211456") -340282366920938463463374607431768211456n)
                              (= (funcall wide "340282366920938463463374607431768211456") 340282366920938463463374607431768211456n)
                              (bigint? (/ 5n 2))
                              (bigint? (% -5 2n))
                              (= (% -5 2n) -1n)
                              (bigint? (/ 1 4n))
                              (integer? (/ 5 2)))))))
        ((eq? event "ui-native-sequences")
            (let ((text-f text+) (length-f length) (reverse-f reverse) (append-f append) (at-f at))
                (if (eq? argument "improper") (funcall length-f (cons 1 2))
                    (let ((joined (funcall append-f (list 1 2) nil (list 3 4))))
                        (list (eq? text-f text+) (eq? (funcall text-f) "")
                              (eq? (funcall text-f "é" 'file -3) "éfile-3")
                              (null? (funcall append-f)) (= (funcall length-f joined) 4)
                              (= (funcall at-f joined 1) 2)
                              (= (funcall at-f (funcall reverse-f joined) 1) 3)
                              (= (car joined) 1))))))
        ((eq? event "ui-native-predicates")
            (let ((pair-p cons?) (nil-p null?) (list-p list?) (symbol-p symbol?)
                  (num-p number?) (int-p integer?) (real-p float?) (bool-p boolean?)
                  (text-p string?) (unit-p unit?) (big-p bigint?))
                (list (eq? pair-p cons?) (funcall pair-p (cons 1 2)) (funcall nil-p nil)
                      (funcall list-p (list 1 2)) (not (funcall list-p (cons 1 2)))
                      (funcall symbol-p 'beta) (not (funcall symbol-p "beta"))
                      (funcall num-p 3) (funcall num-p 3.75) (funcall num-p 3n)
                      (funcall int-p 3) (not (funcall int-p 3n)) (funcall real-p 3.75)
                      (funcall bool-p false) (not (funcall bool-p 0))
                      (funcall text-p "beta") (funcall unit-p unit) (funcall big-p 3n)
                      (number? 3n) (float? 3.75) (boolean? false) (bigint? 3n))))
        ((eq? event "ui-variadic-list")
            (let ((build-list list) (fixed (fn (x) x)))
                (if (eq? argument "fixed-oversize")
                    (funcall fixed 1 2 3 4 5 6 7 8 9)
                    (let ((many (funcall build-list 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16)))
                        (list (eq? build-list list) (null? (funcall build-list))
                              (eq? (car (funcall build-list 'a)) 'a)
                              (= (length many) 16) (= (at many 0) 1) (= (at many 15) 16)
                              (= (car (car (map build-list (list 8 9)))) 8))))))
        ((eq? event "ui-fixed-primitives")
            (let ((identity eq?) (negate not) (pair cons) (tail cdr) (head car))
                (let ((made (funcall pair 5 (funcall pair 9 nil))))
                    (list (eq? identity eq?) (eq? negate not) (eq? pair cons) (eq? tail cdr)
                          (funcall identity made made)
                          (funcall negate (funcall identity made (funcall pair 5 (funcall pair 9 nil))))
                          (= (funcall head made) 5) (= (funcall head (funcall tail made)) 9)
                          (null? (funcall tail nil))))))
        ((eq? event "ui-native-division")
            (let ((quotient /) (remainder %))
                (list (eq? quotient /) (eq? remainder %)
                      (= (funcall quotient -19 5) -3) (= (funcall remainder -19 5) -4)
                      (= (/ -9223372036854775808 -1) -9223372036854775808)
                      (= (% -9223372036854775808 -1) 0)
                      (= (/ 5 2.0) 2.5) (= (% -5.5 2) -1.5)
                      (= (% 9007199254740993 2.0) 1.0)
                      (= (/ 36893488147419103233n 2) 18446744073709551616n)
                      (= (funcall quotient -36893488147419103233n 2) -18446744073709551616n)
                      (= (% -36893488147419103233n 2) -1)
                      (= (/ 18446744073709551617n 18446744073709551616n) 1)
                      (= (% 14 18446744073709551616n) 14)
                      (try (funcall quotient 1 0) (catch division-by-zero c (eq? (ex-message c) "division by zero")))
                      (try (% 1.0 -0.0) (catch division-by-zero c true))
                      (try (% 1 0n) (catch division-by-zero c true))
                      (try (/ 1e307 1e-10) (catch arithmetic-error c true)))))
        ((eq? event "ui-compiler-inspector") (host-meta-inspect argument "src/native.lxs" edited))
        ((eq? event "ui-save-all")
            (do (open-file "projects/planner/src/base.lxs")
                (open-file "projects/planner/src/main.lxs")
                (set buffer edited)
                (save-all) status))
        ((eq? event "ui-new-module")
            (do (switch-project "planner") (new-module argument) (list status active buffer)))
        ((eq? event "ui-new-project")
            (do (new-project argument) (list status active project buffer)))
        ((eq? event "ui-switch-project")
            (do (switch-project argument) (list status active project buffer)))
        ((eq? event "ui-new-source")
            (do (set project "dependency") (set project-prefix "projects/dependency/")
                (project-create-file argument) (list status active buffer)))
        ((eq? event "ui-native-build-handoff")
            (do (set project "dependency") (set package-suffix "newapp")
                (set build-entry (if (eq? argument "match") "projects/dependency/src/dep.lxs"
                    "projects/dependency/src/other.lxs"))
                (request-build) (list build-action build-report)))
        ((eq? event "ui-project-properties")
            (do (set project "planner") (set project-prefix "projects/planner/")
                (set selected-module "projects/planner/modules/base/base.lxd")
                (ps-properties-command "module-properties" "")
                (ps-properties-command "property-version" argument)
                (list build-action status)))
        ((eq? event "ui-workspace-startup") (do (ps-properties-command "set-startup" argument) status))
        ((eq? event "ui-terminal-routing")
            (do (set project "planner")
                (cond
                    ((eq? argument "show") (do (terminal-command "show-terminal" "") (list build-action panel)))
                    ((eq? argument "run") (do (terminal-command "terminal-run" "echo fixture") (list build-action panel)))
                    (else (do (terminal-command "terminal-replace" "planner\nLocal output")
                        (terminal-command "terminal-replace" "unrelated\nWrong output") terminal-output)))))
        ((eq? event "ui-chat-router")
            (cond
                ((eq? argument "send")
                    (do (chat-command "chat-models-result" "((\"Beta\" \"beta\"))")
                        (chat-command "chat-model-selected" "beta")
                        (chat-command "chat-prompt" "@assistant Count this")
                        (list build-action chat-state chat-working)))
                ((eq? argument "local")
                    (do (chat-command "chat-prompt" "#commands")
                        (list build-action chat-history)))
                (else (do (chat-command "chat-budget-selected" "25000") chat-token-budget))))
        ((eq? event "ui-chat-local")
            (cond
                ((eq? argument "catalog")
                    (do (chat-accept-models "((\"Beta\" \"beta\"))") (list chat-models chat-state)))
                ((eq? argument "history")
                    (do (chat-observe "chat-delta" "partial answer") (chat-observe "chat-segment" "") (list chat-history chat-draft)))
                ((eq? argument "remember")
                    (do (set project "fixture") (chat-save-access "remember") (set chat-shell false) (chat-load-access) chat-shell))
                (else (do (set project "fixture") (chat-load-access)
                    (let ((before chat-shell)) (chat-save-access "read") (chat-load-access) (list before chat-shell))))))

        ((eq? event "ui-project-dependency")
            (do (if (eq? argument "cycle")
                    (ps-add-dependency "projects/dependency/dependency.lxp" "projects/planner/planner.lxp")
                    (ps-add-dependency "projects/planner/modules/base/base.lxd" "projects/dependency/dependency.lxp"))
                status))
        ((eq? event "ui-project-run")
            (do (set project argument) (set project-prefix (text+ "projects/" argument "/"))
                (let ((success (ps-run-plan))) (list success output status panel))))
        ((eq? event "ui-project-test")
            (let ((success (ps-test-plan argument))) (list success test-output status panel)))
        (else (verify-git-data-dispatch event argument edited))))
(defn studio-dispatch (event argument edited)
    (if (eq? event "init")
        (if (eq? argument "fail") (car 42)
            (list argument edited (after-ms 2 (fn (due) due))))
        (if (eq? event "tick") (list (advance-time-ms 2) (clock-ms) edited)
            (if (eq? event "fail") (car 42)
                (if (eq? event "wiki-data") (list (studio-wiki-entries-source) (studio-wiki-terms-source))
                    (if (eq? event "wiki-lookup") (g-wiki argument)
                        (if (eq? event "layout-datum") (host-layout-read argument)
                            (if (eq? event "layout-document") (host-layout-document-read (host-read "ide/stock-layout.lxd"))
                                (if (eq? event "layout-repr")
                                    (let ((parsed (host-layout-read argument)))
                                        (if (car parsed) (studio-data-repr (at parsed 1)) parsed))
                                    (if (eq? event "layout-migrate")
                                        (do (studio-layout-initialize) (layout-upgrade-adaptive)
                                            (list layout-message layout-mode-override layout-current))
                                        (if (eq? event "ui-file-menu") (do (file-menu) build-action)
                                            (if (eq? event "ui-prompt") (do (prompt-action "Go to line" "Line number" "editor-line-value" argument) build-action)
                                                (if (eq? event "ui-line") (host-debug-index argument)
                                                    (if (eq? event "ui-memory") (ide-memory-report)
                                                        (if (eq? event "ui-projects") (do (choose-project) build-action)
                                                            (if (eq? event "ui-source-picker") (verify-source-picker argument)
                                                                (if (eq? event "ui-import") (do (import-source argument) (list status active buffer))
                                                                    (if (eq? event "ui-stock-test") (do (run-one-test "tests/core.lxs") (list test-output status panel))
                                                                        (if (eq? event "ui-scalar-ir") (verify-scalar-ir argument)
                                                                            (if (eq? event "ui-file-build") (do (build-files (list "src/scalar-preview.lxs")) (list output status panel))
                                                                                (if (eq? event "ui-pin-chat") (do (set build-action nil) (studio-chat-pin) (list adaptive-chat-pinned chat-opened build-action))
                                                                                    (if (eq? event "ui-scalar-run") (do (set output "") (set buffer argument) (run-selected-mode) (list output status panel))
                                                                                        (if (eq? event "ui-scalar-run-reject-words") (studio-run-scalar-words (list #xd503245f 0 #xd65f03c0))
                                                                                            (verify-build-dispatch event argument edited))))))))))))))))))))))))
LXS
printf '%s\n' '(defn studio-entry () true)' '(defn studio-dispatch (e a) a)' > wrong-dispatch.lxs
if "$root/build-native-workspace-seed-assembly.sh" --native-launch wrong-dispatch.lxs "$bootstrap" "$studio" wrong.S > wrong.log 2>&1; then
    echo "Expected compilation to reject a non-three-arity dispatcher" >&2
    exit 1
fi
grep -Fq 'studio-dispatch must take event, argument and edited buffer' wrong.log
test ! -e wrong.S
bash "$root/build-studio-source-reader-assembly.sh" --launch-source-owner "$bootstrap" launch-source-owner.S
for mode in good fail dispatch; do
    mkdir -p "$mode/ide"
    printf '%s\n' '(lxd (kind layout-preferences) (name "layout-preferences") (payload (wide false)))' > "$mode/ide/layout-preferences.lxd"
    ln -s layout-preferences.lxd "$mode/ide/link.lxd"
    mkfifo "$mode/ide/pipe.lxd"
    truncate -s 1048577 "$mode/ide/huge.lxd"
    "$root/build-native-workspace-seed-assembly.sh" --native-launch "$mode.lxs" "$bootstrap" "$studio" "$mode.S"
    "$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -Wl,--no-undefined \
        -DLAXIS_STOCK_NATIVE_TEST=1 -Dlisp_entry=laxis_studio_preference_lex_entry -I"$root/android-runtime" "$root/tests-android-studio-native-launch.c" "$mode.S" preferences.S source-reader.S workspace-enumeration.S stock-test.S launch-source-owner.S scalar-owner.S \
        "$root"/android-runtime/{native-test-session.c,timer-session.c,timer-clock.c,timer-clock-policy-generated.S,timer-queue.c,timer-queue-generated.S,event-registry.c,event-registry-generated.S,native-callables-generated.S,native-callable-slots.S,runtime-bindings-generated.S,activation-data-generated.S,linked-calls-generated.S,linked-function-slots.S} \
        "$root"/standalone-runtime/{value-arena.S,layout-lex-driver.S,studio-layout-lex-generated.S,layout-lexeme.S,layout-token-cursor.S,layout-token-buffer.S} "$root/standalone-proof/bionic-test-tls.S" -lm -o launch
    timeout 15 "$qemu" ./launch "$mode" "$mode"
    if [[ $mode == dispatch ]]; then
        cp -- "$(dirname "$studio")/layout.lxd" "$mode/ide/stock-layout.lxd"
        timeout 15 "$qemu" ./launch "$mode" dispatch-layout
        timeout 15 "$qemu" ./launch "$mode" dispatch-layout-draft-route
        timeout 15 "$qemu" ./launch "$mode" dispatch-layout-style-route
        timeout 15 "$qemu" ./launch "$mode" dispatch-layout-designer-route
        timeout 15 "$qemu" ./launch "$mode" dispatch-layout-native-edits
        timeout 15 "$qemu" ./launch "$mode" dispatch-callable-slots
        timeout 15 "$qemu" ./launch "$mode" dispatch-device-capabilities
        for project in good-project bad-version unsafe; do
            mkdir -p "$mode/projects/$project"
            version=1.2.3
            entry=src/app.lxs
            if [[ $project == bad-version ]]; then version=1.2.; fi
            if [[ $project == unsafe ]]; then entry=unsafe.lxs; fi
            printf '(project (name "%s") (version "%s") (entry "%s") (sources ("%s")) (dependencies nil) (modules nil) (profiles ((Debug mixed) (Release interpreted))) (tests nil) (exports (main)))\n' \
                "$project" "$version" "$entry" "$entry" > "$mode/projects/$project/$project.lxp"
        done
        ln -s ide/layout-preferences.lxd "$mode/unsafe.lxs"
        mkdir -p "$mode/src/lib" "$mode/tests"
        touch "$mode/src/lib/picker-module.lxs" "$mode/tests/picker-test.lxs"
        timeout 15 "$qemu" ./launch "$mode" dispatch-ui-actions
        timeout 15 "$qemu" ./launch "$mode" dispatch-pin-chat
        timeout 15 "$qemu" ./launch "$mode" dispatch-chat-local-catalog
        timeout 15 "$qemu" ./launch "$mode" dispatch-chat-local-history
        timeout 15 "$qemu" ./launch "$mode" dispatch-chat-local-remember
        grep -Fq '(payload ("fixture"))' "$mode/ide/assistant-access.lxd"
        timeout 15 "$qemu" ./launch "$mode" dispatch-chat-local-revoke
        timeout 15 "$qemu" ./launch "$mode" dispatch-chat-router-send
        timeout 15 "$qemu" ./launch "$mode" dispatch-chat-router-local
        timeout 15 "$qemu" ./launch "$mode" dispatch-chat-router-budget
        timeout 15 "$qemu" ./launch "$mode" dispatch-terminal-routing-show
        timeout 15 "$qemu" ./launch "$mode" dispatch-terminal-routing-run
        timeout 15 "$qemu" ./launch "$mode" dispatch-terminal-routing-output
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-routing-quote
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-routing-unready
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-routing-ready
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-tabs
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-repository-capped
        test ! -f "$mode/ide/git-target.lisp"
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-repository-ready
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-comparison-valid
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-comparison-unsafe
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-conflict-confirm
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-conflict-stale
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-partial-guarded
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-partial-stale
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-history-report
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-sequencer-current
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-sequencer-stale
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-dependencies-current
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-dependencies-stale
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-origin-valid
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-origin-unsafe
        timeout 15 "$qemu" ./launch "$mode" dispatch-github-response
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-admin-guarded
        timeout 15 "$qemu" ./launch "$mode" dispatch-text-valid-utf8
        timeout 15 "$qemu" ./launch "$mode" dispatch-laxon-string
        timeout 15 "$qemu" ./launch "$mode" dispatch-laxon-number
        timeout 15 "$qemu" ./launch "$mode" dispatch-laxon-dom
        timeout 15 "$qemu" ./launch "$mode" dispatch-laxon-roundtrip
        printf '%s\n' '(+ 1 2)' '(+ 3 4)' > "$mode/src/git-editor-fixture.lxs"
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-editor-valid
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-editor-stale
        timeout 15 "$qemu" ./launch "$mode" dispatch-git-editor-overflow
        rm -- "$mode/src/git-editor-fixture.lxs"
        grep -Fxq '/tmp/New repository' "$mode/ide/git-target.lisp"
        rm -- "$mode/ide/git-target.lisp"
        grep -Fxq '25000' "$mode/ide/assistant-budget.lisp"
        rm -- "$mode/ide/assistant-budget.lisp"
        grep -Fq '(payload ())' "$mode/ide/assistant-access.lxd"
        rm -- "$mode/ide/assistant-access.lxd"
        printf '%s\n' '(workspace (projects ("projects/good-project/good-project.lxp")))' > "$mode/Workspace.lxw"
        timeout 15 "$qemu" ./launch "$mode" dispatch-project-profile-create
        grep -Fxq '(lxd (kind build-profile) (name "build-profile") (payload Release))' "$mode/ide/build-profile.lxd"
        printf '%s\n' '(workspace (projects ("projects/bad-version/bad-version.lxp")))' > "$mode/Workspace.lxw"
        timeout 15 "$qemu" ./launch "$mode" dispatch-project-profile-read
        rm -- "$mode/Workspace.lxw" "$mode/ide/build-profile.lxd"
        mkdir -p "$mode/projects/dependency/src" "$mode/projects/planner/src" "$mode/projects/planner/modules/base"
        touch "$mode/projects/dependency/src/dep.lxs" "$mode/projects/planner/src/main.lxs" "$mode/projects/planner/src/base.lxs"
        cat > "$mode/projects/planner/planner.lxp" <<'LXS'
(project (name "planner") (version "1.0.0") (entry "src/main.lxs")
  (sources auto) (dependencies (("projects/dependency/dependency.lxp" "1.0.0")))
  (modules ("base")) (profiles ((Debug mixed) (Release interpreted))) (exports nil) (tests nil))
LXS
        cat > "$mode/projects/planner/modules/base/base.lxd" <<'LXS'
(lxd (kind module) (name "base") (payload
  (module (name "base") (version "1.0.0") (entry "") (sources ("src/base.lxs"))
   (dependencies nil) (profiles ((Debug mixed) (Release interpreted))) (exports nil) (tests nil))))
LXS
        plan_dep() {
            printf '(project (name "dependency") (version "%s") (entry "src/dep.lxs") (sources ("src/dep.lxs")) (dependencies %s) (modules nil) (profiles ((Debug mixed) (Release interpreted))) (exports nil) (tests nil))\n' \
                "$1" "$2" > "$mode/projects/dependency/dependency.lxp"
        }
        plan_dep 1.0.0 nil
        timeout 15 "$qemu" ./launch "$mode" dispatch-project-plan-ok
        printf '%s\n' '(+ 2 3)' > "$mode/projects/dependency/src/dep.lxs"
        printf '%s\n' '(* 2 8)' > "$mode/projects/planner/src/base.lxs"
        printf '%s\n' '(- 9 2)' > "$mode/projects/planner/src/main.lxs"
        timeout 15 "$qemu" ./launch "$mode" dispatch-save-all
        timeout 15 "$qemu" ./launch "$mode" dispatch-compiler-inspector
        timeout 15 "$qemu" ./launch "$mode" dispatch-numeric-functions
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-division
        timeout 15 "$qemu" ./launch "$mode" dispatch-fixed-primitives
        timeout 15 "$qemu" ./launch "$mode" dispatch-variadic-list
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-predicates
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-sequences
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-bigint
        timeout 15 "$qemu" ./launch "$mode" dispatch-first-class-error
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-dictionary
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-condition-values
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-condition-trace
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-syntax-scope
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-condition-handlers
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-values
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-syntax-origin
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-syntax-map
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-forwarding
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-try-cleanup
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-nontail
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-gensym
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-codepoints
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-indexed
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-array-list
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-bounded-queue
        grep -Fxq '(+ 12 30)' "$mode/projects/planner/src/main.lxs"
        grep -Fxq '(* 2 8)' "$mode/projects/planner/src/base.lxs"
        printf '%s\n' '(- 9 2)' > "$mode/projects/planner/src/main.lxs"
        printf '%s\n' '(workspace (projects ("projects/planner/planner.lxp" "projects/dependency/dependency.lxp")))' > "$mode/Workspace.lxw"
        timeout 15 "$qemu" ./launch "$mode" dispatch-workspace-build
        cp -- "$mode/projects/planner/modules/base/base.lxd" original-properties.lxd
        timeout 15 "$qemu" ./launch "$mode" dispatch-properties-invalid
        cmp -- original-properties.lxd "$mode/projects/planner/modules/base/base.lxd"
        timeout 15 "$qemu" ./launch "$mode" dispatch-properties-version
        grep -Fq '(version "1.0.2")' "$mode/projects/planner/modules/base/base.lxd"
        cp -- original-properties.lxd "$mode/projects/planner/modules/base/base.lxd"
        timeout 15 "$qemu" ./launch "$mode" dispatch-properties-startup
        grep -Fq '(startup-project "planner")' "$mode/Workspace.lxw"
        timeout 15 "$qemu" ./launch "$mode" dispatch-create-project
        cp -- "$mode/projects/planner/planner.lxp" before-module.lxp
        mkdir -p "$mode/projects/planner/src/lib"
        printf '%s\n' '(defn existing () 42)' > "$mode/projects/planner/src/lib/native-lib.lxs"
        timeout 15 "$qemu" ./launch "$mode" dispatch-create-module
        grep -Fq '(modules ("base" "native-lib"))' "$mode/projects/planner/planner.lxp"
        grep -Fq '(kind module)' "$mode/projects/planner/modules/native-lib/native-lib.lxd"
        grep -Fxq '(load "src/lib/native-lib.lxs")' "$mode/projects/planner/modules/native-lib/tests/core.lxs"
        grep -Fxq '(defn existing () 42)' "$mode/projects/planner/src/lib/native-lib.lxs"
        cp -- before-module.lxp "$mode/projects/planner/planner.lxp"
        rm -r -- "$mode/projects/planner/modules/native-lib" "$mode/projects/planner/src/lib"
        grep -Fq '(startup-project "planner")' "$mode/Workspace.lxw"
        grep -Fq '"projects/native-new/native-new.lxp"' "$mode/Workspace.lxw"
        grep -Fq '(assert-equal 42 (+ 20 22))' "$mode/projects/native-new/tests/check-project.lxs"
        rm -r -- "$mode/projects/native-new"
        printf '%s\n' '(workspace (startup-project "planner") (projects ("projects/planner/planner.lxp" "projects/dependency/dependency.lxp")))' > "$mode/Workspace.lxw"
        timeout 15 "$qemu" ./launch "$mode" dispatch-module-build
        artifact="$mode/build-asm/projects/planner/src/base.lxs/module.S"
        untouched="$mode/build-asm/projects/planner/src/main.lxs/module.S"
        test -f "$artifact" && test -f "$untouched"
        timeout 15 "$qemu" ./launch "$mode" dispatch-module-clean
        test ! -e "$artifact" && test -f "$untouched"
        timeout 15 "$qemu" ./launch "$mode" dispatch-module-clean
        ln -s "$PWD/$mode/projects/planner/src/base.lxs" "$artifact"
        timeout 15 "$qemu" ./launch "$mode" dispatch-module-clean-protected
        test -L "$artifact" && test -f "$untouched"
        grep -Fxq '(* 2 8)' "$mode/projects/planner/src/base.lxs"
        rm -- "$artifact"
        timeout 15 "$qemu" ./launch "$mode" dispatch-agent-task
        timeout 15 "$qemu" ./launch "$mode" dispatch-project-run
        timeout 15 "$qemu" ./launch "$mode" dispatch-project-run-linked
        sed -i 's/(tests nil)/(tests ("tests\/check.lxs"))/' "$mode/projects/dependency/dependency.lxp"
        mkdir -p "$mode/projects/dependency/tests"
        printf '%s\n' '(assert-equal 5 (+ 2 3))' > "$mode/projects/dependency/tests/check.lxs"
        timeout 15 "$qemu" ./launch "$mode" dispatch-project-test-pass
        printf '%s\n' '(assert-equal 6 (+ 2 3))' > "$mode/projects/dependency/tests/check.lxs"
        timeout 15 "$qemu" ./launch "$mode" dispatch-project-test-fail
        printf '%s\n' '(assert-equal 5 (+ 2 3))' > "$mode/projects/dependency/tests/check.lxs"
        timeout 15 "$qemu" ./launch "$mode" dispatch-project-test-linked
        mkdir -p "$mode/projects/dependency/assets"
        printf '%s\n' 'Asset content is not read during preflight.' > "$mode/projects/dependency/assets/help.txt"
        printf '%s\n' '(throw (condition :error "Must not run during export planning"))' > "$mode/projects/dependency/src/dep.lxs"
        cat > "$mode/projects/dependency/app.lxd" <<'LXS'
(lxd (kind app) (name "dependency") (payload
  (standalone-app (id "org.example.dependency") (name "Contatore 🌱")
    (version "1.0") (version-code 1) (assets ("assets/help.txt")))))
LXS
        timeout 15 "$qemu" ./launch "$mode" dispatch-export-plan
        mv -- "$mode/projects/dependency/assets/help.txt" "$mode/help.txt"
        ln -s "$PWD/$mode/help.txt" "$mode/projects/dependency/assets/help.txt"
        timeout 15 "$qemu" ./launch "$mode" dispatch-export-symlink
        rm -- "$mode/projects/dependency/assets/help.txt"
        mv -- "$mode/help.txt" "$mode/projects/dependency/assets/help.txt"
        printf '%s\n' '; comment retained' '(defn dispatch (event argument state) (throw (condition :error "Never evaluated by capture")))' > "$mode/projects/dependency/src/dep.lxs"
        timeout 15 "$qemu" ./launch "$mode" dispatch-export-inputs
        timeout 15 "$qemu" ./launch "$mode" dispatch-export-handoff
        timeout 15 "$qemu" ./launch "$mode" dispatch-create-source
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-build-match
        timeout 15 "$qemu" ./launch "$mode" dispatch-native-build-mismatch
        printf '%s\n' '(defn dispatch (event event state) nil)' > "$mode/projects/dependency/src/dep.lxs"
        timeout 15 "$qemu" ./launch "$mode" dispatch-export-bad-dispatch
        printf '%s\n' '(defn dispatch (event argument state) nil)' '(defn dispatch (event argument state) nil)' > "$mode/projects/dependency/src/dep.lxs"
        timeout 15 "$qemu" ./launch "$mode" dispatch-export-duplicate-dispatch
        printf '%s\n' '(+ 2 3)' > "$mode/projects/dependency/src/dep.lxs"
        cp -- "$mode/projects/dependency/dependency.lxp" dep-before.lxp
        timeout 15 "$qemu" ./launch "$mode" dispatch-dependency-cycle
        cmp -- dep-before.lxp "$mode/projects/dependency/dependency.lxp"
        cp -- "$mode/projects/planner/modules/base/base.lxd" base-before.lxd
        timeout 15 "$qemu" ./launch "$mode" dispatch-dependency-add
        grep -Fq '(dependencies (("projects/dependency/dependency.lxp" "1.0.0")))' "$mode/projects/planner/modules/base/base.lxd"
        cp -- base-before.lxd "$mode/projects/planner/modules/base/base.lxd"
        rm -- "$mode/Workspace.lxw"
        plan_dep 2.0.0 nil
        timeout 15 "$qemu" ./launch "$mode" dispatch-project-plan-version
        plan_dep 1.0.0 '(("projects/planner/planner.lxp" "1.0.0"))'
        timeout 15 "$qemu" ./launch "$mode" dispatch-project-plan-cycle
        plan_dep 1.0.0 nil
        rm -- "$mode/projects/planner/src/base.lxs"
        timeout 15 "$qemu" ./launch "$mode" dispatch-project-plan-missing
        rm -r -- "$mode/projects/dependency" "$mode/projects/planner"
        timeout 15 "$qemu" ./launch "$mode" dispatch-scalar-run
        cp -- "$studio" studio.lxs
        "$bootstrap" call-task "$root/android-runtime/studio_stock_test_source.lxs" extract src/native.lxs | head -c -1 > "$mode/src/native.lxs"
        cat > verify-emitted.c <<'C'
#include <stdint.h>
extern int64_t lisp_entry(int64_t,int64_t,int64_t,int64_t,int64_t,int64_t,int64_t,int64_t);
int main(void) { return lisp_entry(2,7,3,4,5,6,9,10)!=EXPECTED; }
C
        timeout 15 "$qemu" ./launch "$mode" dispatch-scalar-invalid
        timeout 15 "$qemu" ./launch "$mode" dispatch-scalar-duplicate
        timeout 15 "$qemu" ./launch "$mode" dispatch-scalar-constant > emitted-constant.S
        timeout 15 "$qemu" ./launch "$mode" dispatch-scalar-function > emitted-function.S
        "$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -DEXPECTED=INT64_MIN \
            verify-emitted.c emitted-constant.S "$root/standalone-proof/bionic-test-tls.S" -o verify-constant
        "$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static -DEXPECTED=-65535 \
            verify-emitted.c emitted-function.S "$root/standalone-proof/bionic-test-tls.S" -o verify-function
        timeout 15 "$qemu" ./verify-constant
        timeout 15 "$qemu" ./verify-function
        for check in sum:9 tree:58; do
            name=${check%:*}
            expected=${check#*:}
            timeout 15 "$qemu" ./launch "$mode" "dispatch-scalar-$name" > "emitted-$name.S"
            "$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static "-DEXPECTED=$expected" \
                verify-emitted.c "emitted-$name.S" "$root/standalone-proof/bionic-test-tls.S" -o "verify-$name"
            timeout 15 "$qemu" "./verify-$name"
        done
        echo 'PASS: compiled Studio scalar IR emits working assembly for constants, bundled sum and nested arithmetic'
        cat > "$mode/src/scalar-preview.lxs" <<'LXS'
; The file action must emit one valid module, with a different label per form.
(defn sum ((a :i64) (b :i64)) :i64 (+ a b))
(* (- 7 3) (+ 1 4))
LXS
        timeout 15 "$qemu" ./launch "$mode" dispatch-file-build
        module="$mode/build-asm/src/scalar-preview.lxs/module.S"
        cat > verify-module.c <<'C'
#include <stdint.h>
extern int64_t laxis_form_1(int64_t,int64_t);
extern int64_t laxis_form_2(void);
int main(void) { return laxis_form_1(2,7)!=9 || laxis_form_2()!=20; }
C
        "$llvm/aarch64-linux-android26-clang" -Wall -Wextra -Werror -static \
            verify-module.c "$module" "$root/standalone-proof/bionic-test-tls.S" -o verify-module
        timeout 15 "$qemu" ./verify-module
        cp -- "$module" previous.S
        cat > "$mode/src/scalar-preview.lxs" <<'LXS'
(defn sum ((a :i64) (b :i64)) :i64 (- a b))
(random 10)
LXS
        timeout 15 "$qemu" ./launch "$mode" dispatch-file-build-reject
        cmp -- previous.S "$module"
        echo 'PASS: Studio builds and preserves an executable two-form ARM64 assembly preview'

        "$bootstrap" call-task "$root/android-runtime/studio_stock_test_source.lxs" extract tests/core.lxs | head -c -1 > "$mode/tests/core.lxs"
        timeout 15 "$qemu" ./launch "$mode" dispatch-stock
        printf '; edited after compile\n' >> "$mode/src/native.lxs"
        timeout 15 "$qemu" ./launch "$mode" dispatch-stock-stale

        rm -r -- "$mode/projects"
        rm -- "$mode/unsafe.lxs"
        timeout 15 "$qemu" ./launch "$mode" dispatch-migrate
        grep -Fxq '(adaptive-migration 1)' "$mode/ide/layout-adaptive-v231.lisp"
        test -s "$mode/ide/layout.lxd" && test -s "$mode/ide/layout-active.lxd"
        timeout 15 "$qemu" ./launch "$mode" dispatch-migrate
        # A custom legacy document must be backed up before adaptive activation.
        awk '/^  \(compact /{skip=1} /^  \(toolbar /{skip=0} !skip' "$mode/ide/stock-layout.lxd" > custom-layout.lxd
        cp -- custom-layout.lxd "$mode/ide/layout.lxd"
        cp -- custom-layout.lxd "$mode/ide/layout-active.lxd"
        rm -- "$mode/ide/layout-adaptive-v231.lisp"
        timeout 15 "$qemu" ./launch "$mode" dispatch-migrate-legacy
        cmp -- custom-layout.lxd "$mode/ide/layout-backups/1-draft.lxd"
        cmp -- custom-layout.lxd "$mode/ide/layout-backups/1-active.lxd"
        timeout 15 "$qemu" ./launch "$mode" dispatch-fail
    fi
    if [[ $mode == fail ]]; then
        rm -- "$mode/ide/layout-preferences.lxd"
        timeout 15 "$qemu" ./launch "$mode" missing
        printf '%s\n' '(invalid)' > "$mode/ide/layout-preferences.lxd"
        timeout 15 "$qemu" ./launch "$mode" malformed
        printf '%s\n' '(lxd (kind layout-preferences) (name "layout-preferences") (payload (unknown false)))' > "$mode/ide/layout-preferences.lxd"
        timeout 15 "$qemu" ./launch "$mode" unknown
    fi
done
echo "PASS: ARM64 native launch loads Studio state, attaches services, and calls the compiled entry"
echo "PASS: native entry reads saved preferences and rejects invalid workspace paths"
echo "PASS: wrong entry ABI, invalid workspace, restart, and entry errors fail at the correct phase"
