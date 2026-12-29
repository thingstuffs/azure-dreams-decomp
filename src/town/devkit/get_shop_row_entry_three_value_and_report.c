#include "common.h"
#include "town/devkit.h"
#include "town/devkit/shop_selection_data.h"
#include "town/devkit/state.h"

/* Read entry 3 of the selected shop row and set flag 0x1F9 if its step bit is set. Report the shop selection before
 * returning the value. */
s32 get_shop_row_entry_three_value_and_report(void) {
    s32 row_index;
    s32 row_value;

    row_index = devkit_selected_shop_row;
    row_value = devkit_shop_rows[row_index].entries[3].value;
    set_entry_bit_flag(row_index, 3);
    dev_report_kind_mode_sno(3);
    return row_value;
}
