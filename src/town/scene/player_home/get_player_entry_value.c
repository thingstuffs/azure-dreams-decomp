#include "script_symbols.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene/event/home_dispatch_data.h"
#include "town/scene.h"
#include "town/player/state.h"


/* Returns the player's value for the selected entry, first setting F_sbs01_pad12 if that entry's condition is zero. */
s32 get_player_entry_value(void) {
    TownEventState *same_event_state;
    TownEventState **event_state_ptr = &town_event_state;
    TownEventState *event_state = *event_state_ptr;
    u8 selected_entry = event_state->selected_entry;

    if (town_selection_records[selected_entry].always_mark == 0) {
        set_script_flag_bit(F_sbs01_pad12);
    }

    same_event_state = *event_state_ptr;

    return town_selected_player_entry_values[same_event_state->selected_entry];
}
