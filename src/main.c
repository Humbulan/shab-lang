#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "version.h"
#include "lexer.h"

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

static int dump_tokens(const char *src, size_t len, const char *path)
{
    Lexer lx;
    lexer_init(&lx, src, len);

    for (;;) {
        Token t = lexer_next(&lx);
        if (t.kind == TOK_ERROR) {
            fprintf(stderr, "%s:%d:%d: error: %s\n",
                    path, t.line, t.col, lx.error);
            return 1;
        }
        printf("%d:%d  %-8s \"%.*s\"\n",
               t.line, t.col, token_kind_name(t.kind),
               (int)t.len, t.start);
        if (t.kind == TOK_EOF) break;
    }
    return 0;
}

int main(int argc, char **argv)
{
    const char *program = argv[0];
    const char *input = NULL;
    const char *out_path = NULL;
    int do_tokens = 0;
    int do_ast = 0;
    int do_check = 0;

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
        exit_code = dump_tokens(src, src_len, input);
    } else if (do_ast) {
        fprintf(stderr, "Error: --dump-ast is not implemented yet.\n");
        exit_code = 1;
    } else if (do_check) {
        fprintf(stderr, "Error: --check is not implemented yet.\n");
        exit_code = 1;
    } else {
        (void)out_path;
        fprintf(stderr, "Error: codegen is not implemented yet "
                        "(use --dump-tokens to test the lexer).\n");
        exit_code = 1;
    }

    free(src);
    return exit_code;
}
