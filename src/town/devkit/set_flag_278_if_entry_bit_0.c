#include "town/devkit/shop_selection_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Set step flag 0x278 when bit 0 of the entry is set. */
void set_flag_278_if_entry_bit_0(s32 row, s32 column) {
    if (devkit_cursor_slot_table[row][column].flags & 1) {
        set_indexed_flag(0x278);
    }
}
