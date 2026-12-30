#include "scope.h"

#include <stdio.h>
#include <stdlib.h>

Scope* scope_push(Scope* outer) {
    Scope* s = malloc(sizeof(Scope));
    if (!s) {
        printf("Out of memory\n");
        exit(1);
    }

    s->names = new_map();
    s->outer = outer;
    return s;
}

/* frees only the table: the Symbols outlive it, because the nodes point to them */
Scope* scope_pop(Scope* s) {
    Scope* outer = s->outer;
    map_free(s->names);
    free(s);
    return outer;
}

Symbol* scope_add(Scope* s, Symbol* sym) {
    return map_put(s->names, sym->name, sym);
}

Symbol* scope_lookup(const Scope* s, const char* name) {
    for (; s; s = s->outer) {
        Symbol* sym = map_get(s->names, name);
        if (sym) return sym;
    }

    return NULL;
}
