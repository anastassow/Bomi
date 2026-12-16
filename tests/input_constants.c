/*
 * input_constants.c: integer constants: decimal, hex, suffixes, big and negative ones
 *
 *   test_constants          CLion: pick it and press Run
 *
 * main checks itself. answer 0: every check is right. answer N: check N is
 * wrong, the line with  return N.
 *
 * Not here yet, they are known bugs: 010 (octal) is read as 10, 'a' gives a
 * wrong value, and -2147483648 does not fit (write -2147483647 - 1).
 */

int main(void) {
    int x;

    x = 42;                 if (x != 42) return 1;
    x = 0;                  if (x != 0) return 2;
    x = 0x1F;               if (x != 31) return 3;                  /* hex */
    x = 0XfF;               if (x != 255) return 4;                 /* big X, small letters */
    x = 0xABCDEF;           if (x != 11259375) return 5;
    x = 7u;                 if (x != 7) return 6;                   /* suffixes are read and dropped */
    x = 7UL + 5lu;          if (x != 12) return 7;
    x = 9L;                 if (x != 9) return 8;
    x = 4095;               if (x != 4095) return 9;                /* the biggest cmp #imm */
    x = 4096;               if (x != 4096) return 10;               /* one more: cmp needs a register */
    x = 65535;              if (x != 65535) return 11;              /* the biggest one mov makes */
    x = 65536;              if (x != 65536) return 12;              /* over 16 bits: movz + movk */
    x = 70000;              if (x != 70000) return 13;
    x = 2147483647;         if (x != 0x7FFFFFFF) return 14;         /* the biggest int */
    x = -2147483647 - 1;    if (x + 2147483647 != -1) return 15;    /* the smallest int */
    x = -5;                 if (x != -5) return 16;                 /* a negative number */
    x = -65536;             if (x != -65536) return 17;
    x = -70000;             if (x + 70000 != 0) return 18;
    if (42 != 42) return 19;                                        /* constants on both sides */
    if (0x10 != 16) return 20;
    if (70000 != 70000) return 21;

    return 0;
}
