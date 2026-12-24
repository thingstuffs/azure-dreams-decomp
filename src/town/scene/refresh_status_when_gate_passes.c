#include "common.h"
#include "town/devkit.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

/* When gate 2 and the counter both pass, refresh the status byte and return the stage handler's result. */
s32 refresh_status_when_gate_passes(s32 entry)
{
    DevkitPageState *state;

    if ((check_devkit_secondary_condition_8070021c(2) != 0) &&
        (*devkit_overlay_page.selection_work.stage_counter->value > 0)) {
        clear_devkit_flag_for_index(2);
        state = devkit_state_block_pointer;
        state->status = state->status;
        return call_page_2_callback_at_first_clear_flag();
    }
    set_devkit_flag_for_index(2);
    return entry;
}
