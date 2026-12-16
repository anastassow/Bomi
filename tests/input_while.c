/*
 * input_while.c: while loops: zero turns, many turns, nested, and small programs
 *
 *   test_while              CLion: pick it and press Run
 *
 * main checks itself. answer 0: every check is right. answer N: check N is
 * wrong, the line with  return N.
 *
 * The end of main is a return from inside a loop, and the last check has no
 * if around it: if every branch went the wrong way, all the checks before
 * it would be skipped too, and the answer would be 0.
 */

int main(void) {
    int i;
    int j;
    int n;
    int r;
    int t;
    int sum;
    int steps;

    i = 0;  while (i < 10) i++;                         if (i != 10) return 1;      /* one statement as the body */
    i = 0;  sum = 0;  while (i < 100) { i++; sum += i; }    if (sum != 5050) return 2;
    i = 5;  while (i < 5) i = 100;                      if (i != 5) return 3;       /* false at the start: never runs */
    while (0) return 4;
    n = 10;  sum = 0;  while (n--) sum++;               if (sum * 100 + n != 999) return 5;     /* sum = 10, n = -1 */
    n = 3;  sum = 0;  while (n) { sum += n; n--; }      if (sum != 6) return 6;

    i = 0;  sum = 0;
    while (i < 5) {
        j = 0;
        while (j < i) {                                 /* nested */
            sum += 1;
            j++;
        }
        i++;
    }
    if (sum != 10) return 7;                            /* 0 + 1 + 2 + 3 + 4 */

    i = 0;  sum = 0;
    while (i < 10) {
        if (i % 2 == 0) sum += i; else sum -= 1;        /* if/else inside */
        i++;
    }
    if (sum != 15) return 8;                            /* 0 + 2 + 4 + 6 + 8 - 5 */

    i = 1;  while (i < 1000) i *= 2;                    if (i != 1024) return 9;
    i = 0;  while ((i += 3) < 20) ;                     if (i != 21) return 10;     /* an empty body */

    i = 0;  sum = 0;
    while (i < 3) {
        int k = i * 10;                                 /* declared inside the body */

        sum += k;
        i++;
    }
    if (sum != 30) return 11;

    i = 0;  sum = 0;  while (i < 100000) { sum += i % 7; i++; }
    if (sum != 299995) return 12;                       /* a long loop */
    i = 0;  while (i != 70000) i++;                     if (i != 70000) return 13;      /* a big constant every turn */

    /* small programs */
    i = 1071;  j = 462;                                 /* Euclid: gcd(1071, 462) = 21 */
    while (j != 0) {
        t = i % j;
        i = j;
        j = t;
    }
    if (i != 21) return 14;

    n = 27;  steps = 0;                                 /* Collatz: 27 takes 111 steps to reach 1 */
    while (n != 1) {
        if (n % 2 == 0) n = n / 2;
        else n = 3 * n + 1;
        steps++;
    }
    if (steps != 111) return 15;

    n = 12345;  r = 0;                                  /* the digits the other way round */
    while (n != 0) {
        r = r * 10 + n % 10;
        n /= 10;
    }
    if (r != 54321) return 16;

    n = -98765;  sum = 0;                               /* % rounds toward zero, so the digits are negative */
    while (n != 0) {
        sum += n % 10;
        n /= 10;
    }
    if (sum != -35) return 17;

    /* the last check, with no if around it, returned from inside a loop */
    r = 0;  if (1) r = 1;
    i = 0;
    while (1) {
        i++;
        if (i == 3) return (r != 1) * 18;               /* 0 when r is right */
    }
    return 19;                                          /* never: only that return ends the loop */
}
