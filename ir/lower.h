//
// Created by Dimitar Anastassov on 29.09.26.
//

#ifndef BOMI_LOWER_H
#define BOMI_LOWER_H

#include "frontend/ast.h"
#include "ir/ir.h"
#include "analysis/symbol.h"

typedef struct {
    IrProgram* program;
    IrFunc* current_func;
    IrBlock* current_block;
    Symbol* locals;        /* variables of current_func, newest first */
    CType*  types;         /* every [pointer] box made, freed at the end of lower_program */
} LoweringContext;

IrProgram* lower_program(const Node* program_root);

#endif //BOMI_LOWER_H
