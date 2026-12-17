#include "town/scene/flags/event_checks.h"
#include "town/scene/flags/home_pattern_data.h"
#include "common.h"
#include "shared/town_event_state.h"
#include "town/scene/event.h"
#include "town/player/script_flags.h"


s32 test_event_flag_unless_entry_two(void) {
    s32 passed = 0;
    if (town_event_state->selected_entry != 2) {
        passed = get_script_flag_mask(event_flag_unless_entry_two) != 0;
    }
    return passed;
}
