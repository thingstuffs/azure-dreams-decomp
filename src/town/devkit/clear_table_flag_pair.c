#include "common.h"
#include "town/data.h"
#include "town/scene/flags.h"
#include "town/devkit.h"

/* Clear the source and target flags of the pair entries from 1 up to 2 (the loop runs once). */
void clear_table_flag_pair(void) {
    s32 index;

    for (index = 1; index < 2; index++) {
        clear_indexed_flag_bit_unless_index_one_80700d20(devkit_stage_flag_pairs[index].source);
        clear_indexed_flag_bit_unless_index_one_80700d20(devkit_stage_flag_pairs[index].target);
    }
}
