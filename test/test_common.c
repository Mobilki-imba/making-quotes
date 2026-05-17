/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE

#include "test_common.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <regex.h>

#ifndef PROJECT_ROOT
#define PROJECT_ROOT "."
#endif

#define MODULE_KO PROJECT_ROOT "/output/stockfeed.ko"

int tests_run;
int tests_passed;
int tests_failed;

static void trim_newline(char *s)
{
    size_t n = strlen(s);

    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[n - 1] = '\0';
        n--;
    }
}

void test_pass(const char *msg)
{
    tests_run++;
    tests_passed++;
    printf("  PASS: %s\n", msg);
}

void test_fail(const char *msg)
{
    tests_run++;
    tests_failed++;
    fprintf(stderr, "  FAIL: %s\n", msg);
}

void test_assert_str_eq(const char *expected, const char *actual, const char *msg)
{
    char detail[512];

    if (strcmp(expected, actual) == 0) {
        test_pass(msg);
        return;
    }

    snprintf(detail, sizeof(detail), "%s (expected '%s', got '%s')",
             msg, expected, actual);
    test_fail(detail);
}

void test_assert_nonempty(const char *value, const char *msg)
{
    char detail[512];

    if (value && value[0]) {
        test_pass(msg);
        return;
    }

    snprintf(detail, sizeof(detail), "%s (value was empty)", msg);
    test_fail(detail);
}

void test_assert_file_exists(const char *path, const char *msg)
{
    char detail[512];
    struct stat st;

    if (stat(path, &st) == 0) {
        test_pass(msg);
        return;
    }

    snprintf(detail, sizeof(detail), "%s (%s not found)", msg, path);
    test_fail(detail);
}

void test_assert_true(int cond, const char *msg)
{
    if (cond)
        test_pass(msg);
    else
        test_fail(msg);
}

int require_root(void)
{
    if (geteuid() != 0) {
        fprintf(stderr, "Tests must run as root (sudo ./test/stockfeed_test)\n");
        return -1;
    }
    return 0;
}

int require_module_built(void)
{
    struct stat st;

    if (stat(MODULE_KO, &st) == 0)
        return 0;

    fprintf(stderr, "Missing %s — build with 'make' first.\n", MODULE_KO);
    return -1;
}

int module_loaded(void)
{
    FILE *f = fopen("/proc/modules", "r");
    char line[256];

    if (!f)
        return 0;

    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, MODULE_NAME " ", strlen(MODULE_NAME) + 1) == 0) {
            fclose(f);
            return 1;
        }
    }

    fclose(f);
    return 0;
}

static int run_cmd(const char *cmd)
{
    int status = system(cmd);

    if (status == -1)
        return -1;
    if (WIFEXITED(status))
        return WEXITSTATUS(status);
    return -1;
}

int load_module(void)
{
    char cmd[512];

    if (module_loaded())
        return 0;

    snprintf(cmd, sizeof(cmd), "insmod %s", MODULE_KO);
    if (run_cmd(cmd) != 0) {
        fprintf(stderr, "insmod failed: %s\n", cmd);
        return -1;
    }
    return 0;
}

int unload_module(void)
{
    char cmd[64];

    if (!module_loaded())
        return 0;

    snprintf(cmd, sizeof(cmd), "rmmod %s", MODULE_NAME);
    run_cmd(cmd);
    return 0;
}

ssize_t read_quote(char *buf, size_t buflen)
{
    int fd = open(DEVICE_PATH, O_RDONLY);
    ssize_t n;

    if (fd < 0)
        return -1;

    memset(buf, 0, buflen);
    n = read(fd, buf, buflen - 1);
    close(fd);

    if (n > 0)
        trim_newline(buf);

    return n;
}

int quote_matches_schema(const char *quote)
{
    static const char *pattern =
        "^\\{\"symbol\":\"[A-Za-z0-9]+\",\"price\":-?[0-9]+\\.[0-9]{6},"
        "\"action_ts\":[0-9]+\\}$";
    regex_t re;
    int ret;

    if (regcomp(&re, pattern, REG_EXTENDED | REG_NOSUB) != 0)
        return 0;

    ret = regexec(&re, quote, 0, NULL, 0);
    regfree(&re);
    return ret == 0;
}

int parse_quote_symbol(const char *quote, char *symbol, size_t sym_len)
{
    const char *start = strstr(quote, "\"symbol\":\"");
    const char *end;

    if (!start)
        return -1;

    start += strlen("\"symbol\":\"");
    end = strchr(start, '"');
    if (!end || (size_t)(end - start) >= sym_len)
        return -1;

    memcpy(symbol, start, (size_t)(end - start));
    symbol[end - start] = '\0';
    return 0;
}

int parse_quote_action_ts(const char *quote, long long *ts)
{
    const char *start = strstr(quote, "\"action_ts\":");

    if (!start)
        return -1;

    start += strlen("\"action_ts\":");
    if (sscanf(start, "%lld", ts) != 1)
        return -1;
    return 0;
}

void print_summary(void)
{
    printf("\nResults: %d/%d passed\n", tests_passed, tests_run);
    if (tests_failed > 0) {
        printf("%d test(s) failed.\n", tests_failed);
        exit(1);
    }
    printf("All tests passed.\n");
}
