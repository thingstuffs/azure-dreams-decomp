#include "town/devkit/shop_selection_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Set step flag 0x278 when bit 0 of the entry is set. */
void set_flag_278_if_entry_bit_0(s32 row, s32 column) {
    if (row_column_step_entries[row][column].flags & 1) {
        set_indexed_flag(DEVKIT_STEP_ARMED);
    }
}
