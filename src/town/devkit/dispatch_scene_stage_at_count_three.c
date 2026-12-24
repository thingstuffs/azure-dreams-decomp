#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/hooks.h"

/* When the gate and the counter both pass, refresh the status byte and return the stage handler's result. */
s32 dispatch_scene_stage_at_count_three(s32 entry)
{
    DevkitPageState *state;

    if ((check_devkit_secondary_condition_8070021c(1) != 0) &&
        (*devkit_overlay_page.selection_work.stage_counter->value >= 3)) {
        clear_devkit_flag_for_index(1);
        state = devkit_state_block_pointer;
        state->status = state->status;
        return call_page_1_callback_at_first_clear_flag();
    }
    set_devkit_flag_for_index(1);
    return entry;
}
