#include "common.h"
#include "town/devkit.h"
#include "town/devkit/state.h"
#include "town/data.h"
#include "town.h"

/* If find_devkit_callback_value_index returns above 0, set the slot's flag bit and dispatch; else update an input
 * flag and return the next slot to use. */
s32 record_devkit_input_and_advance_slot(s32 slot) {
    if (find_devkit_callback_value_index() > 0) {
        s16 flag_id;
        s32 *word;
        s32 old_value;

        flag_id = devkit_flag_ids[4 + slot];
        word = &devkit_flag_state->flag_words[flag_id / 32];
        old_value = *word;
        *word = (1 << (flag_id % 32)) | old_value;
        return dispatch_devkit_callback_by_run_length();
    }

    if (devkit_callback_owner[0]->rand_sn(2) != 0) {
        devkit_flag_state->input_flags |= 0x40000000;
    } else {
        devkit_flag_state->input_flags &= ~0x40000000;
    }
    if (test_indexed_flag(devkit_slot_reset_flag_id[0]) == 0) {
        if ((devkit_callback_owner[0]->rand_sn(2)) == 0) {
            return slot;
        }
        slot += 1;
    } else {
        slot = 0;
    }
    return slot;
}
