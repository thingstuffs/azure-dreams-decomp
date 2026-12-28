#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/motion.h"

/* Get the player's position and angle; when script_var_0 is 3, add 0x30 to X and return 1, else 0. */
s32 shift_scene_position_in_state_three(void) {
    TownPositionState *position;

    town_scene_root->services->player_now_pos_get(1);
    town_scene_root->services->player_now_ang_get(1);
    position = town_scene_root->position;
    if (position->script_var_0 == 3) {
        position->x += 0x30;
        return 1;
    }
    return 0;
}
