#ifndef SHABC_SEMA_H
#define SHABC_SEMA_H

#include "ast.h"

typedef struct {
    char error[256];
    int  error_line;
    int  error_col;
    int  has_error;
} Sema;

int sema_check(const Program *prog, Sema *s);

#endif
