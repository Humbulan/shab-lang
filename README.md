# SHAB Language

`shabc` — the compiler frontend for the SHAB language. Compiles `.shab`
source to SHAB IR (`.ir`), which runs on the
[shab-polyglot](https://github.com/Humbulan/shab-polyglot) virtual machine.

## Try it in your browser

[Live playground](https://humbulan.github.io/shab-lang/) — no install needed.

## Status

**v0.2.0** — functions, `return`, function calls, and string literals added. Lexer, parser, semantic analyzer,
IR emitter, and a test suite that runs `.shab` → `.ir` → VM → expected
output.

## Example

    # factorial of 5
    let n = 5;
    let acc = 1;
    while (n > 1) {
        acc = acc * n;
        n = n - 1;
    }
    print acc;

Compile and run:

    ./shabc factorial.shab -o factorial.ir
    shab factorial.ir
    # r255 = 120

## Features

- Integer literals, `let` bindings, assignment
- Arithmetic: `+ - * / %` and unary `-`
- `if` / `else`, `while`
- Comparison operators `< > <= >= == !=` (in `if` / `while` conditions only)
- `print` (integers only — writes `r255 = <value>`)
- Comments: `#` to end of line
- Function definitions: `func NAME(a, b) { ... }` with `return`
- Function calls: `NAME(arg1, arg2)` — recursion supported
- String literals in `print`: `print "hello";`
- Diagnostics with `line:col` on every error
- CLI: `-o`, `--check`, `--dump-tokens`, `--dump-ast`, `--version`, `--help`

## Not in v0.2.0 (planned for v0.3+)

- Strings are print-only literals (`print "hi";`) — no string variables or
  concatenation yet
- Arrays
- Floats, booleans as value types
- Comparisons as values — `let x = a < b;` is rejected; use only in
  `if` / `while`
- Block-level lexical scope (flat global + flat per-function scopes)

## Install

Prebuilt binaries for Linux (amd64/arm64), macOS (amd64/arm64), and Windows:

    curl -fsSL https://raw.githubusercontent.com/Humbulan/shab-lang/main/install.sh | sh

Or download a tarball from
[Releases](https://github.com/Humbulan/shab-lang/releases).

The `shabc` compiler also needs the [shab VM](https://github.com/Humbulan/shab-polyglot)
on your `PATH` for `shabc-run` to work.

Termux / Android: the release binaries are glibc-linked and will not run
under Termux's Bionic linker. Build from source (`pkg install -y clang && make`).

## Build

Requires a C11 compiler. On Termux:

    pkg install -y clang
    make

Produces `./shabc`.

## Usage

    ./shabc FILE.shab -o OUT.ir    # compile to IR
    ./shabc --check FILE.shab      # parse and type-check only
    ./shabc --dump-tokens FILE.shab
    ./shabc --dump-ast FILE.shab
    ./shabc --version
    ./shabc --help

The VM (`shab`) lives in a separate repository:
[github.com/Humbulan/shab-polyglot](https://github.com/Humbulan/shab-polyglot).

## Tests

    ./tests/lexer/run.sh          # 3 passed
    ./tests/parser/run.sh         # 4 passed
    ./tests/parser/errors/run.sh  # 7 passed
    ./tests/sema/run.sh           # 3 passed
    ./tests/e2e/run.sh            # 6 passed — full pipeline; needs `shab` on PATH

`tests/e2e/run.sh` requires the `shab` binary to be available on `PATH`
(or set `SHAB_BIN=/path/to/shab`).

## License

MIT

---

Built by Humbu Wandeme Trading Enterprise.
