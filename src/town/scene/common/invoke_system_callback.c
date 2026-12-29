#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "shared/audio_commands.h"



/* Call the town service tw_sd_sq_ld_call with 0x25 and 0x200. */
void load_scene_sound_sequence_25(void) {
    town_scene_root->services->tw_sd_sq_ld_call(0x25, AUDIO_PLAY_SEQUENCE);
}
