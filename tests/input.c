/*
 * input.c: one example of everything bomi's parser builds into the new AST.
 * Every node type appears at least once; the comment says which.
 *
 * Only block comments (the lexer has no line comments) and, in every block,
 * the declarations first, then the statements (C89).
 */


/* ---- declarations at file scope -------------------------------------------- */

int counter;                        /* Declaration, one InitDeclarator, no initializer */
int first = 1, second, third = 3;   /* one Declaration, three InitDeclarators */
int boxed = {7};                    /* InitializerList: a value in braces */

int add(int a, int b);              /* a prototype: Declaration with a FunctionDeclarator */
int nothing(void);                  /* (void): one ParameterDeclaration with no name */


/* ---- function definitions -------------------------------------------------- */

int add(int a, int b) {             /* FunctionDefinition with two ParameterDeclarations */
    return a + b;
}

void reset() {                      /* TypeSpecifier void, and a return with no value */
    counter = 0;
    return;
}

legacy() {                          /* no return type: specifiers is an empty list */
    return 0;
}


/* ---- statements and expressions -------------------------------------------- */

int main() {
    int x = 10;                     /* IntegerConstant */
    int y = 0x1F, z;                /* a hex constant, and two names in one Declaration */

    ;                               /* the empty statement: adds nothing to the block */

    {                               /* a CompoundStatement inside the body */
        int inner = x;
        inner = inner + 1;
    }

    /* BinaryExpression: arithmetic, shifts and bitwise */
    z = x * y / 3 % 4 + 2 - 1;
    z = (x << 2) >> 1;
    z = (x & y) | (z ^ 5);          /* brackets make no node: same tree as without */

    /* BinaryExpression: comparisons and logic */
    z = (x < y && y > 1) || x <= 2;
    z = x >= y != (x == y);

    /* UnaryExpression: - + ~ ! & * and the four ++ -- */
    z = -x + +y - ~z;
    z = !x;
    z = *&x;
    ++x;
    --x;
    x++;
    x--;

    /* AssignmentExpression: = chained, and the ten compound assignments */
    x = y = 2;
    x += 1;
    x -= 1;
    x *= 2;
    x /= 2;
    x %= 3;
    x <<= 1;
    x >>= 1;
    x &= 7;
    x |= 8;
    x ^= 2;

    /* BinaryExpression with the comma operator */
    x = 1, y = 2;

    return x;                       /* ReturnStatement with an IdentifierExpression */
}
