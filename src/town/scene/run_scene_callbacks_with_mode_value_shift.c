#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"



/* Run town callbacks and, in mode 3, set the value to its previous value plus or minus 0x30. */
s32 run_scene_callbacks_with_mode_value_shift(void) {
    TownResourceContext *context_4;
    TownServiceTable *services;
    TownPositionState *state;
    TownPositionState *state_2;
    s32 adjusted_value;
    TownResourceContext **context_ptr;
    s32 previous_value;

    context_ptr = &town_scene_root;

    (*context_ptr)->services->callback_258(10);

    context_4 = *context_ptr;
    /* BYTES: the loop that runs once keeps these statements in the original order; without it they change order. */
    do {
        services = *&context_4->services;
    } while (0);
    state = *&context_4->position;
    previous_value = state->x;
    services->callback_248(1, state);

    (*context_ptr)->services->callback_244(1);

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
    return 1;
}
