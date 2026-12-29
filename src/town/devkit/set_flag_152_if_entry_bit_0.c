#include "town/devkit/list_methods_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Set step flag 0x152 when bit 0 of the entry is set. */
void set_flag_152_if_entry_bit_0(s32 row, s32 column) {
    if (devkit_grid_cell_flags[((row * 7) + column) * 2] & 1) {
        set_indexed_flag(DEVKIT_GRID_STEP);
    }
}
