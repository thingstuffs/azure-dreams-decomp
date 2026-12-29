#include "town/scene.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"


/* Set F_sbs32_pad34, reserve town stream 15 and return 0. */
s32 set_sbs32_pad34_and_reserve_sequence_0f(void) {
    set_script_flag_sbs32_pad34();
    town_scene_root->services->town_seq_reserve(TOWN_STREAM_BAR_ALTERNATE, AUDIO_PLAY_SEQUENCE);
    return 0;
}
