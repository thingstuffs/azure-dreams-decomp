#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/hooks.h"

/* Devkit flag page 2: if its check passes, clear its flag and run a page 2 callback; else set the flag and return the
 * passed value. */
s32 dispatch_page_two_if_test_passes(s32 fallback_result) {
    DevkitPageState *page_state;
    s32 result;

    if (test_page_flag_with_targets_clear(2) == 0) {
        set_devkit_flag_for_index(2);
        result = fallback_result;
    }
    else {
        clear_devkit_flag_for_index(2);
        page_state = devkit_state_block_pointer;
        page_state->status = page_state->status;
        result = call_page_2_callback_at_first_clear_flag();
    }
    return result;
}
