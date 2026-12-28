#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"



/* Puts the player's facing and position into the script variables. At facing 3 X becomes Mia's, 0x30 to the side
 * where the player is, and 1 is returned; else 0. */
s32 set_scene_x_beside_mia_when_facing_three(void) {
    TownResourceContext *context_4;
    TownServiceTable *services;
    TownPositionState *state;
    TownPositionState *state_2;
    s32 adjusted_value;
    TownResourceContext **context_ptr;
    s32 previous_value;

    context_ptr = &town_scene_root;

    (*context_ptr)->services->anyone_now_pos_get(TOWN_PERSON_MIA);

    context_4 = *context_ptr;
    services = context_4->services;
    state = context_4->position;
    previous_value = state->x;
    services->player_now_pos_get(1);

    (*context_ptr)->services->player_now_ang_get(1);

    state_2 = (*context_ptr)->position;
    if (state_2->script_var_0 == 3) {
        if (previous_value < state_2->x) {
            adjusted_value = previous_value + 0x30;
        } else {
            adjusted_value = previous_value - 0x30;
        }
        state_2->x = adjusted_value;
        return 1;
    }
    return 0;
}
