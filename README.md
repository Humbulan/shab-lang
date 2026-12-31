# SHAB Language

`shabc` — the compiler frontend for the SHAB language. Compiles `.shab`
source to SHAB IR (`.ir`), which runs on the
[shab-polyglot](https://github.com/Humbulan/shab-polyglot) virtual machine.

## Try it in your browser

[Live playground](https://humbulan.github.io/shab-lang/) — no install needed.

## Status

**v0.3.0** — block-level lexical scope, string variables and concatenation, `len()` builtin, and 1D integer arrays added. Lexer, parser, semantic analyzer,
IR emitter, and a test suite that runs `.shab` → `.ir` → VM → expected
output.

## Example

    func fact(n) {
        if (n < 2) { return 1; }
        return n * fact(n - 1);
    }
    print fact(5);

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
- String variables and `+` concatenation: `let s = "hi" + "!"; print s;`
- `len()` builtin for strings and arrays: `print len("hello");`
- 1D integer arrays: `let a = [1, 2, 3]; a[0] = 9; print a[0];`
- Block-level lexical scope: `{ let x = 1; }` — x is not visible outside
- Diagnostics with `line:col` on every error
- CLI: `-o`, `--check`, `--dump-tokens`, `--dump-ast`, `--version`, `--help`

## Not in v0.3.0 (planned for v0.4+)

- String arrays, arrays of arrays
- Functions returning strings (functions return int only)
- String arguments to functions (params are int only)
- Floats, booleans as value types
- Comparisons as values — `let x = a < b;` is rejected; use only in
  `if` / `while`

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
