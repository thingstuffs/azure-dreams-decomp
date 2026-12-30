#include "town/scene/common/invoke_callback_with_zero.h"
#include "town/scene.h"

/* Call the town service mascot_anime_chg with zero. */
void set_mascot_animation_0(void) {
    town_scene_root->services->mascot_anime_chg(0);
}
