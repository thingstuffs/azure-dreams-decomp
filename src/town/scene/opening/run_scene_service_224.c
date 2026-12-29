#include "modules/town_ovl_3fe0d0_p00.h"
#include "town/scene/service.h"
#include "town/data.h"

void set_camera_chase_fix_to_birth_target(void) {
    town_scene_root->services->tcame_chase_fix(&birth_camera_target);
}
