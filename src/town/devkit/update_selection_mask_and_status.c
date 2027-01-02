#include "common.h"
#include "town/devkit.h"
#include "town/devkit/state.h"
#include "town/data.h"

/* If find_devkit_callback_value_index returns 2 or more, sets the indexed flag bit and dispatches; else updates an
 * input flag and returns index. */
s32 update_selection_mask_and_status(s32 index) {
    s32 flag_id;
    s32 old_word;
    s32 shift;
    s32 *word;

    if (find_devkit_callback_value_index() >= 2) {
        flag_id = devkit_flag_ids[4 + index];
        word = &devkit_flag_state->flag_words[flag_id / 32];
        shift = flag_id % 32;
        old_word = *word;
        *word = (1 << shift) | old_word;
        return dispatch_devkit_callback_by_run_length();
    }
    if (devkit_callback_owner[0]->rand_sn(2) != 0) {
        devkit_flag_state->input_flags |= 0x40000000;
    } else {
        devkit_flag_state->input_flags &= ~0x40000000;
    }
    return index;
}
