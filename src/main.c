#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "version.h"
#include "lexer.h"
#include "parser.h"
#include "sema.h"
#include "emit.h"

static void print_version(void)
{
    printf("SHAB Compiler %s\n", SHABC_VERSION);
    printf("SHAB IR Target %s\n", SHAB_IR_TARGET);
}

static void print_help(const char *program)
{
    printf("Usage: %s [OPTIONS] <input.shab>\n", program);
    printf("\n");
    printf("Options:\n");
    printf("  -o PATH        Write IR to PATH (default: stdout)\n");
    printf("  --check        Parse and check only, no output\n");
    printf("  --dump-tokens  Print the token stream and exit\n");
    printf("  --dump-ast     Print the AST and exit\n");
    printf("  --version      Display compiler version\n");
    printf("  --help         Display this help message\n");
}

static int read_file(const char *path, char **out_buf, size_t *out_len,
                     char *err, size_t err_size)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        snprintf(err, err_size, "cannot open '%s'", path);
        return 0;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        snprintf(err, err_size, "cannot seek '%s'", path);
        fclose(f);
        return 0;
    }
    long sz = ftell(f);
    if (sz < 0) {
        snprintf(err, err_size, "cannot determine size of '%s'", path);
        fclose(f);
        return 0;
    }
    rewind(f);
    char *buf = malloc((size_t)sz + 1);
    if (!buf) {
        snprintf(err, err_size, "out of memory reading '%s'", path);
        fclose(f);
        return 0;
    }
    size_t n = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (n != (size_t)sz) {
        snprintf(err, err_size, "short read on '%s'", path);
        free(buf);
        return 0;
    }
    buf[n] = '\0';
    *out_buf = buf;
    *out_len = n;
    return 1;
}

static Token *tokenize_all(const char *src, size_t len,
                           size_t *out_count, const char *path)
{
    size_t cap = 32, count = 0;
    Token *arr = malloc(cap * sizeof(Token));
    if (!arr) return NULL;
    Lexer lx;
    lexer_init(&lx, src, len);
    for (;;) {
        Token t = lexer_next(&lx);
        if (t.kind == TOK_ERROR) {
            fprintf(stderr, "%s:%d:%d: error: %s\n",
                    path, t.line, t.col, lx.error);
            free(arr);
            return NULL;
        }
        if (count == cap) {
            cap *= 2;
            Token *n = realloc(arr, cap * sizeof(Token));
            if (!n) { free(arr); return NULL; }
            arr = n;
        }
        arr[count++] = t;
        if (t.kind == TOK_EOF) break;
    }
    *out_count = count;
    return arr;
}

static void dump_tokens_array(Token *toks, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        Token *t = &toks[i];
        printf("%d:%d  %-8s \"%.*s\"\n",
               t->line, t->col, token_kind_name(t->kind),
               (int)t->len, t->start);
    }
}

int main(int argc, char **argv)
{
    const char *program = argv[0];
    const char *input = NULL;
    const char *out_path = NULL;
    int do_tokens = 0, do_ast = 0, do_check = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--version") == 0) {
            print_version();
            return 0;
        } else if (strcmp(argv[i], "--help") == 0 ||
                   strcmp(argv[i], "-h") == 0) {
            print_help(program);
            return 0;
        } else if (strcmp(argv[i], "--dump-tokens") == 0) {
            do_tokens = 1;
        } else if (strcmp(argv[i], "--dump-ast") == 0) {
            do_ast = 1;
        } else if (strcmp(argv[i], "--check") == 0) {
            do_check = 1;
        } else if (strcmp(argv[i], "-o") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: -o requires a path\n");
                return 2;
            }
            out_path = argv[++i];
        } else if (argv[i][0] == '-' && argv[i][1] != '\0') {
            fprintf(stderr, "Error: unknown option %s\n", argv[i]);
            return 2;
        } else {
            if (input != NULL) {
                fprintf(stderr, "Error: multiple input files\n");
                return 2;
            }
            input = argv[i];
        }
    }

    if (input == NULL) {
        fprintf(stderr, "Error: missing input file.\n");
        print_help(program);
        return 2;
    }

    char *src = NULL;
    size_t src_len = 0;
    char err[256];
    if (!read_file(input, &src, &src_len, err, sizeof(err))) {
        fprintf(stderr, "Error: %s\n", err);
        return 1;
    }

    int exit_code = 0;

    if (do_tokens) {
        size_t count = 0;
        Token *toks = tokenize_all(src, src_len, &count, input);
        if (!toks) {
            exit_code = 1;
        } else {
            dump_tokens_array(toks, count);
            free(toks);
        }
    } else {
        size_t count = 0;
        Token *toks = tokenize_all(src, src_len, &count, input);
        if (!toks) {
            free(src);
            return 1;
        }

        Parser p;
        parser_init(&p, toks, count);
        Program *prog = parser_parse(&p);
        if (!prog) {
            fprintf(stderr, "%s:%d:%d: error: %s\n",
                    input, p.error_line, p.error_col, p.error);
            free(toks);
            free(src);
            return 1;
        }

        if (do_ast) {
            program_dump(prog, stdout);
            program_free(prog);
            free(toks);
            free(src);
            return 0;
        }

        Sema sema;
        if (!sema_check(prog, &sema)) {
            fprintf(stderr, "%s:%d:%d: error: %s\n",
                    input, sema.error_line, sema.error_col, sema.error);
            program_free(prog);
            free(toks);
            free(src);
            return 1;
        }

        if (do_check) {
            program_free(prog);
            free(toks);
            free(src);
            return 0;
        }

        FILE *outf = stdout;
        if (out_path) {
            outf = fopen(out_path, "w");
            if (!outf) {
                fprintf(stderr, "Error: cannot open '%s' for writing\n",
                        out_path);
                program_free(prog);
                free(toks);
                free(src);
                return 1;
            }
        }

        if (emit_program(prog, outf) != 0) {
            fprintf(stderr, "Error: codegen failed\n");
            exit_code = 1;
        }

        if (out_path) fclose(outf);
        program_free(prog);
        free(toks);
    }

    free(src);
    return exit_code;
}
