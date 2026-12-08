set -eu
source_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
sed -n '/^(defn ag-skip-space /,/^(defn ag-trim-start /{ /^(defn ag-trim-start /!p; }' "$source_root/lib/assistant.lxs" > skip.lxs
test "$("$@" eval '(compile-file "skip.lxs")')" = '"skip.lxc"'
query='(list (ag-skip-space "" 0) (ag-skip-space "abc" 0) (ag-skip-space " \t\r\nabc" 0) (ag-skip-space "abc " 3) (ag-skip-space "abc" 5) (ag-skip-space (text+ (apply text+ (map (fn (x) " ") (range 90))) "x") 0) (ag-skip-space "é " 0))'
actual=$("$@" eval "(do (load \"skip.lxc\") $query)")
expected=$("$@" eval "(do (load \"skip.lxs\") $query)")
test "$actual" = '(0 0 4 4 5 90 0)'
test "$actual" = "$expected"
for ext in lxc lxs; do "$@" eval "(do (load \"skip.$ext\") (try (ag-skip-space \"abc\" -1) (catch error c (list (condition-type c) (ex-message c)))))" > "$ext.error"; done
cmp lxc.error lxs.error
echo "PASS: exact original ag-skip-space native ARM64; seven results, including 90 tail iterations, plus matching negative-index condition"
