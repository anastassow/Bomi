#ifndef CTYPE_H
#define CTYPE_H

typedef enum { CT_VOID, CT_INT, CT_PTR } CTypeKind;

typedef struct CType {
    CTypeKind           kind;
    const struct CType* base;   /* a pointer: what it points to.   an int: NULL */
    struct CType*       next;   /* the list of every box pointer_to made, only for freeing */
} CType;

#endif
