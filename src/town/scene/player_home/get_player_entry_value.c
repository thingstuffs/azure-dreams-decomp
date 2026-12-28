#include "script_symbols.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene/event/home_dispatch_data.h"
#include "town/scene.h"
#include "town/player/state.h"


/* Returns the player's value for the selected entry, first setting F_sbs01_pad12 if that entry's condition is zero. */
s32 get_player_entry_value(void) {
    TownEventState *updated_player;
    TownEventState **player_ptr = &town_event_state;
    TownEventState *player = *player_ptr;
    u8 player_index = player->selected_entry;

    if (town_selection_records[player_index].always_mark == 0) {
        set_script_flag_bit(F_sbs01_pad12);
    }

    updated_player = *player_ptr;

    return town_selected_player_entry_values[updated_player->selected_entry];
}
