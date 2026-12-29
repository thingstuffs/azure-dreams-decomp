#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/motion.h"
#include "shared/town_root.h"



/* Returns whether the player's Y is below 0x501. */
s32 is_scene_y_below_limit(void) {
    town_scene_root->services->player_now_pos_get(1);
    return town_scene_root->position->variables[TOWN_VAR_Y] < 0x501;
}
