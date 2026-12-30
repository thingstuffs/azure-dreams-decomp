#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "shared/audio_commands.h"

/* Stops the town sound with this code. */
void stop_sound_by_code(s32 code) {
    town_scene_root->services->play_sound(code | AUDIO_OP_STOP);
}
