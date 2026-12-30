#include "town/devkit/stage_dispatch.h"
#include "common.h"
#include "town/data.h"
#include "town/devkit.h"

/* Advance the row at index. When the guard flag is clear, step flag 0x152 is set and the row's flag list is set to
 * its end, set the row's flag, clear the step flag and go on to the first row whose flag is clear. Otherwise look at
 * the row's entry 0 and return the index. */
s32 advance_devkit_entry_step_152(s32 index) {
    if (test_indexed_flag(devkit_uncached_step_guard_flag[0]) == 0 && test_indexed_flag(DEVKIT_GRID_STEP) != 0 &&
        test_flag_list_terminator(index) != 0) {
        set_indexed_flag(devkit_uncached_step_flags[index].flag_id);
        clear_indexed_flag(DEVKIT_GRID_STEP);
        return advance_clear_flag_row();
    }
    set_flag_152_if_entry_bit_0(index, 0);
    return index;
}
