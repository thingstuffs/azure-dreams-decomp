#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/script_flags.h"
#include "town/scene/event.h"
#include "town/scene/state_data.h"

extern struct InputRecord theater_map_change_input;

/* Starts the current theater entry's countdown and requests the map change. */
void set_sbs11_pad37_and_entry_state(void) {
    set_script_flag_bit(F_sbs11_pad37);
    ((TownTheaterEntry *)town_scene_root->event_data)[town_scene_root->entry_index].countdown = 2;
    town_scene_root->services->change_map(&theater_map_change_input);
}
