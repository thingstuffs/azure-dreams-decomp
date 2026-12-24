#include "common.h"
#include "town/scene.h"
#include "town/devkit/stage_dispatch.h"
#include "town/devkit.h"
#include "town/scene/hooks.h"

/* When the gate and the counter both pass, refresh the status byte and return the stage handler's result. */
s32 dispatch_scene_stage_if_counter_positive(s32 fallback_result)
{
    DevkitPageState *state;

    if ((check_devkit_secondary_condition_8070021c(1) != 0) &&
        (*devkit_overlay_page.selection_work.stage_counter->value > 0)) {
        clear_devkit_flag_for_index(1);
        state = devkit_state_block_pointer;
        state->status = state->status;
        return call_page_1_callback_at_first_clear_flag();
    }
    set_devkit_flag_for_index(1);
    return fallback_result;
}
