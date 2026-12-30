#ifndef SCOPE_H
#define SCOPE_H

#include "symbol.h"
#include "data_structures/hashMap.h"

typedef struct Scope {
    HashMap*      names;    /* name -> Symbol*, only the names declared in this scope */
    struct Scope* outer;    /* NULL for the file scope */
} Scope;

Scope*  scope_push(Scope* outer);
Scope*  scope_pop(Scope* s);                                /* returns the outer scope */
Symbol* scope_add(Scope* s, Symbol* sym);                   /* NULL, or the Symbol already declared with that name */
Symbol* scope_lookup(const Scope* s, const char* name);     /* NULL: undeclared */

#endif
