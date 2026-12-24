#include "common.h"
#include "town/data.h"
#include "town/devkit.h"

/* Clear both flags of pair 1, the only one after pair 0 in these builds (the loop runs once). */
void clear_table_flag_pair(void) {
    s32 index;

    for (index = 1; index < 2; index++) {
        clear_indexed_flag(devkit_stage_flag_pairs[index].source);
        clear_indexed_flag(devkit_stage_flag_pairs[index].target);
    }
}
