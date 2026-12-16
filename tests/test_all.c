//
// Created by Dimitar Anastassov on 16.12.26.
//
// test_all.c: bomi_test_all, the full test of bomi. In CLion pick bomi_test_all
// and press Run (bomi is built first). It goes through everything bomi has:
//
//   1. compile      bomi tests/input_all.c, then is its LLVM IR valid (opt),
//                   is its ARM64 valid (clang -c), and does it link with
//                   tests/input_all_driver.c
//   2. self-checks  every t_... function of input_all.c must return 0
//   3. vs clang     the same calls, compiled by bomi and by clang, must give
//                   the same answers: every operator on edge values, and the
//                   small programs (gcd, fib, primes ...) on many inputs
//   4. errors       programs bomi must refuse, each with its own message
//   5. not yet      features bomi does not have: it must say so, not crash.
//                   When one lands its line fails: move it into input_all.c
//   6. known bugs   not counted as failures: the report says when one is fixed
//
// Every file goes to <build dir>/test_all/. Exit code: 0 if 1-5 all passed.
//
// BOMI_REPO and BOMI_BUILD_DIR are set by CMakeLists.txt.
//

#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#ifndef BOMI_REPO
#error "BOMI_REPO must be defined (path to the bomi repo), see CMakeLists.txt"
#endif
#ifndef BOMI_BUILD_DIR
#error "BOMI_BUILD_DIR must be defined (the CMake build directory), see CMakeLists.txt"
#endif

#define WORK    BOMI_BUILD_DIR "/test_all"
#define BOMI    BOMI_BUILD_DIR "/bomi"
#define INPUT   BOMI_REPO "/tests/input_all.c"
#define DRIVER  BOMI_REPO "/tests/input_all_driver.c"

#define SECONDS 10          /* a program still running after this is stuck in a loop */


/* ==== the programs bomi must refuse ============================================ */

typedef struct {
    const char* what;       /* shown in the report */
    const char* code;       /* the program bomi gets (NULL: made by too_big_frame) */
    const char* expect;     /* part of the message bomi must print */
} Refused;

/* real errors in the program: bomi must stop with this message */
static const Refused ERRORS[] = {
    { "an undeclared variable",          "int main(void) { return y; }",                       "Use of undeclared variable 'y'" },
    { "assigning to an undeclared one",  "int main(void) { z = 3; return 0; }",                "Use of undeclared variable 'z'" },
    { "a name declared twice",           "int main(void) { int x = 1; int x = 2; return x; }", "Redeclaration of 'x'" },
    { "a local named like a parameter",  "int f(int a) { int a = 1; return a; }",              "Redeclaration of 'a'" },
    { "a constant too big for an int",   "int main(void) { return 3000000000; }",              "Integer constant 3000000000 does not fit in an int" },
    { "a void function returns a value", "void f(void) { return 1; }",                         "Void function 'f' cannot return a value" },
    { "an int function returns nothing", "int f(void) { return; }",                            "Function 'f' must return a value" },
    { "two values in braces",            "int main(void) { int x = {1, 2}; return x; }",       "An int initializer needs exactly one item" },
    { "assigning to a constant",         "int main(void) { 5 = 3; return 0; }",                "lvalue required as left operand of assignment" },
    { "assigning to an expression",      "int main(void) { int x; (x + 1) = 3; return 0; }",   "lvalue required as left operand of assignment" },
    { "++ on a constant",                "int main(void) { return ++5; }",                     "Expression is not assignable" },
    { "a parameter without a name",      "int f(int) { return 0; }",                           "Parameter 1 of 'f' needs a name" },
    { "9 parameters",                    "int f(int a, int b, int c, int d, int e, int g, int h, int i, int j) { return j; }",
                                                                                               "at most 8 are supported" },
    { "a missing ;",                     "int main(void) { return 1 }",                        "syntax error" },
    { "a line comment",                  "// no\nint main(void) { return 0; }",                "syntax error" },
    { "a declaration after a statement", "int main(void) { int x = 1; x = 2; int y; return 0; }", "syntax error" },
    { "a frame over 4095 bytes",         NULL,                                                 "at most 4095 are supported" },
};

/* features that are not there yet: bomi must say so */
static const Refused NOT_YET[] = {
    { "&&",                 "int main(void) { int x = 1; return x && 1; }",            "Unsupported operator: 16" },
    { "||",                 "int main(void) { int x = 1; return x || 1; }",            "Unsupported operator: 17" },
    { "the comma operator", "int main(void) { int x; x = (1, 2); return x; }",         "Unsupported operator: 29" },
    { "break",              "int main(void) { while (1) break; return 0; }",           "break not supported yet" },
    { "continue",           "int main(void) { while (1) continue; return 0; }",        "continue not supported yet" },
    { "do-while",           "int main(void) { do { } while (0); return 0; }",          "do-while not supported yet" },
    { "switch",             "int main(void) { switch (1) { } return 0; }",             "switch not supported yet" },
    { "goto and labels",    "int main(void) { goto end; end: return 0; }",             "goto not supported yet" },
    { "function calls",     "int f(void) { return 1; } int main(void) { return f(); }", "function calls not supported yet" },
    { "?:",                 "int main(void) { int x = 1; return x ? 1 : 2; }",         "the ?: operator not supported yet" },
    { "global variables",   "int g; int main(void) { return g; }",                     "Use of undeclared variable 'g'" },
    { "&x",                 "int main(void) { int x; return &x; }",                    "Unsupported unary operator: &x" },
    { "*p",                 "int main(void) { int x; return *x; }",                    "Unsupported unary operator: *x" },
    { "pointers",           "int main(void) { int *p; return 0; }",                    "pointers not supported yet" },
    { "arrays",             "int main(void) { int a[3]; return 0; }",                  "arrays not supported yet" },
    { "sizeof",             "int main(void) { return sizeof(int); }",                  "sizeof not supported yet" },
    { "casts",              "int main(void) { return (int) 1; }",                      "casts not supported yet" },
    { "string literals",    "int main(void) { \"hi\"; return 0; }",                    "string literals not supported yet" },
    { "char",               "int main(void) { char c; return 0; }",                    "char not supported yet" },
    { "long",               "int main(void) { long c; return 0; }",                    "long not supported yet" },
    { "unsigned",           "unsigned x;",                                             "unsigned not supported yet" },
    { "float",              "float f;",                                                "float not supported yet" },
    { "struct",             "struct s { int a; };",                                    "struct and union not supported yet" },
    { "static",             "static int x;",                                           "storage classes" },
    { "const",              "const int x = 1;",                                        "const and volatile not supported yet" },
    { "variadic functions", "int f(int a, ...) { return 0; }",                         "variadic functions (...) not supported yet" },
};


/* ==== known bugs: not counted as failures ========================================= */

typedef enum {
    K_ANSWER,               /* main must return answer */
    K_REFUSED,              /* bomi must stop with an error */
    K_QUIET,                /* what bomi prints must not contain text */
} KnownKind;

typedef struct {
    const char* what;
    const char* code;
    KnownKind   kind;
    int         answer;     /* K_ANSWER */
    const char* text;       /* K_QUIET */
} Known;

static const Known KNOWN[] = {
    { "octal: 010 is 8",                 "int main(void) { return 010; }",   K_ANSWER, 8,  NULL },
    { "a char constant: 'a' is 97",      "int main(void) { return 'a'; }",   K_ANSWER, 97, NULL },
    { "-2147483648 is the smallest int", "int main(void) { int x = -2147483648; return x == -2147483647 - 1; }",
                                                                             K_ANSWER, 1,  NULL },
    { "a name again in an inner block",  "int main(void) { int x = 1; { int x = 2; } return x; }",
                                                                             K_ANSWER, 1,  NULL },
    { "comment text is printed",         "/* hello from a comment */ int main(void) { return 0; }",
                                                                             K_QUIET,  0,  "hello from a comment" },
    { "an unclosed comment is accepted", "int main(void) { return 0; } /* open",
                                                                             K_REFUSED, 0, NULL },
};


/* ==== running programs ============================================================ */

typedef struct {
    int started;            /* 0: it could not be started (not found) */
    int code;               /* its exit code, if it exited */
    int sig;                /* the signal that killed it, 0 if it exited */
    int timed_out;          /* killed after SECONDS */
} Ran;

/* Runs argv in dir, with stdout and stderr going to the file out.
 * seconds > 0: kill it if it runs longer than that. */
static Ran run(const char* const argv[], const char* dir, const char* out, int seconds) {
    Ran r = {0};

    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return r;
    }
    if (pid == 0) {
        if (dir && chdir(dir) != 0) _exit(127);
        int fd = open(out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) {
            dup2(fd, 1);
            dup2(fd, 2);
            close(fd);
        }
        execvp(argv[0], (char* const*) argv);
        _exit(127);
    }

    int status = 0;
    for (int waited = 0; ; waited++) {
        pid_t w = waitpid(pid, &status, seconds > 0 ? WNOHANG : 0);
        if (w == pid) break;
        if (w < 0) {
            perror("waitpid");
            return r;
        }
        if (waited >= seconds * 100) {          /* 100 steps of 10 ms a second */
            kill(pid, SIGKILL);
            waitpid(pid, &status, 0);
            r.started = 1;
            r.timed_out = 1;
            return r;
        }
        usleep(10000);
    }

    r.started = 1;
    if (WIFEXITED(status)) {
        r.code = WEXITSTATUS(status);
        if (r.code == 127) r.started = 0;       /* execvp failed */
    } else if (WIFSIGNALED(status)) {
        r.sig = WTERMSIG(status);
    }
    return r;
}

static int ran_ok(Ran r) {
    return r.started && !r.timed_out && !r.sig && r.code == 0;
}

/* what went wrong, in words: "crashed (signal 11)", "exit code 1" ... */
static const char* how(Ran r) {
    static char buf[64];

    if (!r.started)      snprintf(buf, sizeof buf, "could not be started");
    else if (r.timed_out) snprintf(buf, sizeof buf, "still running after %d s (stuck in a loop?)", SECONDS);
    else if (r.sig)      snprintf(buf, sizeof buf, "crashed (signal %d: %s)", r.sig, strsignal(r.sig));
    else                 snprintf(buf, sizeof buf, "exit code %d", r.code);
    return buf;
}


/* ==== files ======================================================================= */

/* the whole file, ending in '\0'; NULL if it cannot be read */
static char* read_file(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;

    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);

    char* text = malloc(n + 1);
    size_t got = fread(text, 1, n, f);
    text[got] = '\0';
    fclose(f);
    return text;
}

static void write_file(const char* path, const char* text) {
    FILE* f = fopen(path, "w");
    if (!f) {
        perror(path);
        exit(1);
    }
    fputs(text, f);
    fclose(f);
}

static int file_contains(const char* path, const char* text) {
    char* all = read_file(path);
    int found = all && strstr(all, text);
    free(all);
    return found;
}

/* prints the last n non-empty lines of a log, indented */
static void show_tail(const char* path, int n) {
    char* all = read_file(path);
    if (!all) return;

    char* lines[256];
    int count = 0;
    for (char* line = strtok(all, "\n"); line; line = strtok(NULL, "\n")) {
        if (strspn(line, " \t") == strlen(line)) continue;
        lines[count++ % 256] = line;
    }
    int first = count > n ? count - n : 0;
    for (int i = first; i < count; i++) printf("          %s\n", lines[i % 256]);
    free(all);
}

/* "text" -> "text" split at '\n', in place */
static int split_lines(char* text, char*** out) {
    int cap = 1024, n = 0;
    char** lines = malloc(cap * sizeof *lines);

    for (char* p = text; p && *p; ) {
        char* end = strchr(p, '\n');
        if (end) *end = '\0';
        if (n == cap) lines = realloc(lines, (cap *= 2) * sizeof *lines);
        lines[n++] = p;
        p = end ? end + 1 : NULL;
    }
    *out = lines;
    return n;
}


/* ==== the report ================================================================== */

static int failed = 0;      /* failures in 1-5: the exit code */

static void header(const char* title) {
    printf("\n== %s ", title);
    for (int i = (int) strlen(title); i < 66; i++) putchar('=');
    printf("\n");
}

/* OK / FAIL, what, and a detail; a FAIL counts */
static int report(int ok, const char* what, const char* detail) {
    printf("%s  %-34s %s\n", ok ? "ok  " : "FAIL", what, detail ? detail : "");
    if (!ok) failed++;
    return ok;
}


/* ==== 1. compile ================================================================== */

/* which opt to use: $LLVM_BIN/opt, Homebrew's, then the one on PATH */
static const char* find_opt(void) {
    static char path[1024];
    const char* bin = getenv("LLVM_BIN");

    if (bin) {
        snprintf(path, sizeof path, "%s/opt", bin);
        if (access(path, X_OK) == 0) return path;
    }
    if (access("/opt/homebrew/opt/llvm/bin/opt", X_OK) == 0) return "/opt/homebrew/opt/llvm/bin/opt";
    if (access("/usr/local/opt/llvm/bin/opt", X_OK) == 0)    return "/usr/local/opt/llvm/bin/opt";
    return "opt";
}

/* 1 if both programs were built, so they can be run */
static int compile(void) {
    header("1. compile: tests/input_all.c");

    if (access(BOMI, X_OK) != 0) {
        report(0, "bomi", "not found at " BOMI ": build it first");
        return 0;
    }

    /* bomi writes compiled/input_all.{ast,ll,s} in the directory it runs in */
    const char* bomi[] = { BOMI, INPUT, NULL };
    Ran r = run(bomi, WORK, WORK "/input_all.log", SECONDS);
    if (!report(ran_ok(r), "bomi compiles it", ran_ok(r) ? WORK "/compiled/input_all.s" : how(r))) {
        show_tail(WORK "/input_all.log", 3);
        return 0;
    }

    const char* opt[] = { find_opt(), "-passes=verify", "-disable-output", WORK "/compiled/input_all.ll", NULL };
    r = run(opt, NULL, WORK "/input_all.verify", 0);
    if (!r.started) {
        printf("skip  %-34s %s\n", "the LLVM IR is valid", "opt not found: brew install llvm, or set LLVM_BIN");
    } else if (!report(ran_ok(r), "the LLVM IR is valid", "(opt -passes=verify)")) {
        show_tail(WORK "/input_all.verify", 5);
    }

    const char* as[] = { "clang", "-c", "-x", "assembler", WORK "/compiled/input_all.s", "-o", WORK "/input_all.o", NULL };
    r = run(as, NULL, WORK "/input_all.as.log", 0);
    if (!report(ran_ok(r), "the ARM64 assembly is valid", "(clang -c)")) {
        show_tail(WORK "/input_all.as.log", 5);
        return 0;
    }

    /* the driver and clang's own build of input_all.c: the reference */
    const char* drv[] = { "clang", "-std=c11", "-O0", "-c", DRIVER, "-o", WORK "/driver.o", NULL };
    r = run(drv, NULL, WORK "/driver.log", 0);
    if (!report(ran_ok(r), "clang compiles the driver", NULL)) {
        show_tail(WORK "/driver.log", 5);
        return 0;
    }

    /* C89 allows implicit int; -fwrapv: int overflow wraps, as on ARM64;
     * -Wno-parentheses: 1 < 2 < 3 is an error in Apple clang, even with -w */
    const char* ref[] = { "clang", "-std=c89", "-fwrapv", "-w", "-Wno-parentheses", "-O0", "-c", INPUT, "-o", WORK "/input_all_clang.o", NULL };
    r = run(ref, NULL, WORK "/input_all_clang.log", 0);
    if (!report(ran_ok(r), "clang compiles input_all.c too", "(the reference)")) {
        show_tail(WORK "/input_all_clang.log", 5);
        return 0;
    }

    const char* link_bomi[] = { "clang", WORK "/driver.o", WORK "/input_all.o", "-o", WORK "/input_all_bomi", NULL };
    r = run(link_bomi, NULL, WORK "/link_bomi.log", 0);
    if (!report(ran_ok(r), "bomi's code links with the driver", NULL)) {
        show_tail(WORK "/link_bomi.log", 5);
        return 0;
    }

    const char* link_ref[] = { "clang", WORK "/driver.o", WORK "/input_all_clang.o", "-o", WORK "/input_all_clang", NULL };
    r = run(link_ref, NULL, WORK "/link_clang.log", 0);
    if (!report(ran_ok(r), "clang's code links with the driver", NULL)) {
        show_tail(WORK "/link_clang.log", 5);
        return 0;
    }
    return 1;
}


/* ==== 2 and 3. run both and compare =============================================== */

/* one line the driver printed:  check t_if - 0   or   value a/b -7,2 -3 */
typedef struct {
    char kind[8];
    char name[32];
    char args[64];
    long long answer;
} Line;

static int parse_line(const char* s, Line* l) {
    return sscanf(s, "%7s %31s %63s %lld", l->kind, l->name, l->args, &l->answer) == 4;
}

#define MAX_GROUPS   128
#define MAX_EXAMPLES 3

/* every value line with the same name, like all the a/b ones */
typedef struct {
    char name[32];
    int  cases;
    int  wrong;
    int  not_run;           /* bomi's program stopped before these */
    char example[MAX_EXAMPLES][160];
} Group;

static Group groups[MAX_GROUPS];
static int   ngroups = 0;

static Group* group(const char* name) {
    for (int i = 0; i < ngroups; i++) {
        if (strcmp(groups[i].name, name) == 0) return &groups[i];
    }
    if (ngroups == MAX_GROUPS) {
        fprintf(stderr, "test_all: more than %d groups\n", MAX_GROUPS);
        exit(1);
    }
    Group* g = &groups[ngroups++];
    memset(g, 0, sizeof *g);
    snprintf(g->name, sizeof g->name, "%s", name);
    return g;
}

/* bad = 0b1010 -> "checks 1, 3" */
static const char* which_checks(long long bad) {
    static char buf[200];
    int n = snprintf(buf, sizeof buf, "check%s", (bad & (bad - 1)) ? "s" : "");

    const char* sep = " ";
    for (int k = 0; k < 32; k++) {
        if ((bad >> k) & 1) {
            n += snprintf(buf + n, sizeof buf - n, "%s%d", sep, k);
            sep = ", ";
        }
    }
    return buf;
}

static int checks_total = 0, checks_ok = 0;
static int values_total = 0, values_wrong = 0, values_not_run = 0;

static void run_and_compare(void) {
    const char* bomi_prog[]  = { WORK "/input_all_bomi", NULL };
    const char* clang_prog[] = { WORK "/input_all_clang", NULL };

    Ran rb = run(bomi_prog,  NULL, WORK "/bomi.out",  SECONDS);
    Ran rc = run(clang_prog, NULL, WORK "/clang.out", SECONDS);

    header("2. self-checks: every t_... must return 0");

    if (!ran_ok(rc)) {
        report(0, "clang's program", how(rc));
        printf("          the reference itself failed: look at input_all.c and the driver\n");
        return;
    }

    char* bomi_text  = read_file(WORK "/bomi.out");
    char* clang_text = read_file(WORK "/clang.out");
    char  none[1]    = "";
    char** b;
    char** c;
    int nb = split_lines(bomi_text ? bomi_text : none, &b);
    int nc = split_lines(clang_text ? clang_text : none, &c);

    int  stopped = -1;          /* the first line bomi's program never printed */
    int  out_of_step = -1;      /* the first line that is not the call clang's printed */
    Line at = {0};              /* the call at that line */
    int  checks_not_run = 0;

    for (int i = 0; i < nc; i++) {
        Line lc, lb;
        if (!parse_line(c[i], &lc)) continue;

        int have_b = stopped < 0 && out_of_step < 0;
        if (have_b && i >= nb) {
            stopped = i;
            at = lc;
            have_b = 0;
        } else if (have_b && (!parse_line(b[i], &lb) || strcmp(lb.kind, lc.kind) || strcmp(lb.name, lc.name)
                              || strcmp(lb.args, lc.args))) {
            out_of_step = i;
            at = lc;
            have_b = 0;
        }

        if (strcmp(lc.kind, "check") == 0) {
            checks_total++;
            if (!have_b) {
                if (i == stopped)          report(0, lc.name, "bomi's program stopped in here: see below");
                else if (i == out_of_step) report(0, lc.name, "bomi's program got out of step here: see below");
                else                       checks_not_run++;
            } else if (lc.answer != 0) {
                char msg[256];
                snprintf(msg, sizeof msg, "clang gets %s wrong too, so the", which_checks(lc.answer));
                report(0, lc.name, msg);
                printf("          expected value in input_all.c is wrong, not bomi\n");
            } else if (lb.answer != 0) {
                char msg[256];
                snprintf(msg, sizeof msg, "%s wrong  (the lines ending in << N)", which_checks(lb.answer));
                report(0, lc.name, msg);
            } else {
                report(1, lc.name, NULL);
                checks_ok++;
            }
            continue;
        }

        Group* g = group(lc.name);
        g->cases++;
        values_total++;
        if (!have_b) {
            g->not_run++;
            values_not_run++;
        } else if (lb.answer != lc.answer) {
            if (g->wrong < MAX_EXAMPLES) {
                snprintf(g->example[g->wrong], sizeof g->example[0], "%s  (%s):  bomi %lld, clang %lld",
                         lc.name, lc.args, lb.answer, lc.answer);
            }
            g->wrong++;
            values_wrong++;
        }
    }
    if (checks_not_run) {
        char msg[64];
        snprintf(msg, sizeof msg, "%d not run", checks_not_run);
        report(0, "the self-checks after it", msg);
    }

    header("3. bomi against clang: the same calls, the same answers");

    int groups_not_run = 0;
    for (int i = 0; i < ngroups; i++) {
        Group* g = &groups[i];
        char msg[128];

        if (g->not_run == g->cases) {
            groups_not_run++;           /* one line for all of them, below */
        } else if (g->not_run) {
            snprintf(msg, sizeof msg, "%d of %d not run", g->not_run, g->cases);
            report(0, g->name, msg);
        } else if (g->wrong) {
            snprintf(msg, sizeof msg, "%d of %d answers differ", g->wrong, g->cases);
            report(0, g->name, msg);
            for (int k = 0; k < g->wrong && k < MAX_EXAMPLES; k++) printf("          %s\n", g->example[k]);
        } else {
            snprintf(msg, sizeof msg, "%d answers", g->cases);
            report(1, g->name, msg);
        }
    }
    if (groups_not_run) {
        char what[64];
        snprintf(what, sizeof what, "%d %sgroups", groups_not_run, groups_not_run < ngroups ? "more " : "");
        report(0, what, "not run: bomi's program stopped before them");
    }

    /* how bomi's program ended, if it did not end well */
    char msg[256];
    const char* in = strcmp(at.args, "-") == 0 ? "" : at.args;
    if (stopped >= 0) {
        snprintf(msg, sizeof msg, "in %s(%s): %s", at.name, in, how(rb));
        report(0, "bomi's program", msg);
    } else if (out_of_step >= 0) {
        snprintf(msg, sizeof msg, "out of step with clang's at line %d, in %s(%s):", out_of_step + 1, at.name, in);
        report(0, "bomi's program", msg);
        printf("          bomi:  %s\n", out_of_step < nb ? b[out_of_step] : "");
        printf("          clang: %s\n", c[out_of_step]);
        printf("          the driver's own state got broken (a register or the stack)\n");
    } else if (!ran_ok(rb)) {
        snprintf(msg, sizeof msg, "%s, after its last line", how(rb));
        report(0, "bomi's program", msg);
    }

    free(b);
    free(c);
    free(bomi_text);
    free(clang_text);
}


/* ==== 4 and 5. what bomi must refuse ============================================== */

/* a main with more than 4095 bytes of stack: one slot per IR value */
static void too_big_frame(const char* path) {
    FILE* f = fopen(path, "w");
    if (!f) {
        perror(path);
        exit(1);
    }
    fprintf(f, "int main(void) {\n    int x = 0;\n");
    for (int i = 0; i < 600; i++) fprintf(f, "    x = x + 1;\n");
    fprintf(f, "    return x;\n}\n");
    fclose(f);
}

/* runs bomi on one program; 1 if it stopped with the expected message */
static int refuses(const Refused* t, int n, const char* prefix) {
    char src[512], log[512], msg[256];

    snprintf(src, sizeof src, WORK "/errors/%s%d.c", prefix, n);
    snprintf(log, sizeof log, WORK "/errors/%s%d.log", prefix, n);
    if (t->code) write_file(src, t->code);
    else         too_big_frame(src);

    const char* bomi[] = { BOMI, src, NULL };
    Ran r = run(bomi, WORK "/errors", log, SECONDS);

    if (r.started && !r.sig && !r.timed_out && r.code == 0) {
        snprintf(msg, sizeof msg, "bomi accepted it  (%s)", src);
        return report(0, t->what, msg);
    }
    if (!r.started || r.sig || r.timed_out) {
        snprintf(msg, sizeof msg, "bomi %s  (%s)", how(r), src);
        return report(0, t->what, msg);
    }
    if (!file_contains(log, t->expect)) {
        snprintf(msg, sizeof msg, "wrong message, wanted \"%s\"; bomi said:", t->expect);
        report(0, t->what, msg);
        show_tail(log, 2);
        return 0;
    }
    return report(1, t->what, t->expect);
}

static int errors_ok = 0, not_yet_ok = 0;

#define COUNT(a) ((int) (sizeof (a) / sizeof (a)[0]))

static void refused(void) {
    header("4. errors: bomi must refuse these, with this message");
    for (int i = 0; i < COUNT(ERRORS); i++) errors_ok += refuses(&ERRORS[i], i, "error");

    header("5. not yet: bomi must say so (when one lands, move it to input_all.c)");
    for (int i = 0; i < COUNT(NOT_YET); i++) not_yet_ok += refuses(&NOT_YET[i], i, "not_yet");
}


/* ==== 6. known bugs ================================================================ */

static int known_fixed = 0;

/* 1 if the bug is gone. A known bug never counts as a failure */
static int known(const Known* k, int n) {
    char src[512], log[512], s[512], obj[512], bin[512], out[512];
    char name[32];

    snprintf(name, sizeof name, "known%d", n);
    snprintf(src, sizeof src, WORK "/known/%s.c", name);
    snprintf(log, sizeof log, WORK "/known/%s.log", name);
    snprintf(s,   sizeof s,   WORK "/known/compiled/%s.s", name);
    snprintf(obj, sizeof obj, WORK "/known/%s.o", name);
    snprintf(bin, sizeof bin, WORK "/known/%s", name);
    snprintf(out, sizeof out, WORK "/known/%s.out", name);
    write_file(src, k->code);

    const char* bomi[] = { BOMI, src, NULL };
    Ran r = run(bomi, WORK "/known", log, SECONDS);

    int fixed = 0;
    char now[256];

    switch (k->kind) {
        case K_REFUSED:
            fixed = r.started && !r.sig && !r.timed_out && r.code != 0;
            snprintf(now, sizeof now, "%s", fixed ? "bomi refuses it now" : "bomi still accepts it");
            break;

        case K_QUIET:
            fixed = !file_contains(log, k->text);
            snprintf(now, sizeof now, "%s", fixed ? "not printed any more" : "bomi still prints it");
            break;

        case K_ANSWER: {
            if (!ran_ok(r)) {
                FILE* f = fopen(log, "r");
                char last[200] = "";
                char line[200];
                while (f && fgets(line, sizeof line, f)) {
                    if (strspn(line, " \t\n") != strlen(line)) snprintf(last, sizeof last, "%s", line);
                }
                if (f) fclose(f);
                last[strcspn(last, "\n")] = '\0';
                snprintf(now, sizeof now, "bomi: %s", last);
                break;
            }
            const char* as[]   = { "clang", "-c", "-x", "assembler", s, "-o", obj, NULL };
            const char* link[] = { "clang", obj, "-o", bin, NULL };
            const char* prog[] = { bin, NULL };
            if (!ran_ok(run(as, NULL, out, 0)) || !ran_ok(run(link, NULL, out, 0))) {
                snprintf(now, sizeof now, "bomi's assembly does not build");
                break;
            }
            Ran p = run(prog, NULL, out, SECONDS);
            fixed = p.started && !p.sig && !p.timed_out && p.code == k->answer;
            if (p.started && !p.sig && !p.timed_out) snprintf(now, sizeof now, "answer %d, wanted %d", p.code, k->answer);
            else                                     snprintf(now, sizeof now, "the program %s", how(p));
            break;
        }
    }

    printf("%s  %-34s %s\n", fixed ? "gone" : "bug ", k->what, now);
    if (fixed) printf("          fixed: move it into input_all.c (or the errors) and delete it here\n");
    return fixed;
}

static void known_bugs(void) {
    header("6. known bugs: not counted");
    for (int i = 0; i < COUNT(KNOWN); i++) known_fixed += known(&KNOWN[i], i);
}


/* ==== main ======================================================================== */

int main(void) {
    mkdir(WORK, 0755);
    mkdir(WORK "/errors", 0755);
    mkdir(WORK "/known", 0755);

    printf("bomi_test_all: the full test of bomi\n");
    printf("files: %s\n", WORK);

    int built = compile();
    int compile_failed = failed;

    if (built) {
        run_and_compare();
    } else {
        header("2-3. self-checks and bomi against clang");
        printf("skip  nothing to run: the compile step failed\n");
    }

    refused();
    known_bugs();

    header("summary");
    printf("%s  compile, LLVM IR, assembly, link\n", compile_failed ? "FAIL" : "ok  ");
    if (built) {
        int groups_ok = 0;
        for (int i = 0; i < ngroups; i++) groups_ok += !groups[i].wrong && !groups[i].not_run;
        printf("%s  %d of %d self-checks pass\n", checks_ok == checks_total ? "ok  " : "FAIL", checks_ok, checks_total);
        printf("%s  %d of %d groups match clang  (%d of %d answers)\n",
               groups_ok == ngroups ? "ok  " : "FAIL", groups_ok, ngroups,
               values_total - values_wrong - values_not_run, values_total);
    }
    printf("%s  %d of %d errors reported right\n", errors_ok == COUNT(ERRORS) ? "ok  " : "FAIL", errors_ok, COUNT(ERRORS));
    printf("%s  %d of %d not-yet features refused\n", not_yet_ok == COUNT(NOT_YET) ? "ok  " : "FAIL", not_yet_ok, COUNT(NOT_YET));
    printf("      %d of %d known bugs fixed\n", known_fixed, COUNT(KNOWN));
    printf("\n%s\n", failed ? "FAILED" : "PASSED: everything bomi has works");

    return failed ? 1 : 0;
}
