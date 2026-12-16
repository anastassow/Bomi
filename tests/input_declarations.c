/*
 * input_declarations.c: declarations, initializers, blocks and plain statements
 *
 *   test_declarations       CLion: pick it and press Run
 *
 * main checks itself. answer 0: every check is right. answer N: check N is
 * wrong, the line with  return N.
 *
 * Rules bomi has for now: in every block the declarations come first (C89),
 * and every name is declared once per function (there are no scopes yet).
 */

int main(void) {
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
    if (d1 != 3) return 1;
    if (d3 != 10) return 2;
    if (d4 != 7) return 3;
    if (d5 != 8) return 4;
    if (d6 != 9) return 5;
    if (d9 != 2) return 6;
    if (d10 != -5) return 7;
    if (d11 != 1) return 8;
    if (d1 + d2 + d3 + d4 + d5 + d6 + d7 + d8 + d9 + d10 != 44) return 9;
    {
        int inner = d2 + 1;             /* a block sees the names outside it */

        if (inner != 6) return 10;
        d2 = 50;                        /* and can change them */
    }
    if (d2 != 50) return 11;
    {
        {
            int deep = 1;
            {
                deep = deep + 1;        /* three blocks down */
            }
            if (deep != 2) return 12;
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
    if (d1 != 3) return 13;             /* d1 is still 3 */

    return 0;
}
