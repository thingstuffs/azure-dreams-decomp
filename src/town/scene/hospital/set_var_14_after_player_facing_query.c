#include "shared/record_ptrs.h"
#include "shared/town_root.h"

typedef s32 Callback(s32);

/* Puts the player's facing plus one into script variable 14 for the facings 0 to 2, else 0. */
void set_var_14_after_player_facing_query(void) {
    ScriptVariableBlock *state_check_one;
    ScriptVariableBlock *state_check_zero;
    ScriptVariableBlock *state_check_two;

    town_scene_root->services->player_now_ang_get(0);
    town_scene_root->position->variables[14] = 0;
    state_check_zero = town_scene_root->position;
    if (state_check_zero->variables[0] == 0) {
        state_check_zero->variables[14] = 1;
    }
    state_check_two = town_scene_root->position;
    if (state_check_two->variables[0] == 2) {
        state_check_two->variables[14] = 3;
    }
    state_check_one = town_scene_root->position;
    if (state_check_one->variables[0] == 1) {
        state_check_one->variables[14] = 2;
    }
}
