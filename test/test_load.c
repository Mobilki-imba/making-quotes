/* SPDX-License-Identifier: GPL-2.0 */
#include "test_common.h"

#include <stdio.h>

void test_load_unload(void)
{
    printf("== load / unload ==\n");

    unload_module();
    test_assert_str_eq("no", module_loaded() ? "yes" : "no",
                       "module starts unloaded");

    if (load_module() != 0)
        return;

    test_assert_str_eq("yes", module_loaded() ? "yes" : "no",
                       "insmod loads module");
    test_assert_file_exists(DEVICE_PATH, "/dev/stockfeed exists after load");

    unload_module();
    test_assert_str_eq("no", module_loaded() ? "yes" : "no",
                       "rmmod unloads module");

    load_module();
}
