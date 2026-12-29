#include "town/devkit/stage_dispatch.h"
#include "common.h"
#include "town/devkit.h"
#include "town/data.h"
#include "town/scene/flag_list.h"

/* When the step flag and row list are ready and the stage flag is clear, restart rows 2 to 4 or mark this row done,
 * as flags ask; else check entry 0 and return index. */
s32 finish_stage_for_index(s32 index) {
    if (test_indexed_flag(devkit_stage_flag_pairs[0].target) == 0 &&
        test_indexed_flag(DEVKIT_STEP_ARMED) != 0 &&
        test_flag_list_terminator(index) != 0) {
        if (test_indexed_flag(DEVKIT_RESTART_ROWS) != 0) {
            clear_indexed_flag(devkit_stage_row_step_flags[2].flag_id);
            clear_indexed_flag(devkit_stage_row_step_flags[3].flag_id);
            clear_indexed_flag(devkit_stage_row_step_flags[4].flag_id);
            clear_indexed_flag(DEVKIT_RESTART_ROWS);
            clear_indexed_flag(DEVKIT_RESTART_COMPANION);
            clear_indexed_flag(DEVKIT_STEP_ARMED);
            return dispatch_first_clear_flag_row();
        }

        if (test_indexed_flag(DEVKIT_COMPLETE_ROW) != 0) {
            set_indexed_flag(devkit_stage_row_step_flags[index].flag_id);
            clear_indexed_flag(DEVKIT_STEP_ARMED);
            return dispatch_first_clear_flag_row();
        }
    }

    set_flag_278_if_entry_bit_0(index, 0);
    return index;
}
