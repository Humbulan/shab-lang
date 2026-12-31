#ifndef SHABC_AST_H
#define SHABC_AST_H
#include <stddef.h>
#include <stdio.h>
typedef struct Expr Expr;
typedef struct Stmt Stmt;
typedef enum { T_UNKNOWN, T_INT, T_STR, T_ARR } SymType;
typedef enum { EXPR_NUM, EXPR_VAR, EXPR_BINOP, EXPR_UNARY, EXPR_STR, EXPR_CALL, EXPR_ARRAY, EXPR_INDEX } ExprKind;
typedef enum { OP_ADD,OP_SUB,OP_MUL,OP_DIV,OP_MOD,OP_LT,OP_GT,OP_LE,OP_GE,OP_EQEQ,OP_NEQ } BinOpKind;
typedef enum { UNOP_NEG } UnOpKind;
struct Expr {
    ExprKind kind; int line, col;
    SymType type;
    union {
        struct { long long value; } num;
        struct { const char *name; size_t name_len; } var;
        struct { BinOpKind op; int op_line, op_col; Expr *left,*right; } binop;
        struct { UnOpKind op; int op_line, op_col; Expr *operand; } unary;
        struct { const char *text; size_t text_len; } str;
        struct { const char *name; size_t name_len; Expr **args; size_t arg_count; } call;
        struct { Expr **elements; size_t element_count; } array;
        struct { Expr *base; Expr *index; } index;
    } as;
};
typedef enum { STMT_LET, STMT_ASSIGN, STMT_PRINT, STMT_IF, STMT_WHILE, STMT_BLOCK, STMT_FUNC, STMT_RETURN, STMT_ARRAY_ASSIGN } StmtKind;
struct Stmt {
    StmtKind kind; int line, col;
    union {
        struct { const char *name; size_t name_len; Expr *value; } let;
        struct { const char *name; size_t name_len; Expr *value; } assign;
        struct { Expr *value; } print;
        struct { Expr *cond; Stmt *then_block; Stmt *else_block; } ifs;
        struct { Expr *cond; Stmt *body; } while_s;
        struct { Stmt **stmts; size_t count; } block;
        struct { const char *name; size_t name_len; const char **params; size_t *param_lens; size_t param_count; Stmt *body; } func;
        struct { Expr *value; } ret;
        struct { const char *name; size_t name_len; Expr *index; Expr *value; } array_assign;
    } as;
};
typedef struct { Stmt **stmts; size_t count; } Program;
void program_free(Program *prog);
void program_dump(const Program *prog, FILE *out);
#endif
