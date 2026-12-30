#include "ctype.h"

#include <stdio.h>
#include <stdlib.h>

#include "frontend/ast.h"

/* The C types the keywords name. They point to nothing, so they never differ:
 * one of each is enough, and every int variable shares ty_int.
 * Which one a variable gets is read from its keyword (ctype_from_specifiers). */
static const CType ty_void = { .kind = CT_VOID, .base = NULL };
static const CType ty_int  = { .kind = CT_INT,  .base = NULL };

/* every [pointer] box pointer_to made, newest first */
static CType* types = NULL;

/* The C type the specifiers (the keywords before a name) give: int x -> int, void f() -> void.
 * For now: exactly one TypeSpecifier (int or void),
 * or none at all, which means int (implicit int, like legacy()). */
const CType* ctype_from_specifiers(const LinkedList* specifiers) {
    const Node* first = specifiers ? specifiers->head : NULL;

    if (!first) return &ty_int;

    if (first->next) {
        fprintf(stderr, "Only one type specifier is supported\n");
        exit(EXIT_FAILURE);
    }

    const TypeSpecifierNode* spec = AS(first, TypeSpecifierNode, NODE_TYPE_SPECIFIER);

    switch (spec->keyword) {
        case TK_INT:  return &ty_int;
        case TK_VOID: return &ty_void;
        default:
            fprintf(stderr, "Unsupported type: %d\n", spec->keyword);
            exit(EXIT_FAILURE);
    }
}

/* a new box: a pointer to base.   int *p:  pointer_to(int) -> [pointer] -> [int] */
const CType* pointer_to(const CType* base) {
    CType* t = calloc(1, sizeof(CType));
    if (!t) {
        printf("Calloc failed on line: %d in file: %s", __LINE__, __FILE__);
        exit(1);
    }

    t->kind = CT_PTR;
    t->base = base;
    t->next = types;
    types = t;

    return t;
}

/* Frees every box pointer_to made. Only at the end of lower_program, not with the
 * symbols of each function: other types may point to a box (the type of &p points to p's). */
void types_free(void) {
    CType* t = types;

    while (t) {
        CType* next = t->next;
        free(t);
        t = next;
    }

    types = NULL;
}
