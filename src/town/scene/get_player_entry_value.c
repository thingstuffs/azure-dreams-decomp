#include "script_symbols.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene/event/home_dispatch_data.h"
#include "town/scene.h"
#include "town/player/state.h"


/* Return the player's table value, calling func_8001E578 if its town record value is zero. */
s32 get_player_entry_value(void) {
    TownEventState *updated_player;
    u8 updated_index;
    TownEventState **player_ptr = &town_event_state;
    TownEventState *player = *player_ptr;
    u8 player_index = player->selected_entry;

    if (town_selection_records[player_index].condition == 0) {
        set_script_flag_bit(F_sbs01_pad12);
    }

    updated_player = *player_ptr;
    updated_index = updated_player->selected_entry;

    return town_selected_player_entry_values[updated_index];
}
