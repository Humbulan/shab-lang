#ifndef SHABC_LEXER_H
#define SHABC_LEXER_H

#include <stddef.h>

typedef enum {
    TOK_EOF = 0,
    TOK_NUMBER,
    TOK_IDENT,

    /* keywords */
    TOK_LET,
    TOK_PRINT,
    TOK_IF,
    TOK_ELSE,
    TOK_WHILE,

    /* punctuation */
    TOK_LPAREN,
    TOK_RPAREN,
    TOK_LBRACE,
    TOK_RBRACE,
    TOK_SEMI,

    /* arithmetic */
    TOK_PLUS,
    TOK_MINUS,
    TOK_STAR,
    TOK_SLASH,
    TOK_PERCENT,

    /* assignment */
    TOK_EQ,

    /* comparison */
    TOK_LT,
    TOK_GT,
    TOK_LE,
    TOK_GE,
    TOK_EQEQ,
    TOK_NEQ,

    TOK_ERROR,
} TokenKind;

typedef struct {
    TokenKind   kind;
    const char *start;  /* points into source buffer, not owned */
    size_t      len;
    int         line;   /* 1-based */
    int         col;    /* 1-based */
} Token;

typedef struct {
    const char *src;
    size_t      len;
    size_t      pos;
    int         line;
    int         col;
    char        error[256];  /* set when a TOK_ERROR is returned */
} Lexer;

void        lexer_init(Lexer *lx, const char *src, size_t len);
Token       lexer_next(Lexer *lx);
const char *token_kind_name(TokenKind k);

#endif
