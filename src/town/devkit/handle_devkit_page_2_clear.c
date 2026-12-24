#include "common.h"
#include "town/devkit.h"
#include "town/devkit/state.h"
#include "town/scene.h"

/* Devkit page 2: pass the value through while the page is idle; otherwise clear its flag, set state flag 0x20 and rescan. */
s32 handle_devkit_page_2_clear(s32 value)
{
    s32 result;

    if (check_devkit_secondary_condition(2) == 0) {
        set_devkit_flag_for_index(2);
        result = value;
    } else {
        clear_devkit_flag_for_index(2);
        devkit_flag_state->stage_flags |= 0x20;
        result = call_page_2_callback_at_first_clear_flag();
    }
    return result;
}
