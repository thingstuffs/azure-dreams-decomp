#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

/* Stops town sound 0x704: the code has AUDIO_OP_STOP in it. */
void stop_town_sound_704(void) {
    town_scene_root->services->play_sound(0x1704);
}
