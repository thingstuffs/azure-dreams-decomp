#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"

/* Call scene services for Mia and the player, then set the scene position to (11, 10), moved one step according to
 * script variable 0. */
void set_fixed_scene_xy_by_player_angle(void) {
    TownResourceContext **root_ptr;
    TownResourceContext *root;
    ScriptVariableBlock *position;

    root_ptr = &town_scene_root;
    (*root_ptr)->services->anyone_now_pos_get(TOWN_PERSON_MIA);
    (*root_ptr)->services->player_now_pos_get(1);
    (*root_ptr)->services->player_now_ang_get(1);

    root = *root_ptr;
    root->position->variables[TOWN_VAR_X] = 11;
    root->position->variables[TOWN_VAR_Y] = 10;
    position = root->position;

    switch (position->variables[0]) {
    case 1:
        break;
    case 2:
        position->variables[TOWN_VAR_X]++;
        return;
    case 0:
    case 3:
        position->variables[TOWN_VAR_X]--;
        return;
    }
    root_ptr = &town_scene_root;
    position = (*root_ptr)->position;
    position->variables[TOWN_VAR_Y]--;
}
