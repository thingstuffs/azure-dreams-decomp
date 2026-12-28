#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
/* Call the town service player_now_pos_get with 0, then add 0x20 to the scene position's X and return it. */
s32 shift_player_x(void)
{
    TownPositionState *state;
    town_scene_root->services->player_now_pos_get(0);
    state = town_scene_root->position;
    state->x += 0x20;
    return state->x;
}
