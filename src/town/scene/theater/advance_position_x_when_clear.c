#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"



/* Run both callbacks and advance the object value when its status is zero. */
s32 advance_position_x_when_clear(void) {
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
