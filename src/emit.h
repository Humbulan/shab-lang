#ifndef SHABC_EMIT_H
#define SHABC_EMIT_H

#include "ast.h"
#include <stdio.h>

int emit_program(const Program *prog, FILE *out);

#endif
