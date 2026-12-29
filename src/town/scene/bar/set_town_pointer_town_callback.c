#include "town/scene.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"



/* Sets F_sbs32_pad34. Returns 1 if F_sbs32_pad15 is set; else sets the bar's default script, reserves town stream 0xF
 * and returns 0. */
s32 install_bar_script_unless_sbs32_pad15(void) {
    set_script_flag_sbs32_pad34();
    if (get_script_flag_mask(F_sbs32_pad15) != 0) {
        return 1;
    }

    town_scene_root->position->default_script = bar_pad15_clear_default_script;
    town_scene_root->services->town_seq_reserve(TOWN_STREAM_BAR_ALTERNATE, AUDIO_PLAY_SEQUENCE);
    return 0;
}
