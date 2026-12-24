#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/hooks.h"

/* Devkit flag page 2: pass the value through when idle, else mark dirty and rescan. */
s32 update_flag_page_2_value(s32 carry_value)
{
    DevkitPageState *page_state;
    s32 result;

    if (check_devkit_secondary_condition_8070021c(2) == 0) {
        set_devkit_flag_for_index(2);
        result = carry_value;
    }
    else {
        clear_devkit_flag_for_index(2);
        page_state = devkit_state_block_pointer;
        page_state->status = page_state->status;
        result = call_page_2_callback_at_first_clear_flag();
    }
    return result;
}
