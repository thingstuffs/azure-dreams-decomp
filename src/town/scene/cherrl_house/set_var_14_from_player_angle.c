#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/event.h"
#include "shared/town_root.h"

typedef s32 Callback(s32);

/* Request the player's direction, then set variable 14 to variable 0 plus one for values 0 through 2, or zero
 * otherwise. */
void set_var_14_after_player_facing_query_b(void) {
    ScriptVariableBlock *state_one;
    ScriptVariableBlock *state_two;
    ScriptVariableBlock *state_zero;

    town_scene_root->services->player_now_ang_get(0);
    town_scene_root->position->variables[14] = 0;
    state_zero = town_scene_root->position;
    if (state_zero->variables[0] == 0) {
        state_zero->variables[14] = 1;
    }
    state_one = town_scene_root->position;
    if (state_one->variables[0] == 1) {
        state_one->variables[14] = 2;
    }
    state_two = town_scene_root->position;
    if (state_two->variables[0] == 2) {
        state_two->variables[14] = 3;
    }
}
