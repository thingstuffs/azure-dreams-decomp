#include "common.h"
#include "town/data.h"
#include "town/scene/flag_list.h"
#include "town/devkit.h"

/* Mark row index done and go to the first unmarked row when the step flag is set, its list is complete and the stage
 * flag is clear; else check entry 0 and return index. */
s32 advance_devkit_entry_step_278(s32 index) {
    if (test_indexed_flag(devkit_stage_flag_pairs[0].target) == 0 && test_indexed_flag(DEVKIT_STEP_ARMED) != 0 &&
        test_flag_list_terminator(index) != 0) {
        set_indexed_flag(devkit_stage_row_step_flags[index].flag_id);
        clear_indexed_flag(DEVKIT_STEP_ARMED);
        return dispatch_first_clear_flag_row();
    }
    set_flag_278_if_entry_bit_0(index, 0);
    return index;
}
