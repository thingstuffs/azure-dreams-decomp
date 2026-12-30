#include "common.h"
#include "town/devkit.h"

/* Sets an indexed flag on a successful check; otherwise updates or restores the saved selection index. */
s32 update_flagged_selection_index(s32 initial_index) {
    s32 flag_id;
    s32 selection_index;
    s32 offset;
    s32 current_selection;
    u8 *flag_bits;
    DevkitPageState *record;

    current_selection = initial_index;
    if (find_devkit_callback_value_index() > 0) {
        flag_id = devkit_overlay_page.leading_flag_ids[current_selection];
        offset = flag_id / 32;
        flag_bits = devkit_state_block_pointer->flag_bits;
        flag_bits += offset;
        *flag_bits |= 1 << (flag_id % 32);
        return dispatch_by_leading_id_flags();
    }
    devkit_kind_callback_owner[0]->request(2);
    record = devkit_state_block_pointer;
    record->status = record->status;
    if (test_indexed_flag(devkit_saved_selection_flag_id) == 0) {
        if (devkit_kind_callback_owner[0]->request(2) != 0) {
            current_selection += 1;
        }
        devkit_saved_selection_index = current_selection;
    } else {
        current_selection = devkit_saved_selection_index;
    }
    selection_index = current_selection;
    return selection_index;
}
