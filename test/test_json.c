/* SPDX-License-Identifier: GPL-2.0 */
#include "test_common.h"

#include <stdio.h>
#include <string.h>

void test_json_format(void)
{
    char quote[QUOTE_BUF_LEN];
    char symbol[32];
    char detail[512];
    long long action_ts;
    ssize_t n;
    const char *price;

    printf("== JSON format ==\n");

    n = read_quote(quote, sizeof(quote));
    if (n < 0) {
        test_fail("read quote for JSON validation (read error)");
        return;
    }
    quote[n] = '\0';

    if (quote_matches_schema(quote))
        test_pass("quote matches expected JSON schema");
    else {
        snprintf(detail, sizeof(detail),
                 "quote matches expected JSON schema (got: %s)", quote);
        test_fail(detail);
    }

    if (parse_quote_symbol(quote, symbol, sizeof(symbol)) == 0)
        test_assert_str_eq("AAPL", symbol, "default symbol is AAPL");
    else
        test_fail("parse symbol from quote");

    price = strstr(quote, "\"price\":");
    if (price) {
        price += strlen("\"price\":");
        test_assert_nonempty(price, "price field is present");
    } else {
        test_fail("price field is present");
    }

    if (parse_quote_action_ts(quote, &action_ts) == 0)
        test_pass("action_ts field is present");
    else
        test_fail("action_ts field is present");

    if (action_ts > 0)
        test_pass("action_ts is a positive unix timestamp");
    else {
        snprintf(detail, sizeof(detail),
                 "action_ts is a positive unix timestamp (got: %lld)", action_ts);
        test_fail(detail);
    }
}
