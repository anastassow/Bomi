/*
 * input_logical.c: && and ||: in conditions and as values, short-circuit,
 * chains, precedence, inside loops, and under ! - ~
 *
 *   test_logical            CLion: pick it and press Run
 *
 * main checks itself. answer 0: every check is right. answer N: check N is
 * wrong, the line with  return N.
 *
 * The last check has no if around it, and it is a value of &&: if every
 * branch went the wrong way, all the checks before it would be skipped too,
 * and the answer would be 0.
 */

int main(void) {
    int t = 1;
    int f = 0;
    int x = 5;
    int y = -3;
    int r;
    int i;
    int j;
    int n;
    int count;

    /* && in an if: all four cases */
    r = 0;  if (t && t) r = 1;                  if (r != 1) return 1;
    r = 0;  if (t && f) r = 1;                  if (r != 0) return 2;
    r = 0;  if (f && t) r = 1;                  if (r != 0) return 3;
    r = 0;  if (f && f) r = 1;                  if (r != 0) return 4;

    /* || in an if: all four cases */
    r = 0;  if (t || t) r = 1;                  if (r != 1) return 5;
    r = 0;  if (t || f) r = 1;                  if (r != 1) return 6;
    r = 0;  if (f || t) r = 1;                  if (r != 1) return 7;
    r = 0;  if (f || f) r = 1;                  if (r != 0) return 8;

    /* a false && goes to the else, not past it */
    if (x == 5 && y == 0) r = 2; else r = 3;    if (r != 3) return 9;
    if (x == 0 || y == 0) r = 2; else r = 3;    if (r != 3) return 10;
    if (x == 0 || y == -3) r = 2; else r = 3;   if (r != 2) return 11;
    if (x < 0) r = 1; else if (x > 9 || y < 0) r = 2; else r = 3;
    if (r != 2) return 12;                      /* else if with || */

    /* as a value: always 1 or 0, never the operand itself */
    r = 3 && 5;                                 if (r != 1) return 13;
    r = x && y;                                 if (r != 1) return 14;     /* -3 is true too */
    r = x && 0;                                 if (r != 0) return 15;
    r = 0 || y;                                 if (r != 1) return 16;
    r = f || f;                                 if (r != 0) return 17;
    r = (t && t) + (t || f) * 2 + (f && t) * 4 + (f || f) * 8;
    if (r != 3) return 18;                      /* in arithmetic */

    /* short-circuit: the right side runs only when the left does not decide */
    n = 0;  if (f && (n = 5)) r = 1;            if (n != 0) return 19;     /* 0 && ...: skipped */
    n = 0;  if (t || (n = 7)) r = 1;            if (n != 0) return 20;     /* 1 || ...: skipped */
    n = 0;  if (t && (n = 3)) r = 1;            if (n != 3) return 21;     /* needed: runs */
    n = 0;  if (f || (n = 4)) r = 1;            if (n != 4) return 22;
    n = 0;  r = f && n++;                       if (n != 0) return 23;     /* as a value too */
    n = 0;  r = t || n++;                       if (n != 0) return 24;
    n = 0;  r = (n++ == 0) && (n++ == 1);       if (r * 10 + n != 12) return 25;   /* left before right */
    n = 0;  r = (n++ == 5) && (n++ == 1);       if (r * 10 + n != 1) return 26;
    n = 0;  r = f && (t || n++);                if (n != 0) return 27;     /* skips a whole || */

    /* chains, and && binds tighter than || */
    r = t && t && t;                            if (r != 1) return 28;
    r = t && t && f;                            if (r != 0) return 29;
    r = f || f || t;                            if (r != 1) return 30;
    r = t || f && f;                            if (r != 1) return 31;     /* t || (f && f) */
    r = (t || f) && f;                          if (r != 0) return 32;
    r = f && t || t;                            if (r != 1) return 33;     /* (f && t) || t */
    r = f && (t || t);                          if (r != 0) return 34;
    r = t && (f || (t && t));                   if (r != 1) return 35;     /* nested */
    r = (t && f) || (f && t) || (t && t);       if (r != 1) return 36;

    /* with comparisons, and under ! - ~ */
    r = x > 0 && y < 0;                         if (r != 1) return 37;
    r = x == 5 && y == 3;                       if (r != 0) return 38;
    r = !(x && y);                              if (r != 0) return 39;
    r = !(f || f);                              if (r != 1) return 40;
    r = -(t && t);                              if (r != -1) return 41;
    r = ~(t || f);                              if (r != -2) return 42;
    r = !!(x && y) + !x;                        if (r != 1) return 43;
    r = 0;  if (!(x == 5 && y == -3)) r = 1;    if (r != 0) return 44;

    /* De Morgan, for every a and b */
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            if (!(i && j) != (!i || !j)) return 45;
            if (!(i || j) != (!i && !j)) return 46;
        }
    }

    /* in loop conditions */
    i = 0;  n = 0;  while (i < 100 && n < 20) { n += i; i++; }
    if (i * 100 + n != 721) return 47;          /* stops on n: i = 7, n = 21 */
    count = 0;  for (i = 0; i < 5 || i == 8; i++) count++;
    if (count != 5) return 48;                  /* i == 8 is never reached */
    n = 5;  count = 0;  while (n != 0 && 100 / n > 10) { count++; n--; }
    if (count * 10 + n != 50) return 49;        /* n != 0 stops it before 100 / 0 */

    /* small programs */
    count = 0;                                  /* 1..100 divisible by 3 or 5, not by both: 41 */
    for (i = 1; i <= 100; i++) {
        if ((i % 3 == 0 || i % 5 == 0) && !(i % 3 == 0 && i % 5 == 0)) count++;
    }
    if (count != 41) return 50;

    count = 0;                                  /* leap years from 1900 to 2100: 49 */
    for (i = 1900; i <= 2100; i++) {
        count += (i % 4 == 0 && i % 100 != 0) || i % 400 == 0;
    }
    if (count != 49) return 51;

    /* the last check, with no if around it, and a value of && */
    r = 0;  if (t && x == 5) r = 1;
    return ((r == 1 && y == -3) != 1) * 52;     /* 0 when both are right */
}
