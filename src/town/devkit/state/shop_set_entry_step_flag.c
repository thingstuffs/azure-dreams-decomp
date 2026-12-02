#include "common.h"
#include "town/shop/state.h"

#include "town/devkit/state.h"

/* Set flag 0x1F9 when the selected entry has bit 0 set. */
#include "town/devkit/state.h"

void set_entry_bit_flag(s32 row_index, s32 entry_index) {
    s32 offset;

    offset = (entry_index * 8) + (row_index << 5);
    if (*(s32 *) &devkit_shop_entry_step_flags[offset] & 1) {
        set_indexed_flag(0x1F9);
    }
}
