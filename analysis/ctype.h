#ifndef CTYPE_H
#define CTYPE_H

struct LinkedList;

typedef enum { CT_VOID, CT_INT, CT_PTR } CTypeKind;

typedef struct CType {
    CTypeKind           kind;
    const struct CType* base;   /* a pointer: what it points to.   an int: NULL */
    struct CType*       next;   /* the list of every box pointer_to made, only for freeing */
} CType;

/* int x -> int, void f() -> void: the type the keywords before a name give */
const CType* ctype_from_specifiers(const struct LinkedList* specifiers);

/* int *p:  pointer_to(int) -> [pointer] -> [int] */
const CType* pointer_to(const CType* base);

/* frees every box pointer_to made: only when nothing uses a type anymore */
void         types_free(void);

#endif
