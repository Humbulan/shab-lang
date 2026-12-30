#include <stdio.h>
#include <string.h>
#include "version.h"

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
    printf("  --version    Display compiler version\n");
    printf("  --help       Display this help message\n");
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        print_version();
        return 0;
    }

    if (argc == 2 &&
        (strcmp(argv[1], "--help") == 0 ||
         strcmp(argv[1], "-h") == 0)) {
        print_help(argv[0]);
        return 0;
    }

    if (argc < 2) {
        fprintf(stderr, "Error: missing input file.\n");
        print_help(argv[0]);
        return 2;
    }

    fprintf(stderr, "Error: compiler frontend is not implemented yet.\n");
    return 1;
}
