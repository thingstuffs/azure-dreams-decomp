#include "town/scene.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/dialogue.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "town/scene/dialogue/close_dialogue_data.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"



/* Scene entry: set F_sbs32_pad34, install dialogue_close_default_script as default script and reserve a town sound
 * and stream 14. */
s32 install_bar_script_and_reserve_sequence(void) {
    set_script_flag_sbs32_pad34();
    town_scene_root->position->default_script = dialogue_close_default_script;
    reserve_no_town_sound_command();
    town_scene_root->services->town_seq_reserve(TOWN_STREAM_BAR, AUDIO_PLAY_SEQUENCE);
    return 0;
}
