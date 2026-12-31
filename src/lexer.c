#include "lexer.h"
#include <stdio.h>
#include <string.h>
static int peek(Lexer *lx){ return lx->pos>=lx->len ? -1 : (unsigned char)lx->src[lx->pos]; }
static int advance(Lexer *lx){ if(lx->pos>=lx->len) return -1; int c=(unsigned char)lx->src[lx->pos++]; if(c=='\n'){lx->line++;lx->col=1;} else lx->col++; return c; }
void lexer_init(Lexer *lx,const char *src,size_t len){ lx->src=src; lx->len=len; lx->pos=0; lx->line=1; lx->col=1; lx->error[0]=0; }
static int is_alpha(int c){ return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_'; }
static int is_digit(int c){ return c>='0'&&c<='9'; }
static int is_alnum(int c){ return is_alpha(c)||is_digit(c); }
static Token make_token(Lexer *lx,TokenKind kind,size_t p,int l,int c){ Token t; t.kind=kind; t.start=lx->src+p; t.len=lx->pos-p; t.line=l; t.col=c; return t; }
static Token make_error(Lexer *lx,size_t p,int l,int c,const char *m){ snprintf(lx->error,sizeof lx->error,"%s",m); return make_token(lx,TOK_ERROR,p,l,c); }
static void skip_trivia(Lexer *lx){ for(;;){ int c=peek(lx); if(c==' '||c=='\t'||c=='\r'||c=='\n') advance(lx); else if(c=='#'){ while(peek(lx)!=-1&&peek(lx)!='\n') advance(lx); } else return; } }
static TokenKind keyword_or_ident(const char *s,size_t len){
    if(len==3&&memcmp(s,"let",3)==0) return TOK_LET;
    if(len==5&&memcmp(s,"print",5)==0) return TOK_PRINT;
    if(len==2&&memcmp(s,"if",2)==0) return TOK_IF;
    if(len==4&&memcmp(s,"else",4)==0) return TOK_ELSE;
    if(len==5&&memcmp(s,"while",5)==0) return TOK_WHILE;
    if(len==4&&memcmp(s,"func",4)==0) return TOK_FUNC;
    if(len==6&&memcmp(s,"return",6)==0) return TOK_RETURN;
    return TOK_IDENT;
}
Token lexer_next(Lexer *lx){
    skip_trivia(lx);
    size_t sp=lx->pos; int sl=lx->line, sc=lx->col;
    int c=peek(lx);
    if(c==-1) return make_token(lx,TOK_EOF,sp,sl,sc);
    if(is_digit(c)){ while(is_digit(peek(lx))) advance(lx); return make_token(lx,TOK_NUMBER,sp,sl,sc); }
    if(is_alpha(c)){ while(is_alnum(peek(lx))) advance(lx); return make_token(lx,keyword_or_ident(lx->src+sp,lx->pos-sp),sp,sl,sc); }
    advance(lx);
    switch(c){
        case '(': return make_token(lx,TOK_LPAREN,sp,sl,sc);
        case ')': return make_token(lx,TOK_RPAREN,sp,sl,sc);
        case '{': return make_token(lx,TOK_LBRACE,sp,sl,sc);
        case '}': return make_token(lx,TOK_RBRACE,sp,sl,sc);
        case ';': return make_token(lx,TOK_SEMI,sp,sl,sc);
        case ',': return make_token(lx,TOK_COMMA,sp,sl,sc);
        case '+': return make_token(lx,TOK_PLUS,sp,sl,sc);
        case '-': return make_token(lx,TOK_MINUS,sp,sl,sc);
        case '*': return make_token(lx,TOK_STAR,sp,sl,sc);
        case '/': return make_token(lx,TOK_SLASH,sp,sl,sc);
        case '%': return make_token(lx,TOK_PERCENT,sp,sl,sc);
        case '=': if(peek(lx)=='='){advance(lx);return make_token(lx,TOK_EQEQ,sp,sl,sc);} return make_token(lx,TOK_EQ,sp,sl,sc);
        case '<': if(peek(lx)=='='){advance(lx);return make_token(lx,TOK_LE,sp,sl,sc);} return make_token(lx,TOK_LT,sp,sl,sc);
        case '>': if(peek(lx)=='='){advance(lx);return make_token(lx,TOK_GE,sp,sl,sc);} return make_token(lx,TOK_GT,sp,sl,sc);
        case '!': if(peek(lx)=='='){advance(lx);return make_token(lx,TOK_NEQ,sp,sl,sc);} return make_error(lx,sp,sl,sc,"expected '=' after '!'");
        case '"': {
            while(peek(lx)!=-1 && peek(lx)!='\n' && peek(lx)!='"') advance(lx);
            if(peek(lx)!='"') return make_error(lx,sp,sl,sc,"unterminated string");
            advance(lx);
            return make_token(lx,TOK_STRING,sp,sl,sc);
        }
        default: { char m[64]; snprintf(m,sizeof m,"unexpected character '%c'",c); return make_error(lx,sp,sl,sc,m); }
    }
}
const char *token_kind_name(TokenKind k){
    switch(k){
        case TOK_EOF:return "EOF"; case TOK_NUMBER:return "NUMBER"; case TOK_STRING:return "STRING"; case TOK_IDENT:return "IDENT";
        case TOK_LET:return "LET"; case TOK_PRINT:return "PRINT"; case TOK_IF:return "IF"; case TOK_ELSE:return "ELSE"; case TOK_WHILE:return "WHILE";
        case TOK_FUNC:return "FUNC"; case TOK_RETURN:return "RETURN";
        case TOK_LPAREN:return "LPAREN"; case TOK_RPAREN:return "RPAREN"; case TOK_LBRACE:return "LBRACE"; case TOK_RBRACE:return "RBRACE";
        case TOK_SEMI:return "SEMI"; case TOK_COMMA:return "COMMA";
        case TOK_PLUS:return "PLUS"; case TOK_MINUS:return "MINUS"; case TOK_STAR:return "STAR"; case TOK_SLASH:return "SLASH"; case TOK_PERCENT:return "PERCENT";
        case TOK_EQ:return "EQ"; case TOK_LT:return "LT"; case TOK_GT:return "GT"; case TOK_LE:return "LE"; case TOK_GE:return "GE"; case TOK_EQEQ:return "EQEQ"; case TOK_NEQ:return "NEQ";
        case TOK_ERROR:return "ERROR";
    }
    return "?";
}
