#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/event.h"
#include "shared/town_root.h"

typedef s32 Callback(s32);


/* Puts the player's facing plus one into script variable 14 for the facings 0 to 2, else 0. */
void set_var_14_from_player_angle(void)
{
    TownPositionState *state_one;
    TownPositionState *state_two;
    TownPositionState *state_zero;

    town_scene_root->services->player_now_ang_get(0);
    town_scene_root->position->script_var_14 = 0;
    state_zero = town_scene_root->position;
    if (state_zero->script_var_0 == 0) {
        state_zero->script_var_14 = 1;
    }
    state_one = town_scene_root->position;
    if (state_one->script_var_0 == 1) {
        state_one->script_var_14 = 2;
    }
    state_two = town_scene_root->position;
    if (state_two->script_var_0 == 2) {
        state_two->script_var_14 = 3;
    }
}
