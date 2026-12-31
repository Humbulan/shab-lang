#include "lexer.h"
#include <stdio.h>
#include <string.h>
static int peek(Lexer*l){return l->pos>=l->len?-1:(unsigned char)l->src[l->pos];}
static int adv(Lexer*l){if(l->pos>=l->len)return -1;int c=(unsigned char)l->src[l->pos++];if(c=='\n'){l->line++;l->col=1;}else l->col++;return c;}
void lexer_init(Lexer*l,const char*s,size_t n){l->src=s;l->len=n;l->pos=0;l->line=1;l->col=1;l->error[0]=0;}
static int is_alpha(int c){return(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
static int is_digit(int c){return c>='0'&&c<='9';}
static int is_alnum(int c){return is_alpha(c)||is_digit(c);}
static Token mt(Lexer*l,TokenKind k,size_t p,int ln,int c){Token t;t.kind=k;t.start=l->src+p;t.len=l->pos-p;t.line=ln;t.col=c;return t;}
static Token me(Lexer*l,size_t p,int ln,int c,const char*m){snprintf(l->error,sizeof l->error,"%s",m);return mt(l,TOK_ERROR,p,ln,c);}
static void skip(Lexer*l){for(;;){int c=peek(l);if(c==' '||c=='\t'||c=='\r'||c=='\n')adv(l);else if(c=='#'){while(peek(l)!=-1&&peek(l)!='\n')adv(l);}else return;}}
static TokenKind kw(const char*s,size_t n){
    if(n==3&&!memcmp(s,"let",3))return TOK_LET;
    if(n==5&&!memcmp(s,"print",5))return TOK_PRINT;
    if(n==2&&!memcmp(s,"if",2))return TOK_IF;
    if(n==4&&!memcmp(s,"else",4))return TOK_ELSE;
    if(n==5&&!memcmp(s,"while",5))return TOK_WHILE;
    if(n==4&&!memcmp(s,"func",4))return TOK_FUNC;
    if(n==6&&!memcmp(s,"return",6))return TOK_RETURN;
    return TOK_IDENT;
}
Token lexer_next(Lexer*l){
    skip(l);size_t sp=l->pos;int sl=l->line,sc=l->col;int c=peek(l);
    if(c==-1)return mt(l,TOK_EOF,sp,sl,sc);
    if(is_digit(c)){while(is_digit(peek(l)))adv(l);return mt(l,TOK_NUMBER,sp,sl,sc);}
    if(is_alpha(c)){while(is_alnum(peek(l)))adv(l);return mt(l,kw(l->src+sp,l->pos-sp),sp,sl,sc);}
    adv(l);
    switch(c){
        case '(':return mt(l,TOK_LPAREN,sp,sl,sc);
        case ')':return mt(l,TOK_RPAREN,sp,sl,sc);
        case '{':return mt(l,TOK_LBRACE,sp,sl,sc);
        case '}':return mt(l,TOK_RBRACE,sp,sl,sc);
        case '[':return mt(l,TOK_LBRACKET,sp,sl,sc);
        case ']':return mt(l,TOK_RBRACKET,sp,sl,sc);
        case ';':return mt(l,TOK_SEMI,sp,sl,sc);
        case ',':return mt(l,TOK_COMMA,sp,sl,sc);
        case '+':return mt(l,TOK_PLUS,sp,sl,sc);
        case '-':return mt(l,TOK_MINUS,sp,sl,sc);
        case '*':return mt(l,TOK_STAR,sp,sl,sc);
        case '/':return mt(l,TOK_SLASH,sp,sl,sc);
        case '%':return mt(l,TOK_PERCENT,sp,sl,sc);
        case '=':if(peek(l)=='='){adv(l);return mt(l,TOK_EQEQ,sp,sl,sc);}return mt(l,TOK_EQ,sp,sl,sc);
        case '<':if(peek(l)=='='){adv(l);return mt(l,TOK_LE,sp,sl,sc);}return mt(l,TOK_LT,sp,sl,sc);
        case '>':if(peek(l)=='='){adv(l);return mt(l,TOK_GE,sp,sl,sc);}return mt(l,TOK_GT,sp,sl,sc);
        case '!':if(peek(l)=='='){adv(l);return mt(l,TOK_NEQ,sp,sl,sc);}return me(l,sp,sl,sc,"expected '=' after '!'");
        case '"':{
            while(peek(l)!=-1&&peek(l)!='\n'&&peek(l)!='"')adv(l);
            if(peek(l)!='"')return me(l,sp,sl,sc,"unterminated string");
            adv(l);return mt(l,TOK_STRING,sp,sl,sc);
        }
        default:{char m[64];snprintf(m,sizeof m,"unexpected character '%c'",c);return me(l,sp,sl,sc,m);}
    }
}
const char *token_kind_name(TokenKind k){
    switch(k){
        case TOK_EOF:return "EOF";case TOK_NUMBER:return "NUMBER";case TOK_STRING:return "STRING";case TOK_IDENT:return "IDENT";
        case TOK_LET:return "LET";case TOK_PRINT:return "PRINT";case TOK_IF:return "IF";case TOK_ELSE:return "ELSE";case TOK_WHILE:return "WHILE";
        case TOK_FUNC:return "FUNC";case TOK_RETURN:return "RETURN";
        case TOK_LPAREN:return "LPAREN";case TOK_RPAREN:return "RPAREN";case TOK_LBRACE:return "LBRACE";case TOK_RBRACE:return "RBRACE";
        case TOK_LBRACKET:return "LBRACKET";case TOK_RBRACKET:return "RBRACKET";
        case TOK_SEMI:return "SEMI";case TOK_COMMA:return "COMMA";
        case TOK_PLUS:return "PLUS";case TOK_MINUS:return "MINUS";case TOK_STAR:return "STAR";case TOK_SLASH:return "SLASH";case TOK_PERCENT:return "PERCENT";
        case TOK_EQ:return "EQ";case TOK_LT:return "LT";case TOK_GT:return "GT";case TOK_LE:return "LE";case TOK_GE:return "GE";case TOK_EQEQ:return "EQEQ";case TOK_NEQ:return "NEQ";
        case TOK_ERROR:return "ERROR";
    }
    return "?";
}
