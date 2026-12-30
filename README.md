# SHAB Language

`shabc` — the compiler frontend for the SHAB language. Compiles `.shab`
source to SHAB IR (`.ir`), which runs on the
[shab-polyglot](https://github.com/Humbulan/shab-polyglot) virtual machine.

## Try it in your browser

[Live playground](https://humbulan.github.io/shab-lang/) — no install needed.

## Status

**v0.1.0** — end-to-end pipeline working. Lexer, parser, semantic analyzer,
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
- Diagnostics with `line:col` on every error
- CLI: `-o`, `--check`, `--dump-tokens`, `--dump-ast`, `--version`, `--help`

## Not in v0.1.0 (planned for v0.2+)

- Functions / recursion (needs `call` / `ret` in the VM)
- Strings, arrays
- Floats, booleans as value types
- Comparisons as values — `let x = a < b;` is rejected; use them only in
  `if` / `while`
- Block-level lexical scope (single flat scope in v0.1.0)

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
