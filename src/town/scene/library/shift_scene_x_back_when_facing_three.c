#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"

typedef void (*Callback)(s32);


/* Calls player_now_pos_get and player_now_ang_get with 1; if script variable 0 is 3, moves the position 48 lower in X
 * and returns 1, else 0. */
s32 shift_scene_x_back_when_facing_three(void)
{
    town_scene_root->services->player_now_pos_get(1);
    town_scene_root->services->player_now_ang_get(1);
    if (town_scene_root->position->variables[0] == 3) {
        town_scene_root->position->variables[TOWN_VAR_X] -= 0x30;
        return 1;
    }
    return 0;
}
