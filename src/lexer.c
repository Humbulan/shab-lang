#include "lexer.h"
#include <stdio.h>
#include <string.h>

static int peek(Lexer *lx) {
    if (lx->pos >= lx->len) return -1;
    return (unsigned char)lx->src[lx->pos];
}

static int advance(Lexer *lx) {
    if (lx->pos >= lx->len) return -1;
    int c = (unsigned char)lx->src[lx->pos++];
    if (c == '\n') {
        lx->line++;
        lx->col = 1;
    } else {
        lx->col++;
    }
    return c;
}

void lexer_init(Lexer *lx, const char *src, size_t len) {
    lx->src = src;
    lx->len = len;
    lx->pos = 0;
    lx->line = 1;
    lx->col = 1;
    lx->error[0] = '\0';
}

static int is_alpha(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static int is_digit(int c) {
    return c >= '0' && c <= '9';
}

static int is_alnum(int c) {
    return is_alpha(c) || is_digit(c);
}

static Token make_token(Lexer *lx, TokenKind kind,
                        size_t start_pos, int start_line, int start_col) {
    Token t;
    t.kind  = kind;
    t.start = lx->src + start_pos;
    t.len   = lx->pos - start_pos;
    t.line  = start_line;
    t.col   = start_col;
    return t;
}

static Token make_error(Lexer *lx, size_t start_pos,
                        int start_line, int start_col, const char *msg) {
    snprintf(lx->error, sizeof(lx->error), "%s", msg);
    return make_token(lx, TOK_ERROR, start_pos, start_line, start_col);
}

static void skip_trivia(Lexer *lx) {
    for (;;) {
        int c = peek(lx);
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance(lx);
        } else if (c == '#') {
            while (peek(lx) != -1 && peek(lx) != '\n') advance(lx);
        } else {
            return;
        }
    }
}

static TokenKind keyword_or_ident(const char *s, size_t len) {
    if (len == 3 && memcmp(s, "let",   3) == 0) return TOK_LET;
    if (len == 5 && memcmp(s, "print", 5) == 0) return TOK_PRINT;
    if (len == 2 && memcmp(s, "if",    2) == 0) return TOK_IF;
    if (len == 4 && memcmp(s, "else",  4) == 0) return TOK_ELSE;
    if (len == 5 && memcmp(s, "while", 5) == 0) return TOK_WHILE;
    return TOK_IDENT;
}

Token lexer_next(Lexer *lx) {
    skip_trivia(lx);

    size_t start_pos  = lx->pos;
    int    start_line = lx->line;
    int    start_col  = lx->col;

    int c = peek(lx);
    if (c == -1) {
        return make_token(lx, TOK_EOF, start_pos, start_line, start_col);
    }

    if (is_digit(c)) {
        while (is_digit(peek(lx))) advance(lx);
        return make_token(lx, TOK_NUMBER, start_pos, start_line, start_col);
    }

    if (is_alpha(c)) {
        while (is_alnum(peek(lx))) advance(lx);
        TokenKind k = keyword_or_ident(lx->src + start_pos, lx->pos - start_pos);
        return make_token(lx, k, start_pos, start_line, start_col);
    }

    advance(lx);

    switch (c) {
        case '(': return make_token(lx, TOK_LPAREN,  start_pos, start_line, start_col);
        case ')': return make_token(lx, TOK_RPAREN,  start_pos, start_line, start_col);
        case '{': return make_token(lx, TOK_LBRACE,  start_pos, start_line, start_col);
        case '}': return make_token(lx, TOK_RBRACE,  start_pos, start_line, start_col);
        case ';': return make_token(lx, TOK_SEMI,    start_pos, start_line, start_col);
        case '+': return make_token(lx, TOK_PLUS,    start_pos, start_line, start_col);
        case '-': return make_token(lx, TOK_MINUS,   start_pos, start_line, start_col);
        case '*': return make_token(lx, TOK_STAR,    start_pos, start_line, start_col);
        case '/': return make_token(lx, TOK_SLASH,   start_pos, start_line, start_col);
        case '%': return make_token(lx, TOK_PERCENT, start_pos, start_line, start_col);
        case '=':
            if (peek(lx) == '=') { advance(lx);
                return make_token(lx, TOK_EQEQ, start_pos, start_line, start_col); }
            return make_token(lx, TOK_EQ, start_pos, start_line, start_col);
        case '<':
            if (peek(lx) == '=') { advance(lx);
                return make_token(lx, TOK_LE, start_pos, start_line, start_col); }
            return make_token(lx, TOK_LT, start_pos, start_line, start_col);
        case '>':
            if (peek(lx) == '=') { advance(lx);
                return make_token(lx, TOK_GE, start_pos, start_line, start_col); }
            return make_token(lx, TOK_GT, start_pos, start_line, start_col);
        case '!':
            if (peek(lx) == '=') { advance(lx);
                return make_token(lx, TOK_NEQ, start_pos, start_line, start_col); }
            return make_error(lx, start_pos, start_line, start_col,
                              "expected '=' after '!'");
        default: {
            char msg[64];
            snprintf(msg, sizeof(msg), "unexpected character '%c'", c);
            return make_error(lx, start_pos, start_line, start_col, msg);
        }
    }
}

const char *token_kind_name(TokenKind k) {
    switch (k) {
        case TOK_EOF:     return "EOF";
        case TOK_NUMBER:  return "NUMBER";
        case TOK_IDENT:   return "IDENT";
        case TOK_LET:     return "LET";
        case TOK_PRINT:   return "PRINT";
        case TOK_IF:      return "IF";
        case TOK_ELSE:    return "ELSE";
        case TOK_WHILE:   return "WHILE";
        case TOK_LPAREN:  return "LPAREN";
        case TOK_RPAREN:  return "RPAREN";
        case TOK_LBRACE:  return "LBRACE";
        case TOK_RBRACE:  return "RBRACE";
        case TOK_SEMI:    return "SEMI";
        case TOK_PLUS:    return "PLUS";
        case TOK_MINUS:   return "MINUS";
        case TOK_STAR:    return "STAR";
        case TOK_SLASH:   return "SLASH";
        case TOK_PERCENT: return "PERCENT";
        case TOK_EQ:      return "EQ";
        case TOK_LT:      return "LT";
        case TOK_GT:      return "GT";
        case TOK_LE:      return "LE";
        case TOK_GE:      return "GE";
        case TOK_EQEQ:    return "EQEQ";
        case TOK_NEQ:     return "NEQ";
        case TOK_ERROR:   return "ERROR";
    }
    return "?";
}
