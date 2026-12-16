/*
 * input_functions.c: functions, parameters, return and void
 *
 *   test_functions          CLion: pick it and press Run
 *
 * main checks itself. answer 0: every check is right. answer N: check N is
 * wrong, the line with  return N.
 *
 * bomi cannot call a function yet, so only main runs. The other functions are
 * still compiled: LLVM checks their IR and clang assembles their ARM64. The
 * comment on each one says what it returns. main has a parameter of its own:
 * argc, which is 1 because run.sh runs the program without arguments.
 */

/* prototypes only say a function exists, so they give no code */
int add(int a, int b);
int forty_two(void);
void nothing();

int add(int a, int b) {                 /* a + b */
    return a + b;
}

int forty_two(void) {                   /* 42 */
    return 42;
}

void nothing() {                        /* a void function that falls off the end: just ret */
}

void early(void) {                      /* return; in a void function */
    int unused = 1;
    return;
}

void early_if(int x) {                  /* return; in a branch */
    if (x > 0) return;
    x = x + 1;
}

implicit() {                            /* no type at all means int (implicit int): 7 */
    return 7;
}

int falls_off(void) {                   /* an int function that falls off the end: bomi returns 0 */
    int x = 5;
    x = x * 2;
}

int empty() {                           /* an empty int function: 0 */
}

int returns_early(void) {               /* everything after the first return is skipped: 1 */
    return 1;
    return 2;
}

int own_locals(void) {                  /* x and y are this function's own, not main's: 13 */
    int x = 3;
    int y = {4};
    {
        int z = x * x;
        y = y + z;
    }
    return y;
}

int eight(int a, int b, int c, int d, int e, int f, int g, int h) {   /* all of w0 .. w7 */
    return a - b + c - d + e - f + g - h;
}

int params_are_locals(int a) {          /* a parameter can be changed like a local: (a + 10) * 2 */
    a += 10;
    a = a * 2;
    return a;
}

int sign(int x) {                       /* -1, 0 or 1 */
    if (x < 0) return -1;
    else if (x > 0) return 1;
    return 0;
}

int gcd(int a, int b) {                 /* Euclid */
    int t;

    while (b != 0) {
        t = a % b;
        a = b;
        b = t;
    }
    return a;
}

int is_prime(int n) {                   /* a return inside a for */
    int d;

    if (n < 2) return 0;
    for (d = 2; d * d <= n; d++) {
        if (n % d == 0) return 0;
    }
    return 1;
}

int main(int argc) {
    int twice = argc * 2;

    if (argc != 1) return 1;            /* run.sh runs it with no arguments */
    if (twice != 2) return 2;
    argc += 41;                         /* a parameter is a local like any other */
    if (argc != 42) return 3;
    {
        int in_block = argc - 2;

        if (in_block != 40) return 4;
    }
    return 0;
}
