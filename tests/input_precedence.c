/*
 * input_precedence.c: which operator goes first, and brackets
 *
 *   test_precedence         CLion: pick it and press Run
 *
 * main checks itself. answer 0: every check is right. answer N: check N is
 * wrong, the line with  return N.
 */

int main(void) {
    int a = 20;

    if (1 + 2 * 3 != 7) return 1;                                   /* * before + */
    if ((1 + 2) * 3 != 9) return 2;                                 /* brackets first */
    if (20 - 3 - 2 != 15) return 3;                                 /* left to right: (20 - 3) - 2 */
    if (20 / 3 / 2 != 3) return 4;                                  /* (20 / 3) / 2 */
    if (100 / 10 * 2 != 20) return 5;                               /* (100 / 10) * 2, not 100 / 20 */
    if (17 % 5 * 3 != 6) return 6;                                  /* (17 % 5) * 3 */
    if (1 + 2 * 3 - 8 / 4 % 3 != 5) return 7;                       /* 1 + 6 - (2 % 3) */
    if (1 + 1 << 2 != 8) return 8;                                  /* + before <<: (1 + 1) << 2 */
    if (64 >> 2 >> 1 != 8) return 9;                                /* (64 >> 2) >> 1 */
    if ((6 & 1 << 2) != 4) return 10;                               /* << before &: 6 & (1 << 2) */
    if ((1 | 6 ^ 3 & 5) != 7) return 11;                            /* & then ^ then |: 1 | (6 ^ 1) */
    if (-2 * -3 != 6) return 12;                                    /* unary before binary */
    if (-a % 7 != -6) return 13;                                    /* (-20) % 7 */
    if ((~0 & 15) != 15) return 14;
    if ((((1))) != 1) return 15;
    if ((1 + 2 < 4) != 1) return 16;                                /* + before <: (1 + 2) < 4 */
    if ((2 < 3 == 1) != 1) return 17;                               /* < before ==: (2 < 3) == 1 */
    if ((1 == 1 != 0) != 1) return 18;                              /* == and != left to right */
    if ((5 & 1 == 1) != 1) return 19;                               /* == before &: 5 & (1 == 1) */
    if ((4 | 1 != 1) != 4) return 20;                               /* != before |: 4 | (1 != 1) */
    if ((3 ^ 1 == 1) != 2) return 21;                               /* == before ^: 3 ^ (1 == 1) */
    if ((1 << 2 < 5) != 1) return 22;                               /* << before <: (1 << 2) < 5 */
    if ((!a == 0) != 1) return 23;                                  /* ! before ==: (!a) == 0 */
    if ((-a < 0) != 1) return 24;
    if ((a - 20 == 0) != 1) return 25;                              /* - before == */
    if (~1 + 1 != -1) return 26;                                    /* ~ before +: (~1) + 1 */

    return 0;
}
