#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Returns whether the indexed secondary check passes while both primary checks fail. */
s32 test_page_flag_with_targets_clear(s32 value_index) {
    s16 *primary_values;
    s32 passes;

    primary_values = devkit_page_target_flags;
    passes = 0;
    if (test_indexed_flag(primary_values[value_index]) == 0) {
        passes = 0;
        if (test_indexed_flag(primary_values[0]) == 0) {
            passes = test_indexed_flag(devkit_flag_ids[value_index]) != 0;
        }
    }
    return passes;
}
