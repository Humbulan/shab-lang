#ifndef SHABC_PARSER_H
#define SHABC_PARSER_H

#include "lexer.h"
#include "ast.h"

typedef struct {
    Token *tokens;
    size_t count;
    size_t pos;
    char error[256];
    int error_line;
    int error_col;
    int has_error;
} Parser;

void parser_init(Parser *p, Token *tokens, size_t count);
Program *parser_parse(Parser *p);

#endif
