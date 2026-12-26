#include "town/scene/invoke_callback_with_zero.h"
#include "town/scene.h"

/* Invoke the callback at offset 0x88 with zero. */
void invoke_callback_with_zero(void) {
    town_scene_root->services->mascot_anime_chg(0);
}
