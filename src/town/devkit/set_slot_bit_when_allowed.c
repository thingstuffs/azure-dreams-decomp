#include "common.h"
#include "town/devkit.h"

/* Set the slot's flag once the callback value allows it and return the result of the callback for the flags. */
s32 set_slot_bit_when_allowed(s32 slot) {
    s32 value;
    s32 index;
    u8 *byte_ptr;

    if (find_devkit_callback_value_index() >= 2) {
        value = devkit_overlay_page.leading_flag_ids[slot];
        index = value / 32;
        byte_ptr = devkit_state_block_pointer->flag_bits;
        byte_ptr += index;
        *byte_ptr |= 1 << (value % 32);
        return dispatch_by_leading_id_flags();
    }

    /* update_selection_mask_and_status sets and clears this flag in a word; status is one byte, so both arms store
     * it back unchanged. */
    if (devkit_kind_callback_owner[0]->request(2) != 0) {
        devkit_state_block_pointer->status |= 0x40000000;
    } else {
        devkit_state_block_pointer->status &= ~0x40000000;
    }
    return slot;
}
