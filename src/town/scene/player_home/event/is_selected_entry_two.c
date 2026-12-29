#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"


/* Returns 1 if the selected entry is 2, else 0. */
s32 is_selected_entry_two(void) {
    return town_event_state->selected_entry == 2;
}
