/*
 * input_all.c: the full test. Everything bomi compiles now, from C to
 * running ARM64, in one file.
 *
 *   bomi_test_all              CLion: pick bomi_test_all and press Run
 *
 * There is no main: bomi cannot call functions yet, and one main with every
 * check would need more than 4095 bytes of stack. Instead the driver
 * (tests/input_all_driver.c, compiled by clang) calls every function here.
 * bomi_test_all links the driver twice and runs both programs:
 *   with bomi's input_all.s      the program under test
 *   with clang's input_all.c     the reference: what C says the answers are
 *
 * Three kinds of functions:
 *   t_...    a self-check. It returns 0 when every check in it is right, else
 *            one bit per wrong check: check N is the line ending in  << N.
 *            A check is  bad |= (got != expected) << N;  with no if, so a
 *            broken if or loop cannot hide itself by also breaking the check.
 *            clang must get 0 too, or the expected value here is wrong.
 *   f_...    a small program with parameters (gcd, fib, primes ...). The
 *   op_...   driver calls it with many inputs and compares bomi's answers
 *            with clang's, so these need no expected values.
 *
 * Rules this file follows, because bomi does not support more yet:
 *   - only int and void; at most 8 parameters
 *   - no calls, &&, ||, the comma operator, ?:, break, continue, do-while
 *   - only block comments: a line comment is a syntax error
 *   - in every block, all declarations first, then the statements (C89)
 *   - every name declared once per function: there are no scopes yet
 *   - constants fit in an int, no octal (010 is read as 10), and no
 *     u or L suffix where it would change the meaning (only in  x = 7u;)
 *   - nothing C leaves undefined: clang has to agree with every answer
 *
 * When a feature lands, add its checks here (and the calls to the driver).
 */


/* ---- prototypes: they only say a function exists, so they give no code ---- */

int f_gcd(int a, int b);
int t_constants(void);
void f_void();


/* ==== 1. values and operators =============================================== */

int t_constants(void) {
    int bad = 0;
    int x;

    x = 42;                 bad |= (x != 42) << 0;
    x = 0;                  bad |= (x != 0) << 1;
    x = 0x1F;               bad |= (x != 31) << 2;                  /* hex */
    x = 0XfF;               bad |= (x != 255) << 3;                 /* big X, small letters */
    x = 0xABCDEF;           bad |= (x != 11259375) << 4;
    x = 7u;                 bad |= (x != 7) << 5;                   /* suffixes are read and dropped */
    x = 7UL + 5lu;          bad |= (x != 12) << 6;
    x = 9L;                 bad |= (x != 9) << 7;
    x = 4095;               bad |= (x != 4095) << 8;                /* the biggest cmp #imm */
    x = 4096;               bad |= (x != 4096) << 9;                /* one more: cmp needs a register */
    x = 65535;              bad |= (x != 65535) << 10;              /* the biggest one mov makes */
    x = 65536;              bad |= (x != 65536) << 11;              /* over 16 bits: movz + movk */
    x = 70000;              bad |= (x != 70000) << 12;
    x = 2147483647;         bad |= (x != 0x7FFFFFFF) << 13;         /* the biggest int */
    x = -2147483647 - 1;    bad |= (x + 2147483647 != -1) << 14;        /* the smallest int */
    x = -5;                 bad |= (x != -5) << 15;                 /* a negative number */
    x = -65536;             bad |= (x != -65536) << 16;
    x = -70000;             bad |= (x + 70000 != 0) << 17;
    bad |= (42 != 42) << 18;                                        /* constants on both sides */
    bad |= (0x10 != 16) << 19;
    bad |= (70000 != 70000) << 20;

    return bad;
}

int t_unary(void) {
    int bad = 0;
    int x = 5;
    int y;

    bad |= (-x != -5) << 0;
    bad |= (+x != 5) << 1;
    bad |= (~x != -6) << 2;                                         /* ~5 = -6 */
    bad |= (!x != 0) << 3;
    bad |= (!0 != 1) << 4;
    bad |= (!!x != 1) << 5;
    bad |= (!-1 != 0) << 6;                                         /* any non-zero value is true */
    bad |= (- -x != 5) << 7;
    bad |= (~~x != 5) << 8;
    bad |= (-~x != 6) << 9;
    bad |= (~-x != 4) << 10;                                        /* ~(-5) = 4 */
    bad |= (++x != 6) << 11;                                        /* gives the new value */
    bad |= (x != 6) << 12;
    bad |= (x++ != 6) << 13;                                        /* gives the old value */
    bad |= (x != 7) << 14;
    bad |= (--x != 6) << 15;
    bad |= (x-- != 6) << 16;
    bad |= (x != 5) << 17;
    y = 0;  ++y;  y++;  ++y;  y--;                                  /* as statements */
    bad |= (y != 2) << 18;
    y = 2147483647;
    bad |= (-y != -2147483647) << 19;
    bad |= (~0 != -1) << 20;
    bad |= (-0 != 0) << 21;
    bad |= (!(x - 5) != 1) << 22;
    y = 10;  y = -y + ~y;                                           /* -10 + -11 */
    bad |= (y != -21) << 23;

    return bad;
}

int t_arith(void) {
    int bad = 0;
    int a = 20;
    int b = 3;
    int n = -7;

    bad |= (a + b != 23) << 0;
    bad |= (a - b != 17) << 1;
    bad |= (b - a != -17) << 2;                                     /* a negative result */
    bad |= (a * b != 60) << 3;
    bad |= (n * b != -21) << 4;                                     /* negative times positive */
    bad |= (n * n != 49) << 5;
    bad |= (1000 * 1000 != 1000000) << 6;                           /* over 16 bits */
    bad |= (a / b != 6) << 7;
    bad |= (a % b != 2) << 8;
    bad |= (a / 21 != 0) << 9;
    bad |= (n / 2 != -3) << 10;                                     /* toward zero: -3, not -4 */
    bad |= (n % 2 != -1) << 11;                                     /* % takes the sign of the left side */
    bad |= (7 / -2 != -3) << 12;
    bad |= (7 % -2 != 1) << 13;
    bad |= (n / -2 != 3) << 14;
    bad |= (n % -2 != -1) << 15;
    bad |= (100000 / 7 != 14285) << 16;
    bad |= (100000 % 7 != 5) << 17;
    bad |= (a + n * b - a / b != -7) << 18;                         /* 20 + -21 - 6 */
    bad |= (a - a != 0) << 19;
    bad |= (a * 0 != 0) << 20;
    bad |= (a / 1 != 20) << 21;
    bad |= (a % 1 != 0) << 22;
    bad |= (0 - a != -20) << 23;
    bad |= (46341 * 46340 != 2147441940) << 24;                     /* just fits in an int */
    bad |= (2147483647 / 2 != 1073741823) << 25;
    bad |= (-2147483647 % 10 != -7) << 26;

    return bad;
}

int t_bitwise(void) {
    int bad = 0;
    int a = 20;
    int b = 3;
    int n = -7;

    bad |= ((12 & 10) != 8) << 0;                                   /* 1100 & 1010 = 1000 */
    bad |= ((12 | 10) != 14) << 1;                                  /* 1110 */
    bad |= ((12 ^ 10) != 6) << 2;                                   /* 0110 */
    bad |= ((n & 0xFF) != 249) << 3;                                /* -7 ends in 11111001 */
    bad |= ((n | 0) != -7) << 4;
    bad |= ((n ^ -1) != 6) << 5;                                    /* ^ with all ones is ~ */
    bad |= ((a & 0) != 0) << 6;
    bad |= ((a | -1) != -1) << 7;
    bad |= ((a ^ a) != 0) << 8;
    bad |= ((3 << 4) != 48) << 9;
    bad |= ((a << b) != 160) << 10;                                 /* shift by a variable: 20 << 3 */
    bad |= ((1 << 30) != 1073741824) << 11;
    bad |= ((1 << 0) != 1) << 12;
    bad |= ((48 >> 2) != 12) << 13;
    bad |= ((0x7FFFFFFF >> 30) != 1) << 14;
    bad |= ((n >> 1) != -4) << 15;                                  /* >> keeps the sign: -7 >> 1 */
    bad |= ((n >> 31) != -1) << 16;
    bad |= ((a >> b) != 2) << 17;
    bad |= ((0xF0F0 & 0x0FF0) != 0x00F0) << 18;
    bad |= ((0xF0F0 | 0x0F0F) != 0xFFFF) << 19;
    bad |= ((0xF0F0 ^ 0xFFFF) != 0x0F0F) << 20;
    bad |= ((0x12345678 >> 16) != 0x1234) << 21;
    bad |= ((0x1234 << 16) != 0x12340000) << 22;

    return bad;
}

int t_compare(void) {
    int bad = 0;
    int a = 3;
    int b = 5;
    int n = -4;
    int big = 70000;

    bad |= ((a < b) != 1) << 0;
    bad |= ((b < a) != 0) << 1;
    bad |= ((a < a) != 0) << 2;
    bad |= ((a > b) != 0) << 3;
    bad |= ((b > a) != 1) << 4;
    bad |= ((a <= a) != 1) << 5;
    bad |= ((b <= a) != 0) << 6;
    bad |= ((a >= a) != 1) << 7;
    bad |= ((a >= b) != 0) << 8;
    bad |= ((a == a) != 1) << 9;
    bad |= ((a == b) != 0) << 10;
    bad |= ((a != b) != 1) << 11;
    bad |= ((a != a) != 0) << 12;
    bad |= ((n < a) != 1) << 13;                                    /* signed: -4 < 3 */
    bad |= ((n > 0) != 0) << 14;
    bad |= ((n < -3) != 1) << 15;
    bad |= ((big > 4095) != 1) << 16;
    bad |= ((big == 70000) != 1) << 17;                             /* too big for cmp #imm */
    bad |= ((big < 65536) != 0) << 18;
    bad |= ((a < 4096) != 1) << 19;
    bad |= ((0 < a) != 1) << 20;                                    /* the constant on the left */
    bad |= ((70000 > big) != 0) << 21;
    bad |= ((a < b) + (b < a) + (a == 3) != 2) << 22;               /* a comparison is a value: 0 or 1 */
    bad |= ((1 < 2 < 3) != 1) << 23;                                /* (1 < 2) < 3  is  1 < 3 */
    bad |= ((3 > 2 > 1) != 0) << 24;                                /* (3 > 2) > 1  is  1 > 1 */
    bad |= (((a < b) == (n < 0)) != 1) << 25;
    bad |= ((-2147483647 - 1 < 2147483647) != 1) << 26;             /* the smallest and the biggest int */
    bad |= ((a < b) * 10 != 10) << 27;
    bad |= (-(a < b) != -1) << 28;
    bad |= (~(a == a) != -2) << 29;
    bad |= (!(a < b) != 0) << 30;

    return bad;
}

int t_precedence(void) {
    int bad = 0;
    int a = 20;

    bad |= (1 + 2 * 3 != 7) << 0;                                   /* * before + */
    bad |= ((1 + 2) * 3 != 9) << 1;                                 /* brackets first */
    bad |= (20 - 3 - 2 != 15) << 2;                                 /* left to right: (20 - 3) - 2 */
    bad |= (20 / 3 / 2 != 3) << 3;                                  /* (20 / 3) / 2 */
    bad |= (100 / 10 * 2 != 20) << 4;                               /* (100 / 10) * 2, not 100 / 20 */
    bad |= (17 % 5 * 3 != 6) << 5;                                  /* (17 % 5) * 3 */
    bad |= (1 + 2 * 3 - 8 / 4 % 3 != 5) << 6;                       /* 1 + 6 - (2 % 3) */
    bad |= (1 + 1 << 2 != 8) << 7;                                  /* + before <<: (1 + 1) << 2 */
    bad |= (64 >> 2 >> 1 != 8) << 8;                                /* (64 >> 2) >> 1 */
    bad |= ((6 & 1 << 2) != 4) << 9;                                /* << before &: 6 & (1 << 2) */
    bad |= ((1 | 6 ^ 3 & 5) != 7) << 10;                            /* & then ^ then |: 1 | (6 ^ 1) */
    bad |= (-2 * -3 != 6) << 11;                                    /* unary before binary */
    bad |= (-a % 7 != -6) << 12;                                    /* (-20) % 7 */
    bad |= ((~0 & 15) != 15) << 13;
    bad |= ((((1))) != 1) << 14;
    bad |= ((1 + 2 < 4) != 1) << 15;                                /* + before <: (1 + 2) < 4 */
    bad |= ((2 < 3 == 1) != 1) << 16;                               /* < before ==: (2 < 3) == 1 */
    bad |= ((1 == 1 != 0) != 1) << 17;                              /* == and != left to right */
    bad |= ((5 & 1 == 1) != 1) << 18;                               /* == before &: 5 & (1 == 1) */
    bad |= ((4 | 1 != 1) != 4) << 19;                               /* != before |: 4 | (1 != 1) */
    bad |= ((3 ^ 1 == 1) != 2) << 20;                               /* == before ^: 3 ^ (1 == 1) */
    bad |= ((1 << 2 < 5) != 1) << 21;                               /* << before <: (1 << 2) < 5 */
    bad |= ((!a == 0) != 1) << 22;                                  /* ! before ==: (!a) == 0 */
    bad |= ((-a < 0) != 1) << 23;
    bad |= ((a - 20 == 0) != 1) << 24;                              /* - before == */
    bad |= (~1 + 1 != -1) << 25;                                    /* ~ before +: (~1) + 1 */

    return bad;
}

int t_assign(void) {
    int bad = 0;
    int a = 20;
    int b = 3;
    int x;
    int y;
    int z;

    x = 9;                  bad |= (x != 9) << 0;
    x = a + b;              bad |= (x != 23) << 1;
    x = x * 2;              bad |= (x != 46) << 2;                  /* x on both sides */
    x = 5;      x += 3;     bad |= (x != 8) << 3;
    x = 5;      x -= 8;     bad |= (x != -3) << 4;
    x = 5;      x *= -3;    bad |= (x != -15) << 5;
    x = 50;     x /= 3;     bad |= (x != 16) << 6;
    x = 50;     x %= 7;     bad |= (x != 1) << 7;
    x = 5;      x <<= 3;    bad |= (x != 40) << 8;
    x = -64;    x >>= 2;    bad |= (x != -16) << 9;                 /* keeps the sign */
    x = 14;     x &= 7;     bad |= (x != 6) << 10;
    x = 8;      x |= 3;     bad |= (x != 11) << 11;
    x = 15;     x ^= 5;     bad |= (x != 10) << 12;
    x = 2;      x += a * b; bad |= (x != 62) << 13;                 /* an expression on the right */
    x = 3;      x *= x;     bad |= (x != 9) << 14;
    (x) = 4;    (x) += 1;   bad |= (x != 5) << 15;                  /* brackets around the target */

    /* an assignment is also a value: the new value */
    y = (x = 5) + 1;            bad |= (x * 10 + y != 56) << 16;        /* x = 5, y = 6 */
    x = y = 7;                  bad |= (x + y != 14) << 17;             /* chained: right to left */
    x = 1;  y = (x += 4) * 2;   bad |= (x * 100 + y != 510) << 18;      /* x = 5, y = 10 */
    y = ++x + 1;                bad |= (x * 10 + y != 67) << 19;        /* x = 6, y = 7 */
    x = y = z = -1;             bad |= (x + y + z != -3) << 20;
    x = 7;                      bad |= ((x = 0) != 0) << 21;
    x = 6;  y = x++ * 2;        bad |= (x * 100 + y != 712) << 22;      /* x = 7, y = 12 */
    x = 6;  y = x-- - 1;        bad |= (x * 100 + y != 505) << 23;      /* x = 5, y = 5 */

    return bad;
}

int t_decls(void) {
    int bad = 0;
    int d1;                             /* no value yet */
    int d2 = 5;                         /* a constant */
    int d3 = d2 * 2;                    /* an expression, using the line above: 10 */
    int d4 = {7};                       /* braces around one value */
    int d5 = {{8}};                     /* braces inside braces */
    int d6 = {9,};                      /* a comma after the value */
    int d7 = 1, d8, d9 = d7 + 1;        /* three names in one declaration: 1, ?, 2 */
    int d10 = -d2;                      /* -5 */
    int d11 = d2 < d3;                  /* a comparison: 1 */
    int proto(void);                    /* a prototype in a block: no code */

    d1 = 3;
    d8 = 4;
    bad |= (d1 != 3) << 0;
    bad |= (d3 != 10) << 1;
    bad |= (d4 != 7) << 2;
    bad |= (d5 != 8) << 3;
    bad |= (d6 != 9) << 4;
    bad |= (d9 != 2) << 5;
    bad |= (d10 != -5) << 6;
    bad |= (d11 != 1) << 7;
    bad |= (d1 + d2 + d3 + d4 + d5 + d6 + d7 + d8 + d9 + d10 != 44) << 8;
    {
        int inner = d2 + 1;             /* a block sees the names outside it */

        bad |= (inner != 6) << 9;
        d2 = 50;                        /* and can change them */
    }
    bad |= (d2 != 50) << 10;
    {
        {
            int deep = 1;
            {
                deep = deep + 1;        /* three blocks down */
            }
            bad |= (deep != 2) << 11;
        }
    }
    {
    }                                   /* an empty block: no code */

    /* statements that only work something out: the value is dropped */
    d1 + 1;
    3 * 3;
    d1;
    -d1;
    d1 == 3;
    ;                                   /* the empty statement */
    ;;
    bad |= (d1 != 3) << 12;             /* d1 is still 3 */

    return bad;
}


/* ==== 2. control flow ======================================================== */

int t_if(void) {
    int bad = 0;
    int x = 5;
    int r;
    int count = 0;

    r = 0;  if (x == 5) r = 1;                  bad |= (r != 1) << 0;           /* no else, taken */
    r = 0;  if (x == 6) r = 1;                  bad |= (r != 0) << 1;           /* no else, not taken */
    if (x < 10) r = 2; else r = 3;              bad |= (r != 2) << 2;           /* then */
    if (x > 10) r = 2; else r = 3;              bad |= (r != 3) << 3;           /* else */

    /* else if: a chain, each arm once */
    if (x < 0) r = 1; else if (x < 5) r = 2; else if (x < 10) r = 3; else r = 4;
    bad |= (r != 3) << 4;
    if (x < 0) r = 1; else if (x < 5) r = 2; else r = 4;
    bad |= (r != 4) << 5;

    r = 0;  if (x > 0) { if (x > 3) { r = 7; } }        bad |= (r != 7) << 6;       /* nested */
    r = 0;  if (x > 0) if (x > 9) r = 1; else r = 2;    bad |= (r != 2) << 7;       /* the else belongs to the inner if */
    r = 0;  if (x > 9) if (x > 0) r = 1; else r = 2;    bad |= (r != 0) << 8;       /* so here neither runs */

    /* what counts as true */
    r = 0;  if (x) r = 1;                       bad |= (r != 1) << 9;           /* any non-zero value */
    r = 0;  if (-1) r = 1;                      bad |= (r != 1) << 10;
    r = 0;  if (0) r = 1;                       bad |= (r != 0) << 11;          /* constant conditions */
    r = 0;  if (1) r = 1;                       bad |= (r != 1) << 12;
    r = 0;  if (x - 5) r = 1;                   bad |= (r != 0) << 13;          /* 0 is false */

    /* the condition runs exactly once, side effects and all */
    r = 0;  if (r = 3) count = 1;               bad |= (r + count != 4) << 14;
    r = 1;  if (r = 0) count = 10;              bad |= (count != 1) << 15;
    r = 0;  if (r++) count = 20;                bad |= (r * 10 + count != 11) << 16;

    /* empty branches */
    if (x) ;
    if (x) ; else r = 100;                      bad |= (r == 100) << 17;
    if (x) { } else { }

    /* blocks with their own declarations */
    r = 0;
    if (x == 5) {
        int in_then = 2;

        r = in_then * 3;
    } else {
        int in_else = 9;

        r = in_else;
    }
    bad |= (r != 6) << 18;

    r = 0;  if (x > 70000) r = 1; else if (x > -70000) r = 2;   bad |= (r != 2) << 19;      /* big constants */
    r = 0;  if (x == 5) r = r + 1;  if (x == 5) r = r + 10;  if (x != 5) r = r + 100;
    bad |= (r != 11) << 20;                                                     /* one if after another */
    r = 0;  if (x == 5) if (x == 5) if (x == 5) if (x == 5) r = 4;
    bad |= (r != 4) << 21;                                                      /* deep nesting */
    r = 0;  if (!(x == 5)) r = 1;               bad |= (r != 0) << 22;
    r = 0;  if (!x) r = 1; else r = 2;          bad |= (r != 2) << 23;

    return bad;
}

int t_while(void) {
    int bad = 0;
    int i;
    int j;
    int n;
    int sum;

    i = 0;  while (i < 10) i++;                         bad |= (i != 10) << 0;          /* one statement as the body */
    i = 0;  sum = 0;  while (i < 100) { i++; sum += i; }    bad |= (sum != 5050) << 1;
    i = 5;  while (i < 5) i = 100;                      bad |= (i != 5) << 2;           /* false at the start: never runs */
    while (0) bad |= 1 << 3;
    n = 10;  sum = 0;  while (n--) sum++;               bad |= (sum * 100 + n != 999) << 4;        /* sum = 10, n = -1 */
    n = 3;  sum = 0;  while (n) { sum += n; n--; }      bad |= (sum != 6) << 5;

    i = 0;  sum = 0;
    while (i < 5) {
        j = 0;
        while (j < i) {                                 /* nested */
            sum += 1;
            j++;
        }
        i++;
    }
    bad |= (sum != 10) << 6;                            /* 0 + 1 + 2 + 3 + 4 */

    i = 0;  sum = 0;
    while (i < 10) {
        if (i % 2 == 0) sum += i; else sum -= 1;        /* if/else inside */
        i++;
    }
    bad |= (sum != 15) << 7;                            /* 0 + 2 + 4 + 6 + 8 - 5 */

    i = 1;  while (i < 1000) i *= 2;                    bad |= (i != 1024) << 8;
    i = 0;  while ((i += 3) < 20) ;                     bad |= (i != 21) << 9;          /* an empty body */

    i = 0;  sum = 0;
    while (i < 3) {
        int k = i * 10;                                 /* declared inside the body */

        sum += k;
        i++;
    }
    bad |= (sum != 30) << 10;

    i = 0;  sum = 0;  while (i < 100000) { sum += i % 7; i++; }
    bad |= (sum != 299995) << 11;                       /* a long loop */
    i = 0;  while (i != 70000) i++;                     bad |= (i != 70000) << 12;      /* a big constant every turn */

    return bad;
}

int t_for(void) {
    int bad = 0;
    int i;
    int j;
    int sum;

    sum = 0;  for (i = 0; i < 10; i++) sum += i;        bad |= (sum != 45) << 0;
    sum = 0;  for (i = 10; i > 0; i--) sum += i;        bad |= (sum != 55) << 1;        /* counting down */
    sum = 0;  for (i = 0; i < 100; i += 7) sum++;       bad |= (sum != 15) << 2;        /* 0, 7, ... 98 */
    for (i = 0; i < 10; i++) ;                          bad |= (i != 10) << 3;          /* an empty body */
    sum = 0;  for (i = 5; i < 5; i++) sum = 100;        bad |= (sum != 0) << 4;         /* false at the start */
    bad |= (i != 5) << 5;                                                               /* but init still ran */
    i = 3;  sum = 0;  for (; i < 6; i++) sum += i;      bad |= (sum != 12) << 6;        /* no init */
    sum = 0;  for (i = 0; i < 5;) { sum += i; i++; }    bad |= (sum != 10) << 7;        /* no step */
    i = 0;  for (; i < 4;) i++;                         bad |= (i != 4) << 8;           /* only a condition */

    sum = 0;
    for (i = 1; i <= 3; i++)
        for (j = 1; j <= 3; j++)
            sum += i * j;                               /* nested: (1 + 2 + 3) * (1 + 2 + 3) */
    bad |= (sum != 36) << 9;

    sum = 0;
    for (i = 0; i < 10; i++) {
        if (i < 3) sum += 1;
        else if (i < 6) sum += 10;
        else sum += 100;
    }
    bad |= (sum != 433) << 10;                          /* 3 * 1 + 3 * 10 + 4 * 100 */

    sum = 0;
    for (i = 0; i < 3; i++) {
        int sq = i * i;                                 /* declared inside the body */

        sum += sq;
    }
    bad |= (sum != 5) << 11;

    sum = 0;  for (i = -5; i <= 5; i++) sum += i;       bad |= (sum != 0) << 12;        /* negative bounds */
    sum = 1;  for (i = 0; i < 30; i++) sum = sum * 2;   bad |= (sum != 1073741824) << 13;
    sum = 0;  for (i = 0; i != 70000; i++) sum++;       bad |= (sum != 70000) << 14;
    for (i = 0; i < 3; ++i) ;                           bad |= (i != 3) << 15;          /* a prefix step */
    sum = 0;  for (i = 1; i < 1000; i *= 3) sum += i;   bad |= (sum != 1093) << 16;         /* 1 + 3 + ... + 729 */

    sum = 0;
    for (i = 0; i < 4; i++) {
        j = 0;
        while (j < 4) {                                 /* a while in a for */
            sum += j;
            j++;
        }
    }
    bad |= (sum != 24) << 17;

    sum = 0;  i = 0;
    while (i < 3) {
        for (j = 0; j < 3; j++) sum++;                  /* a for in a while */
        i++;
    }
    bad |= (sum != 9) << 18;

    return bad;
}


/* ==== 3. functions and parameters ============================================ */

/* the driver passes 1, -2, 3, -4, 70000, 6, -7, 8: all of w0 .. w7 */
int t_params8(int a, int b, int c, int d, int e, int f, int g, int h) {
    int bad = 0;

    bad |= (a != 1) << 0;
    bad |= (b != -2) << 1;
    bad |= (c != 3) << 2;
    bad |= (d != -4) << 3;
    bad |= (e != 70000) << 4;
    bad |= (f != 6) << 5;
    bad |= (g != -7) << 6;
    bad |= (h != 8) << 7;
    bad |= (a - b != 3) << 8;                                       /* in the right order */
    bad |= (a + b + c + d + e + f + g + h != 70005) << 9;
    a += 10;                                                        /* a parameter is a local like any other */
    h = h * h;
    bad |= (a != 11) << 10;
    bad |= (h != 64) << 11;

    return bad;
}

/* void, falls off the end: just ret */
void f_void() {
}

/* void with  return;  in a branch */
void f_void_early(int x) {
    if (x > 0) return;
    x = x + 1;
    return;
}

/* no type at all means int (implicit int): returns 7 */
f_implicit() {
    return 7;
}

/* everything after the first return is skipped */
int f_returns_early(void) {
    return 1;
    return 2;
}

/* a block before the return, with its own name */
int f_block(int x) {
    {
        int twice = x * 2;

        x = twice + 1;
    }
    return x;
}


/* ==== 4. small programs: return from inside if, while and for =============== */

int f_sign(int x) {
    if (x < 0) return -1;
    else if (x > 0) return 1;
    return 0;
}

/* both branches return, so the code after the if is never reached */
int f_abs(int x) {
    if (x < 0) {
        return -x;
        x = 99;                         /* after a return: skipped */
    } else {
        return x;
    }
}

int f_max3(int a, int b, int c) {
    if (a > b) {
        if (a > c) return a;
        return c;
    }
    if (b > c) return b;
    return c;
}

int f_clamp(int x, int lo, int hi) {
    if (x < lo) x = lo;
    if (x > hi) x = hi;
    return x;
}

/* which range x is in: a long else if chain with big constants */
int f_classify(int x) {
    if (x < -70000) return 1;
    else if (x < -4096) return 2;
    else if (x < 0) return 3;
    else if (x == 0) return 4;
    else if (x <= 4095) return 5;
    else if (x < 65536) return 6;
    return 7;
}

/* Euclid: while with % */
int f_gcd(int a, int b) {
    int t;

    if (a < 0) a = -a;
    if (b < 0) b = -b;
    while (b != 0) {
        t = a % b;
        a = b;
        b = t;
    }
    return a;
}

int f_fib(int n) {
    int a = 0;
    int b = 1;
    int t;
    int i;

    for (i = 0; i < n; i++) {
        t = a + b;
        a = b;
        b = t;
    }
    return a;
}

int f_fact(int n) {
    int r = 1;
    int i;

    for (i = 2; i <= n; i++) r *= i;
    return r;
}

/* a return inside a for */
int f_is_prime(int n) {
    int d;

    if (n < 2) return 0;
    for (d = 2; d * d <= n; d++) {
        if (n % d == 0) return 0;
    }
    return 1;
}

/* how many steps n takes to reach 1 */
int f_collatz(int n) {
    int steps = 0;

    while (n != 1) {
        if (n % 2 == 0) n = n / 2;
        else n = 3 * n + 1;
        steps++;
    }
    return steps;
}

/* base to the power exp, by squaring */
int f_power(int base, int exp) {
    int r = 1;

    while (exp > 0) {
        if (exp % 2 == 1) r *= base;
        base *= base;
        exp /= 2;
    }
    return r;
}

/* the biggest r with r * r <= n */
int f_isqrt(int n) {
    int r = 0;

    while ((r + 1) * (r + 1) <= n) r++;
    return r;
}

/* how many bits of n are 1 */
int f_popcount(int n) {
    int c = 0;
    int i;

    for (i = 0; i < 32; i++) c += (n >> i) & 1;
    return c;
}

/* digits of a negative n count as negative, because % rounds toward zero */
int f_digit_sum(int n) {
    int s = 0;

    while (n != 0) {
        s += n % 10;
        n /= 10;
    }
    return s;
}

int f_reverse(int n) {
    int r = 0;

    while (n != 0) {
        r = r * 10 + n % 10;
        n /= 10;
    }
    return r;
}

int f_triangle(int n) {
    int s = 0;
    int i;

    for (i = 1; i <= n; i++) s += i;
    return s;
}

/* for (;;) only ends with the return inside */
int f_first_multiple(int start, int k) {
    int i;

    for (i = start; ; i++) {
        if (i % k == 0) return i;
    }
}

/* a return from two loops deep: the first i * 100 + j with i * j == target */
int f_find_pair(int target) {
    int i;
    int j;

    for (i = 1; i <= 20; i++) {
        j = 1;
        while (j <= 20) {
            if (i * j == target) return i * 100 + j;
            j++;
        }
    }
    return -1;
}

/* a while counting down by 3: steps * 1000 + what is left */
int f_countdown(int n) {
    int steps = 0;

    while (n > 0) {
        n -= 3;
        steps++;
    }
    return steps * 1000 + n;
}


/* ==== 5. every operator, on parameters ======================================
 * The driver calls each with many pairs of values (the smallest and biggest
 * int, around 4095, 65535 ...) and compares bomi's answers with clang's.
 */

int op_add(int a, int b) { return a + b; }
int op_sub(int a, int b) { return a - b; }
int op_mul(int a, int b) { return a * b; }
int op_div(int a, int b) { return a / b; }
int op_mod(int a, int b) { return a % b; }
int op_and(int a, int b) { return a & b; }
int op_or(int a, int b)  { return a | b; }
int op_xor(int a, int b) { return a ^ b; }
int op_shl(int a, int b) { return a << b; }
int op_shr(int a, int b) { return a >> b; }

int op_lt(int a, int b) { return a < b; }
int op_gt(int a, int b) { return a > b; }
int op_le(int a, int b) { return a <= b; }
int op_ge(int a, int b) { return a >= b; }
int op_eq(int a, int b) { return a == b; }
int op_ne(int a, int b) { return a != b; }

/* a comparison as an if condition, not as a value */
int op_if_lt(int a, int b) { if (a < b) return 10; return 20; }
int op_if_eq(int a, int b) { if (a == b) return 10; else return 20; }

int op_add_assign(int a, int b) { a += b;  return a; }
int op_sub_assign(int a, int b) { a -= b;  return a; }
int op_mul_assign(int a, int b) { a *= b;  return a; }
int op_div_assign(int a, int b) { a /= b;  return a; }
int op_mod_assign(int a, int b) { a %= b;  return a; }
int op_and_assign(int a, int b) { a &= b;  return a; }
int op_or_assign(int a, int b)  { a |= b;  return a; }
int op_xor_assign(int a, int b) { a ^= b;  return a; }
int op_shl_assign(int a, int b) { a <<= b; return a; }
int op_shr_assign(int a, int b) { a >>= b; return a; }

int op_neg(int a)      { return -a; }
int op_pos(int a)      { return +a; }
int op_bnot(int a)     { return ~a; }
int op_lnot(int a)     { return !a; }
int op_pre_inc(int a)  { return ++a; }
int op_pre_dec(int a)  { return --a; }
int op_post_inc(int a) { return a++; }
int op_post_dec(int a) { return a--; }
