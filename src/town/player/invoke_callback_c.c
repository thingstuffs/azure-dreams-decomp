#include "common.h"
#include "shared/record_ptrs.h"
#include "town/player.h"
#include "shared/town_root.h"


/* Play sound command 0xC1 through the town scene services. */
void invoke_callback_280_c_1(void) {
    town_scene_root->services->play_sound(0xC1);
}
