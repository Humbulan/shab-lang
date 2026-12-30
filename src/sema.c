#include "sema.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *names[128];
    size_t lens[128];
    size_t count;
} SymTab;

static int symtab_find(const SymTab *t, const char *name, size_t len) {
    for (size_t i = 0; i < t->count; i++) {
        if (t->lens[i] == len && memcmp(t->names[i], name, len) == 0)
            return (int)i;
    }
    return -1;
}

static int symtab_add(SymTab *t, const char *name, size_t len) {
    if (t->count >= 128) return -1;
    t->names[t->count] = name;
    t->lens[t->count] = len;
    t->count++;
    return (int)(t->count - 1);
}

static int is_comparison(BinOpKind op) {
    return op == OP_LT || op == OP_GT || op == OP_LE ||
           op == OP_GE || op == OP_EQEQ || op == OP_NEQ;
}

static void fail(Sema *s, int line, int col, const char *msg) {
    snprintf(s->error, sizeof(s->error), "%s", msg);
    s->error_line = line;
    s->error_col  = col;
    s->has_error  = 1;
}

static int check_value(Sema *s, SymTab *st, Expr *e);
static int check_cond(Sema *s, SymTab *st, Expr *e);
static int check_stmt(Sema *s, SymTab *st, Stmt *st_);

static int check_value(Sema *s, SymTab *st, Expr *e) {
    if (!e) return 1;
    switch (e->kind) {
        case EXPR_NUM: return 1;
        case EXPR_VAR:
            if (symtab_find(st, e->as.var.name, e->as.var.name_len) < 0) {
                char msg[256];
                snprintf(msg, sizeof(msg), "undefined variable '%.*s'",
                         (int)e->as.var.name_len, e->as.var.name);
                fail(s, e->line, e->col, msg);
                return 0;
            }
            return 1;
        case EXPR_UNARY:
            return check_value(s, st, e->as.unary.operand);
        case EXPR_BINOP:
            if (is_comparison(e->as.binop.op)) {
                fail(s, e->as.binop.op_line, e->as.binop.op_col,
                     "comparison operators are only allowed in "
                     "if/while conditions");
                return 0;
            }
            return check_value(s, st, e->as.binop.left)
                && check_value(s, st, e->as.binop.right);
    }
    return 0;
}

static int check_cond(Sema *s, SymTab *st, Expr *e) {
    if (e->kind == EXPR_BINOP && is_comparison(e->as.binop.op)) {
        return check_value(s, st, e->as.binop.left)
            && check_value(s, st, e->as.binop.right);
    }
    return check_value(s, st, e);
}

static int check_stmt(Sema *s, SymTab *st, Stmt *st_) {
    switch (st_->kind) {
        case STMT_LET: {
            if (!check_value(s, st, st_->as.let.value)) return 0;
            if (symtab_find(st, st_->as.let.name, st_->as.let.name_len) >= 0) {
                char msg[256];
                snprintf(msg, sizeof(msg), "redefinition of '%.*s'",
                         (int)st_->as.let.name_len, st_->as.let.name);
                fail(s, st_->line, st_->col, msg);
                return 0;
            }
            if (symtab_add(st, st_->as.let.name, st_->as.let.name_len) < 0) {
                fail(s, st_->line, st_->col, "too many variables (max 128)");
                return 0;
            }
            return 1;
        }
        case STMT_ASSIGN: {
            if (!check_value(s, st, st_->as.assign.value)) return 0;
            if (symtab_find(st, st_->as.assign.name,
                            st_->as.assign.name_len) < 0) {
                char msg[256];
                snprintf(msg, sizeof(msg), "undefined variable '%.*s'",
                         (int)st_->as.assign.name_len, st_->as.assign.name);
                fail(s, st_->line, st_->col, msg);
                return 0;
            }
            return 1;
        }
        case STMT_PRINT:
            return check_value(s, st, st_->as.print.value);
        case STMT_IF:
            if (!check_cond(s, st, st_->as.ifs.cond)) return 0;
            if (!check_stmt(s, st, st_->as.ifs.then_block)) return 0;
            if (st_->as.ifs.else_block &&
                !check_stmt(s, st, st_->as.ifs.else_block)) return 0;
            return 1;
        case STMT_WHILE:
            if (!check_cond(s, st, st_->as.while_s.cond)) return 0;
            return check_stmt(s, st, st_->as.while_s.body);
        case STMT_BLOCK:
            for (size_t i = 0; i < st_->as.block.count; i++) {
                if (!check_stmt(s, st, st_->as.block.stmts[i])) return 0;
            }
            return 1;
    }
    return 0;
}

int sema_check(const Program *prog, Sema *s) {
    s->error[0] = '\0';
    s->error_line = s->error_col = 0;
    s->has_error = 0;
    SymTab st = {0};
    for (size_t i = 0; i < prog->count; i++) {
        if (!check_stmt(s, &st, prog->stmts[i])) return 0;
    }
    return 1;
}
