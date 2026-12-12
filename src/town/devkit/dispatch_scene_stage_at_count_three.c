#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/hooks.h"

extern void func_807002D4(s32 index);

/* When the gate and the counter both pass, refresh the status byte and return the stage handler's result. */
s32 dispatch_scene_stage_at_count_three(s32 entry)
{
    DevkitPageState *state;

    if ((check_devkit_secondary_condition_8070021c(1) != 0) &&
        (*(*(ValueHolder **)0xA0700F5C)->value >= 3)) {
        forward_indexed_table_value(1);
        state = *(void **)0xA0700F40;
        state->status = state->status;
        return dispatch_first_failed_entry();
    }
    func_807002D4(1);
    return entry;
}
