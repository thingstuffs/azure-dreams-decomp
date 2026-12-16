#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"



/* Run town callbacks and, in mode 3, set the value to its previous value plus or minus 0x30. */
s32 run_scene_callbacks_with_mode_value_shift(void) {
    Rec_D_80016000 *context;
    Rec_D_80016000 *context_4;
    TownServiceTable *calls_2;
    TownPositionState *state;
    Rec_D_80016000 *context_3;
    Rec_D_80016000 *context_2;
    TownPositionState *state_2;
    s32 adjusted_value;
    Rec_D_80016000 **context_ptr;
    s32 previous_value;

    context_ptr = &town_scene_root;

    context = *context_ptr;
    context->services->callback_258(10);

    context_4 = *context_ptr;
    /* BYTES: sched1/sched2 region barrier or tie: unwrap reorders independent insns (no memory dependence) (ledger/onetrip_loadbearing.jsonl: town/func_804B8B48). */
    do {
        calls_2 = *&context_4->services;
    } while (0);
    state = *&context_4->position;
    previous_value = state->x;
    calls_2->callback_248(1, state);

    context_3 = *context_ptr;
    context_3->services->callback_244(1);

    context_2 = *context_ptr;
    state_2 = context_2->position;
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
