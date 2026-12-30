#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

SHABC="../../shabc"
if [ ! -x "$SHABC" ]; then
    echo "error: $SHABC not found. Run 'make' from the repo root first."
    exit 1
fi

pass=0
fail=0

for src in t*.shab; do
    [ -e "$src" ] || continue
    golden="${src%.shab}.ast"
    if [ ! -f "$golden" ]; then
        echo "MISSING GOLDEN: $golden"
        fail=$((fail+1))
        continue
    fi
    if diff -u "$golden" <("$SHABC" --dump-ast "$src" 2>&1); then
        echo "PASS: $src"
        pass=$((pass+1))
    else
        echo "FAIL: $src"
        fail=$((fail+1))
    fi
done

echo "---"
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
