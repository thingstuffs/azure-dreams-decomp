#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"
#include "town/player/state.h"

#include "town/scene/event/map_change_data.h"


/* Sets F_paty_kuinige, clears F_sbs14_pad13, calls set_no_change_seq and changes the map for Patty's kuinige. */
void set_patty_kuinige_and_change_map(void) {
    set_script_flag_bit(F_paty_kuinige);
    clear_script_flag_bit(F_sbs14_pad13);
    town_scene_root->services->set_no_change_seq(0);
    town_scene_root->services->change_map(&restaurant_patty_kuinige_map_change_input);
}
