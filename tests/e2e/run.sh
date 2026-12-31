#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

SHABC="../../shabc"
SHAB_BIN="${SHAB_BIN:-shab}"

if [ ! -x "$SHABC" ]; then
    echo "error: $SHABC not found. Run 'make' from the repo root."
    exit 1
fi

if [ -x "$SHAB_BIN" ]; then
    :
elif ! command -v "$SHAB_BIN" >/dev/null 2>&1; then
    echo "error: '$SHAB_BIN' not found. Set SHAB_BIN=/path/to/shab"
    exit 1
fi

pass=0
fail=0
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

for src in t*.shab; do
    [ -e "$src" ] || continue
    expected="${src%.shab}.expected"
    if [ ! -f "$expected" ]; then
        echo "MISSING EXPECTED: $expected"
        fail=$((fail+1))
        continue
    fi
    ir="$tmp/${src%.shab}.ir"
    if ! "$SHABC" "$src" -o "$ir" 2>"$tmp/compile.err"; then
        echo "FAIL: $src — compile failed:"
        cat "$tmp/compile.err"
        fail=$((fail+1))
        continue
    fi
    actual=$("$SHAB_BIN" "$ir" 2>&1 | grep -vE '^(Compile-time architecture:|Kernel system:|Kernel machine:|Execution complete:)' || true)
    if diff -u "$expected" <(printf '%s\n' "$actual"); then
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
