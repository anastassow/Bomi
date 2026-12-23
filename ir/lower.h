//
// Created by Dimitar Anastassov on 29.09.26.
//

#ifndef BOMI_LOWER_H
#define BOMI_LOWER_H

#include "frontend/ast.h"
#include "ir/ir.h"

/* a local variable: its name and the stack slot ir_alloca gave it */
typedef struct Symbol {
    const char*    name;   /* borrowed from the AST node, not owned */
    Operand        addr;   /* %vN returned by ir_alloca */
    struct Symbol* next;
    const struct CType* type;   /* what the variable is: int, or a pointer to ... */
} Symbol;

typedef enum { CT_VOID, CT_INT, CT_PTR } CTypeKind;

typedef struct CType {
    CTypeKind           kind;
    const struct CType* base;   /* a pointer: what it points to.   an int: NULL */
    struct CType*       next;   /* the list of every box pointer_to made, only for freeing */
} CType;

typedef struct {
    IrProgram* program;
    IrFunc* current_func;
    IrBlock* current_block;
    Symbol* locals;        /* variables of current_func, newest first */
    CType*  types;         /* every [pointer] box made, freed at the end of lower_program */
} LoweringContext;

IrProgram* lower_program(const Node* program_root);

#endif //BOMI_LOWER_H
