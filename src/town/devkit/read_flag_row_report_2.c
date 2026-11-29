#include "common.h"
#include "town/devkit.h"
#include "town/devkit/shop_selection_data.h"
#include "town/devkit/state.h"

extern s32 D_80701E38[]; /* entry 2 of each 32-byte shop row */

/* Read the selected row value and process entry 2 before returning it. */
s32 read_flag_row_report_2(void) {
    s32 row_index;
    s32 row_value;

    row_index = devkit_selected_shop_row;
    row_value = D_80701E38[row_index * 8];
    set_entry_bit_flag(row_index, 2);
    dev_report_kind_mode_sno(2);
    return row_value;
}
