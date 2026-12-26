#include "shared/town_person_ids.h"
#include "town/scene/event_lookup_data.h"
#include "town/scene/event/home_dispatch_data.h"
#include "script_symbols.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"


/* Return the indexed value from the mode-selected table, signaling mode 1. */
s32 select_indexed_event_table_by_mode(struct SceneObjectSet *unused_0, s32 unused_1, s32 person_id)
{
    if (person_id == TOWN_PERSON_PLAYER) {
        set_script_flag_bit(F_sbs01_pad11);
        return home_mode_one_saved_entry_values[town_event_state->saved_entry];
    }
    return home_other_mode_saved_entry_values[town_event_state->saved_entry];
}
