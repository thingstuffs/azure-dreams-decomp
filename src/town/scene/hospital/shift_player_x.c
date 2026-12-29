#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
/* Call the town service player_now_pos_get with 0, then add 0x20 to the scene position's X and return it. */
s32 shift_player_x(void)
{
    ScriptVariableBlock *position;
    town_scene_root->services->player_now_pos_get(0);
    position = town_scene_root->position;
    position->variables[TOWN_VAR_X] += 0x20;
    return position->variables[TOWN_VAR_X];
}
