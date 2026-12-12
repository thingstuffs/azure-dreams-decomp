#include "common.h"
#include "town/devkit.h"
#include "town/devkit/shop_selection_data.h"
#include "town/devkit/state.h"

/* Read the selected row value and process entry 3 before returning it. */
s32 read_flag_row_report(void) {
    DevkitShopRow *rows;
    s32 row_index;
    s32 row_value;

    row_index = devkit_selected_shop_row;
    rows = (DevkitShopRow *)(devkit_globals_page + 0x1E28);
    row_value = rows[row_index].entries[3].value;
    set_entry_bit_flag(row_index, 3);
    dev_report_kind_mode_sno(3);
    return row_value;
}
