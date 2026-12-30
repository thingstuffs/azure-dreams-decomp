#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"

/* Returns whether the player's X is below 0x3E0. */
s32 is_player_x_below_limit(void) {
    town_scene_root->services->player_now_pos_get(0);
    return town_scene_root->position->variables[TOWN_VAR_X] <
           0x3E0;
}
