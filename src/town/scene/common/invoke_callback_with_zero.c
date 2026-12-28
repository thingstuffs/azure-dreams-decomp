#include "town/scene/invoke_callback_with_zero.h"
#include "town/scene.h"

/* Call the town service mascot_anime_chg with zero. */
void invoke_callback_with_zero(void) {
    town_scene_root->services->mascot_anime_chg(0);
}
