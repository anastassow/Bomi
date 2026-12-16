/*
 * input_bitwise.c: & | ^ << >>: >> keeps the sign
 *
 *   test_bitwise            CLion: pick it and press Run
 *
 * main checks itself. answer 0: every check is right. answer N: check N is
 * wrong, the line with  return N.
 */

int main(void) {
    int a = 20;
    int b = 3;
    int n = -7;

    if ((12 & 10) != 8) return 1;                                   /* 1100 & 1010 = 1000 */
    if ((12 | 10) != 14) return 2;                                  /* 1110 */
    if ((12 ^ 10) != 6) return 3;                                   /* 0110 */
    if ((n & 0xFF) != 249) return 4;                                /* -7 ends in 11111001 */
    if ((n | 0) != -7) return 5;
    if ((n ^ -1) != 6) return 6;                                    /* ^ with all ones is ~ */
    if ((a & 0) != 0) return 7;
    if ((a | -1) != -1) return 8;
    if ((a ^ a) != 0) return 9;
    if ((3 << 4) != 48) return 10;
    if ((a << b) != 160) return 11;                                 /* shift by a variable: 20 << 3 */
    if ((1 << 30) != 1073741824) return 12;
    if ((1 << 0) != 1) return 13;
    if ((48 >> 2) != 12) return 14;
    if ((0x7FFFFFFF >> 30) != 1) return 15;
    if ((n >> 1) != -4) return 16;                                  /* -7 >> 1 keeps the sign */
    if ((n >> 31) != -1) return 17;
    if ((a >> b) != 2) return 18;
    if ((0xF0F0 & 0x0FF0) != 0x00F0) return 19;
    if ((0xF0F0 | 0x0F0F) != 0xFFFF) return 20;
    if ((0xF0F0 ^ 0xFFFF) != 0x0F0F) return 21;
    if ((0x12345678 >> 16) != 0x1234) return 22;
    if ((0x1234 << 16) != 0x12340000) return 23;

    return 0;
}
