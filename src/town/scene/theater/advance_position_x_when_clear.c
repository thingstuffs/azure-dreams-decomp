#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"



/* Call two scene services, then, if script_var_0 is zero, move the scene position 32 along Y and return 1; else
 * return 0. */
s32 shift_scene_y_when_facing_zero(void) {
    TownResourceContext **context_ref;
    TownPositionState *object_state;

    context_ref = &town_scene_root;
    (*context_ref)->services->player_now_pos_get(1);
    (*context_ref)->services->player_now_ang_get(1);

    object_state = (*context_ref)->position;
    if (object_state->script_var_0 != 0) {
        return 0;
    }
    object_state->y += 0x20;
    return 1;
}
