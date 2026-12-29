#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "shared/audio_commands.h"

void start_slow_town_sequence_fade(void) {
    town_scene_root->services->play_sound(AUDIO_FADE_SEQUENCE_SLOW);
}
