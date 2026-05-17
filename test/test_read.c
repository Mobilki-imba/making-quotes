/* SPDX-License-Identifier: GPL-2.0 */
#include "test_common.h"

#include <stdio.h>
#include <string.h>

void test_read_quotes(void)
{
    char quote1[QUOTE_BUF_LEN];
    char quote2[QUOTE_BUF_LEN];
    ssize_t n1, n2;

    printf("== read ==\n");

    test_assert_file_exists(DEVICE_PATH, "device node present");

    n1 = read_quote(quote1, sizeof(quote1));
    if (n1 < 0) {
        test_fail("first read returns data (read error)");
        return;
    }
    quote1[n1] = '\0';
    test_assert_nonempty(quote1, "first read returns data");

    n2 = read_quote(quote2, sizeof(quote2));
    if (n2 < 0) {
        test_fail("second read returns data (read error)");
        return;
    }
    quote2[n2] = '\0';
    test_assert_nonempty(quote2, "second read returns data");

    if (strcmp(quote1, quote2) != 0)
        test_pass("successive reads differ (Monte Carlo tick)");
    else
        test_fail("successive reads differ (Monte Carlo tick) (quotes were identical)");
}
