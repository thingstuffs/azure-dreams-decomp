#include "common.h"
#include "town/devkit.h"
#include "town/devkit/state.h"
#include "town/scene.h"

/* Devkit page 2: if test_page_flag_with_targets_clear fails, set the page's flag and return the value; else clear
 * the flag, set stage flag 0x20 and run the handler of the first clear flag. */
s32 set_stage_bit_five_and_dispatch_page_two(s32 fallback_result) {
    s32 result;

    if (test_page_flag_with_targets_clear(2) == 0) {
        set_devkit_flag_for_index(2);
        result = fallback_result;
    } else {
        clear_devkit_flag_for_index(2);
        devkit_flag_state->stage_flags |= 0x20;
        result = call_page_2_callback_at_first_clear_flag();
    }
    return result;
}
