#include "ast.h"
#include <stdlib.h>

static void expr_free(Expr *e) {
    if (!e) return;
    switch (e->kind) {
        case EXPR_NUM:
        case EXPR_VAR:
            break;
        case EXPR_BINOP:
            expr_free(e->as.binop.left);
            expr_free(e->as.binop.right);
            break;
        case EXPR_UNARY:
            expr_free(e->as.unary.operand);
            break;
    }
    free(e);
}

static void stmt_free(Stmt *s) {
    if (!s) return;
    switch (s->kind) {
        case STMT_LET:    expr_free(s->as.let.value);    break;
        case STMT_ASSIGN: expr_free(s->as.assign.value); break;
        case STMT_PRINT:  expr_free(s->as.print.value);  break;
        case STMT_IF:
            expr_free(s->as.ifs.cond);
            stmt_free(s->as.ifs.then_block);
            stmt_free(s->as.ifs.else_block);
            break;
        case STMT_WHILE:
            expr_free(s->as.while_s.cond);
            stmt_free(s->as.while_s.body);
            break;
        case STMT_BLOCK:
            for (size_t i = 0; i < s->as.block.count; i++)
                stmt_free(s->as.block.stmts[i]);
            free(s->as.block.stmts);
            break;
    }
    free(s);
}

void program_free(Program *prog) {
    if (!prog) return;
    for (size_t i = 0; i < prog->count; i++) stmt_free(prog->stmts[i]);
    free(prog->stmts);
    free(prog);
}

static void indent(FILE *out, int depth) {
    for (int i = 0; i < depth; i++) fputs("  ", out);
}

static const char *binop_str(BinOpKind op) {
    switch (op) {
        case OP_ADD:  return "+";
        case OP_SUB:  return "-";
        case OP_MUL:  return "*";
        case OP_DIV:  return "/";
        case OP_MOD:  return "%";
        case OP_LT:   return "<";
        case OP_GT:   return ">";
        case OP_LE:   return "<=";
        case OP_GE:   return ">=";
        case OP_EQEQ: return "==";
        case OP_NEQ:  return "!=";
    }
    return "?";
}

static void expr_dump(const Expr *e, FILE *out, int depth);

static void stmt_dump(const Stmt *s, FILE *out, int depth) {
    if (!s) return;
    indent(out, depth);
    switch (s->kind) {
        case STMT_LET:
            fprintf(out, "LetStmt %.*s\n",
                    (int)s->as.let.name_len, s->as.let.name);
            expr_dump(s->as.let.value, out, depth + 1);
            break;
        case STMT_ASSIGN:
            fprintf(out, "AssignStmt %.*s\n",
                    (int)s->as.assign.name_len, s->as.assign.name);
            expr_dump(s->as.assign.value, out, depth + 1);
            break;
        case STMT_PRINT:
            fprintf(out, "PrintStmt\n");
            expr_dump(s->as.print.value, out, depth + 1);
            break;
        case STMT_IF:
            fprintf(out, "IfStmt\n");
            expr_dump(s->as.ifs.cond, out, depth + 1);
            stmt_dump(s->as.ifs.then_block, out, depth + 1);
            if (s->as.ifs.else_block)
                stmt_dump(s->as.ifs.else_block, out, depth + 1);
            break;
        case STMT_WHILE:
            fprintf(out, "WhileStmt\n");
            expr_dump(s->as.while_s.cond, out, depth + 1);
            stmt_dump(s->as.while_s.body, out, depth + 1);
            break;
        case STMT_BLOCK:
            fprintf(out, "BlockStmt\n");
            for (size_t i = 0; i < s->as.block.count; i++)
                stmt_dump(s->as.block.stmts[i], out, depth + 1);
            break;
    }
}

static void expr_dump(const Expr *e, FILE *out, int depth) {
    if (!e) return;
    indent(out, depth);
    switch (e->kind) {
        case EXPR_NUM:
            fprintf(out, "Num %lld\n", e->as.num.value);
            break;
        case EXPR_VAR:
            fprintf(out, "Var %.*s\n",
                    (int)e->as.var.name_len, e->as.var.name);
            break;
        case EXPR_BINOP:
            fprintf(out, "BinOp %s\n", binop_str(e->as.binop.op));
            expr_dump(e->as.binop.left, out, depth + 1);
            expr_dump(e->as.binop.right, out, depth + 1);
            break;
        case EXPR_UNARY:
            fprintf(out, "UnaryOp -\n");
            expr_dump(e->as.unary.operand, out, depth + 1);
            break;
    }
}

void program_dump(const Program *prog, FILE *out) {
    fprintf(out, "Program\n");
    for (size_t i = 0; i < prog->count; i++)
        stmt_dump(prog->stmts[i], out, 1);
}
