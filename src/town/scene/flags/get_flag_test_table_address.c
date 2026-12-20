#include "common.h"
#include "town/scene/flags/test_values.h"
#include "town/scene/flags.h"

/* Returns the address of scene_flag_test_table. */
s32 *get_flag_test_table_address(void) {
    return &scene_flag_test_table;
}
