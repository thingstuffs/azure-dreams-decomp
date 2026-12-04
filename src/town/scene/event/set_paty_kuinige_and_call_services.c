#include "script_symbols.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"
#include "town/player/state.h"

extern struct InputRecord restaurant_patty_kuinige_map_change_input;


/* Dispatches IDs 0x3EB and 0x631, then invokes object callbacks with 0 and &restaurant_patty_kuinige_map_change_input. */
void set_patty_kuinige_and_call_services(void) {
    set_script_flag_bit(F_paty_kuinige);
    clear_script_flag_bit(F_sbs14_pad13);
    town_scene_root->services->callback_084(0);
    town_scene_root->services->change_map(&restaurant_patty_kuinige_map_change_input);
}
