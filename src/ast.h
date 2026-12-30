#ifndef SHABC_AST_H
#define SHABC_AST_H

#include <stddef.h>
#include <stdio.h>

typedef struct Expr Expr;
typedef struct Stmt Stmt;

typedef enum {
    EXPR_NUM,
    EXPR_VAR,
    EXPR_BINOP,
    EXPR_UNARY,
} ExprKind;

typedef enum {
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
    OP_LT,  OP_GT,  OP_LE,  OP_GE,  OP_EQEQ, OP_NEQ,
} BinOpKind;

typedef enum {
    UNOP_NEG,
} UnOpKind;

struct Expr {
    ExprKind kind;
    int line;
    int col;
    union {
        struct { long long value; } num;
        struct { const char *name; size_t name_len; } var;
        struct {
            BinOpKind op;
            int op_line, op_col;
            Expr *left, *right;
        } binop;
        struct {
            UnOpKind op;
            int op_line, op_col;
            Expr *operand;
        } unary;
    } as;
};

typedef enum {
    STMT_LET,
    STMT_ASSIGN,
    STMT_PRINT,
    STMT_IF,
    STMT_WHILE,
    STMT_BLOCK,
} StmtKind;

struct Stmt {
    StmtKind kind;
    int line;
    int col;
    union {
        struct { const char *name; size_t name_len; Expr *value; } let;
        struct { const char *name; size_t name_len; Expr *value; } assign;
        struct { Expr *value; } print;
        struct { Expr *cond; Stmt *then_block; Stmt *else_block; } ifs;
        struct { Expr *cond; Stmt *body; } while_s;
        struct { Stmt **stmts; size_t count; } block;
    } as;
};

typedef struct {
    Stmt **stmts;
    size_t count;
} Program;

void program_free(Program *prog);
void program_dump(const Program *prog, FILE *out);

#endif
