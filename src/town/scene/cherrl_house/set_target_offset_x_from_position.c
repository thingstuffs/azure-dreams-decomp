#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/event.h"
#include "shared/town_root.h"
/* Call the scene object's 0x248 method, then copy the state's two coordinate pairs across with an offset. */
s32 set_target_offset_x_from_position(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3)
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
