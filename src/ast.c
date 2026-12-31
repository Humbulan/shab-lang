#include "ast.h"
#include <stdlib.h>
static void ef(Expr*e){ if(!e)return; switch(e->kind){
    case EXPR_BINOP: ef(e->as.binop.left); ef(e->as.binop.right); break;
    case EXPR_UNARY: ef(e->as.unary.operand); break;
    case EXPR_CALL: for(size_t i=0;i<e->as.call.arg_count;i++) ef(e->as.call.args[i]); free(e->as.call.args); break;
    case EXPR_ARRAY: for(size_t i=0;i<e->as.array.element_count;i++) ef(e->as.array.elements[i]); free(e->as.array.elements); break;
    case EXPR_INDEX: ef(e->as.index.base); ef(e->as.index.index); break;
    default: break;
    } free(e); }
static void sf(Stmt*s){ if(!s)return; switch(s->kind){
    case STMT_LET: ef(s->as.let.value); break;
    case STMT_ASSIGN: ef(s->as.assign.value); break;
    case STMT_PRINT: ef(s->as.print.value); break;
    case STMT_IF: ef(s->as.ifs.cond); sf(s->as.ifs.then_block); sf(s->as.ifs.else_block); break;
    case STMT_WHILE: ef(s->as.while_s.cond); sf(s->as.while_s.body); break;
    case STMT_BLOCK: for(size_t i=0;i<s->as.block.count;i++) sf(s->as.block.stmts[i]); free(s->as.block.stmts); break;
    case STMT_FUNC: free(s->as.func.params); free(s->as.func.param_lens); sf(s->as.func.body); break;
    case STMT_RETURN: ef(s->as.ret.value); break;
    case STMT_ARRAY_ASSIGN: ef(s->as.array_assign.index); ef(s->as.array_assign.value); break;
    } free(s); }
void program_free(Program*p){ if(!p)return; for(size_t i=0;i<p->count;i++) sf(p->stmts[i]); free(p->stmts); free(p); }
static void ind(FILE*o,int d){ for(int i=0;i<d;i++) fputs("  ",o); }
static const char *bs(BinOpKind op){ switch(op){case OP_ADD:return "+";case OP_SUB:return "-";case OP_MUL:return "*";case OP_DIV:return "/";case OP_MOD:return "%";case OP_LT:return "<";case OP_GT:return ">";case OP_LE:return "<=";case OP_GE:return ">=";case OP_EQEQ:return "==";case OP_NEQ:return "!=";}return "?"; }
static void ed(const Expr*,FILE*,int); static void sd(const Stmt*,FILE*,int);
static void ed(const Expr*e,FILE*o,int d){ if(!e)return; ind(o,d); switch(e->kind){
    case EXPR_NUM: fprintf(o,"Num %lld\n",e->as.num.value); break;
    case EXPR_VAR: fprintf(o,"Var %.*s\n",(int)e->as.var.name_len,e->as.var.name); break;
    case EXPR_BINOP: fprintf(o,"BinOp %s\n",bs(e->as.binop.op)); ed(e->as.binop.left,o,d+1); ed(e->as.binop.right,o,d+1); break;
    case EXPR_UNARY: fprintf(o,"UnaryOp -\n"); ed(e->as.unary.operand,o,d+1); break;
    case EXPR_STR: fprintf(o,"Str \"%.*s\"\n",(int)e->as.str.text_len,e->as.str.text); break;
    case EXPR_CALL: fprintf(o,"Call %.*s\n",(int)e->as.call.name_len,e->as.call.name); for(size_t i=0;i<e->as.call.arg_count;i++) ed(e->as.call.args[i],o,d+1); break;
    case EXPR_ARRAY: fprintf(o,"Array[%zu]\n",e->as.array.element_count); for(size_t i=0;i<e->as.array.element_count;i++) ed(e->as.array.elements[i],o,d+1); break;
    case EXPR_INDEX: fprintf(o,"Index\n"); ed(e->as.index.base,o,d+1); ed(e->as.index.index,o,d+1); break;
    } }
static void sd(const Stmt*s,FILE*o,int d){ if(!s)return; ind(o,d); switch(s->kind){
    case STMT_LET: fprintf(o,"LetStmt %.*s\n",(int)s->as.let.name_len,s->as.let.name); ed(s->as.let.value,o,d+1); break;
    case STMT_ASSIGN: fprintf(o,"AssignStmt %.*s\n",(int)s->as.assign.name_len,s->as.assign.name); ed(s->as.assign.value,o,d+1); break;
    case STMT_PRINT: fprintf(o,"PrintStmt\n"); ed(s->as.print.value,o,d+1); break;
    case STMT_IF: fprintf(o,"IfStmt\n"); ed(s->as.ifs.cond,o,d+1); sd(s->as.ifs.then_block,o,d+1); if(s->as.ifs.else_block) sd(s->as.ifs.else_block,o,d+1); break;
    case STMT_WHILE: fprintf(o,"WhileStmt\n"); ed(s->as.while_s.cond,o,d+1); sd(s->as.while_s.body,o,d+1); break;
    case STMT_BLOCK: fprintf(o,"BlockStmt\n"); for(size_t i=0;i<s->as.block.count;i++) sd(s->as.block.stmts[i],o,d+1); break;
    case STMT_FUNC: fprintf(o,"FuncStmt %.*s(", (int)s->as.func.name_len,s->as.func.name); for(size_t i=0;i<s->as.func.param_count;i++){ if(i) fputs(",",o); fprintf(o,"%.*s",(int)s->as.func.param_lens[i],s->as.func.params[i]); } fprintf(o,")\n"); sd(s->as.func.body,o,d+1); break;
    case STMT_RETURN: fprintf(o,"ReturnStmt\n"); ed(s->as.ret.value,o,d+1); break;
    case STMT_ARRAY_ASSIGN: fprintf(o,"ArrayAssign %.*s\n",(int)s->as.array_assign.name_len,s->as.array_assign.name); ed(s->as.array_assign.index,o,d+1); ed(s->as.array_assign.value,o,d+1); break;
    } }
void program_dump(const Program*p,FILE*o){ fprintf(o,"Program\n"); for(size_t i=0;i<p->count;i++) sd(p->stmts[i],o,1); }
