#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"



/* Run town callbacks and, in mode 3, set the value to its previous value plus or minus 0x30. */
s32 run_scene_callbacks_with_mode_value_shift(void) {
    Rec_D_80016000 **context_ptr;
    s32 previous_value;

    context_ptr = &town_scene_root;

    {
        Rec_D_80016000 *context;
        TownServiceTable *calls;

        context = *context_ptr;
        calls = context->services;
        calls->callback_258(10);
    }

    {
        Rec_D_80016000 *context;
        TownServiceTable *calls;
        TownPositionState *state;

        context = *context_ptr;
        /* BYTES: sched1/sched2 region barrier or tie: unwrap reorders independent insns (no memory dependence) (ledger/onetrip_loadbearing.jsonl: town/func_804B8B48). */
        do {
            calls = *&context->services;
        } while (0);
        state = *&context->position;
        previous_value = state->x;
        calls->callback_248(1, state);
    }

    {
        Rec_D_80016000 *context;
        TownServiceTable *calls;

        context = *context_ptr;
        calls = context->services;
        calls->callback_244(1);
    }

    {
        Rec_D_80016000 *context;
        TownPositionState *state;
        s32 adjusted_value;

        context = *context_ptr;
        state = context->position;
        if (state->script_var_0 == 3) {
            if (previous_value < state->x) {
                adjusted_value = previous_value + 0x30;
            } else {
                adjusted_value = previous_value - 0x30;
            }
            state->x = adjusted_value;
            return 1;
        }
        return 0;
    }
    return 1;
}
