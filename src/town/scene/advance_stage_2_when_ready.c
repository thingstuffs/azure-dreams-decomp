#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/devkit/state.h"
#include "town/devkit/flag_test_imports.h"

extern void shift_index_and_add_offset(s32 entry);

/* When gate 2 and the counter both pass, set stage flag 8 and return the stage handler's result. */
s32 advance_stage_2_when_ready(s32 entry_index) {

    if ((check_devkit_secondary_condition(2) != 0) && (*devkit_stage_value_owner[0]->value >= 1)) {
        shift_index_and_add_offset(2);
        devkit_flag_state->stage_flags |= 8;
        return call_indexed_callback_failed_test();
    }
    set_devkit_flag_by_index(2);
    return entry_index;
}
