#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/hooks.h"

/* If page 1 passes and at least three stages are finished, clear its flag and run its callback. Otherwise set its
 * flag and return the supplied fallback. */
s32 dispatch_page_one_from_stage_three(s32 fallback_result)
{
    DevkitPageState *state;

    if ((test_page_flag_with_targets_clear(1) != 0) &&
        (*devkit_overlay_page.selection_work.stage_counter->finished_stages >= 3)) {
        clear_devkit_flag_for_index(1);
        state = devkit_state_block_pointer;
        state->status = state->status;
        return call_page_1_callback_at_first_clear_flag();
    }
    set_devkit_flag_for_index(1);
    return fallback_result;
}
