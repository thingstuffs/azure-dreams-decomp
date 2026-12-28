#include "common.h"
#include "town/devkit.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

/* If devkit check 2 passes and the stage counter is above 0, clear devkit flag 2 and run the page 2 callback; else
 * set that flag and return the input. */
s32 run_devkit_page_two_callback_by_stage(s32 entry)
{
    DevkitPageState *state;

    if ((test_page_flag_with_targets_clear(2) != 0) &&
        (*devkit_overlay_page.selection_work.stage_counter->finished_stages > 0)) {
        clear_devkit_flag_for_index(2);
        state = devkit_state_block_pointer;
        state->status = state->status;
        return call_page_2_callback_at_first_clear_flag();
    }
    set_devkit_flag_for_index(2);
    return entry;
}
