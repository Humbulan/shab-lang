#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static Token *pk(Parser*p){return &p->tokens[p->pos];}
static Token *ap(Parser*p){return &p->tokens[p->pos++];}
static int chk(Parser*p,TokenKind k){return pk(p)->kind==k;}
static int mt(Parser*p,TokenKind k){if(chk(p,k)){ap(p);return 1;}return 0;}
static void fail(Parser*p,Token*t,const char*m){snprintf(p->error,sizeof p->error,"%s",m);p->error_line=t->line;p->error_col=t->col;p->has_error=1;}
static Token *exp(Parser*p,TokenKind k,const char*what){Token*t=pk(p);if(t->kind==k)return ap(p);char m[256];snprintf(m,sizeof m,"expected %s, got %s",what,token_kind_name(t->kind));fail(p,t,m);return NULL;}
void parser_init(Parser*p,Token*t,size_t n){p->tokens=t;p->count=n;p->pos=0;p->error[0]=0;p->error_line=0;p->error_col=0;p->has_error=0;}
static Expr *ne(ExprKind k,int l,int c){Expr*e=calloc(1,sizeof*e);e->kind=k;e->line=l;e->col=c;e->type=T_UNKNOWN;return e;}
static Stmt *ns(StmtKind k,int l,int c){Stmt*s=calloc(1,sizeof*s);s->kind=k;s->line=l;s->col=c;return s;}
static Expr *pe(Parser*); static Stmt *ps(Parser*);
static Expr *pa(Parser*p){Token*t=pk(p);
    if(t->kind==TOK_NUMBER){ap(p);Expr*e=ne(EXPR_NUM,t->line,t->col);long long v=0;for(size_t i=0;i<t->len;i++)v=v*10+(t->start[i]-'0');e->as.num.value=v;return e;}
    if(t->kind==TOK_STRING){ap(p);Expr*e=ne(EXPR_STR,t->line,t->col);e->as.str.text=t->start+1;e->as.str.text_len=t->len>=2?t->len-2:0;return e;}
    if(t->kind==TOK_LBRACKET){
        ap(p); Expr**el=NULL; size_t cnt=0,cap=0;
        if(!chk(p,TOK_RBRACKET)){
            while(1){ Expr*x=pe(p); if(!x)return NULL; if(cnt==cap){cap=cap?cap*2:4;el=realloc(el,cap*sizeof*el);} el[cnt++]=x; if(!mt(p,TOK_COMMA))break; }
        }
        if(!exp(p,TOK_RBRACKET,"']'"))return NULL;
        Expr*e=ne(EXPR_ARRAY,t->line,t->col); e->as.array.elements=el; e->as.array.element_count=cnt; return e;
    }
    if(t->kind==TOK_IDENT){
        ap(p);
        if(chk(p,TOK_LPAREN)){
            ap(p); Expr**a=NULL; size_t cnt=0,cap=0;
            if(!chk(p,TOK_RPAREN)){
                while(1){ Expr*x=pe(p); if(!x)return NULL; if(cnt==cap){cap=cap?cap*2:4;a=realloc(a,cap*sizeof*a);} a[cnt++]=x; if(!mt(p,TOK_COMMA))break; }
            }
            if(!exp(p,TOK_RPAREN,"')'"))return NULL;
            Expr*e=ne(EXPR_CALL,t->line,t->col); e->as.call.name=t->start; e->as.call.name_len=t->len; e->as.call.args=a; e->as.call.arg_count=cnt; return e;
        }
        Expr*e=ne(EXPR_VAR,t->line,t->col); e->as.var.name=t->start; e->as.var.name_len=t->len; return e;
    }
    if(t->kind==TOK_LPAREN){ap(p);Expr*in=pe(p);if(!in)return NULL;if(!exp(p,TOK_RPAREN,"')'"))return NULL;return in;}
    char m[256];snprintf(m,sizeof m,"expected expression, got %s",token_kind_name(t->kind));fail(p,t,m);return NULL;
}
static Expr *pp(Parser*p){Expr*e=pa(p);if(!e)return NULL;while(chk(p,TOK_LBRACKET)){Token*b=pk(p);ap(p);Expr*idx=pe(p);if(!idx)return NULL;if(!exp(p,TOK_RBRACKET,"']'"))return NULL;Expr*i=ne(EXPR_INDEX,b->line,b->col);i->as.index.base=e;i->as.index.index=idx;e=i;}return e;}
static Expr *pu(Parser*p){Token*t=pk(p);if(t->kind==TOK_MINUS){ap(p);Expr*op=pu(p);if(!op)return NULL;Expr*e=ne(EXPR_UNARY,t->line,t->col);e->as.unary.op=UNOP_NEG;e->as.unary.op_line=t->line;e->as.unary.op_col=t->col;e->as.unary.operand=op;return e;}return pp(p);}
static Expr *pm(Parser*p){Expr*l=pu(p);if(!l)return NULL;for(;;){Token*t=pk(p);BinOpKind op=0;switch(t->kind){case TOK_STAR:op=OP_MUL;break;case TOK_SLASH:op=OP_DIV;break;case TOK_PERCENT:op=OP_MOD;break;default:return l;}int ol=t->line,oc=t->col;ap(p);Expr*r=pu(p);if(!r)return NULL;Expr*b=ne(EXPR_BINOP,ol,oc);b->as.binop.op=op;b->as.binop.op_line=ol;b->as.binop.op_col=oc;b->as.binop.left=l;b->as.binop.right=r;l=b;}}
static Expr *pa2(Parser*p){Expr*l=pm(p);if(!l)return NULL;for(;;){Token*t=pk(p);BinOpKind op=0;switch(t->kind){case TOK_PLUS:op=OP_ADD;break;case TOK_MINUS:op=OP_SUB;break;default:return l;}int ol=t->line,oc=t->col;ap(p);Expr*r=pm(p);if(!r)return NULL;Expr*b=ne(EXPR_BINOP,ol,oc);b->as.binop.op=op;b->as.binop.op_line=ol;b->as.binop.op_col=oc;b->as.binop.left=l;b->as.binop.right=r;l=b;}}
static Expr *pe(Parser*p){Expr*l=pa2(p);if(!l)return NULL;for(;;){Token*t=pk(p);BinOpKind op=0;switch(t->kind){case TOK_LT:op=OP_LT;break;case TOK_GT:op=OP_GT;break;case TOK_LE:op=OP_LE;break;case TOK_GE:op=OP_GE;break;case TOK_EQEQ:op=OP_EQEQ;break;case TOK_NEQ:op=OP_NEQ;break;default:return l;}int ol=t->line,oc=t->col;ap(p);Expr*r=pa2(p);if(!r)return NULL;Expr*b=ne(EXPR_BINOP,ol,oc);b->as.binop.op=op;b->as.binop.op_line=ol;b->as.binop.op_col=oc;b->as.binop.left=l;b->as.binop.right=r;l=b;}}
static Stmt *pblock(Parser*p){Token*br=exp(p,TOK_LBRACE,"'{'");if(!br)return NULL;Stmt**st=NULL;size_t cnt=0,cap=0;while(!chk(p,TOK_RBRACE)&&!chk(p,TOK_EOF)){Stmt*s=ps(p);if(!s)return NULL;if(cnt==cap){cap=cap?cap*2:8;st=realloc(st,cap*sizeof*st);}st[cnt++]=s;}if(!exp(p,TOK_RBRACE,"'}'"))return NULL;Stmt*b=ns(STMT_BLOCK,br->line,br->col);b->as.block.stmts=st;b->as.block.count=cnt;return b;}
static Stmt *ps(Parser*p){Token*t=pk(p);
    if(t->kind==TOK_LET){ap(p);Token*nm=exp(p,TOK_IDENT,"identifier");if(!nm)return NULL;if(!exp(p,TOK_EQ,"'='"))return NULL;Expr*v=pe(p);if(!v)return NULL;if(!exp(p,TOK_SEMI,"';'"))return NULL;Stmt*s=ns(STMT_LET,t->line,t->col);s->as.let.name=nm->start;s->as.let.name_len=nm->len;s->as.let.value=v;return s;}
    if(t->kind==TOK_IDENT){
        ap(p);
        if(chk(p,TOK_EQ)){
            ap(p); Expr*v=pe(p); if(!v)return NULL; if(!exp(p,TOK_SEMI,"';'"))return NULL;
            Stmt*s=ns(STMT_ASSIGN,t->line,t->col); s->as.assign.name=t->start; s->as.assign.name_len=t->len; s->as.assign.value=v; return s;
        }
        if(chk(p,TOK_LBRACKET)){
            ap(p); Expr*idx=pe(p); if(!idx)return NULL; if(!exp(p,TOK_RBRACKET,"']'"))return NULL;
            if(!exp(p,TOK_EQ,"'='"))return NULL; Expr*v=pe(p); if(!v)return NULL; if(!exp(p,TOK_SEMI,"';'"))return NULL;
            Stmt*s=ns(STMT_ARRAY_ASSIGN,t->line,t->col); s->as.array_assign.name=t->start; s->as.array_assign.name_len=t->len; s->as.array_assign.index=idx; s->as.array_assign.value=v; return s;
        }
        char m[256]; snprintf(m,sizeof m,"expected '=' or '[', got %s",token_kind_name(pk(p)->kind)); fail(p,t,m); return NULL;
    }
    if(t->kind==TOK_PRINT){ap(p);Expr*v=pe(p);if(!v)return NULL;if(!exp(p,TOK_SEMI,"';'"))return NULL;Stmt*s=ns(STMT_PRINT,t->line,t->col);s->as.print.value=v;return s;}
    if(t->kind==TOK_IF){ap(p);if(!exp(p,TOK_LPAREN,"'('"))return NULL;Expr*c=pe(p);if(!c)return NULL;if(!exp(p,TOK_RPAREN,"')'"))return NULL;Stmt*tb=pblock(p);if(!tb)return NULL;Stmt*eb=NULL;if(mt(p,TOK_ELSE)){eb=pblock(p);if(!eb)return NULL;}Stmt*s=ns(STMT_IF,t->line,t->col);s->as.ifs.cond=c;s->as.ifs.then_block=tb;s->as.ifs.else_block=eb;return s;}
    if(t->kind==TOK_WHILE){ap(p);if(!exp(p,TOK_LPAREN,"'('"))return NULL;Expr*c=pe(p);if(!c)return NULL;if(!exp(p,TOK_RPAREN,"')'"))return NULL;Stmt*b=pblock(p);if(!b)return NULL;Stmt*s=ns(STMT_WHILE,t->line,t->col);s->as.while_s.cond=c;s->as.while_s.body=b;return s;}
    if(t->kind==TOK_LBRACE) return pblock(p);
    if(t->kind==TOK_FUNC){
        ap(p); Token*nm=exp(p,TOK_IDENT,"identifier"); if(!nm)return NULL;
        if(!exp(p,TOK_LPAREN,"'('"))return NULL;
        const char**pp2=NULL; size_t*pl=NULL; size_t cnt=0,cap=0;
        if(!chk(p,TOK_RPAREN)){
            while(1){ Token*id=exp(p,TOK_IDENT,"identifier"); if(!id)return NULL; if(cnt==cap){cap=cap?cap*2:4;pp2=realloc(pp2,cap*sizeof*pp2);pl=realloc(pl,cap*sizeof*pl);} pp2[cnt]=id->start; pl[cnt]=id->len; cnt++; if(!mt(p,TOK_COMMA))break; }
        }
        if(!exp(p,TOK_RPAREN,"')'"))return NULL;
        Stmt*body=pblock(p); if(!body)return NULL;
        Stmt*s=ns(STMT_FUNC,t->line,t->col); s->as.func.name=nm->start; s->as.func.name_len=nm->len; s->as.func.params=pp2; s->as.func.param_lens=pl; s->as.func.param_count=cnt; s->as.func.body=body; return s;
    }
    if(t->kind==TOK_RETURN){ap(p);Expr*v=pe(p);if(!v)return NULL;if(!exp(p,TOK_SEMI,"';'"))return NULL;Stmt*s=ns(STMT_RETURN,t->line,t->col);s->as.ret.value=v;return s;}
    char m[256];snprintf(m,sizeof m,"expected statement, got %s",token_kind_name(t->kind));fail(p,t,m);return NULL;
}
Program *parser_parse(Parser*p){Program*pr=calloc(1,sizeof*pr);size_t cap=0;while(!chk(p,TOK_EOF)){Stmt*s=ps(p);if(!s){free(pr);return NULL;}if(pr->count==cap){cap=cap?cap*2:16;pr->stmts=realloc(pr->stmts,cap*sizeof*pr->stmts);}pr->stmts[pr->count++]=s;}return pr;}
