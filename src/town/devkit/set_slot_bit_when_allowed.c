#include "common.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"

/* Set the slot's bitmap bit once the query allows it and return the notifier's result. */
s32 set_slot_bit_when_allowed(s32 slot, s32 query_b, s32 query_c, s32 query_d) {
    s32 raw_bit;
    s32 scratch;
    u8 *byte_ptr;
    DevkitPageState *state;

    if (func_80700304(slot, query_b, query_c, query_d) >= 2) {
        raw_bit = devkit_overlay_page.leading_flag_ids[slot];
        if (raw_bit >= 0) {
            scratch = raw_bit;
        } else {
            scratch = raw_bit + 0x1F;
        }
        scratch >>= 5;
        byte_ptr = devkit_overlay_page.selection_work.state;
        byte_ptr += scratch;
        scratch <<= 5;
        scratch = raw_bit - scratch;
        *byte_ptr |= 1 << scratch;
        return func_80700590(scratch, byte_ptr);
    }

    /* update_selection_mask_and_status sets and clears this flag in a word; status is one byte, so both arms store
     * it back unchanged. */
    if (devkit_overlay_page.selection_work.services->request(2) != 0) {
        state = devkit_overlay_page.selection_work.state;
        state->status |= 0x40000000;
    } else {
        state = devkit_overlay_page.selection_work.state;
        state->status &= ~0x40000000;
    }
    return slot;
}
