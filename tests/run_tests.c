//
// Created by Dimitar Anastassov on 22.11.26.
//
// Runs bomi on a test file, then the two checks on what it made:
//
//   1. scripts/check_ir.sh   bomi -> compiled/<name>.ll -> opt: is it valid LLVM IR?
//   2. scripts/run.sh        bomi -> compiled/<name>.s  -> clang -c: is it valid ARM64?
//                            then link, run it and print the answer
//
// Which file (CMakeLists.txt makes one executable per test file):
//   test_if                  its own file, here tests/input_if.c (TEST_FILE)
//   test_global              asks: a number from its list, a name, or a path
//   any of them  a.c b.c     the given files instead (or  a  for all of them)
//
// What is typed, or given, also says which check:
//   if   input_if   input_if.c     both
//   input_if.ll                    only LLVM's check of the IR
//   input_if.s                     only assemble, link and run the ARM64
//   a                              every tests/input_<feature>.c, both checks
//
// A tests/input_<feature>.c checks itself: answer 0 means every check in it is
// right, answer N that check N is wrong (the line with  return N).
//
// In CLion: pick test_if (or test_global, bomi_tests ...) and press Run.
// Exit code: 0 if every check passed, 1 otherwise.
//
// BOMI_REPO, BOMI_BUILD_DIR and TEST_FILE are set by CMakeLists.txt.
//

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#ifndef BOMI_REPO
#error "BOMI_REPO must be defined (path to the bomi repo), see CMakeLists.txt"
#endif

#define TESTS     BOMI_REPO "/tests"
#define CHECK_IR  BOMI_REPO "/scripts/check_ir.sh"
#define RUN       BOMI_REPO "/scripts/run.sh"

#define MAX_FILES 64
#define PATH_LEN  1024

/* which of the two checks to run */
enum { DO_IR = 1, DO_ASM = 2, DO_BOTH = DO_IR | DO_ASM };

typedef struct {
    char path[PATH_LEN];    /* the .c file */
    int  checks;            /* DO_IR, DO_ASM or DO_BOTH */
} Test;

typedef struct {
    int ir_ok;
    int asm_ok;
    int answer;             /* main's exit code, -1 if the program did not run */
} Result;


/* ---- running the scripts ------------------------------------------------------ */

/* bash <script> <file>; 1 if it exited with 0.
 * answer != NULL: read what it prints, pass it on, and keep the number
 * after "answer: " (run.sh prints it last). */
static int run_script(const char* script, const char* file, int* answer) {
    int fd[2];
    if (answer && pipe(fd) != 0) {
        perror("pipe");
        return 0;
    }

    fflush(stdout);     /* our output first, then the script's */

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 0;
    }
    if (pid == 0) {
        if (answer) {
            dup2(fd[1], 1);
            close(fd[0]);
            close(fd[1]);
        }
        execlp("bash", "bash", script, file, (char*) NULL);
        perror("bash");
        _exit(127);
    }

    if (answer) {
        close(fd[1]);
        FILE* out = fdopen(fd[0], "r");
        char line[PATH_LEN];
        *answer = -1;
        while (fgets(line, sizeof line, out)) {
            fputs(line, stdout);
            fflush(stdout);         /* now, so it stays in order with the script's errors */
            sscanf(line, "answer: %d", answer);
        }
        fclose(out);
    }

    int status;
    if (waitpid(pid, &status, 0) < 0) {
        perror("waitpid");
        return 0;
    }
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

/* "tests/input_if.c" -> "input_if.c" */
static const char* base_name(const char* path) {
    const char* slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

/* tests/input_<feature>.c check themselves: their answer must be 0 */
static int checks_itself(const char* path) {
    return strncmp(base_name(path), "input_", 6) == 0;
}

static Result run_test(const Test* t) {
    Result r = { 1, 1, -1 };

    if (t->checks & DO_IR) {
        printf("== LLVM IR: %s ", base_name(t->path));
        for (int i = (int) strlen(base_name(t->path)); i < 46; i++) putchar('=');
        printf("\n");
        r.ir_ok = run_script(CHECK_IR, t->path, NULL);
    }
    if (t->checks & DO_ASM) {
        printf("%s== ARM64: assemble and run %s ", t->checks & DO_IR ? "\n" : "", base_name(t->path));
        for (int i = (int) strlen(base_name(t->path)); i < 32; i++) putchar('=');
        printf("\n");
        r.asm_ok = run_script(RUN, t->path, &r.answer);
    }
    return r;
}

/* 1 if everything that ran passed */
static int passed(const Test* t, Result r) {
    if (!r.ir_ok || !r.asm_ok) return 0;
    if ((t->checks & DO_ASM) && checks_itself(t->path) && r.answer != 0) return 0;
    return 1;
}

/* the summary lines of one test */
static void summary(const Test* t, Result r) {
    char name[PATH_LEN];
    snprintf(name, sizeof name, "%.*s", (int) (strrchr(base_name(t->path), '.') - base_name(t->path)),
             base_name(t->path));

    if (t->checks & DO_IR) {
        printf("%s  LLVM IR                  compiled/%s.ll\n", r.ir_ok ? "OK  " : "FAIL", name);
    }
    if (t->checks & DO_ASM) {
        printf("%s  ARM64 assembly and run   compiled/%s.s\n", r.asm_ok ? "OK  " : "FAIL", name);
        if (!r.asm_ok || r.answer < 0) return;

        if (!checks_itself(t->path)) {
            printf("      answer %d\n", r.answer);
        } else if (r.answer == 0) {
            printf("OK    answer 0: every check in %s is right\n", base_name(t->path));
        } else {
            printf("FAIL  answer %d: check %d in %s is wrong (the line with  return %d)\n",
                   r.answer, r.answer, base_name(t->path), r.answer);
        }
    }
}


/* ---- which file: from a name, or by asking ------------------------------------- */

static int is_file(const char* path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

/* "if", "input_if.ll", "tests/input_if.c", "compiled/input_if.s" ... -> the .c
 * file and which checks; 0 if there is no such test file */
static int resolve(const char* typed, Test* t) {
    char name[PATH_LEN];
    snprintf(name, sizeof name, "%s", typed);

    /* the extension picks the checks, then it goes: input_if.ll -> input_if */
    t->checks = DO_BOTH;
    int had_extension = 0;
    char* dot   = strrchr(name, '.');
    char* slash = strrchr(name, '/');
    if (dot && (!slash || dot > slash)) {
        if (strcmp(dot, ".ll") == 0) t->checks = DO_IR;
        if (strcmp(dot, ".s") == 0)  t->checks = DO_ASM;
        if (strcmp(dot, ".ll") == 0 || strcmp(dot, ".s") == 0 || strcmp(dot, ".c") == 0) {
            *dot = '\0';
            had_extension = 1;
        }
    }

    /* a path to a .c file: that one */
    snprintf(t->path, sizeof t->path, "%s.c", name);
    if (strchr(name, '/') && is_file(t->path)) return 1;

    /* a name: "if" means the feature file tests/input_if.c, "comparators.c"
     * (with an extension) the file of exactly that name, tests/comparators.c */
    const char* base = base_name(name);
    char exact[PATH_LEN], feature[PATH_LEN];
    snprintf(exact,   sizeof exact,   TESTS "/%s.c", base);
    snprintf(feature, sizeof feature, TESTS "/input_%s.c", base);

    const char* first  = had_extension ? exact : feature;
    const char* second = had_extension ? feature : exact;
    if (is_file(first))  { snprintf(t->path, sizeof t->path, "%s", first);  return 1; }
    if (is_file(second)) { snprintf(t->path, sizeof t->path, "%s", second); return 1; }
    return 0;
}

static int by_name(const void* a, const void* b) {
    return strcmp(*(const char* const*) a, *(const char* const*) b);
}

/* tests/input*.c, sorted; returns how many */
static int list_inputs(char* names[MAX_FILES]) {
    DIR* dir = opendir(TESTS);
    if (!dir) {
        perror(TESTS);
        return 0;
    }

    int n = 0;
    for (struct dirent* e; (e = readdir(dir)) && n < MAX_FILES; ) {
        size_t len = strlen(e->d_name);
        if (strncmp(e->d_name, "input", 5) == 0 && len > 2 && strcmp(e->d_name + len - 2, ".c") == 0) {
            names[n++] = strdup(e->d_name);
        }
    }
    closedir(dir);

    qsort(names, n, sizeof names[0], by_name);
    return n;
}

#ifndef TEST_FILE
/* asks which file; the answer goes to line (without the newline) */
static int ask(char* names[], int n, char* line, size_t size) {
    printf("Which test file?\n\n");
    for (int i = 0; i < n; i++) {
        printf("  %3d  %s%s\n", i + 1, names[i], strcmp(names[i], "input.c") == 0 ? "   (the scratch file)" : "");
    }
    printf("    a  all the tests/input_<feature>.c\n\n");
    printf("Type a number or a name (if, input_if.c): both checks\n");
    printf("  input_if.ll: only LLVM's check of the IR    input_if.s: only run the ARM64\n");
    printf("> ");
    fflush(stdout);

    if (!fgets(line, (int) size, stdin)) return 0;

    /* no spaces or newline around it */
    line[strcspn(line, "\r\n")] = '\0';
    char* start = line + strspn(line, " \t");
    memmove(line, start, strlen(start) + 1);
    for (size_t len = strlen(line); len > 0 && (line[len - 1] == ' ' || line[len - 1] == '\t'); len--) {
        line[len - 1] = '\0';
    }
    printf("\n");
    return line[0] != '\0';
}
#endif


/* ---- main --------------------------------------------------------------------------- */

static int run_all(char* names[], int n) {
    Test   tests[MAX_FILES];
    Result results[MAX_FILES];
    int    count = 0;

    for (int i = 0; i < n; i++) {
        if (strncmp(names[i], "input_", 6) != 0) continue;     /* not input.c */
        Test* t = &tests[count];
        snprintf(t->path, sizeof t->path, TESTS "/%s", names[i]);
        t->checks = DO_BOTH;
        if (count) printf("\n");
        results[count] = run_test(t);
        count++;
    }

    printf("\n== summary =================================================\n");
    int all_ok = 1;
    for (int i = 0; i < count; i++) {
        int ok = passed(&tests[i], results[i]);
        all_ok &= ok;

        const char* why = "";
        char buf[64] = "";
        if (!results[i].ir_ok)        why = "invalid LLVM IR";
        else if (!results[i].asm_ok)  why = "the ARM64 does not build or run";
        else if (results[i].answer) {
            snprintf(buf, sizeof buf, "answer %d: check %d is wrong", results[i].answer, results[i].answer);
            why = buf;
        }
        printf("%s  %-28s %s\n", ok ? "OK  " : "FAIL", base_name(tests[i].path), why);
    }
    return all_ok;
}

int main(int argc, char** argv) {
#ifdef BOMI_BUILD_DIR
    /* the scripts build bomi in this dir (an existing BOMI_BUILD_DIR wins) */
    setenv("BOMI_BUILD_DIR", BOMI_BUILD_DIR, 0);
#endif

    Test tests[MAX_FILES];
    int  ntests = 0;

    if (argc > 1 && (strcmp(argv[1], "a") == 0 || strcmp(argv[1], "all") == 0)) {
        /* every tests/input_<feature>.c */
        char* names[MAX_FILES];
        return run_all(names, list_inputs(names)) ? 0 : 1;
    }
    if (argc > 1) {
        /* the files given */
        for (int i = 1; i < argc && ntests < MAX_FILES; i++) {
            if (!resolve(argv[i], &tests[ntests])) {
                fprintf(stderr, "error: no test file for '%s'\n", argv[i]);
                return 1;
            }
            ntests++;
        }
    } else {
#ifdef TEST_FILE
        /* this executable's own file */
        snprintf(tests[0].path, sizeof tests[0].path, "%s", TEST_FILE);
        tests[0].checks = DO_BOTH;
        ntests = 1;
#else
        /* ask */
        char* names[MAX_FILES];
        int   n = list_inputs(names);
        char  line[PATH_LEN];

        for (;;) {
            if (!ask(names, n, line, sizeof line)) {
                printf("nothing typed: nothing to test\n");
                return 1;
            }
            if (strcmp(line, "a") == 0 || strcmp(line, "all") == 0) return run_all(names, n) ? 0 : 1;

            int number = atoi(line);
            if (number >= 1 && number <= n && strspn(line, "0123456789") == strlen(line)) {
                snprintf(line, sizeof line, TESTS "/%s", names[number - 1]);
            }
            if (resolve(line, &tests[0])) break;
            printf("no test file for '%s', try again\n\n", line);
        }
        ntests = 1;
#endif
    }

    Result results[MAX_FILES];
    for (int i = 0; i < ntests; i++) {
        if (i) printf("\n");
        results[i] = run_test(&tests[i]);
    }

    printf("\n== summary =================================================\n");
    int all_ok = 1;
    for (int i = 0; i < ntests; i++) {
        summary(&tests[i], results[i]);
        all_ok &= passed(&tests[i], results[i]);
    }
    return all_ok ? 0 : 1;
}
