/* SPDX-License-Identifier: GPL-2.0 */
#include "test_common.h"

#include <stdio.h>
#include <stdlib.h>

#ifndef PROJECT_ROOT
#define PROJECT_ROOT "."
#endif

static void cleanup(void)
{
    unload_module();
}

int main(void)
{
    printf("stockfeed kernel module tests\n");
    printf("module: %s/output/stockfeed.ko\n", PROJECT_ROOT);
    printf("\n");

    if (require_root() != 0)
        return 1;
    if (require_module_built() != 0)
        return 1;

    atexit(cleanup);

    test_load_unload();
    test_read_quotes();
    test_json_format();

    print_summary();
    return 0;
}
