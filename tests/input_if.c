/*
 * input_if.c: if, if-else, else if, nested and empty branches
 *
 *   test_if                 CLion: pick it and press Run
 *
 * main checks itself. answer 0: every check is right. answer N: check N is
 * wrong, the line with  return N.
 *
 * The last check has no if around it: if every branch went the wrong way,
 * all the checks before it would be skipped too, and the answer would be 0.
 */

int main(void) {
    int x = 5;
    int r;
    int count = 0;

    r = 0;  if (x == 5) r = 1;                  if (r != 1) return 1;       /* no else, taken */
    r = 0;  if (x == 6) r = 1;                  if (r != 0) return 2;       /* no else, not taken */
    if (x < 10) r = 2; else r = 3;              if (r != 2) return 3;       /* then */
    if (x > 10) r = 2; else r = 3;              if (r != 3) return 4;       /* else */

    /* else if: a chain */
    if (x < 0) r = 1; else if (x < 5) r = 2; else if (x < 10) r = 3; else r = 4;
    if (r != 3) return 5;
    if (x < 0) r = 1; else if (x < 5) r = 2; else r = 4;
    if (r != 4) return 6;

    r = 0;  if (x > 0) { if (x > 3) { r = 7; } }        if (r != 7) return 7;       /* nested */
    r = 0;  if (x > 0) if (x > 9) r = 1; else r = 2;    if (r != 2) return 8;       /* the else belongs to the inner if */
    r = 0;  if (x > 9) if (x > 0) r = 1; else r = 2;    if (r != 0) return 9;       /* so here neither runs */

    /* what counts as true */
    r = 0;  if (x) r = 1;                       if (r != 1) return 10;      /* any non-zero value */
    r = 0;  if (-1) r = 1;                      if (r != 1) return 11;
    r = 0;  if (0) r = 1;                       if (r != 0) return 12;      /* constant conditions */
    r = 0;  if (1) r = 1;                       if (r != 1) return 13;
    r = 0;  if (x - 5) r = 1;                   if (r != 0) return 14;      /* 0 is false */

    /* the condition runs exactly once, side effects and all */
    r = 0;  if (r = 3) count = 1;               if (r + count != 4) return 15;
    r = 1;  if (r = 0) count = 10;              if (count != 1) return 16;
    r = 0;  if (r++) count = 20;                if (r * 10 + count != 11) return 17;

    /* empty branches */
    if (x) ;
    if (x) ; else r = 100;                      if (r == 100) return 18;
    if (x) { } else { }

    /* blocks with their own declarations */
    r = 0;
    if (x == 5) {
        int in_then = 2;

        r = in_then * 3;
    } else {
        int in_else = 9;

        r = in_else;
    }
    if (r != 6) return 19;

    r = 0;  if (x > 70000) r = 1; else if (x > -70000) r = 2;  if (r != 2) return 20;    /* big constants */
    r = 0;  if (x == 5) r = r + 1;  if (x == 5) r = r + 10;  if (x != 5) r = r + 100;
    if (r != 11) return 21;                                                 /* one if after another */
    r = 0;  if (x == 5) if (x == 5) if (x == 5) if (x == 5) r = 4;
    if (r != 4) return 22;                                                  /* deep nesting */
    r = 0;  if (!(x == 5)) r = 1;               if (r != 0) return 23;
    r = 0;  if (!x) r = 1; else r = 2;          if (r != 2) return 24;

    /* the last check, with no if around it */
    r = 0;  if (1) r = 1;
    return (r != 1) * 25;                       /* 0 when r is right */
}
