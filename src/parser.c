#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Token *peek(Parser *p) { return &p->tokens[p->pos]; }
static Token *advance_p(Parser *p) { return &p->tokens[p->pos++]; }
static int check(Parser *p, TokenKind k) { return peek(p)->kind == k; }
static int match(Parser *p, TokenKind k) {
    if (check(p, k)) { advance_p(p); return 1; }
    return 0;
}

static void fail_at(Parser *p, Token *t, const char *msg) {
    snprintf(p->error, sizeof(p->error), "%s", msg);
    p->error_line = t->line;
    p->error_col  = t->col;
    p->has_error  = 1;
}

static Token *expect(Parser *p, TokenKind k, const char *what) {
    Token *t = peek(p);
    if (t->kind == k) return advance_p(p);
    char msg[256];
    snprintf(msg, sizeof(msg), "expected %s, got %s",
             what, token_kind_name(t->kind));
    fail_at(p, t, msg);
    return NULL;
}

void parser_init(Parser *p, Token *tokens, size_t count) {
    p->tokens = tokens;
    p->count  = count;
    p->pos    = 0;
    p->error[0] = '\0';
    p->error_line = 0;
    p->error_col  = 0;
    p->has_error  = 0;
}

static Expr *new_expr(ExprKind k, int line, int col) {
    Expr *e = calloc(1, sizeof(Expr));
    e->kind = k; e->line = line; e->col = col;
    return e;
}

static Stmt *new_stmt(StmtKind k, int line, int col) {
    Stmt *s = calloc(1, sizeof(Stmt));
    s->kind = k; s->line = line; s->col = col;
    return s;
}

static Expr *parse_expr(Parser *p);
static Stmt *parse_stmt(Parser *p);

static Expr *parse_primary(Parser *p) {
    Token *t = peek(p);
    if (t->kind == TOK_NUMBER) {
        advance_p(p);
        Expr *e = new_expr(EXPR_NUM, t->line, t->col);
        long long v = 0;
        for (size_t i = 0; i < t->len; i++)
            v = v * 10 + (t->start[i] - '0');
        e->as.num.value = v;
        return e;
    }
    if (t->kind == TOK_IDENT) {
        advance_p(p);
        Expr *e = new_expr(EXPR_VAR, t->line, t->col);
        e->as.var.name     = t->start;
        e->as.var.name_len = t->len;
        return e;
    }
    if (t->kind == TOK_LPAREN) {
        advance_p(p);
        Expr *inner = parse_expr(p);
        if (!inner) return NULL;
        if (!expect(p, TOK_RPAREN, "')'")) return NULL;
        return inner;
    }
    char msg[256];
    snprintf(msg, sizeof(msg), "expected expression, got %s",
             token_kind_name(t->kind));
    fail_at(p, t, msg);
    return NULL;
}

static Expr *parse_unary(Parser *p) {
    Token *t = peek(p);
    if (t->kind == TOK_MINUS) {
        advance_p(p);
        Expr *op = parse_unary(p);
        if (!op) return NULL;
        Expr *e = new_expr(EXPR_UNARY, t->line, t->col);
        e->as.unary.op      = UNOP_NEG;
        e->as.unary.op_line = t->line;
        e->as.unary.op_col  = t->col;
        e->as.unary.operand = op;
        return e;
    }
    return parse_primary(p);
}

static Expr *parse_mul(Parser *p) {
    Expr *lhs = parse_unary(p);
    if (!lhs) return NULL;
    for (;;) {
        Token *t = peek(p);
        BinOpKind op = 0;
        switch (t->kind) {
            case TOK_STAR:    op = OP_MUL; break;
            case TOK_SLASH:   op = OP_DIV; break;
            case TOK_PERCENT: op = OP_MOD; break;
            default: return lhs;
        }
        int ol = t->line, oc = t->col;
        advance_p(p);
        Expr *rhs = parse_unary(p);
        if (!rhs) return NULL;
        Expr *b = new_expr(EXPR_BINOP, ol, oc);
        b->as.binop.op      = op;
        b->as.binop.op_line = ol;
        b->as.binop.op_col  = oc;
        b->as.binop.left    = lhs;
        b->as.binop.right   = rhs;
        lhs = b;
    }
}

static Expr *parse_add(Parser *p) {
    Expr *lhs = parse_mul(p);
    if (!lhs) return NULL;
    for (;;) {
        Token *t = peek(p);
        BinOpKind op = 0;
        switch (t->kind) {
            case TOK_PLUS:  op = OP_ADD; break;
            case TOK_MINUS: op = OP_SUB; break;
            default: return lhs;
        }
        int ol = t->line, oc = t->col;
        advance_p(p);
        Expr *rhs = parse_mul(p);
        if (!rhs) return NULL;
        Expr *b = new_expr(EXPR_BINOP, ol, oc);
        b->as.binop.op      = op;
        b->as.binop.op_line = ol;
        b->as.binop.op_col  = oc;
        b->as.binop.left    = lhs;
        b->as.binop.right   = rhs;
        lhs = b;
    }
}

static Expr *parse_expr(Parser *p) {
    Expr *lhs = parse_add(p);
    if (!lhs) return NULL;
    for (;;) {
        Token *t = peek(p);
        BinOpKind op = 0;
        switch (t->kind) {
            case TOK_LT:   op = OP_LT;   break;
            case TOK_GT:   op = OP_GT;   break;
            case TOK_LE:   op = OP_LE;   break;
            case TOK_GE:   op = OP_GE;   break;
            case TOK_EQEQ: op = OP_EQEQ; break;
            case TOK_NEQ:  op = OP_NEQ;  break;
            default: return lhs;
        }
        int ol = t->line, oc = t->col;
        advance_p(p);
        Expr *rhs = parse_add(p);
        if (!rhs) return NULL;
        Expr *b = new_expr(EXPR_BINOP, ol, oc);
        b->as.binop.op      = op;
        b->as.binop.op_line = ol;
        b->as.binop.op_col  = oc;
        b->as.binop.left    = lhs;
        b->as.binop.right   = rhs;
        lhs = b;
    }
}

static Stmt *parse_block(Parser *p) {
    Token *brace = expect(p, TOK_LBRACE, "'{'");
    if (!brace) return NULL;
    Stmt **stmts = NULL;
    size_t count = 0, cap = 0;
    while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
        Stmt *s = parse_stmt(p);
        if (!s) return NULL;
        if (count == cap) {
            cap = cap ? cap * 2 : 8;
            stmts = realloc(stmts, cap * sizeof(Stmt *));
        }
        stmts[count++] = s;
    }
    if (!expect(p, TOK_RBRACE, "'}'")) return NULL;
    Stmt *b = new_stmt(STMT_BLOCK, brace->line, brace->col);
    b->as.block.stmts = stmts;
    b->as.block.count = count;
    return b;
}

static Stmt *parse_stmt(Parser *p) {
    Token *t = peek(p);

    if (t->kind == TOK_LET) {
        advance_p(p);
        Token *name = expect(p, TOK_IDENT, "identifier");
        if (!name) return NULL;
        if (!expect(p, TOK_EQ, "'='")) return NULL;
        Expr *v = parse_expr(p);
        if (!v) return NULL;
        if (!expect(p, TOK_SEMI, "';'")) return NULL;
        Stmt *s = new_stmt(STMT_LET, t->line, t->col);
        s->as.let.name     = name->start;
        s->as.let.name_len = name->len;
        s->as.let.value    = v;
        return s;
    }

    if (t->kind == TOK_IDENT) {
        advance_p(p);
        if (!expect(p, TOK_EQ, "'='")) return NULL;
        Expr *v = parse_expr(p);
        if (!v) return NULL;
        if (!expect(p, TOK_SEMI, "';'")) return NULL;
        Stmt *s = new_stmt(STMT_ASSIGN, t->line, t->col);
        s->as.assign.name     = t->start;
        s->as.assign.name_len = t->len;
        s->as.assign.value    = v;
        return s;
    }

    if (t->kind == TOK_PRINT) {
        advance_p(p);
        Expr *v = parse_expr(p);
        if (!v) return NULL;
        if (!expect(p, TOK_SEMI, "';'")) return NULL;
        Stmt *s = new_stmt(STMT_PRINT, t->line, t->col);
        s->as.print.value = v;
        return s;
    }

    if (t->kind == TOK_IF) {
        advance_p(p);
        if (!expect(p, TOK_LPAREN, "'('")) return NULL;
        Expr *cond = parse_expr(p);
        if (!cond) return NULL;
        if (!expect(p, TOK_RPAREN, "')'")) return NULL;
        Stmt *then_b = parse_block(p);
        if (!then_b) return NULL;
        Stmt *else_b = NULL;
        if (match(p, TOK_ELSE)) {
            else_b = parse_block(p);
            if (!else_b) return NULL;
        }
        Stmt *s = new_stmt(STMT_IF, t->line, t->col);
        s->as.ifs.cond       = cond;
        s->as.ifs.then_block = then_b;
        s->as.ifs.else_block = else_b;
        return s;
    }

    if (t->kind == TOK_WHILE) {
        advance_p(p);
        if (!expect(p, TOK_LPAREN, "'('")) return NULL;
        Expr *cond = parse_expr(p);
        if (!cond) return NULL;
        if (!expect(p, TOK_RPAREN, "')'")) return NULL;
        Stmt *body = parse_block(p);
        if (!body) return NULL;
        Stmt *s = new_stmt(STMT_WHILE, t->line, t->col);
        s->as.while_s.cond = cond;
        s->as.while_s.body = body;
        return s;
    }

    if (t->kind == TOK_LBRACE) {
        return parse_block(p);
    }

    char msg[256];
    snprintf(msg, sizeof(msg), "expected statement, got %s",
             token_kind_name(t->kind));
    fail_at(p, t, msg);
    return NULL;
}

Program *parser_parse(Parser *p) {
    Program *prog = calloc(1, sizeof(Program));
    size_t cap = 0;
    while (!check(p, TOK_EOF)) {
        Stmt *s = parse_stmt(p);
        if (!s) { free(prog); return NULL; }
        if (prog->count == cap) {
            cap = cap ? cap * 2 : 16;
            prog->stmts = realloc(prog->stmts, cap * sizeof(Stmt *));
        }
        prog->stmts[prog->count++] = s;
    }
    return prog;
}
