#include "common.h"
#include "town/devkit.h"
#include "town/devkit/state.h"
#include "town/data.h"
#include "town/scene/flags.h"
#include "town.h"
#define AZ_FOREIGN_LOCAL_FUNC_80700D84
#include "town/devkit/flag_test_imports.h"
#undef AZ_FOREIGN_LOCAL_FUNC_80700D84

/* Record the pressed input, or toggle the 0x40000000 state flag from the callback's answer and advance the slot. */
s32 record_devkit_input_and_advance_slot(s32 slot) {
    if (find_devkit_callback_value_index() > 0) {
        s16 value;
        s32 *word;
        s32 old_value;

        value = devkit_flag_ids[4 + slot];
        word = &devkit_flag_state->words[value / 32];
        old_value = *word;
        *word = (1 << (value % 32)) | old_value;
        return func_80701060(word, old_value);
    }

    if (devkit_callback_owner[0]->request(2) != 0) {
        devkit_flag_state->input_flags |= 0x40000000;
    } else {
        devkit_flag_state->input_flags &= ~0x40000000;
    }
    if (test_indexed_flag_bit(devkit_slot_reset_flag_id[0]) == 0) {
        if ((devkit_callback_owner[0]->request(2)) == 0) {
            return slot;
        }
        slot += 1;
    } else {
        slot = 0;
    }
    return slot;
}
