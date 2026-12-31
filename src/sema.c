#include "sema.h"
#include <stdio.h>
#include <string.h>
typedef struct { const char*names[512]; size_t lens[512]; SymType types[512]; size_t count; int scope_start[32]; int depth; } Scope;
typedef struct { const char*name; size_t len; int arity; } FuncSig;
static FuncSig funcs[128]; static size_t func_count=0;
static int fs(Scope*sc,const char*n,size_t l){ for(int i=(int)sc->count-1;i>=0;i--){ if(sc->lens[i]==l&&!memcmp(sc->names[i],n,l)) return i; } return -1; }
static int fsl(Scope*sc,const char*n,size_t l){ int st=sc->depth>0?sc->scope_start[sc->depth-1]:0; for(int i=(int)sc->count-1;i>=st;i--){ if(sc->lens[i]==l&&!memcmp(sc->names[i],n,l)) return i; } return -1; }
static int as(Scope*sc,const char*n,size_t l,SymType t){ if(sc->count>=512)return 0; sc->names[sc->count]=n; sc->lens[sc->count]=l; sc->types[sc->count]=t; sc->count++; return 1; }
static void es(Scope*sc){ if(sc->depth<32) sc->scope_start[sc->depth++]= (int)sc->count; }
static void xs(Scope*sc){ if(sc->depth>0){ sc->depth--; sc->count=sc->scope_start[sc->depth]; } }
static int ff(const char*n,size_t l){ for(size_t i=0;i<func_count;i++) if(funcs[i].len==l&&!memcmp(funcs[i].name,n,l)) return (int)funcs[i].arity; return -1; }
static int ic(BinOpKind op){ return op==OP_LT||op==OP_GT||op==OP_LE||op==OP_GE||op==OP_EQEQ||op==OP_NEQ; }
static void fail(Sema*s,int l,int c,const char*m){ snprintf(s->error,sizeof s->error,"%s",m); s->error_line=l; s->error_col=c; s->has_error=1; }
static int cv(Sema*,Scope*,Expr*); static int cc(Sema*,Scope*,Expr*); static int cs(Sema*,Scope*,Stmt*,int);
static int cv(Sema*s,Scope*sc,Expr*e){ if(!e)return 1; switch(e->kind){
    case EXPR_NUM: e->type=T_INT; return 1;
    case EXPR_STR: e->type=T_STR; return 1;
    case EXPR_VAR: { int i=fs(sc,e->as.var.name,e->as.var.name_len); if(i<0){ char m[256]; snprintf(m,sizeof m,"undefined variable '%.*s'",(int)e->as.var.name_len,e->as.var.name); fail(s,e->line,e->col,m); return 0; } e->type=sc->types[i]; return 1; }
    case EXPR_UNARY: if(!cv(s,sc,e->as.unary.operand))return 0; if(e->as.unary.operand->type!=T_INT){ fail(s,e->line,e->col,"unary - requires int"); return 0; } e->type=T_INT; return 1;
    case EXPR_BINOP: {
        if(ic(e->as.binop.op)){ fail(s,e->as.binop.op_line,e->as.binop.op_col,"comparison operators are only allowed in if/while conditions"); return 0; }
        if(!cv(s,sc,e->as.binop.left))return 0; if(!cv(s,sc,e->as.binop.right))return 0;
        SymType lt=e->as.binop.left->type, rt=e->as.binop.right->type;
        if(e->as.binop.op==OP_ADD){ if(lt==T_INT&&rt==T_INT){ e->type=T_INT; return 1; } if(lt==T_STR&&rt==T_STR){ e->type=T_STR; return 1; } fail(s,e->as.binop.op_line,e->as.binop.op_col,"+ requires two ints or two strings"); return 0; }
        if(lt!=T_INT||rt!=T_INT){ fail(s,e->as.binop.op_line,e->as.binop.op_col,"arithmetic requires ints"); return 0; }
        e->type=T_INT; return 1;
    }
    case EXPR_ARRAY: {
        for(size_t i=0;i<e->as.array.element_count;i++){ if(!cv(s,sc,e->as.array.elements[i]))return 0; if(e->as.array.elements[i]->type!=T_INT){ fail(s,e->as.array.elements[i]->line,e->as.array.elements[i]->col,"array elements must be int"); return 0; } }
        e->type=T_ARR; return 1;
    }
    case EXPR_INDEX: {
        if(!cv(s,sc,e->as.index.base))return 0;
        if(e->as.index.base->type!=T_ARR){ fail(s,e->as.index.base->line,e->as.index.base->col,"index requires array"); return 0; }
        if(!cv(s,sc,e->as.index.index))return 0;
        if(e->as.index.index->type!=T_INT){ fail(s,e->as.index.index->line,e->as.index.index->col,"index must be int"); return 0; }
        e->type=T_INT; return 1;
    }
    case EXPR_CALL: {
        if(e->as.call.name_len==3&&!memcmp(e->as.call.name,"len",3)){
            if(e->as.call.arg_count!=1){ fail(s,e->line,e->col,"len takes 1 argument"); return 0; }
            if(!cv(s,sc,e->as.call.args[0]))return 0;
            SymType t=e->as.call.args[0]->type;
            if(t!=T_STR&&t!=T_ARR){ fail(s,e->line,e->col,"len requires string or array"); return 0; }
            e->type=T_INT; return 1;
        }
        int ar=ff(e->as.call.name,e->as.call.name_len);
        if(ar<0){ char m[256]; snprintf(m,sizeof m,"undefined function '%.*s'",(int)e->as.call.name_len,e->as.call.name); fail(s,e->line,e->col,m); return 0; }
        if((int)e->as.call.arg_count!=ar){ char m[256]; snprintf(m,sizeof m,"wrong number of arguments to '%.*s'",(int)e->as.call.name_len,e->as.call.name); fail(s,e->line,e->col,m); return 0; }
        for(size_t i=0;i<e->as.call.arg_count;i++){ if(!cv(s,sc,e->as.call.args[i]))return 0; if(e->as.call.args[i]->type!=T_INT){ fail(s,e->as.call.args[i]->line,e->as.call.args[i]->col,"arguments must be int"); return 0; } }
        e->type=T_INT; return 1;
    }
    } return 0; }
static int cc(Sema*s,Scope*sc,Expr*e){ if(e->kind==EXPR_BINOP&&ic(e->as.binop.op)){ if(!cv(s,sc,e->as.binop.left))return 0; if(!cv(s,sc,e->as.binop.right))return 0; if(e->as.binop.left->type!=e->as.binop.right->type){ fail(s,e->as.binop.op_line,e->as.binop.op_col,"comparison type mismatch"); return 0; } return 1; } return cv(s,sc,e); }
static int cs(Sema*s,Scope*sc,Stmt*x,int inf){ switch(x->kind){
    case STMT_LET: { if(!cv(s,sc,x->as.let.value))return 0; if(fsl(sc,x->as.let.name,x->as.let.name_len)>=0){ char m[256]; snprintf(m,sizeof m,"redefinition of '%.*s'",(int)x->as.let.name_len,x->as.let.name); fail(s,x->line,x->col,m); return 0; } as(sc,x->as.let.name,x->as.let.name_len,x->as.let.value->type); return 1; }
    case STMT_ASSIGN: { if(!cv(s,sc,x->as.assign.value))return 0; int i=fs(sc,x->as.assign.name,x->as.assign.name_len); if(i<0){ char m[256]; snprintf(m,sizeof m,"undefined variable '%.*s'",(int)x->as.assign.name_len,x->as.assign.name); fail(s,x->line,x->col,m); return 0; } if(sc->types[i]!=x->as.assign.value->type){ fail(s,x->line,x->col,"assignment type mismatch"); return 0; } return 1; }
    case STMT_ARRAY_ASSIGN: { int i=fs(sc,x->as.array_assign.name,x->as.array_assign.name_len); if(i<0){ char m[256]; snprintf(m,sizeof m,"undefined variable '%.*s'",(int)x->as.array_assign.name_len,x->as.array_assign.name); fail(s,x->line,x->col,m); return 0; } if(sc->types[i]!=T_ARR){ fail(s,x->line,x->col,"array assignment requires array"); return 0; } if(!cv(s,sc,x->as.array_assign.index))return 0; if(x->as.array_assign.index->type!=T_INT){ fail(s,x->as.array_assign.index->line,x->as.array_assign.index->col,"index must be int"); return 0; } if(!cv(s,sc,x->as.array_assign.value))return 0; if(x->as.array_assign.value->type!=T_INT){ fail(s,x->as.array_assign.value->line,x->as.array_assign.value->col,"array elements must be int"); return 0; } return 1; }
    case STMT_PRINT: { if(!cv(s,sc,x->as.print.value))return 0; if(x->as.print.value->type!=T_INT&&x->as.print.value->type!=T_STR){ fail(s,x->as.print.value->line,x->as.print.value->col,"print requires int or string"); return 0; } return 1; }
    case STMT_IF: { if(!cc(s,sc,x->as.ifs.cond))return 0; if(!cs(s,sc,x->as.ifs.then_block,inf))return 0; if(x->as.ifs.else_block&&!cs(s,sc,x->as.ifs.else_block,inf))return 0; return 1; }
    case STMT_WHILE: { if(!cc(s,sc,x->as.while_s.cond))return 0; return cs(s,sc,x->as.while_s.body,inf); }
    case STMT_BLOCK: { es(sc); for(size_t i=0;i<x->as.block.count;i++){ if(!cs(s,sc,x->as.block.stmts[i],inf)){ xs(sc); return 0; } } xs(sc); return 1; }
    case STMT_RETURN: { if(!inf){ fail(s,x->line,x->col,"return outside function"); return 0; } if(!cv(s,sc,x->as.ret.value))return 0; if(x->as.ret.value->type!=T_INT){ fail(s,x->as.ret.value->line,x->as.ret.value->col,"functions return int"); return 0; } return 1; }
    case STMT_FUNC: return 1;
    } return 0; }
static int cf(Sema*s,Stmt*f){ Scope sc={0}; for(size_t i=0;i<f->as.func.param_count;i++){ if(fs(&sc,f->as.func.params[i],f->as.func.param_lens[i])>=0){ char m[256]; snprintf(m,sizeof m,"duplicate parameter '%.*s'",(int)f->as.func.param_lens[i],f->as.func.params[i]); fail(s,f->line,f->col,m); return 0; } as(&sc,f->as.func.params[i],f->as.func.param_lens[i],T_INT); } return cs(s,&sc,f->as.func.body,1); }
int sema_check(const Program*p,Sema*s){ s->error[0]=0; s->has_error=0; s->error_line=s->error_col=0; func_count=0;
    for(size_t i=0;i<p->count;i++){ Stmt*st=p->stmts[i]; if(st->kind==STMT_FUNC){ if(ff(st->as.func.name,st->as.func.name_len)>=0){ char m[256]; snprintf(m,sizeof m,"redefinition of function '%.*s'",(int)st->as.func.name_len,st->as.func.name); fail(s,st->line,st->col,m); return 0; } funcs[func_count].name=st->as.func.name; funcs[func_count].len=st->as.func.name_len; funcs[func_count].arity=(int)st->as.func.param_count; func_count++; } }
    Scope g={0};
    for(size_t i=0;i<p->count;i++){ Stmt*st=p->stmts[i]; if(st->kind==STMT_FUNC){ if(!cf(s,st))return 0; } else { if(!cs(s,&g,st,0))return 0; } }
    return 1; }
