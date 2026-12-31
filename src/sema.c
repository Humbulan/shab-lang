#include "sema.h"
#include <stdio.h>
#include <string.h>
typedef struct { const char*names[256]; size_t lens[256]; size_t count; } SymTab;
typedef struct { const char*name; size_t len; int arity; } FuncSig;
static FuncSig funcs[128]; static size_t func_count=0;
static int find_sym(const SymTab*t,const char*n,size_t l){for(size_t i=0;i<t->count;i++)if(t->lens[i]==l&&memcmp(t->names[i],n,l)==0)return 1;return 0;}
static int add_sym(SymTab*t,const char*n,size_t l){if(t->count>=256)return 0;t->names[t->count]=n;t->lens[t->count]=l;t->count++;return 1;}
static int find_func(const char*n,size_t l){for(size_t i=0;i<func_count;i++)if(funcs[i].len==l&&memcmp(funcs[i].name,n,l)==0)return (int)funcs[i].arity;return -1;}
static int is_cmp(BinOpKind op){return op==OP_LT||op==OP_GT||op==OP_LE||op==OP_GE||op==OP_EQEQ||op==OP_NEQ;}
static void fail(Sema*s,int l,int c,const char*m){snprintf(s->error,sizeof s->error,"%s",m);s->error_line=l;s->error_col=c;s->has_error=1;}
static int cv(Sema*,SymTab*,Expr*); static int cc(Sema*,SymTab*,Expr*); static int cs(Sema*,SymTab*,Stmt*,int);
static int cv(Sema*s,SymTab*st,Expr*e){ if(!e)return 1; switch(e->kind){
    case EXPR_NUM:return 1;
    case EXPR_VAR: if(!find_sym(st,e->as.var.name,e->as.var.name_len)){char m[256];snprintf(m,sizeof m,"undefined variable '%.*s'",(int)e->as.var.name_len,e->as.var.name);fail(s,e->line,e->col,m);return 0;} return 1;
    case EXPR_STR: fail(s,e->line,e->col,"string literal only allowed in print"); return 0;
    case EXPR_UNARY: return cv(s,st,e->as.unary.operand);
    case EXPR_CALL: { int ar=find_func(e->as.call.name,e->as.call.name_len); if(ar<0){char m[256];snprintf(m,sizeof m,"undefined function '%.*s'",(int)e->as.call.name_len,e->as.call.name);fail(s,e->line,e->col,m);return 0;} if((int)e->as.call.arg_count!=ar){char m[256];snprintf(m,sizeof m,"wrong number of arguments to '%.*s'",(int)e->as.call.name_len,e->as.call.name);fail(s,e->line,e->col,m);return 0;} for(size_t i=0;i<e->as.call.arg_count;i++) if(!cv(s,st,e->as.call.args[i]))return 0; return 1; }
    case EXPR_BINOP: if(is_cmp(e->as.binop.op)){fail(s,e->as.binop.op_line,e->as.binop.op_col,"comparison operators are only allowed in if/while conditions");return 0;} return cv(s,st,e->as.binop.left)&&cv(s,st,e->as.binop.right);
    } return 0; }
static int cc(Sema*s,SymTab*st,Expr*e){ if(e->kind==EXPR_BINOP&&is_cmp(e->as.binop.op)) return cv(s,st,e->as.binop.left)&&cv(s,st,e->as.binop.right); return cv(s,st,e); }
static int cs(Sema*s,SymTab*st,Stmt*x,int inf){ switch(x->kind){
    case STMT_LET: if(!cv(s,st,x->as.let.value))return 0; if(find_sym(st,x->as.let.name,x->as.let.name_len)){char m[256];snprintf(m,sizeof m,"redefinition of '%.*s'",(int)x->as.let.name_len,x->as.let.name);fail(s,x->line,x->col,m);return 0;} if(!add_sym(st,x->as.let.name,x->as.let.name_len)){fail(s,x->line,x->col,"too many variables");return 0;} return 1;
    case STMT_ASSIGN: if(!cv(s,st,x->as.assign.value))return 0; if(!find_sym(st,x->as.assign.name,x->as.assign.name_len)){char m[256];snprintf(m,sizeof m,"undefined variable '%.*s'",(int)x->as.assign.name_len,x->as.assign.name);fail(s,x->line,x->col,m);return 0;} return 1;
    case STMT_PRINT: if(x->as.print.value->kind==EXPR_STR) return 1; return cv(s,st,x->as.print.value);
    case STMT_IF: if(!cc(s,st,x->as.ifs.cond))return 0; if(!cs(s,st,x->as.ifs.then_block,inf))return 0; if(x->as.ifs.else_block&&!cs(s,st,x->as.ifs.else_block,inf))return 0; return 1;
    case STMT_WHILE: if(!cc(s,st,x->as.while_s.cond))return 0; return cs(s,st,x->as.while_s.body,inf);
    case STMT_BLOCK: for(size_t i=0;i<x->as.block.count;i++) if(!cs(s,st,x->as.block.stmts[i],inf))return 0; return 1;
    case STMT_RETURN: if(!inf){fail(s,x->line,x->col,"return outside function");return 0;} return cv(s,st,x->as.ret.value);
    case STMT_FUNC: return 1;
    } return 0; }
static int check_func(Sema*s,Stmt*f){ SymTab st={0}; for(size_t i=0;i<f->as.func.param_count;i++){ if(find_sym(&st,f->as.func.params[i],f->as.func.param_lens[i])){char m[256];snprintf(m,sizeof m,"duplicate parameter '%.*s'",(int)f->as.func.param_lens[i],f->as.func.params[i]);fail(s,f->line,f->col,m);return 0;} if(!add_sym(&st,f->as.func.params[i],f->as.func.param_lens[i])){fail(s,f->line,f->col,"too many parameters");return 0;} } return cs(s,&st,f->as.func.body,1); }
int sema_check(const Program*p,Sema*s){ s->error[0]=0;s->has_error=0;s->error_line=s->error_col=0; func_count=0; for(size_t i=0;i<p->count;i++){ Stmt*st=p->stmts[i]; if(st->kind==STMT_FUNC){ if(find_func(st->as.func.name,st->as.func.name_len)>=0){char m[256];snprintf(m,sizeof m,"redefinition of function '%.*s'",(int)st->as.func.name_len,st->as.func.name);fail(s,st->line,st->col,m);return 0;} funcs[func_count].name=st->as.func.name; funcs[func_count].len=st->as.func.name_len; funcs[func_count].arity=(int)st->as.func.param_count; func_count++; } } SymTab g={0}; for(size_t i=0;i<p->count;i++){ Stmt*st=p->stmts[i]; if(st->kind==STMT_FUNC){ if(!check_func(s,st))return 0; } else { if(!cs(s,&g,st,0))return 0; } } return 1; }
