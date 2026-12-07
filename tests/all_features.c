/*
 * all_features.c: everything bomi compiles now, from C to running ARM64.
 *
 *   scripts/run.sh tests/all_features.c      ->  answer: 0
 *
 * main checks every example against the value C gives it:
 *     bad |= (got) ^ expected;
 * a ^ b is 0 only when a == b, so bad stays 0 while every example is right.
 * (bomi has no if or == yet, so this is how main checks.)
 *
 * Each section of main has its own bit in the answer, so a wrong answer
 * says which sections failed:
 *     1  constants          16  precedence and brackets
 *     2  unary - + ~ ++ --   32  = and the compound assignments
 *     4  + - * / %           64  declarations and blocks
 *     8  & | ^ << >>        128  assignments as values, statements
 * answer: 12 = 4 + 8, so the arithmetic and the bitwise sections failed.
 *
 * The functions before main are compiled and assembled too, but bomi cannot
 * call a function yet, so only main runs. The comment on each one says what
 * it returns.
 *
 * Rules this file follows, because bomi does not support more yet:
 *   - only int and void, and functions without parameters:  f()  or  f(void)
 *   - only block comments: a line comment is a syntax error
 *   - in every block, all declarations first, then the statements (C89)
 *   - every name declared once per function: there are no scopes yet
 *   - no octal: 010 is read as 10
 *   - main must fit in 4095 bytes of stack: one slot per IR value
 */


/* ---- prototypes: they only say a function exists, so they give no code ---- */

int forty_two(void);
void nothing();
int takes_one(int a);       /* a prototype may have parameters, a definition not yet */


/* ---- functions and return ------------------------------------------------- */

/* returns x + y */
int add_func(int x, int y) {
    return x + y;
}

/* returns 42 */
int forty_two(void) {
    return 42;
}

/* a void function that falls off the end: just ret */
void nothing() {
}

/* return; in a void function */
void early(void) {
    int unused = 1;
    return;
}

/* no type at all means int (implicit int): returns 7 */
implicit() {
    return 7;
}

/* an int function that falls off the end: bomi returns 0 */
int falls_off(void) {
    int x = 5;
    x = x * 2;
}

/* an empty int function: returns 0 */
int empty() {
}

/* everything after the first return is skipped: returns 1 */
int returns_early(void) {
    return 1;
    return 2;
}

/* x and y are this function's own, not main's: returns 3 * 3 + 4 = 13 */
int own_locals(void) {
    int x = 3;
    int y = {4};
    {
        int z = x * x;
        y = y + z;
    }
    return y;
}


/* ---- main: runs every check ------------------------------------------------ */

int main(void) {
    int answer = 0;         /* one bit per failed section */
    int bad = 0;            /* the current section: 0 while every check is right */
    int t;                  /* folds bad into one bit */
    int x;
    int y;
    int a = 20;
    int b = 3;
    int n = -7;

    /* ---- 1: integer constants ----------------------------------------------- */
    x = 42;                 bad |= x ^ 42;
    x = 0x1F;               bad |= x ^ 31;              /* hex */
    x = 0XfF;               bad |= x ^ 255;             /* big X, small letters */
    x = 7u;                 bad |= x ^ 7;               /* suffixes are read and dropped */
    x = 7UL + 5lu;          bad |= x ^ 12;
    x = 65535;              bad |= (x - 65534) ^ 1;     /* the biggest one mov makes */
    x = 65536;              bad |= (x - 65535) ^ 1;     /* over 16 bits: movz + movk */
    x = 70000;              bad |= (x - 69999) ^ 1;
    x = 2147483647;         bad |= x ^ 0x7FFFFFFF;      /* the biggest int */
    x = -2147483647 - 1;    bad |= (x + 2147483647) ^ -1;  /* the smallest int */
    x = -5;                 bad |= x + 5;               /* a negative number */
    x = 0;                  bad |= x;

    t = bad;  t |= t >> 16;  t |= t >> 8;  t |= t >> 4;  t |= t >> 2;  t |= t >> 1;
    answer |= t & 1;
    bad = 0;

    /* ---- 2: unary - + ~ ++ -- ---------------------------------------------- */
    x = 5;
    bad |= -x + 5;                                      /* -5 */
    bad |= +x ^ 5;
    bad |= ~x ^ -6;                                     /* ~5 = -6 */
    bad |= - -x ^ 5;
    bad |= ~~x ^ 5;
    bad |= -~x ^ 6;
    bad |= ~-x ^ 4;                                     /* ~(-5) = 4 */
    bad |= ++x ^ 6;         bad |= x ^ 6;               /* gives the new value */
    bad |= x++ ^ 6;         bad |= x ^ 7;               /* gives the old value */
    bad |= --x ^ 6;         bad |= x ^ 6;
    bad |= x-- ^ 6;         bad |= x ^ 5;
    y = 0;  ++y;  y++;  ++y;  y--;
    bad |= y ^ 2;                                       /* as statements */
    x = -2147483647;        bad |= -x ^ 2147483647;

    t = bad;  t |= t >> 16;  t |= t >> 8;  t |= t >> 4;  t |= t >> 2;  t |= t >> 1;
    answer |= (t & 1) << 1;
    bad = 0;

    /* ---- 3: + - * / % : / and % round toward zero, like C ------------------- */
    bad |= (a + b) ^ 23;
    bad |= (a - b) ^ 17;
    bad |= (b - a) ^ -17;                               /* a negative result */
    bad |= (a * b) ^ 60;
    bad |= (n * b) ^ -21;                               /* negative times positive */
    bad |= (n * n) ^ 49;
    bad |= (1000 * 1000) ^ 1000000;                     /* over 16 bits */
    bad |= (a / b) ^ 6;
    bad |= (a % b) ^ 2;
    bad |= a / 21;                                      /* 20 / 21 = 0 */
    bad |= (n / 2) ^ -3;                                /* -7 / 2 = -3, not -4 */
    bad |= (n % 2) ^ -1;                                /* % takes the sign of the left side */
    bad |= (7 / -2) ^ -3;
    bad |= (7 % -2) ^ 1;
    bad |= (n / -2) ^ 3;
    bad |= (n % -2) ^ -1;
    bad |= (100000 / 7) ^ 14285;

    t = bad;  t |= t >> 16;  t |= t >> 8;  t |= t >> 4;  t |= t >> 2;  t |= t >> 1;
    answer |= (t & 1) << 2;
    bad = 0;

    /* ---- 4: & | ^ << >> ------------------------------------------------------ */
    bad |= (12 & 10) ^ 8;                               /* 1100 & 1010 = 1000 */
    bad |= (12 | 10) ^ 14;                              /* 1110 */
    bad |= (12 ^ 10) ^ 6;                               /* 0110 */
    bad |= (n & 0xFF) ^ 249;                            /* -7 ends in 11111001 */
    bad |= (n ^ -1) ^ 6;                                /* ^ with all ones is ~ */
    bad |= (3 << 4) ^ 48;
    bad |= (a << b) ^ 160;                              /* shift by a variable: 20 << 3 */
    bad |= (1 << 30) ^ 1073741824;
    bad |= (48 >> 2) ^ 12;
    bad |= (0x7FFFFFFF >> 30) ^ 1;
    bad |= (n >> 1) ^ -4;                               /* >> keeps the sign: -7 >> 1 */
    bad |= (n >> 31) ^ -1;

    t = bad;  t |= t >> 16;  t |= t >> 8;  t |= t >> 4;  t |= t >> 2;  t |= t >> 1;
    answer |= (t & 1) << 3;
    bad = 0;

    /* ---- 5: precedence and brackets ------------------------------------------- */
    bad |= (1 + 2 * 3) ^ 7;                             /* * before + */
    bad |= ((1 + 2) * 3) ^ 9;                           /* brackets first */
    bad |= (20 - 3 - 2) ^ 15;                           /* left to right: (20 - 3) - 2 */
    bad |= (20 / 3 / 2) ^ 3;                            /* (20 / 3) / 2 */
    bad |= (100 / 10 * 2) ^ 20;                         /* (100 / 10) * 2, not 100 / 20 */
    bad |= (17 % 5 * 3) ^ 6;                            /* (17 % 5) * 3 */
    bad |= (1 + 2 * 3 - 8 / 4 % 3) ^ 5;                 /* 1 + 6 - (2 % 3) */
    bad |= (1 + 1 << 2) ^ 8;                            /* + before <<: (1 + 1) << 2 */
    bad |= (64 >> 2 >> 1) ^ 8;                          /* (64 >> 2) >> 1 */
    bad |= (6 & 1 << 2) ^ 4;                            /* << before &: 6 & (1 << 2) */
    bad |= (1 | 6 ^ 3 & 5) ^ 7;                         /* & then ^ then |: 1 | (6 ^ 1) */
    bad |= (-2 * -3) ^ 6;                               /* unary before binary */
    bad |= (-a % 7) ^ -6;                               /* (-20) % 7 */
    bad |= (~0 & 15) ^ 15;
    bad |= ((((1)))) ^ 1;

    t = bad;  t |= t >> 16;  t |= t >> 8;  t |= t >> 4;  t |= t >> 2;  t |= t >> 1;
    answer |= (t & 1) << 4;
    bad = 0;

    /* ---- 6: = and the 10 compound assignments --------------------------------- */
    x = 9;                  bad |= x ^ 9;
    x = a + b;              bad |= x ^ 23;
    x = x * 2;              bad |= x ^ 46;              /* x on both sides */
    x = 5;      x += 3;     bad |= x ^ 8;
    x = 5;      x -= 8;     bad |= x ^ -3;
    x = 5;      x *= -3;    bad |= x ^ -15;
    x = 50;     x /= 3;     bad |= x ^ 16;
    x = 50;     x %= 7;     bad |= x ^ 1;
    x = 5;      x <<= 3;    bad |= x ^ 40;
    x = -64;    x >>= 2;    bad |= x ^ -16;             /* keeps the sign */
    x = 14;     x &= 7;     bad |= x ^ 6;
    x = 8;      x |= 3;     bad |= x ^ 11;
    x = 15;     x ^= 5;     bad |= x ^ 10;
    x = 2;      x += a * b; bad |= x ^ 62;              /* an expression on the right */
    x = 3;      x *= x;     bad |= x ^ 9;
    (x) = 4;    (x) += 1;   bad |= x ^ 5;               /* brackets around the target */

    t = bad;  t |= t >> 16;  t |= t >> 8;  t |= t >> 4;  t |= t >> 2;  t |= t >> 1;
    answer |= (t & 1) << 5;
    bad = 0;

    /* ---- 7: declarations and blocks: a block can declare its own names -------- */
    {
        int d1;                         /* no value yet */
        int d2 = 5;                     /* a constant */
        int d3 = d2 * 2;                /* an expression, using the line above: 10 */
        int d4 = {7};                   /* braces around one value */
        int d5 = {{8}};                 /* braces inside braces */
        int d6 = {9,};                  /* a comma after the value */
        int d7 = 1, d8, d9 = d7 + 1;    /* three names in one declaration: 1, ?, 2 */
        int d10 = -d2;                  /* -5 */
        int proto(void);                /* a prototype in a block: no code */

        d1 = 3;
        d8 = 4;
        bad |= d1 ^ 3;
        bad |= d3 ^ 10;
        bad |= d4 ^ 7;
        bad |= d5 ^ 8;
        bad |= d6 ^ 9;
        bad |= d9 ^ 2;
        bad |= (d1 + d2 + d3 + d4 + d5 + d6 + d7 + d8 + d9 + d10) ^ 44;
        {
            int deeper = d2 + 1;        /* a block inside a block sees the outer names */

            bad |= deeper ^ 6;
            d2 = 50;                    /* and can change them */
        }
        bad |= d2 ^ 50;
        {
        }                               /* an empty block: no code */
    }

    t = bad;  t |= t >> 16;  t |= t >> 8;  t |= t >> 4;  t |= t >> 2;  t |= t >> 1;
    answer |= (t & 1) << 6;
    bad = 0;

    /* ---- 8: an assignment is also a value; statements -------------------------- */
    y = (x = 5) + 1;        bad |= (x * 10 + y) ^ 56;   /* x = 5, y = 6 */
    x = y = 7;              bad |= (x + y) ^ 14;        /* chained: right to left */
    x = 1;  y = (x += 4) * 2;   bad |= (x * 100 + y) ^ 510;  /* x = 5, y = 10 */
    y = ++x + 1;            bad |= (x * 10 + y) ^ 67;   /* x = 6, y = 7 */

    x = 4;
    x + 1;                                              /* worked out, then dropped */
    3 * 3;
    x;
    -x;
    ;                                                   /* the empty statement */
    ;;
    bad |= x ^ 4;                                       /* x is still 4 */

    t = bad;  t |= t >> 16;  t |= t >> 8;  t |= t >> 4;  t |= t >> 2;  t |= t >> 1;
    answer |= (t & 1) << 7;

    return answer;
}


/* ---- errors -----------------------------------------------------------------
 * Each of these stops bomi with an error. To see one, put it into main
 * (a declaration goes before the first statement).
 *
 *   In the lowering:
 *     int add(int a) { ... }     Function parameters not supported yet: 'add'
 *     x < y   x == y   x && y    Unsupported operator: <number>
 *     !x   &x   *p               Unsupported unary operator
 *     int x = {1, 2};            An int initializer needs exactly one item
 *     int x;  { int x; }         Redeclaration of 'x'   (no scopes yet)
 *     return y;   z = 3;         Use of undeclared variable 'y' / 'z'
 *     return 3000000000;         Integer constant 3000000000 does not fit in an int
 *     void f() { return 1; }     Void function 'f' cannot return a value
 *     int f() { return; }        Function 'f' must return a value
 *
 *   In the parser:
 *     5 = 3;                     error: lvalue required as left operand of assignment
 *     forty_two();               error: function calls not supported yet
 *     if  while  for  switch     error: if not supported yet  (and so on)
 *     char  long  pointers  ...  error: char not supported yet  (and so on)
 *     int x = 1;  x = 2;  int y; error: syntax error  (declarations first)
 *     // a line comment          error: syntax error
 *
 *   In the backend:
 *     main too long              frame_layout: function 'main' needs ... bytes of
 *                                stack, at most 4095 are supported
 */
