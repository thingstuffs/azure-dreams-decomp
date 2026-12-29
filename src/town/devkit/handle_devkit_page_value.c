#include "town/scene.h"
#include "town/devkit.h"
#include "town/devkit/state.h"

/* If page 2's check fails, set its flag and return the input. Otherwise clear that flag, set stage bit 0x10 and run
 * the page callback chosen by the flag scan. */
s32 set_stage_bit_four_and_dispatch_page_two(s32 fallback_result) {
    s32 result;

    if (test_page_flag_with_targets_clear(2) == 0) {
        set_devkit_flag_for_index(2);
        result = fallback_result;
    } else {
        clear_devkit_flag_for_index(2);
        devkit_flag_state->stage_flags |= 0x10;
        result = call_page_2_callback_at_first_clear_flag();
    }
    return result;
}
