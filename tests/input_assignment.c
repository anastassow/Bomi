/*
 * input_assignment.c: = and the 10 compound assignments; an assignment is a value too
 *
 *   test_assignment         CLion: pick it and press Run
 *
 * main checks itself. answer 0: every check is right. answer N: check N is
 * wrong, the line with  return N.
 */

int main(void) {
    int a = 20;
    int b = 3;
    int x;
    int y;
    int z;

    x = 9;                  if (x != 9) return 1;
    x = a + b;              if (x != 23) return 2;
    x = x * 2;              if (x != 46) return 3;                  /* x on both sides */
    x = 5;      x += 3;     if (x != 8) return 4;
    x = 5;      x -= 8;     if (x != -3) return 5;
    x = 5;      x *= -3;    if (x != -15) return 6;
    x = 50;     x /= 3;     if (x != 16) return 7;
    x = 50;     x %= 7;     if (x != 1) return 8;
    x = 5;      x <<= 3;    if (x != 40) return 9;
    x = -64;    x >>= 2;    if (x != -16) return 10;                /* keeps the sign */
    x = 14;     x &= 7;     if (x != 6) return 11;
    x = 8;      x |= 3;     if (x != 11) return 12;
    x = 15;     x ^= 5;     if (x != 10) return 13;
    x = 2;      x += a * b; if (x != 62) return 14;                 /* an expression on the right */
    x = 3;      x *= x;     if (x != 9) return 15;
    (x) = 4;    (x) += 1;   if (x != 5) return 16;                  /* brackets around the target */

    /* an assignment is also a value: the new value */
    y = (x = 5) + 1;            if (x * 10 + y != 56) return 17;    /* x = 5, y = 6 */
    x = y = 7;                  if (x + y != 14) return 18;         /* chained: right to left */
    x = 1;  y = (x += 4) * 2;   if (x * 100 + y != 510) return 19;      /* x = 5, y = 10 */
    y = ++x + 1;                if (x * 10 + y != 67) return 20;    /* x = 6, y = 7 */
    x = y = z = -1;             if (x + y + z != -3) return 21;
    x = 7;                      if ((x = 0) != 0) return 22;
    x = 6;  y = x++ * 2;        if (x * 100 + y != 712) return 23;      /* x = 7, y = 12 */
    x = 6;  y = x-- - 1;        if (x * 100 + y != 505) return 24;      /* x = 5, y = 5 */

    return 0;
}
