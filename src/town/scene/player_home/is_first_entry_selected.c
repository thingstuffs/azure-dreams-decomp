#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene.h"



/* Returns whether the selected_entry of town_event_state is 1. */
s32 is_first_entry_selected(void) {
    return town_event_state->selected_entry == 1;
}
