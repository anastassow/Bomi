//
// Created by Dimitar Anastassov on 16.12.26.
//
// input_all_driver.c: the main for tests/input_all.c. It calls every function
// there and prints what each one returned, one line per call:
//
//   check <test> - <bad>             a self-check (t_...): 0 = every check right
//   value <name> <args> <answer>     a function called with these arguments
//
// bomi_test_all builds it twice, always with clang:
//   driver + bomi's  input_all.s   ->  test_all/input_all_bomi
//   driver + clang's input_all.c   ->  test_all/input_all_clang
// then runs both and compares them line by line. Both print the same calls in
// the same order, so the only difference can be the answers.
//
// When you add a function to input_all.c, declare it here and call it in main.
//

#include <limits.h>
#include <stdio.h>

/* ---- the functions of input_all.c ------------------------------------------ */

int t_constants(void);
int t_unary(void);
int t_arith(void);
int t_bitwise(void);
int t_compare(void);
int t_precedence(void);
int t_assign(void);
int t_decls(void);
int t_if(void);
int t_while(void);
int t_for(void);
int t_params8(int a, int b, int c, int d, int e, int f, int g, int h);

void f_void(void);
void f_void_early(int x);
int  f_implicit(void);
int  f_returns_early(void);
int  f_block(int x);

int f_sign(int x);
int f_abs(int x);
int f_max3(int a, int b, int c);
int f_clamp(int x, int lo, int hi);
int f_classify(int x);
int f_gcd(int a, int b);
int f_fib(int n);
int f_fact(int n);
int f_is_prime(int n);
int f_collatz(int n);
int f_power(int base, int exp);
int f_isqrt(int n);
int f_popcount(int n);
int f_digit_sum(int n);
int f_reverse(int n);
int f_triangle(int n);
int f_first_multiple(int start, int k);
int f_find_pair(int target);
int f_countdown(int n);

typedef int (*Op1)(int);
typedef int (*Op2)(int, int);

int op_add(int, int);  int op_sub(int, int);  int op_mul(int, int);
int op_div(int, int);  int op_mod(int, int);  int op_and(int, int);
int op_or(int, int);   int op_xor(int, int);  int op_shl(int, int);
int op_shr(int, int);
int op_lt(int, int);   int op_gt(int, int);   int op_le(int, int);
int op_ge(int, int);   int op_eq(int, int);   int op_ne(int, int);
int op_if_lt(int, int);  int op_if_eq(int, int);
int op_add_assign(int, int);  int op_sub_assign(int, int);  int op_mul_assign(int, int);
int op_div_assign(int, int);  int op_mod_assign(int, int);  int op_and_assign(int, int);
int op_or_assign(int, int);   int op_xor_assign(int, int);  int op_shl_assign(int, int);
int op_shr_assign(int, int);
int op_neg(int);  int op_pos(int);  int op_bnot(int);  int op_lnot(int);
int op_pre_inc(int);  int op_pre_dec(int);  int op_post_inc(int);  int op_post_dec(int);


/* ---- the values every operator is tried with -------------------------------
 * the edges of int, and the edges of what ARM64 can hold in one instruction:
 * cmp #imm takes 0 .. 4095, one mov 16 bits, more needs movz + movk */
static const int V[] = {
    INT_MIN, INT_MIN + 1, -70000, -65537, -65536, -4097, -4096, -4095,
    -100, -7, -3, -2, -1, 0, 1, 2, 3, 7, 31, 32, 100,
    4095, 4096, 65535, 65536, 70000, INT_MAX - 1, INT_MAX,
};
#define NV ((int) (sizeof V / sizeof V[0]))

/* ---- printing ----------------------------------------------------------------- */

static void check(const char* name, int bad) {
    printf("check %s - %d\n", name, bad);
}

static void value1(const char* name, int a, int answer) {
    printf("value %s %d %d\n", name, a, answer);
}

static void value2(const char* name, int a, int b, int answer) {
    printf("value %s %d,%d %d\n", name, a, b, answer);
}

static void value3(const char* name, int a, int b, int c, int answer) {
    printf("value %s %d,%d,%d %d\n", name, a, b, c, answer);
}

/* f(a) for every a in V */
static void all1(const char* name, Op1 f) {
    for (int i = 0; i < NV; i++) value1(name, V[i], f(V[i]));
}

/* f(a, b) for every pair from V */
static void all2(const char* name, Op2 f) {
    for (int i = 0; i < NV; i++)
        for (int j = 0; j < NV; j++) value2(name, V[i], V[j], f(V[i], V[j]));
}

/* the same for / and %, without what C leaves undefined: b = 0, INT_MIN / -1 */
static void all2_div(const char* name, Op2 f) {
    for (int i = 0; i < NV; i++)
        for (int j = 0; j < NV; j++) {
            int a = V[i], b = V[j];
            if (b == 0 || (a == INT_MIN && b == -1)) continue;
            value2(name, a, b, f(a, b));
        }
}

/* the same for << and >>: every a from V, every b from 0 to 31 */
static void all2_shift(const char* name, Op2 f) {
    for (int i = 0; i < NV; i++)
        for (int b = 0; b < 32; b++) value2(name, V[i], b, f(V[i], b));
}


int main(void) {
    /* a line at a time: if bomi's code crashes, every line before it is kept */
    setvbuf(stdout, NULL, _IOLBF, 0);

    /* ---- 1-3. the self-checks -------------------------------------------------- */
    check("t_constants",  t_constants());
    check("t_unary",      t_unary());
    check("t_arith",      t_arith());
    check("t_bitwise",    t_bitwise());
    check("t_compare",    t_compare());
    check("t_precedence", t_precedence());
    check("t_assign",     t_assign());
    check("t_decls",      t_decls());
    check("t_if",         t_if());
    check("t_while",      t_while());
    check("t_for",        t_for());
    check("t_params8",    t_params8(1, -2, 3, -4, 70000, 6, -7, 8));

    /* ---- 3. functions --------------------------------------------------------------- */
    f_void();                   value1("f_void", 0, 0);        /* it came back */
    f_void_early(1);            value1("f_void_early", 1, 0);
    f_void_early(-1);           value1("f_void_early", -1, 0);
    value1("f_implicit",      0, f_implicit());
    value1("f_returns_early", 0, f_returns_early());
    for (int x = -3; x <= 3; x++) value1("f_block", x, f_block(x));

    /* ---- 4. small programs ---------------------------------------------------------- */
    all1("f_sign", f_sign);
    all1("f_abs", f_abs);
    all1("f_classify", f_classify);
    for (int x = -10; x <= 10; x++) value1("f_classify", x, f_classify(x));

    for (int a = -2; a <= 2; a++)
        for (int b = -2; b <= 2; b++)
            for (int c = -2; c <= 2; c++) value3("f_max3", a, b, c, f_max3(a, b, c));

    for (int x = -5; x <= 15; x++) value3("f_clamp", x, 0, 10, f_clamp(x, 0, 10));

    for (int a = -30; a <= 60; a += 7)
        for (int b = -24; b <= 48; b += 6) value2("f_gcd", a, b, f_gcd(a, b));
    value2("f_gcd", 1071, 462, f_gcd(1071, 462));
    value2("f_gcd", INT_MAX, 65536, f_gcd(INT_MAX, 65536));

    for (int n = 0; n <= 46; n++) value1("f_fib", n, f_fib(n));
    for (int n = 0; n <= 12; n++) value1("f_fact", n, f_fact(n));
    for (int n = -2; n <= 200; n++) value1("f_is_prime", n, f_is_prime(n));
    value1("f_is_prime", 65521, f_is_prime(65521));          /* the biggest prime under 65536 */
    value1("f_is_prime", 70001, f_is_prime(70001));
    for (int n = 1; n <= 300; n++) value1("f_collatz", n, f_collatz(n));

    for (int b = -3; b <= 5; b++)
        for (int e = 0; e <= 10; e++) value2("f_power", b, e, f_power(b, e));
    value2("f_power", 2, 30, f_power(2, 30));

    for (int n = 0; n <= 200; n++) value1("f_isqrt", n, f_isqrt(n));
    value1("f_isqrt", 1000000, f_isqrt(1000000));
    value1("f_isqrt", 999999, f_isqrt(999999));

    all1("f_popcount", f_popcount);
    all1("f_digit_sum", f_digit_sum);
    all1("f_reverse", f_reverse);
    for (int n = -1; n <= 100; n++) value1("f_triangle", n, f_triangle(n));

    for (int s = -10; s <= 30; s += 4)
        for (int k = 1; k <= 9; k++) value2("f_first_multiple", s, k, f_first_multiple(s, k));

    for (int t = 0; t <= 401; t++) value1("f_find_pair", t, f_find_pair(t));
    for (int n = -3; n <= 20; n++) value1("f_countdown", n, f_countdown(n));

    /* ---- 5. every operator --------------------------------------------------------- */
    all2("a+b", op_add);
    all2("a-b", op_sub);
    all2("a*b", op_mul);
    all2_div("a/b", op_div);
    all2_div("a%b", op_mod);
    all2("a&b", op_and);
    all2("a|b", op_or);
    all2("a^b", op_xor);
    all2_shift("a<<b", op_shl);
    all2_shift("a>>b", op_shr);

    all2("a<b", op_lt);
    all2("a>b", op_gt);
    all2("a<=b", op_le);
    all2("a>=b", op_ge);
    all2("a==b", op_eq);
    all2("a!=b", op_ne);
    all2("if(a<b)", op_if_lt);
    all2("if(a==b)", op_if_eq);

    all2("a+=b", op_add_assign);
    all2("a-=b", op_sub_assign);
    all2("a*=b", op_mul_assign);
    all2_div("a/=b", op_div_assign);
    all2_div("a%=b", op_mod_assign);
    all2("a&=b", op_and_assign);
    all2("a|=b", op_or_assign);
    all2("a^=b", op_xor_assign);
    all2_shift("a<<=b", op_shl_assign);
    all2_shift("a>>=b", op_shr_assign);

    all1("-a", op_neg);
    all1("+a", op_pos);
    all1("~a", op_bnot);
    all1("!a", op_lnot);
    all1("++a", op_pre_inc);
    all1("--a", op_pre_dec);
    all1("a++", op_post_inc);
    all1("a--", op_post_dec);

    return 0;
}
