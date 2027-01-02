/* TODO(v0.3.2): emitter spills r64..r253 around every call site.
 * fact(5) compiles to 1990 instructions; liveness-aware save/restore
 * (or callee-saved FUNC_* frame convention) should reduce ~10x.
 * Oracle: fact(5) instruction count. See docs/playground.js IR panel. */
#include "emit.h"
#include <stdio.h>
#include <string.h>
#define MAX_VARS 128
#define TEMP_BASE 128
#define MAX_TEMPS 127
#define PRINT_REG 255
typedef struct {
    const char *names[MAX_VARS]; size_t lens[MAX_VARS]; int regs[MAX_VARS]; size_t count;
    const char *snames[MAX_VARS]; size_t slens[MAX_VARS]; int sregs[MAX_VARS]; size_t scount;
    size_t saved_counts[64]; int saved_local_next[64]; int scope_depth;
    int next_temp, label_counter, func_mode, local_next;
    FILE *out; int error; char cur_end[128];
} Emitter;
static int vf(Emitter*e,const char*n,size_t l){ for(size_t i=e->count;i>0;i--) if(e->lens[i-1]==l&&!memcmp(e->names[i-1],n,l)) return e->regs[i-1]; return -1; }
static int va(Emitter*e,const char*n,size_t l){ if(e->count>=MAX_VARS)return -1; int r; if(e->func_mode){ r=e->local_next++; if(r>127)return -1; } else { r=(int)e->count; } e->names[e->count]=n; e->lens[e->count]=l; e->regs[e->count]=r; e->count++; return r; }
static int at(Emitter*e){ if(e->next_temp>=MAX_TEMPS){ e->error=1; return TEMP_BASE; } return TEMP_BASE+(e->next_temp++); }
static void ft(Emitter*e){ if(e->next_temp>0)e->next_temp--; }
static void rt(Emitter*e){ e->next_temp=0; }
static int ic(BinOpKind op){ return op==OP_LT||op==OP_GT||op==OP_LE||op==OP_GE||op==OP_EQEQ||op==OP_NEQ; }
static const char *ao(BinOpKind op){ switch(op){ case OP_ADD:return "add"; case OP_SUB:return "sub"; case OP_MUL:return "mul"; case OP_DIV:return "div"; case OP_MOD:return "mod"; default:return NULL; } }
static const char *ij(BinOpKind op){ switch(op){ case OP_LT:return "jge"; case OP_GT:return "jle"; case OP_LE:return "jg"; case OP_GE:return "jl"; case OP_EQEQ:return "jnz"; case OP_NEQ:return "jz"; default:return NULL; } }
static void ee(Emitter*,Expr*,int); static void es(Emitter*,Stmt*);
static void sr(Emitter*e){ for(int r=64;r<=253;r++) fprintf(e->out,"push r%d\n",r); }
static void rr(Emitter*e){ for(int r=253;r>=64;r--) fprintf(e->out,"pop r%d\n",r); }
static void ee(Emitter*e,Expr*x,int d){ if(e->error)return; switch(x->kind){
    case EXPR_NUM: fprintf(e->out,"const r%d %lld\n",d,x->as.num.value); break;
    case EXPR_STR: fprintf(e->out,"conststr r%d \"%.*s\"\n",d,(int)x->as.str.text_len,x->as.str.text); break;
    case EXPR_VAR: { int s=vf(e,x->as.var.name,x->as.var.name_len); if(s<0){ e->error=1; return; } if(s!=d) fprintf(e->out,"mov r%d r%d\n",d,s); break; }
    case EXPR_UNARY: { int r=at(e); ee(e,x->as.unary.operand,r); fprintf(e->out,"neg r%d r%d\n",d,r); ft(e); break; }
    case EXPR_BINOP: {
        if(x->as.binop.op==OP_ADD && x->type==T_STR){ int rL=at(e); ee(e,x->as.binop.left,rL); int rR=at(e); ee(e,x->as.binop.right,rR); fprintf(e->out,"strcat r%d r%d r%d\n",d,rL,rR); ft(e); ft(e); break; }
        if(ic(x->as.binop.op)){ e->error=1; return; }
        int rL=at(e); ee(e,x->as.binop.left,rL); int rR=at(e); ee(e,x->as.binop.right,rR); fprintf(e->out,"%s r%d r%d r%d\n",ao(x->as.binop.op),d,rL,rR); ft(e); ft(e); break;
    }
    case EXPR_ARRAY: {
        size_t n=x->as.array.element_count;
        fprintf(e->out,"alloc r%d %zu\n",d,n+1);
        int rz=at(e); fprintf(e->out,"const r%d 0\n",rz);
        int rl=at(e); fprintf(e->out,"const r%d %zu\n",rl,n);
        fprintf(e->out,"store r%d r%d r%d\n",d,rz,rl);
        ft(e); ft(e);
        for(size_t i=0;i<n;i++){
            int ri=at(e); fprintf(e->out,"const r%d %zu\n",ri,i+1);
            int rv=at(e); ee(e,x->as.array.elements[i],rv);
            fprintf(e->out,"store r%d r%d r%d\n",d,ri,rv);
            ft(e); ft(e);
        }
        break;
    }
    case EXPR_INDEX: {
        int rb=at(e); ee(e,x->as.index.base,rb);
        int ri=at(e); ee(e,x->as.index.index,ri);
        int r1=at(e); fprintf(e->out,"const r%d 1\n",r1);
        int ra=at(e); fprintf(e->out,"add r%d r%d r%d\n",ra,ri,r1);
        fprintf(e->out,"load r%d r%d r%d\n",d,rb,ra);
        ft(e); ft(e); ft(e); ft(e);
        break;
    }
    case EXPR_CALL: {
        if(x->as.call.name_len==3 && !memcmp(x->as.call.name,"len",3)){
            int ra=at(e); ee(e,x->as.call.args[0],ra);
            if(x->as.call.args[0]->type==T_STR) fprintf(e->out,"strlen r%d r%d\n",d,ra);
            else { int rz=at(e); fprintf(e->out,"const r%d 0\n",rz); fprintf(e->out,"load r%d r%d r%d\n",d,ra,rz); ft(e); }
            ft(e); break;
        }
        sr(e);
        for(size_t i=x->as.call.arg_count; i>0; i--){ int t=at(e); ee(e,x->as.call.args[i-1],t); fprintf(e->out,"push r%d\n",t); ft(e); }
        fprintf(e->out,"call FUNC_%.*s\n",(int)x->as.call.name_len,x->as.call.name);
        rr(e);
        if(d!=254) fprintf(e->out,"mov r%d r254\n",d);
        break;
    }
    default: e->error=1; break;
    } }
static void ec(Emitter*e,Expr*c,const char*fl){ if(e->error)return; if(c->kind==EXPR_BINOP&&ic(c->as.binop.op)){ int rL=at(e); ee(e,c->as.binop.left,rL); int rR=at(e); ee(e,c->as.binop.right,rR); fprintf(e->out,"cmp r%d r%d\n",rL,rR); fprintf(e->out,"%s %s\n",ij(c->as.binop.op),fl); ft(e); ft(e); } else { int r=at(e); ee(e,c,r); int rz=at(e); fprintf(e->out,"const r%d 0\n",rz); fprintf(e->out,"cmp r%d r%d\n",r,rz); fprintf(e->out,"jz %s\n",fl); ft(e); ft(e); } }
static void es(Emitter*e,Stmt*s){ if(e->error)return; rt(e); switch(s->kind){
    case STMT_LET: { int r=va(e,s->as.let.name,s->as.let.name_len); if(r<0){ e->error=1; return; } ee(e,s->as.let.value,r); break; }
    case STMT_ASSIGN: { int r=vf(e,s->as.assign.name,s->as.assign.name_len); if(r<0){ e->error=1; return; } ee(e,s->as.assign.value,r); break; }
    case STMT_ARRAY_ASSIGN: {
        int r=vf(e,s->as.array_assign.name,s->as.array_assign.name_len); if(r<0){ e->error=1; return; }
        int ri=at(e); ee(e,s->as.array_assign.index,ri);
        int r1=at(e); fprintf(e->out,"const r%d 1\n",r1);
        int ra=at(e); fprintf(e->out,"add r%d r%d r%d\n",ra,ri,r1);
        int rv=at(e); ee(e,s->as.array_assign.value,rv);
        fprintf(e->out,"store r%d r%d r%d\n",r,ra,rv);
        ft(e); ft(e); ft(e); ft(e);
        break;
    }
    case STMT_PRINT: {
        if(s->as.print.value->type==T_STR){ int r=at(e); ee(e,s->as.print.value,r); fprintf(e->out,"printstr r%d\n",r); ft(e); }
        else { ee(e,s->as.print.value,PRINT_REG); fprintf(e->out,"print r%d\n",PRINT_REG); }
        break;
    }
    case STMT_IF: { int n=e->label_counter++; char el[32],end[32]; snprintf(el,sizeof el,"ELSE_%d",n); snprintf(end,sizeof end,"END_%d",n); ec(e,s->as.ifs.cond,el); es(e,s->as.ifs.then_block); if(s->as.ifs.else_block){ fprintf(e->out,"jmp %s\n",end); fprintf(e->out,"label %s\n",el); es(e,s->as.ifs.else_block); fprintf(e->out,"label %s\n",end); } else fprintf(e->out,"label %s\n",el); break; }
    case STMT_WHILE: { int n=e->label_counter++; char st[32],en[32]; snprintf(st,sizeof st,"LOOP_%d",n); snprintf(en,sizeof en,"LOOPEND_%d",n); fprintf(e->out,"label %s\n",st); ec(e,s->as.while_s.cond,en); es(e,s->as.while_s.body); fprintf(e->out,"jmp %s\n",st); fprintf(e->out,"label %s\n",en); break; }
    case STMT_BLOCK: {
        if(e->scope_depth<64){ e->saved_counts[e->scope_depth]=e->count; e->saved_local_next[e->scope_depth]=e->local_next; e->scope_depth++; }
        for(size_t i=0;i<s->as.block.count;i++){ es(e,s->as.block.stmts[i]); if(e->error)return; }
        if(e->scope_depth>0){ e->scope_depth--; e->count=e->saved_counts[e->scope_depth]; e->local_next=e->saved_local_next[e->scope_depth]; }
        break;
    }
    case STMT_RETURN: ee(e,s->as.ret.value,254); fprintf(e->out,"jmp %s\n",e->cur_end); break;
    case STMT_FUNC: break;
    } }
static void ef(Emitter*e,Stmt*f){ if(e->error)return; e->scount=e->count; for(size_t i=0;i<e->count;i++){ e->snames[i]=e->names[i]; e->slens[i]=e->lens[i]; e->sregs[i]=e->regs[i]; } e->func_mode=1; e->count=0; e->local_next=64;
    for(size_t i=0;i<f->as.func.param_count;i++){ if(va(e,f->as.func.params[i],f->as.func.param_lens[i])<0){ e->error=1; return; } }
    fprintf(e->out,"label FUNC_%.*s\n",(int)f->as.func.name_len,f->as.func.name);
    for(size_t i=0;i<f->as.func.param_count;i++) fprintf(e->out,"pop r%d\n",64+(int)i);
    snprintf(e->cur_end,sizeof e->cur_end,"FUNC_%.*s_END",(int)f->as.func.name_len,f->as.func.name);
    es(e,f->as.func.body);
    fprintf(e->out,"label %s\n",e->cur_end);
    fprintf(e->out,"ret\n");
    e->func_mode=0; e->count=e->scount;
    for(size_t i=0;i<e->count;i++){ e->names[i]=e->snames[i]; e->lens[i]=e->slens[i]; e->regs[i]=e->sregs[i]; } }
int emit_program(const Program*p,FILE*out){ Emitter e={0}; e.out=out;
    for(size_t i=0;i<p->count;i++) if(p->stmts[i]->kind!=STMT_FUNC){ es(&e,p->stmts[i]); if(e.error)return -1; }
    fprintf(out,"jmp DONE\n");
    for(size_t i=0;i<p->count;i++) if(p->stmts[i]->kind==STMT_FUNC){ ef(&e,p->stmts[i]); if(e.error)return -1; }
    fprintf(out,"label DONE\nhalt\n"); return 0; }
