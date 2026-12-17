#include "common.h"
#include "town/scene/flags/test_values.h"
#include "town/scene/flags.h"

/* Returns the address of scene_flag_test_table. */
s32 *get_flag_test_table_address(struct TownObjectSet *unused_table_a, s32 unused_choice_index, s32 unused_value, s32 unused_line) {
    return &scene_flag_test_table;
}
