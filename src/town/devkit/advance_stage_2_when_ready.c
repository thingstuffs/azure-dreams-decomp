#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/devkit/state.h"

/* When gate 2 and the counter both pass, set stage flag 8 and return the stage handler's result. */
s32 advance_stage_2_when_ready(s32 entry_index) {

    if ((test_page_flag_with_targets_clear(2) != 0) && (*devkit_stage_value_owner[0]->finished_stages >= 1)) {
        clear_devkit_flag_for_index(2);
        devkit_flag_state->stage_flags |= 8;
        return call_page_2_callback_at_first_clear_flag();
    }
    set_devkit_flag_for_index(2);
    return entry_index;
}
