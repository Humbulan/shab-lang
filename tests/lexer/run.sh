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
create=0

for src in t*.shab; do
    [ -e "$src" ] || continue
    golden="${src%.shab}.tokens"
    if [ ! -f "$golden" ]; then
        "$SHABC" --dump-tokens "$src" > "$golden" 2>&1 || true
        echo "CREATED: $golden  (review, then re-run)"
        create=$((create+1))
        continue
    fi
    if diff -u "$golden" <("$SHABC" --dump-tokens "$src" 2>&1); then
        echo "PASS: $src"
        pass=$((pass+1))
    else
        echo "FAIL: $src"
        fail=$((fail+1))
    fi
done

echo "---"
echo "$pass passed, $fail failed, $create created"
[ "$fail" -eq 0 ]
