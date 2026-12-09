#!/usr/bin/env bash
# Pass the candidate CLI, optionally prefixed by an ARM64 emulator.
set -euo pipefail
(( $# > 0 )) || { echo 'Expected the LAXIS CLI command' >&2; exit 2; }
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd "$work"
cli=("$@")
passed=0

check() {
    local source=$1 expected=$2 actual
    actual=$("${cli[@]}" eval "$source")
    if [[ $actual != "$expected" ]]; then
        printf 'FAIL: %s\nexpected %s, got %s\n' "$source" "$expected" "$actual" >&2
        exit 1
    fi
    passed=$((passed + 1))
}

check_error() {
    local source=$1 expected=$2 actual
    if actual=$("${cli[@]}" eval "$source" 2>&1) || [[ $actual != *"$expected"* ]]; then
        printf 'FAIL: %s\nexpected error containing %s, got %s\n' "$source" "$expected" "$actual" >&2
        exit 1
    fi
    passed=$((passed + 1))
}

check '[+ 1 (* 2 [+ 3 4])]' '15'
check '[list [+ 1 2](+ 3 4)[]]' '(3 7 ())'
check "'[[a . b] (c . [d]) []]" '((a . b) (c d) ())'
check '[let [[x 40]] [+ x 2]]' '42'
check '[+ 40 ; ignore all of these ] ) ([
 2]' '42'
check '[list "[not a list)]" "escaped \"[x]\""]' '("[not a list)]" "escaped \"[x]\"")'
check '`[list ,[+ 20 1] ,@[list 21]]' '(list 21 21)'
check '[read "[1 [2] (3)]"]' '(1 (2) (3))'
check '[list "😺 [)]" 42]' '("😺 [)]" 42)'
check_error '[read "[1] [2]"]' 'expected exactly one expression'
check '[do (assert-equal (syntax-location (read "[1]")) (syntax-location (read "(1)"))) true]' 'true'
check '[do [defmacro double [x] `[+ ,x ,x]] [double 21]]' '42'
check "[do [defclass BracketBox [] [value]] [slot [new BracketBox 42] 'value]]" '42'
check $'[+ 40 ; ignore mismatch ]\r\n 2]' '42'
check '[do [defreader v (items) `[list ,@items]] [eval [read "#@v[4 2]"]]]' '(4 2)'
check_error ']' 'unexpected ]'
check_error ')' 'unexpected )'
check_error '[1 2)' 'mismatched list delimiter: expected ], got )'
check_error '(1 [2) 3]' 'mismatched list delimiter: expected ], got )'
check_error '[1 (2] 3)' 'mismatched list delimiter: expected ), got ]'
check_error '[1 . 2)' 'mismatched list delimiter: expected ], got )'
check_error '[. 2]' 'dot requires a preceding item'
check_error '[1 . .]' 'invalid dotted tail'
check_error '[1 . 2 3]' 'expected closing bracket after dotted tail'
check_error '[1 [2]' 'unclosed list'
printf -v deep_open '%128s' ''
deep_close=${deep_open// /]}
deep_open=${deep_open// /[}
check_error "[read \"${deep_open}1${deep_close}\"]" 'reader nesting limit exceeded'
check_error $'[list\n  [1 2)]\n]' ':2:8: mismatched list delimiter: expected ], got )'

if [[ ${LAXIS_SQUARE_TEST_NATIVE:-1} == 1 ]]; then
    printf '%s\n' '[do [def score 42] score]' >inline.lxs
    printf '%s\n' '[defn bracket-native [[x :i64]] :i64 [+ x 2]]' >typed.lxs
    printf '%s\n' '[syntax->datum [read "[1 [2] (3)]"]]' >literal.lxs
    printf '%s\n' '[+ 1 (2]]' >mismatch.lxs
    check '[compile-file "inline.lxs"]' '"inline.lxc"'
    check '[do [def score -1] [list [load "inline.lxc"] score]]' '(42 42)'
    check '[compile-file "typed.lxs"]' '"typed.lxc"'
    check '[do [load "typed.lxc"] [bracket-native 40]]' '42'
    check '[compile-file "literal.lxs"]' '"literal.lxc"'
    check '[load "literal.lxc"]' '(1 (2) (3))'
    for artifact in inline.lxc typed.lxc literal.lxc; do
        case "$(head -c 7 "$artifact")" in
            LAXAOT1|LAXAOT2) ;;
            *) echo "Not an authenticated native artifact: $artifact" >&2; exit 1 ;;
        esac
    done
    check_error '[compile-file "mismatch.lxs"]' 'mismatched list delimiter: expected ), got ]'
    test ! -e mismatch.lxc
fi

printf 'Square brackets: %s checks passed\n' "$passed"
