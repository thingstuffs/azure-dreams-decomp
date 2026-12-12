#include "town/scene.h"
#include "town/devkit.h"
#include "town/devkit/state.h"
#include "town/devkit/flag_test_imports.h"

extern void shift_index_and_add_offset(s32 carry_value);

/* Devkit page 2: pass the value through when idle, else set the redraw flag and rescan. */
s32 handle_devkit_page_2_value(s32 carry_value) {
    s32 result;

    if (check_devkit_secondary_condition(2) == 0) {
        set_devkit_flag_by_index(2);
        result = carry_value;
    } else {
        shift_index_and_add_offset(2);
        devkit_state_slots[0]->stage_flags |= 0x10;
        result = call_indexed_callback_failed_test();
    }
    return result;
}
