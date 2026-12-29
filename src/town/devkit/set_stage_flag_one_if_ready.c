#include "common.h"
#include "town/devkit/stage_dispatch.h"
#include "town/devkit.h"
#include "town/devkit/state.h"

/* When the gate and the counter both pass, set the stage flag and return the stage handler's result. */
s32 set_stage_flag_one_if_ready(s32 fallback_result) {

    if ((test_page_flag_with_targets_clear(1) != 0) && (*devkit_stage_value_owner[0]->finished_stages >= 1)) {
        clear_devkit_flag_for_index(1);
        devkit_flag_state->stage_flags |= 1;
        return call_page_1_callback_at_first_clear_flag();
    }
    set_devkit_flag_for_index(1);
    return fallback_result;
}
