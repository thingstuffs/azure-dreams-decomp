#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/data.h"
#include "town/player/state.h"

/* Return 1 if the selected entry is not 1 and the flag scene_event_test_id is set, else 0. */
s32 test_event_flag_unless_entry_one(void) {
    s32 check_passed;

    check_passed = 0;
    if (town_event_state->selected_entry != 1) {
        check_passed = get_script_flag_mask(scene_event_test_id) != 0;
    }
    return check_passed;
}
