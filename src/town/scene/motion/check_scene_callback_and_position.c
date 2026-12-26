#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/motion.h"
#include "shared/town_root.h"



/* Calls the state callback with one and checks whether the position value is below 0x501. */
s32 check_scene_callback_and_position(void) {
    town_scene_root->services->player_now_pos_get(1);
    return town_scene_root->position->y < 0x501;
}
