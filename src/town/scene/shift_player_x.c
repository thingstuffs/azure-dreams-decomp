#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
/* Call the scene object's 0x248 method, then advance the state's x field by 0x20. */
s32 shift_player_x(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3)
{
    TownPositionState *state;
    town_scene_root->services->callback_248(0);
    state = town_scene_root->position;
    state->x = state->x + 0x20;
    return state->x;
}
