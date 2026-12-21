#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/script_flags.h"
#include "town/scene/event.h"
#include "town/scene/state_data.h"

#include "town/scene/event/map_change_data.h"

/* Starts the current theater entry's countdown and requests the map change. */
void set_sbs11_pad37_and_entry_state(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    set_script_flag_bit(F_sbs11_pad37);
    ((TownEntryStatus *)town_scene_root->event_data)[town_scene_root->entry_index].countdown = 2;
    town_scene_root->services->change_map(&theater_map_change_input);
}
