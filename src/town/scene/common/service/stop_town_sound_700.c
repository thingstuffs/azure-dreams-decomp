#include "modules/town_ovl_3fe0d0_p00.h"
#include "town/scene/object.h"

/* Stops town sound 0x700: the code has AUDIO_OP_STOP in it. */
void stop_town_sound_700(void) {
    town_scene_root->services->play_sound(0x1700);
}
