#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Return true when the indexed page flag is set and both its target flag and the first target flag are clear. */
s32 test_page_flag_with_targets_clear(s32 value_index) {
    s16 *target_flags;
    s32 passes;

    target_flags = devkit_page_target_flags;
    passes = 0;
    if (test_indexed_flag(target_flags[value_index]) == 0) {
        passes = 0;
        if (test_indexed_flag(target_flags[0]) == 0) {
            passes = test_indexed_flag(devkit_flag_ids[value_index]) != 0;
        }
    }
    return passes;
}
