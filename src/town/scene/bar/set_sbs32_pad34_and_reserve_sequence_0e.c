#include "town/scene.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "shared/audio_commands.h"
#include "town/map/resource.h"


/* Call set_script_flag_sbs32_pad34, reserve town stream 14 and return 0. */
s32 set_sbs32_pad34_and_reserve_sequence_0e(void) {
    set_script_flag_sbs32_pad34();
    town_scene_root->services->town_seq_reserve(TOWN_STREAM_BAR, AUDIO_PLAY_SEQUENCE);
    return 0;
}
