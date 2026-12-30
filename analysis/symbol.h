#ifndef SYMBOL_H
#define SYMBOL_H

#include "ctype.h"
#include "ir/ir.h"

typedef struct Symbol {
    const char*    name;   /* borrowed from the AST node, not owned */
    Operand        addr;   /* %vN returned by ir_alloca */
    struct Symbol* next;
    const struct CType* type;   /* what the variable is: int, or a pointer to ... */
} Symbol;

#endif
