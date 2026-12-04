#include "shared/town_event_state.h"
#include "common.h"
#include "m2c_compat.h"
#include "town/scene/event.h"



/* Tests whether town_event_state->selected_entry is three. */
s32 is_selected_entry_three(void) {
    return town_event_state->selected_entry == 3;
}
