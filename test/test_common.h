/* SPDX-License-Identifier: GPL-2.0 */
#ifndef TEST_COMMON_H
#define TEST_COMMON_H

#include <stddef.h>
#include <sys/types.h>

#define MODULE_NAME "stockfeed"
#define DEVICE_PATH "/dev/stockfeed"
#define QUOTE_BUF_LEN 256

extern int tests_run;
extern int tests_passed;
extern int tests_failed;

void test_pass(const char *msg);
void test_fail(const char *msg);
void test_assert_str_eq(const char *expected, const char *actual, const char *msg);
void test_assert_nonempty(const char *value, const char *msg);
void test_assert_file_exists(const char *path, const char *msg);
void test_assert_true(int cond, const char *msg);

int require_root(void);
int require_module_built(void);
int module_loaded(void);
int load_module(void);
int unload_module(void);
ssize_t read_quote(char *buf, size_t buflen);
int quote_matches_schema(const char *quote);
int parse_quote_symbol(const char *quote, char *symbol, size_t sym_len);
int parse_quote_action_ts(const char *quote, long long *ts);
void print_summary(void);

void test_load_unload(void);
void test_read_quotes(void);
void test_json_format(void);

#endif /* TEST_COMMON_H */
