#include "common.h"
#include "town/scene/flags.h"
#include "town/devkit/flag_test_imports.h"
#include "town/devkit/runtime_callback_owner_data.h"
#include "town/scene/entry_flag_queries.h"


/* Pass a pair of 16-bit table values to clear_indexed_flag_80000C18. */
void pass_pair_16_bit_table(void) {
    s32 pair;

    for (pair = 1; pair < 2; pair++) {
        clear_indexed_flag_80000C18(devkit_low_scene_flag_pairs[pair][0]);
        clear_indexed_flag_80000C18(devkit_low_scene_flag_pairs[pair][1]);
    }
}
