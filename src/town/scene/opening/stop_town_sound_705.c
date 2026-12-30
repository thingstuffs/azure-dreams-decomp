#include "modules/town_ovl_3fe0d0_p00.h"
#include "town/scene/service.h"

void stop_town_sound_705(void) {
    town_scene_root->services->play_sound(0x1705);
}
