#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player.h"
#include "shared/audio_commands.h"




/* Call the town service town_sd_sq_callagain_sub with 0x9000 and return its result. */
s32 call_town_sequence_again_9000(void) {
    return town_scene_root->services->town_sd_sq_callagain_sub(AUDIO_OP_FADE_IN_FAST);
}
