#ifndef SHABC_LEXER_H
#define SHABC_LEXER_H
#include <stddef.h>
typedef enum {
    TOK_EOF=0, TOK_NUMBER, TOK_STRING, TOK_IDENT,
    TOK_LET, TOK_PRINT, TOK_IF, TOK_ELSE, TOK_WHILE, TOK_FUNC, TOK_RETURN,
    TOK_LPAREN, TOK_RPAREN, TOK_LBRACE, TOK_RBRACE, TOK_LBRACKET, TOK_RBRACKET,
    TOK_SEMI, TOK_COMMA,
    TOK_PLUS, TOK_MINUS, TOK_STAR, TOK_SLASH, TOK_PERCENT,
    TOK_EQ, TOK_LT, TOK_GT, TOK_LE, TOK_GE, TOK_EQEQ, TOK_NEQ,
    TOK_ERROR
} TokenKind;
typedef struct { TokenKind kind; const char *start; size_t len; int line; int col; } Token;
typedef struct { const char *src; size_t len; size_t pos; int line; int col; char error[256]; } Lexer;
void lexer_init(Lexer *lx, const char *src, size_t len);
Token lexer_next(Lexer *lx);
const char *token_kind_name(TokenKind k);
#endif
