#!/bin/sh
# SHAB installer — downloads shabc + shabc-run for your platform.
# Usage: curl -fsSL https://raw.githubusercontent.com/Humbulan/shab-lang/main/install.sh | sh

set -eu

REPO="Humbulan/shab-lang"

need() { command -v "$1" >/dev/null 2>&1 || { echo "error: $1 is required" >&2; exit 1; }; }
need uname; need tar; need curl

os=$(uname -s | tr '[:upper:]' '[:lower:]')
arch=$(uname -m)

if [ -n "${TERMUX_VERSION:-}" ] || [ -d "/data/data/com.termux" ]; then
    echo "Detected Termux. The Linux binaries are glibc-linked and will not run here."
    echo "Build from source instead:"
    echo "  pkg install -y clang"
    echo "  git clone https://github.com/$REPO && cd shab-lang && make"
    exit 0
fi

case "$os" in
    linux)  os_slug="linux" ;;
    darwin) os_slug="darwin" ;;
    *) echo "error: unsupported OS '$os'. Use the release tarball from https://github.com/$REPO/releases" >&2; exit 1 ;;
esac

case "$arch" in
    x86_64|amd64)  arch_slug="amd64" ;;
    aarch64|arm64) arch_slug="arm64" ;;
    *) echo "error: unsupported arch '$arch'" >&2; exit 1 ;;
esac

tarball="shab-${os_slug}-${arch_slug}.tar.gz"
url="https://github.com/$REPO/releases/latest/download/$tarball"

# darwin-arm64 not published yet — fall back to x86_64 which runs under Rosetta 2
if [ "$os_slug" = "darwin" ] && [ "$arch_slug" = "arm64" ]; then
    if ! curl -fsSLI "$url" >/dev/null 2>&1; then
        echo "note: darwin-arm64 binary not available, using x86_64 (runs under Rosetta 2)"
        tarball="shab-darwin-amd64.tar.gz"
        url="https://github.com/$REPO/releases/latest/download/$tarball"
    fi
fi
sha_url="$url.sha256"

tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' EXIT

echo "downloading $url"
curl -fsSL "$url" -o "$tmpdir/$tarball"

if curl -fsSL "$sha_url" -o "$tmpdir/sha256" 2>/dev/null; then
    if command -v sha256sum >/dev/null 2>&1; then
        (cd "$tmpdir" && sha256sum -c sha256) || { echo "error: checksum mismatch" >&2; exit 1; }
    elif command -v shasum >/dev/null 2>&1; then
        (cd "$tmpdir" && shasum -a 256 -c sha256) || { echo "error: checksum mismatch" >&2; exit 1; }
    fi
fi

tar -xzf "$tmpdir/$tarball" -C "$tmpdir"

BIN_DIR="${SHAB_BIN_DIR:-}"
if [ -z "$BIN_DIR" ]; then
    if [ -w "/usr/local/bin" ]; then
        BIN_DIR="/usr/local/bin"
    else
        BIN_DIR="$HOME/.local/bin"
        mkdir -p "$BIN_DIR"
    fi
fi

install -m 0755 "$tmpdir/shabc" "$BIN_DIR/shabc"
if [ -f "$tmpdir/shabc-run" ]; then
    install -m 0755 "$tmpdir/shabc-run" "$BIN_DIR/shabc-run"
fi

echo "installed:"
echo "  $BIN_DIR/shabc"
if [ -f "$BIN_DIR/shabc-run" ]; then echo "  $BIN_DIR/shabc-run"; fi

case ":$PATH:" in
    *":$BIN_DIR:"*) ;;
    *) echo; echo "note: $BIN_DIR is not on PATH. Add to your shell profile:"
       echo "  export PATH=\"$BIN_DIR:\$PATH\"" ;;
esac

echo
echo "Next: install the VM (shab) from https://github.com/Humbulan/shab-polyglot"
echo "Then:  shabc-run your.shab"
