#include "common.h"
#include "town/devkit.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

extern void func_807002D4(s32 index);

/* When gate 2 and the counter both pass, refresh the status byte and return the stage handler's result. */
s32 refresh_status_when_gate_passes(s32 entry)
{
    DevkitPageState *state;

    if ((check_devkit_secondary_condition_8070021c(2) != 0) &&
        (*(*(ValueHolder **)0xA0700F5C)->value > 0)) {
        forward_indexed_table_value(2);
        state = *(void **)0xA0700F40;
        state->status = state->status;
        return dispatch_first_failed_entry_b();
    }
    func_807002D4(2);
    return entry;
}
