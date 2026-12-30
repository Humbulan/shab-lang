#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

SHABC="../../../shabc"
if [ ! -x "$SHABC" ]; then
    echo "error: $SHABC not found. Run 'make' from the repo root first."
    exit 1
fi

pass=0
fail=0

check_error() {
    local file="$1"
    local expect="$2"
    local out rc

    out=$("$SHABC" --dump-ast "$file" 2>&1) && rc=0 || rc=$?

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

check_error e1_no_name.shab         "expected identifier"
check_error e2_no_eq.shab           "expected '='"
check_error e3_no_val.shab          "expected expression"
check_error e4_unclosed_paren.shab  "expected expression"
check_error e5_no_lparen.shab       "expected '('"
check_error e6_unclosed_brace.shab  "expected '}'"
check_error e7_bad_stmt.shab        "expected statement"

echo "---"
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
