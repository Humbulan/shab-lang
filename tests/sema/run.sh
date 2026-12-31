#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

SHABC="../../shabc"
if [ ! -x "$SHABC" ]; then
    echo "error: $SHABC not found. Run 'make' from the repo root."
    exit 1
fi

pass=0
fail=0

check_error() {
    local file="$1"
    local expect="$2"
    local out rc
    out=$("$SHABC" --check "$file" 2>&1) && rc=0 || rc=$?
    if [ "$rc" -eq 0 ]; then
        echo "FAIL: $file — expected error, got exit 0"
        fail=$((fail+1))
        return
    fi
    if ! grep -q "$expect" <<< "$out"; then
        echo "FAIL: $file — expected '$expect' in:"
        echo "  $out"
        fail=$((fail+1))
        return
    fi
    echo "PASS: $file"
    pass=$((pass+1))
}

check_error err_undefined.shab    "undefined variable"
check_error err_redef.shab        "redefinition"
check_error err_cmp_in_value.shab "comparison operators are only allowed"
check_error err_block_out.shab   "undefined variable"

echo "---"
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
