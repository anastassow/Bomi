/*
 * input_comparators.c: the comparisons < > <= >= == != and !: each one gives 0 or 1
 *
 *   test_comparators        CLion: pick it and press Run
 *
 * main checks itself. answer 0: every check is right. answer N: check N is
 * wrong, the line with  return N.
 *
 * The checks compare with == and != themselves, so the first ones make sure
 * those two work on their own.
 */

int main(void) {
    int a = 3;
    int b = 5;
    int n = -4;
    int big = 70000;

    if ((a < b) != 1) return 1;
    if ((b < a) != 0) return 2;
    if ((a < a) != 0) return 3;
    if ((a > b) != 0) return 4;
    if ((b > a) != 1) return 5;
    if ((a <= a) != 1) return 6;
    if ((b <= a) != 0) return 7;
    if ((a >= a) != 1) return 8;
    if ((a >= b) != 0) return 9;
    if ((a == a) != 1) return 10;
    if ((a == b) != 0) return 11;
    if ((a != b) != 1) return 12;
    if ((a != a) != 0) return 13;
    if ((n < a) != 1) return 14;                                    /* signed: -4 < 3 */
    if ((n > 0) != 0) return 15;
    if ((n < -3) != 1) return 16;
    if ((big > 4095) != 1) return 17;
    if ((big == 70000) != 1) return 18;                             /* too big for cmp #imm */
    if ((big < 65536) != 0) return 19;
    if ((a < 4096) != 1) return 20;
    if ((0 < a) != 1) return 21;                                    /* the constant on the left */
    if ((70000 > big) != 0) return 22;
    if ((a < b) + (b < a) + (a == 3) != 2) return 23;               /* a comparison is a value: 0 or 1 */
    if ((1 < 2 < 3) != 1) return 24;                                /* (1 < 2) < 3  is  1 < 3 */
    if ((3 > 2 > 1) != 0) return 25;                                /* (3 > 2) > 1  is  1 > 1 */
    if (((a < b) == (n < 0)) != 1) return 26;
    if ((-2147483647 - 1 < 2147483647) != 1) return 27;             /* the smallest and the biggest int */
    if ((a < b) * 10 != 10) return 28;
    if (-(a < b) != -1) return 29;
    if (~(a == a) != -2) return 30;
    if (!(a < b) != 0) return 31;
    if (!a != 0) return 32;                                         /* ! is == 0 */
    if (!(a - 3) != 1) return 33;

    return 0;
}
