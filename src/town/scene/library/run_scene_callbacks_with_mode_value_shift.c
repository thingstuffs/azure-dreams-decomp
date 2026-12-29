#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"



/* Puts the player's facing and position into the script variables. At facing 3 X becomes Mia's, 0x30 to the side
 * where the player is, and 1 is returned; else 0. */
s32 set_scene_x_beside_mia_when_facing_three(void) {
    TownResourceContext *root;
    TownServiceTable *services;
    ScriptVariableBlock *position;
    ScriptVariableBlock *same_position;
    s32 new_x;
    TownResourceContext **context_ptr;
    s32 mia_x;

    context_ptr = &town_scene_root;

    (*context_ptr)->services->anyone_now_pos_get(TOWN_PERSON_MIA);

    root = *context_ptr;
    services = root->services;
    position = root->position;
    mia_x = position->variables[TOWN_VAR_X];
    services->player_now_pos_get(1);

    (*context_ptr)->services->player_now_ang_get(1);

    same_position = (*context_ptr)->position;
    if (same_position->variables[0] == 3) {
        if (mia_x < same_position->variables[TOWN_VAR_X]) {
            new_x = mia_x + 0x30;
        } else {
            new_x = mia_x - 0x30;
        }
        same_position->variables[TOWN_VAR_X] = new_x;
        return 1;
    }
    return 0;
}
