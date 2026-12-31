#include "emit.h"
#include <stdio.h>
#include <string.h>
#define MAX_VARS 128
#define TEMP_BASE 128
#define MAX_TEMPS 127
#define PRINT_REG 255
typedef struct {
    const char *names[MAX_VARS]; size_t lens[MAX_VARS]; int regs[MAX_VARS]; size_t count;
    const char *saved_names[MAX_VARS]; size_t saved_lens[MAX_VARS]; int saved_regs[MAX_VARS]; size_t saved_count;
    int next_temp, label_counter, func_mode, local_next;
    FILE *out; int error; char cur_end[128];
} Emitter;
static int var_find(Emitter*e,const char*n,size_t l){for(size_t i=0;i<e->count;i++)if(e->lens[i]==l&&memcmp(e->names[i],n,l)==0)return e->regs[i];return -1;}
static int var_add(Emitter*e,const char*n,size_t l){ if(e->count>=MAX_VARS)return -1; int reg; if(e->func_mode){ reg=e->local_next++; if(reg>127)return -1; } else { reg=(int)e->count; } e->names[e->count]=n; e->lens[e->count]=l; e->regs[e->count]=reg; e->count++; return reg; }
static int alloc_temp(Emitter*e){ if(e->next_temp>=MAX_TEMPS){e->error=1;return TEMP_BASE;} return TEMP_BASE+(e->next_temp++); }
static void free_temp(Emitter*e){ if(e->next_temp>0)e->next_temp--; }
static void reset_temps(Emitter*e){ e->next_temp=0; }
static int is_cmp(BinOpKind op){return op==OP_LT||op==OP_GT||op==OP_LE||op==OP_GE||op==OP_EQEQ||op==OP_NEQ;}
static const char *arith_op(BinOpKind op){switch(op){case OP_ADD:return "add";case OP_SUB:return "sub";case OP_MUL:return "mul";case OP_DIV:return "div";case OP_MOD:return "mod";default:return NULL;}}
static const char *inv_jump(BinOpKind op){switch(op){case OP_LT:return "jge";case OP_GT:return "jle";case OP_LE:return "jg";case OP_GE:return "jl";case OP_EQEQ:return "jnz";case OP_NEQ:return "jz";default:return NULL;}}
static void emit_expr_into(Emitter*,Expr*,int); static void emit_stmt(Emitter*,Stmt*);
static void save_regs(Emitter*e){ for(int r=64;r<=253;r++) fprintf(e->out,"push r%d\n",r); }
static void restore_regs(Emitter*e){ for(int r=253;r>=64;r--) fprintf(e->out,"pop r%d\n",r); }
static void emit_expr_into(Emitter *e, Expr *x, int dest){ if(e->error)return; switch(x->kind){
    case EXPR_NUM: fprintf(e->out,"const r%d %lld\n",dest,x->as.num.value); break;
    case EXPR_VAR: { int src=var_find(e,x->as.var.name,x->as.var.name_len); if(src<0){e->error=1;return;} if(src!=dest) fprintf(e->out,"mov r%d r%d\n",dest,src); break; }
    case EXPR_UNARY: { int r=alloc_temp(e); emit_expr_into(e,x->as.unary.operand,r); fprintf(e->out,"neg r%d r%d\n",dest,r); free_temp(e); break; }
    case EXPR_BINOP: { if(is_cmp(x->as.binop.op)){e->error=1;return;} int rL=alloc_temp(e); emit_expr_into(e,x->as.binop.left,rL); int rR=alloc_temp(e); emit_expr_into(e,x->as.binop.right,rR); fprintf(e->out,"%s r%d r%d r%d\n",arith_op(x->as.binop.op),dest,rL,rR); free_temp(e); free_temp(e); break; }
    case EXPR_CALL: {
        save_regs(e);
        for(size_t i=x->as.call.arg_count; i>0; i--){
            int t=alloc_temp(e);
            emit_expr_into(e,x->as.call.args[i-1],t);
            fprintf(e->out,"push r%d\n",t);
            free_temp(e);
        }
        fprintf(e->out,"call FUNC_%.*s\n",(int)x->as.call.name_len,x->as.call.name);
        restore_regs(e);
        if(dest!=254) fprintf(e->out,"mov r%d r254\n",dest);
        break;
    }
    default: e->error=1; break;
    } }
static void emit_cond(Emitter *e, Expr *c, const char *fl){ if(e->error)return; if(c->kind==EXPR_BINOP&&is_cmp(c->as.binop.op)){ int rL=alloc_temp(e); emit_expr_into(e,c->as.binop.left,rL); int rR=alloc_temp(e); emit_expr_into(e,c->as.binop.right,rR); fprintf(e->out,"cmp r%d r%d\n",rL,rR); fprintf(e->out,"%s %s\n",inv_jump(c->as.binop.op),fl); free_temp(e); free_temp(e); } else { int r=alloc_temp(e); emit_expr_into(e,c,r); int rz=alloc_temp(e); fprintf(e->out,"const r%d 0\n",rz); fprintf(e->out,"cmp r%d r%d\n",r,rz); fprintf(e->out,"jz %s\n",fl); free_temp(e); free_temp(e); } }
static void emit_stmt(Emitter *e, Stmt *s){ if(e->error)return; reset_temps(e); switch(s->kind){
    case STMT_LET: { int reg=var_add(e,s->as.let.name,s->as.let.name_len); if(reg<0){e->error=1;return;} emit_expr_into(e,s->as.let.value,reg); break; }
    case STMT_ASSIGN: { int reg=var_find(e,s->as.assign.name,s->as.assign.name_len); if(reg<0){e->error=1;return;} emit_expr_into(e,s->as.assign.value,reg); break; }
    case STMT_PRINT: { if(s->as.print.value->kind==EXPR_STR){ fprintf(e->out,"conststr r128 \"%.*s\"\n",(int)s->as.print.value->as.str.text_len,s->as.print.value->as.str.text); fprintf(e->out,"printstr r128\n"); } else { emit_expr_into(e,s->as.print.value,PRINT_REG); fprintf(e->out,"print r%d\n",PRINT_REG); } break; }
    case STMT_IF: { int n=e->label_counter++; char el[32],end[32]; snprintf(el,sizeof el,"ELSE_%d",n); snprintf(end,sizeof end,"END_%d",n); emit_cond(e,s->as.ifs.cond,el); emit_stmt(e,s->as.ifs.then_block); if(s->as.ifs.else_block){ fprintf(e->out,"jmp %s\n",end); fprintf(e->out,"label %s\n",el); emit_stmt(e,s->as.ifs.else_block); fprintf(e->out,"label %s\n",end); } else fprintf(e->out,"label %s\n",el); break; }
    case STMT_WHILE: { int n=e->label_counter++; char st[32],en[32]; snprintf(st,sizeof st,"LOOP_%d",n); snprintf(en,sizeof en,"LOOPEND_%d",n); fprintf(e->out,"label %s\n",st); emit_cond(e,s->as.while_s.cond,en); emit_stmt(e,s->as.while_s.body); fprintf(e->out,"jmp %s\n",st); fprintf(e->out,"label %s\n",en); break; }
    case STMT_BLOCK: for(size_t i=0;i<s->as.block.count;i++){ emit_stmt(e,s->as.block.stmts[i]); if(e->error)return; } break;
    case STMT_RETURN: emit_expr_into(e,s->as.ret.value,254); fprintf(e->out,"jmp %s\n",e->cur_end); break;
    case STMT_FUNC: break;
    } }
static void emit_function(Emitter *e, Stmt *f){ if(e->error)return; e->saved_count=e->count; for(size_t i=0;i<e->count;i++){e->saved_names[i]=e->names[i];e->saved_lens[i]=e->lens[i];e->saved_regs[i]=e->regs[i];} e->func_mode=1; e->count=0; e->local_next=64; for(size_t i=0;i<f->as.func.param_count;i++){ if(var_add(e,f->as.func.params[i],f->as.func.param_lens[i])<0){e->error=1;return;} } fprintf(e->out,"label FUNC_%.*s\n",(int)f->as.func.name_len,f->as.func.name); for(size_t i=0;i<f->as.func.param_count;i++) fprintf(e->out,"pop r%d\n",64+(int)i); snprintf(e->cur_end,sizeof e->cur_end,"FUNC_%.*s_END",(int)f->as.func.name_len,f->as.func.name); emit_stmt(e,f->as.func.body); fprintf(e->out,"label %s\n",e->cur_end); fprintf(e->out,"ret\n"); e->func_mode=0; e->count=e->saved_count; for(size_t i=0;i<e->count;i++){e->names[i]=e->saved_names[i];e->lens[i]=e->saved_lens[i];e->regs[i]=e->saved_regs[i];} }
int emit_program(const Program *p, FILE *out){ Emitter e={0}; e.out=out; for(size_t i=0;i<p->count;i++) if(p->stmts[i]->kind!=STMT_FUNC){ emit_stmt(&e,p->stmts[i]); if(e.error)return -1; } fprintf(out,"jmp DONE\n"); for(size_t i=0;i<p->count;i++) if(p->stmts[i]->kind==STMT_FUNC){ emit_function(&e,p->stmts[i]); if(e.error)return -1; } fprintf(out,"label DONE\nhalt\n"); return 0; }
