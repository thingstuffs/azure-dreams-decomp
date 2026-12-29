#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/event.h"
#include "shared/town_root.h"
/* Call the scene service player_now_pos_get, then set script variable 4 to the state's X plus 40 and variable 5 to its
 * Y. */
s32 set_target_offset_x_from_position(void)
{
    TownPositionState *position;
    TownPositionState *same_position;
    town_scene_root->services->player_now_pos_get(0);
    position = town_scene_root->position;
    position->script_var_4 = position->x + 0x28;
    same_position = town_scene_root->position;
    same_position->script_var_5 = same_position->y;
    return same_position->script_var_5;
}
