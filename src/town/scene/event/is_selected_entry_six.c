#include "shared/town_event_state.h"
#include "common.h"
#include "m2c_compat.h"
#include "town/scene/event.h"



/* Tests whether town_event_state->selected_entry is six. */
s32 is_selected_entry_six(void) {
    return town_event_state->selected_entry == 6;
}
