#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/event.h"

/* Restart the list (index 0xFF), advance to the first enabled entry and return what that advance returns. */
#include "town/scene/player_home/event_selection.h"

s32 reset_event_selection_and_advance(void) {
    town_event_state->entry_index = 0xFF;
    return advance_to_next_enabled_entry();
}
