#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/build-diagnostics.sh"
if [[ ${1:-} == --staged-scope ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --staged-scope LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    bin=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin
    clang="$bin/aarch64-linux-android26-clang"
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-staged-scope-proof "$boot" "$work/git-scope.S"
    "$clang" -static "$work/git-scope.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -o "$work/git-scope"
    "$clang" -Wl,--no-undefined,-z,max-page-size=16384 "$work/git-scope.S" -o "$work/android-pie"
    "$bin/llvm-readelf" --dynamic "$work/android-pie" > "$work/shared"
    ! grep -F 'Shared library: [libz.so]' "$work/shared"
    "$runner" "$work/git-scope"
    printf '%s\n' 'Verified scoped staged query ownership, stale rejection and safe presentation.'
    exit 0
fi
if [[ ${1:-} == --staged-reply-decode ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --staged-reply-decode LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    bin=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin
    clang="$bin/aarch64-linux-android26-clang"
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-staged-reply-decoder-proof "$boot" "$work/git-decode.S"
    "$clang" -static "$work/git-decode.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -o "$work/git-decode"
    "$clang" -Wl,--no-undefined,-z,max-page-size=16384 "$work/git-decode.S" -o "$work/android-pie"
    "$bin/llvm-readelf" --dynamic "$work/android-pie" > "$work/shared"
    ! grep -F 'Shared library: [libz.so]' "$work/shared"
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-staged-reply-proof "$boot" "$work/git-reply.S"
    "$clang" -static "$work/git-reply.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -lz -o "$work/git-reply"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    decode() { "$runner" "$work/git-decode" < "$work/input" > "$work/actual"; }
    frame() { printf 'LAXIS-GIT-STAGED/1 STAGED %s %s\n' "$1" "$2" > "$work/input"; }
    footer() { printf 'END\n' >> "$work/input"; }
    reject() {
        local expected="$1" rc=0
        decode || rc=$?
        [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
    }
    for algo in sha1 sha256; do
        dir="$work/$algo"
        git init -q --template= -b main --object-format="$algo" -- "$dir"
        (
            cd -- "$dir"
            git config user.name Fixture
            git config user.email native-fixture@example.invalid
            mkdir -p nested
            printf '%s\n' old > nested/edit
            printf '%s\n' remove > nested/old
            git add -- nested; git commit -qm base
            git pack-objects --window=0 --all .git/objects/pack/pack >/dev/null
            git prune-packed
            printf '%s\n' changed > nested/edit
            : > $'nested/new\377\nname'
            rm nested/old; git add -A -- nested
            "$runner" "$work/git-reply" > "$work/input"
            {
                printf '0 3\n'
                printf 'M 6e65737465642f65646974\tnested/edit\n'
                printf 'A 6e65737465642f6e6577ff0a6e616d65\t%s\n' 'nested/new\xff\x0aname'
                printf 'D 6e65737465642f6f6c64\tnested/old\n'
            } > "$work/expected"
            decode; cmp -- "$work/expected" "$work/actual"
        )
    done
    frame 0 2
    printf '%s\n' 'A 612271756f7465' 'M 625c63' >> "$work/input"; footer
    { printf '0 2\n'; printf 'A 612271756f7465\t%s\n' 'a\"quote'; printf 'M 625c63\t%s\n' 'b\\c'; } > "$work/expected"
    decode; cmp -- "$work/expected" "$work/actual"
    for status in 0 1 2 3 4 5 6; do
        frame "$status" 0; footer; printf '%s 0\n' "$status" > "$work/expected"
        decode; cmp -- "$work/expected" "$work/actual"
    done
    for cnt in '' 00 01 +1 -1 ' 1' '1 ' 1x; do frame 0 "$cnt"; footer; reject 3; done
    frame 0 9217; footer; reject 4
    frame 0 99999999999; footer; reject 4
    for status in 7 9 10 -1 x; do frame "$status" 0; footer; reject 3; done
    frame 0 0; footer; printf 'x' >> "$work/input"; reject 3
    frame 0 0; printf END >> "$work/input"; reject 3
    frame 0 0; printf 'END\r\n' >> "$work/input"; reject 3
    printf 'LAXIS-GIT-STAGED/2 STAGED 0 0\nEND\n' > "$work/input"; reject 3
    printf 'LAXIS-GIT-STAGED/1 WORKTREE 0 0\nEND\n' > "$work/input"; reject 3
    frame 5 1; printf 'A 61\n' >> "$work/input"; footer; reject 3
    frame 0 0; printf 'M 61\n' >> "$work/input"; footer; reject 3
    frame 0 2; printf 'A 61\n' >> "$work/input"; footer; reject 3
    frame 0 2; printf 'A 61\nM 61\n' >> "$work/input"; footer; reject 3
    frame 0 2; printf 'A 62\nM 61\n' >> "$work/input"; footer; reject 3
    for row in 'Q 61' 'A  61' 'A 6' 'A 6A' 'A 6g' 'A ' 'A 00' 'A 2f61' 'A 612f' \
        'A 612f2f62' 'A 2e' 'A 612f2e2e2f62' 'A 612f2e4749542f62'; do
        frame 0 2; printf '%s\n' 'A 60' "$row" >> "$work/input"; footer; reject 3
    done
    # Canonical frame at the byte cap with safe 255-byte path components.
    # Eight 4095-byte paths exceed by 42 encoded bytes, trim the last by 21.
    seg=$(head -c 255 /dev/zero | tr '\000' a)
    frame 0 8
    for ((i=1;i<=8;i++)); do
        printf -v path '%02d%s' "$i" "${seg:2}"
        for ((j=1;j<16;j++)); do path+="/$seg"; done
        if [[ $i == 8 ]]; then path=${path:0:4074}; fi
        printf 'M ' >> "$work/input"
        printf '%s' "$path" | od -An -v -tx1 | tr -d ' \n' >> "$work/input"
        printf '\n' >> "$work/input"
    done
    footer
    [[ $(wc -c < "$work/input") == 65536 ]]
    decode; [[ $(wc -l < "$work/actual") == 9 ]]
    printf x >> "$work/input"; reject 4
    printf '%s\n' 'Verified native staged reply decoder: canonical frame, exact raw bytes, safe display and zero partial rows.'
    exit 0
fi
if [[ ${1:-} == --staged-cli ]]; then
    (( $# == 3 || $# == 4 )) || { echo "Usage: $0 --staged-cli LINKED_ARM64_CLI QEMU_AARCH64 [PRIOR_LINKED_CLI]" >&2; exit 2; }
    cli=$(realpath -- "$2")
    runner=$(realpath -- "$3")
    old=${4:-}
    if [[ -n $old ]]; then old=$(realpath -- "$old"); fi
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    for algo in sha1 sha256; do
        dir="$work/$algo"
        git init -q --template= -b main --object-format="$algo" -- "$dir"
        (
            cd -- "$dir"
            root=$(pwd -P)
            run() { "$runner" "$cli" "$@" > "$work/actual" 2> "$work/error"; }
            expect() {
                local status="$1"
                shift
                printf 'LAXIS-GIT-STAGED/1 STAGED %s 0\nEND\n' "$status" > "$work/expected"
                run git-local-staged "$@"
                cmp -- "$work/expected" "$work/actual"
                [[ ! -s "$work/error" ]]
            }
            bad() {
                local rc=0
                run git-local-staged "$@" || rc=$?
                [[ "$rc" == 2 && ! -s "$work/actual" && ! -s "$work/error" ]]
            }
            expect 0 "$root"
            bad
            bad .
            bad "$root" extra
            bad "$root"$'\n'
            mkdir nested
            expect 1 "$root/nested"
            (cd -- nested; expect 1 "$root"; expect 1 "$(pwd -P)")
            git config user.name Fixture
            git config user.email native-fixture@example.invalid
            printf '%s\n' old > nested/existing
            git add -- nested; git commit -qm base
            git branch topic
            git pack-objects --window=0 --all .git/objects/pack/pack >/dev/null
            git prune-packed
            printf '%s\n' new > $'nested/new\377\nname'
            printf '%s\n' modified > nested/existing
            git add -- nested
            git diff --cached --no-renames --name-status -z > "$work/rows"
            : > "$work/body"
            count=0
            while IFS= read -r -d '' op && IFS= read -r -d '' path; do
                printf '%s ' "$op" >> "$work/body"
                printf '%s' "$path" | od -An -v -tx1 | tr -d ' \n' >> "$work/body"
                printf '\n' >> "$work/body"
                count=$((count+1))
            done < "$work/rows"
            { printf 'LAXIS-GIT-STAGED/1 STAGED 0 %s\n' "$count"; cat "$work/body"; printf 'END\n'; } > "$work/expected"
            run git-local-staged "$root"
            cmp -- "$work/expected" "$work/actual"
            [[ ! -s "$work/error" ]]
            run git-local-branch
            printf '%s\n' '* main' '  topic' > "$work/expected"
            cmp -- "$work/expected" "$work/actual"
            if [[ -n $old ]]; then "$runner" "$old" git-local-branch > "$work/reference"; cmp -- "$work/reference" "$work/actual"; fi
            run git-local-discover "$root"
            printf 'Local repository\nLAXIS-REPO:%s\n[exit 0]' "$root" > "$work/expected"
            cmp -- "$work/expected" "$work/actual"
            if [[ -n $old ]]; then "$runner" "$old" git-local-discover "$root" > "$work/reference"; cmp -- "$work/reference" "$work/actual"; fi
            printf '\n[include]\n path = /not-read\n' >> .git/config
            expect 2 "$root"
        )
    done
    printf '%s\n' 'Verified actual fixed CLI staged selector and unchanged discover/branch outputs.'
    exit 0
fi
if [[ ${1:-} == --staged-reply ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --staged-reply LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    bin=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin
    clang="$bin/aarch64-linux-android26-clang"
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-staged-reply-proof "$boot" "$work/git-staged-reply.S"
    "$clang" -static "$work/git-staged-reply.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -lz -o "$work/git-staged-reply"
    "$clang" -Wl,--no-undefined,-z,max-page-size=16384 "$work/git-staged-reply.S" -lz -o "$work/android-pie"
    "$bin/llvm-readelf" --dynamic "$work/android-pie" > "$work/shared"
    grep -Fq 'Shared library: [libz.so]' "$work/shared"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    for algo in sha1 sha256; do
        dir="$work/$algo/current"
        git init -q --template= -b main --object-format="$algo" -- "$dir"
        (
            cd -- "$dir"
            touch laxis-proof-stage-reply-root
            run() { "$runner" "$work/git-staged-reply" "$@" > "$work/actual"; }
            expect() {
                local status="$1"
                shift
                printf 'LAXIS-GIT-STAGED/1 STAGED %s 0\nEND\n' "$status" > "$work/expected"
                run "$@"; cmp -- "$work/expected" "$work/actual"
            }
            oracle() {
                git diff --cached --no-renames --name-status -z > "$work/rows"
                : > "$work/body"
                count=0
                while IFS= read -r -d '' op && IFS= read -r -d '' path; do
                    printf '%s ' "$op" >> "$work/body"
                    printf '%s' "$path" | od -An -v -tx1 | tr -d ' \n' >> "$work/body"
                    printf '\n' >> "$work/body"
                    count=$((count+1))
                done < "$work/rows"
                {
                    printf 'LAXIS-GIT-STAGED/1 STAGED 0 %s\n' "$count"
                    cat "$work/body"
                    printf 'END\n'
                } > "$work/expected"
                run; cmp -- "$work/expected" "$work/actual"
            }
            expect 0 # unborn with no index is a scoped, valid empty stage
            git config user.name Fixture
            git config user.email native-fixture@example.invalid
            mkdir -p nested/inner
            printf '%s\n' old > nested/inner/m
            printf '%s\n' old > nested/d
            git add nested; git commit -qm base
            expect 0
            pack=$(git pack-objects --window=0 --all .git/objects/pack/pack)
            packidx=".git/objects/pack/pack-$pack.idx"
            git prune-packed
            printf '%s\n' changed > nested/inner/m
            printf '%s\n' raw > $'nested/inner/new\377\nname'
            rm nested/d
            git add -A -- nested
            oracle
            grep -Fxq 'A 6e65737465642f696e6e65722f6e6577ff0a6e616d65' "$work/actual"
            chmod u+w "$packidx"
            mkdir "$work/saved-$algo"
            cp .git/config .git/HEAD .git/index "$packidx" "$work/saved-$algo/"
            expect 5 move-config; cat "$work/saved-$algo/config" > .git/config
            expect 5 move-head; cat "$work/saved-$algo/HEAD" > .git/HEAD
            expect 5 move-index; cat "$work/saved-$algo/index" > .git/index
            expect 5 move-pack; cat "$work/saved-$algo/pack-$pack.idx" > "$packidx"
            expect 5 move-root; mv -- ../renamed ../current
            oracle
            mkdir "$work/held-pack-$algo"
            mv -- "${packidx%.idx}.pack" "$packidx" "$work/held-pack-$algo/"
            expect 6 # absent from this bounded local scope, not globally absent
            mv -- "$work/held-pack-$algo/"* .git/objects/pack/
            oracle
            printf '\n[include]\n path = /not-read\n' >> .git/config
            expect 2
            cat "$work/saved-$algo/config" > .git/config
            printf '\n[core\n' >> .git/config
            expect 3
            cat "$work/saved-$algo/config" > .git/config
            mv .git/index "$work/held-$algo"
            expect 1 # missing index is not considered empty for existing HEAD
            mv "$work/held-$algo" .git/index
            segment=$(printf '%0200d' 0)
            path="$segment/$segment/$segment"
            mkdir -p "$path"
            for ((i=1;i<=64;i++)); do : > "$path/$i"; done
            git add -- "$path"
            expect 4 # frame is too large; no partial staged rows
        )
    done
    printf '%s\n' 'Verified sealed staged-only ASCII frames, exact raw paths, stale checks and bounded errors.'
    exit 0
fi
if [[ ${1:-} == --object-format ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --object-format LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    bin=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin
    clang="$bin/aarch64-linux-android26-clang"
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-object-format-proof "$boot" "$work/git-object-format.S"
    "$clang" -static "$work/git-object-format.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -o "$work/git-object-format"
    "$clang" -Wl,--no-undefined,-z,max-page-size=16384 "$work/git-object-format.S" -o "$work/android-pie"
    "$bin/llvm-readelf" --dynamic "$work/android-pie" > "$work/shared"
    ! grep -F 'Shared library: [libz.so]' "$work/shared"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    for algo in sha1 sha256; do
        dir="$work/$algo"
        git init -q --template= -b main --object-format="$algo" -- "$dir"
        (
            cd -- "$dir"
            run() { "$runner" "$work/git-object-format" "$@" > "$work/actual"; }
            expect() {
                local expected="$1" rc=0
                shift
                run "$@" || rc=$?
                [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
            }
            ok() { printf '%s\n' "$1" > "$work/expected"; run; cmp -- "$work/expected" "$work/actual"; }
            ok "$(git rev-parse --show-object-format)" # unborn, no index or objects
            rmdir .git/objects/pack .git/objects/info
            ok "$algo"
            mkdir .git/objects/info .git/objects/pack
            mkdir -p nested
            (cd nested; expect 2) # never follow a parent or GIT_DIR
            (export GIT_DIR='' GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=extensions.objectformat GIT_CONFIG_VALUE_0=sha256; ok "$algo")
            cp .git/config "$work/original"
            git config user.name 'Fixture # safe'
            git remote add origin https://example.invalid/repo
            git config remote.origin.promisor false
            ok "$(git rev-parse --show-object-format)"
            version=0; [[ $algo == sha1 ]] || version=1
            {
                printf '\357\273\277[CoRe] \t; note\r\n\tRepositoryFormatVersion = "%s" # local\r\n' "$version"
                printf '\tBare = OFF\r\n[remote "origin"]\r\n\turl = "unused # literal"'
                if [[ $algo == sha256 ]]; then printf '\r\n[Extensions]\r\n\tObjectFormat = "sha256"'; fi
            } > .git/config
            ok "$algo"
            for marker in commondir gitdir config.worktree; do
                touch ".git/$marker"; expect 5; rm ".git/$marker"
                ln -s "$work/never" ".git/$marker"; expect 5; rm ".git/$marker"
            done
            for marker in alternates http-alternates; do
                touch ".git/objects/info/$marker"; expect 5; rm ".git/objects/info/$marker"
            done
            replace() { cat "$work/original" > .git/config; printf '%b' "$1" >> .git/config; }
            replace '\n[include]\n path = /not-read\n'; expect 5
            replace '\n[InClUdEiF "onbranch:main"]\n path = /not-read\n'; expect 5
            replace '\n[extensions]\n refStorage = reftable\n'; expect 5
            replace '\n[extensions]\n compatObjectFormat = sha1\n'; expect 5
            replace '\n[extensions]\n partialClone = origin\n'; expect 5
            replace '\n[extensions]\n worktreeConfig = true\n'; expect 5
            replace '\n[remote "origin"]\n promisor = true\n'; expect 5
            replace '\n[core]\n worktree = /not-read\n'; expect 5
            replace '\n[core]\n bare = true\n'; expect 5
            replace '\n[core]\n repositoryformatversion = 1\n'; expect 3
            replace '\n[extensions\n'; expect 3
            replace '\n[user]\n name = "unterminated\n'; expect 3
            replace '\n[user]\n name = foo\\\n [extensions]\n'; expect 5
            replace '\n[user]\n name = foo\000bar\n'; expect 3
            printf '[core]\n repositoryformatversion=0\n[extensions]\n objectformat=sha256\n' > .git/config
            expect 5
            printf '[core]\n repositoryformatversion=1\n[extensions]\n objectformat=SHA256\n' > .git/config
            expect 5
            printf '[core]\n repositoryformatversion=2\n' > .git/config; expect 5
            printf '[core]\n repositoryformatversion=1\n' > .git/config; ok sha1
            truncate -s 65537 .git/config; expect 4
            printf '# ' > .git/config
            head -c 4096 /dev/zero | tr '\000' x >> .git/config
            expect 4
            rm .git/config
            expect 2
            ln -s "$work/original" .git/config; expect 2; rm .git/config
            cp "$work/original" .git/config
            expect 2 race
            cat "$work/original" > .git/config
            ok "$algo"
            mv .git "$work/git-directory-$algo"
            printf 'gitdir: %s\n' "$work/git-directory-$algo" > .git
            expect 5 # never open the linked target
            rm .git
            ln -s "$work/git-directory-$algo" .git; expect 5
        )
    done
    printf '%s\n' 'Verified descriptor-bound local Git object format for ordinary SHA-1/SHA-256 checkouts.'
    exit 0
fi
if [[ ${1:-} == --staged-v2 ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --staged-v2 LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    bin=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin
    clang="$bin/aarch64-linux-android26-clang"
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-staged-v2-proof "$boot" "$work/git-staged-v2.S"
    "$clang" -static "$work/git-staged-v2.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -lz -o "$work/git-staged-v2"
    "$clang" -Wl,--no-undefined,-z,max-page-size=16384 "$work/git-staged-v2.S" -lz -o "$work/android-pie"
    "$bin/llvm-readelf" --dynamic "$work/android-pie" > "$work/shared"
    grep -Fq 'Shared library: [libz.so]' "$work/shared"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    for algo in sha1 sha256; do
        dir="$work/$algo"
        git init -q --template= -b main --object-format="$algo" -- "$dir"
        (
            cd -- "$dir"
            git config user.name Fixture
            git config user.email native-fixture@example.invalid
            git config core.filemode true
            run() { "$runner" "$work/git-staged-v2" "$algo" "$@" > "$work/actual"; }
            expect() {
                local expected="$1" rc=0
                shift
                run "$@" || rc=$?
                [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
            }
            oracle() {
                git diff --cached --no-renames --name-status -z > "$work/expected"
                run; cmp -- "$work/expected" "$work/actual"
            }
            mkdir -p nested/inner
            printf '%s\n' change > nested/inner/m
            printf '%s\n' remove > nested/inner/d
            printf '%s\n' mode > nested/x
            git add .
            oracle # unborn
            git commit -qm base
            head=$(git rev-parse HEAD)
            child=$(git rev-parse HEAD:nested/inner)
            pack=$(git pack-objects --window=0 --all .git/objects/pack/pack)
            packidx=".git/objects/pack/pack-$pack.idx"
            file() { printf '.git/objects/%s/%s\n' "${1:0:2}" "${1:2}"; }
            printf '%s\n' changed > nested/inner/m
            printf '%s\n' new > $'nested/inner/a-\303\251'
            chmod +x nested/x
            rm nested/inner/d
            git add -A
            printf 'unstaged only\n' >> nested/inner/m
            mkdir -p "$work/saved-$algo"
            oracle # truly loose HEAD + tree
            rm -- "$(file "$child")"
            oracle # loose HEAD/parent trees, packed nested child
            cp "$(file "$head")" "$work/saved-$algo/head-object"
            git prune-packed
            oracle # genuinely packed HEAD + every source tree
            git pack-refs --all
            oracle # packed branch reference
            git checkout -q --detach
            oracle # detached HEAD, same staged state
            mkdir -p -- "$(dirname -- "$(file "$head")")"
            cat "$work/saved-$algo/head-object" > "$(file "$head")"
            chmod u+w "$(file "$head")"
            printf '\000' | dd of="$(file "$head")" bs=1 conv=notrunc status=none
            expect 2 # never substitute good packed data for a corrupt loose object
            rm -- "$(file "$head")"
            oracle
            chmod u+w "$packidx"
            cp .git/HEAD .git/index "$packidx" "$work/saved-$algo/"
            expect 5 move-head
            cat "$work/saved-$algo/HEAD" > .git/HEAD
            expect 5 move-index
            cat "$work/saved-$algo/index" > .git/index
            expect 5 move-pack
            cat "$work/saved-$algo/pack-$pack.idx" > "$packidx"
            oracle
        )
    done
    printf '%s\n' 'Verified opt-in staged V2 against Git --cached for mixed SHA-1/SHA-256; no worktree status.'
    exit 0
fi
if [[ ${1:-} == --stage-object ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --stage-object LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    bin=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin
    clang="$bin/aarch64-linux-android26-clang"
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-stage-object-proof "$boot" "$work/stage-object.S"
    "$clang" -static "$work/stage-object.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -lz -o "$work/stage-object"
    "$clang" -Wl,--no-undefined,-z,max-page-size=16384 "$work/stage-object.S" -lz -o "$work/android-pie"
    "$bin/llvm-readelf" --dynamic "$work/android-pie" > "$work/shared"
    grep -Fq 'Shared library: [libz.so]' "$work/shared"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    for algo in sha1 sha256; do
        dir="$work/$algo"
        git init -q --template= -b main --object-format="$algo" -- "$dir"
        (
            cd -- "$dir"
            git config user.name Fixture
            git config user.email native-fixture@example.invalid
            mkdir -p x/y
            printf '%s\n' fixture > x/y/a
            git add x; git commit -qm base
            commit=$(git rev-parse HEAD)
            tree=$(git rev-parse HEAD:x/y)
            blob=$(git rev-parse HEAD:x/y/a)
            git tag -am fixture current-tag
            tag=$(git rev-parse current-tag)
            filler=$(head -c 1000 /dev/urandom | git hash-object -w --stdin)
            pack=$(printf '%s\n' "$commit" "$tree" "$blob" "$tag" "$filler" | git pack-objects --window=0 .git/objects/pack/pack)
            index=".git/objects/pack/pack-$pack.idx"
            bytes=$(( $(wc -c < "$index") + $(wc -c < ".git/objects/pack/pack-$pack.pack") ))
            (( bytes <= 4000 && 2*bytes > 4000 ))
            file() { printf '.git/objects/%s/%s\n' "${1:0:2}" "${1:2}"; }
            run() { "$runner" "$work/stage-object" "$algo" "$@" > "$work/actual"; }
            expect() {
                local expected="$1" rc=0
                shift
                run "$@" || rc=$?
                [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
            }
            oracle() {
                local oid kind num
                : > "$work/expected"
                for oid in "$@"; do
                    kind=$(git cat-file -t "$oid")
                    case "$kind" in blob) num=1;; tree) num=2;; commit) num=3;; tag) num=4;; esac
                    printf '%s %s\n' "$num" "$(git cat-file -s "$oid")" >> "$work/expected"
                    git cat-file "$kind" "$oid" >> "$work/expected"
                done
                run "$@"; cmp -- "$work/expected" "$work/actual"
            }
            # Distinct routes in one exact transaction, and no stage parser
            # changes: same normalized result shape in either direction.
            oracle "$commit" "$tree" # both loose
            rm -- "$(file "$tree")"
            oracle "$commit" "$tree"
            oracle "$tree" "$commit"
            absent=$(printf absent | git hash-object --stdin)
            expect 1 "$tree" "$absent"
            chmod u+w "$(file "$commit")"
            printf '\000' | dd of="$(file "$commit")" bs=1 conv=notrunc status=none
            expect 3 "$tree" "$commit" # corrupt loose must not silently use pack
            rm -- "$(file "$commit")" "$(file "$blob")" "$(file "$tag")"
            oracle "$commit" "$tree"
            oracle "$tag" "$blob"
            expect 4 "$commit" "$tree" pack-budget
            first=$(head -c 60 /dev/urandom | git hash-object -w --stdin)
            second=$(head -c 60 /dev/urandom | git hash-object -w --stdin)
            (( $(wc -c < "$(file "$first")") < 100 && $(wc -c < "$(file "$second")") < 100 ))
            (( $(wc -c < "$(file "$first")") + $(wc -c < "$(file "$second")") > 100 ))
            oracle "$first" "$second"
            expect 4 "$first" "$second" loose-budget
            chmod u+w "$index"
            expect 2 "$commit" "$tree" race # catalogue verified after both reads
            run "$first" "$second" # unused malformed pack cannot affect loose hits
            cmp -- "$work/expected" "$work/actual"
        )
    done
    printf '%s\n' 'Verified mixed Git staged object transactions for SHA-1/SHA-256 (object-owner proof only).'
    exit 0
fi
if [[ ${1:-} == --pack-lookup ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --pack-lookup LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    bin=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin
    clang="$bin/aarch64-linux-android26-clang"
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-pack-lookup-proof "$boot" "$work/git-lookup.S"
    "$clang" -static "$work/git-lookup.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -lz -o "$work/git-lookup"
    "$clang" -Wl,--no-undefined,-z,max-page-size=16384 "$work/git-lookup.S" -lz -o "$work/android-pie"
    "$bin/llvm-readelf" --dynamic "$work/android-pie" > "$work/shared"
    grep -Fq 'Shared library: [libz.so]' "$work/shared"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    for algo in sha1 sha256; do
        dir="$work/$algo"
        width=20; [[ $algo == sha1 ]] || width=32
        git init -q --template= -b main --object-format="$algo" -- "$dir"
        (
            cd -- "$dir"
            packdir=.git/objects/pack
            run() { "$runner" "$work/git-lookup" "$algo" "$@" > "$work/actual"; }
            expect() {
                local expected="$1" rc=0
                shift
                run "$@" || rc=$?
                [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
            }
            absent=$(printf absent | git hash-object --stdin)
            expect 1 "$absent"
            empty=$(git pack-objects "$packdir/pack" < /dev/null)
            expect 1 "$absent"
            rm -- "$packdir/pack-$empty.idx" "$packdir/pack-$empty.pack"
            : > "$work/records"
            for word in third first second; do
                oid=$(printf '%s\n' "$word" | git hash-object -w --stdin)
                id=$(printf '%s\n' "$oid" | git pack-objects "$packdir/pack")
                printf '%s %s\n' "$id" "$oid" >> "$work/records"
            done
            sort -o "$work/records" "$work/records"
            read -r first first_oid < "$work/records"
            read -r last last_oid < <(tail -n1 "$work/records")
            expected_blob() {
                printf 'blob %s\n' "$(git cat-file -s "$1")" > "$work/expected"
                git cat-file blob "$1" >> "$work/expected"
                run "$1"; cmp -- "$work/expected" "$work/actual"
            }
            expected_blob "$first_oid"; expected_blob "$last_oid"
            expect 1 "$absent"
            pack="$packdir/pack-$first.pack"
            idx="$packdir/pack-$first.idx"
            chmod u+w "$pack" "$idx"
            cp "$pack" "$work/restore.pack"
            cp "$idx" "$work/restore.idx"
            printf '\000' | dd of="$pack" bs=1 seek=12 conv=notrunc status=none
            expect 3 "$last_oid"; expect 3 "$absent"
            cat "$work/restore.pack" > "$pack"
            printf '\000' | dd of="$idx" bs=1 conv=notrunc status=none
            expect 3 "$last_oid"
            # Internally valid, correctly checksummed index but impossible
            # first offset. This too must fail even when the OID is not indexed.
            size=$(wc -c < "$idx")
            head -c "$((size-width))" "$work/restore.idx" > "$work/tampered"
            printf '\000\000\000\015' | dd of="$work/tampered" bs=1 seek="$((1032+width+4))" conv=notrunc status=none
            cat "$work/tampered" > "$idx"
            openssl dgst "-$algo" -binary "$work/tampered" >> "$idx"
            expect 3 "$last_oid"; expect 3 "$absent"
            cat "$work/restore.idx" > "$idx"
            expect 2 "$last_oid" race
            cmp -s -- "$idx" "$work/restore.idx" && exit 1
            cat "$work/restore.idx" > "$idx"
            expected_blob "$last_oid"
            expect 1 "$absent"
            git config user.name Fixture
            git config user.email native-fixture@example.invalid
            seq 1 8000 > data; git add data; git commit -qm base
            printf 'new line\n' >> data; git add data; git commit -qm next
            delta_pack=$(git pack-objects --delta-base-offset --all "$packdir/pack")
            git verify-pack -v -- "$packdir/pack-$delta_pack.idx" > "$work/delta-rows"
            delta_oid=$(awk '$2=="blob" && NF==7 {print $1; exit}' "$work/delta-rows")
            [[ -n "$delta_oid" ]]
            expected_blob "$delta_oid"
            expect 1 "$absent"

            if [[ $algo == sha256 ]]; then
                for ((i=1;i<=3;i++)); do
                    oid=$(head -c 720896 /dev/urandom | git hash-object -w --stdin)
                    printf '%s\n' "$oid" | git pack-objects "$packdir/pack" >/dev/null
                done
                expect 4 "$absent"
            fi
        )
    done
    printf '%s\n' 'Verified sorted SHA-1/SHA-256 packed object lookup and bounded primary-pack absence.'
    exit 0
fi
if [[ ${1:-} == --pack-catalogue ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --pack-catalogue LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    bin=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin
    clang="$bin/aarch64-linux-android26-clang"
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-pack-catalogue-proof "$boot" "$work/git-catalogue.S"
    "$clang" -static "$work/git-catalogue.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -o "$work/git-catalogue"
    "$clang" -Wl,--no-undefined,-z,max-page-size=16384 "$work/git-catalogue.S" -o "$work/android-pie"
    "$bin/llvm-readelf" --dynamic "$work/android-pie" > "$work/shared"
    ! grep -F 'Shared library: [libz.so]' "$work/shared"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    for algo in sha1 sha256; do
        dir="$work/$algo"
        git init -q --template= -b main --object-format="$algo" -- "$dir"
        (
            cd -- "$dir"
            packdir=.git/objects/pack
            run() { "$runner" "$work/git-catalogue" "$algo" "$@" > "$work/actual"; }
            ok() { run; cmp -- "$work/expected" "$work/actual"; }
            reject() {
                local expected="$1" rc=0
                shift
                run "$@" || rc=$?
                [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
            }
            : > "$work/expected"; ok
            touch "$packdir/multi-pack-index"; reject 5; rm "$packdir/multi-pack-index"
            mkdir "$packdir/multi-pack-index.d"; reject 5; rmdir "$packdir/multi-pack-index.d"
            for word in third first second; do
                oid=$(printf '%s\n' "$word" | git hash-object -w --stdin)
                id=$(printf '%s\n' "$oid" | git pack-objects "$packdir/pack")
                printf '%s\n' "$id" >> "$work/expected"
            done
            sort -o "$work/expected" "$work/expected"; ok
            git multi-pack-index write; ok
            path="$packdir/pack-$id"
            for suffix in rev bitmap mtimes keep; do touch "$path.$suffix"; done
            ok
            touch "$path.promisor"; reject 5; rm "$path.promisor"
            touch "$packdir/tmp_pack_fixture"; reject 5; rm "$packdir/tmp_pack_fixture"
            touch "$packdir/tmp_idx_fixture"; reject 5; rm "$packdir/tmp_idx_fixture"
            mv "$path.pack" "$work/moved.pack"; reject 3
            ln -s "$work/moved.pack" "$path.pack"; reject 2; rm "$path.pack"
            ln "$work/moved.pack" "$path.pack"; reject 3; rm "$path.pack"
            mkdir "$path.pack"; reject 3; rmdir "$path.pack"
            mv "$work/moved.pack" "$path.pack"
            mv "$path.idx" "$work/moved.idx"; reject 3
            ln -s "$work/moved.idx" "$path.idx"; reject 2; rm "$path.idx"
            mv "$work/moved.idx" "$path.idx"
            touch "$packdir/pack-${id^^}.idx"; reject 3; rm "$packdir/pack-${id^^}.idx"
            touch "$packdir/unverified.pack"; reject 3; rm "$packdir/unverified.pack"
            touch "$path.unrecognized"; reject 3; rm "$path.unrecognized"
            mv "$path.pack" "$work/moved.pack"
            truncate -s 1048577 "$path.pack"; reject 4; rm "$path.pack"
            touch "$path.pack"; reject 3; rm "$path.pack"
            mv "$work/moved.pack" "$path.pack"
            ok
            first=$(head -n1 "$work/expected")
            chmod u+w "$packdir/pack-$first.idx"
            cp "$packdir/pack-$first.idx" "$work/restore.idx"
            reject 2 race
            cmp -s -- "$packdir/pack-$first.idx" "$work/restore.idx" && exit 1
            # Stable bytes after mutation do not imply Git content validity.
            ok
            cat "$work/restore.idx" > "$packdir/pack-$first.idx"
            ok
            for ((i=1;i<=62;i++)); do
                printf -v fake '%0*x' "${#id}" "$i"
                touch "$packdir/pack-$fake.idx" "$packdir/pack-$fake.pack"
            done
            reject 4
            mv "$packdir" "$work/pack-over-cap-$algo"
            ln -s "$work/pack-over-cap-$algo" "$packdir"; reject 2
        )
    done
    printf '%s\n' 'Verified stable sorted SHA-1/SHA-256 pack filename pairs only; object contents not verified.'
    exit 0
fi
if [[ ${1:-} == --git-delta ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --git-delta LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    bin=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin
    clang="$bin/aarch64-linux-android26-clang"
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-delta-proof "$boot" "$work/delta.S"
    "$clang" -static "$work/delta.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -lz -o "$work/delta"
    "$clang" -Wl,--no-undefined,-z,max-page-size=16384 "$work/delta.S" -lz -o "$work/android-pie"
    "$bin/llvm-readelf" --dynamic "$work/android-pie" > "$work/shared"
    grep -Fq 'Shared library: [libz.so]' "$work/shared"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    for algo in sha1 sha256; do
        dir="$work/$algo"
        width=20; [[ $algo == sha1 ]] || width=32
        git init -q --template= -b main --object-format="$algo" -- "$dir"
        (
            cd -- "$dir"
            git config user.name Fixture
            git config user.email native-fixture@example.invalid
            seq 1 8000 > data; git add data; git commit -qm base
            printf 'new line\n' >> data
            git add data; git commit -qm next
            for flag in --delta-base-offset --no-delta-base-offset; do
                hash=$(git pack-objects "$flag" --all .git/objects/pack/pack)
                entry=".git/objects/pack/pack-$hash"
                git verify-pack -v -- "$entry.idx" > "$work/verify"
                git show-index --object-format="$algo" < "$entry.idx" > "$work/rows"
                count=0
                while read -r oid tag bytes zipped offset depth base; do
                    [[ $tag == blob && $depth == 1 && -n $base ]] || continue
                    end=$(($(wc -c < "$entry.pack") - width))
                    end=$(awk -v start="$offset" -v end="$end" '$1>start && $1<end {end=$1} END{print end}' "$work/rows")
                    byte=$(od -An -tu1 -N1 -j "$offset" -- "$entry.pack")
                    kind=$(( (byte >> 4) & 7 ))
                    amount=$((byte & 15)); factor=16; pos=$((offset+1))
                    while (( byte & 128 )); do
                        byte=$(od -An -tu1 -N1 -j "$pos" -- "$entry.pack")
                        amount=$((amount + (byte & 127) * factor)); pos=$((pos+1)); factor=$((factor*128))
                    done
                    if [[ $flag == --delta-base-offset ]]; then
                        [[ $kind == 6 ]]
                        byte=$(od -An -tu1 -N1 -j "$pos" -- "$entry.pack"); pos=$((pos+1))
                        while (( byte & 128 )); do
                            byte=$(od -An -tu1 -N1 -j "$pos" -- "$entry.pack"); pos=$((pos+1))
                        done
                    else
                        [[ $kind == 7 ]]
                        pos=$((pos+width))
                    fi
                    git cat-file blob "$base" > "$work/base"
                    git cat-file blob "$oid" > "$work/expected"
                    dd if="$entry.pack" bs=1 skip="$pos" count="$((end-pos))" status=none > "$work/zipped"
                    cat "$work/base" "$work/zipped" | "$runner" "$work/delta" \
                        "$(wc -c < "$work/base")" "$((end-pos))" "$(wc -c < "$work/expected")" "$amount" > "$work/actual"
                    cmp -- "$work/expected" "$work/actual"
                    count=$((count+1))
                done < "$work/verify"
                (( count > 0 ))
                rm -- "$entry.idx" "$entry.pack"
            done
        )
    done
    raw() {
        printf '%b' "$2" > "$work/program"
        cat "$1" "$work/program" | "$runner" "$work/delta" \
            "$(wc -c < "$1")" "$(wc -c < "$work/program")" "$3" > "$work/actual"
    }
    bad() {
        local rc=0
        raw "$1" "$2" "$3" || rc=$?
        [[ $rc == 3 && ! -s "$work/actual" ]]
    }
    : > "$work/empty"
    raw "$work/empty" '\000\000' 0
    [[ ! -s "$work/actual" ]]
    # Long alternating opcode/value stream verifies stack-constant traversal.
    printf '\000\200\200\010' > "$work/program"
    head -c 262144 /dev/zero | tr '\000' '\001' >> "$work/program"
    "$runner" "$work/delta" 0 262148 131072 < "$work/program" > "$work/actual"
    head -c 131072 /dev/zero | tr '\000' '\001' > "$work/expected"
    cmp -- "$work/expected" "$work/actual"
    printf abcd > "$work/base"
    raw "$work/base" '\004\004\221\001\002\002XY' 4
    printf bcXY > "$work/expected"; cmp -- "$work/expected" "$work/actual"
    head -c 65536 /dev/zero | tr '\000' x > "$work/base-large"
    raw "$work/base-large" '\200\200\004\200\200\004\200' 65536
    cmp -- "$work/base-large" "$work/actual"
    bad "$work/base" '\004\002\001X\000' 2 # after a valid prefix, canary unchanged
    bad "$work/base" '\005\001\001X' 1     # mismatched base size
    bad "$work/base" '\204\000\001\001X' 1 # non-minimal size
    bad "$work/base" '\004\200\200\200\377\001\001X' 1
    bad "$work/base" '\004\002\002X' 2     # truncated insert
    bad "$work/base" '\004\002\001X' 2     # incomplete result
    bad "$work/base" '\004\001\001XY' 1    # trailing program bytes
    bad "$work/base" '\004\002\221\003\002' 2 # copy runs off base
    bad "$work/base" '\004\001\230\377\001' 1 # high-order offset exceeds base
    bad "$work/base" '\004\001\220' 1      # truncated copy field
    bad "$work/base" '\004\002\221\001\002' 1 # smaller destination cap
    printf '%s\n' 'Verified strict delta application against Git OFS/REF streams for SHA-1/SHA-256; no base resolution.'
    exit 0
fi
if [[ ${1:-} == --packed-object ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --packed-object LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    bin=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin
    clang="$bin/aarch64-linux-android26-clang"
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-packed-object-proof "$boot" "$work/object.S"
    "$clang" -static "$work/object.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -lz -o "$work/packed-object"
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-pack-index-proof "$boot" "$work/binder.S"
    "$clang" -static "$work/binder.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -o "$work/binder"
    "$clang" -Wl,--no-undefined,-z,max-page-size=16384 "$work/object.S" -lz -o "$work/android-pie"
    "$bin/llvm-readelf" --dynamic "$work/android-pie" > "$work/shared"
    grep -Fq 'Shared library: [libz.so]' "$work/shared"
    ! grep -Eq 'Shared library:.*(libc\+\+|libstdc)' "$work/shared"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    for algo in sha1 sha256; do
        dir="$work/$algo"
        width=20; [[ $algo == sha1 ]] || width=32
        git init -q --template= -b main --object-format="$algo" -- "$dir"
        (
            cd -- "$dir"
            git config user.name Fixture
            git config user.email native-fixture@example.invalid
            seq 1 8000 > data; : > empty
            empty_oid=$(git hash-object empty)
            git add data empty && git commit -qm base
            printf 'new line\n' >> data
            git add data && git commit -qm next
            git tag -am fixture current-tag
            packdir=.git/objects/pack
            mkdir -p "$packdir"
            run() { "$runner" "$work/packed-object" "$algo" "$pack" "$1"; }
            run_delta() { "$runner" "$work/packed-object" "$algo" "$pack" "$1" delta; }
            expect_delta_fail() {
                local expected="$1" rc=0
                run_delta "$2" > "$work/actual" || rc=$?
                [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
            }
            expect_fail() {
                local expected="$1" rc=0
                run "$2" > "$work/actual" || rc=$?
                [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
            }
            pack=$(git pack-objects --window=0 --all "$packdir/pack")
            git show-index --object-format="$algo" < "$packdir/pack-$pack.idx" > "$work/rows"
            : > "$work/kinds"
            while read -r offset oid crc; do
                kind=$(git cat-file -t "$oid")
                printf '%s\n' "$kind" >> "$work/kinds"
                printf '%s %s\n' "$kind" "$(git cat-file -s "$oid")" > "$work/expected"
                git cat-file "$kind" "$oid" >> "$work/expected"
                run "$oid" > "$work/actual"
                cmp -- "$work/expected" "$work/actual"
            done < "$work/rows"
            [[ $(sort -u "$work/kinds" | tr '\n' ' ') == 'blob commit tag tree ' ]]
            printf 'blob 0\n' > "$work/expected"; run "$empty_oid" > "$work/actual"
            cmp -- "$work/expected" "$work/actual"
            rm -- "$packdir/pack-$pack.idx" "$packdir/pack-$pack.pack"
            for flag in --delta-base-offset --no-delta-base-offset; do
                pack=$(git pack-objects "$flag" --all "$packdir/pack")
                git verify-pack -v -- "$packdir/pack-$pack.idx" > "$work/verify"
                git show-index --object-format="$algo" < "$packdir/pack-$pack.idx" > "$work/rows"
                delta_oid=$(awk 'NF==7 {print $1; exit}' "$work/verify")
                [[ -n "$delta_oid" ]]
                offset=$(awk -v oid="$delta_oid" '$2==oid {print $1}' "$work/rows")
                byte=$(od -An -tu1 -N1 -j "$offset" -- "$packdir/pack-$pack.pack")
                kind=$(( (byte >> 4) & 7 ))
                if [[ $flag == --delta-base-offset ]]; then [[ $kind == 6 ]]; else [[ $kind == 7 ]]; fi
                expect_fail 5 "$delta_oid"
                kind=$(git cat-file -t "$delta_oid")
                printf '%s %s\n' "$kind" "$(git cat-file -s "$delta_oid")" > "$work/expected"
                git cat-file "$kind" "$delta_oid" >> "$work/expected"
                run_delta "$delta_oid" > "$work/actual"
                cmp -- "$work/expected" "$work/actual"
                # Re-sign the original index with a false target OID; the
                # binder and correct base still match but target hash must fail.
                idx="$packdir/pack-$pack.idx"
                row=$(awk -v oid="$delta_oid" '$2==oid {print NR-1}' "$work/rows")
                last=$((1032+row*width+width-1))
                size=$(wc -c < "$idx")
                old=$(od -An -tu1 -N1 -j "$last" -- "$idx")
                new=$(printf '%02x' "$((old ^ 1))")
                false_oid="${delta_oid:0:${#delta_oid}-2}$new"
                head -c "$((size-width))" "$idx" > "$work/false-idx"
                printf '%b' "\x$new" | dd of="$work/false-idx" bs=1 seek="$last" conv=notrunc status=none
                chmod u+w "$idx"
                cat "$work/false-idx" > "$idx"
                openssl dgst "-$algo" -binary "$work/false-idx" >> "$idx"
                "$runner" "$work/binder" "$algo" "$pack" "$false_oid" bind > "$work/actual"
                expect_delta_fail 3 "$false_oid"

                rm -- "$packdir/pack-$pack.idx" "$packdir/pack-$pack.pack"
            done
            # One-entry index with a rehashed but false OID, actual pack unchanged.
            pack=$(printf '%s\n' "$empty_oid" | git pack-objects "$packdir/pack")
            idx="$packdir/pack-$pack.idx"
            size=$(wc -c < "$idx")
            last=$((1032 + width - 1))
            old=$(od -An -tu1 -N1 -j "$last" -- "$idx")
            new=$(printf '%02x' "$((old ^ 1))")
            false_oid="${empty_oid:0:${#empty_oid}-2}$new"
            head -c "$((size-width))" "$idx" > "$work/false-idx"
            printf '%b' "\x$new" | dd of="$work/false-idx" bs=1 seek="$last" conv=notrunc status=none
            chmod u+w "$idx"
            cat "$work/false-idx" > "$idx"
            openssl dgst "-$algo" -binary "$work/false-idx" >> "$idx"
            expect_fail 3 "$false_oid"
            expect_fail 1 "$empty_oid"
            # Re-hash synthetic one-record packs and indexes after mutating
            # their compressed member. The real binder should pass, while
            # the ordinary-object parser must reject each internal format.
            old_pack="$packdir/pack-$pack.pack"
            head -c 12 "$old_pack" > "$work/pack-header"
            packed_size=$(wc -c < "$old_pack")
            dd if="$old_pack" bs=1 skip=13 count="$((packed_size-width-13))" status=none > "$work/member-z"
            one_member() {
                local x crc pos
                printf '%b' "$1" > "$work/member"
                cat "$work/member-z" >> "$work/member"
                printf '%b' "$2" >> "$work/member"
                cat "$work/pack-header" "$work/member" > "$work/body"
                pack=$(openssl dgst "-$algo" "$work/body" | awk '{print $NF}')
                cat "$work/body" > "$packdir/pack-$pack.pack"
                openssl dgst "-$algo" -binary "$work/body" >> "$packdir/pack-$pack.pack"
                cp "$work/false-idx" "$work/idx-body"
                printf '%b' "\x$(printf '%02x' "$old")" | dd of="$work/idx-body" bs=1 seek="$last" conv=notrunc status=none
                # gzip trailer gives standard IEEE CRC32 in little endian.
                crc=$(gzip -n -c "$work/member" | tail -c8 | od -An -N4 -tx1)
                read -ra x <<< "$crc"
                for pos in 0 1 2 3; do
                    printf '%b' "\x${x[3-pos]}" |
                        dd of="$work/idx-body" bs=1 seek="$((1032+width+pos))" conv=notrunc status=none
                done
                openssl dgst "-$algo" -binary "$work/body" |
                    dd of="$work/idx-body" bs=1 seek="$((size-2*width))" conv=notrunc status=none
                cat "$work/idx-body" > "$packdir/pack-$pack.idx"
                openssl dgst "-$algo" -binary "$work/idx-body" >> "$packdir/pack-$pack.idx"
                "$runner" "$work/binder" "$algo" "$pack" "$empty_oid" bind > "$work/actual"
                printf '12 %s\n' "$(wc -c < "$work/member")" > "$work/expected"
                cmp -- "$work/expected" "$work/actual"
                if [[ $# == 2 ]]; then expect_fail 3 "$empty_oid"; else expect_delta_fail "$3" "$empty_oid"; fi
            }
            one_member '\120' ''       # reserved type 5
            one_member '\260\000' ''  # nonminimal size continuation
            one_member '\260\200\200\177' '' # size over the cap
            one_member '\061' ''        # declares one byte, stream yields zero
            one_member '\060' '\000'    # valid stream plus trailing input
            hex_bytes() { sed 's/../\\x&/g' <<< "$1"; }
            one_member '\140\000' '' 3 # zero OFS distance
            one_member "\160$(hex_bytes "$empty_oid")" '' 5 # self-reference
            external_oid=$(printf missing | git hash-object --stdin)
            one_member "\160$(hex_bytes "$external_oid")" '' 5 # external REF
            be32() { local hex; printf -v hex '%08x' "$1"; printf '%b' "\x${hex:0:2}\x${hex:2:2}\x${hex:4:2}\x${hex:6:2}"; }
            crc32be() {
                local x
                read -ra x < <(gzip -n -c "$1" | tail -c8 | od -An -N4 -tx1)
                printf '%b' "\x${x[3]}\x${x[2]}\x${x[1]}\x${x[0]}"
            }
            two_members() {
                local peer="$1" prefix_a prefix_b offset2 j
                # Both CRC-authenticated members are deltas. First points out
                # of the pack or back to the second; second points to first.
                printf '%b' "\162$(hex_bytes "$peer")" > "$work/first"
                printf '%b' "\162$(hex_bytes "$external_oid")" > "$work/second"
                cat "$work/member-z" >> "$work/first"
                cat "$work/member-z" >> "$work/second"
                offset2=$((12 + $(wc -c < "$work/first")))
                { head -c 8 "$work/pack-header"; be32 2; cat "$work/first" "$work/second"; } > "$work/body"
                pack=$(openssl dgst "-$algo" "$work/body" | awk '{print $NF}')
                cat "$work/body" > "$packdir/pack-$pack.pack"
                openssl dgst "-$algo" -binary "$work/body" >> "$packdir/pack-$pack.pack"
                prefix_a=$((16#${external_oid:0:2})); prefix_b=$((16#${empty_oid:0:2}))
                {
                    printf '\377tOc'; be32 2
                    for ((j=0; j<256; j++)); do be32 "$(( (prefix_a<=j) + (prefix_b<=j) ))"; done
                    if [[ "$external_oid" < "$empty_oid" ]]; then
                        printf '%b' "$(hex_bytes "$external_oid$empty_oid")"
                        crc32be "$work/first"; crc32be "$work/second"
                        be32 12; be32 "$offset2"
                    else
                        printf '%b' "$(hex_bytes "$empty_oid$external_oid")"
                        crc32be "$work/second"; crc32be "$work/first"
                        be32 "$offset2"; be32 12
                    fi
                    printf '%b' "$(hex_bytes "$pack")"
                } > "$work/idx-body"
                cat "$work/idx-body" > "$packdir/pack-$pack.idx"
                openssl dgst "-$algo" -binary "$work/idx-body" >> "$packdir/pack-$pack.idx"
                "$runner" "$work/binder" "$algo" "$pack" "$empty_oid" bind > "$work/actual"
                printf '%s %s\n' "$offset2" "$(wc -c < "$work/second")" > "$work/expected"
                cmp -- "$work/expected" "$work/actual"
                expect_delta_fail 5 "$empty_oid"
            }
            two_members "$(printf outside | git hash-object --stdin)" # nested delta, external root
            two_members "$empty_oid" # two-member cycle


        )
    done
    printf '%s\n' 'Verified ordinary and one-level same-pack OFS/REF objects for SHA-1/SHA-256.'
    exit 0
fi
if [[ ${1:-} == --pack-index-v2 ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --pack-index-v2 LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    bin=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin
    clang="$bin/aarch64-linux-android26-clang"
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-pack-index-proof "$boot" "$work/git-pack-index.S"
    "$clang" -static "$work/git-pack-index.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -o "$work/git-pack-index"
    "$clang" -Wl,--no-undefined,-z,max-page-size=16384 "$work/git-pack-index.S" -o "$work/android-pie"
    "$bin/llvm-readelf" --dynamic "$work/android-pie" > "$work/shared"
    ! grep -F 'Shared library: [libz.so]' "$work/shared"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    for algo in sha1 sha256; do
        dir="$work/$algo"
        width=20; [[ $algo == sha1 ]] || width=32
        git init -q --template= -b main --object-format="$algo" -- "$dir"
        (
            cd -- "$dir"
            for ((i=1;i<=9;i++)); do
                printf 'fixture pack object %s\n' "$i" | git hash-object -w --stdin
            done > "$work/ids"
            pack=$(git pack-objects .git/objects/pack/pack < "$work/ids")
            base=".git/objects/pack/pack-$pack"
            idx="$base.idx"
            git show-index --object-format="$algo" < "$idx" > "$work/records"
            count=$(wc -l < "$work/records")
            [[ "$count" == 9 ]]
            first_oid=$(awk 'NR==1 {print $2}' "$work/records")
            absent=$(printf absent | git hash-object --stdin)
            run() { "$runner" "$work/git-pack-index" "$algo" "$pack" "$1"; }
            expect_fail() {
                local expected="$1" rc=0
                run "$2" > "$work/actual" || rc=$?
                [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
            }
            compare() {
                while read -r offset oid crc; do
                    printf '%s %s\n' "$offset" "${crc:1:${#crc}-2}" > "$work/expected"
                    run "$oid" > "$work/actual"
                    cmp -- "$work/expected" "$work/actual"
                done < "$work/records"
            }
            compare
            expect_fail 1 "$absent"
            bind() { "$runner" "$work/git-pack-index" "$algo" "$pack" "$1" bind; }
            expect_bind_fail() {
                local expected="$1" rc=0
                bind "$2" > "$work/actual" || rc=$?
                [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
            }
            compare_spans() {
                local end
                end=$(($(wc -c < "$base.pack") - width))
                sort -n "$work/records" | awk -v end="$end" \
                    'NR>1 {print previous, offset, $1-offset} {offset=$1; previous=$2}
                     END {print previous, offset, end-offset}' > "$work/spans"
                while read -r oid offset length; do
                    printf '%s %s\n' "$offset" "$length" > "$work/expected"
                    bind "$oid" > "$work/actual"
                    cmp -- "$work/expected" "$work/actual"
                done < "$work/spans"
            }
            compare_spans
            expect_bind_fail 1 "$absent"
            # Git generates valid 64-bit offset slots even for a small pack
            # when the testing threshold is reduced. Verify all real rows.
            git index-pack --index-version=2,1 -o "$base.high.idx" "$base.pack" >/dev/null
            size=$(wc -c < "$base.high.idx")
            [[ "$size" -gt $(wc -c < "$idx") ]]
            cp "$base.high.idx" "$work/index-original-$algo"
            mv -f "$base.high.idx" "$idx"
            chmod u+w "$idx"
            compare
            # A matching index candidate is deliberately not pack verification.
            mv "$base.pack" "$work/pack-temporary"
            compare
            expect_bind_fail 2 "$first_oid"
            mv "$work/pack-temporary" "$base.pack"
            compare_spans
            cp "$base.pack" "$work/original-$algo.pack"
            chmod u+w "$base.pack"
            printf '\000' | dd of="$base.pack" bs=1 seek=12 conv=notrunc status=none
            expect_bind_fail 3 "$first_oid"
            head -c 20 "$work/original-$algo.pack" > "$base.pack"
            expect_bind_fail 3 "$first_oid"
            rm "$base.pack"
            ln -s "$work/original-$algo.pack" "$base.pack"
            expect_bind_fail 2 "$first_oid"
            rm "$base.pack"
            cp "$work/original-$algo.pack" "$base.pack"
            body=$((size - width))
            offset_table=$((1032 + count * (width + 4)))
            crc_table=$((1032 + count * width))
            high_table=$((offset_table + 4 * count))
            original="$work/index-original-$algo"
            make_body() { head -c "$body" -- "$original" > "$work/index-body"; }
            resign() {
                cat "$work/index-body" > "$idx"
                openssl dgst "-$algo" -binary "$work/index-body" >> "$idx"
            }
            # Synthetic candidate above 4 GiB; its bytes have not been opened.
            make_body
            printf '\000\000\000\001\000\000\000\020' |
                dd of="$work/index-body" bs=1 seek="$high_table" conv=notrunc status=none
            resign
            run "$first_oid" > "$work/actual"
            awk 'NR==1 {gsub(/[()]/,"",$3); print "4294967312 " $3}' "$work/records" > "$work/expected"
            cmp -- "$work/expected" "$work/actual"
            expect_bind_fail 3 "$first_oid"
            make_body
            printf '\000\000\000\000' |
                dd of="$work/index-body" bs=1 seek="$crc_table" conv=notrunc status=none
            resign; expect_bind_fail 3 "$first_oid"
            make_body
            dd if="$original" of="$work/index-body" bs=1 skip="$high_table" seek="$((high_table + 8))" \
                count=8 conv=notrunc status=none
            resign; expect_fail 3 "$first_oid"
            make_body
            printf '\200\177\377\377' | dd of="$work/index-body" bs=1 seek="$offset_table" conv=notrunc status=none
            resign; expect_fail 3 "$first_oid"
            make_body
            dd if="$original" of="$work/index-body" bs=1 skip="$offset_table" seek="$((offset_table + 4))" \
                count=4 conv=notrunc status=none
            resign; expect_fail 3 "$first_oid"
            make_body
            printf '\200' | dd of="$work/index-body" bs=1 seek="$high_table" conv=notrunc status=none
            resign; expect_fail 3 "$first_oid"
            make_body
            dd if="$original" of="$work/index-body" bs=1 skip=1032 seek="$((1032 + width))" \
                count="$width" conv=notrunc status=none
            resign; expect_fail 3 "$first_oid"
            make_body
            printf '\001' | dd of="$work/index-body" bs=1 seek=8 conv=notrunc status=none
            resign; expect_fail 3 "$first_oid"
            make_body
            printf '\000' | dd of="$work/index-body" bs=1 seek="$((body - width))" conv=notrunc status=none
            resign; expect_fail 3 "$first_oid"
            cp "$original" "$idx"
            printf '\001' | dd of="$idx" bs=1 seek="$crc_table" conv=notrunc status=none
            expect_fail 3 "$first_oid"
            head -c 1031 "$original" > "$idx"
            expect_fail 3 "$first_oid"
            rm "$idx"
            ln -s "$original" "$idx"
            expect_fail 2 "$first_oid"
            rm "$idx"
            cp "$original" "$idx"
            mv .git/objects/pack .git/objects/pack-real
            ln -s pack-real .git/objects/pack
            expect_fail 2 "$first_oid"
            expect_bind_fail 2 "$first_oid"
            if [[ "$algo" == sha256 ]]; then
                # Exercise the byte loop with a member much larger than the
                # native stack; normal Git compression keeps this under 1 MiB.
                rm .git/objects/pack
                mv .git/objects/pack-real .git/objects/pack
                rm -- "$base.idx" "$base.pack"
                large_oid=$(head -c 786432 /dev/urandom | git hash-object -w --stdin)
                pack=$(printf '%s\n' "$large_oid" | git pack-objects .git/objects/pack/pack)
                base=".git/objects/pack/pack-$pack"
                git show-index --object-format="$algo" < "$base.idx" > "$work/records"
                [[ $(wc -c < "$base.pack") -gt 780000 ]]
                compare_spans
                chmod u+w "$base.pack"
                truncate -s 1048577 "$base.pack"
                expect_bind_fail 2 "$large_oid"
            fi
        )
    done
    echo 'Verified SHA-1/SHA-256 pack index candidates and exact pack member spans; no object inflation.'
    exit 0
fi
if [[ ${1:-} == --staged-loose ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --staged-loose LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    clang=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-staged-proof "$boot" "$work/git-staged.S"
    "$clang" -static "$work/git-staged.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -lz -o "$work/git-staged"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    export GIT_AUTHOR_NAME='Offline Git fixture' GIT_AUTHOR_EMAIL=fixture@example.invalid
    export GIT_COMMITTER_NAME="$GIT_AUTHOR_NAME" GIT_COMMITTER_EMAIL="$GIT_AUTHOR_EMAIL"
    for algo in sha1 sha256; do
        dir="$work/$algo"
        git init -q --template= -b main --object-format="$algo" -- "$dir"
        (
            cd -- "$dir"
            run() { "$runner" "$work/git-staged" "$algo"; }
            compare() {
                git diff --cached --no-renames --name-status -z > "$work/expected"
                run > "$work/actual"
                cmp -- "$work/expected" "$work/actual"
            }
            expect_fail() {
                local expected="$1" rc=0
                run > "$work/actual" || rc=$?
                [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
            }
            mkdir -p 'src/inner'
            printf initial > 'src/inner/α'
            printf tree-order > src-neighbor
            printf worktree > only-worktree
            printf removed > removed
            printf rename > rename-me
            printf chmod > executable
            name=$(printf 'raw-\377')
            printf raw > "$name"
            printf newline > $'line\nbreak'
            git -c index.version=2 add -- .
            compare # unborn + staged index, all additions
            git commit -qm initial
            base=$(git rev-parse HEAD)
            compare # verified empty staged result, not a clean verdict
            printf changed >> only-worktree
            compare # unstaged file changes never affect this comparison
            printf changed > 'src/inner/α'
            rm removed
            mv rename-me renamed
            printf new > new
            chmod +x executable
            git add -A -- .
            compare # additions, removals, edits, mode-only edits, rename as D+A
            git pack-refs --all
            compare # packed symbolic reference; its objects are still loose
            another=$(git commit-tree "$(git write-tree)" -p "$base" <<< second)
            git update-ref refs/heads/main "$another"
            compare # loose ref overrides the old packed ref
            git update-ref refs/heads/main "$base"
            git checkout --detach -q
            compare
            cp .git/HEAD "$work/head"
            printf '%s' "$base" > .git/HEAD
            expect_fail 2
            cp "$work/head" .git/HEAD
            mv .git/HEAD .git/HEAD-real
            ln -s HEAD-real .git/HEAD
            expect_fail 2
            rm .git/HEAD; mv .git/HEAD-real .git/HEAD
            cp .git/index "$work/index-staged"
            mv .git/index .git/index-real
            ln -s index-real .git/index
            expect_fail 17
            rm .git/index; mv .git/index-real .git/index
            ln -s new index-link
            git add -- index-link
            expect_fail 2
            git rm --cached -q -- index-link
            rm index-link
            oid=$(git hash-object -w --stdin <<< conflict)
            printf '100644 %s 1\tmerge conflict\n100644 %s 2\tmerge conflict\n' "$oid" "$oid" |
                git update-index --index-info
            expect_fail 2
            cp "$work/index-staged" .git/index
            link_tree=$(printf '120000 blob %s\tlink\n' "$oid" | git mktree)
            link_commit=$(git commit-tree "$link_tree" <<< unsupported)
            printf '%s\n' "$link_commit" > .git/HEAD
            expect_fail 2
            bad_tree=$(printf '100644 truncated\000' | git hash-object -w --literally -t tree --stdin)
            bad_commit=$(printf 'tree %s\n\nproof\n' "$bad_tree" | git hash-object -w --literally -t commit --stdin)
            printf '%s\n' "$bad_commit" > .git/HEAD
            expect_fail 2
            many=$(
                for ((i=0;i<1025;i++)); do printf '100644 blob %s\tentry-%04d\n' "$oid" "$i"; done |
                    git mktree
            )
            many_commit=$(git commit-tree "$many" <<< cap)
            printf '%s\n' "$many_commit" > .git/HEAD
            expect_fail 3
            cp "$work/head" .git/HEAD
            compare
            # Keep HEAD and its root loose but force a nested subtree into
            # a real pack: native refusal must not leak partial prior rows.
            subtree=$(git rev-parse HEAD:src/inner)
            git cat-file -e "$subtree"
            printf '%s\n' "$subtree" | git pack-objects .git/objects/pack/pack > /dev/null
            rm -- ".git/objects/${subtree:0:2}/${subtree:2}"
            git cat-file -e "$subtree"
            git diff --cached --no-renames --name-status -z > "$work/expected"
            [[ -s "$work/expected" ]]
            expect_fail 4
        )
    done
    echo 'Verified bounded loose staged changes for SHA-1/SHA-256; unsupported or packed-only inputs publish nothing.'
    exit 0
fi
if [[ ${1:-} == --loose-object ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --loose-object LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    bin=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin
    clang="$bin/aarch64-linux-android26-clang"
    runner=$(realpath -- "$4")
    # Query the NDK header's AArch64 record offsets without compiling an object.
    "$clang" -x c -include zlib.h -Xclang -fdump-record-layouts-complete -fsyntax-only /dev/null > "$work/abi"
    awk '
        /[|] struct z_stream_s$/ { seen=1; next }
        seen && $NF=="next_in"   && $1==0  { count++ }
        seen && $NF=="avail_in"  && $1==8  { count++ }
        seen && $NF=="total_in"  && $1==16 { count++ }
        seen && $NF=="next_out"  && $1==24 { count++ }
        seen && $NF=="avail_out" && $1==32 { count++ }
        seen && $NF=="total_out" && $1==40 { count++ }
        seen && /sizeof=112, align=8/ { valid=(count==6); exit }
        END { exit !valid }
    ' "$work/abi"
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-loose-object-proof "$boot" "$work/git-loose.S"
    "$clang" -static "$work/git-loose.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -lz -o "$work/git-loose"
    "$clang" -Wl,--no-undefined,-z,max-page-size=16384 "$work/git-loose.S" -lz -o "$work/android-pie"
    "$bin/llvm-readelf" --dynamic "$work/android-pie" > "$work/shared"
    grep -F 'Shared library: [libz.so]' "$work/shared"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    export GIT_AUTHOR_NAME='Offline Git fixture' GIT_AUTHOR_EMAIL=fixture@example.invalid
    export GIT_COMMITTER_NAME="$GIT_AUTHOR_NAME" GIT_COMMITTER_EMAIL="$GIT_AUTHOR_EMAIL"
    for algo in sha1 sha256; do
        dir="$work/$algo"
        git init -q --template= -b main --object-format="$algo" -- "$dir"
        (
            cd -- "$dir"
            run() { "$runner" "$work/git-loose" "$algo" "$1"; }
            expect_fail() {
                local expected="$1" rc=0
                run "$2" > "$work/actual" || rc=$?
                [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
            }
            compare() {
                { printf '%s\n' "$1"; git cat-file "$1" "$2"; } > "$work/expected"
                run "$2" > "$work/actual"
                cmp -- "$work/expected" "$work/actual"
            }
            blob=$(printf 'object\000content\n' | git hash-object -w --stdin)
            empty=$(git hash-object -w --stdin </dev/null)
            tree=$(printf '100644 blob %s\tfile\n' "$blob" | git mktree)
            commit=$(git commit-tree "$tree" <<< fixture)
            tag=$(printf 'object %s\ntype commit\ntag fixture\ntagger Fixture <fixture@example.invalid> 1 +0000\n\nproof\n' \
                "$commit" | git mktag)
            compare blob "$blob"
            compare blob "$empty"
            compare tree "$tree"
            compare commit "$commit"
            compare tag "$tag"
            file=".git/objects/${blob:0:2}/${blob:2}"
            cp "$file" "$work/original"
            chmod u+w "$work/original"
            chmod u+w "$file"
            printf junk >> "$file"; expect_fail 3 "$blob"
            cat "$work/original" "$work/original" > "$file"; expect_fail 3 "$blob"
            head -c -1 "$work/original" > "$file"; expect_fail 3 "$blob"
            cp "$work/original" "$file"
            bogus=$(printf unrelated | git hash-object --stdin)
            dest=".git/objects/${bogus:0:2}/${bogus:2}"
            mkdir -p -- "$(dirname -- "$dest")"
            expect_fail 1 "$bogus"
            cp "$work/original" "$dest"; expect_fail 3 "$bogus"
            chmod u+w "$dest"
            truncate -s 1048577 "$dest"; expect_fail 2 "$bogus"
            rm "$dest"
            ln -s "$work/original" "$dest"; expect_fail 2 "$bogus"
            rm "$dest"
            malformed_wire() {
                local oid out
                oid=$(printf '%b' "$1" | openssl dgst "-$algo" -r); oid=${oid%% *}
                out=".git/objects/${oid:0:2}/${oid:2}"
                mkdir -p -- "$(dirname -- "$out")"
                printf '%b' "$2" > "$out"
                expect_fail 3 "$oid"
                rm "$out"
            }
            # Matching digests prove these are rejected on the canonical
            # object header, not merely on compressed bytes or object name.
            malformed_wire 'bogus 5\000bytes' '\170\234\113\312\117\057\055\126\060\145\110\252\054\111\055\006\000\040\037\004\235'
            malformed_wire 'blob 04\000test' '\170\234\113\312\311\117\122\060\060\141\050\111\055\056\001\000\030\361\003\344'
            malformed_wire 'blob 4\000three' '\170\234\113\312\311\117\122\060\141\050\311\050\112\115\005\000\031\345\004\014'
            big=$(head -c 1048576 /dev/zero | git hash-object -w --stdin)
            expect_fail 3 "$big"
            mv .git/objects .git/objects-private
            ln -s objects-private .git/objects
            expect_fail 2 "$blob"
            rm .git/objects; mv .git/objects-private .git/objects
            expect_fail 2 ../outside
            git update-ref refs/heads/main "$commit"
            git repack -ad
            git prune-packed
            git cat-file -e "$blob"
            expect_fail 1 "$blob"
        )
    done
    echo 'Verified native loose Git objects (SHA-1/SHA-256) and corruption/pack-only refusals; Android API26 uses system libz.'
    exit 0
fi
if [[ ${1:-} == --index-v2 ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --index-v2 LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    clang=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --git-index-v2-proof "$boot" "$work/git-index.S"
    "$clang" -static "$work/git-index.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -o "$work/git-index"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    for algo in sha1 sha256; do
        dir="$work/$algo"
        width=20; [[ $algo == sha1 ]] || width=32
        git init -q --template= -b main --object-format="$algo" -- "$dir"
        (
            cd -- "$dir"
            run() { "$runner" "$work/git-index" "${1:-$algo}"; }
            expect_fail() {
                local expected="$1" rc=0
                run "${2:-$algo}" > "$work/actual" || rc=$?
                [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
            }
            git write-tree >/dev/null
            git update-index --index-version 2
            # Empty indexes, if present, must publish a verified empty sequence.
            if [[ -f .git/index ]]; then run > "$work/actual"; [[ ! -s "$work/actual" ]]; fi
            printf ordinary > ordinary
            : > empty-file
            printf 'one\r\ntwo\r\n' > crlf-data
            printf executable > executable; chmod +x executable
            ln -s ordinary link
            mkdir 'nested folder'
            printf unicode > 'nested folder/中文 λ'
            raw=$(printf 'binary-\377')
            printf raw > "$raw"
            printf newline > $'newline\nname'
            git -c index.version=2 add -- .
            oid=$(git hash-object -w --stdin <<<conflict)
            printf '100644 %s 1\tmerge conflict\n100644 %s 2\tmerge conflict\n100755 %s 3\tmerge conflict\n' \
                "$oid" "$oid" "$oid" | git update-index --index-info
            tree=$(git mktree </dev/null)
            commit=$(git -c user.name='Offline Git fixture' -c user.email='fixture@example.invalid' \
                commit-tree "$tree" <<< fixture)
            git update-index --add --cacheinfo "160000,$commit,submodule"
            git ls-files --stage -z > "$work/expected"
            run > "$work/actual"
            cmp -- "$work/expected" "$work/actual"
            expect_blob() {
                local expected="$1" rc=0; shift
                "$runner" "$work/git-index" "$algo" raw-blob "$1" > "$work/actual" || rc=$?
                [[ "$rc" == "$expected" && ! -s "$work/actual" ]]
            }
            expect_blob 0 ordinary
            expect_blob 0 empty-file
            expect_blob 0 crlf-data
            expect_blob 0 'nested folder/中文 λ'
            expect_blob 0 "$raw"
            expect_blob 3 link
            expect_blob 3 submodule
            expect_blob 3 'merge conflict'
            expect_blob 5 ../outside
            expect_blob 5 untracked
            chmod -x executable
            expect_blob 0 executable
            mv ordinary old-ordinary
            expect_blob 2 ordinary
            printf altered! > ordinary
            expect_blob 1 ordinary
            rm ordinary; ln -s old-ordinary ordinary
            expect_blob 3 ordinary
            rm ordinary; mv old-ordinary ordinary
            truncate -s 1048576 ordinary
            expect_blob 3 ordinary
            printf ordinary > ordinary
            mv 'nested folder' pinned-directory
            ln -s pinned-directory 'nested folder'
            expect_blob 3 'nested folder/中文 λ'
            rm 'nested folder'; mv pinned-directory 'nested folder'
            printf samebytes > proof-race-target
            printf samebytes > proof-race-replacement
            rc=0; "$runner" "$work/git-index" "$algo" probe-race > "$work/actual" || rc=$?
            [[ "$rc" == 4 && ! -s "$work/actual" ]]
            rm proof-race-target
            cp .git/index "$work/index-original"
            size=$(wc -c < .git/index)
            body=$((size - width))
            make_body() { head -c "$body" -- "$work/index-original" > "$work/index-body"; }
            resign() {
                cat "$work/index-body" > .git/index
                openssl dgst "-$algo" -binary "$work/index-body" >> .git/index
            }
            make_body
            printf 'ZZZZ\000\000\000\000' >> "$work/index-body"
            resign
            run > "$work/actual"
            cmp -- "$work/expected" "$work/actual"
            make_body
            printf 'link\000\000\000\000' >> "$work/index-body"
            resign; expect_fail 16
            make_body
            printf 'TEST\000\000\000\004x' >> "$work/index-body"
            resign; expect_fail 15
            make_body
            printf '\003' | dd of="$work/index-body" bs=1 seek=7 conv=notrunc status=none
            resign; expect_fail 12
            make_body
            printf '\377\377\377\377' | dd of="$work/index-body" bs=1 seek=8 conv=notrunc status=none
            resign; expect_fail 13
            make_body
            printf '../' | dd of="$work/index-body" bs=1 seek="$((12 + 42 + width))" conv=notrunc status=none
            resign; expect_fail 14
            make_body
            printf '\100' | dd of="$work/index-body" bs=1 seek="$((12 + 40 + width))" conv=notrunc status=none
            resign; expect_fail 14
            make_body
            printf '\377' | dd of="$work/index-body" bs=1 seek=36 conv=notrunc status=none
            resign; expect_fail 14
            cp "$work/index-original" .git/index
            printf '\001' | dd of=.git/index bs=1 seek=32 conv=notrunc status=none
            expect_fail 11
            cp "$work/index-original" .git/index
            head -c "$width" /dev/zero | dd of=.git/index bs=1 seek="$body" conv=notrunc status=none
            expect_fail 11
            cp "$work/index-original" .git/index
            other=sha1; [[ $algo == sha256 ]] || other=sha256
            expect_fail 11 "$other"
            head -c 11 "$work/index-original" > .git/index
            expect_fail 13
            truncate -s 1048577 .git/index
            expect_fail 17
            rm .git/index
            ln -s "$work/index-original" .git/index
            expect_fail 17
        )
    done
    echo 'Verified native Git index v2: SHA-1/SHA-256, modes, merge stages, raw paths, raw tracked blobs and bounded refusals.'
    exit 0
fi
if [[ ${1:-} == --local-refs ]]; then
    (( $# == 4 )) || { echo "Usage: $0 --local-refs LAXIS_BOOTSTRAP NDK QEMU_AARCH64" >&2; exit 2; }
    root=$(cd -- "$(dirname -- "$0")/.." && pwd)
    work=$(mktemp -d)
    trap 'rm -rf -- "$work"' EXIT
    boot=$(realpath -- "$2")
    clang=$(realpath -- "$3")/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang
    runner=$(realpath -- "$4")
    bash "$root/compiler/laxis/build-standalone-aot-envelope-assembly.sh" \
        --studio-git-local-refs "$boot" "$work/git-local.S"
    "$clang" -static "$work/git-local.S" "$root/compiler/laxis/standalone-proof/bionic-test-tls.S" -o "$work/git-local"
    export LC_ALL=C GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null
    run() { (cd -- "$1"; "$runner" "$work/git-local"); }
    same() {
        git -C "$1" --no-pager branch --no-color > "$work/expected"
        run "$1" > "$work/actual"
        cmp -- "$work/expected" "$work/actual"
    }
    rejected() {
        if run "$1" > "$work/rejected"; then echo 'Invalid Git metadata was accepted' >&2; exit 1; fi
        [[ ! -s "$work/rejected" ]]
    }
    seed() {
        git init -q -b main --object-format="$2" -- "$1"
        same "$1"
        git -C "$1" -c user.name='Offline Git fixture' -c user.email='fixture@example.invalid' \
            commit -qm proof --allow-empty
        git -C "$1" branch nested/topic
        git -C "$1" branch ümlaut
        same "$1"
        git -C "$1" pack-refs --all
        git -C "$1" branch loose
        git -C "$1" -c user.name='Offline Git fixture' -c user.email='fixture@example.invalid' \
            commit -qm next --allow-empty
        same "$1"
    }
    seed "$work/sha1" sha1
    seed "$work/sha256" sha256
    discover() { (cd -- "$1"; "$runner" "$work/git-local" git-local-discover "$2"); }
    for fixture in "$work/sha1" "$work/sha256"; do
        printf 'Local repository\nLAXIS-REPO:%s\n[exit 0]' "$fixture" > "$work/expected"
        discover "$fixture" "$fixture" > "$work/actual"
        cmp -- "$work/expected" "$work/actual"
    done
    mkdir -p "$work/sha1/child" "$work/not-a-repo"
    for denied in "$work/sha1/child" "$work/not-a-repo"; do
        if discover "$denied" "$denied" > "$work/actual" 2> "$work/diagnostic"; then exit 1; fi
        [[ ! -s "$work/actual" ]]
    done
    if discover "$work/sha1" "$work/sha256" > "$work/actual" 2> "$work/diagnostic"; then exit 1; fi
    [[ ! -s "$work/actual" ]]
    git -C "$work/sha1" checkout --detach -q
    run "$work/sha1" > "$work/detached"
    [[ $(head -n 1 "$work/detached") == '* (HEAD detached)' ]]
    mkdir "$work/linked"
    printf 'gitdir: %s\n' "$work/sha1/.git" > "$work/linked/.git"
    rejected "$work/linked"
    if discover "$work/linked" "$work/linked" > "$work/actual" 2> "$work/diagnostic"; then exit 1; fi
    [[ ! -s "$work/actual" ]]
    mkdir "$work/symlink"
    ln -s "$work/sha1/.git" "$work/symlink/.git"
    rejected "$work/symlink"
    if discover "$work/symlink" "$work/symlink" > "$work/actual" 2> "$work/diagnostic"; then exit 1; fi
    [[ ! -s "$work/actual" ]]
    ln -s "$work/sha256/.git/HEAD" "$work/sha1/.git/refs/heads/symlink"
    rejected "$work/sha1"
    rm -- "$work/sha1/.git/refs/heads/symlink"
    printf 'invalid\n' > "$work/sha1/.git/refs/heads/broken"
    rejected "$work/sha1"
    mv -- "$work/sha256/.git/refs" "$work/sha256/.git/hidden-refs"
    ln -s hidden-refs "$work/sha256/.git/refs"
    rejected "$work/sha256"
    if discover "$work/sha256" "$work/sha256" > "$work/actual" 2> "$work/diagnostic"; then exit 1; fi
    [[ ! -s "$work/actual" ]]
    echo 'Native local branch refs match host Git for files-backend fixtures; unsupported metadata fails closed.'
    exit 0
fi
build_enable_diagnostics
native=$(realpath "$1")
cert=$(realpath "$2")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/bin" "$work/repo"
ln -s "$native/libnativelisp_git.so" "$work/bin/git"
ln -s "$native/libnativelisp_git_https.so" "$work/bin/git-remote-https"
ln -s "$native/libnativelisp_git_https.so" "$work/bin/git-remote-http"
run() { env -i HOME="$work" PATH="$work/bin:/system/bin:/system/xbin" LD_LIBRARY_PATH="$native" GIT_EXEC_PATH="$work/bin" GIT_SSL_CAINFO="$cert" GIT_CONFIG_NOSYSTEM=1 GIT_CONFIG_GLOBAL=/dev/null GIT_TERMINAL_PROMPT=0 GIT_TEMPLATE_DIR= "$@"; }
run "$work/bin/git" --version
run "$work/bin/git" -C "$work/repo" init --template= -b main
printf '%s\n' '(print 42)' > "$work/repo/main.lisp"
run "$work/bin/git" -C "$work/repo" add main.lisp
run "$work/bin/git" -C "$work/repo" -c user.name='Smoke Test' -c user.email='test@example.invalid' commit -m smoke
run "$work/bin/git" -C "$work/repo" log -1 --oneline
printf 'capabilities\n\n' | run "$work/bin/git-remote-https" origin https://github.com/example/example.git > "$work/capabilities"
grep -q '^fetch$' "$work/capabilities"
echo 'Staged Git local repository and HTTPS helper smoke tests passed under Termux UID (not APK UID or live GitHub).'
