#include "script_symbols.h"
#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene/pool_scene_data.h"

/* Dispatches state-dependent actions for two IDs, then invokes the town callback. */
void toggle_player_mizugi_flag(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3)
{
    void *callback_arg;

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

    callback_arg = &pool_mizugi_toggle_map_change_input;
    town_scene_root->services->change_map(callback_arg);
}
