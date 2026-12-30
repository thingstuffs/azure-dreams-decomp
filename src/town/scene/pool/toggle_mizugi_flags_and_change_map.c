#include "script_symbols.h"
#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene/pool_scene_data.h"

/* Toggles F_sbs13_pad08 and F_player_mizugi, then changes the map. */
void toggle_mizugi_flags_and_change_map(void) {
    struct InputRecord *map_change;

    if (get_script_flag_mask(F_sbs13_pad08) != 0) {
        clear_script_flag_bit(F_sbs13_pad08);
    } else {
        set_script_flag_bit(F_sbs13_pad08);
    }

    if (get_script_flag_mask(F_player_mizugi) != 0) {
        clear_script_flag_bit(F_player_mizugi);
    } else {
        set_script_flag_bit(F_player_mizugi);
    }

    map_change = &pool_mizugi_toggle_map_change_input;
    town_scene_root->services->change_map(map_change);
}
