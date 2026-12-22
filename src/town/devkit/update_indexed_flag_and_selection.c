#include "common.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"

/* Sets an indexed flag on a successful check; otherwise updates or restores the saved selection index. */
s32 update_flagged_selection_index(s32 initial_index, s32 input1, s32 input2, s32 input3) {
    s32 value;
    s32 offset;
    s32 index;
    u8 *byte_ptr;
    DevkitPageState *record;
    s32 result;

    index = initial_index;
    if (func_80700304(initial_index, input1, input2, input3) > 0) {
        value = devkit_overlay_page.leading_flag_ids[index];
        offset = value;
        offset /= 32;
        byte_ptr = devkit_state_block_pointer->flag_bits;
        byte_ptr += offset;
        offset <<= 5;
        offset = value - offset;
        *byte_ptr |= 1 << offset;
        return func_80700590(offset, byte_ptr);
    }
    devkit_kind_callback_owner[0]->request(2);
    record = devkit_state_block_pointer;
    record->status = (u8) record->status;
    result = func_80700DC0(devkit_saved_selection_flag_id);
    if (result == 0) {
        if (devkit_kind_callback_owner[0]->request(2) != 0) {
            index += 1;
        }
        devkit_saved_selection_index = index;
    } else {
        index = devkit_saved_selection_index;
    }
    value = index;
    return value;
}
