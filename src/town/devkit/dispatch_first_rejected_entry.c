#include "common.h"
#include "town/devkit.h"
#include "town/scene/entry_conditions.h"
#include "town/scene/flag_list.h"

/* Call the callback of the first row whose flag is clear and return its result. */
s32 dispatch_first_clear_flag_row(void) {
    s32 index = 0;

    while (test_indexed_flag(devkit_stage_row_step_flags[index].flag_id) != 0) {
        index++;
    }
    return devkit_stage_row_callbacks[devkit_stage_row_callback_indices[index]](index);
}
