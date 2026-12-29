#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/event.h"
#include "shared/town_root.h"
/* Call the scene service player_now_pos_get, then set script variable 4 to the state's X plus 40 and variable 5 to its
 * Y. */
s32 set_target_offset_x_from_position(void)
{
    ScriptVariableBlock *position;
    ScriptVariableBlock *same_position;
    town_scene_root->services->player_now_pos_get(0);
    position = town_scene_root->position;
    position->variables[TOWN_VAR_AUX_X] = position->variables[TOWN_VAR_X] + 0x28;
    same_position = town_scene_root->position;
    same_position->variables[TOWN_VAR_AUX_Y] = same_position->variables[TOWN_VAR_Y];
    return same_position->variables[TOWN_VAR_AUX_Y];
}
