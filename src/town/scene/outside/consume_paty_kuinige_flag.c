#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"


/* If F_paty_kuinige is set, clear it, reserve town stream 13 and return 1; else return 0. */
s32 consume_patty_kuinige_flag(void) {
    if (get_script_flag_mask(F_paty_kuinige) != 0) {
        clear_script_flag_bit(F_paty_kuinige);
        town_scene_root->services->town_seq_reserve(TOWN_STREAM_PATTY, AUDIO_PLAY_SEQUENCE);
        return 1;
    }
    return 0;
}
