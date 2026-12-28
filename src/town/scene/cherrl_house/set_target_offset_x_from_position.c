#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/event.h"
#include "shared/town_root.h"
/* Call the scene service player_now_pos_get, then set script variable 4 to the state's X plus 40 and variable 5 to its
 * Y. */
s32 set_target_offset_x_from_position(void)
{
    TownPositionState *state;
    TownPositionState *state_2;
    town_scene_root->services->player_now_pos_get(0);
    state = town_scene_root->position;
    state->script_var_4 = state->x + 0x28;
    state_2 = town_scene_root->position;
    state_2->script_var_5 = state_2->y;
    return state_2->script_var_5;
}
