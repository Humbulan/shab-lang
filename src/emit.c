#include "emit.h"
#include <stdio.h>
#include <string.h>

#define MAX_VARS   128
#define TEMP_BASE  128
#define MAX_TEMPS  127
#define PRINT_REG  255

typedef struct {
    const char *names[MAX_VARS];
    size_t lens[MAX_VARS];
    int regs[MAX_VARS];
    size_t count;
    int next_temp;
    int label_counter;
    FILE *out;
    int error;
} Emitter;

static int var_find(Emitter *em, const char *name, size_t len) {
    for (size_t i = 0; i < em->count; i++) {
        if (em->lens[i] == len && memcmp(em->names[i], name, len) == 0)
            return em->regs[i];
    }
    return -1;
}

static int var_add(Emitter *em, const char *name, size_t len) {
    if (em->count >= MAX_VARS) return -1;
    int reg = (int)em->count;
    em->names[em->count] = name;
    em->lens[em->count] = len;
    em->regs[em->count] = reg;
    em->count++;
    return reg;
}

static int alloc_temp(Emitter *em) {
    if (em->next_temp >= MAX_TEMPS) { em->error = 1; return TEMP_BASE; }
    return TEMP_BASE + (em->next_temp++);
}

static void free_temp(Emitter *em) {
    if (em->next_temp > 0) em->next_temp--;
}

static void reset_temps(Emitter *em) { em->next_temp = 0; }

static int is_comparison(BinOpKind op) {
    return op == OP_LT || op == OP_GT || op == OP_LE ||
           op == OP_GE || op == OP_EQEQ || op == OP_NEQ;
}

static const char *arith_op(BinOpKind op) {
    switch (op) {
        case OP_ADD: return "add";
        case OP_SUB: return "sub";
        case OP_MUL: return "mul";
        case OP_DIV: return "div";
        case OP_MOD: return "mod";
        default: return NULL;
    }
}

static const char *inverse_jump(BinOpKind op) {
    switch (op) {
        case OP_LT:   return "jge";
        case OP_GT:   return "jle";
        case OP_LE:   return "jg";
        case OP_GE:   return "jl";
        case OP_EQEQ: return "jnz";
        case OP_NEQ:  return "jz";
        default: return NULL;
    }
}

static void emit_expr_into(Emitter *em, Expr *e, int dest);
static void emit_stmt(Emitter *em, Stmt *s);

static void emit_expr_into(Emitter *em, Expr *e, int dest) {
    if (em->error) return;
    switch (e->kind) {
        case EXPR_NUM:
            fprintf(em->out, "const r%d %lld\n", dest, e->as.num.value);
            break;
        case EXPR_VAR: {
            int src = var_find(em, e->as.var.name, e->as.var.name_len);
            if (src < 0) { em->error = 1; return; }
            if (src != dest)
                fprintf(em->out, "mov r%d r%d\n", dest, src);
            break;
        }
        case EXPR_UNARY: {
            int r = alloc_temp(em);
            emit_expr_into(em, e->as.unary.operand, r);
            fprintf(em->out, "neg r%d r%d\n", dest, r);
            free_temp(em);
            break;
        }
        case EXPR_BINOP: {
            if (is_comparison(e->as.binop.op)) { em->error = 1; return; }
            int rL = alloc_temp(em);
            emit_expr_into(em, e->as.binop.left, rL);
            int rR = alloc_temp(em);
            emit_expr_into(em, e->as.binop.right, rR);
            fprintf(em->out, "%s r%d r%d r%d\n",
                    arith_op(e->as.binop.op), dest, rL, rR);
            free_temp(em);
            free_temp(em);
            break;
        }
    }
}

static void emit_cond(Emitter *em, Expr *cond, const char *false_label) {
    if (em->error) return;
    if (cond->kind == EXPR_BINOP && is_comparison(cond->as.binop.op)) {
        int rL = alloc_temp(em);
        emit_expr_into(em, cond->as.binop.left, rL);
        int rR = alloc_temp(em);
        emit_expr_into(em, cond->as.binop.right, rR);
        fprintf(em->out, "cmp r%d r%d\n", rL, rR);
        fprintf(em->out, "%s %s\n",
                inverse_jump(cond->as.binop.op), false_label);
        free_temp(em);
        free_temp(em);
    } else {
        int r = alloc_temp(em);
        emit_expr_into(em, cond, r);
        int rZero = alloc_temp(em);
        fprintf(em->out, "const r%d 0\n", rZero);
        fprintf(em->out, "cmp r%d r%d\n", r, rZero);
        fprintf(em->out, "jz %s\n", false_label);
        free_temp(em);
        free_temp(em);
    }
}

static void emit_stmt(Emitter *em, Stmt *s) {
    if (em->error) return;
    reset_temps(em);
    switch (s->kind) {
        case STMT_LET: {
            int reg = var_add(em, s->as.let.name, s->as.let.name_len);
            if (reg < 0) { em->error = 1; return; }
            emit_expr_into(em, s->as.let.value, reg);
            break;
        }
        case STMT_ASSIGN: {
            int reg = var_find(em, s->as.assign.name, s->as.assign.name_len);
            if (reg < 0) { em->error = 1; return; }
            emit_expr_into(em, s->as.assign.value, reg);
            break;
        }
        case STMT_PRINT:
            emit_expr_into(em, s->as.print.value, PRINT_REG);
            fprintf(em->out, "print r%d\n", PRINT_REG);
            break;
        case STMT_IF: {
            int n = em->label_counter++;
            char else_label[32], end_label[32];
            snprintf(else_label, sizeof(else_label), "ELSE_%d", n);
            snprintf(end_label, sizeof(end_label), "END_%d", n);
            emit_cond(em, s->as.ifs.cond, else_label);
            emit_stmt(em, s->as.ifs.then_block);
            if (s->as.ifs.else_block) {
                fprintf(em->out, "jmp %s\n", end_label);
                fprintf(em->out, "label %s\n", else_label);
                emit_stmt(em, s->as.ifs.else_block);
                fprintf(em->out, "label %s\n", end_label);
            } else {
                fprintf(em->out, "label %s\n", else_label);
            }
            break;
        }
        case STMT_WHILE: {
            int n = em->label_counter++;
            char start_label[32], end_label[32];
            snprintf(start_label, sizeof(start_label), "LOOP_%d", n);
            snprintf(end_label, sizeof(end_label), "LOOPEND_%d", n);
            fprintf(em->out, "label %s\n", start_label);
            emit_cond(em, s->as.while_s.cond, end_label);
            emit_stmt(em, s->as.while_s.body);
            fprintf(em->out, "jmp %s\n", start_label);
            fprintf(em->out, "label %s\n", end_label);
            break;
        }
        case STMT_BLOCK:
            for (size_t i = 0; i < s->as.block.count; i++) {
                emit_stmt(em, s->as.block.stmts[i]);
                if (em->error) return;
            }
            break;
    }
}

int emit_program(const Program *prog, FILE *out) {
    Emitter em = {0};
    em.out = out;
    for (size_t i = 0; i < prog->count; i++) {
        emit_stmt(&em, prog->stmts[i]);
        if (em.error) return -1;
    }
    fprintf(out, "halt\n");
    return 0;
}
