#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static Token *peek(Parser *p){return &p->tokens[p->pos];}
static Token *advance_p(Parser *p){return &p->tokens[p->pos++];}
static int check(Parser *p,TokenKind k){return peek(p)->kind==k;}
static int match(Parser *p,TokenKind k){if(check(p,k)){advance_p(p);return 1;}return 0;}
static void fail_at(Parser *p,Token *t,const char *m){snprintf(p->error,sizeof p->error,"%s",m);p->error_line=t->line;p->error_col=t->col;p->has_error=1;}
static Token *expect(Parser *p,TokenKind k,const char *what){Token *t=peek(p);if(t->kind==k)return advance_p(p);char m[256];snprintf(m,sizeof m,"expected %s, got %s",what,token_kind_name(t->kind));fail_at(p,t,m);return NULL;}
void parser_init(Parser *p,Token *t,size_t n){p->tokens=t;p->count=n;p->pos=0;p->error[0]=0;p->error_line=0;p->error_col=0;p->has_error=0;}
static Expr *ne(ExprKind k,int l,int c){Expr *e=calloc(1,sizeof *e);e->kind=k;e->line=l;e->col=c;return e;}
static Stmt *ns(StmtKind k,int l,int c){Stmt *s=calloc(1,sizeof *s);s->kind=k;s->line=l;s->col=c;return s;}
static Expr *parse_expr(Parser*); static Stmt *parse_stmt(Parser*);
static Expr *parse_primary(Parser *p){
    Token *t=peek(p);
    if(t->kind==TOK_NUMBER){advance_p(p);Expr *e=ne(EXPR_NUM,t->line,t->col);long long v=0;for(size_t i=0;i<t->len;i++)v=v*10+(t->start[i]-'0');e->as.num.value=v;return e;}
    if(t->kind==TOK_STRING){advance_p(p);Expr *e=ne(EXPR_STR,t->line,t->col);e->as.str.text=t->start+1;e->as.str.text_len=t->len>=2?t->len-2:0;return e;}
    if(t->kind==TOK_IDENT){
        advance_p(p);
        if(check(p,TOK_LPAREN)){
            advance_p(p);
            Expr **args=NULL; size_t cnt=0,cap=0;
            if(!check(p,TOK_RPAREN)){
                while(1){
                    Expr *a=parse_expr(p); if(!a)return NULL;
                    if(cnt==cap){cap=cap?cap*2:4; args=realloc(args,cap*sizeof *args);} args[cnt++]=a;
                    if(!match(p,TOK_COMMA)) break;
                }
            }
            if(!expect(p,TOK_RPAREN,"')'"))return NULL;
            Expr *e=ne(EXPR_CALL,t->line,t->col); e->as.call.name=t->start; e->as.call.name_len=t->len; e->as.call.args=args; e->as.call.arg_count=cnt; return e;
        }
        Expr *e=ne(EXPR_VAR,t->line,t->col); e->as.var.name=t->start; e->as.var.name_len=t->len; return e;
    }
    if(t->kind==TOK_LPAREN){advance_p(p);Expr *in=parse_expr(p);if(!in)return NULL;if(!expect(p,TOK_RPAREN,"')'"))return NULL;return in;}
    char m[256];snprintf(m,sizeof m,"expected expression, got %s",token_kind_name(t->kind));fail_at(p,t,m);return NULL;
}
static Expr *parse_unary(Parser *p){Token *t=peek(p);if(t->kind==TOK_MINUS){advance_p(p);Expr *op=parse_unary(p);if(!op)return NULL;Expr *e=ne(EXPR_UNARY,t->line,t->col);e->as.unary.op=UNOP_NEG;e->as.unary.op_line=t->line;e->as.unary.op_col=t->col;e->as.unary.operand=op;return e;}return parse_primary(p);}
static Expr *parse_mul(Parser *p){Expr *lhs=parse_unary(p);if(!lhs)return NULL;for(;;){Token *t=peek(p);BinOpKind op=0;switch(t->kind){case TOK_STAR:op=OP_MUL;break;case TOK_SLASH:op=OP_DIV;break;case TOK_PERCENT:op=OP_MOD;break;default:return lhs;}int ol=t->line,oc=t->col;advance_p(p);Expr *rhs=parse_unary(p);if(!rhs)return NULL;Expr *b=ne(EXPR_BINOP,ol,oc);b->as.binop.op=op;b->as.binop.op_line=ol;b->as.binop.op_col=oc;b->as.binop.left=lhs;b->as.binop.right=rhs;lhs=b;}}
static Expr *parse_add(Parser *p){Expr *lhs=parse_mul(p);if(!lhs)return NULL;for(;;){Token *t=peek(p);BinOpKind op=0;switch(t->kind){case TOK_PLUS:op=OP_ADD;break;case TOK_MINUS:op=OP_SUB;break;default:return lhs;}int ol=t->line,oc=t->col;advance_p(p);Expr *rhs=parse_mul(p);if(!rhs)return NULL;Expr *b=ne(EXPR_BINOP,ol,oc);b->as.binop.op=op;b->as.binop.op_line=ol;b->as.binop.op_col=oc;b->as.binop.left=lhs;b->as.binop.right=rhs;lhs=b;}}
static Expr *parse_expr(Parser *p){Expr *lhs=parse_add(p);if(!lhs)return NULL;for(;;){Token *t=peek(p);BinOpKind op=0;switch(t->kind){case TOK_LT:op=OP_LT;break;case TOK_GT:op=OP_GT;break;case TOK_LE:op=OP_LE;break;case TOK_GE:op=OP_GE;break;case TOK_EQEQ:op=OP_EQEQ;break;case TOK_NEQ:op=OP_NEQ;break;default:return lhs;}int ol=t->line,oc=t->col;advance_p(p);Expr *rhs=parse_add(p);if(!rhs)return NULL;Expr *b=ne(EXPR_BINOP,ol,oc);b->as.binop.op=op;b->as.binop.op_line=ol;b->as.binop.op_col=oc;b->as.binop.left=lhs;b->as.binop.right=rhs;lhs=b;}}
static Stmt *parse_block(Parser *p){Token *br=expect(p,TOK_LBRACE,"'{'");if(!br)return NULL;Stmt **st=NULL;size_t cnt=0,cap=0;while(!check(p,TOK_RBRACE)&&!check(p,TOK_EOF)){Stmt *s=parse_stmt(p);if(!s)return NULL;if(cnt==cap){cap=cap?cap*2:8;st=realloc(st,cap*sizeof *st);}st[cnt++]=s;}if(!expect(p,TOK_RBRACE,"'}'"))return NULL;Stmt *b=ns(STMT_BLOCK,br->line,br->col);b->as.block.stmts=st;b->as.block.count=cnt;return b;}
static Stmt *parse_stmt(Parser *p){Token *t=peek(p);
    if(t->kind==TOK_LET){advance_p(p);Token *nm=expect(p,TOK_IDENT,"identifier");if(!nm)return NULL;if(!expect(p,TOK_EQ,"'='"))return NULL;Expr *v=parse_expr(p);if(!v)return NULL;if(!expect(p,TOK_SEMI,"';'"))return NULL;Stmt *s=ns(STMT_LET,t->line,t->col);s->as.let.name=nm->start;s->as.let.name_len=nm->len;s->as.let.value=v;return s;}
    if(t->kind==TOK_IDENT){advance_p(p);if(!expect(p,TOK_EQ,"'='"))return NULL;Expr *v=parse_expr(p);if(!v)return NULL;if(!expect(p,TOK_SEMI,"';'"))return NULL;Stmt *s=ns(STMT_ASSIGN,t->line,t->col);s->as.assign.name=t->start;s->as.assign.name_len=t->len;s->as.assign.value=v;return s;}
    if(t->kind==TOK_PRINT){advance_p(p);Expr *v=parse_expr(p);if(!v)return NULL;if(!expect(p,TOK_SEMI,"';'"))return NULL;Stmt *s=ns(STMT_PRINT,t->line,t->col);s->as.print.value=v;return s;}
    if(t->kind==TOK_IF){advance_p(p);if(!expect(p,TOK_LPAREN,"'('"))return NULL;Expr *c=parse_expr(p);if(!c)return NULL;if(!expect(p,TOK_RPAREN,"')'"))return NULL;Stmt *tb=parse_block(p);if(!tb)return NULL;Stmt *eb=NULL;if(match(p,TOK_ELSE)){eb=parse_block(p);if(!eb)return NULL;}Stmt *s=ns(STMT_IF,t->line,t->col);s->as.ifs.cond=c;s->as.ifs.then_block=tb;s->as.ifs.else_block=eb;return s;}
    if(t->kind==TOK_WHILE){advance_p(p);if(!expect(p,TOK_LPAREN,"'('"))return NULL;Expr *c=parse_expr(p);if(!c)return NULL;if(!expect(p,TOK_RPAREN,"')'"))return NULL;Stmt *b=parse_block(p);if(!b)return NULL;Stmt *s=ns(STMT_WHILE,t->line,t->col);s->as.while_s.cond=c;s->as.while_s.body=b;return s;}
    if(t->kind==TOK_LBRACE) return parse_block(p);
    if(t->kind==TOK_FUNC){
        advance_p(p); Token *nm=expect(p,TOK_IDENT,"identifier"); if(!nm)return NULL;
        if(!expect(p,TOK_LPAREN,"'('"))return NULL;
        const char **params=NULL; size_t *lens=NULL; size_t cnt=0,cap=0;
        if(!check(p,TOK_RPAREN)){
            while(1){ Token *id=expect(p,TOK_IDENT,"identifier"); if(!id)return NULL; if(cnt==cap){cap=cap?cap*2:4;params=realloc(params,cap*sizeof *params);lens=realloc(lens,cap*sizeof *lens);} params[cnt]=id->start; lens[cnt]=id->len; cnt++; if(!match(p,TOK_COMMA)) break; }
        }
        if(!expect(p,TOK_RPAREN,"')'"))return NULL;
        Stmt *body=parse_block(p); if(!body)return NULL;
        Stmt *s=ns(STMT_FUNC,t->line,t->col); s->as.func.name=nm->start; s->as.func.name_len=nm->len; s->as.func.params=params; s->as.func.param_lens=lens; s->as.func.param_count=cnt; s->as.func.body=body; return s;
    }
    if(t->kind==TOK_RETURN){ advance_p(p); Expr *v=parse_expr(p); if(!v)return NULL; if(!expect(p,TOK_SEMI,"';'"))return NULL; Stmt *s=ns(STMT_RETURN,t->line,t->col); s->as.ret.value=v; return s; }
    char m[256];snprintf(m,sizeof m,"expected statement, got %s",token_kind_name(t->kind));fail_at(p,t,m);return NULL;
}
Program *parser_parse(Parser *p){Program *prog=calloc(1,sizeof *prog);size_t cap=0;while(!check(p,TOK_EOF)){Stmt *s=parse_stmt(p);if(!s){free(prog);return NULL;}if(prog->count==cap){cap=cap?cap*2:16;prog->stmts=realloc(prog->stmts,cap*sizeof *prog->stmts);}prog->stmts[prog->count++]=s;}return prog;}
