#include "common.h"
#include "shared/record_ptrs.h"
#include "town/player.h"
#include "shared/town_root.h"
#include "shared/audio_commands.h"


/* Play sound command 0xC1 through the town scene services. */
void start_town_sequence_fade(void) {
    town_scene_root->services->play_sound(AUDIO_FADE_SEQUENCE);
}
