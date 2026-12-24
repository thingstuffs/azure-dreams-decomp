/* The same code as pass_pair_16_bit_table, linked at another address. */
#include "town/shop/state.h"
#include "common.h"
#include "town/scene.h"

#include "town/data.h"
#include "town/scene/entry_flag_queries.h"

/* Pass a pair of 16-bit table values to func_80000B90. */
void pass_pair_table_values(void) {
    s32 pair;

    for (pair = 1; pair < 2; pair++) {
        func_80000B90(devkit_index_scene_flag_pairs[pair][0]);
        func_80000B90(devkit_index_scene_flag_pairs[pair][1]);
    }
}
