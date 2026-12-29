#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"

/* Request town sound 0xB1. */
#include "modules/town_ovl_3fe0d0_p00.h"
#include "shared/audio_commands.h"

void start_fast_town_sequence_fade(void) {
    town_scene_root->services->play_sound(AUDIO_FADE_SEQUENCE_FAST);
}
