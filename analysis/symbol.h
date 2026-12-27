#ifndef SYMBOL_H
#define SYMBOL_H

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

#endif
