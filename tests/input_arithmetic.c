/*
 * input_arithmetic.c: + - * / %: / and % round toward zero, like C
 *
 *   test_arithmetic         CLion: pick it and press Run
 *
 * main checks itself. answer 0: every check is right. answer N: check N is
 * wrong, the line with  return N.
 */

int main(void) {
    int a = 20;
    int b = 3;
    int n = -7;

    if (a + b != 23) return 1;
    if (a - b != 17) return 2;
    if (b - a != -17) return 3;                                     /* a negative result */
    if (a * b != 60) return 4;
    if (n * b != -21) return 5;                                     /* negative times positive */
    if (n * n != 49) return 6;
    if (1000 * 1000 != 1000000) return 7;                           /* over 16 bits */
    if (a / b != 6) return 8;
    if (a % b != 2) return 9;
    if (a / 21 != 0) return 10;
    if (n / 2 != -3) return 11;                                     /* toward zero: -3, not -4 */
    if (n % 2 != -1) return 12;                                     /* % takes the sign of the left side */
    if (7 / -2 != -3) return 13;
    if (7 % -2 != 1) return 14;
    if (n / -2 != 3) return 15;
    if (n % -2 != -1) return 16;
    if (100000 / 7 != 14285) return 17;
    if (100000 % 7 != 5) return 18;
    if (a + n * b - a / b != -7) return 19;                         /* 20 + -21 - 6 */
    if (a - a != 0) return 20;
    if (a * 0 != 0) return 21;
    if (a / 1 != 20) return 22;
    if (a % 1 != 0) return 23;
    if (0 - a != -20) return 24;
    if (46341 * 46340 != 2147441940) return 25;                     /* just fits in an int */
    if (2147483647 / 2 != 1073741823) return 26;
    if (-2147483647 % 10 != -7) return 27;

    return 0;
}
