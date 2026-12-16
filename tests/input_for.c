/*
 * input_for.c: for loops: every part can be left out, nested, and small programs
 *
 *   test_for                CLion: pick it and press Run
 *
 * main checks itself. answer 0: every check is right. answer N: check N is
 * wrong, the line with  return N.
 *
 * The end of main is a return from inside for (;;), and the last check has
 * no if around it: if every branch went the wrong way, all the checks before
 * it would be skipped too, and the answer would be 0.
 */

int main(void) {
    int i;
    int j;
    int r;
    int sum;
    int a;
    int b;
    int t;
    int d;
    int primes;

    sum = 0;  for (i = 0; i < 10; i++) sum += i;        if (sum != 45) return 1;
    sum = 0;  for (i = 10; i > 0; i--) sum += i;        if (sum != 55) return 2;        /* counting down */
    sum = 0;  for (i = 0; i < 100; i += 7) sum++;       if (sum != 15) return 3;        /* 0, 7, ... 98 */
    for (i = 0; i < 10; i++) ;                          if (i != 10) return 4;          /* an empty body */
    sum = 0;  for (i = 5; i < 5; i++) sum = 100;        if (sum != 0) return 5;         /* false at the start */
    if (i != 5) return 6;                                                               /* but the init still ran */
    i = 3;  sum = 0;  for (; i < 6; i++) sum += i;      if (sum != 12) return 7;        /* no init */
    sum = 0;  for (i = 0; i < 5;) { sum += i; i++; }    if (sum != 10) return 8;        /* no step */
    i = 0;  for (; i < 4;) i++;                         if (i != 4) return 9;           /* only a condition */

    sum = 0;
    for (i = 1; i <= 3; i++)
        for (j = 1; j <= 3; j++)
            sum += i * j;                               /* nested: (1 + 2 + 3) * (1 + 2 + 3) */
    if (sum != 36) return 10;

    sum = 0;
    for (i = 0; i < 10; i++) {
        if (i < 3) sum += 1;
        else if (i < 6) sum += 10;
        else sum += 100;
    }
    if (sum != 433) return 11;                          /* 3 * 1 + 3 * 10 + 4 * 100 */

    sum = 0;
    for (i = 0; i < 3; i++) {
        int sq = i * i;                                 /* declared inside the body */

        sum += sq;
    }
    if (sum != 5) return 12;

    sum = 0;  for (i = -5; i <= 5; i++) sum += i;       if (sum != 0) return 13;        /* negative bounds */
    sum = 1;  for (i = 0; i < 30; i++) sum = sum * 2;   if (sum != 1073741824) return 14;
    sum = 0;  for (i = 0; i != 70000; i++) sum++;       if (sum != 70000) return 15;
    for (i = 0; i < 3; ++i) ;                           if (i != 3) return 16;          /* a prefix step */
    sum = 0;  for (i = 1; i < 1000; i *= 3) sum += i;   if (sum != 1093) return 17;     /* 1 + 3 + ... + 729 */

    sum = 0;
    for (i = 0; i < 4; i++) {
        j = 0;
        while (j < 4) {                                 /* a while in a for */
            sum += j;
            j++;
        }
    }
    if (sum != 24) return 18;

    sum = 0;  i = 0;
    while (i < 3) {
        for (j = 0; j < 3; j++) sum++;                  /* a for in a while */
        i++;
    }
    if (sum != 9) return 19;

    /* small programs */
    a = 0;  b = 1;                                      /* Fibonacci: fib(20) = 6765 */
    for (i = 0; i < 20; i++) {
        t = a + b;
        a = b;
        b = t;
    }
    if (a != 6765) return 20;

    r = 1;  for (i = 2; i <= 10; i++) r *= i;           /* 10! */
    if (r != 3628800) return 21;

    primes = 0;                                         /* the primes under 100: 25 */
    for (i = 2; i < 100; i++) {
        r = 1;
        for (d = 2; d * d <= i; d++) {
            if (i % d == 0) r = 0;
        }
        primes += r;
    }
    if (primes != 25) return 22;

    sum = 0;                                            /* how many bits of -1 are 1: all 32 */
    for (i = 0; i < 32; i++) sum += (-1 >> i) & 1;
    if (sum != 32) return 23;

    /* the last check, with no if around it, returned from inside for (;;) */
    r = 0;  if (1) r = 1;
    for (i = 0; ; i++) {
        if (i == 3) return (r != 1) * 24;               /* 0 when r is right */
    }
    return 25;                                          /* never: only that return ends the loop */
}
