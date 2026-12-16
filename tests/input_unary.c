/*
 * input_unary.c: the unary operators - + ~ ! and ++ -- (before and after)
 *
 *   test_unary              CLion: pick it and press Run
 *
 * main checks itself. answer 0: every check is right. answer N: check N is
 * wrong, the line with  return N.
 *
 * Not here yet: & and * (they need pointers).
 */

int main(void) {
    int x = 5;
    int y;

    if (-x != -5) return 1;
    if (+x != 5) return 2;
    if (~x != -6) return 3;                                         /* ~5 = -6 */
    if (!x != 0) return 4;
    if (!0 != 1) return 5;
    if (!!x != 1) return 6;
    if (!-1 != 0) return 7;                                         /* any non-zero value is true */
    if (- -x != 5) return 8;
    if (~~x != 5) return 9;
    if (-~x != 6) return 10;
    if (~-x != 4) return 11;                                        /* ~(-5) = 4 */
    if (++x != 6) return 12;                                        /* ++x gives the new value */
    if (x != 6) return 13;
    if (x++ != 6) return 14;                                        /* x++ gives the old value */
    if (x != 7) return 15;
    if (--x != 6) return 16;
    if (x-- != 6) return 17;
    if (x != 5) return 18;
    y = 0;  ++y;  y++;  ++y;  y--;                                  /* as statements */
    if (y != 2) return 19;
    y = 2147483647;
    if (-y != -2147483647) return 20;
    if (~0 != -1) return 21;
    if (-0 != 0) return 22;
    if (!(x - 5) != 1) return 23;
    y = 10;  y = -y + ~y;                                           /* -10 + -11 */
    if (y != -21) return 24;

    return 0;
}
