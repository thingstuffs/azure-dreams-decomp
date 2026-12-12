#include "common.h"
#include "town/devkit.h"
#include "town/devkit/state.h"
#include "town/devkit/shop_selection_data.h"

/* Returns the current entry value or fallback address after calling set_entry_bit_flag. */
s32 read_flag_row_fallback(void) {
    DevkitShopRow *rows;
    s32 selected_value;
    if (devkit_shop_selection == 0) {
        rows = (DevkitShopRow *)(devkit_globals_page + 0x1E28);
        selected_value = rows[devkit_selected_shop_row].entries[1].value;
    } else {
        selected_value = (s32)D_807014C8;
    }
    set_entry_bit_flag(devkit_selected_shop_row, 1);
    return selected_value;
}
