#include "common.h"
#include "town/shop/state.h"
#include "town/devkit/state.h"

/* Set flag 0x1F9 when the selected entry has bit 0 set. */
void set_entry_bit_flag(s32 row_index, s32 entry_index) {
    if (*(row_entry_step_bits + entry_index * 2 + row_index * 8) & 1) {
        set_indexed_flag(DEVKIT_SHOP_STEP);
    }
}
