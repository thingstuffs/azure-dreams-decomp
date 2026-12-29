#include "common.h"
#include "shared/town_pointees.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"




/* Returns whether the player's X is from 0x341 to 0x39F and the Y below 0x3F0. */
s32 is_player_in_target_region(void) {
    ScriptVariableBlock *position;
    s32 x;
    s32 y;

    town_scene_root->services->player_now_pos_get(1);

    position = town_scene_root->position;
    x = position->variables[TOWN_VAR_X];
    y = position->variables[TOWN_VAR_Y];
    if (x >= 0x341 && x <= 0x39F) {
        if (y < 0x3F0) {
            return 1;
        }
    }
    return 0;
}
