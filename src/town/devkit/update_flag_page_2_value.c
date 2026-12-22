#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/hooks.h"

/* Devkit flag page 2: pass the value through when idle, else mark dirty and rescan. */
s32 update_flag_page_2_value(s32 carry_value)
{
    DevkitPageState *page_state;
    s32 result;

    if (check_devkit_secondary_condition_8070021c(2) == 0) {
        func_807002D4(2);
        result = carry_value;
    }
    else {
        forward_indexed_table_value(2);
        page_state = devkit_state_block_pointer;
        page_state->status = page_state->status;
        result = dispatch_first_failed_entry_b();
    }
    return result;
}
