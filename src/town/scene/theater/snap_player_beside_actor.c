#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"



/* If the player faces direction 3 and is less than 64 in X from Fon, sets the position's X to Fon's minus 64 and
 * returns 1; else 0. */
#include "town/scene/entry_requests.h"

s32 snap_player_beside_actor(void) {
    TownResourceContext *root;
    TownServiceTable *methods;
    TownResourceContext **root_ptr;
    ScriptVariableBlock *position;
    ScriptVariableBlock *same_position;
    s32 target_x;
    s32 player_x;

    root_ptr = &town_scene_root;
    (*root_ptr)->services->anyone_now_pos_get(TOWN_PERSON_FON);

    root = *root_ptr;
    methods = root->services;
    position = root->position;
    target_x = position->variables[TOWN_VAR_X];
    methods->player_now_pos_get(1);

    (*root_ptr)->services->player_now_ang_get(1);

    same_position = (*root_ptr)->position;
    if (same_position->variables[0] != 3) {
        return 0;
    }

    player_x = same_position->variables[TOWN_VAR_X];
    target_x -= 0x40;
    if ((target_x < player_x) && (player_x < target_x + 0x80)) {
        same_position->variables[TOWN_VAR_X] = target_x;
        return 1;
    }
    return 0;
}
