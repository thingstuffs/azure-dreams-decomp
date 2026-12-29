#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "shared/audio_commands.h"

/* Request a town sound with the code plus flag 0x1000. */
void play_sound_with_bit_1000(s32 code) {
    town_scene_root->services->play_sound(code | AUDIO_OP_STOP);
}
