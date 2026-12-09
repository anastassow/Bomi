/*
 * ir_input.c: everything bomi lowers to IR right now, one feature per function.
 *
 *   bomi_ir tests/ir_input.c   ->  compiled/ir_input.ast   the AST
 *                                  compiled/ir_input.ll    the IR
 *
 * The comment after a line shows its value, or the IR it gives.
 * main is the program's answer once the backend runs again: 41.
 *
 * Rules this file follows, because bomi does not support more yet:
 *   - only int and void, and functions without parameters:  f()  or  f(void)
 *   - only block comments: a line comment is a syntax error
 *   - in every block, all declarations first, then the statements (C89)
 *   - every name declared once per function: there are no scopes yet
 * What stops bomi instead is listed at the end of the file.
 */


/* ---- prototypes: they only say a function exists, so they give no IR ----- */

int answer(void);
void nothing();


/* ---- functions and return -------------------------------------------------- */

int add(int x, int y) {
    return x + y;
}

/* ret i32 42 */
int answer(void) {
    return 42;
}

/* a void function that falls off the end: ret void */
void nothing() {
}

/* return; in a void function: ret void */
void early(void) {
    return;
}

/* no type at all means int (implicit int); falls off the end: ret i32 0 */
legacy() {
}

/* an int function that falls off the end: bomi adds ret i32 0 */
int no_return(void) {
    int x = 5;
    x = x + 1;
}

/* everything after the first return is skipped: returns 1 */
int after_return(void) {
    return 1;
    return 2;
}


/* ---- declarations ------------------------------------------------------------ */

int declarations(void) {
    int a;                      /* only an alloca */
    int b = 5;                  /* alloca, then store i32 5 */
    int c = b * 2;              /* the initializer is an expression: 10 */
    int d = {7};                /* braces around one value: 7 */
    int e = 1, f, g = e + 1;    /* three names in one declaration: e = 1, g = 2 */
    int helper(void);           /* a prototype inside a block: no IR */

    a = 3;
    f = 4;
    return a + b + c + d + e + f + g;     /* 3 + 5 + 10 + 7 + 1 + 4 + 2 = 32 */
}


/* ---- integer constants: the number itself, no instruction -------------------- */

int constants(void) {
    int dec = 42;
    int hex = 0x1F;             /* 31 */
    int suffixed = 7u;          /* the u is read and dropped: 7 */
    int biggest = 2147483647;   /* the biggest int */
    int negative = -2147483647; /* sub i32 0, 2147483647 */

    return dec + hex + suffixed + (biggest + negative);     /* 42 + 31 + 7 + 0 = 80 */
}


/* ---- + - * / % ----------------------------------------------------------------- */

int arithmetic(void) {
    int x = 20;
    int y = 3;
    int sum = x + y;            /* add:  23 */
    int diff = x - y;           /* sub:  17 */
    int prod = x * y;           /* mul:  60 */
    int quot = x / y;           /* sdiv: 6 */
    int rem = x % y;            /* srem: 2 */

    return sum + diff + prod + quot + rem;      /* 108 */
}

/* negative numbers: / and % round toward zero, like C */
int negative(void) {
    int n = -7;
    int q = n / 2;              /* -3, not -4 */
    int r = n % 2;              /* -1 */
    int s = n >> 1;             /* ashr keeps the sign: -4 */

    return q * 100 + r * 10 + s;                /* -300 - 10 - 4 = -314 */
}


/* ---- & | ^ << >> ------------------------------------------------------------- */

int bitwise(void) {
    int a = 12;                 /* 1100 */
    int b = 10;                 /* 1010 */
    int both = a & b;           /* and:  1000 = 8 */
    int either = a | b;         /* or:   1110 = 14 */
    int differ = a ^ b;         /* xor:  0110 = 6 */
    int left = a << 2;          /* shl:  48 */
    int right = a >> 1;         /* ashr: 6 */

    return both + either + differ + left + right;   /* 82 */
}


/* ---- precedence and brackets: the parser decides, the IR follows the tree ----- */

int precedence(void) {
    int a = 1 + 2 * 3;          /* * before +:   7 */
    int b = (1 + 2) * 3;        /* brackets:     9 */
    int c = 20 - 3 - 2;         /* left to right: 15 */
    int d = 1 + 1 << 2;         /* + before <<:  8 */
    int e = 6 & 1 << 2;         /* << before &:  4 */
    int f = 1 | 6 ^ 1;          /* ^ before |:   7 */

    return a + b + c + d + e + f;               /* 50 */
}


/* ---- unary - + ~ ++ -- ------------------------------------------------------- */

int unary(void) {
    int x = 5;
    int neg = -x;               /* sub i32 0, x:   -5 */
    int pos = +x;               /* no instruction:  5 */
    int inv = ~x;               /* xor i32 x, -1:  -6 */
    int pre = ++x;              /* x is 6, gives the new value: 6 */
    int post = x++;             /* x is 7, gives the old value: 6 */
    int pre_dec = --x;          /* x is 6: 6 */
    int post_dec = x--;         /* x is 5: 6 */

    return neg + pos + inv + pre + post + pre_dec + post_dec + x;  /* 23 */
}


/* ---- = and the 10 compound assignments ---------------------------------------- */

int assignments(void) {
    int x = 1;
    int y;
    int z;

    x = 10;                     /* store i32 10 */
    x += 5;                     /* load, add, store: 15 */
    x -= 3;                     /* 12 */
    x *= 4;                     /* 48 */
    x /= 5;                     /* 9 */
    x %= 7;                     /* 2 */
    x <<= 3;                    /* 16 */
    x >>= 1;                    /* 8 */
    x |= 5;                     /* 13 */
    x &= 6;                     /* 4 */
    x ^= 3;                     /* 7 */
    y = z = x;                  /* an assignment is a value: z = 7, then y = 7 */

    return x + y + z;           /* 21 */
}


/* ---- statements ------------------------------------------------------------------ */

int statements(void) {
    int x = 1;

    x + 100;                    /* an expression statement: worked out, then dropped */
    ;                           /* the empty statement: no IR */
    x = x * 3;                  /* 3 */
    {                           /* a nested block: lowered in place */
        int inner = 4;
        x = x + inner;          /* 7 */
    }
    {
    }                           /* an empty block: no IR */

    return x;                   /* 7 */
}


/* ---- main: a bit of everything ------------------------------------------------------ */

int main(void) {
    int x = 6;
    int y = {7};
    int r = x * y;              /* 42 */

    r -= 2;                     /* 40 */
    r += ++x;                   /* x = 7, r = 47 */
    r = r - x--;                /* r = 40, x = 6 */
    {
        int z = ~0;             /* -1 */
        r = r + z + 2;          /* 41 */
    }

    return r;                   /* the answer: 41 */
}


/* ---- not supported yet: each of these stops bomi with an error ---------------------
 *
 *   In the lowering (bomi_ir writes the .ast, then stops):
 *     int counter;               Global variables not supported yet: 'counter'
 *     int add(int a) { ... }     Function parameters not supported yet: 'add'
 *     x && y   x || y            Unsupported operator: <number>
 *     x, y   (the comma)         Unsupported operator: <number>
 *     int x = {1, 2};            An int initializer needs exactly one item
 *     int x;  { int x; }         Redeclaration of 'x'   (no scopes yet)
 *     return y;   z = 3;         Use of undeclared variable 'y' / 'z'
 *     return 3000000000;         Integer constant 3000000000 does not fit in an int
 *     void f() { return 1; }     Void function 'f' cannot return a value
 *     int f() { return; }        Function 'f' must return a value
 *
 *   In the parser:
 *     5 = 3;                     error: lvalue required as left operand of assignment
 *     answer();                  error: function calls not supported yet
 *     if  while  for  switch     error: if not supported yet  (and so on)
 *     char  long  pointers  ...  error: char not supported yet  (and so on)
 *     // a line comment          error: syntax error
 */
