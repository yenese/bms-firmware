/** @file bms_test.c
 *
 * @brief Test çerçevesinin koşucusu: kayıt, süreç başına bir test, ekran ve markdown çıktısı.
 */

#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "bms_test.h"

#define MAX_HOOKS       64
#define MESSAGE_SIZE    1024
#define TIMEOUT_MS      20000
#define EXIT_PASS       0
#define EXIT_FAIL       1

typedef struct
{
    const char    *file;
    bms_test_fn_t  fn;
} setup_t;

static bms_test_case_t *tests;
static bms_test_fn_t    resets[MAX_HOOKS];
static int              reset_count;
static setup_t          setups[MAX_HOOKS];
static int              setup_count;
static jmp_buf          abort_point;
static char             failure[MESSAGE_SIZE];

void bms_test_register(bms_test_case_t *test)
{
    bms_test_case_t **link = &tests;

    while ((*link != NULL) && (strcmp((*link)->id, test->id) < 0))
    {
        link = &(*link)->next;
    }
    if ((*link != NULL) && (strcmp((*link)->id, test->id) == 0))
    {
        fprintf(stderr, "Aynı test kimliği iki kez kullanılmış: %s\n", test->id);
        exit(2);
    }
    test->next = *link;
    *link = test;
}

void bms_test_add_reset(bms_test_fn_t reset)
{
    if (reset_count >= MAX_HOOKS)
    {
        fprintf(stderr, "bms_test: sıfırlama kancası sınırı aşıldı\n");
        exit(2);
    }
    resets[reset_count++] = reset;
}

void bms_test_add_setup(const char *file, bms_test_fn_t setup)
{
    if (setup_count >= MAX_HOOKS)
    {
        fprintf(stderr, "bms_test: kurulum kancası sınırı aşıldı\n");
        exit(2);
    }
    setups[setup_count].file = file;
    setups[setup_count].fn = setup;
    setup_count++;
}

static const char *base_name(const char *path)
{
    const char *name = path;
    const char *p;

    for (p = path; *p != '\0'; p++)
    {
        if ((*p == '/') || (*p == '\\'))
        {
            name = p + 1;
        }
    }
    return name;
}

void bms_test_fail(const char *file, int line, const char *format, ...)
{
    va_list args;
    int used = snprintf(failure, sizeof(failure), "%s:%d: ", base_name(file), line);

    va_start(args, format);
    (void)vsnprintf(&failure[used], sizeof(failure) - (size_t)used, format, args);
    va_end(args);
    longjmp(abort_point, 1);
}

void bms_test_check_int(const char *file, int line, const char *expression, long long actual, long long expected)
{
    if (actual != expected)
    {
        bms_test_fail(file, line, "%s: beklenen %lld, gelen %lld", expression, expected, actual);
    }
}

void bms_test_check_uint(const char *file, int line, const char *expression, unsigned long long actual,
                         unsigned long long expected)
{
    if (actual != expected)
    {
        bms_test_fail(file, line, "%s: beklenen %llu (0x%llX), gelen %llu (0x%llX)", expression, expected, expected,
                      actual, actual);
    }
}

void bms_test_check_near(const char *file, int line, const char *expression, double actual, double expected,
                         double tolerance)
{
    if (!(fabs(actual - expected) <= tolerance))
    {
        bms_test_fail(file, line, "%s: beklenen %g ± %g, gelen %g", expression, expected, tolerance, actual);
    }
}

void bms_test_check_mem(const char *file, int line, const char *expression, const void *actual, const void *expected,
                        size_t length)
{
    const uint8_t *a = actual;
    const uint8_t *e = expected;
    size_t i;

    for (i = 0U; i < length; i++)
    {
        if (a[i] != e[i])
        {
            bms_test_fail(file, line, "%s: %u. baytta fark, beklenen 0x%02X, gelen 0x%02X", expression, (unsigned)i, e[i],
                          a[i]);
        }
    }
}

void bms_test_check_str(const char *file, int line, const char *expression, const char *actual, const char *expected)
{
    if (strcmp(actual, expected) != 0)
    {
        bms_test_fail(file, line, "%s: beklenen \"%s\", gelen \"%s\"", expression, expected, actual);
    }
}

void bms_test_check_contains(const char *file, int line, const char *expression, const char *text, const char *part)
{
    if (strstr(text, part) == NULL)
    {
        bms_test_fail(file, line, "%s içinde \"%s\" yok; metin: \"%s\"", expression, part, text);
    }
}

static void write_cell(FILE *out, const char *text)
{
    for (; *text != '\0'; text++)
    {
        if (*text == '|')
        {
            fputc('\\', out);
        }
        fputc((*text == '\n') ? ' ' : *text, out);
    }
}

static void write_row(const char *md_path, bool to_stdout, const bms_test_case_t *test, const char *result)
{
    FILE *out = to_stdout ? stdout : NULL;

    if (md_path != NULL)
    {
        out = fopen(md_path, "ab");
    }
    if (out == NULL)
    {
        return;
    }
    fputs("| ", out);
    write_cell(out, test->id);
    fputs(" | ", out);
    write_cell(out, test->description);
    fputs(" | ", out);
    write_cell(out, test->requirement);
    fprintf(out, " | %s |\n", result);
    if (out != stdout)
    {
        fclose(out);
    }
}

static void print_result(const bms_test_case_t *test, bool passed, const char *detail)
{
    printf("%s %s  %s\n", passed ? "[GEÇTİ]" : "[KALDI]", test->id, test->description);
    if (!passed)
    {
        printf("        %s\n", detail);
    }
    fflush(stdout);
}

static int run_here(const bms_test_case_t *test, const char *md_path, bool md_stdout)
{
    volatile bool passed = false;
    int i;

    if (setjmp(abort_point) == 0)
    {
        for (i = 0; i < reset_count; i++)
        {
            resets[i]();
        }
        for (i = 0; i < setup_count; i++)
        {
            if (setups[i].file == NULL)
            {
                setups[i].fn();
            }
        }
        for (i = 0; i < setup_count; i++)
        {
            if ((setups[i].file != NULL) && (strcmp(setups[i].file, test->file) == 0))
            {
                setups[i].fn();
            }
        }
        test->fn();
        passed = true;
    }

    if (!md_stdout)
    {
        print_result(test, passed, failure);
    }
    if (md_stdout || (md_path != NULL))
    {
        write_row(md_path, md_stdout, test, passed ? "GEÇTİ" : "KALDI");
    }
    fflush(stdout);
    return passed ? EXIT_PASS : EXIT_FAIL;
}

#ifdef _WIN32
static long run_child(const char *self, const char *id, const char *md_path, bool md_stdout)
{
    char path[MAX_PATH];
    char command[2 * MAX_PATH + 256];
    STARTUPINFOA startup;
    PROCESS_INFORMATION process;
    DWORD code = 0;

    (void)self;
    (void)GetModuleFileNameA(NULL, path, sizeof(path));
    (void)snprintf(command, sizeof(command), "\"%s\" --run %s%s%s%s%s", path, id, md_stdout ? " --md" : "",
                   (md_path != NULL) ? " --md-file \"" : "", (md_path != NULL) ? md_path : "",
                   (md_path != NULL) ? "\"" : "");
    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    if (!CreateProcessA(path, command, NULL, NULL, TRUE, 0, NULL, NULL, &startup, &process))
    {
        return -1;
    }
    if (WaitForSingleObject(process.hProcess, TIMEOUT_MS) == WAIT_TIMEOUT)
    {
        (void)TerminateProcess(process.hProcess, 3U);
        (void)WaitForSingleObject(process.hProcess, INFINITE);
        code = (DWORD)-2;
    }
    else
    {
        (void)GetExitCodeProcess(process.hProcess, &code);
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return (long)code;
}
#else
static long run_child(const char *self, const char *id, const char *md_path, bool md_stdout)
{
    int status = 0;
    pid_t child;

    (void)self;
    fflush(stdout);
    child = fork();
    if (child == 0)
    {
        bms_test_case_t *test;

        (void)alarm(TIMEOUT_MS / 1000);
        for (test = tests; test != NULL; test = test->next)
        {
            if (strcmp(test->id, id) == 0)
            {
                exit(run_here(test, md_path, md_stdout));
            }
        }
        exit(2);
    }
    if ((child < 0) || (waitpid(child, &status, 0) < 0))
    {
        return -1;
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}
#endif

int main(int argc, char **argv)
{
    const char *md_path = NULL;
    const char *only = NULL;
    bool list = false;
    bool md_stdout = false;
    bms_test_case_t *test;
    int total = 0;
    int passed = 0;
    int i;

#ifdef _WIN32
    (void)SetConsoleOutputCP(CP_UTF8);
    (void)SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
#endif

    for (i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--list") == 0)
        {
            list = true;
        }
        else if (strcmp(argv[i], "--md") == 0)
        {
            md_stdout = true;
        }
        else if ((strcmp(argv[i], "--md-file") == 0) && ((i + 1) < argc))
        {
            md_path = argv[++i];
        }
        else if ((strcmp(argv[i], "--run") == 0) && ((i + 1) < argc))
        {
            only = argv[++i];
        }
        else
        {
            fprintf(stderr, "Kullanım: %s [--list] [--md] [--md-file <yol>] [--run <ID>]\n", argv[0]);
            return 2;
        }
    }

    if (only != NULL)
    {
        for (test = tests; test != NULL; test = test->next)
        {
            if (strcmp(test->id, only) == 0)
            {
                return run_here(test, md_path, md_stdout);
            }
        }
        fprintf(stderr, "Test yok: %s\n", only);
        return 2;
    }

    for (test = tests; test != NULL; test = test->next)
    {
        if (list)
        {
            printf("%s | %s | %s\n", test->id, test->description, test->requirement);
            continue;
        }

        long code;

        fflush(stdout);
        code = run_child(argv[0], test->id, md_path, md_stdout);
        total++;
        if (code == EXIT_PASS)
        {
            passed++;
        }
        else if (code != EXIT_FAIL)
        {
            char detail[96];

            (void)snprintf(detail, sizeof(detail), "test süreci %s (çıkış kodu 0x%lX)",
                           (code == -2) ? "zaman aşımına uğradı" : "çöktü", (unsigned long)code);
            if (!md_stdout)
            {
                print_result(test, false, detail);
            }
            if (md_stdout || (md_path != NULL))
            {
                write_row(md_path, md_stdout, test, "KALDI (çöktü)");
            }
        }
    }

    if (!list && !md_stdout)
    {
        printf("%d testten %d geçti\n", total, passed);
    }
    return (passed == total) ? EXIT_PASS : EXIT_FAIL;
}
