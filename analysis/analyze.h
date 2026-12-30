#ifndef ANALYZE_H
#define ANALYZE_H

#include "frontend/ast.h"
#include "analysis/scope.h"
#include "analysis/symbol.h"

Symbol* analyze_program(Node* root);
void    free_symbols(Symbol* symbols);

#endif
